// Outil de demonstration de Roseau : une phrase jouee par des gestes simules, sans DAW ni JUCE ni Sylphyo.
//   Roseau_demo rendus <dossier>   ecrit flute.wav, lead-chaud.wav, lead-psy.wav (24 bits, 48 kHz)
//   Roseau_demo charge             temps de calcul d'une voix, en pourcentage d'un coeur
#include "Jeu.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace
{
constexpr double fe = 48000.0;

struct Note
{
    double debut, fin;
    int numero;
};

/** Un souffle : il monte, vit, retombe. `langue` : attaque franche. */
struct Souffle
{
    double debut, fin, force;
    bool langue;
};

// La mineur. 0 a 9 s : le souffle seul. 9 a 18 s : le roulis allonge le glisse. 18 a 27 s : le tangage, puis des coups de langue.
const std::vector<Note> notes {
    { 0.3, 2.3, 69 }, { 2.28, 3.1, 72 }, { 3.08, 3.9, 71 }, { 3.88, 5.6, 64 },
    { 6.0, 7.0, 67 }, { 6.98, 7.5, 69 }, { 7.48, 8.8, 74 },
    { 9.2, 10.6, 69 }, { 10.58, 12.4, 76 }, { 12.38, 14.2, 72 }, { 14.18, 15.4, 64 }, { 15.38, 17.6, 81 },
    { 18.2, 22.4, 69 },
    { 23.0, 23.25, 69 }, { 23.4, 23.65, 69 }, { 23.8, 24.05, 72 }, { 24.2, 24.45, 74 }, { 24.6, 26.8, 76 } };
const std::vector<Souffle> souffles {
    { 0.25, 5.6, 0.85, false }, { 5.95, 8.8, 0.7, false }, { 9.15, 17.6, 0.9, false }, { 18.15, 22.4, 0.75, false },
    { 23.0, 23.25, 0.7, true }, { 23.4, 23.65, 0.75, true }, { 23.8, 24.05, 0.8, true }, { 24.2, 24.45, 0.9, true }, { 24.6, 26.8, 1.0, true } };
constexpr double duree = 27.5;

double doux (double x) { x = std::clamp (x, 0.0, 1.0); return x * x * (3.0 - 2.0 * x); }

int souffleA (double t)
{
    for (const auto& s : souffles)
        if (t >= s.debut && t < s.fin)
        {
            const double montee = doux ((t - s.debut) / (s.langue ? 0.03 : 0.45));
            const double chute = doux ((s.fin - t) / (s.langue ? 0.05 : 0.6));
            const double vie = 1.0 - 0.18 * (0.5 - 0.5 * std::cos (2.0 * humus::pi * (t - s.debut) / 2.6));
            const double vibrato = 0.05 * std::sin (2.0 * humus::pi * 5.2 * t) * doux ((t - s.debut - 1.0) / 1.0);
            return static_cast<int> (std::lround (127.0 * std::clamp (s.force * montee * chute * (vie + vibrato), 0.0, 1.0)));
        }
    return 0;
}
int roulisA (double t) { return static_cast<int> (std::lround (127.0 * 0.85 * doux ((t - 9.5) / 2.0) * doux ((17.8 - t) / 0.5))); }
int tangageA (double t)
{
    const double penche = doux ((t - 19.0) / 1.0) * doux ((20.8 - t) / 0.8) - doux ((t - 20.6) / 0.8) * doux ((22.6 - t) / 0.6);
    return static_cast<int> (std::lround (64.0 + 62.0 * penche));
}

struct Audio
{
    std::vector<float> g, d;
};

Audio jouer (int son)
{
    roseau::Instrument i;
    roseau::Facade f;
    f.son = son;
    i.regler ({}, f);
    i.preparer (fe);
    const int total = static_cast<int> (duree * fe);
    Audio a { std::vector<float> (static_cast<size_t> (total)), std::vector<float> (static_cast<size_t> (total)) };
    int dernier[3] = { -1, -1, -1 };
    constexpr int pas = 240; // 5 ms : un message par geste, comme l'instrument
    for (int position = 0; position < total; position += pas)
    {
        const double t = position / fe, avant = t - pas / fe;
        const int valeurs[3] = { souffleA (t), roulisA (t), tangageA (t) };
        constexpr int numeros[3] = { 11, 76, 75 };
        for (int k = 0; k < 3; ++k)
            if (valeurs[k] != dernier[k])
                i.controleur (numeros[k], dernier[k] = valeurs[k]);
        for (const auto& n : notes)
            if (n.debut > avant && n.debut <= t)
                i.noteOn (n.numero, 0.6f);
        for (const auto& n : notes)
            if (n.fin > avant && n.fin <= t)
                i.noteOff (n.numero);
        i.rendre (a.g.data() + position, a.d.data() + position, std::min (pas, total - position));
    }
    return a;
}

void octets (std::ofstream& f, std::uint32_t valeur, int nombre)
{
    for (int i = 0; i < nombre; ++i)
        f.put (static_cast<char> ((valeur >> (8 * i)) & 0xff));
}

bool ecrireWav (const std::string& chemin, const Audio& a, float gain = 0.5f) // -6 dB : le volume de depart du plugin
{
    std::ofstream f (chemin, std::ios::binary);
    if (! f)
        return false;
    const auto n = static_cast<std::uint32_t> (a.g.size());
    f.write ("RIFF", 4);
    octets (f, 36 + n * 6, 4);
    f.write ("WAVEfmt ", 8);
    octets (f, 16, 4);
    octets (f, 1, 2);
    octets (f, 2, 2);
    octets (f, static_cast<std::uint32_t> (fe), 4);
    octets (f, static_cast<std::uint32_t> (fe) * 6, 4);
    octets (f, 6, 2);
    octets (f, 24, 2);
    f.write ("data", 4);
    octets (f, n * 6, 4);
    double somme = 0.0;
    float crete = 0.0f;
    for (size_t i = 0; i < n; ++i)
        for (const float v : { a.g[i] * gain, a.d[i] * gain })
        {
            crete = std::max (crete, std::abs (v));
            somme += static_cast<double> (v) * static_cast<double> (v);
            octets (f, static_cast<std::uint32_t> (static_cast<std::int32_t> (std::clamp (v, -1.0f, 1.0f) * 8388607.0f)), 3);
        }
    std::printf ("%s : %.1f s, crete %.1f dBFS, efficace %.1f dBFS\n", chemin.c_str(), n / fe,
                 20.0 * std::log10 (std::max (static_cast<double> (crete), 1.0e-9)), 10.0 * std::log10 (std::max (somme / (2.0 * n), 1.0e-18)));
    return true;
}
}

int main (int argc, char** argv)
{
    if (argc == 3 && std::strcmp (argv[1], "rendus") == 0)
    {
        const char* noms[roseau::nombreDeSons] = { "flute", "lead-chaud", "lead-psy" };
        for (int son = 0; son < roseau::nombreDeSons; ++son)
            if (! ecrireWav (std::string (argv[2]) + "/" + noms[son] + ".wav", jouer (son)))
                return 1;
        return 0;
    }
    if (argc == 2 && std::strcmp (argv[1], "charge") == 0)
    {
        for (int son = 0; son < roseau::nombreDeSons; ++son)
        {
            const auto debut = std::chrono::steady_clock::now();
            jouer (son);
            const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - debut).count();
            std::printf ("son %d : %.2f %% d'un coeur\n", son, 100.0 * s / duree);
        }
        return 0;
    }
    std::printf ("Roseau_demo rendus <dossier> | charge\n");
    return 2;
}
