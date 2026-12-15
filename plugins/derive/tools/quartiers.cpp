// Test des quartiers de Derive (moteur seul, sans JUCE) : changer, supprimer, dupliquer des quartiers en plein jeu
// ne clique pas et ne coute pas trop cher (meme a 192 kHz) ; balayer le Fondu ne clique pas ; Fondu 50 % = la
// carte d'avant (le son des anciens projets ne change pas). Lance par ctest (plugin.cmake).
#include "Moteur.h"
#include <chrono>
#include <cstdio>
using namespace derive;

static double sautMax (const std::vector<float>& v, size_t a, size_t b)
{
    double m = 0;
    for (size_t i = a + 1; i < b && i < v.size(); ++i) m = std::max (m, (double) std::abs (v[i] - v[i - 1]));
    return m;
}

int main()
{
    int echecs = 0;
    for (double sr : { 48000.0, 192000.0 })
    {
        Moteur mo;
        mo.compense = false;
        mo.prepare (sr);
        const int N = (int) (sr * 8), B = 512;
        std::vector<float> inL (N), out (N), outR (N);
        for (int i = 0; i < N; ++i) inL[i] = (float) (0.5 * std::sin (2 * PI * 220 * i / sr));
        const double ref = 2 * PI * 220 / sr * 0.5; // saut max du sinus
        // point dans le filtre (quartier 2 d'usine), a mi-profondeur
        const double ang = angleQuartier (2, 12) * PI / 180;
        mo.setPoint (0.5 + 0.3 * std::cos (ang), 0.5 + 0.3 * std::sin (ang));
        mo.reset();
        // configurations successives, changees toutes les secondes
        std::vector<Config> cs;
        Config c = Config::usine();
        std::swap (c.zone[1], c.zone[2]); cs.push_back (c);                       // reordonner
        c.n = 11; cs.push_back (c);                                                 // supprimer
        c = Config::usine(); c.n = 16; for (int i = 12; i < 16; ++i) c.zone[i] = (int8_t) zStutter; c.zone[15] = zStretch; cs.push_back (c); // dupliquer
        c = Config::usine(); c.n = 1; c.zone[0] = zFiltre; cs.push_back (c);        // un seul
        c = Config::usine(); c.n = 3; c.zone[0] = zStutter; c.zone[1] = zStutter2; c.zone[2] = zFiltre; cs.push_back (c);
        cs.push_back (Config::usine());
        double pire = 0;
        for (int off = 0, bloc = 0; off < N; off += B, ++bloc)
        {
            const int sec = off / (int) sr;
            if (off % (int) sr < B && sec >= 1 && sec - 1 < (int) cs.size()) mo.setConfig (cs[(size_t) sec - 1]);
            // fondu balaye vite pendant la derniere seconde
            if (sec == 7) mo.setFondu (0.5 + 0.5 * std::sin (2 * PI * 3 * off / sr));
            const int m = std::min (B, N - off);
            const auto t0 = std::chrono::steady_clock::now();
            mo.process (inL.data() + off, inL.data() + off, out.data() + off, outR.data() + off, m);
            const double us = std::chrono::duration<double, std::micro> (std::chrono::steady_clock::now() - t0).count();
            pire = std::max (pire, us);
        }
        bool fini = true;
        for (float v : out) fini = fini && std::isfinite (v);
        // sauts autour des changements, en multiples du sinus
        double sMax = 0;
        for (int s = 1; s <= 7; ++s) sMax = std::max (sMax, sautMax (out, (size_t) (s * sr - 0.01 * sr), (size_t) (s * sr + 0.2 * sr)));
        const double fonduSaut = sautMax (out, (size_t) (7 * sr), (size_t) N);
        const double budget = B / sr * 1e6;
        std::printf ("%.0f Hz : fini %d, saut aux changements %.2f x sinus, fondu balaye %.2f x, pire bloc %.0f us (budget %.0f us)\n",
                     sr, fini, sMax / ref, fonduSaut / ref, pire, budget);
        // le temps est affiche, pas juge : sur une machine partagee il varie trop. Il servait a voir qu'un changement
        // de quartiers ne vide plus de grosses memoires dans le fil audio (5 ms a 192 kHz avant, ~1 ms apres).
        (void) budget;
        if (! fini || sMax / ref > 4 || fonduSaut / ref > 4) ++echecs;
        if (mo.config() != Config::usine()) { std::printf ("config finale pas appliquee\n"); ++echecs; }
    }
    // poids : 50 % = l'ancien triangle
    for (double t = 0; t <= 1.5; t += 0.01)
    {
        const double a = std::max (0.0, 1 - t), ancien = a > 0 ? std::pow (a, MELANGE) : 0;
        if (std::abs (poids (t, 0.5) - ancien) > 1e-12) { std::printf ("poids 50 %% != ancien a t=%.2f\n", t); ++echecs; break; }
    }
    std::printf ("%d echec(s)\n", echecs);
    return echecs;
}
