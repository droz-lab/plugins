// Tests de droz_dsp : aucun framework, un executable qui renvoie 0 si tout passe.
#include <droz/dsp.h>
#include <droz/filtres.h>
#include <droz/porte.h>
#include <droz/rng.h>
#include <droz/tampon.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

static int echecs = 0;

#define VERIFIE(cond)                                                        \
    do {                                                                     \
        if (! (cond)) {                                                      \
            std::printf ("ECHEC ligne %d : %s\n", __LINE__, #cond);          \
            ++echecs;                                                        \
        }                                                                    \
    } while (false)

static bool proche (float a, float b, float tol = 1.0e-4f) { return std::abs (a - b) <= tol; }

int main()
{
    // dB
    VERIFIE (proche (droz::dbToGain (0.0f), 1.0f));
    VERIFIE (proche (droz::dbToGain (-6.0206f), 0.5f));
    VERIFIE (droz::dbToGain (-100.0f) == 0.0f);
    VERIFIE (proche (droz::gainToDb (0.5f), -6.0206f, 1.0e-3f));
    VERIFIE (droz::gainToDb (0.0f) == -100.0f);

    // Smoother : arrive a la cible, sans depassement, repos exact
    {
        droz::Smoother s;
        s.reset (48000.0, 20.0f);
        s.snap (0.0f);
        s.setTarget (1.0f);
        float prec = 0.0f;
        bool monotone = true;
        for (int i = 0; i < 48000; ++i)
        {
            const float v = s.next();
            monotone = monotone && v >= prec && v <= 1.0f;
            prec = v;
        }
        VERIFIE (monotone);
        VERIFIE (s.current() == 1.0f);

        // 63 % du chemin apres le temps demande (20 ms = 960 echantillons)
        s.snap (0.0f);
        s.setTarget (1.0f);
        for (int i = 0; i < 960; ++i)
            s.next();
        VERIFIE (proche (s.current(), 0.632f, 0.01f));

        // temps nul = saut immediat
        s.reset (48000.0, 0.0f);
        s.setTarget (0.25f);
        VERIFIE (s.next() == 0.25f);
    }

    // Suiveur d'enveloppe : monte vers la crete, retombe a zero exact
    {
        droz::EnvelopeFollower e;
        e.reset (48000.0, 1.0f, 50.0f);
        float v = 0.0f;
        for (int i = 0; i < 4800; ++i)
            v = e.process (i % 2 == 0 ? 0.8f : -0.8f);
        VERIFIE (proche (v, 0.8f, 0.01f));
        for (int i = 0; i < 480000; ++i)
            v = e.process (0.0f);
        VERIFIE (v == 0.0f);
    }

    // Motifs euclidiens : nombre de pas actifs sur un cycle
    {
        int c3 = 0, c5 = 0, c7 = 0, cToujours = 0;
        for (int i = 0; i < 8; ++i) { c3 += droz::pasActif (1, i, 0.0f); c5 += droz::pasActif (2, i, 0.0f); }
        for (int i = 0; i < 16; ++i) c7 += droz::pasActif (3, i, 0.0f);
        for (int i = 0; i < 8; ++i) cToujours += droz::pasActif (0, i, 0.0f);
        VERIFIE (c3 == 3);
        VERIFIE (c5 == 5);
        VERIFIE (c7 == 7);
        VERIFIE (cToujours == 8);
    }

    // Porte : la cible 0 coupe a (1 - profondeur), et le gain revient bien a 1 (pas de figeage)
    {
        droz::EtatPorte p;
        p.regle (48000.0, 5.0f);
        p.reset();
        float gain = 1.0f;
        for (int i = 0; i < 48000; ++i) gain = p.suivant (0.0f, 1.0f);
        VERIFIE (gain < 1.0e-4f);
        for (int i = 0; i < 48000; ++i) gain = p.suivant (1.0f, 1.0f);
        VERIFIE (gain > 0.999999f);
    }

    // Generateur : meme graine, meme suite ; valeurs dans les bornes
    {
        droz::Rng a, b;
        a.seed (42);
        b.seed (42);
        bool same = true, bornes = true;
        for (int i = 0; i < 1000; ++i)
            same = same && a.next() == b.next();
        for (int i = 0; i < 1000; ++i)
        {
            const float u = a.uni();
            bornes = bornes && u >= 0.0f && u < 1.0f;
        }
        VERIFIE (same);
        VERIFIE (bornes);
        VERIFIE (droz::hash01 (7u) == droz::hash01 (7u));
    }

    // Formes d'onde
    VERIFIE (proche (droz::shapeValue (0, 0.25f), 1.0f));
    VERIFIE (proche (droz::shapeValue (1, 0.0f), -1.0f));
    VERIFIE (proche (droz::shapeValue (2, 0.25f), 1.0f));
    VERIFIE (proche (droz::shapeValue (2, 0.75f), -1.0f));
    VERIFIE (proche (droz::shapeValue (3, 0.0f), -1.0f));

    // Filtre SVF : passe-bas laisse passer le continu une fois etabli
    {
        droz::FiltreSVF f;
        f.regle (48000.0, 1000.0f, 0.707f);
        f.reset();
        float y = 0.0f;
        for (int i = 0; i < 4800; ++i) y = f.passeBas (0, 1.0f);
        VERIFIE (proche (y, 1.0f, 0.01f));
        f.assainir();
    }

    // Un pole : arrive a la cible
    {
        droz::UnPole u;
        u.regleTemps (48000.0, 5.0f);
        u.reset();
        float y = 0.0f;
        for (int i = 0; i < 48000; ++i) y = u.passeBas (0, 1.0f);
        VERIFIE (proche (y, 1.0f, 1.0e-4f));
    }

    // Bloqueur DC : la continue disparait
    {
        droz::BloqueurDC dc;
        dc.prepare (48000.0);
        dc.reset();
        float y = 1.0f;
        for (int i = 0; i < 48000; ++i) y = dc.traite (0, 1.0f);
        VERIFIE (std::abs (y) < 1.0e-3f);
    }

    // Tampon circulaire : retard entier et fractionnaire (rampe = exacte en Hermite)
    {
        droz::TamponCirculaire t;
        t.alloue (128);
        for (int i = 0; i < 100; ++i) t.ecrit (static_cast<float> (i), 0.0f);
        VERIFIE (proche (t.retard (0, 10.0), 89.0f));
        VERIFIE (proche (t.retard (0, 10.5), 88.5f, 1.0e-3f));
        VERIFIE (t.tailleTampon() == 128);
    }

    if (echecs == 0)
        std::printf ("droz_dsp : tous les tests passent\n");
    // --- Relecture du 27/11 : pas negatifs, tampon non alloue, fonctions sans test ---

    // pasActif : le motif est le meme des deux cotes de zero (pre-roll, decompte du DAW)
    {
        int c3 = 0, c5 = 0, c7 = 0;
        for (int i = -8; i < 0; ++i) { c3 += droz::pasActif (1, i, 0.0f); c5 += droz::pasActif (2, i, 0.0f); }
        for (int i = -16; i < 0; ++i) c7 += droz::pasActif (3, i, 0.0f);
        VERIFIE (c3 == 3);
        VERIFIE (c5 == 5);
        VERIFIE (c7 == 7);
        for (int motif = 1; motif <= 3; ++motif)
            for (int i = 0; i < 16; ++i)
                VERIFIE (droz::pasActif (motif, i - 16, 0.0f) == droz::pasActif (motif, i, 0.0f));
        VERIFIE (droz::pasActif (1, -8, 0.0f) == droz::pasActif (1, 0, 0.0f));

        // motif 4 : pseudo-aleatoire, seuil a 0,4
        VERIFIE (droz::pasActif (4, 0, 0.41f));
        VERIFIE (! droz::pasActif (4, 0, 0.39f));
        VERIFIE (! droz::pasActif (4, -3, 0.0f));

        // hashDuPas : dans [0, 1), periode 16, la meme des deux cotes de zero
        bool bornes = true, periode = true;
        for (int i = -64; i < 64; ++i)
        {
            const float h = droz::hashDuPas (i);
            bornes = bornes && h >= 0.0f && h < 1.0f;
            periode = periode && h == droz::hashDuPas (i + 16);
        }
        VERIFIE (bornes);
        VERIFIE (periode);
        VERIFIE (droz::hashDuPas (-16) == droz::hashDuPas (0));
    }

    // TamponCirculaire : sans alloue(), rien ne plante et tout se lit a zero
    {
        droz::TamponCirculaire t;
        VERIFIE (t.tailleTampon() == 0);
        t.ecrit (1.0f, -1.0f);
        t.vide();
        VERIFIE (t.retard (0, 0.0) == 0.0f);
        VERIFIE (t.retard (1, 12.5) == 0.0f);
        VERIFIE (t.lit (0, -3.25) == 0.0f);

        // vide() : remet le contenu a zero et la tete d'ecriture au debut
        t.alloue (64);
        for (int i = 0; i < 40; ++i) t.ecrit (0.5f, -0.5f);
        VERIFIE (proche (t.retard (0, 0.0), 0.5f));
        t.vide();
        bool toutZero = true;
        for (int i = 0; i < t.tailleTampon(); ++i)
            toutZero = toutZero && t.retard (0, static_cast<double> (i)) == 0.0f && t.retard (1, static_cast<double> (i)) == 0.0f;
        VERIFIE (toutZero);
        t.ecrit (0.25f, 0.75f);
        VERIFIE (proche (t.retard (0, 0.0), 0.25f));
        VERIFIE (proche (t.retard (1, 0.0), 0.75f));
    }

    // FiltreSVF : du continu en entree. Passe-haut et passe-bande l'annulent, le coupe-bande le laisse passer.
    {
        droz::FiltreSVF haut, bande, coupe;
        haut.regle (48000.0, 1000.0f, 0.707f);
        bande.regle (48000.0, 1000.0f, 0.707f);
        coupe.regle (48000.0, 1000.0f, 0.707f);
        float h = 1.0f, b = 1.0f, c = 0.0f;
        for (int i = 0; i < 48000; ++i)
        {
            h = haut.passeHaut (0, 1.0f);
            b = bande.passeBande (1, 1.0f);
            c = coupe.coupeBande (0, 1.0f);
        }
        VERIFIE (std::abs (h) < 1.0e-3f);
        VERIFIE (std::abs (b) < 1.0e-3f);
        VERIFIE (proche (c, 1.0f, 1.0e-3f));

        // assainir : un etat non fini revient a zero, la sortie redevient finie
        droz::FiltreSVF f;
        f.regle (48000.0, 1000.0f, 0.707f);
        f.passeBas (0, std::nanf (""));
        f.assainir();
        VERIFIE (std::isfinite (f.passeBas (0, 0.5f)));
    }

    // UnPole::regleCoupure : -3 dB a la frequence de coupure (sinus a 1 kHz, coupure a 1 kHz)
    {
        droz::UnPole u;
        u.regleCoupure (48000.0, 1000.0f);
        float crete = 0.0f;
        for (int i = 0; i < 48000; ++i)
        {
            const float y = u.passeBas (0, std::sin (2.0f * 3.14159265f * 1000.0f * static_cast<float> (i) / 48000.0f));
            if (i > 24000) crete = std::max (crete, std::abs (y));
        }
        VERIFIE (crete > 0.62f && crete < 0.80f);

        // et le continu passe entier
        droz::UnPole v;
        v.regleCoupure (48000.0, 1000.0f);
        float y = 0.0f;
        for (int i = 0; i < 4800; ++i) y = v.passeBas (1, 1.0f);
        VERIFIE (proche (y, 1.0f, 1.0e-4f));
    }

    // Rng : bornes de bi() et range()
    {
        droz::Rng r;
        r.seed (42u);
        bool biOk = true, rangeOk = true;
        bool vus[7] {};
        for (int i = 0; i < 20000; ++i)
        {
            const float b = r.bi();
            biOk = biOk && b >= -1.0f && b < 1.0f;
            const int n = r.range (7);
            rangeOk = rangeOk && n >= 0 && n < 7;
            if (n >= 0 && n < 7) vus[n] = true;
        }
        VERIFIE (biOk);
        VERIFIE (rangeOk);
        for (bool vu : vus) VERIFIE (vu);
        VERIFIE (r.range (1) == 0);
        VERIFIE (r.range (0) == 0);
        VERIFIE (r.range (-5) == 0);
    }

    // hash01 : dans [0, 1) sur beaucoup d'entrees, et pas constant
    {
        bool bornes = true;
        float mini = 1.0f, maxi = 0.0f;
        for (std::uint32_t x = 0; x < 100000u; ++x)
        {
            const float h = droz::hash01 (x * 2654435761u + 77u);
            bornes = bornes && h >= 0.0f && h < 1.0f;
            mini = std::min (mini, h);
            maxi = std::max (maxi, h);
        }
        VERIFIE (bornes);
        VERIFIE (mini < 0.01f && maxi > 0.99f);
    }

    // smoothNoise : dans [0, 1], deterministe, continu, defini pour t negatif
    {
        bool bornes = true, continu = true;
        float prec = droz::smoothNoise (-20.0, 5u);
        for (int i = 1; i <= 40000; ++i)
        {
            const double t = -20.0 + static_cast<double> (i) * 0.001;
            const float v = droz::smoothNoise (t, 5u);
            bornes = bornes && v >= 0.0f && v <= 1.0f;
            continu = continu && std::abs (v - prec) < 0.01f;
            prec = v;
        }
        VERIFIE (bornes);
        VERIFIE (continu);
        VERIFIE (droz::smoothNoise (3.7, 9u) == droz::smoothNoise (3.7, 9u));
        VERIFIE (droz::smoothNoise (-3.7, 9u) == droz::smoothNoise (-3.7, 9u));
        VERIFIE (droz::smoothNoise (3.7, 9u) != droz::smoothNoise (3.7, 10u));
    }

    return echecs == 0 ? 0 : 1;
}
