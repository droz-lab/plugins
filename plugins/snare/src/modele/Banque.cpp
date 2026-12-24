#include "modele/Banque.h"

namespace snare
{
namespace
{
juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
} // namespace

Decodeur::Decodeur() { manager.registerBasicFormats(); }

std::uint64_t Decodeur::empreinte (const Echantillon& e)
{
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h] (const void* p, size_t n) {
        const auto* b = static_cast<const unsigned char*> (p);
        for (size_t i = 0; i < n; ++i)
        {
            h ^= b[i];
            h *= 1099511628211ull;
        }
    };
    mix (e.g.data(), e.g.size() * sizeof (float));
    mix (e.d.data(), e.d.size() * sizeof (float));
    mix (&e.sr, sizeof (e.sr));
    return h;
}

EchPtr Decodeur::finir (std::unique_ptr<Echantillon> e)
{
    analyserEchantillon (*e);
    e->empreinte = empreinte (*e);
    return EchPtr (std::move (e));
}

Chargement Decodeur::lire (std::unique_ptr<juce::AudioFormatReader> r, const juce::String& nom, const juce::String& chemin)
{
    if (r == nullptr)
        return { nullptr, fr ("Fichier illisible : ") + nom + fr (" (formats lus : WAV, AIFF, FLAC, MP3)") };
    if (r->sampleRate < 8000.0 || r->sampleRate > 384000.0 || r->lengthInSamples <= 0)
        return { nullptr, fr ("Fichier vide ou fréquence inconnue : ") + nom };
    if (static_cast<double> (r->lengthInSamples) / r->sampleRate > dureeMax + 0.01)
        return { nullptr, nom + fr (" dure plus de 10 s : trop long pour un sample de snare") };
    const int n = static_cast<int> (r->lengthInSamples);
    const int canaux = static_cast<int> (std::min (2u, r->numChannels));
    juce::AudioBuffer<float> b (canaux, n);
    if (! r->read (&b, 0, n, 0, true, canaux > 1))
        return { nullptr, fr ("Lecture interrompue : ") + nom };
    auto e = std::make_unique<Echantillon>();
    e->sr = r->sampleRate;
    e->g.assign (b.getReadPointer (0), b.getReadPointer (0) + n);
    if (canaux > 1)
    {
        // un stereo dont les deux canaux sont identiques est garde en mono
        bool pareil = true;
        for (int i = 0; i < n && pareil; ++i)
            pareil = b.getSample (0, i) == b.getSample (1, i);
        if (! pareil)
            e->d.assign (b.getReadPointer (1), b.getReadPointer (1) + n);
    }
    for (auto* c : { &e->g, &e->d })
        for (float& x : *c)
            if (! std::isfinite (x))
                x = 0.0f;
    e->nom = nom.toStdString();
    e->chemin = chemin.toStdString();
    return { finir (std::move (e)), {} };
}

Chargement Decodeur::depuisFichier (const juce::File& f)
{
    if (! f.existsAsFile())
        return { nullptr, fr ("Fichier introuvable : ") + f.getFullPathName() };
    return lire (std::unique_ptr<juce::AudioFormatReader> (manager.createReaderFor (f)), f.getFileName(), f.getFullPathName());
}

Chargement Decodeur::depuisMemoire (const void* data, size_t taille, const juce::String& nom, const juce::String& chemin)
{
    auto flux = std::make_unique<juce::MemoryInputStream> (data, taille, false);
    return lire (std::unique_ptr<juce::AudioFormatReader> (manager.createReaderFor (std::move (flux))), nom, chemin);
}

EchPtr Decodeur::depuisTampon (const juce::AudioBuffer<float>& b, double sr, const juce::String& nom)
{
    auto e = std::make_unique<Echantillon>();
    e->sr = sr;
    const int n = std::min (b.getNumSamples(), static_cast<int> (dureeMax * sr));
    e->g.assign (b.getReadPointer (0), b.getReadPointer (0) + n);
    if (b.getNumChannels() > 1)
        e->d.assign (b.getReadPointer (1), b.getReadPointer (1) + n);
    e->nom = nom.toStdString();
    return finir (std::move (e));
}

juce::MemoryBlock Decodeur::versFlac (const Echantillon& e)
{
    {
        const juce::ScopedLock l (verrouCache);
        if (auto it = cacheFlac.find (e.empreinte); it != cacheFlac.end())
            return it->second;
    }
    juce::MemoryBlock bloc;
    {
        auto flux = std::make_unique<juce::MemoryOutputStream> (bloc, false);
        juce::FlacAudioFormat flac;
        const int canaux = e.stereo() ? 2 : 1;
        // FLAC n'accepte que certaines frequences : on garde la vraie a cote, dans l'etat
        const double srFlac = flac.getPossibleSampleRates().contains (static_cast<int> (e.sr)) ? e.sr : 48000.0;
        std::unique_ptr<juce::AudioFormatWriter> w (flac.createWriterFor (flux.get(), srFlac, static_cast<unsigned> (canaux), 24, {}, 5));
        if (w == nullptr)
            return {};
        flux.release(); // appartient maintenant au writer
        const float* ch[2] { e.g.data(), e.stereo() ? e.d.data() : nullptr };
        w->writeFromFloatArrays (ch, canaux, e.taille());
    }
    const juce::ScopedLock l (verrouCache);
    cacheFlac[e.empreinte] = bloc;
    return bloc;
}

Chargement Decodeur::depuisFlac (const juce::MemoryBlock& data, const juce::String& nom, const juce::String& chemin, double srVrai)
{
    auto c = depuisMemoire (data.getData(), data.getSize(), nom, chemin);
    if (c.ech != nullptr && srVrai > 1000.0 && std::abs (c.ech->sr - srVrai) > 0.5)
    {
        auto e = std::make_unique<Echantillon> (*c.ech);
        e->sr = srVrai;
        c.ech = finir (std::move (e));
    }
    if (c.ech != nullptr)
    {
        const juce::ScopedLock l (verrouCache);
        cacheFlac[c.ech->empreinte] = data;
    }
    return c;
}
} // namespace snare
