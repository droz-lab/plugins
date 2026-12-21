// Essai automatique de Droz Pre-Silence, sans fenetre (ctest).
//   presilence_essai <dossier de travail>
// Fabrique des WAV, les traite avec le moteur de l'appli, relit le resultat et compare. Code de sortie non nul au moindre ecart.

#include "Moteur.h"

#include <cmath>
#include <iostream>

using namespace presilence;

namespace
{
int echecs = 0;

void verifier (bool condition, const juce::String& quoi)
{
    std::cout << (condition ? "  ok    " : "  ECHEC ") << quoi << std::endl;
    if (! condition)
        ++echecs;
}

// Ecrit un WAV a partir d'une fonction (canal, indice) -> valeur dans [-1, 1].
juce::File fabriquer (const juce::File& dossier, const juce::String& nom, double frequence, int bits, bool flottant,
                      int canaux, int longueur, const std::function<double (int, int)>& signal)
{
    auto fichier = dossier.getChildFile (nom);
    fichier.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> flux = std::make_unique<juce::FileOutputStream> (fichier);
    auto ecrivain = wav.createWriterFor (flux, juce::AudioFormatWriterOptions {}
                                                   .withSampleRate (frequence)
                                                   .withNumChannels (canaux)
                                                   .withBitsPerSample (bits)
                                                   .withSampleFormat (flottant ? juce::AudioFormatWriterOptions::SampleFormat::floatingPoint
                                                                               : juce::AudioFormatWriterOptions::SampleFormat::integral)
                                                   .withMetadata (juce::WavAudioFormat::bwavDescription, "essai"));
    std::vector<std::vector<int>> d ((size_t) canaux, std::vector<int> ((size_t) longueur));
    std::vector<const int*> p;
    for (int c = 0; c < canaux; ++c)
    {
        for (int i = 0; i < longueur; ++i)
        {
            const double v = signal (c, i);
            if (flottant)
            {
                const float f = (float) v;
                std::memcpy (&d[(size_t) c][(size_t) i], &f, sizeof f);
            }
            else
            {
                const double echelle = std::ldexp (1.0, bits - 1);
                auto q = (juce::int64) std::llround (v * echelle);
                q = juce::jlimit ((juce::int64) -echelle, (juce::int64) echelle - 1, q);
                d[(size_t) c][(size_t) i] = (int) (q << (32 - bits));
            }
        }
        p.push_back (d[(size_t) c].data());
    }
    ecrivain->write (p.data(), longueur);
    return fichier;
}

struct Lu
{
    double frequence = 0.0;
    int bits = 0;
    bool flottant = false;
    juce::int64 longueur = 0;
    std::vector<std::vector<int>> brut;
    juce::String description;

    double valeur (int c, juce::int64 i) const
    {
        const int b = brut[(size_t) c][(size_t) i];
        if (flottant)
        {
            float f;
            std::memcpy (&f, &b, sizeof f);
            return f;
        }
        return b / 2147483648.0;
    }
};

Lu lire (const juce::File& fichier)
{
    Lu l;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatReader> r (wav.createReaderFor (fichier.createInputStream().release(), true));
    if (r == nullptr)
        return l;
    l.frequence = r->sampleRate;
    l.bits = (int) r->bitsPerSample;
    l.flottant = r->usesFloatingPointData;
    l.longueur = r->lengthInSamples;
    l.description = r->metadataValues[juce::WavAudioFormat::bwavDescription];
    l.brut.assign (r->numChannels, std::vector<int> ((size_t) l.longueur));
    std::vector<int*> p;
    for (auto& c : l.brut)
        p.push_back (c.data());
    r->read (p.data(), (int) r->numChannels, 0, (int) l.longueur, false);
    return l;
}

bool zerosEnTete (const Lu& l, juce::int64 n)
{
    for (auto& c : l.brut)
        for (juce::int64 i = 0; i < n; ++i)
            if (c[(size_t) i] != 0)
                return false;
    return true;
}

double bruit (int c, int i)
{
    // Bruit pseudo-aleatoire deterministe, niveau eleve, pour attraper tout ecart d'un bit.
    juce::uint32 x = (juce::uint32) (i * 2654435761u) ^ (juce::uint32) (c * 40503u + 12345u);
    x ^= x >> 13;
    x *= 0x5bd1e995u;
    x ^= x >> 15;
    return ((double) x / 4294967295.0) * 1.8 - 0.9;
}

void essaiIdentique (const juce::File& dossier, const juce::String& nom, double f, int bits, bool flottant, Reglages r,
                     int bitsAttendus, bool flottantAttendu)
{
    std::cout << nom << std::endl;
    const int n = 50000;
    const auto source = fabriquer (dossier, nom + ".wav", f, bits, flottant, 2, n, bruit);
    const auto res = traiter (source, r);
    verifier (res.ok, "traite : " + res.message);
    const auto l = lire (res.sortie);
    const auto zeros = (juce::int64) std::llround (r.silenceMs * f / 1000.0);
    verifier (l.frequence == f, "frequence gardee");
    verifier (l.bits == bitsAttendus && l.flottant == flottantAttendu, "resolution " + juce::String (l.bits) + (l.flottant ? " flottant" : ""));
    verifier (l.longueur == n + zeros, "longueur = audio + " + juce::String (zeros) + " zeros");
    verifier (zerosEnTete (l, zeros), "silence a zero exact");
    verifier (! res.dithere, "pas de dither");
    verifier (l.description == "essai", "metadonnees recopiees");

    const auto origine = lire (source);
    bool pareil = true;
    for (int c = 0; c < 2 && pareil; ++c)
        for (int i = 0; i < n && pareil; ++i)
            pareil = origine.valeur (c, i) == l.valeur (c, zeros + i);
    verifier (pareil, "audio identique a l'echantillon pres");
}
} // namespace

int main (int argc, char** argv)
{
    // presilence_essai --fichier <wav> [frequence] [resolution] : traite un vrai fichier et donne la duree (mesure).
    if (argc > 2 && juce::String (argv[1]) == "--fichier")
    {
        Reglages r;
        r.frequence = argc > 3 ? juce::String (argv[3]).getDoubleValue() : 0.0;
        r.resolution = argc > 4 ? juce::String (argv[4]).getIntValue() : 0;
        const auto debut = juce::Time::getMillisecondCounterHiRes();
        const auto res = traiter (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]), r);
        std::cout << res.message << " en " << (juce::Time::getMillisecondCounterHiRes() - debut) / 1000.0 << " s" << std::endl;
        return res.ok ? 0 : 1;
    }

    const auto dossier = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "essai-presilence");
    dossier.deleteRecursively();
    dossier.createDirectory();

    Reglages defaut;
    essaiIdentique (dossier, "24b-48k", 48000.0, 24, false, defaut, 24, false);
    essaiIdentique (dossier, "24b-44k1", 44100.0, 24, false, defaut, 24, false);
    essaiIdentique (dossier, "16b-44k1", 44100.0, 16, false, defaut, 16, false);
    essaiIdentique (dossier, "32f-96k", 96000.0, 32, true, defaut, 32, true);
    {
        Reglages r;
        r.resolution = 24;
        r.silenceMs = 500;
        essaiIdentique (dossier, "16b-vers-24b", 44100.0, 16, false, r, 24, false);
        r.resolution = 32;
        r.silenceMs = 0;
        essaiIdentique (dossier, "24b-vers-32f", 48000.0, 24, false, r, 32, true);
    }

    // 48 kHz -> 44,1 kHz : un clic a 0,1 s doit retomber a 0,1 s, un sinus garde son niveau et sa frequence.
    {
        std::cout << "48k-vers-44k1" << std::endl;
        const int n = 48000;
        const auto source = fabriquer (dossier, "conversion.wav", 48000.0, 24, false, 2, n, [] (int c, int i)
        {
            if (c == 0)
                return i == 4800 ? 0.5 : 0.0;
            return 0.5 * std::sin (2.0 * juce::MathConstants<double>::pi * 1000.0 * i / 48000.0);
        });
        Reglages r;
        r.frequence = 44100.0;
        r.resolution = 24;
        r.dither = false;
        const auto res = traiter (source, r);
        verifier (res.ok, "traite : " + res.message);
        verifier (res.sortie.getFileName() == "conversion_pre200ms_44k1_24b.wav", "nom : " + res.sortie.getFileName());
        const auto l = lire (res.sortie);
        verifier (l.frequence == 44100.0 && l.bits == 24, "44,1 kHz 24 bits");
        verifier (l.longueur == 8820 + 44100, "longueur " + juce::String (l.longueur));
        verifier (zerosEnTete (l, 8820), "silence a zero exact");

        juce::int64 pic = 0;
        double max = 0.0;
        for (juce::int64 i = 0; i < l.longueur; ++i)
            if (std::abs (l.valeur (0, i)) > max)
            {
                max = std::abs (l.valeur (0, i));
                pic = i;
            }
        verifier (std::abs ((double) pic - (8820 + 4410)) <= 1, "clic au meme instant (echantillon " + juce::String (pic) + ")");

        double somme = 0.0;
        juce::int64 passages = 0;
        for (juce::int64 i = 8820 + 4410; i < 8820 + 39690; ++i)
        {
            somme += l.valeur (1, i) * l.valeur (1, i);
            if (l.valeur (1, i - 1) < 0.0 && l.valeur (1, i) >= 0.0)
                ++passages;
        }
        const double efficace = std::sqrt (somme / 35280.0);
        verifier (std::abs (juce::Decibels::gainToDecibels (efficace / (0.5 / std::sqrt (2.0)))) < 0.01,
                  "niveau du sinus garde (" + juce::String (juce::Decibels::gainToDecibels (efficace / (0.5 / std::sqrt (2.0))), 4) + " dB)");
        verifier (std::abs ((double) passages - 800.0) <= 1.0, "frequence du sinus gardee (" + juce::String (passages) + " periodes sur 0,8 s)");
    }

    // 24 -> 16 bits avec dither : reproductible, et le silence reste a zero.
    {
        std::cout << "24b-vers-16b-dither" << std::endl;
        const auto source = fabriquer (dossier, "dither.wav", 48000.0, 24, false, 1, 20000, [] (int, int i)
        { return 0.25 * std::sin (i * 0.01); });
        Reglages r;
        r.resolution = 16;
        const auto a = traiter (source, r);
        const auto b = traiter (source, r);
        verifier (a.ok && b.ok && a.dithere, "traite avec dither");
        verifier (b.sortie.getFileName() == "dither_pre200ms_48k_16b_2.wav", "pas d'ecrasement : " + b.sortie.getFileName());
        juce::MemoryBlock ma, mb;
        a.sortie.loadFileAsData (ma);
        b.sortie.loadFileAsData (mb);
        verifier (ma == mb, "meme entree, meme sortie");
        const auto l = lire (a.sortie);
        verifier (l.bits == 16 && zerosEnTete (l, 9600), "16 bits, silence a zero exact");
    }

    // Pics a 0 dBFS + reechantillonnage : ecretage compte, pas de valeur folle.
    {
        std::cout << "ecretage" << std::endl;
        const auto source = fabriquer (dossier, "carre.wav", 44100.0, 24, false, 1, 44100, [] (int, int i)
        { return (i / 50) % 2 == 0 ? 1.0 : -1.0; });
        Reglages r;
        r.frequence = 48000.0;
        const auto res = traiter (source, r);
        verifier (res.ok && res.ecretes > 0, "ecretes signales : " + juce::String (res.ecretes));
    }

    // Refus propres.
    {
        std::cout << "refus" << std::endl;
        auto texte = dossier.getChildFile ("pas-un-wav.txt");
        texte.replaceWithText ("bonjour");
        verifier (! traiter (texte, defaut).ok, "un .txt est refuse");
        auto faux = dossier.getChildFile ("faux.wav");
        faux.replaceWithText ("ceci n'est pas un wav");
        verifier (! traiter (faux, defaut).ok, "un faux WAV est refuse");
    }

    std::cout << (echecs == 0 ? "ESSAI REUSSI" : "ESSAI EN ECHEC : " + juce::String (echecs).toStdString()) << std::endl;
    return echecs == 0 ? 0 : 1;
}
