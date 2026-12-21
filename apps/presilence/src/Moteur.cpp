#include "Moteur.h"

#if defined(_WIN32) && ! defined(NOMINMAX)
 #define NOMINMAX // r8brain inclut windows.h : sans ca, ses macros min/max cassent std::min
#endif
#include <CDSPResampler.h>

#include <cmath>
#include <cstring>
#include <deque>
#include <vector>

namespace presilence
{
juce::String fr (const char* texte) { return juce::String::fromUTF8 (texte); }

namespace
{
constexpr int bloc = 32768;

juce::String etiquetteFrequence (double f)
{
    // 44100 -> 44k1, 48000 -> 48k, 88200 -> 88k2, 96000 -> 96k
    const auto k = (int) std::floor (f / 1000.0);
    const auto reste = (int) std::lround ((f - k * 1000.0) / 100.0);
    return juce::String (k) + "k" + (reste > 0 ? juce::String (reste) : juce::String());
}

float enFlottant (int bits)
{
    float f;
    std::memcpy (&f, &bits, sizeof f);
    return f;
}

int enEntier (float f)
{
    int bits;
    std::memcpy (&bits, &f, sizeof bits);
    return bits;
}

std::unordered_map<juce::String, juce::String> metadonnees (const juce::StringPairArray& valeurs)
{
    std::unordered_map<juce::String, juce::String> m;
    for (int i = 0; i < valeurs.size(); ++i)
        m[valeurs.getAllKeys()[i]] = valeurs.getAllValues()[i];
    return m;
}

struct Format
{
    double frequence = 0.0;
    int bits = 0;
    bool flottant = false;
};

Format formatSortie (const Reglages& r, const Format& entree)
{
    Format f;
    f.frequence = r.frequence > 0.0 ? r.frequence : entree.frequence;
    if (r.resolution == 0)
    {
        f.bits = entree.bits;
        f.flottant = entree.flottant;
    }
    else
    {
        f.bits = r.resolution;
        f.flottant = r.resolution == 32;
    }
    return f;
}

// Ecrit les echantillons convertis : flottant tel quel, entier avec dither TPDF eventuel et ecretage compte.
class Quantifieur
{
public:
    Quantifieur (const Format& f, bool dither) : format (f), avecDither (dither), alea (0x44524f5a) {}

    int convertir (double v)
    {
        if (format.flottant)
            return enEntier ((float) v);

        const double echelle = std::ldexp (1.0, format.bits - 1);
        double y = v * echelle;
        if (avecDither)
            y += (double) alea.nextFloat() - (double) alea.nextFloat(); // TPDF, +-1 LSB
        auto q = (juce::int64) std::llround (y);
        const auto haut = (juce::int64) echelle - 1;
        const auto bas = -(juce::int64) echelle;
        if (q > haut) { q = haut; ++ecretes; }
        else if (q < bas) { q = bas; ++ecretes; }
        return (int) (q * (juce::int64) 1 << (32 - format.bits)); // aligne a gauche, convention JUCE
    }

    juce::int64 ecretes = 0;

private:
    Format format;
    bool avecDither;
    juce::Random alea; // seme : meme fichier, meme sortie
};
} // namespace

juce::File fichierSortie (const juce::File& entree, const Reglages& r, double frequenceEntree, int resolutionEntree)
{
    const Format e { frequenceEntree, resolutionEntree == 32 ? 32 : resolutionEntree, false };
    auto nom = entree.getFileNameWithoutExtension() + "_pre" + juce::String (r.silenceMs) + "ms";
    const bool changeFrequence = r.frequence > 0.0 && ! juce::exactlyEqual (r.frequence, frequenceEntree);
    const bool changeResolution = r.resolution != 0 && r.resolution != resolutionEntree;
    if (changeFrequence || changeResolution)
    {
        const auto f = formatSortie (r, e);
        nom << "_" << etiquetteFrequence (f.frequence) << "_" << (r.resolution == 32 ? juce::String ("32f") : juce::String (f.bits) + "b");
    }

    auto fichier = entree.getSiblingFile (nom + ".wav");
    for (int n = 2; fichier.exists(); ++n)
        fichier = entree.getSiblingFile (nom + "_" + juce::String (n) + ".wav");
    return fichier;
}

Resultat traiter (const juce::File& entree, const Reglages& reglages, const std::atomic<bool>* stop,
                  const std::function<void (float)>& progres)
{
    Resultat res;
    auto r = reglages;
    r.silenceMs = juce::jlimit (0, silenceMax, r.silenceMs);

    if (! entree.existsAsFile() || ! entree.hasFileExtension ("wav;wave"))
    {
        res.message = entree.getFileName() + fr (" : pas un fichier WAV, ignoré");
        return res;
    }

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> lecteur (wav.createReaderFor (entree.createInputStream().release(), true));
    if (lecteur == nullptr)
    {
        res.message = entree.getFileName() + fr (" : WAV illisible, ignoré");
        return res;
    }
    if (lecteur->lengthInSamples <= 0 || lecteur->numChannels == 0)
    {
        res.message = entree.getFileName() + fr (" : fichier vide, ignoré");
        return res;
    }

    const Format e { lecteur->sampleRate, (int) lecteur->bitsPerSample, lecteur->usesFloatingPointData };
    const Format s = formatSortie (r, e);
    const int canaux = (int) lecteur->numChannels;
    const auto longueur = lecteur->lengthInSamples;
    const bool reechantillonne = ! juce::exactlyEqual (s.frequence, e.frequence);

    // Sans conversion, les echantillons sont recopies tels quels (verifie bit a bit par l'essai).
    const bool exact = ! reechantillonne
                       && (s.flottant ? (e.flottant || e.bits <= 24)
                                      : (! e.flottant && s.bits >= e.bits));
    res.dithere = ! exact && ! s.flottant && r.dither;
    res.frequenceSortie = s.frequence;
    res.resolutionSortie = s.bits;
    res.zeros = (juce::int64) std::llround (r.silenceMs * s.frequence / 1000.0);
    const auto longueurSortie = reechantillonne ? (juce::int64) std::llround ((double) longueur * s.frequence / e.frequence) : longueur;

    res.sortie = fichierSortie (entree, r, e.frequence, e.flottant ? 32 : e.bits);

    std::unique_ptr<juce::OutputStream> flux = std::make_unique<juce::FileOutputStream> (res.sortie);
    if (! static_cast<juce::FileOutputStream*> (flux.get())->openedOk())
    {
        res.message = res.sortie.getFileName() + fr (" : impossible d'écrire ici");
        return res;
    }
    auto options = juce::AudioFormatWriterOptions {}
                       .withSampleRate (s.frequence)
                       .withNumChannels (canaux)
                       .withBitsPerSample (s.bits)
                       .withSampleFormat (s.flottant ? juce::AudioFormatWriterOptions::SampleFormat::floatingPoint
                                                     : juce::AudioFormatWriterOptions::SampleFormat::integral)
                       .withMetadataValues (metadonnees (lecteur->metadataValues));
    if (const auto disposition = lecteur->getChannelLayout(); disposition.size() == canaux)
        options = options.withChannelLayout (disposition);
    auto ecrivain = wav.createWriterFor (flux, options);
    if (ecrivain == nullptr)
    {
        res.sortie.deleteFile();
        res.message = res.sortie.getFileName() + fr (" : format de sortie refusé");
        return res;
    }

    // Tampons alloues une fois.
    std::vector<std::vector<int>> brut ((size_t) canaux, std::vector<int> ((size_t) bloc));
    std::vector<int*> ptrBrut;
    std::vector<const int*> ptrSortie;
    for (auto& c : brut)
    {
        ptrBrut.push_back (c.data());
        ptrSortie.push_back (c.data());
    }

    auto arrete = [&] { return stop != nullptr && stop->load(); };
    auto abandonner = [&] (const juce::String& message)
    {
        ecrivain.reset();
        res.sortie.deleteFile();
        res.message = message;
        return res;
    };

    // 1. Le silence : zero exact (le zero entier et le zero flottant ont les memes bits).
    for (auto& c : brut)
        std::fill (c.begin(), c.end(), 0);
    for (auto reste = res.zeros; reste > 0;)
    {
        const int n = (int) juce::jmin<juce::int64> (reste, bloc);
        if (! ecrivain->write (ptrSortie.data(), n))
            return abandonner (res.sortie.getFileName() + fr (" : écriture impossible (disque plein ?)"));
        reste -= n;
    }

    // 2. L'audio.
    const double versDouble = 1.0 / 2147483648.0;
    Quantifieur quantifieur (s, res.dithere);
    juce::int64 lus = 0;

    if (exact)
    {
        while (lus < longueur)
        {
            if (arrete())
                return abandonner (fr ("Arrêté : ") + entree.getFileName());
            const int n = (int) juce::jmin<juce::int64> (longueur - lus, bloc);
            if (! lecteur->read (ptrBrut.data(), canaux, lus, n, false))
                return abandonner (entree.getFileName() + fr (" : lecture interrompue"));
            if (s.flottant && ! e.flottant)
                for (auto& c : brut)
                    for (int i = 0; i < n; ++i)
                        c[(size_t) i] = enEntier ((float) (c[(size_t) i] * versDouble));
            if (! ecrivain->write (ptrSortie.data(), n))
                return abandonner (res.sortie.getFileName() + fr (" : écriture impossible (disque plein ?)"));
            lus += n;
            if (progres)
                progres ((float) lus / (float) longueur);
        }
    }
    else
    {
        std::vector<std::unique_ptr<r8b::CDSPResampler24>> reech;
        if (reechantillonne)
            for (int c = 0; c < canaux; ++c)
                reech.push_back (std::make_unique<r8b::CDSPResampler24> (e.frequence, s.frequence, bloc));

        std::vector<std::vector<double>> entreeD ((size_t) canaux, std::vector<double> ((size_t) bloc));
        std::vector<std::deque<double>> attente ((size_t) canaux);
        juce::int64 ecrits = 0;

        auto vider = [&] (bool tout) -> bool
        {
            // Ecrit ce qui attend, par blocs, sans depasser la longueur de sortie.
            while (! attente[0].empty() && ecrits < longueurSortie)
            {
                const int n = (int) juce::jmin<juce::int64> ((juce::int64) attente[0].size(), (juce::int64) bloc, longueurSortie - ecrits);
                if (n < bloc && ! tout)
                    return true;
                for (int c = 0; c < canaux; ++c)
                {
                    auto& a = attente[(size_t) c];
                    for (int i = 0; i < n; ++i)
                    {
                        brut[(size_t) c][(size_t) i] = quantifieur.convertir (a.front());
                        a.pop_front();
                    }
                }
                if (! ecrivain->write (ptrSortie.data(), n))
                    return false;
                ecrits += n;
            }
            return true;
        };

        while (ecrits < longueurSortie)
        {
            if (arrete())
                return abandonner (fr ("Arrêté : ") + entree.getFileName());
            const int n = (int) juce::jmin<juce::int64> (juce::jmax<juce::int64> (longueur - lus, 0), bloc);
            if (n > 0 && ! lecteur->read (ptrBrut.data(), canaux, lus, n, false))
                return abandonner (entree.getFileName() + fr (" : lecture interrompue"));

            for (int c = 0; c < canaux; ++c)
            {
                auto& d = entreeD[(size_t) c];
                const auto& b = brut[(size_t) c];
                for (int i = 0; i < n; ++i)
                    d[(size_t) i] = e.flottant ? (double) enFlottant (b[(size_t) i]) : b[(size_t) i] * versDouble;

                if (reechantillonne)
                {
                    // Apres la fin du fichier : des zeros, pour vider le filtre (son retard est deja compense par r8brain).
                    const int aDonner = n > 0 ? n : bloc;
                    if (n == 0)
                        std::fill (d.begin(), d.end(), 0.0);
                    double* sortieR = nullptr;
                    const int produits = reech[(size_t) c]->process (d.data(), aDonner, sortieR);
                    attente[(size_t) c].insert (attente[(size_t) c].end(), sortieR, sortieR + produits);
                }
                else
                {
                    attente[(size_t) c].insert (attente[(size_t) c].end(), d.begin(), d.begin() + n);
                }
            }
            lus += n;

            if (! vider (lus >= longueur))
                return abandonner (res.sortie.getFileName() + fr (" : écriture impossible (disque plein ?)"));
            if (! reechantillonne && lus >= longueur)
                break;
            if (progres)
                progres ((float) juce::jmin (1.0, (double) ecrits / (double) longueurSortie));
        }
        res.ecretes = quantifieur.ecretes;
    }

    ecrivain.reset(); // ferme le fichier
    if (progres)
        progres (1.0f);

    res.ok = true;
    res.message = res.sortie.getFileName() + " : " + juce::String (r.silenceMs) + fr (" ms ajoutées");
    if (res.ecretes > 0)
        res.message << fr (" · attention, ") << juce::String (res.ecretes) << fr (" échantillons écrêtés");
    return res;
}
} // namespace presilence
