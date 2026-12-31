// Les quatre arbres de Canopee, un par effet : chene (saturation), tremble (choeur, tremolo, phaser), saule (delai),
// sequoia (reverbe). Chacun recoit une valeur stereo et la rend. A dose nulle et queue finie, il ne calcule rien.
#pragma once

#include "Briques.h"

#include <droz/dsp.h>
#include <droz/filtres.h>

#include <array>

namespace canopee
{
constexpr int tranche = 16; // les reglages lents se recalculent tous les 16 echantillons, quelle que soit la taille du bloc

struct Stereo
{
    float g = 0.0f, d = 0.0f;
};

//======================================================================================================================
/** Chene : la saturation. Dure et dense comme son bois. */
class Chene
{
public:
    enum Sorte : int { chaude, dure, repliee, nombreDeSortes };

    void preparer (double frequence)
    {
        sr = frequence;
        facteur = sr < 70000.0 ? 2 : 1;
        bascule.preparer (sr);
        pousse.reset (sr / tranche, 15.0f);
        tilt.reset (sr / tranche, 15.0f);
        continu.prepare (sr);
        grave.regleCoupure (sr, 900.0f);
        vider();
    }
    void vider() noexcept
    {
        for (int c = 0; c < 2; ++c)
        {
            avant[c] = 0.0;
            double_[c].vider();
        }
        continu.reset();
        grave.reset();
    }
    void poser (float dose, float couleur, int sorte) noexcept
    {
        bascule.poser (dose > 0.0f, sorte);
        pousse.snap (dose);
        tilt.snap (couleur);
        vider();
        regler (dose, couleur, sorte);
        gain = gainVise;
        niveau = niveauVise;
    }

    /** Une fois par tranche. */
    void regler (float dose, float couleur, int sorte) noexcept
    {
        voulue = std::clamp (sorte, 0, static_cast<int> (nombreDeSortes) - 1);
        allume = dose > 0.0f;
        if (allume)
            pousse.setTarget (dose); // en s'eteignant, il garde sa couleur le temps du fondu
        tilt.setTarget (couleur);
        const float x = pousse.next(), t = tilt.next() - 0.5f;
        gainVise = gainDe (x);
        niveauVise = niveauDe (bascule.sorte, x);
        bas = std::exp2 (-2.0f * t); // 6 dB de chaque cote, rien au milieu
        haut = std::exp2 (2.0f * t);
    }

    Stereo traiter (Stereo x) noexcept
    {
        if (bascule.avancer (allume, voulue))
        {
            vider();
            niveau = niveauVise = niveauDe (bascule.sorte, pousse.current());
            gain = gainVise;
        }
        if (bascule.part <= 0.0f)
            return x;
        gain += (gainVise - gain) * (1.0f / tranche);
        niveau += (niveauVise - niveau) * (1.0f / tranche);
        const float g = canal (0, x.g), d = canal (1, x.d);
        return { x.g + bascule.part * (g - x.g), x.d + bascule.part * (d - x.d) };
    }

    static float gainDe (float dose) noexcept { return std::pow (10.0f, 1.5f * dose); } // 0 a 30 dB

    /** Le niveau de sortie qui garde a une note d'amplitude 0,35 la meme force, quelle que soit la dose. */
    static float niveauDe (int sorte, float dose) noexcept
    {
        static const auto table = []
        {
            std::array<std::array<float, 65>, nombreDeSortes> t {};
            for (int s = 0; s < nombreDeSortes; ++s)
                for (int i = 0; i <= 64; ++i)
                {
                    const double g = gainDe (static_cast<float> (i) / 64.0f);
                    double somme = 0.0, moyenne = 0.0;
                    for (int k = 0; k < 256; ++k)
                    {
                        const double y = ecorce::f (s, g * 0.35 * std::sin (2.0 * pi * (k + 0.5) / 256.0));
                        somme += y * y / 256.0;
                        moyenne += y / 256.0;
                    }
                    t[static_cast<size_t> (s)][static_cast<size_t> (i)] = static_cast<float> (0.35 / std::sqrt (2.0 * (somme - moyenne * moyenne)));
                }
            return t;
        }();
        const float x = std::clamp (dose, 0.0f, 1.0f) * 64.0f;
        const int i = std::min (63, static_cast<int> (x));
        const auto& t = table[static_cast<size_t> (std::clamp (sorte, 0, static_cast<int> (nombreDeSortes) - 1))];
        return t[static_cast<size_t> (i)] + (x - static_cast<float> (i)) * (t[static_cast<size_t> (i) + 1] - t[static_cast<size_t> (i)]);
    }

private:
    float deformer (int c, float x) noexcept
    {
        const double u = static_cast<double> (gain) * x, ecart = u - avant[c];
        const double y = std::abs (ecart) < 1.0e-4 ? ecorce::f (bascule.sorte, 0.5 * (u + avant[c]))
                                                  : (ecorce::F (bascule.sorte, u) - ecorce::F (bascule.sorte, avant[c])) / ecart;
        avant[c] = u;
        return static_cast<float> (y);
    }
    float canal (int c, float x) noexcept
    {
        float y;
        if (facteur == 2)
        {
            float a, r;
            double_[c].monter (x, a, r);
            a = deformer (c, a); // l'ordre compte
            r = deformer (c, r);
            y = double_[c].descendre (a, r);
        }
        else
            y = deformer (c, x);
        y = continu.traite (c, y * niveau);
        const float b = grave.passeBas (c, y);
        return b * bas + (y - b) * haut;
    }

    double sr = 48000.0, avant[2] {};
    int facteur = 2, voulue = 0;
    bool allume = false;
    float gain = 1.0f, gainVise = 1.0f, niveau = 1.0f, niveauVise = 1.0f, bas = 1.0f, haut = 1.0f;
    Bascule bascule;
    DoubleFrequence double_[2];
    droz::Smoother pousse, tilt;
    droz::BloqueurDC continu;
    droz::UnPole grave;
};

//======================================================================================================================
/** Tremble : ce qui bouge au moindre vent. Choeur, tremolo ou phaser. Le grave ne bouge pas (sauf en tremolo). */
class Tremble
{
public:
    enum Sorte : int { choeur, tremolo, phaser, nombreDeSortes };

    void preparer (double frequence)
    {
        sr = frequence;
        bascule.preparer (sr);
        bascule.attente = static_cast<int> (0.02 * sr); // la voix la plus en retard du choeur
        force.reset (sr, 15.0f);
        for (auto& l : lignes)
            l.preparer (static_cast<int> (0.03 * sr) + 8);
        for (auto& o : ondes)
            o.reset (sr, 4.0f); // un saut de phase (depart de lecture, boucle) s'adoucit
        vider();
    }
    void vider() noexcept
    {
        for (auto& l : lignes)
            l.oublier();
        for (auto& canal : etages)
            for (auto& e : canal)
                e = 0.0f;
        boucle[0] = boucle[1] = 0.0f;
        separation.reset();
    }
    void poser (float dose, int sorte) noexcept
    {
        bascule.poser (dose > 0.0f, sorte);
        force.snap (dose);
        vider();
        phase = 0.0;
        for (int i = 0; i < 6; ++i)
            ondes[i].snap (onde (i));
    }
    void recommencer() noexcept { phase = 0.0; }

    /** Une fois par tranche. `position` (noires) et `noiresParTour` ne servent qu'au tremolo, quand l'hote joue. */
    void regler (float dose, int sorte, float hertz, bool cale, double position, double noires, double bpm, float coupure) noexcept
    {
        voulue = std::clamp (sorte, 0, static_cast<int> (nombreDeSortes) - 1);
        allume = dose > 0.0f;
        if (allume)
            force.setTarget (dose);
        separation.regleCoupure (sr, coupure);
        if (bascule.sorte == tremolo)
        {
            pas = bpm / (60.0 * noires * sr);
            if (cale)
                phase = position / noires;
        }
        else
            pas = static_cast<double> (hertz) / sr;
    }

    Stereo traiter (Stereo x) noexcept
    {
        if (bascule.avancer (allume, voulue))
        {
            vider();
            for (int i = 0; i < 6; ++i)
                ondes[i].snap (onde (i));
        }
        phase += pas;
        phase -= std::floor (phase);
        if (bascule.part <= 0.0f)
            return x;
        const float n = force.next();
        const float e[2] = { x.g, x.d };
        float y[2];
        switch (bascule.sorte)
        {
            case tremolo:
            {
                ondes[0].setTarget (onde (0));
                const float gain = 1.0f - n * (0.5f - 0.5f * ondes[0].next()); // plein sur le temps, creux entre deux
                y[0] = e[0] * gain;
                y[1] = e[1] * gain;
                break;
            }
            case phaser:
                for (int c = 0; c < 2; ++c)
                {
                    ondes[c].setTarget (onde (c));
                    const float f = expo (260.0f, 3200.0f, 0.5f + 0.5f * ondes[c].next());
                    const float t = std::tan (static_cast<float> (pi) * std::min (f / static_cast<float> (sr), 0.45f)), a = (t - 1.0f) / (t + 1.0f);
                    float v = e[c] - 0.6f * n * boucle[c];
                    for (auto& z : etages[c])
                    {
                        const float s = a * v + z;
                        z = v - a * s;
                        v = s;
                    }
                    boucle[c] = v;
                    y[c] = e[c] * (1.0f - 0.5f * n) + v * 0.5f * n;
                }
                break;
            default:
                for (int c = 0; c < 2; ++c)
                {
                    const float grave = separation.passeBas (c, e[c]);
                    lignes[c].ecrire (e[c] - grave);
                    float voix = 0.0f;
                    for (int k = 0; k < 3; ++k)
                    {
                        auto& o = ondes[c * 3 + k];
                        o.setTarget (onde (c * 3 + k));
                        voix += lignes[c].lire (sr * 0.001 * (7.0 + 3.7 * k + (0.4 + 1.8 * n) * (1.0 + static_cast<double> (o.next()))));
                    }
                    y[c] = grave + (e[c] - grave) * (1.0f - 0.35f * n) + voix * 0.45f * n;
                }
                break;
        }
        return { x.g + bascule.part * (y[0] - x.g), x.d + bascule.part * (y[1] - x.d) };
    }

private:
    /** Le va-et-vient d'une voix, de -1 a 1. Tremolo : la meme a gauche et a droite. */
    float onde (int i) const noexcept
    {
        const double decale = bascule.sorte == choeur ? (i % 3) / 3.0 + (i / 3) * 0.25 : (bascule.sorte == phaser ? i * 0.22 : 0.0);
        return static_cast<float> (std::cos (2.0 * pi * (phase + decale)));
    }

    double sr = 48000.0, phase = 0.0, pas = 0.0;
    int voulue = 0;
    bool allume = false;
    Bascule bascule;
    droz::Smoother force, ondes[6];
    droz::UnPole separation;
    Ligne lignes[2];
    float etages[2][6] {}, boucle[2] {};
};

//======================================================================================================================
/** Saule : le delai, des branches qui retombent. La dose regle ce qui y entre : la baisser laisse finir les repetitions. */
class Saule
{
public:
    enum Sorte : int { pingPong, stereo, bande, nombreDeSortes };
    static constexpr double secondesMax = 4.0;

    void preparer (double frequence)
    {
        sr = frequence;
        for (auto& l : lignes)
            l.preparer (static_cast<int> ((secondesMax + 0.02) * sr) + 8);
        envoi.reset (sr, 15.0f);
        retour.reset (sr, 15.0f);
        sortie.preparer (sr);
        vider();
        recommencer();
        deplace = 0.0;
        sorte = pingPong;
        envoi.snap (0.0f);
    }
    void vider() noexcept
    {
        for (auto& l : lignes)
            l.oublier();
        entree.reset();
        haut.reset();
        bas.reset();
        eveil = 0;
        fondu = 1.0f;
        retard = ancien = 0.0;
    }
    void recommencer() noexcept { balance = 0.0; }
    void poser (float dose, int voulue_) noexcept
    {
        vider();
        sorte = voulue = voulue_;
        sortie.poser (true, 0);
        envoi.snap (dose);
    }

    /** Une fois par tranche. `secondes` : le temps d'une repetition ; au-dela de quatre secondes il se divise par deux. */
    void regler (float dose, int sorteVoulue, double secondes, float retours, float couleur, float coupeBas) noexcept
    {
        while (secondes > secondesMax)
            secondes *= 0.5;
        vise = std::max (32.0, std::round (secondes * sr));
        voulue = std::clamp (sorteVoulue, 0, static_cast<int> (nombreDeSortes) - 1);
        envoi.setTarget (dose);
        retour.setTarget (0.97f * std::clamp (retours, 0.0f, 1.0f));
        entree.regle (sr, coupeBas, 0.707f);
        bas.regleCoupure (sr, coupeBas * 0.7f);
        haut.regleCoupure (sr, std::min (expo (900.0f, 16000.0f, couleur), static_cast<float> (0.45 * sr)));
        glisse = 1.0 - std::exp (-1.0 / (0.15 * sr));
        // Le ruban ne tourne jamais tout a fait rond.
        balance += tranche / sr;
        if (balance > 1000.0)
            balance -= 1000.0;
        pleurage = 0.00035 * sr * (std::sin (2.0 * pi * 0.7 * balance) + 0.35 * std::sin (2.0 * pi * 5.3 * balance));
    }

    bool dort() const noexcept { return eveil <= 0; }

    Stereo traiter (Stereo x) noexcept
    {
        const float dose = envoi.next(), rend = retour.next();
        const float eg = x.g * dose, ed = x.d * dose;
        if (std::abs (eg) + std::abs (ed) > audible)
        {
            if (eveil <= 0)
            {
                vider();
                sorte = voulue; // muet : rien a effacer
                sortie.poser (true, 0);
            }
            eveil = static_cast<int> (vise * 1.3) + 64;
        }
        else if (eveil <= 0)
            return {};
        if (retard <= 0.0)
            retard = ancien = vise;

        // Changer de sorte : les repetitions s'effacent, puis le delai repart vide.
        sortie.avancer (voulue == sorte, 0);
        if (sortie.part <= 0.0f)
        {
            const int garde = eveil;
            vider();
            eveil = garde;
            sorte = voulue;
            retard = ancien = vise;
        }

        float lu[2];
        if (sorte == bande)
        {
            retard += (vise - retard) * glisse; // le ruban change de vitesse : la hauteur glisse
            ancien = retard;
            fondu = 1.0f;
            deplace += (pleurage - deplace) * 0.002;
            for (int c = 0; c < 2; ++c)
                lu[c] = lignes[c].lire (std::max (1.0, retard + deplace));
        }
        else
        {
            if (fondu >= 1.0f && std::abs (retard - vise) > 0.5) // nouveau temps : fondu de 40 ms d'une tete de lecture a l'autre
            {
                ancien = std::round (retard);
                retard = vise;
                fondu = 0.0f;
            }
            fondu = std::min (1.0f, fondu + static_cast<float> (1.0 / (0.04 * sr)));
            for (int c = 0; c < 2; ++c)
            {
                lu[c] = lignes[c].lire (retard);
                if (fondu < 1.0f)
                    lu[c] = fondu * lu[c] + (1.0f - fondu) * lignes[c].lire (ancien);
            }
        }

        float o[2];
        for (int c = 0; c < 2; ++c)
        {
            float v = haut.passeBas (c, lu[c]);
            v -= bas.passeBas (c, v);
            o[c] = sorte == bande ? std::tanh (1.2f * v) * (1.0f / 1.2f) : v;
        }
        const float fg = entree.passeHaut (0, eg), fd = entree.passeHaut (1, ed);
        if (sorte == pingPong)
        {
            lignes[0].ecrire (0.7071f * (fg + fd) + o[1] * rend);
            lignes[1].ecrire (o[0] * rend);
        }
        else
        {
            lignes[0].ecrire (fg + o[0] * rend);
            lignes[1].ecrire (fd + o[1] * rend);
        }
        if (std::abs (o[0]) + std::abs (o[1]) > audible)
            eveil = std::max (eveil, static_cast<int> (std::max (vise, retard) * 1.3) + 64);
        else
            --eveil;
        return { o[0] * sortie.part, o[1] * sortie.part };
    }

private:
    double sr = 48000.0, vise = 12000.0, retard = 0.0, ancien = 0.0, glisse = 0.001, balance = 0.0, pleurage = 0.0, deplace = 0.0;
    float fondu = 1.0f;
    int sorte = 0, voulue = 0, eveil = 0;
    Ligne lignes[2];
    Bascule sortie;
    droz::Smoother envoi, retour;
    droz::FiltreSVF entree;
    droz::UnPole haut, bas;
};

//======================================================================================================================
/** Sequoia : la reverbe, l'espace le plus haut. Huit lignes (matrice de Hadamard) qui respirent un peu, pour qu'une
    longue queue ne sonne pas metallique. Comme pour le saule, la dose regle ce qui y entre. */
class Sequoia
{
public:
    void preparer (double frequence)
    {
        sr = frequence;
        for (int i = 0; i < lignesNb; ++i)
            lignes[i].preparer (static_cast<int> (0.001 * msLignes[i] * sr) + 64);
        for (int i = 0; i < diffuseursNb; ++i)
        {
            for (int c = 0; c < 2; ++c)
                diffuseurs[c][i].preparer (static_cast<int> (0.0012 * msDiffuseurs[i] * sr) + 8);
        }
        for (auto& r : reculs)
            r.preparer (static_cast<int> (0.21 * sr) + 8);
        envoi.reset (sr, 15.0f);
        envoi.snap (0.0f);
        vider();
        grandeur = -1.0f;
        recul = 0.0f;
        temps = 0.0;
        pasRecul = 0.0f;
        for (auto& r : retards)
            r = 0.0;
    }
    /** Seulement au repos : en pleine queue, les lignes sauteraient de place. */
    void recommencer() noexcept
    {
        if (dort())
            temps = 0.0;
    }
    void vider() noexcept
    {
        for (auto& l : lignes)
            l.oublier();
        for (auto& canal : diffuseurs)
            for (auto& l : canal)
                l.oublier();
        for (auto& r : reculs)
            r.oublier();
        amorti.fill (0.0f);
        entree.reset();
        eveil = 0;
    }
    void poser (float dose) noexcept
    {
        vider();
        envoi.snap (dose);
        grandeur = -1.0f;
        recul = 0.0f;
    }

    /** Une fois par tranche. taille, couleur de 0 a 1 ; avance en secondes, avant la premiere reflexion. */
    void regler (float dose, float taille, float couleur, float avance, float coupeBas) noexcept
    {
        envoi.setTarget (dose);
        if (dose <= 0.0f && dort())
            return;
        const float reculVise = std::clamp (avance, 0.0f, 0.2f) * static_cast<float> (sr) + 1.0f;
        const float k = 1.0f - std::exp (-static_cast<float> (tranche) / (0.5f * static_cast<float> (sr)));
        grandeur = grandeur < 0.0f ? taille : grandeur + (taille - grandeur) * k; // la salle grandit, elle ne saute pas
        const float echelle = expo (0.28f, 1.0f, grandeur);
        if (recul <= 0.0f)
            recul = reculVise;
        pasRecul = (reculVise - recul) * k * (1.0f / tranche);
        const float duree = expo (0.35f, 14.0f, grandeur);
        temps += tranche / sr;
        if (temps > 10000.0)
            temps -= 10000.0;
        float somme = 0.0f;
        for (int i = 0; i < lignesNb; ++i)
        {
            const double souffle = 0.00018 * sr * std::sin (2.0 * pi * (vitesses[i] * temps + i / 8.0));
            const double r = std::max (8.0, 0.001 * msLignes[i] * sr * echelle + souffle);
            pasRetard[i] = retards[i] <= 0.0 ? 0.0 : (r - retards[i]) / tranche;
            if (retards[i] <= 0.0)
                retards[i] = r;
            retours[i] = std::pow (10.0f, static_cast<float> (-3.0 * r / (duree * sr)));
            somme += retours[i] * retours[i];
        }
        // Une grande salle garde plus d'energie : sans cette correction, la taille reglerait aussi le niveau.
        niveau = 1.5f * std::sqrt (1.0f - somme / lignesNb);
        amorti_ = 1.0f - std::exp (-2.0f * static_cast<float> (pi) * std::min (expo (1200.0f, 15000.0f, couleur), static_cast<float> (0.4 * sr)) / static_cast<float> (sr));
        entree.regle (sr, coupeBas, 0.707f);
    }

    bool dort() const noexcept { return eveil <= 0; }

    Stereo traiter (Stereo x) noexcept
    {
        const float dose = envoi.next();
        const float eg = x.g * dose, ed = x.d * dose;
        if (std::abs (eg) + std::abs (ed) > audible)
        {
            if (eveil <= 0)
                vider();
            eveil = veille();
        }
        else if (eveil <= 0)
            return {};

        float e[2];
        reculs[0].ecrire (entree.passeHaut (0, eg));
        reculs[1].ecrire (entree.passeHaut (1, ed));
        recul += pasRecul;
        for (int c = 0; c < 2; ++c)
        {
            e[c] = reculs[c].lire (static_cast<double> (recul));
            for (int i = 0; i < diffuseursNb; ++i)
            {
                auto& l = diffuseurs[c][i];
                const float v = l.lire (std::round (0.001 * msDiffuseurs[i] * sr * (c == 0 ? 1.0 : 1.13)));
                const float s = v - 0.65f * e[c];
                l.ecrire (e[c] + 0.65f * s);
                e[c] = s;
            }
        }

        float v[lignesNb];
        for (int i = 0; i < lignesNb; ++i)
        {
            retards[i] += pasRetard[i];
            auto& z = amorti[static_cast<size_t> (i)];
            z += amorti_ * (lignes[i].lire (retards[i]) - z);
            v[i] = z * retours[i];
        }
        const float og = v[0] + v[2] - v[4] - v[6], od = v[1] + v[3] - v[5] - v[7];
        for (int pas = 1; pas < lignesNb; pas <<= 1)
            for (int i = 0; i < lignesNb; i += pas * 2)
                for (int k = i; k < i + pas; ++k)
                {
                    const float a = v[k], b = v[k + pas];
                    v[k] = a + b;
                    v[k + pas] = a - b;
                }
        for (int i = 0; i < lignesNb; ++i)
            lignes[i].ecrire (v[i] * 0.35355339f + e[i & 1] * 0.5f);
        if (std::abs (og) + std::abs (od) > audible)
            eveil = veille();
        else
            --eveil;
        return { og * niveau, od * niveau };
    }

private:
    int veille() const noexcept { return static_cast<int> (0.4 * sr); } // recul, diffuseurs et la ligne la plus longue

    static constexpr int lignesNb = 8, diffuseursNb = 4;
    static constexpr double msLignes[lignesNb] = { 41.3, 48.7, 56.9, 65.3, 74.1, 86.9, 101.3, 118.7 };
    static constexpr double msDiffuseurs[diffuseursNb] = { 4.3, 7.1, 11.7, 17.9 };
    static constexpr double vitesses[lignesNb] = { 0.31, 0.43, 0.37, 0.53, 0.29, 0.47, 0.61, 0.41 };
    double sr = 48000.0, temps = 0.0, retards[lignesNb] {}, pasRetard[lignesNb] {};
    float retours[lignesNb] {}, grandeur = -1.0f, recul = 0.0f, pasRecul = 0.0f, niveau = 1.0f, amorti_ = 0.5f;
    std::array<float, lignesNb> amorti {};
    int eveil = 0;
    Ligne lignes[lignesNb], diffuseurs[2][diffuseursNb], reculs[2];
    droz::Smoother envoi;
    droz::FiltreSVF entree;
};
} // namespace canopee
