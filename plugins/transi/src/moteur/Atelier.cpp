#include "Atelier.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace transi
{
Atelier::Atelier() : juce::Thread ("Transi rendu") {}
Atelier::~Atelier() { stopThread (4000); }

void Atelier::demander (PlanPtr p, double sampleRate, double bpm)
{
    {
        const juce::ScopedLock sl (verrou);
        demande = std::move (p);
        srDemande = sampleRate;
        bpmDemande = bpm;
        ++numero;
        enCours = true;
    }
    if (! isThreadRunning())
        startThread (juce::Thread::Priority::low);
    notify();
}

void Atelier::run()
{
    while (! threadShouldExit())
    {
        PlanPtr p;
        double sr = 0, bpm = 120;
        int moi = 0;
        {
            const juce::ScopedLock sl (verrou);
            p = std::move (demande);
            demande = nullptr;
            sr = srDemande;
            bpm = bpmDemande;
            moi = numero;
            if (p == nullptr)
                enCours = false; // sous le verrou : une demande qui arrive juste apres le rallume
        }
        if (p == nullptr)
        {
            wait (-1);
            continue;
        }
        wait (60); // pendant un geste, on n'en calcule pas un par pixel
        auto r = calculer (*p, sr, bpm, [this, moi]
        {
            const juce::ScopedLock sl (verrou);
            return threadShouldExit() || moi != numero;
        });
        if (r != nullptr)
        {
            const juce::ScopedLock sl (verrou);
            rendu = r;
        }
    }
}

static std::vector<float> cretesDe (const juce::AudioBuffer<float>& b, int longueur)
{
    std::vector<float> c ((size_t) Rendu::nbCretes, 0.0f);
    const int n = juce::jmin (longueur, b.getNumSamples());
    for (int i = 0; i < Rendu::nbCretes; ++i)
    {
        const int a = (int) ((juce::int64) i * longueur / Rendu::nbCretes), z = juce::jmin (n, juce::jmax (a + 1, (int) ((juce::int64) (i + 1) * longueur / Rendu::nbCretes)));
        if (a < z)
            c[(size_t) i] = juce::jmin (1.0f, 0.5f * (b.getMagnitude (0, a, z - a) + b.getMagnitude (1, a, z - a)));
    }
    return c;
}

/** Temps de calcul par morceau, pendant la fenetre. Le fil de fond est souvent interrompu : un morceau compte au plus trois fois
    le temps median. */
struct Chrono
{
    void partir() noexcept { t0 = juce::Time::getHighResolutionTicks(); }
    void arreter (bool compte)
    {
        if (compte)
        {
            temps.push_back (juce::Time::getHighResolutionTicks() - t0);
        }
    }
    double part (int morceau, double sr)
    {
        if (temps.empty())
            return 0.0;
        const auto milieu = temps.begin() + (std::ptrdiff_t) (temps.size() / 2);
        std::nth_element (temps.begin(), milieu, temps.end());
        const auto plafond = *milieu * 3;
        juce::int64 total = 0;
        for (auto t : temps)
            total += juce::jmin (t, plafond);
        return juce::Time::highResolutionTicksToSeconds (total) * sr / ((double) temps.size() * morceau);
    }
    juce::int64 t0 = 0;
    std::vector<juce::int64> temps;
};

/** Ce qui change le son d'une lane, en texte. */
static juce::String cleDe (const Plan& p, int i, double sr, double bpm)
{
    const auto& l = p.e.lanes[(size_t) i];
    auto t = laneVersArbre (l);
    for (const auto* k : { "nom", "on", "solo", "verrou", "ouverte", "hauteur", "act", "verrous", "verrousChoix", "couleur" })
        t.removeProperty (k, nullptr);
    juce::String s;
    s << t.toXmlString (juce::XmlElement::TextFormat().singleLine()) << '|' << p.e.mesures << '|' << p.e.centre << '|' << sr << '|' << bpm << '|' << (p.sons[(size_t) i] != nullptr ? 1 : 0) << '|' << p.e.hauteur;
    for (const auto& b : p.blocs[(size_t) i])
        s << '|' << b.s.num;
    for (int id : reglagesSon (l))
        if (const auto& k = l.liens[(size_t) id]; k.actif() && k.m < (int) p.e.maitresses.size())
            s << '|' << courbeVersTexte (p.e.maitresses[(size_t) k.m].pts);
    return s;
}

RenduPtr Atelier::calculer (const Plan& p, double sr, double bpm, const std::function<bool()>& abandon)
{
    if (! (sr > 0))
        return nullptr;
    if (! juce::exactlyEqual (sr, srPret))
    {
        voie.prepare (sr);
        maitre.prepare (sr);
        cache.clear();
        srPret = sr;
    }
    const juce::ScopedNoDenormals sansDenormales;
    const int K = morceauPour (sr);
    const auto d = Directs::de (p.e);
    const double duree = p.e.duree (bpm);
    const int fenetre = (int) std::llround (duree * sr), queueMax = (int) (30.0 * sr), latence = voie.latence() + maitre.latence();
    const bool garder = duree * (double) p.e.lanes.size() < 500.0; // au-dela, garder chaque lane prendrait trop de memoire
    if (! garder)
        cache.clear();

    auto r = std::make_shared<Rendu>();
    r->sr = sr;
    r->duree = duree;
    r->bpm = bpm;
    r->pasReleve = K / sr;
    juce::AudioBuffer<float> somme (2, fenetre + K), b (2, K);
    somme.clear();
    auto place = [] (juce::AudioBuffer<float>& s, int besoin)
    {
        if (s.getNumSamples() < besoin)
            s.setSize (2, juce::jmax (besoin, s.getNumSamples() + s.getNumSamples() / 4), true, true, true);
    };
    std::map<int, bool> vivantes;
    int utile = 0; // longueur de la somme qui contient du son
    for (int i = 0; i < (int) p.e.lanes.size(); ++i)
    {
        const auto& l = p.e.lanes[(size_t) i];
        vivantes[l.uid] = true;
        if (! p.audible[(size_t) i])
            continue;
        const auto cle = cleDe (p, i, sr, bpm);
        auto& c = cache[l.uid];
        if (c.cle != cle || c.infos == nullptr || ! garder)
        {
            c.cle.clear();
            voie.assurer (l);
            Horloge h;
            h.prepare (sr);
            h.lancer();
            voie.lancer (p, i, d, h.zero (d, bpm, K));
            auto infos = std::make_shared<Rendu::ParLane>();
            juce::AudioBuffer<float> son (2, fenetre + K * 4);
            son.clear();
            int n = 0, calme = 0;
            Chrono chrono;
            while (n < fenetre + queueMax)
            {
                if ((n / K) % 64 == 0 && abandon())
                    return nullptr;
                const auto t = h.avancer (d, bpm, K);
                chrono.partir();
                voie.rendre (p, i, d, t, b, t.fenetre ? &infos->releve : nullptr);
                chrono.arreter (t.fenetre);
                place (son, n + K);
                for (int k = 0; k < 2; ++k)
                    son.copyFrom (k, n, b, k, 0, K);
                n += K;
                calme = b.getMagnitude (0, K) < 1.0e-5f ? calme + K : 0;
                if (! t.fenetre && calme > (int) (1.6 * sr))
                    break;
            }
            son.setSize (2, n, true, true, true);
            infos->cretes = cretesDe (son, fenetre);
            infos->charge = chrono.part (K, sr);
            c.son = std::move (son);
            c.infos = infos;
            c.cle = cle;
        }
        place (somme, c.son.getNumSamples());
        for (int k = 0; k < 2; ++k)
            somme.addFrom (k, 0, c.son, k, 0, c.son.getNumSamples());
        utile = juce::jmax (utile, c.son.getNumSamples());
        r->lanes[l.uid] = c.infos;
        r->charge += c.infos->charge;
        if (! garder)
            c = {};
    }
    for (auto it = cache.begin(); it != cache.end();)
        it = vivantes.count (it->first) > 0 ? std::next (it) : cache.erase (it);

    maitre.assurer (p.e.master);
    Horloge h;
    h.prepare (sr);
    h.lancer();
    maitre.lancer (p, d, h.zero (d, bpm, K));
    const int limite = fenetre + (int) (40.0 * sr);
    Extinction extinction;
    int n = 0, calme = 0, dernier = 0;
    Chrono chrono;
    while (n < limite)
    {
        if ((n / K) % 256 == 0 && abandon())
            return nullptr;
        place (somme, n + K);
        juce::AudioBuffer<float> vue (somme.getArrayOfWritePointers(), 2, n, K);
        const auto t = h.avancer (d, bpm, K);
        chrono.partir();
        maitre.rendre (p, d, t, vue);
        if (! t.fenetre)
            extinction.passer (vue, K, sr);
        chrono.arreter (t.fenetre);
        n += K;
        const bool silence = vue.getMagnitude (0, K) < 1.0e-5f;
        calme = silence ? calme + K : 0;
        if (! silence)
            dernier = n;
        if (! t.fenetre && n > utile && calme > (int) (1.6 * sr))
            break;
    }
    const int longueur = juce::jlimit (K, juce::jmax (K, n - latence), juce::jmax (fenetre, dernier - latence + (int) (0.05 * sr)));
    r->son.setSize (2, longueur);
    for (int k = 0; k < 2; ++k)
        r->son.copyFrom (k, 0, somme, k, latence, juce::jmin (longueur, somme.getNumSamples() - latence));
    const int fondu = juce::jmin (longueur, (int) (0.05 * sr));
    if (longueur > fenetre)
        r->son.applyGainRamp (longueur - fondu, fondu, 1.0f, 0.0f);
    r->cretes = cretesDe (r->son, fenetre);
    r->charge += chrono.part (K, sr);
    static std::atomic<int> compte { 0 };
    r->numero = ++compte;
    return r;
}

bool Atelier::ecrireWav (const Rendu& r, const juce::File& f)
{
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> flux = f.createOutputStream();
    if (flux == nullptr)
        return false;
    juce::WavAudioFormat wav;
    auto w = wav.createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (r.sr).withNumChannels (2).withBitsPerSample (24));
    return w != nullptr && w->writeFromAudioSampleBuffer (r.son, 0, r.son.getNumSamples());
}

// ---------------------------------------------------------------- pre-ecoute
void Apercu::jouer (SonPtr s, float gain)
{
    SonPtr vieux;
    const juce::SpinLock::ScopedLockType e (echange);
    vieux = std::move (attente);
    attente = std::move (s);
    gAttente = gain;
    neuf = true;
}

void Apercu::rendre (float* l, float* r, int n, double sr) noexcept
{
    const float pas = 1.0f / (float) (0.005 * sr);
    for (int i = 0; i < n; ++i)
    {
        if (neuf.load (std::memory_order_relaxed) && fondu <= 0.0f)
        {
            const juce::SpinLock::ScopedTryLockType e (echange);
            if (! e.isLocked())
                return;
            std::swap (actuel, attente); // l'ancien repart vers le fil message, qui le liberera
            gActuel = gAttente;
            neuf = false;
            pos = 0;
            fondu = actuel != nullptr ? 1.0f : 0.0f;
        }
        if (actuel == nullptr || fondu <= 0.0f)
        {
            vue.store (-1.0, std::memory_order_relaxed);
            return;
        }
        const int N = actuel->longueur();
        if (neuf.load (std::memory_order_relaxed) || pos >= N)
            fondu = pos >= N ? 0.0f : fondu - pas;
        const float g = juce::jmax (0.0f, fondu) * gActuel;
        l[i] += g * hermite (actuel->audio.getReadPointer (0), N, pos);
        r[i] += g * hermite (actuel->audio.getReadPointer (1), N, pos);
        pos += actuel->sr / sr;
    }
    vue.store (actuel != nullptr && fondu > 0.0f ? pos / actuel->longueur() : -1.0, std::memory_order_relaxed);
}

// ---------------------------------------------------------------- ecoute
void Ecoute::donner (RenduPtr r)
{
    RenduPtr vieux;
    const juce::SpinLock::ScopedLockType e (echange);
    vieux = std::move (attente);
    attente = std::move (r);
    neuf = true;
}

void Ecoute::jouer (double debut, double fin, double d)
{
    zoneA = debut;
    zoneB = fin;
    depart = d;
    commander (true);
}

void Ecoute::commander (bool lecture) noexcept
{
    int c = commande.load();
    while (! commande.compare_exchange_weak (c, lecture ? (c | 1) + 2 : (c + 2) & ~1)) {}
}

void Ecoute::rendre (float* l, float* r, int n) noexcept
{
    if (neuf && melange >= 1.0f)
    {
        const juce::SpinLock::ScopedTryLockType e (echange);
        if (e.isLocked() && neuf)
        {
            // ancien est vide de sens ici (fondu fini) : il repart vers le fil message par `attente`
            std::swap (ancien, actuel);
            std::swap (actuel, attente);
            neuf = false;
            melange = ancien != nullptr && gain > 0.0f ? 0.0f : 1.0f;
        }
    }
    if (actuel == nullptr)
        return;
    const int o = commande.load();
    if (o != vu && (gain <= 0.0f || (o & 1) == 0))
    {
        vu = o;
        if ((o & 1) != 0)
            pos = depart.load() * actuel->duree * actuel->sr;
    }
    const bool vers = (o & 1) != 0 && vu == o;
    if (! vers && gain <= 0.0f)
    {
        vue.store (-1.0, std::memory_order_relaxed);
        return;
    }
    const double D = actuel->duree * actuel->sr, a = zoneA.load() * D, b = zoneB.load() >= 1.0 ? (double) actuel->son.getNumSamples() : zoneB.load() * D;
    const double finBoucle = juce::jmin (D, zoneB.load() * D);
    const float pas = 1.0f / (float) (0.006 * actuel->sr);
    auto lire = [this] (const Rendu* q, int c) noexcept
    {
        const int i = (int) pos;
        return q != nullptr && i >= 0 && i < q->son.getNumSamples() ? q->son.getSample (c, i) : 0.0f;
    };
    for (int i = 0; i < n; ++i)
    {
        gain = vers ? juce::jmin (1.0f, gain + pas) : juce::jmax (0.0f, gain - pas);
        if (melange < 1.0f)
            melange = juce::jmin (1.0f, melange + pas);
        float g = gain;
        const bool enBoucle = boucle.load (std::memory_order_relaxed) && finBoucle > a + 64;
        const double fin = enBoucle ? finBoucle : b;
        g *= (float) juce::jlimit (0.0, 1.0, (fin - pos) * pas); // bord de zone : pas de clic
        if (enBoucle)
            g *= (float) juce::jlimit (0.0, 1.0, (pos - a + 1.0) * pas);
        l[i] += g * (lire (actuel.get(), 0) * melange + (melange < 1.0f ? lire (ancien.get(), 0) * (1.0f - melange) : 0.0f));
        r[i] += g * (lire (actuel.get(), 1) * melange + (melange < 1.0f ? lire (ancien.get(), 1) * (1.0f - melange) : 0.0f));
        pos += 1.0;
        if (pos >= fin)
        {
            if (enBoucle)
                pos = a;
            else
            {
                if (int mien = o; vers && ! commande.compare_exchange_strong (mien, o & ~1)) {} // un nouvel ordre est arrive : il attend le bloc suivant
                gain = 0.0f;
                vue.store (-1.0, std::memory_order_relaxed);
                return;
            }
        }
    }
    vue.store (vers ? pos / actuel->sr : -1.0, std::memory_order_relaxed);
}
} // namespace transi
