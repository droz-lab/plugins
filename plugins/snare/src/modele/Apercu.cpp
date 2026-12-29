#include "modele/Apercu.h"

namespace snare
{
juce::AudioBuffer<float> rendreSnare (const Params& p, const Modele& m, const ReglagesMaster& r, double sr, int n,
                                      bool jusquAuSilence, bool avecMaster, const std::atomic<std::uint64_t>* annule,
                                      std::uint64_t generation)
{
    auto mot = std::make_unique<Moteur>();
    auto chaine = std::make_unique<ChaineMaster>();
    Params q = p;
    q.queues = false;
    mot->prepare (sr);
    mot->setParams (q);
    mot->setModele (m);
    mot->caler();
    chaine->prepare (sr, 256);
    chaine->caler (r);
    OptionsCoup c;
    c.velocite = 1.0f;
    c.variations = false;
    mot->declencher (c);
    if (avecMaster)
    {
        // retard du limiteur a anticipation : on jette ses premiers echantillons, le coup commence a zero
        float a[256], b[256];
        for (int reste = chaine->latence(); reste > 0;)
        {
            const int k = std::min (256, reste);
            mot->rendre (a, b, k);
            chaine->traiter (a, b, k, r);
            reste -= k;
        }
    }

    const int maxi = jusquAuSilence ? static_cast<int> (dureeMaxCoup * sr) : n;
    juce::AudioBuffer<float> out (2, maxi);
    out.clear();
    int pos = 0, calme = 0;
    const int calmeVoulu = static_cast<int> (0.1 * sr);
    while (pos < maxi)
    {
        if (annule != nullptr && annule->load (std::memory_order_relaxed) != generation)
            return {};
        const int k = std::min (256, maxi - pos);
        float* L = out.getWritePointer (0, pos);
        float* R = out.getWritePointer (1, pos);
        mot->rendre (L, R, k);
        if (avecMaster)
            chaine->traiter (L, R, k, r);
        pos += k;
        if (jusquAuSilence)
        {
            const float crete = std::max (out.getMagnitude (0, pos - k, k), out.getMagnitude (1, pos - k, k));
            calme = (! mot->actif() && crete < 3.2e-5f) ? calme + k : 0; // -90 dBFS
            if (calme >= calmeVoulu)
                break;
        }
    }
    if (pos < maxi)
        out.setSize (2, std::max (1, pos - calme + std::min (calme, static_cast<int> (0.01 * sr))), true);
    return out;
}

void retirerSilenceDebut (juce::AudioBuffer<float>& b)
{
    int debut = 0;
    const int n = b.getNumSamples();
    while (debut < n && std::abs (b.getSample (0, debut)) < 1.0e-4f && (b.getNumChannels() < 2 || std::abs (b.getSample (1, debut)) < 1.0e-4f))
        ++debut;
    if (debut == 0 || debut >= n)
        return;
    juce::AudioBuffer<float> c (b.getNumChannels(), n - debut);
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        c.copyFrom (ch, 0, b, ch, debut, n - debut);
    b = std::move (c);
}

//==============================================================================
Apercu::Apercu() : juce::Thread ("Droz Snare apercu") { startThread (juce::Thread::Priority::low); }

Apercu::~Apercu()
{
    signalThreadShouldExit();
    generation.fetch_add (1);
    reveil.signal();
    stopThread (4000);
}

void Apercu::demander (const Params& p, const Modele& m, const ReglagesMaster& r, double sr, std::vector<EchPtr> retenus)
{
    auto d = std::make_unique<Demande>();
    d->p = p;
    d->m = m;
    d->r = r;
    d->sr = sr;
    d->retenus = std::move (retenus);
    {
        std::lock_guard<std::mutex> l (verrou);
        enAttente = std::move (d);
    }
    generation.fetch_add (1); // annule le calcul en cours : un geste plus recent l'a depasse
    reveil.signal();
}

std::shared_ptr<const ResultatApercu> Apercu::resultat() const
{
    std::lock_guard<std::mutex> l (verrou);
    return dernier;
}

double Apercu::duree (const Params& p, const Modele& m)
{
    double fin = dureeS;
    for (int k = 0; k < nbSamples; ++k)
    {
        const auto& ml = m.l[k];
        if (ml.ech == nullptr || ml.ech->sr <= 0.0)
            continue;
        const double rate = std::exp2 (static_cast<double> (p.l[k].pitch + p.pitchMaster) / 12.0);
        const double ms = ml.duree > 0.0f ? ml.duree
                                          : std::max (0, ml.ech->taille() - ml.ech->transitoire - ml.defil) / ml.ech->sr * 1000.0 / rate;
        const double decal = p.parts ? std::max (0.0f, p.l[k].decal) : 0.0;
        fin = std::max (fin, (decal + ms) * 0.001 + 0.15);
    }
    return std::min (fin, dureeMaxS);
}

void Apercu::run()
{
    while (! threadShouldExit())
    {
        reveil.wait (200);
        std::unique_ptr<Demande> d;
        {
            std::lock_guard<std::mutex> l (verrou);
            d = std::move (enAttente);
        }
        if (d == nullptr)
            continue;
        const auto gen = generation.load();
        const int n = static_cast<int> (duree (d->p, d->m) * d->sr);
        auto res = std::make_shared<ResultatApercu>();
        res->sr = d->sr;
        res->generation = gen;

        // d'abord le resultat complet (ce qu'on regarde), publie tout de suite ; puis les traits des layers
        auto mix = rendreSnare (d->p, d->m, d->r, d->sr, n, false, true, &generation, gen);
        if (mix.getNumSamples() == 0 || threadShouldExit())
            continue;
        res->mix.resize (static_cast<size_t> (n));
        for (int i = 0; i < n; ++i)
        {
            res->mix[static_cast<size_t> (i)] = 0.5f * (mix.getSample (0, i) + mix.getSample (1, i));
            res->crete = std::max (res->crete, std::abs (res->mix[static_cast<size_t> (i)]));
        }
        {
            std::lock_guard<std::mutex> l (verrou);
            if (dernier != nullptr)
                for (int k = 0; k < nbLayers; ++k)
                    res->traces[k] = dernier->traces[k];
            dernier = res;
        }
        auto complet = std::make_shared<ResultatApercu> (*res);
        bool annule = false;
        for (int k = 0; k < nbLayers && ! annule; ++k)
        {
            complet->traces[k].clear();
            const auto& l = d->p.l[k];
            if (! l.on || (k != idxSynth && d->m.l[k].ech == nullptr))
                continue;
            std::vector<float> L (static_cast<size_t> (n)), R (L.size());
            OptionsRendu o;
            o.seulLayer = k;
            o.forcerActif = true;
            Moteur::rendreCoup (d->p, d->m, d->sr, n, L.data(), R.data(), o);
            for (size_t i = 0; i < L.size(); ++i)
                L[i] = 0.5f * (L[i] + R[i]);
            complet->traces[k] = std::move (L);
            annule = generation.load() != gen || threadShouldExit();
        }
        if (! annule)
        {
            std::lock_guard<std::mutex> l (verrou);
            dernier = complet;
        }
    }
}
} // namespace snare
