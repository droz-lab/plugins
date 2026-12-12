// Looper de Cosmogony, en C++ pur : des prises calees sur la grille (la mesure de l'hote).
// Une prise d'automation enregistre ce que fait la main sur un reglage (energie, densite...) et le rejoue en boucle
// (moteur droz::pulsar, le geste enregistre de Pulsar). Une prise MIDI enregistre les notes jouees sur le canal du
// looper et les rejoue. Les prises s'empilent ; chacune se coupe ou se supprime seule. Taille fixe, sans allocation :
// tout se fait dans processBlock. Plus tard : prises audio.
#pragma once

#include <droz/pulsar.h>

#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>

namespace cosmo::looper
{
constexpr int nbPrises = 8;
constexpr int maxNotes = 512;

/** Ce qu'une prise enregistre. Les identifiants sont gardes dans l'etat : ajouter en fin seulement. */
enum class Cible : uint8_t { energie = 0, densite, complexite, symetrie, swing, humain, midi };
constexpr int nbCibles = 7;
constexpr int nbCiblesAutomation = 6;

inline const char* nomCible (Cible c) noexcept
{
    static const char* n[nbCibles] = { "Énergie", "Densité", "Complexité", "Symétrie", "Swing", "Humanisation", "MIDI" };
    const int i = (int) c;
    return n[i < 0 || i >= nbCibles ? 0 : i];
}

using Phase = droz::pulsar::Phase;

struct NoteMidi
{
    double t = 0.0;      // en noires depuis le debut de la prise
    uint8_t statut = 0;  // 0x90 note on, 0x80 note off (canal ajoute a la sortie)
    uint8_t note = 0;
    uint8_t force = 0;
    uint8_t reserve = 0;
};

/** La partie MIDI d'une prise : memes phases que Pulsar (attente -> enregistre -> boucle). */
struct BoucleMidi
{
    Phase phase = Phase::vide;
    double origine = 0.0;
    int mesures = 2;
    int longueurDemandee = 2;
    bool finirTot = false;
    std::array<NoteMidi, maxNotes> notes {};
    int nb = 0;
    std::bitset<128> ouvertes;   // notes tenues pendant l'enregistrement
    std::bitset<128> jouees;     // notes que la boucle a allumees (a eteindre si on coupe)
};

struct Prise
{
    bool utilisee = false;
    bool muette = false;
    Cible cible = Cible::energie;
    droz::pulsar::Pulsar automation;
    BoucleMidi midi;

    Phase phase() const noexcept { return cible == Cible::midi ? midi.phase : automation.etat(); }
    int mesures() const noexcept { return cible == Cible::midi ? midi.mesures : automation.longueur(); }
    double origine() const noexcept { return cible == Cible::midi ? midi.origine : automation.origineNoires(); }
    float progression (double position, double noiresParMesure) const noexcept
    {
        if (cible != Cible::midi)
            return automation.progression (position, noiresParMesure);
        if (midi.phase != Phase::enregistre && midi.phase != Phase::boucle)
            return 0.0f;
        const double l = midi.mesures * (noiresParMesure > 0.0 ? noiresParMesure : 4.0);
        double t = std::fmod (position - midi.origine, l);
        if (t < 0.0)
            t += l;
        return (float) (t / l);
    }
};

class Looper
{
public:
    /** Nouvelle prise sur une cible, armee : l'enregistrement part a la prochaine mesure. -1 si les 8 sont prises. */
    int nouvelle (Cible c, int mesures) noexcept
    {
        for (int i = 0; i < nbPrises; ++i)
        {
            auto& p = prises[(size_t) i];
            if (p.utilisee)
                continue;
            p = Prise {};
            p.utilisee = true;
            p.cible = c;
            const int m = std::clamp (mesures, 1, droz::pulsar::maxMesures);
            if (c == Cible::midi)
            {
                p.midi.longueurDemandee = m;
                p.midi.phase = Phase::attente;
            }
            else
            {
                p.automation.longueur (m);
                p.automation.rec();
            }
            return i;
        }
        return -1;
    }

    /** Rec sur une prise qui enregistre : boucler tout de suite (raccourcie a la mesure entiere suivante). */
    void finir (int i) noexcept
    {
        if (! valide (i))
            return;
        auto& p = prises[(size_t) i];
        if (p.cible == Cible::midi)
        {
            if (p.midi.phase == Phase::enregistre)
                p.midi.finirTot = true;
        }
        else if (p.automation.etat() == Phase::enregistre)
            p.automation.rec();
    }

    /** Supprime une prise. Ses notes encore allumees sont a eteindre : voir aEteindre(). */
    void supprimer (int i) noexcept
    {
        if (! valide (i))
            return;
        eteindre |= prises[(size_t) i].midi.jouees;
        prises[(size_t) i] = Prise {};
        ++version_;
    }

    void muter (int i, bool m) noexcept
    {
        if (! valide (i))
            return;
        auto& p = prises[(size_t) i];
        if (m && ! p.muette)
        {
            eteindre |= p.midi.jouees;
            p.midi.jouees.reset();
        }
        p.muette = m;
        ++version_;
    }

    void toutSupprimer() noexcept
    {
        for (int i = 0; i < nbPrises; ++i)
            if (prises[(size_t) i].utilisee)
                supprimer (i);
    }

    /**
        Un bloc, pour une cible d'automation : la valeur de la main passe par chaque prise de cette cible, dans
        l'ordre (la derniere qui boucle l'emporte). mainTenue : la main a la priorite sur les boucles.
    */
    float automation (Cible c, double debut, double fin, double noiresParMesure, float valeurMain, bool mainTenue) noexcept
    {
        float v = valeurMain;
        for (auto& p : prises)
        {
            if (! p.utilisee || p.cible != c)
                continue;
            const auto avant = p.automation.etat();
            p.automation.main (mainTenue);
            const float r = p.automation.avancer (debut, fin, noiresParMesure, valeurMain);
            if (p.automation.etat() != avant)
                ++version_;
            if (! p.muette)
                v = r;
        }
        return std::clamp (v, 0.0f, 1.0f);
    }

    /** Une note recue sur le canal du looper, a la position `pos` (en noires). Va dans les prises MIDI qui enregistrent. */
    void entree (double pos, bool noteOn, int note, int force) noexcept
    {
        if (note < 0 || note > 127)
            return;
        for (auto& p : prises)
        {
            auto& b = p.midi;
            if (! p.utilisee || p.cible != Cible::midi || b.phase != Phase::enregistre || b.nb >= maxNotes)
                continue;
            const double t = pos - b.origine;
            if (t < 0.0)
                continue;
            if (! noteOn && ! b.ouvertes.test ((size_t) note))
                continue; // un relache d'une note jouee avant l'enregistrement
            b.notes[(size_t) b.nb++] = { t, (uint8_t) (noteOn ? 0x90 : 0x80), (uint8_t) note, (uint8_t) std::clamp (force, 1, 127), 0 };
            b.ouvertes.set ((size_t) note, noteOn);
        }
    }

    /**
        Avance les prises MIDI sur [debut, fin) et rejoue leurs notes : sortie(position en noires, noteOn, note, force).
        Les notes a eteindre (prise coupee ou supprimee) sortent aussi, au debut du bloc.
    */
    template <typename Sortie>
    void avancerMidi (double debut, double fin, double noiresParMesure, Sortie&& sortie) noexcept
    {
        const double mesure = noiresParMesure > 0.0 ? noiresParMesure : 4.0;
        if (fin < debut)
            debut = fin;
        if (eteindre.any())
        {
            for (int n = 0; n < 128; ++n)
                if (eteindre.test ((size_t) n))
                    sortie (debut, false, n, 0);
            eteindre.reset();
        }
        for (auto& p : prises)
        {
            if (! p.utilisee || p.cible != Cible::midi)
                continue;
            auto& b = p.midi;
            if (b.phase == Phase::attente)
            {
                const double depart = std::ceil (debut / mesure - 1e-9) * mesure;
                if (depart < fin)
                {
                    b.phase = Phase::enregistre;
                    b.origine = depart;
                    b.mesures = b.longueurDemandee;
                    b.nb = 0;
                    b.ouvertes.reset();
                    b.finirTot = false;
                    ++version_;
                }
            }
            if (b.phase == Phase::enregistre)
            {
                if (b.finirTot)
                {
                    const double fait = std::max (0.0, fin - b.origine);
                    b.mesures = std::clamp ((int) std::ceil (fait / mesure - 1e-9), 1, droz::pulsar::maxMesures);
                    b.finirTot = false;
                }
                const double longueur = b.mesures * mesure;
                if (fin - b.origine >= longueur)
                {
                    // Fin de l'enregistrement : les notes encore tenues s'eteignent juste avant la fin de la boucle.
                    for (int n = 0; n < 128 && b.nb < maxNotes; ++n)
                        if (b.ouvertes.test ((size_t) n))
                            b.notes[(size_t) b.nb++] = { longueur - 1.0e-3, 0x80, (uint8_t) n, 0, 0 };
                    b.ouvertes.reset();
                    std::sort (b.notes.begin(), b.notes.begin() + b.nb, [] (const NoteMidi& x, const NoteMidi& y) { return x.t < y.t; });
                    b.phase = Phase::boucle;
                    ++version_;
                    // Le reste du bloc rejoue deja la boucle depuis son debut.
                    jouer (p, b.origine + longueur, fin, mesure, sortie);
                }
                continue;
            }
            if (b.phase == Phase::boucle && ! p.muette)
                jouer (p, debut, fin, mesure, sortie);
        }
    }

    /** Notes a eteindre tout de suite (transport arrete, plugin coupe) : toutes celles que les boucles ont allumees. */
    template <typename Sortie>
    void toutEteindre (double pos, Sortie&& sortie) noexcept
    {
        for (auto& p : prises)
        {
            eteindre |= p.midi.jouees;
            p.midi.jouees.reset();
        }
        for (int n = 0; n < 128; ++n)
            if (eteindre.test ((size_t) n))
                sortie (pos, false, n, 0);
        eteindre.reset();
    }

    const std::array<Prise, nbPrises>& toutes() const noexcept { return prises; }
    int nbUtilisees() const noexcept
    {
        int n = 0;
        for (const auto& p : prises)
            n += p.utilisee ? 1 : 0;
        return n;
    }
    /** Change a chaque evenement qui modifie ce qu'il faut sauver (fin d'enregistrement, suppression, coupure). */
    uint32_t version() const noexcept { return version_; }

    /** Recharge une prise sauvee (etat du plugin), dans la case i. */
    void chargerAutomation (int i, Cible c, bool muette, const float* points, int mesures, double origine) noexcept
    {
        if (i < 0 || i >= nbPrises || c == Cible::midi)
            return;
        auto& p = prises[(size_t) i];
        p = Prise {};
        p.utilisee = true;
        p.muette = muette;
        p.cible = c;
        p.automation.charger (points, mesures, origine);
        ++version_;
    }
    void chargerMidi (int i, bool muette, const NoteMidi* notes, int nb, int mesures, double origine) noexcept
    {
        if (i < 0 || i >= nbPrises)
            return;
        auto& p = prises[(size_t) i];
        p = Prise {};
        p.utilisee = true;
        p.muette = muette;
        p.cible = Cible::midi;
        auto& b = p.midi;
        b.mesures = b.longueurDemandee = std::clamp (mesures, 1, droz::pulsar::maxMesures);
        b.origine = origine;
        b.nb = std::clamp (nb, 0, maxNotes);
        for (int k = 0; k < b.nb; ++k)
            b.notes[(size_t) k] = notes[k];
        b.phase = Phase::boucle;
        ++version_;
    }

private:
    std::array<Prise, nbPrises> prises {};
    std::bitset<128> eteindre;
    uint32_t version_ = 0;

    bool valide (int i) const noexcept { return i >= 0 && i < nbPrises && prises[(size_t) i].utilisee; }

    template <typename Sortie>
    static void jouer (Prise& p, double debut, double fin, double mesure, Sortie& sortie) noexcept
    {
        auto& b = p.midi;
        const double longueur = b.mesures * mesure;
        if (longueur <= 0.0 || fin <= debut || b.nb == 0)
            return;
        // Position dans la boucle du debut du bloc ; le bloc peut passer la fin de la boucle (une fois au plus).
        double t0 = std::fmod (debut - b.origine, longueur);
        if (t0 < 0.0)
            t0 += longueur;
        const double duree = fin - debut;
        for (int tour = 0; tour < 2; ++tour)
        {
            const double a = tour == 0 ? t0 : 0.0;
            const double z = tour == 0 ? std::min (longueur, t0 + duree) : t0 + duree - longueur;
            if (z <= a)
                break;
            const double decalage = tour == 0 ? debut - t0 : debut - t0 + longueur;
            for (int k = 0; k < b.nb; ++k)
            {
                const auto& n = b.notes[(size_t) k];
                if (n.t < a || n.t >= z)
                    continue;
                const bool on = n.statut == 0x90;
                sortie (decalage + n.t, on, (int) n.note, (int) n.force);
                b.jouees.set ((size_t) n.note, on);
            }
            if (t0 + duree <= longueur)
                break;
        }
    }
};
} // namespace cosmo::looper
