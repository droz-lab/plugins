// Looper de Cosmogony, en C++ pur : des prises calees sur la grille (la mesure de l'hote).
// Mode mapping (12/12, Zomban) : Rec reste allume, chaque reglage touche devient une prise (une ligne) : un geste de
// Cosmogony (energie, densite...), un reglage d'un autre plugin Droz (cible externe : instance + numero, par Boson,
// voir droz/mappage.h) ou les notes du canal du looper (prise MIDI). Une prise d'automation enregistre la main puis
// boucle (droz::pulsar) ; une prise MIDI rejoue ses notes. Chacune se coupe ou se supprime seule ; une nouvelle prise
// sur une cible coupe les anciennes de la meme cible. Taille fixe (128 prises, 16 boucles MIDI), sans allocation :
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
constexpr int nbPrises = 128;
constexpr int nbBouclesMidi = 16;
constexpr int maxNotes = 512;

/** Ce qu'une prise enregistre. Les identifiants sont gardes dans l'etat : ajouter en fin seulement. */
enum class Cible : uint8_t { energie = 0, densite, complexite, symetrie, swing, humain, midi, externe };
constexpr int nbCibles = 8;
constexpr int nbCiblesAutomation = 6;

inline const char* nomCible (Cible c) noexcept
{
    static const char* n[nbCibles] = { "Énergie", "Densité", "Complexité", "Symétrie", "Swing", "Humanisation", "MIDI", "Externe" };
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
    int8_t boucle = -1;          // prise MIDI : sa boucle dans la reserve
    uint8_t source = 0;          // cible externe : droz::boson::Source du plugin
    uint64_t instance = 0;       // cible externe : instance Boson du plugin
    int32_t numero = 0;          // cible externe : numero du reglage dans ce plugin
    int64_t heureMs = 0;         // horodatage (ms depuis 1970), pour la liste
    int32_t mesure = 0;          // mesure de l'hote ou la prise a ete creee (1 = premiere)
    float valeurMain = 0.5f;     // cible externe : derniere valeur envoyee par la main
    bool mainTenue = false;      // cible externe : la main tient le reglage (priorite sur la boucle)
    int blocsSansGeste = 1000;   // cible externe : blocs depuis le dernier geste
    droz::pulsar::Pulsar automation;
};

/** Ce que l'interface lit d'une prise. */
struct Resume
{
    Phase phase = Phase::vide;
    int mesures = 0;
    double origine = 0.0;
};

class Looper
{
public:
    /** Nouvelle prise armee : l'enregistrement part a la prochaine mesure. Pleine : la plus ancienne prise coupee est
        reprise ; aucune : -1. Pour une cible externe, voir nouvelleExterne. */
    int nouvelle (Cible c, int mesures, int64_t heureMs = 0, int mesureHote = 0) noexcept
    {
        int b = -1;
        if (c == Cible::midi)
        {
            b = boucleLibre();
            if (b < 0)
                return -1;
        }
        const int i = caseLibre();
        if (i < 0)
            return -1;
        auto& p = prises[(size_t) i];
        p = Prise {};
        p.utilisee = true;
        p.cible = c;
        p.heureMs = heureMs;
        p.mesure = mesureHote;
        const int m = std::clamp (mesures, 1, droz::pulsar::maxMesures);
        if (c == Cible::midi)
        {
            p.boucle = (int8_t) b;
            auto& bm = boucles[(size_t) b];
            bm = BoucleMidi {};
            bm.longueurDemandee = m;
            bm.phase = Phase::attente;
        }
        else
        {
            p.automation.longueur (m);
            p.automation.rec();
        }
        ordre[(size_t) i] = ++compteur;
        ++version_;
        return i;
    }

    int nouvelleExterne (uint64_t instance, int numero, uint8_t source, float valeur, int mesures, int64_t heureMs = 0, int mesureHote = 0) noexcept
    {
        const int i = nouvelle (Cible::externe, mesures, heureMs, mesureHote);
        if (i < 0)
            return -1;
        auto& p = prises[(size_t) i];
        p.instance = instance;
        p.numero = numero;
        p.source = source;
        p.valeurMain = valeur;
        p.mainTenue = true;
        p.blocsSansGeste = 0;
        for (auto& g : gestesPris)
            if (! g.actif)
            {
                g = { true, instance, numero, 0 };
                break;
            }
        return i;
    }

    /** Une prise de cette cible est-elle en train de s'armer ou d'enregistrer ? (mode mapping : pas de doublon) */
    int enCours (Cible c, uint64_t instance = 0, int numero = 0) const noexcept
    {
        for (int i = 0; i < nbPrises; ++i)
        {
            const auto& p = prises[(size_t) i];
            if (! p.utilisee || p.cible != c || (c == Cible::externe && (p.instance != instance || p.numero != numero)))
                continue;
            const auto ph = phase (i);
            if (ph == Phase::attente || ph == Phase::enregistre)
                return i;
        }
        return -1;
    }

    /** Ce geste (pas encore lache) a-t-il deja eu sa prise ? Un geste n'en donne qu'une : sans cela, un geste plus long que la
        boucle en relancait une, qui coupait la bonne et enregistrait la main immobile. Retenu a part des prises : couper ou
        effacer la prise pendant qu'on tient encore le reglage ne la refait pas. */
    bool dejaPris (uint64_t instance, int numero) const noexcept
    {
        for (const auto& g : gestesPris)
            if (g.actif && g.instance == instance && g.numero == numero)
                return true;
        return false;
    }

    /** Coupe les autres prises de la meme cible (une nouvelle prise prend la place des anciennes). */
    void couperAutres (int i) noexcept
    {
        if (! valide (i))
            return;
        const auto& n = prises[(size_t) i];
        for (int k = 0; k < nbPrises; ++k)
        {
            const auto& p = prises[(size_t) k];
            if (k != i && p.utilisee && ! p.muette && p.cible == n.cible && n.cible != Cible::midi
                && (n.cible != Cible::externe || (p.instance == n.instance && p.numero == n.numero)))
                muter (k, true);
        }
    }

    /** Rec sur une prise qui enregistre : boucler tout de suite (raccourcie a la mesure entiere suivante). */
    void finir (int i) noexcept
    {
        if (! valide (i))
            return;
        auto& p = prises[(size_t) i];
        if (p.cible == Cible::midi)
        {
            auto& b = boucles[(size_t) p.boucle];
            if (b.phase == Phase::enregistre)
                b.finirTot = true;
        }
        else if (p.automation.etat() == Phase::enregistre)
            p.automation.rec();
    }

    /** Arrete tous les enregistrements en cours (Rec eteint) : ce qui est fait boucle, ce qui attendait disparait. */
    void finirTout() noexcept
    {
        for (int i = 0; i < nbPrises; ++i)
        {
            if (! prises[(size_t) i].utilisee)
                continue;
            const auto ph = phase (i);
            if (ph == Phase::attente)
                supprimer (i);
            else if (ph == Phase::enregistre)
                finir (i);
        }
    }

    /** Supprime une prise. Ses notes encore allumees sont a eteindre : voir avancerMidi. */
    void supprimer (int i) noexcept
    {
        if (! valide (i))
            return;
        auto& p = prises[(size_t) i];
        if (p.boucle >= 0)
        {
            eteindre |= boucles[(size_t) p.boucle].jouees;
            boucles[(size_t) p.boucle] = BoucleMidi {};
        }
        p = Prise {};
        ordre[(size_t) i] = 0;
        ++version_;
    }

    void muter (int i, bool m) noexcept
    {
        if (! valide (i))
            return;
        auto& p = prises[(size_t) i];
        if (m && ! p.muette && p.boucle >= 0)
        {
            auto& b = boucles[(size_t) p.boucle];
            eteindre |= b.jouees;
            b.jouees.reset();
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
        Un bloc, pour une cible d'automation de Cosmogony : la valeur de la main passe par chaque prise de cette cible
        (la derniere qui boucle et n'est pas coupee l'emporte). mainTenue : la main a la priorite sur les boucles.
    */
    float automation (Cible c, double debut, double fin, double noiresParMesure, float valeurMain, bool mainTenue) noexcept
    {
        float v = valeurMain;
        uint32_t meilleur = 0;
        for (int i = 0; i < nbPrises; ++i)
        {
            auto& p = prises[(size_t) i];
            if (! p.utilisee || p.cible != c)
                continue;
            const auto avant = p.automation.etat();
            p.automation.main (mainTenue);
            const float r = p.automation.avancer (debut, fin, noiresParMesure, valeurMain);
            if (p.automation.etat() != avant)
                ++version_;
            if (! p.muette && ordre[(size_t) i] >= meilleur)
            {
                v = r;
                meilleur = ordre[(size_t) i];
            }
        }
        return std::clamp (v, 0.0f, 1.0f);
    }

    /** Un geste recu d'un plugin (main) : met a jour les prises de cette cible. */
    void geste (uint64_t instance, int numero, float valeur, bool fin) noexcept
    {
        bool connu = false;
        for (auto& g : gestesPris)
            if (g.actif && g.instance == instance && g.numero == numero)
            {
                g.actif = ! fin;
                g.blocsSansGeste = 0;
                connu = true;
            }
        // Doigt leve puis repose pendant que la prise enregistre encore : ce geste-la a deja sa prise aussi. Sinon, la boucle
        // finie, il en relancait une autre, qui coupait la bonne.
        if (! connu && ! fin && enCours (Cible::externe, instance, numero) >= 0)
            for (auto& g : gestesPris)
                if (! g.actif)
                {
                    g = { true, instance, numero, 0 };
                    break;
                }
        for (auto& p : prises)
            if (p.utilisee && p.cible == Cible::externe && p.instance == instance && p.numero == numero)
            {
                p.valeurMain = valeur;
                p.mainTenue = ! fin;
                p.blocsSansGeste = 0;
            }
    }

    /**
        Un bloc pour les prises externes. ecrire(i, instance, numero, valeur, actif) : actif = la prise impose sa valeur
        (elle boucle, n'est pas coupee, la main ne la tient pas) ; sinon la ligne i est a liberer.
        blocsTenue : au-dela, une main muette depuis ce nombre de blocs est consideree lachee.
    */
    template <typename Ecrire>
    void avancerExternes (double debut, double fin, double noiresParMesure, int blocsTenue, Ecrire&& ecrire) noexcept
    {
        for (auto& g : gestesPris)
            if (g.actif && ++g.blocsSansGeste > blocsTenue)
                g.actif = false;
        for (int i = 0; i < nbPrises; ++i)
        {
            auto& p = prises[(size_t) i];
            if (! p.utilisee || p.cible != Cible::externe)
            {
                ecrire (i, (uint64_t) 0, 0, 0.0f, false);
                continue;
            }
            if (p.blocsSansGeste < 100000)
                ++p.blocsSansGeste;
            if (p.blocsSansGeste > blocsTenue)
                p.mainTenue = false;
            const auto avant = p.automation.etat();
            p.automation.main (p.mainTenue);
            const float v = p.automation.avancer (debut, fin, noiresParMesure, p.valeurMain);
            if (p.automation.etat() != avant)
                ++version_;
            const bool actif = ! p.muette && ! p.mainTenue && p.automation.etat() == Phase::boucle && ! couperUnique (i);
            ecrire (i, p.instance, p.numero, std::clamp (v, 0.0f, 1.0f), actif);
        }
    }

    /** Une note recue sur le canal du looper, a la position `pos` (en noires). Va dans les prises MIDI qui enregistrent. */
    void entree (double pos, bool noteOn, int note, int force) noexcept
    {
        if (note < 0 || note > 127)
            return;
        for (auto& p : prises)
        {
            if (! p.utilisee || p.cible != Cible::midi || p.boucle < 0)
                continue;
            auto& b = boucles[(size_t) p.boucle];
            if (b.phase != Phase::enregistre || b.nb >= maxNotes)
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
            if (! p.utilisee || p.cible != Cible::midi || p.boucle < 0)
                continue;
            auto& b = boucles[(size_t) p.boucle];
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
                    if (! p.muette)
                        jouer (b, b.origine + longueur, fin, mesure, sortie);
                }
                continue;
            }
            if (b.phase == Phase::boucle && ! p.muette)
                jouer (b, debut, fin, mesure, sortie);
        }
    }

    /** Notes a eteindre tout de suite (transport arrete, plugin coupe) : toutes celles que les boucles ont allumees. */
    template <typename Sortie>
    void toutEteindre (double pos, Sortie&& sortie) noexcept
    {
        for (auto& b : boucles)
        {
            eteindre |= b.jouees;
            b.jouees.reset();
        }
        for (int n = 0; n < 128; ++n)
            if (eteindre.test ((size_t) n))
                sortie (pos, false, n, 0);
        eteindre.reset();
    }

    const std::array<Prise, nbPrises>& toutes() const noexcept { return prises; }
    const BoucleMidi* boucleDe (int i) const noexcept
    {
        return valide (i) && prises[(size_t) i].boucle >= 0 ? &boucles[(size_t) prises[(size_t) i].boucle] : nullptr;
    }
    Resume resume (int i) const noexcept
    {
        Resume r;
        if (! valide (i))
            return r;
        const auto& p = prises[(size_t) i];
        if (const auto* b = boucleDe (i))
        {
            r.phase = b->phase;
            r.mesures = b->mesures;
            r.origine = b->origine;
        }
        else
        {
            r.phase = p.automation.etat();
            r.mesures = p.automation.longueur();
            r.origine = p.automation.origineNoires();
        }
        return r;
    }
    Phase phase (int i) const noexcept { return resume (i).phase; }
    float progression (int i, double position, double noiresParMesure) const noexcept
    {
        if (! valide (i))
            return 0.0f;
        const auto& p = prises[(size_t) i];
        if (p.cible != Cible::midi)
            return p.automation.progression (position, noiresParMesure);
        const auto r = resume (i);
        if (r.phase != Phase::enregistre && r.phase != Phase::boucle)
            return 0.0f;
        const double l = r.mesures * (noiresParMesure > 0.0 ? noiresParMesure : 4.0);
        double t = std::fmod (position - r.origine, l);
        if (t < 0.0)
            t += l;
        return (float) (t / l);
    }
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
        ordre[(size_t) i] = ++compteur;
        ++version_;
    }
    void chargerMidi (int i, bool muette, const NoteMidi* notes, int nb, int mesures, double origine) noexcept
    {
        if (i < 0 || i >= nbPrises)
            return;
        const int bi = boucleLibre();
        if (bi < 0)
            return;
        auto& p = prises[(size_t) i];
        p = Prise {};
        p.utilisee = true;
        p.muette = muette;
        p.cible = Cible::midi;
        p.boucle = (int8_t) bi;
        auto& b = boucles[(size_t) bi];
        b = BoucleMidi {};
        b.mesures = b.longueurDemandee = std::clamp (mesures, 1, droz::pulsar::maxMesures);
        b.origine = origine;
        b.nb = std::clamp (nb, 0, maxNotes);
        for (int k = 0; k < b.nb; ++k)
            b.notes[(size_t) k] = notes[k];
        b.phase = Phase::boucle;
        ordre[(size_t) i] = ++compteur;
        ++version_;
    }
    /** Apres un chargement : ce qui decrit la prise (cible externe, horodatage). */
    void poserInfos (int i, uint64_t instance, int numero, uint8_t source, int64_t heureMs, int mesureHote) noexcept
    {
        if (! valide (i))
            return;
        auto& p = prises[(size_t) i];
        p.instance = instance;
        p.numero = numero;
        p.source = source;
        p.heureMs = heureMs;
        p.mesure = mesureHote;
    }

private:
    std::array<Prise, nbPrises> prises {};
    struct GestePris { bool actif = false; uint64_t instance = 0; int32_t numero = 0; int blocsSansGeste = 0; };
    std::array<GestePris, 32> gestesPris {}; // gestes en cours qui ont deja eu leur prise
    std::array<BoucleMidi, nbBouclesMidi> boucles {};
    std::array<uint32_t, nbPrises> ordre {}; // ordre de creation (0 = libre) : la plus recente l'emporte, la plus ancienne est reprise
    uint32_t compteur = 0;
    std::bitset<128> eteindre;
    uint32_t version_ = 0;

    bool valide (int i) const noexcept { return i >= 0 && i < nbPrises && prises[(size_t) i].utilisee; }

    /** Une autre prise plus recente, non coupee, qui boucle sur la meme cible externe : elle seule ecrit. */
    bool couperUnique (int i) const noexcept
    {
        const auto& n = prises[(size_t) i];
        for (int k = 0; k < nbPrises; ++k)
        {
            const auto& p = prises[(size_t) k];
            if (k != i && p.utilisee && ! p.muette && p.cible == Cible::externe && p.instance == n.instance
                && p.numero == n.numero && ordre[(size_t) k] > ordre[(size_t) i] && p.automation.etat() == Phase::boucle)
                return true;
        }
        return false;
    }

    int caseLibre() noexcept
    {
        for (int i = 0; i < nbPrises; ++i)
            if (! prises[(size_t) i].utilisee)
                return i;
        // pleine : la plus ancienne prise coupee
        int vieille = -1;
        for (int i = 0; i < nbPrises; ++i)
            if (prises[(size_t) i].muette && (vieille < 0 || ordre[(size_t) i] < ordre[(size_t) vieille]))
                vieille = i;
        if (vieille >= 0)
            supprimer (vieille);
        return vieille;
    }

    int boucleLibre() const noexcept
    {
        for (int b = 0; b < nbBouclesMidi; ++b)
        {
            bool prise = false;
            for (const auto& p : prises)
                prise = prise || (p.utilisee && p.boucle == b);
            if (! prise)
                return b;
        }
        return -1;
    }

    template <typename Sortie>
    static void jouer (BoucleMidi& b, double debut, double fin, double mesure, Sortie& sortie) noexcept
    {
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
