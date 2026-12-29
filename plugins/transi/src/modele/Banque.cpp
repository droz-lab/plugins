#include "Banque.h"
#include <TransiUsine.h>

namespace transi
{
static juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

const std::vector<Banque::Entree>& Banque::usine()
{
    static const std::vector<Entree> e {
        { "terrain-voiture-velo-1", fr ("Voiture et vélo 1"), "Terrain" },
        { "terrain-voiture-velo-2", fr ("Voiture et vélo 2"), "Terrain" },
        { "terrain-voiture-velo-3", fr ("Voiture et vélo 3"), "Terrain" },
        { "texture-plastique", "Plastique", "Textures" },
        { "texture-souffle-plastique", "Souffle de plastique", "Textures" },
        { "texture-grains", "Grains", "Textures" },
        { "texture-metal", fr ("Métal qui tinte"), "Textures" },
        { "synth-cymbale", "Cymbale", fr ("Synthèse") },
        { "synth-nappe", "Nappe", fr ("Synthèse") },
        { "synth-vent", "Vent", fr ("Synthèse") },
    };
    return e;
}

Banque::Banque() { formats.registerBasicFormats(); }

static bool lireFlux (juce::AudioFormatReader& r, juce::AudioBuffer<float>& a, double& sr)
{
    sr = r.sampleRate;
    if (! (sr >= 4000.0 && sr <= 400000.0) || r.lengthInSamples < 8 || r.numChannels < 1)
        return false;
    const int n = (int) juce::jmin ((double) r.lengthInSamples, Banque::maxSecondes * sr);
    a.setSize (2, n);
    a.clear();
    if (! r.read (&a, 0, n, 0, true, true))
        return false;
    if (r.numChannels == 1)
        a.copyFrom (1, 0, a, 0, 0, n);
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < n; ++i)
            if (! std::isfinite (a.getSample (c, i)))
                a.setSample (c, i, 0.0f);
    return true;
}

float Son::crete (double a, double b) const noexcept
{
    const int n = (int) fines.size(), i0 = juce::jlimit (0, n - 1, (int) (a * n)), i1 = juce::jlimit (i0, n - 1, (int) (b * n));
    float m = 0;
    for (int i = i0; i <= i1; ++i)
        m = juce::jmax (m, fines[(size_t) i]);
    return m;
}

SonPtr Banque::ranger (const juce::String& id, const juce::String& nom, juce::AudioBuffer<float>&& a, double sr)
{
    auto s = std::make_shared<Son>();
    s->id = id;
    s->nom = nom;
    s->audio = std::move (a);
    s->sr = sr;
    const int n = s->longueur();
    s->mono.resize ((size_t) n);
    const auto *l = s->audio.getReadPointer (0), *r = s->audio.getReadPointer (1);
    for (int i = 0; i < n; ++i)
        s->mono[(size_t) i] = 0.5f * (l[i] + r[i]);
    auto dessin = [&] (std::vector<float>& v, int N)
    {
        v.assign ((size_t) N, 0.0f);
        float maxi = 1.0e-6f;
        for (int i = 0; i < N; ++i)
        {
            const int a0 = (int) ((juce::int64) i * n / N), a1 = juce::jmax (a0 + 1, (int) ((juce::int64) (i + 1) * n / N));
            v[(size_t) i] = s->audio.getMagnitude (a0, juce::jmin (a1, n) - a0);
            maxi = juce::jmax (maxi, v[(size_t) i]);
        }
        for (auto& x : v)
            x /= maxi;
    };
    dessin (s->cretes, 600);
    dessin (s->fines, juce::jlimit (1, juce::jmax (1, n), (int) (s->secondes() / 0.003)));
    const juce::ScopedLock sl (verrou);
    sons[id] = s;
    return s;
}

SonPtr Banque::son (const juce::String& id)
{
    {
        const juce::ScopedLock sl (verrou);
        if (auto it = sons.find (id); it != sons.end())
            return it->second;
    }
    for (const auto& e : usine())
        if (e.id == id)
            for (int i = 0; i < TransiUsine::namedResourceListSize; ++i)
                if (id + ".flac" == TransiUsine::originalFilenames[i])
                {
                    int taille = 0;
                    const auto* d = TransiUsine::getNamedResource (TransiUsine::namedResourceList[i], taille);
                    juce::AudioBuffer<float> a;
                    double sr = 0;
                    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (std::make_unique<juce::MemoryInputStream> (d, (size_t) taille, false)));
                    if (r != nullptr && lireFlux (*r, a, sr))
                        return ranger (id, e.nom, std::move (a), sr);
                }
    return nullptr;
}

juce::String Banque::nomDe (const juce::String& id) const
{
    for (const auto& e : usine())
        if (e.id == id)
            return e.nom;
    const juce::ScopedLock sl (verrou);
    const auto it = sons.find (id);
    return it != sons.end() ? it->second->nom : juce::String();
}

std::vector<Banque::Entree> Banque::charges() const
{
    const juce::ScopedLock sl (verrou);
    std::vector<Entree> v;
    for (const auto& [id, s] : sons)
        if (id.startsWith ("perso-"))
            v.push_back ({ id, s->nom, fr ("Tes samples") });
    return v;
}

juce::StringArray Banque::tous() const
{
    juce::StringArray a;
    for (const auto& e : usine())
        a.add (e.id);
    for (const auto& e : charges())
        a.add (e.id);
    return a;
}

juce::String Banque::charger (const juce::File& f, juce::String& erreur)
{
    std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
    juce::AudioBuffer<float> a;
    double sr = 0;
    if (r == nullptr || ! lireFlux (*r, a, sr))
    {
        erreur = "Fichier illisible : " + f.getFileName() + " (formats lus : WAV, AIFF, FLAC, MP3)";
        return {};
    }
    if ((double) r->lengthInSamples > maxSecondes * sr)
        erreur = fr ("Seule la première minute est gardée : ") + f.getFileName();
    juce::uint64 h = 1469598103934665603ull;
    for (int c = 0; c < 2; ++c)
    {
        const auto* p = reinterpret_cast<const juce::uint8*> (a.getReadPointer (c));
        for (size_t i = 0; i < (size_t) a.getNumSamples() * sizeof (float); ++i)
            h = (h ^ p[i]) * 1099511628211ull;
    }
    const auto id = "perso-" + juce::String::toHexString ((juce::int64) h);
    ranger (id, f.getFileNameWithoutExtension().substring (0, 60), std::move (a), sr);
    return id;
}

juce::ValueTree Banque::versArbre (const juce::StringArray& utiles) const
{
    juce::ValueTree t ("SONS");
    const juce::ScopedLock sl (verrou);
    for (const auto& id : utiles)
    {
        const auto it = sons.find (id);
        if (it == sons.end() || ! id.startsWith ("perso-"))
            continue;
        auto& texte = flacs[id];
        if (texte.isEmpty())
        {
            juce::MemoryBlock bloc;
            juce::FlacAudioFormat flac;
            std::unique_ptr<juce::OutputStream> flux = std::make_unique<juce::MemoryOutputStream> (bloc, false);
            // FLAC n'accepte que certaines frequences : la vraie est gardee a cote
            const double sr = flac.getPossibleSampleRates().contains ((int) it->second->sr) ? it->second->sr : 48000.0;
            // Le FLAC est a virgule fixe : un son au-dessus de 0 dBFS serait ecrete, on garde donc son gain a part
            juce::AudioBuffer<float> a (it->second->audio);
            a.applyGain (1.0f / juce::jmax (1.0f, a.getMagnitude (0, a.getNumSamples())));
            if (auto w = flac.createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24).withQualityOptionIndex (5)))
                w->writeFromAudioSampleBuffer (a, 0, a.getNumSamples());
            texte = bloc.toBase64Encoding();
        }
        juce::ValueTree s ("SON");
        s.setProperty ("id", id, nullptr);
        s.setProperty ("nom", it->second->nom, nullptr);
        s.setProperty ("sr", it->second->sr, nullptr);
        s.setProperty ("gain", juce::jmax (1.0f, it->second->audio.getMagnitude (0, it->second->longueur())), nullptr);
        s.setProperty ("flac", texte, nullptr);
        t.appendChild (s, nullptr);
    }
    return t;
}

void Banque::depuisArbre (const juce::ValueTree& t)
{
    for (const auto& s : t)
    {
        const auto id = s["id"].toString();
        {
            const juce::ScopedLock sl (verrou);
            if (! id.startsWith ("perso-") || sons.count (id) > 0)
                continue;
        }
        juce::MemoryBlock bloc;
        if (! bloc.fromBase64Encoding (s["flac"].toString()))
            continue;
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (std::make_unique<juce::MemoryInputStream> (bloc, false)));
        juce::AudioBuffer<float> a;
        double sr = 0;
        if (r == nullptr || ! lireFlux (*r, a, sr))
            continue;
        if (const double vrai = s["sr"]; vrai >= 4000.0 && vrai <= 400000.0)
            sr = vrai;
        a.applyGain (juce::jlimit (1.0f, 100.0f, (float) s.getProperty ("gain", 1.0f)));
        ranger (id, s["nom"].toString(), std::move (a), sr);
        const juce::ScopedLock sl (verrou);
        flacs[id] = s["flac"].toString();
    }
}
} // namespace transi
