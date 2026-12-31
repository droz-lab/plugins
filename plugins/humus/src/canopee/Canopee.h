// Canopee : la chaine d'effets de la famille vegetale. Dans Humus aujourd'hui, en plugin seul ensuite : ce dossier ne
// depend ni de JUCE ni du moteur de Humus, seulement de libs/droz_dsp.
//
//   entree -> chene (saturation) -> tremble (mouvement) -> [son direct] -+-> sortie
//                                                          |-> saule ----+
//                                                          +-> sequoia --+   (le saule nourrit aussi le sequoia)
//
// La pompe baisse les queues, ou tout le son, a chaque coup de kick.
#pragma once

#include "Arbres.h"

#include <cstdint>

namespace canopee
{
/** Les huit voix de Compost, dans son ordre, puis Libre. Numeros stables : le futur plugin seul les gardera. */
enum class Role : int { basse, accords, arpege, melodie, nappe, contrechant, batterie, fx, libre };

/** Duree d'une repetition du saule, ou d'un tour du tremble en tremolo, en noires. Numeros stables. */
constexpr int nombreDePas = 11;
inline double noires (int pas) noexcept
{
    static constexpr double n[nombreDePas] = { 4.0, 2.0, 1.5, 1.0, 0.75, 2.0 / 3.0, 0.5, 0.375, 1.0 / 3.0, 0.25, 0.125 };
    return n[std::clamp (pas, 0, nombreDePas - 1)];
}

/** En unites lisibles. Toutes les doses a zero : le son passe sans etre touche, au bit pres. */
struct Reglages
{
    Role role = Role::libre;
    float ouverture = 0.0f; // 0 a 1 : une montee (Cosmogony) ouvre les queues, jusqu'au double
    bool direct = true; // faux sur une piste de retour : seules les queues sortent
    float espace = 0.5f; // la macro Espace : 0 = pas de queue, 0,5 = les doses telles quelles, 1 = le double

    struct { float dose = 0.0f, couleur = 0.5f; int sorte = Chene::chaude; } chene;
    struct { float dose = 0.0f, hertz = 0.6f; int pas = 6, sorte = Tremble::choeur; } tremble;
    struct { float dose = 0.0f, retours = 0.4f, couleur = 0.5f; int pas = 4, sorte = Saule::pingPong; } saule;
    struct { float dose = 0.0f, taille = 0.5f, couleur = 0.5f, recul = 0.02f; } sequoia; // recul en secondes
    struct { float dose = 0.0f, retour = 0.5f; bool chaqueTemps = false, tout = false; } pompe; // retour en noires
};

/** La pompe : baisse au coup de kick, puis remonte en (1 - t / L)^2, comme le ducking de Compost. */
class Pompe
{
public:
    void preparer (double sr) noexcept
    {
        gain.reset (sr, 1.5f);
        gain.snap (1.0f);
        oublier();
    }
    void oublier() noexcept
    {
        for (auto& k : kicks)
            k = jamais;
    }
    void noter (double position) noexcept
    {
        kicks[prochain] = position;
        prochain = (prochain + 1) % nombre;
    }
    /** Une fois par tranche : le dernier coup avant `fin`. */
    void viser (double fin) noexcept
    {
        dernier = jamais;
        for (const auto k : kicks)
            if (k <= fin)
                dernier = std::max (dernier, k);
    }
    float traiter (double position, float dose, double retour, bool chaqueTemps) noexcept
    {
        // Le petit ecart : la position recalculee a chaque bloc tombe un rien avant ou apres le temps, selon la taille du bloc.
        const double ici = position + 1.0e-7, t = ici - (chaqueTemps ? std::floor (ici) : dernier);
        const double reste = t < 0.0 || t >= retour ? 0.0 : 1.0 - t / retour;
        gain.setTarget (1.0f - dose * static_cast<float> (reste * reste));
        return gain.next();
    }
    bool repos() const noexcept { return gain.current() >= 1.0f; }

private:
    static constexpr double jamais = -1.0e15;
    static constexpr int nombre = 16;
    double kicks[nombre] {}, dernier = jamais;
    int prochain = 0;
    droz::Smoother gain;
};

/** Ce que chaque arbre ajoute au son, pour un ecran : le chene et le tremble ce qu'ils changent, le saule et le sequoia
    leur queue telle qu'elle sort. Quatre tampons stereo d'un bloc. */
struct Prises
{
    static constexpr int nombre = 4;
    Stereo* arbres[nombre] {};
};

class Canopee
{
public:
    /** Hors du fil audio : reserve la memoire. */
    void preparer (double frequence)
    {
        sr = frequence > 0.0 ? frequence : 48000.0;
        chene.preparer (sr);
        tremble.preparer (sr);
        saule.preparer (sr);
        sequoia.preparer (sr);
        pompe.preparer (sr);
        Chene::niveauDe (0, 0.0f); // calcule la table ici, pas sur le fil audio
        ecorce::F (ecorce::chaude, 0.0);
        presence.preparer (sr);
        doseTout.reset (sr, 15.0f);
        doseQueues.reset (sr, 15.0f);
        partDirecte.reset (sr, 15.0f);
        position = 0.0;
        grille = calme = 0;
        calmeMax = static_cast<int> (0.1 * sr);
        bpm = 120.0;
        joue = regle = false;
        cible = {};
        gainPompe = 1.0f;
        poser();
    }

    void regler (const Reglages& r) noexcept
    {
        const auto garder = [] (float neuf, float& vieux, float bas, float haut) { if (std::isfinite (neuf)) vieux = std::clamp (neuf, bas, haut); };
        cible.role = r.role;
        cible.direct = r.direct;
        garder (r.espace, cible.espace, 0.0f, 1.0f);
        garder (r.ouverture, cible.ouverture, 0.0f, 1.0f);
        garder (r.chene.dose, cible.chene.dose, 0.0f, 1.0f);
        garder (r.chene.couleur, cible.chene.couleur, 0.0f, 1.0f);
        cible.chene.sorte = r.chene.sorte;
        garder (r.tremble.dose, cible.tremble.dose, 0.0f, 1.0f);
        garder (r.tremble.hertz, cible.tremble.hertz, 0.01f, 20.0f);
        cible.tremble.pas = r.tremble.pas;
        cible.tremble.sorte = r.tremble.sorte;
        garder (r.saule.dose, cible.saule.dose, 0.0f, 1.0f);
        garder (r.saule.retours, cible.saule.retours, 0.0f, 1.0f);
        garder (r.saule.couleur, cible.saule.couleur, 0.0f, 1.0f);
        cible.saule.pas = r.saule.pas;
        cible.saule.sorte = r.saule.sorte;
        garder (r.sequoia.dose, cible.sequoia.dose, 0.0f, 1.0f);
        garder (r.sequoia.taille, cible.sequoia.taille, 0.0f, 1.0f);
        garder (r.sequoia.couleur, cible.sequoia.couleur, 0.0f, 1.0f);
        garder (r.sequoia.recul, cible.sequoia.recul, 0.0f, 0.2f);
        garder (r.pompe.dose, cible.pompe.dose, 0.0f, 1.0f);
        garder (r.pompe.retour, cible.pompe.retour, 0.05f, 4.0f);
        cible.pompe.chaqueTemps = r.pompe.chaqueTemps;
        cible.pompe.tout = r.pompe.tout && r.role != Role::batterie; // le kick ne se pompe pas lui-meme
        if (! regle)
            poser(); // les premiers reglages s'appliquent sans glisser
        regle = true;
    }

    /** Debut de bloc. `noires` : la position de l'hote ; sans hote ou a l'arret, l'horloge avance seule. */
    void transport (double tempo, double positionNoires, bool lecture) noexcept
    {
        if (std::isfinite (tempo) && tempo > 0.0)
            bpm = std::clamp (tempo, 20.0, 999.0);
        if (lecture && std::isfinite (positionNoires))
        {
            if (! joue) // un depart de lecture sonne toujours pareil
            {
                tremble.recommencer();
                saule.recommencer();
                sequoia.recommencer();
            }
            // Saut, boucle, depart : un coup garde retomberait a chaque passage. Ceux du bloc arrivent juste apres.
            if (! joue || std::abs (positionNoires - position) > 0.02)
                pompe.oublier();
            position = positionNoires;
        }
        joue = lecture;
    }

    /** Un coup de kick, a sa date en noires. Apres `transport`. Un coup hors d'atteinte (autre morceau, ancien message)
        est ignore. A l'arret, la date de l'hote ne veut rien dire : le coup compte tout de suite. */
    void kick (double date) noexcept
    {
        if (! joue)
            pompe.noter (position);
        else if (std::isfinite (date) && date > position - 1.0 && date < position + 1.0)
            pompe.noter (date);
    }

    /** Traite sur place. */
    void rendre (float* g, float* d, int n, const Prises* prises = nullptr) noexcept
    {
        const double parEchantillon = bpm / (60.0 * sr);
        const auto montrer = [prises] (int arbre, int i, Stereo v) { if (prises != nullptr) prises->arbres[arbre][i] = v; };
        if (dort())
        {
            for (int a = 0; a < Prises::nombre; ++a)
                for (int i = 0; prises != nullptr && i < n; ++i)
                    montrer (a, i, {});
            position += n * parEchantillon;
            grille = (grille + n) % tranche;
            return;
        }
        for (int i = 0; i < n; ++i)
        {
            if (grille == 0)
                reglerTranche();
            grille = (grille + 1) % tranche;
            const Stereo x { g[i], d[i] };
            const bool entend = std::abs (x.g) + std::abs (x.d) > 1.0e-9f;
            if (! entend && calme >= calmeMax)
            {
                for (int a = 0; a < Prises::nombre; ++a)
                    montrer (a, i, {});
                g[i] = d[i] = 0.0f; // plus rien n'entre ni ne sonne : silence exact, sans calcul
                position += parEchantillon;
                continue;
            }
            if (entend && calme >= calmeMax)
            {
                chene.vider();
                tremble.vider();
            }
            presence.avancer (enService, 0);
            const auto sature = chene.traiter (x);
            const auto direct = tremble.traiter (sature);
            const auto e = saule.traiter (direct);
            const auto r = sequoia.traiter ({ direct.g + 0.5f * e.g, direct.d + 0.5f * e.d });
            const float p = pompe.traiter (position, 1.0f, static_cast<double> (cible.pompe.retour), cible.pompe.chaqueTemps && joue);
            const float queues = 1.0f - doseQueues.next() * (1.0f - p), tout = 1.0f - doseTout.next() * (1.0f - p);
            gainPompe = queues;
            position += parEchantillon;
            const float part = partDirecte.next(), son = tout * part;
            montrer (0, i, { sature.g - x.g, sature.d - x.d });
            montrer (1, i, { direct.g - sature.g, direct.d - sature.d });
            montrer (2, i, { e.g * queues, e.d * queues });
            montrer (3, i, { r.g * queues, r.d * queues });
            const float sg = arrondir (direct.g * son + (e.g + r.g) * queues), sd = arrondir (direct.d * son + (e.d + r.d) * queues);
            if (! std::isfinite (sg) || ! std::isfinite (sd))
            {
                poser(); // tout repart a neuf, sur un silence
                g[i] = d[i] = 0.0f;
                continue;
            }
            g[i] = x.g + presence.part * (sg - x.g);
            d[i] = x.d + presence.part * (sd - x.d);
            const bool sonne = entend || ! saule.dort() || ! sequoia.dort() || std::abs (g[i]) + std::abs (d[i]) > audible;
            calme = sonne ? 0 : calme + 1;
        }
    }

    /** Vrai quand rien ne change le son : doses a zero et queues finies. */
    bool dort() const noexcept { return ! veut() && presence.part <= 0.0f && saule.dort() && sequoia.dort(); }

    /** Ce que la pompe laisse des queues, de 0 a 1 : pour l'ecran. */
    float ouverturePompe() const noexcept { return gainPompe; }

private:
    bool veut() const noexcept
    {
        return ! cible.direct || cible.chene.dose > 0.0f || cible.tremble.dose > 0.0f || envoi (cible.saule.dose) > 0.0f || envoi (cible.sequoia.dose) > 0.0f
               || (cible.pompe.dose > 0.0f && cible.pompe.tout);
    }
    float envoi (float dose) const noexcept { return std::min (1.0f, dose * 2.0f * cible.espace * (1.0f + cible.ouverture)); }

    /** Ce que le role laisse entrer dans les queues : le grave reste sec, plus haut pour la basse et la batterie. */
    struct Place { float saule, sequoia, tremble; };
    static Place placeDe (Role r) noexcept
    {
        switch (r)
        {
            case Role::basse:    return { 260.0f, 320.0f, 180.0f };
            case Role::batterie: return { 220.0f, 260.0f, 150.0f };
            case Role::fx:       return { 120.0f, 150.0f, 120.0f };
            case Role::libre:    return { 100.0f, 120.0f, 120.0f };
            case Role::accords: case Role::arpege: case Role::melodie: case Role::nappe: case Role::contrechant: break;
        }
        return { 180.0f, 220.0f, 140.0f };
    }

    void reglerTranche() noexcept
    {
        const auto place = placeDe (cible.role);
        const auto& c = cible;
        enService = veut() || ! saule.dort() || ! sequoia.dort();
        chene.regler (c.chene.dose, c.chene.couleur, c.chene.sorte);
        const double tour = noires (c.tremble.pas);
        tremble.regler (c.tremble.dose, c.tremble.sorte, c.tremble.hertz, joue, position, tour, bpm, place.tremble);
        saule.regler (envoi (c.saule.dose), c.saule.sorte, noires (c.saule.pas) * 60.0 / bpm, c.saule.retours, c.saule.couleur, place.saule);
        sequoia.regler (envoi (c.sequoia.dose), c.sequoia.taille, c.sequoia.couleur, c.sequoia.recul, place.sequoia);
        pompe.viser (position + tranche * bpm / (60.0 * sr));
        partDirecte.setTarget (c.direct ? 1.0f : 0.0f);
        doseQueues.setTarget (c.pompe.dose);
        doseTout.setTarget (c.pompe.tout ? c.pompe.dose : 0.0f);
    }

    /** Rien ne change jusqu'a -2 dB, puis les cretes s'arrondissent : la sortie ne depasse jamais 0 dB. */
    static float arrondir (float x) noexcept
    {
        constexpr float seuil = 0.8f, place = 0.2f;
        const float a = std::abs (x);
        return a <= seuil ? x : std::copysign (seuil + place * std::tanh ((a - seuil) / place), x);
    }

    void poser() noexcept
    {
        chene.poser (cible.chene.dose, cible.chene.couleur, cible.chene.sorte);
        tremble.poser (cible.tremble.dose, cible.tremble.sorte);
        saule.poser (envoi (cible.saule.dose), cible.saule.sorte);
        sequoia.poser (envoi (cible.sequoia.dose));
        partDirecte.snap (cible.direct ? 1.0f : 0.0f);
        doseQueues.snap (cible.pompe.dose);
        doseTout.snap (cible.pompe.tout ? cible.pompe.dose : 0.0f);
        enService = veut();
        presence.poser (enService, 0);
    }

    double sr = 48000.0, bpm = 120.0, position = 0.0;
    bool joue = false, regle = false, enService = false;
    int grille = 0, calme = 0, calmeMax = 4800;
    float gainPompe = 1.0f;
    Reglages cible;
    Chene chene;
    Tremble tremble;
    Saule saule;
    Sequoia sequoia;
    Pompe pompe;
    Bascule presence;
    droz::Smoother doseQueues, doseTout, partDirecte;
};
} // namespace canopee
