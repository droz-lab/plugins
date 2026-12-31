// Les quatre arbres que Canopee en plugin seul ajoute aux premiers : erable (bitcrush), hetre (filtre), bouleau (decoupe),
// ginkgo (repetition), et ce que demande un morceau entier : grave protege, volume compense. Humus ne les greffe pas :
// son moteur, son poids et son son restent ceux d'avant. A dose nulle, un arbre ne calcule rien.
#pragma once

#include "Reglages.h"

#include <cstdint>
#include <random>

namespace canopee
{
//======================================================================================================================
/** Erable : le son decoupe en marches, comme le bord de sa feuille. */
class Erable
{
public:
    enum Sorte : int { bits, cadence, radio, nombreDeSortes };

    void preparer (double frequence)
    {
        sr = frequence;
        bascule.preparer (sr);
        force.reset (sr, 15.0f);
        finesse.reset (sr / tranche, 15.0f);
        tilt.reset (sr / tranche, 15.0f);
        grave.regleCoupure (sr, 900.0f);
        vider();
    }
    void vider() noexcept
    {
        haut.reset();
        bas.reset();
        grave.reset();
        tenu[0] = tenu[1] = 0.0f;
        phase = 1.0; // le premier echantillon se prend tout de suite
    }
    void poser (const decltype (Reglages::erable)& r) noexcept
    {
        bascule.poser (r.dose > 0.0f, r.sorte);
        force.snap (r.dose);
        finesse.snap (r.finesse);
        tilt.snap (r.couleur);
        vider();
        regler (r);
    }
    void regler (const decltype (Reglages::erable)& r) noexcept
    {
        voulue = std::clamp (r.sorte, 0, static_cast<int> (nombreDeSortes) - 1);
        allume = r.dose > 0.0f;
        if (allume)
            force.setTarget (r.dose);
        finesse.setTarget (r.finesse);
        tilt.setTarget (r.couleur);
        const float x = finesse.next(), t = tilt.next() - 0.5f;
        tiltBas = std::exp2 (-2.0f * t);
        tiltHaut = std::exp2 (2.0f * t);
        const float coupe = expo (1600.0f, 6000.0f, x);
        const int s = bascule.sorte;
        // Les marches se comptent sur la racine du son : un son faible en garde assez pour s'entendre.
        marches = s == bits ? std::exp2 (1.0f + 7.0f * x) : s == cadence ? 256.0f : 48.0f;
        pas = s == bits ? 1.0 : std::min (1.0, static_cast<double> (s == cadence ? expo (700.0f, 18000.0f, x) : 2.6f * coupe) / sr);
        if (s == radio && (allume || bascule.part > 0.0f))
        {
            bas.regle (sr, coupe, 0.9f);
            haut.regle (sr, 320.0f, 0.9f);
        }
    }
    bool dort() const noexcept { return bascule.part <= 0.0f; }

    Stereo traiter (Stereo x) noexcept
    {
        if (bascule.avancer (allume, voulue))
            vider();
        if (dort())
            return x;
        Stereo y = x;
        if (bascule.sorte == radio)
            y = { bas.passeBas (0, haut.passeHaut (0, x.g)), bas.passeBas (1, haut.passeHaut (1, x.d)) };
        phase += pas;
        if (phase >= 1.0)
        {
            phase -= std::floor (phase);
            tenu[0] = marche (y.g);
            tenu[1] = marche (y.d);
        }
        const float gain = bascule.sorte == radio ? 1.5f : 1.0f, part = bascule.part * force.next();
        const float g = teinter (0, tenu[0] * gain), d = teinter (1, tenu[1] * gain);
        return { x.g + part * (g - x.g), x.d + part * (d - x.d) };
    }

private:
    float marche (float x) const noexcept
    {
        const float c = std::round (std::sqrt (std::abs (x)) * marches) / marches;
        return std::copysign (c * c, x);
    }
    float teinter (int c, float y) noexcept
    {
        const float b = grave.passeBas (c, y);
        return b * tiltBas + (y - b) * tiltHaut;
    }

    double sr = 48000.0, phase = 1.0, pas = 1.0;
    int voulue = 0;
    bool allume = false;
    float marches = 256.0f, tiltBas = 1.0f, tiltHaut = 1.0f, tenu[2] {};
    Bascule bascule;
    droz::Smoother force, finesse, tilt;
    droz::FiltreSVF haut, bas;
    droz::UnPole grave;
};

//======================================================================================================================
/** Hetre : le filtre, une ombre dense qui ne laisse passer qu'une part de la lumiere. Un seul geste : a gauche les aigus
    partent, a droite le grave part, au milieu rien. */
class Hetre
{
public:
    enum Sorte : int { doux, resonant, voyelle, nombreDeSortes };
    static bool agit (float dose) noexcept { return std::abs (dose) > 0.005f; }

    void preparer (double frequence)
    {
        sr = frequence;
        bascule.preparer (sr);
        lieu.reset (sr / tranche, 12.0f);
        part.reset (sr, 15.0f);
        vider();
    }
    void vider() noexcept
    {
        for (auto& banc : bancs)
            for (auto& f : banc)
                f.reset();
    }
    void viderLeGrave() noexcept
    {
        for (auto& f : bancs[1])
            f.reset();
    }
    void poser (const decltype (Reglages::hetre)& r) noexcept
    {
        bascule.poser (agit (r.dose), rang (r));
        vider();
        regler (r, 0.0);
        lieu.snap (vise);
        part.snap (partVisee);
        calculer();
    }
    void regler (const decltype (Reglages::hetre)& r, double position) noexcept
    {
        voulue = rang (r);
        allume = agit (r.dose);
        reglages = r;
        onde = r.balayage > 0.0f ? r.balayage * static_cast<float> (std::sin (2.0 * pi * position / noires (r.pas))) : 0.0f;
        // En s'eteignant ou en passant de l'autre cote, il garde sa place le temps du fondu.
        if (allume && voulue == bascule.sorte)
            viser();
        if (allume || ! dort())
        {
            lieu.setTarget (vise);
            part.setTarget (partVisee);
            lieu.next();
            calculer();
        }
    }
    bool dort() const noexcept { return bascule.part <= 0.0f; }

    /** `grave` : la bande mise de cote, ou rien. Elle passe par les memes filtres : c'est lui qui retire le grave. */
    Stereo traiter (Stereo x, Stereo* grave = nullptr) noexcept
    {
        if (bascule.avancer (allume, voulue))
        {
            vider();
            viser();
            lieu.snap (vise);
            part.snap (partVisee);
            calculer();
        }
        if (dort())
            return x;
        const float p = part.next() * bascule.part;
        if (grave != nullptr)
            *grave = passer (bancs[1], *grave, p);
        return passer (bancs[0], x, p);
    }

private:
    Stereo passer (droz::FiltreSVF* filtres, Stereo x, float p) noexcept
    {
        const float e[2] = { x.g, x.d };
        float y[2];
        for (int c = 0; c < 2; ++c)
        {
            if (bascule.sorte >= 2 * voyelle)
                y[c] = filtres[0].passeBande (c, e[c]) * gains[0] + filtres[1].passeBande (c, e[c]) * gains[1] + filtres[2].passeBande (c, e[c]) * gains[2];
            else
            {
                const bool aigu = (bascule.sorte & 1) != 0;
                y[c] = aigu ? filtres[0].passeHaut (c, e[c]) : filtres[0].passeBas (c, e[c]);
                if (bascule.sorte >= 2 * resonant)
                    y[c] = aigu ? filtres[1].passeHaut (c, y[c]) : filtres[1].passeBas (c, y[c]);
                y[c] *= gains[0];
            }
        }
        return { x.g + p * (y[0] - x.g), x.d + p * (y[1] - x.d) };
    }
    /** La sorte et le cote ensemble : passer de l'un a l'autre se fait comme un changement de sorte, sans clic. */
    static int rang (const decltype (Reglages::hetre)& r) noexcept
    {
        const int s = std::clamp (r.sorte, 0, static_cast<int> (nombreDeSortes) - 1);
        return 2 * s + (s != voyelle && r.dose > 0.0f ? 1 : 0);
    }
    /** `vise` : la coupure en octaves au-dessus de 20 Hz, ou la voyelle de 0 a 4. */
    void viser() noexcept
    {
        const float d = std::clamp (std::abs (reglages.dose), 0.0f, 1.0f);
        partVisee = 1.0f;
        if (voulue >= 2 * voyelle)
        {
            vise = std::clamp (2.0f + 2.0f * reglages.dose + 1.5f * onde, 0.0f, 4.0f);
            partVisee = std::min (1.0f, 3.0f * d);
        }
        else if ((voulue & 1) != 0)
            vise = std::clamp (0.3f + 8.2f * d + 2.5f * onde, 0.0f, 9.2f); // 25 Hz a 7 kHz
        else
            vise = std::clamp (9.8f - 7.4f * d + 2.5f * onde, 1.5f, 9.8f); // 18 kHz a 105 Hz
    }
    void calculer() noexcept
    {
        const float r = reglages.resonance;
        if (bascule.sorte >= 2 * voyelle)
        {
            // ou, o, a, e, i : les trois premieres resonances de la voix.
            static constexpr float formants[5][3] = { { 350, 600, 2700 }, { 400, 800, 2600 }, { 650, 1080, 2650 }, { 400, 1700, 2600 }, { 290, 1870, 2800 } };
            static constexpr float forces[3] = { 1.0f, 0.7f, 0.35f };
            const int i = std::min (3, static_cast<int> (lieu.current()));
            const float f = lieu.current() - static_cast<float> (i), q = 5.0f + 11.0f * r;
            for (int k = 0; k < 3; ++k)
            {
                for (auto& banc : bancs)
                    banc[k].regle (sr, formants[i][k] * std::pow (formants[i + 1][k] / formants[i][k], f), q);
                gains[k] = forces[k] * 2.2f * std::sqrt (q / 8.0f) / q;
            }
            return;
        }
        const float hertz = 20.0f * std::exp2 (lieu.current());
        const float q = bascule.sorte >= 2 * resonant ? 0.8f + 10.0f * r * r : 0.6f + 1.4f * r;
        for (auto& banc : bancs)
        {
            banc[0].regle (sr, hertz, q);
            banc[1].regle (sr, hertz, 0.6f);
        }
        gains[0] = q > 1.0f ? std::pow (q, -0.25f) : 1.0f; // la resonance monte, le reste recule un peu
    }

    double sr = 48000.0;
    int voulue = 0;
    bool allume = false;
    float vise = 5.0f, partVisee = 1.0f, onde = 0.0f, gains[3] { 1.0f, 1.0f, 1.0f };
    decltype (Reglages::hetre) reglages;
    Bascule bascule;
    droz::Smoother lieu, part;
    droz::FiltreSVF bancs[2][3]; // le son, et le grave quand il est a part
};

//======================================================================================================================
/** Bouleau : la decoupe, les traits noirs sur l'ecorce blanche. Seize pas qui ouvrent et ferment le son, cales sur le morceau. */
class Bouleau
{
public:
    enum Sorte : int { droit, galop, libre, nombreDeSortes };

    /** Les seize pas d'une sorte : le bit 0 est le premier. */
    static int motifDe (int sorte, int sien) noexcept
    {
        return sorte == droit ? motifDroit : sorte == galop ? motifGalop : sien;
    }

    void preparer (double frequence)
    {
        sr = frequence;
        bascule.preparer (sr);
        force.reset (sr, 15.0f);
        ouvert = 1.0f;
    }
    void poser (const decltype (Reglages::bouleau)& r, double bpm) noexcept
    {
        bascule.poser (r.dose > 0.0f, 0);
        force.snap (r.dose);
        ouvert = 1.0f;
        regler (r, bpm);
    }
    void regler (const decltype (Reglages::bouleau)& r, double bpm) noexcept
    {
        allume = r.dose > 0.0f;
        if (allume)
            force.setTarget (r.dose);
        motif = motifDe (r.sorte, r.motif);
        longueur = r.longueur;
        parNoire = 1.0 / noires (r.pas);
        const double pasSecondes = 60.0 / (bpm * parNoire);
        vitesse = static_cast<float> (1.0 / (std::max (0.0015, 0.5 * r.pente * pasSecondes) * sr));
    }
    bool dort() const noexcept { return bascule.part <= 0.0f; }

    Stereo traiter (Stereo x, double position) noexcept
    {
        bascule.avancer (allume, 0);
        if (dort())
            return x;
        // Le petit ecart, comme pour la pompe : un pas tombe au meme echantillon quelle que soit la taille du bloc.
        const double ici = (position + 1.0e-7) * parNoire, entier = std::floor (ici);
        const int pas = static_cast<int> (entier - 16.0 * std::floor (entier / 16.0)) & 15;
        const bool passe = ((motif >> pas) & 1) != 0 && ici - entier < static_cast<double> (longueur);
        ouvert = std::clamp (ouvert + (passe ? vitesse : -vitesse), 0.0f, 1.0f);
        const float gain = 1.0f - bascule.part * force.next() * (1.0f - ouvert);
        return { x.g * gain, x.d * gain };
    }

private:
    static constexpr int motifDroit = 0x5555, motifGalop = 0xdddd; // 1010, 1011
    double sr = 48000.0, parNoire = 4.0;
    int motif = motifDroit;
    bool allume = false;
    float longueur = 0.5f, vitesse = 0.01f, ouvert = 1.0f;
    Bascule bascule;
    droz::Smoother force;
};

//======================================================================================================================
/** Ginkgo : la repetition, l'arbre reste le meme depuis toujours. Il ecoute sans arret ; au moment voulu il reprend ce qui
    vient de sonner : en boucle, en grains, ou fige.
    Boucle, `tenu` : du moment ou il s'allume jusqu'a ce qu'on le lache. Sinon : le dernier quart de chaque mesure. */
class Ginkgo
{
public:
    enum Sorte : int { boucle, grains, gel, nombreDeSortes };
    static constexpr double secondesMax = 3.0;

    void preparer (double frequence)
    {
        sr = frequence;
        raccord = static_cast<int> (0.003 * sr);
        patienceCourte = static_cast<int> (0.25 * sr);
        grain = static_cast<int> (0.18 * sr);
        const int longueurMax = static_cast<int> (secondesMax * sr) + raccord + 4;
        for (auto& l : vive)
            l.preparer (longueurMax);
        for (auto& p : prises)
            for (auto& canal : p.son)
                canal.assign (static_cast<size_t> (longueurMax), 0.0f);
        bascule.preparer (sr);
        force.reset (sr, 15.0f);
        pasOuverture = static_cast<float> (1.0 / (0.004 * sr));
        vider();
    }
    void vider() noexcept
    {
        for (auto& l : vive)
            l.oublier();
        depuis = trou = 0;
        lacher();
    }
    void recommencer() noexcept { hasard.seed (graine); }
    void poser (const decltype (Reglages::ginkgo)& r, double bpm) noexcept
    {
        vider();
        recommencer();
        bascule.poser (r.dose > 0.0f, r.sorte);
        force.snap (r.dose);
        regler (r, bpm);
        longueur = longueurVoulue;
    }
    void regler (const decltype (Reglages::ginkgo)& r, double bpm) noexcept
    {
        voulue = std::clamp (r.sorte, 0, static_cast<int> (nombreDeSortes) - 1);
        allume = r.dose > 0.0f;
        if (allume)
            force.setTarget (r.dose);
        tenu = r.tenu;
        chute = r.tenu ? 0.0f : r.chute; // tenue, elle ne faiblit pas
        double n = noires (r.pas), secondes = n * 60.0 / bpm;
        while (secondes > secondesMax)
        {
            secondes *= 0.5;
            n *= 0.5;
        }
        pasVoulu = r.pas;
        longueurVoulue = std::max (raccord * 2, static_cast<int> (std::lround (secondes * sr)));
        // Au moins un temps de memoire quand on tient : la boucle peut ensuite s'allonger.
        reserve = tenu ? std::max (longueurVoulue, static_cast<int> (std::min (secondesMax, 60.0 / bpm) * sr)) : longueurVoulue;
        cycle = n <= 1.0 ? 4.0 : n <= 2.0 ? 8.0 : 16.0;
        while (n * 60.0 / bpm < 0.25)
            n *= 2.0;
        periodeGel = n;
    }
    bool dort() const noexcept { return bascule.part <= 0.0f; }

    /** Vrai tant qu'il peut encore sonner sans que rien n'entre. */
    bool sonne() const noexcept
    {
        if (dort())
            return false;
        if (bascule.sorte == grains)
            return silence < longueur + grain;
        return prises[ici].audible && (ouvert > 0.0f || bascule.sorte == gel) && silence < patience();
    }

    /** Ce qui passe pendant qu'il dort : une ecriture, rien d'autre. */
    void ecouter (Stereo x) noexcept
    {
        vive[0].ecrire (x.g);
        vive[1].ecrire (x.d);
        // Depuis quand le morceau joue : un quart de seconde sans rien, et on recompte.
        trou = std::abs (x.g) + std::abs (x.d) > audible_ ? 0 : std::min (trou + 1, 1 << 30);
        depuis = trou > patienceCourte ? 0 : std::min (depuis + 1, 1 << 30);
    }

    /** `ajoute` : ce qu'il rend, pour l'ecran. `memoire` : ce qu'il retient de cet instant. `coupes` : deux
        passe-haut pour ce qu'il rejoue, a hauteur de `part`, ou rien. */
    Stereo traiter (Stereo x, double position, Stereo memoire, Stereo& ajoute, droz::FiltreSVF* coupes = nullptr, float part = 0.0f) noexcept
    {
        ajoute = {};
        ecouter (memoire);
        silence = std::abs (x.g) + std::abs (x.d) > audible_ ? 0 : std::min (silence + 1, 1 << 30);
        const bool depart = bascule.avancer (allume, voulue);
        if (dort())
        {
            avant = jamais;
            return x;
        }
        if (depart)
            lacher();
        Stereo y {};
        if (bascule.sorte == boucle)
            y = enBoucle (position);
        else
        {
            const double periode = std::floor ((position + 1.0e-7) / periodeGel);
            if (bascule.sorte == gel && std::abs (periode - avant) > 0.5 && fondu >= 1.0f)
            {
                prendre (std::min (2 * grain + static_cast<int> (0.2 * sr), static_cast<int> (secondesMax * sr)));
                fondu = avant <= jamais ? 1.0f : 0.0f;
                avant = periode;
            }
            if (longueur != longueurVoulue)
                longueur = longueurVoulue;
            fondu = std::min (1.0f, fondu + static_cast<float> (1.0 / (0.05 * sr)));
            ouvert = silence < patience() ? 1.0f : 0.0f;
            y = enGrains();
        }
        if (coupes != nullptr)
            y = { y.g + part * (coupes[1].passeHaut (0, coupes[0].passeHaut (0, y.g)) - y.g), y.d + part * (coupes[1].passeHaut (1, coupes[0].passeHaut (1, y.d)) - y.d) };
        const float w = force.next() * bascule.part * ouvert;
        ajoute = { y.g * w, y.d * w };
        return { x.g + w * (y.g - x.g), x.d + w * (y.d - x.d) };
    }

private:
    struct Prise
    {
        std::vector<float> son[2];
        int longueur = 0;
        bool audible = false;
        float reste = 1.0f; // la chute du gel
    };
    struct Grain
    {
        int age = 0, recul = 1;
        float g = 0.0f, d = 0.0f;
    };

    int patience() const noexcept { return static_cast<int> (8.0 * sr); } // le morceau s'est arrete : on ne boucle pas sans fin

    void lacher() noexcept
    {
        ouvert = 0.0f;
        fondu = 1.0f;
        actif = false;
        avant = jamais;
        silence = 0;
        longueur = longueurVoulue;
        prises[0].audible = prises[1].audible = false;
        for (int i = 0; i < nombreDeGrains; ++i)
            voix[i] = { i * grain / nombreDeGrains, 1, 0.0f, 0.0f };
    }

    /** Garde les derniers `n` echantillons, et un peu d'avance pour raccorder la boucle. */
    void prendre (int n) noexcept
    {
        ici ^= 1;
        auto& p = prises[ici];
        p.longueur = std::min (n + raccord, static_cast<int> (p.son[0].size()));
        float crete = 0.0f;
        for (int c = 0; c < 2; ++c)
        {
            vive[c].copier (p.son[c].data(), p.longueur);
            for (int i = 0; i < p.longueur; i += 7)
                crete = std::max (crete, std::abs (p.son[c][static_cast<size_t> (i)]));
        }
        p.audible = crete > audible_;
        p.reste = 1.0f;
    }

    Stereo lire (int l, float& w) const noexcept
    {
        const auto& p = prises[ici];
        const int place = age % l, debut = p.longueur - l;
        // Les dernieres millisecondes glissent vers ce qui precedait la prise : le tour suivant s'enchaine sans marche.
        w = place < l - raccord ? 0.0f : static_cast<float> (place - (l - raccord) + 1) / static_cast<float> (raccord);
        const auto un = [&] (int c) {
            const auto& s = p.son[c];
            const float a = s[static_cast<size_t> (debut + place)];
            return w <= 0.0f ? a : a + w * (s[static_cast<size_t> (std::max (0, debut + place - l))] - a);
        };
        return { un (0), un (1) };
    }

    Stereo enBoucle (double position) noexcept
    {
        const double lieu = (position + 1.0e-7) / cycle;
        const bool veut = tenu ? silence < patience() : lieu - std::floor (lieu) >= 0.75;
        // Tenue, elle attend que le morceau ait joue une duree entiere : sinon elle bouclerait sur du silence.
        if (veut && ! actif && ouvert <= 0.0f && (! tenu || depuis >= longueurVoulue + raccord))
        {
            prendre (reserve);
            pasPris = pasVoulu;
            longueur = ancienne = std::min (longueurVoulue, prises[ici].longueur - raccord);
            age = 0;
            tour = 0;
            gain = 1.0f;
            suivant = std::exp2 (-2.0f * chute);
            fondu = 1.0f;
            actif = true;
        }
        if (! veut)
            actif = false;
        ouvert = std::clamp (ouvert + (actif ? pasOuverture : -pasOuverture), 0.0f, 1.0f);
        if (ouvert <= 0.0f)
            return {};
        // Une autre duree pendant qu'on tient : la meme prise, relue plus court ou plus long. Un tempo qui tremble n'y change
        // rien ; a plus d'un centieme d'ecart, la boucle le suit.
        if (const int l = std::min (longueurVoulue, prises[ici].longueur - raccord);
            tenu && fondu >= 1.0f && l != longueur && (pasVoulu != pasPris || std::abs (l - longueur) > longueur / 100))
        {
            pasPris = pasVoulu;
            age %= longueur;
            tour = age / l;
            ancienne = longueur;
            longueur = l;
            fondu = 0.0f;
        }
        if (const int t = age / longueur; t != tour)
        {
            tour = t;
            gain = std::exp2 (-2.0f * chute * static_cast<float> (t)); // jusqu'a 12 dB de moins a chaque tour
            suivant = std::exp2 (-2.0f * chute * static_cast<float> (t + 1));
        }
        float w = 0.0f, w2 = 0.0f;
        auto y = lire (longueur, w);
        if (fondu < 1.0f)
        {
            const auto z = lire (ancienne, w2);
            y = { z.g + fondu * (y.g - z.g), z.d + fondu * (y.d - z.d) };
            fondu = std::min (1.0f, fondu + pasOuverture);
        }
        ++age;
        const float k = gain + w * (suivant - gain);
        return { y.g * k, y.d * k };
    }

    float tirer() noexcept { return static_cast<float> (hasard() - hasard.min()) / static_cast<float> (hasard.max() - hasard.min()); }

    Stereo enGrains() noexcept
    {
        const bool fige = bascule.sorte == gel;
        const int duree = fige ? grain : std::clamp (longueur / 2, static_cast<int> (0.03 * sr), grain);
        Stereo y {};
        for (auto& v : voix)
        {
            if (v.age >= duree)
            {
                v.age = 0;
                const float ou = tirer(), cote = tirer(), chance = tirer();
                if (fige)
                {
                    v.recul = static_cast<int> (ou * static_cast<float> (std::max (0, prises[ici].longueur - grain - 2)));
                    v.g = v.d = 0.72f;
                }
                else
                {
                    const int huitieme = std::min (7, static_cast<int> (ou * 8.0f));
                    v.recul = std::max (1, (huitieme + 1) * longueur / 8);
                    const float force_ = chance < 0.75f * chute ? 0.0f : 0.95f, bord = 0.5f * static_cast<float> (pi) * (0.15f + 0.7f * cote);
                    v.g = force_ * 1.2f * std::cos (bord);
                    v.d = force_ * 1.2f * std::sin (bord);
                }
            }
            // Deux grains a mi-chemin se completent exactement : le total ne tremble pas.
            const float u = static_cast<float> (v.age) / static_cast<float> (duree), t = 1.0f - std::abs (2.0f * u - 1.0f), f = t * t * (3.0f - 2.0f * t);
            if (v.g + v.d > 0.0f)
            {
                if (fige)
                {
                    y.g += f * v.g * figer (0, v.recul + v.age);
                    y.d += f * v.d * figer (1, v.recul + v.age);
                }
                else
                {
                    y.g += f * v.g * vive[0].lire (v.recul);
                    y.d += f * v.d * vive[1].lire (v.recul);
                }
            }
            ++v.age;
        }
        if (fige)
        {
            const float baisse = 1.0f - chute * static_cast<float> (4.0 / std::max (0.25 * sr, static_cast<double> (longueur)));
            for (auto& p : prises)
                p.reste *= baisse;
        }
        return y;
    }
    float figer (int c, int i) const noexcept
    {
        const auto un = [c, i] (const Prise& p) { return i < p.longueur ? p.reste * p.son[c][static_cast<size_t> (i)] : 0.0f; };
        const float neuf = un (prises[ici]);
        return fondu >= 1.0f ? neuf : fondu * neuf + (1.0f - fondu) * un (prises[ici ^ 1]);
    }

    static constexpr double jamais = -1.0e15;
    static constexpr float audible_ = canopee::audible;
    static constexpr int nombreDeGrains = 4;
    static constexpr std::uint32_t graine = 1771; // l'annee ou Linne a nomme l'arbre
    double sr = 48000.0, cycle = 4.0, periodeGel = 1.0, avant = jamais;
    int voulue = 0, longueurVoulue = 12000, longueur = 12000, ancienne = 12000, reserve = 12000, raccord = 144, grain = 8640, ici = 0, age = 0, tour = 0, silence = 0, depuis = 0, trou = 0, patienceCourte = 12000, pasVoulu = 0, pasPris = 0;
    bool allume = false, tenu = false, actif = false;
    float chute = 0.0f, ouvert = 0.0f, fondu = 1.0f, gain = 1.0f, suivant = 1.0f, pasOuverture = 0.005f;
    Ligne vive[2];
    Prise prises[2];
    Grain voix[nombreDeGrains];
    std::minstd_rand hasard { graine };
    Bascule bascule;
    droz::Smoother force;
};

//======================================================================================================================
/** Les quatre greffes, et ce que demande un morceau entier. `Canopee::greffer` les branche dans la chaine. */
class JeunesArbres
{
public:
    void preparer (double frequence)
    {
        sr = frequence;
        erable.preparer (sr);
        hetre.preparer (sr);
        bouleau.preparer (sr);
        ginkgo.preparer (sr);
        protege.reset (sr, 15.0f);
        compense.reset (sr, lent);
        bord.reset (sr, 60.0f);
        mesure = 1.0f - std::exp (-1.0f / (0.3f * static_cast<float> (sr)));
        mesureVive = 1.0f - std::exp (-1.0f / (0.03f * static_cast<float> (sr)));
        for (auto& f : graves)
            f.regle (sr, 160.0f, 0.70710678f);
    }
    /** Ce qui sonnait est oublie : filtres et mesures, pas ce que le ginkgo a entendu. */
    void vider() noexcept
    {
        erable.vider();
        hetre.vider();
        for (auto& f : graves)
            f.reset();
        repartir();
    }
    /** Le son sort du repos : le gain d'avant ne veut plus rien dire. */
    void repartir() noexcept
    {
        forceEntree = forceSortie = forceVive = 0.0f;
        compense.snap (1.0f);
    }
    void poser (const Reglages& r, double bpm) noexcept
    {
        erable.poser (r.erable);
        hetre.poser (r.hetre);
        bouleau.poser (r.bouleau, bpm);
        ginkgo.poser (r.ginkgo, bpm);
        protege.snap (r.graveProtege ? 1.0f : 0.0f);
        bord.snap (r.morceauEntier ? 1.0f : 0.0f);
        compense.snap (1.0f);
        suitLeVolume = r.volumeCompense;
        vider();
    }
    /** `agit` : un effet au moins est en route. */
    void regler (const Reglages& r, double position, double bpm, bool agit) noexcept
    {
        erable.regler (r.erable);
        hetre.regler (r.hetre, position);
        bouleau.regler (r.bouleau, bpm);
        ginkgo.regler (r.ginkgo, bpm);
        protege.setTarget (r.graveProtege ? 1.0f : 0.0f);
        bord.setTarget (r.morceauEntier ? 1.0f : 0.0f);
        suitLeVolume = r.volumeCompense;
        // De 6 dB de moins a 3 dB de plus. Tout relache : le morceau revient vite a son niveau exact.
        if (const bool vite = ! agit; vite != presse)
        {
            presse = vite;
            compense.reset (sr, vite ? 20.0f : lent);
        }
        if (! suitLeVolume || ! agit)
            compense.setTarget (1.0f);
        else if (faible())
            compense.setTarget (compense.current()); // plus rien n'entre : les queues finissent a leur niveau
        else if (forceEntree > 1.0e-6f)
            compense.setTarget (std::clamp (std::sqrt (forceEntree / std::max (1.0e-9f, forceSortie)), 0.5f, 1.41f));
    }
    static bool veut (const Reglages& r) noexcept { return r.erable.dose > 0.0f || Hetre::agit (r.hetre.dose) || r.bouleau.dose > 0.0f || r.ginkgo.dose > 0.0f; }
    void recommencer() noexcept { ginkgo.recommencer(); }

    /** Une fois par echantillon, avant tout le reste : met le grave de cote (Linkwitz-Riley, 24 dB par octave : les deux
        bandes se recollent a plat) et rend ce qui va aux arbres. */
    Stereo separer (Stereo x) noexcept
    {
        const float avant = p;
        p = protege.next();
        grave = {};
        if (p <= 0.0f)
            return x;
        if (avant <= 0.0f)
        {
            for (auto& f : graves)
                f.reset();
            hetre.viderLeGrave();
        }
        const auto bas = [this] (int c, float e) { return graves[1].passeBas (c, graves[0].passeBas (c, e)); };
        const auto dessus = [this] (int c, float e) { return e + p * (graves[3].passeHaut (c, graves[2].passeHaut (c, e)) - e); };
        grave = { p * bas (0, x.g), p * bas (1, x.d) };
        return { dessus (0, x.g), dessus (1, x.d) };
    }
    /** Du chene au tremble. */
    Stereo milieu (Stereo sature) noexcept
    {
        broye = erable.traiter (sature);
        return filtre = hetre.traiter (broye, p > 0.0f ? &grave : nullptr);
    }
    /** Du tremble aux queues. Rend le son entier ; `pomper` rend ce qui sort en direct. `brut`, `part` : le son d'origine et
        la part des effets. Au repos le ginkgo retient le son d'origine : il y revient sans marche dans sa memoire. */
    Stereo fin (Stereo x, double position, Stereo brut, float part) noexcept
    {
        coupe = bouleau.traiter (x, position);
        // Le ginkgo rejoue aussi ce qui a sonne avant la separation : sa boucle n'a droit qu'au haut.
        haut = ginkgo.traiter (coupe, position, { brut.g + part * (coupe.g + grave.g - brut.g), brut.d + part * (coupe.d + grave.d - brut.d) }, repete, p > 0.0f ? &graves[4] : nullptr, p);
        return { haut.g + grave.g, haut.d + grave.d };
    }
    /** La pompe sur le son direct. */
    Stereo pomper (float gain) const noexcept { return { haut.g * gain + grave.g, haut.d * gain + grave.d }; }

    /** Le gain qui garde au morceau la force qu'il avait en entrant. */
    float compenser (Stereo entre, Stereo sort) noexcept
    {
        if (suitLeVolume)
        {
            const float e = entre.g * entre.g + entre.d * entre.d;
            forceVive += mesureVive * (e - forceVive);
            if (faible())
                return compense.next();
            forceEntree += mesure * (e - forceEntree);
            forceSortie += mesure * (sort.g * sort.g + sort.d * sort.d - forceSortie);
        }
        return compense.next();
    }
    /** Ou commence l'arrondi de la sortie : -2 dB sur une piste, -0,5 dB sur un morceau deja masterise. */
    float seuil() noexcept { return 0.8f + 0.15f * bord.next(); }

    bool sonne() const noexcept { return ginkgo.sonne(); }
    void ecouter (Stereo x) noexcept { ginkgo.ecouter (x); }

    // Pour l'ecran. Le hetre et le bouleau enlevent : ils montrent ce qui passe.
    Stereo vuErable (Stereo sature) const noexcept { return { broye.g - sature.g, broye.d - sature.d }; }
    Stereo vuHetre() const noexcept { return hetre.dort() ? Stereo {} : Stereo { filtre.g + grave.g, filtre.d + grave.d }; }
    Stereo vuBouleau() const noexcept { return bouleau.dort() ? Stereo {} : coupe; }
    Stereo vuGinkgo() const noexcept { return repete; }

private:
    bool faible() const noexcept { return forceVive < 0.03f * forceEntree; }

    static constexpr float lent = 60.0f;
    double sr = 48000.0;
    float p = 0.0f, mesure = 0.0f, mesureVive = 0.0f, forceEntree = 0.0f, forceSortie = 0.0f, forceVive = 0.0f;
    bool suitLeVolume = false, presse = false;
    Stereo grave, broye, filtre, coupe, haut, repete;
    Erable erable;
    Hetre hetre;
    Bouleau bouleau;
    Ginkgo ginkgo;
    droz::FiltreSVF graves[6]; // deux pour le grave, deux pour le haut, deux pour la boucle
    droz::Smoother protege, compense, bord;
};
} // namespace canopee
