// Tests du jeu au souffle, sans JUCE. Chaque test dit ce que le joueur entendrait s'il echouait.
#include "Jeu.h"

#include <cstdio>
#include <functional>
#include <vector>

namespace
{
int echecs = 0;
void verifier (bool vrai, const char* quoi, double mesure = 0.0)
{
    std::printf ("%s  %s (%.6g)\n", vrai ? "ok   " : "ECHEC", quoi, mesure);
    echecs += vrai ? 0 : 1;
}

constexpr double fe = 48000.0;
using roseau::Instrument;

struct Piste
{
    std::vector<float> g, d;
    float crete (double de, double a) const
    {
        float c = 0.0f;
        for (auto i = static_cast<size_t> (de * fe); i < std::min (g.size(), static_cast<size_t> (a * fe)); ++i)
            c = std::max ({ c, std::abs (g[i]), std::abs (d[i]) });
        return c;
    }
    float efficace (double de, double a) const
    {
        double s = 0.0;
        const auto i0 = static_cast<size_t> (de * fe), i1 = std::min (g.size(), static_cast<size_t> (a * fe));
        for (auto i = i0; i < i1; ++i)
            s += static_cast<double> (g[i]) * static_cast<double> (g[i]);
        return static_cast<float> (std::sqrt (s / static_cast<double> (std::max<size_t> (1, i1 - i0))));
    }
};

struct Geste
{
    double instant;
    std::function<void (Instrument&)> faire;
};

/** Joue des gestes dates (tries), par blocs de `bloc`. */
Piste jouer (const std::vector<Geste>& gestes, double secondes, roseau::Facade facade = {}, roseau::Profil profil = {}, int bloc = 256,
             double cadence = fe)
{
    Instrument i;
    i.regler (profil, facade);
    i.preparer (cadence);
    const int total = static_cast<int> (secondes * cadence);
    Piste p { std::vector<float> (static_cast<size_t> (total)), std::vector<float> (static_cast<size_t> (total)) };
    size_t prochain = 0;
    for (int debut = 0; debut < total; debut += bloc)
    {
        const int fin = std::min (total, debut + bloc);
        int position = debut;
        while (position < fin)
        {
            while (prochain < gestes.size() && static_cast<int> (gestes[prochain].instant * cadence) <= position)
                gestes[prochain++].faire (i);
            const int jusque = prochain < gestes.size() ? std::min (fin, std::max (position + 1, static_cast<int> (gestes[prochain].instant * cadence))) : fin;
            i.rendre (p.g.data() + position, p.d.data() + position, jusque - position);
            position = jusque;
        }
    }
    return p;
}

Geste on (double t, int n) { return { t, [n] (Instrument& i) { i.noteOn (n, 0.5f); } }; }
Geste off (double t, int n) { return { t, [n] (Instrument& i) { i.noteOff (n); } }; }
Geste cc (double t, int n, int v) { return { t, [n, v] (Instrument& i) { i.controleur (n, v); } }; }

/** Hauteur en notes MIDI, par autocorrelation, cherchee entre deux notes (un grave a l'octave ne trompe pas la mesure). */
double hauteur (const Piste& p, double instant, double bas, double haut)
{
    const auto debut = static_cast<size_t> (instant * fe);
    constexpr int fenetre = 1024;
    const auto periode = [] (double note) { return fe / (440.0 * std::exp2 ((note - 69.0) / 12.0)); };
    const int d0 = static_cast<int> (periode (haut)), d1 = static_cast<int> (periode (bas)) + 1;
    const auto lien = [&] (int d)
    {
        double s = 0.0, e1 = 1.0e-12, e2 = 1.0e-12;
        for (size_t i = 0; i < fenetre; ++i)
        {
            const double a = static_cast<double> (p.g[debut + i]), b = static_cast<double> (p.g[debut + i + static_cast<size_t> (d)]);
            s += a * b;
            e1 += a * a;
            e2 += b * b;
        }
        return s / std::sqrt (e1 * e2);
    };
    int rang = d0;
    for (int d = d0; d <= d1; ++d)
        if (lien (d) > lien (rang))
            rang = d;
    const double a = lien (rang - 1), b = lien (rang), z = lien (rang + 1);
    return 69.0 + 12.0 * std::log2 (fe / (rang + (a - z) / (2.0 * (a - 2.0 * b + z))) / 440.0);
}

/** Temps, apres `depart`, pour faire 90 % du chemin de `de` a `vers`. */
double dureeDuGlisse (const Piste& p, double depart, double de, double vers, double jusque)
{
    for (double t = depart; t < jusque; t += 0.004)
        if (std::abs (hauteur (p, t, de - 1.0, vers + 1.0) - vers) < 0.1 * std::abs (vers - de))
            return t - depart;
    return 99.0;
}

/** Le plus grand saut d'un echantillon a l'autre. */
float saut (const Piste& p, double de, double a)
{
    float s = 0.0f;
    for (auto i = static_cast<size_t> (de * fe) + 1; i < static_cast<size_t> (a * fe); ++i)
        s = std::max (s, std::abs (p.g[i] - p.g[i - 1]));
    return s;
}
}

int main()
{
    for (int son = 0; son < roseau::nombreDeSons; ++son)
    {
        std::printf ("-- son %d\n", son);
        roseau::Facade f;
        f.son = son;

        auto p = jouer ({ on (0.1, 60), on (0.5, 64), off (0.6, 60) }, 2.0, f);
        verifier (p.crete (0.0, 2.0) == 0.0f, "touches sans souffle : silence exact", p.crete (0.0, 2.0));

        p = jouer ({ cc (0.05, 11, 90), on (0.1, 69), cc (1.0, 11, 0) }, 2.0, f);
        verifier (p.efficace (0.5, 0.9) > 0.03f, "souffle : ca sonne", p.efficace (0.5, 0.9));
        verifier (p.crete (1.5, 2.0) == 0.0f, "souffle coupe, touche tenue : silence exact", p.crete (1.5, 2.0));

        p = jouer ({ cc (0.0, 11, 100), on (0.05, 69) }, 60.0, f);
        const float avant = p.efficace (1.0, 2.0), apres = p.efficace (58.0, 59.5);
        verifier (std::abs (apres / avant - 1.0f) < 0.1f, "60 s de souffle : meme niveau a la fin", apres / avant);

        // Montee lente, un cran toutes les 60 ms : le niveau, mesure periode par periode, ne monte jamais d'un coup.
        std::vector<Geste> lente { on (0.0, 69) };
        for (int v = 1; v <= 100; ++v)
            lente.push_back (cc (0.06 * v, 11, v));
        p = jouer (lente, 6.2, f);
        // Fenetre de deux periodes du la 220 : entiere pour la note comme pour son grave a l'octave.
        const double large = 2.0 / 220.0;
        double marche = 0.0;
        for (double t = 1.5; t < 5.9; t += large)
            marche = std::max (marche, 20.0 * std::log10 (static_cast<double> (p.efficace (t + large, t + 2.0 * large)) / static_cast<double> (p.efficace (t, t + large))));
        verifier (marche < 0.8, "montee lente : pas de marche (dB en 9 ms)", marche);
        // Par tranches d'une demi-seconde, plus longues qu'un battement entre deux couches.
        double rebours = 0.0;
        for (double t = 0.5; t < 5.0; t += 0.55)
            rebours = std::max (rebours, static_cast<double> (p.efficace (t, t + 0.55) / p.efficace (t + 0.55, t + 1.1)));
        verifier (rebours < 1.0, "montee lente : le niveau ne redescend pas", rebours);

        // Notes liees : recouvertes, puis separees de 40 ms sans que le souffle s'arrete.
        for (const double trou : { -0.02, 0.04 })
        {
            const bool lie = trou < 0.0;
            std::vector<Geste> g { cc (0.0, 11, 100), on (0.05, 69) };
            if (lie) { g.push_back (on (0.5, 72)); g.push_back (off (0.52, 69)); }
            else { g.push_back (off (0.46, 69)); g.push_back (on (0.5, 72)); }
            p = jouer (g, 1.0, f);
            float mini = 1.0f;
            for (double t = 0.4; t < 0.7; t += 0.005)
                mini = std::min (mini, p.efficace (t, t + 0.01));
            verifier (mini > 0.6f * p.efficace (0.2, 0.4), lie ? "notes liees : pas de trou" : "notes separees de 40 ms en soufflant : pas de trou", mini / p.efficace (0.2, 0.4));
            verifier (std::abs (hauteur (p, 0.9, 68.0, 74.0) - 72.0) < 0.15, "la nouvelle note est la bonne", hauteur (p, 0.9, 68.0, 74.0));
        }

        p = jouer ({ cc (0.0, 11, 100), on (0.05, 69), off (0.5, 69) }, 1.2, f);
        verifier (p.crete (0.8, 1.2) == 0.0f, "note relachee, souffle reste ouvert : pas de note coincee", p.crete (0.8, 1.2));

        p = jouer ({ cc (0.0, 11, 100), on (0.05, 69), on (0.5, 76) }, 1.5, f);
        const double court = dureeDuGlisse (p, 0.5, 69, 76, 1.4);
        verifier (court < 0.05, "roulis a plat : lien court (s)", court);
        p = jouer ({ cc (0.0, 11, 100), cc (0.0, 76, 127), on (0.05, 69), on (0.5, 76) }, 2.5, f);
        const double longue = dureeDuGlisse (p, 0.5, 69, 76, 2.4);
        verifier (longue > 0.5 && longue < 1.05, "roulis a fond : glisse proche d'une seconde (s)", longue);

        const std::vector<Geste> phrase { cc (0.01, 11, 60), on (0.0503, 69), cc (0.2, 75, 110), cc (0.31, 11, 110), on (0.4007, 73), off (0.42, 69), cc (0.6, 76, 80), on (0.7, 64), off (0.71, 73), cc (0.9, 11, 0) };
        auto tries = phrase;
        std::stable_sort (tries.begin(), tries.end(), [] (const Geste& a, const Geste& b) { return a.instant < b.instant; });
        const auto x = jouer (tries, 1.2, f, {}, 16), y = jouer (tries, 1.2, f, {}, 1021);
        verifier (x.g == y.g && x.d == y.d, "meme rendu en blocs de 16 et de 1021");
        for (const double cadence : { 44100.0, 96000.0, 192000.0 })
        {
            const auto z = jouer (tries, 1.2, f, {}, 512, cadence);
            bool fini = true;
            for (const float v : z.g)
                fini = fini && std::isfinite (v) && std::abs (v) <= 1.0f;
            verifier (fini, "sortie finie a une autre frequence", cadence);
        }
    }

    std::printf ("-- gestes\n");
    {
        // Deux copies du souffle, la seconde d'une autre courbe : seule la premiere compte.
        Instrument i;
        i.preparer (fe);
        float g[512], d[512];
        i.noteOn (69, 0.5f);
        i.controleur (2, 100);
        i.controleur (11, 20);
        for (int n = 0; n < 40; ++n)
            i.rendre (g, d, 512);
        verifier (std::abs (i.souffleLisse() - 100.0f / 127.0f) < 0.01f, "source automatique : la premiere qui souffle", i.souffleLisse());
        i.controleur (121, 0);
        for (int n = 0; n < 40; ++n)
            i.rendre (g, d, 512);
        verifier (i.souffleLisse() == 0.0f, "CC 121 : tout au repos", i.souffleLisse());
    }
    {
        roseau::Profil pr;
        pr.source = roseau::Source::cc11;
        auto p = jouer ({ cc (0.0, 2, 100), on (0.05, 69) }, 0.5, {}, pr);
        verifier (p.crete (0.0, 0.5) == 0.0f, "source fixee sur CC 11 : CC 2 ignore", p.crete (0.0, 0.5));
        pr.source = roseau::Source::pression;
        p = jouer ({ { 0.0, [] (Instrument& i) { i.pression (100); } }, on (0.05, 69) }, 0.5, {}, pr);
        verifier (p.crete (0.2, 0.5) > 0.03f, "source pression", p.crete (0.2, 0.5));
        pr.source = roseau::Source::clavier;
        p = jouer ({ on (0.05, 69), off (0.5, 69) }, 1.0, {}, pr);
        verifier (p.crete (0.2, 0.5) > 0.02f && p.crete (0.8, 1.0) == 0.0f, "clavier : ca sonne puis s'arrete", p.crete (0.2, 0.5));
    }
    {
        Instrument i;
        roseau::Profil pr;
        i.regler (pr, {});
        i.preparer (fe);
        verifier (i.tangageNormal() == 0.0f, "a l'horizontale, le tangage ne fait rien");
        i.controleur (75, 70);
        verifier (i.tangageNormal() == 0.0f, "zone neutre");
        i.controleur (75, 127);
        verifier (i.tangageNormal() == 1.0f, "tangage a fond", i.tangageNormal());
        i.controleur (75, 0);
        verifier (i.tangageNormal() == -1.0f, "tangage a l'oppose", i.tangageNormal());
        pr.roulisAuMilieu = true;
        i.regler (pr, {});
        i.controleur (76, 64);
        verifier (std::abs (i.tempsDeGlisse() - 0.02f) < 1.0e-4f, "roulis au milieu : glisse court au repos", i.tempsDeGlisse());
    }
    {
        // Le plugin est contourne pendant une note, la fin de la note se perd : rien ne repart au retour.
        Instrument i;
        i.preparer (fe);
        float g[512], d[512];
        i.controleur (11, 100);
        i.noteOn (69, 0.5f);
        for (int n = 0; n < 40; ++n)
            i.rendre (g, d, 512);
        i.couper();
        float reste = 0.0f;
        for (int n = 0; n < 100; ++n)
        {
            i.rendre (g, d, 512);
            for (const float v : g)
                reste = std::max (reste, std::abs (v));
        }
        verifier (reste == 0.0f, "contourne puis repris : pas de note coincee", reste);

        roseau::Profil pr;
        pr.source = roseau::Source::cc2;
        i.regler (pr, {});
        verifier (! i.souffleRecu(), "autre source : de nouveau en attente du souffle");
        i.controleur (76, 127);
        pr.roulisAuMilieu = true;
        i.regler (pr, {});
        verifier (std::abs (i.tempsDeGlisse() - 0.02f) < 1.0e-4f, "repos du roulis change : glisse court", i.tempsDeGlisse());
        i.controleur (76, 127);
        pr.ccGlisse = 1;
        i.regler (pr, {});
        verifier (std::abs (i.tempsDeGlisse() - 0.02f) < 1.0e-4f, "CC du roulis change : glisse court", i.tempsDeGlisse());
    }
    {
        // Ouverture a zero : le souffle change le volume, pas la couleur. On compare la part d'aigu du signal
        // (energie de la difference entre echantillons voisins) a souffle doux et a souffle fort.
        const auto couleur = [] (float ouverture, int valeur)
        {
            roseau::Facade f;
            f.son = 1;
            f.ouverture = ouverture;
            f.chaleur = 0.0f;
            const auto p = jouer ({ cc (0.0, 11, valeur), on (0.05, 57) }, 1.5, f);
            double e = 0.0, h = 0.0;
            for (size_t i = 24001; i < 72000; ++i)
            {
                const double x = static_cast<double> (p.g[i]), dx = x - static_cast<double> (p.g[i - 1]);
                e += x * x;
                h += dx * dx;
            }
            return 10.0 * std::log10 (h / e);
        };
        const double sans = couleur (0.0f, 127) - couleur (0.0f, 40), avec = couleur (1.0f, 127) - couleur (1.0f, 40);
        verifier (std::abs (sans) < 0.5, "ouverture a zero : la couleur ne bouge pas (dB)", sans);
        verifier (avec > 2.0, "ouverture a fond : le souffle eclaircit (dB)", avec);
    }
    for (const float etendue : { 2.0f, 12.0f, 96.0f })
    {
        roseau::Profil pr;
        pr.molette = etendue;
        const float bend = 2.0f / etendue; // un ton
        const auto p = jouer ({ cc (0.0, 11, 100), { 0.0, [bend] (Instrument& i) { i.hauteurMolette (bend); } }, on (0.05, 69) }, 0.6, {}, pr);
        verifier (std::abs (hauteur (p, 0.4, 67.0, 74.0) - 71.0) < 0.1, "molette : un ton, quelle que soit l'etendue", hauteur (p, 0.4, 67.0, 74.0));
    }
    {
        // Changer de son en jouant : pas de claquement plus fort que le son lui-meme.
        Instrument i;
        roseau::Facade f;
        i.regler ({}, f);
        i.preparer (fe);
        Piste p { std::vector<float> (static_cast<size_t> (fe)), std::vector<float> (static_cast<size_t> (fe)) };
        i.controleur (11, 100);
        i.noteOn (60, 0.5f);
        i.rendre (p.g.data(), p.d.data(), 24000);
        f.son = 1;
        i.regler ({}, f);
        i.rendre (p.g.data() + 24000, p.d.data() + 24000, 24000);
        const float normal = std::max (saut (p, 0.2, 0.49), saut (p, 0.7, 0.99));
        verifier (saut (p, 0.49, 0.65) <= 1.1f * normal, "changer de son : pas de claquement", saut (p, 0.49, 0.65) / normal);
        verifier (p.efficace (0.8, 0.95) > 0.03f, "changer de son : le son revient", p.efficace (0.8, 0.95));
    }

    std::printf ("%s : %d echec(s)\n", echecs == 0 ? "TOUT PASSE" : "ECHEC", echecs);
    return echecs == 0 ? 0 : 1;
}
