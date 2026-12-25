// Moteur de Cosmogony, en C++ pur (sans JUCE) : ordres quantifies, drops, snapshots, energie par bus.
// Tout se calcule a partir de la position en noires : meme entree, meme sortie (export = ecoute).
// Aucune allocation : utilisable dans processBlock.
#pragma once

#include <droz/boson.h>
#include <droz/jeu.h>
#include "GrilleEdition.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace cosmo
{
namespace b = droz::boson;

/** Copie un texte C dans un tampon fixe, toujours termine (sans strncpy, que MSVC refuse). */
inline void copierNom (char* dest, size_t taille, const char* src) noexcept
{
    size_t i = 0;
    if (src != nullptr)
        for (; i + 1 < taille && src[i] != 0; ++i)
            dest[i] = src[i];
    for (; i < taille; ++i)
        dest[i] = 0;
}

constexpr int nbSnapshots = 16;
constexpr int tailleJournal = 128;
constexpr int nbGrilles = 8;


/** Une partie du live : un type (intro, couplet, drop...) et un nom libre. */
struct Partie
{
    uint8_t type = 0;               // b::TypePartie
    char nom[b::tailleNom] {};

    void nommer (const char* n) noexcept
    {
        copierNom (nom, sizeof (nom), n);
    }
    bool operator== (const Partie& o) const noexcept { return type == o.type && std::strncmp (nom, o.nom, sizeof (nom)) == 0; }
};

/** Le journal du live : ce qui est tombe, et quand (pour rejouer une impro en morceau). */
struct Entree
{
    enum class Quoi : uint8_t { partie = 0, tonalite, montee, impact, annule, snapshot, grille };
    double position = 0.0;  // en noires
    double mesure = 1.0;    // numero de mesure (1 = la premiere), a la signature du moment
    Quoi quoi = Quoi::partie;
    int16_t valeur = 0;     // partie : type ; tonalite : tonique + 12 x mode ; snapshot : case ; montee : mesures
    int8_t transposition = 0;
    char nom[b::tailleNom] {};
};

/** Les 8 reglages en facade, tels que l'hote les donne. */
struct Reglages
{
    float energie = 0.5f;   // 0 a 1
    int tonique = 9;        // 0 do ... 11 si
    int mode = 1;           // b::Mode
    int transposition = 0;  // -12 a +12
    int quantif = 2;        // b::Quantif
    int montee = 4;         // mesures
    int respiration = 2;    // 0 aucune, 1 croche, 2 temps, 3 deux temps, 4 mesure
    int intensite = 3;      // 1 a 5

    bool operator== (const Reglages&) const = default;
};

/** Le jeu a la main et l'en-tete, tels qu'ils sont gardes dans une scene. */
struct JeuSnap
{
    bool plein = false;
    float densite = 0.5f, complexite = 0.5f, symetrie = 0.5f, swing = 0.0f, humain = 0.0f;
    uint8_t effets = 0;
    int8_t clave = -1;          // 0.7.1 : clave du morceau gardee (-1 = scene d'avant, ne la change pas)
    bool operator== (const JeuSnap&) const = default;
};

/** 0.8 : le rang d'une piste dans une idee (qui mene, comment, et ce qu'elle fait en fin de phrase). */
struct RangIdee
{
    uint64_t instance = 0; // instance de presence (48 bits) de la piste
    uint8_t rang = 0, facon = 0, fin = 0;
    bool operator== (const RangIdee&) const = default;
};
constexpr int maxRangsIdee = 16;
constexpr int nbConduite = 8; // pads de la Main au-dela du jeu (droz/conduite.h)

/** Une photo du live (nom de l'univers : Constellation). 0.8 : une Idee (carte) = sa grille, son jeu, ses rangs. */
struct Snapshot
{
    JeuSnap jeu {};             // densite, complexite, symetrie, swing, humanisation, effets
    bool plein = false;
    float energie = 0.5f;
    std::array<float, b::nbBus> energieBus {};
    std::array<uint8_t, b::nbBus> verrous {};
    bool avecTonalite = false;  // option : le snapshot change aussi la tonalite
    int8_t tonique = 9;
    uint8_t mode = 1;
    int8_t transposition = 0;
    uint8_t fondu = 0;          // 0 = bascule nette ; sinon glisse sur N mesures
    bool avecPartie = false;    // option : le snapshot change aussi la partie
    Partie partie {};           // 0.8 : partie.nom = le nom de la carte Idee
    int8_t grille = -1;         // 0.8 : la grille de l'idee (-1 = ne change pas la grille)
    bool conduitePleine = false;
    std::array<float, nbConduite> conduite { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };
    uint8_t nbRangs = 0;
    std::array<RangIdee, maxRangsIdee> rangs {};
};

/** Ce que le moteur a fait pendant le bloc, pour l'hote ou les tests. */
struct Sortie
{
    bool impact = false;          // l'impact d'un drop est tombe dans ce bloc
    double positionImpact = 0.0;
    bool tonaliteChangee = false;
    int snapshotRappele = -1;
    double positionSnapshot = 0.0; // ou il tombe, en noires
    bool pasChange = false;       // un nouveau pas de grille commence dans ce bloc
    double positionPas = 0.0;
    int pas = -1;                 // -1 : plus de grille (ou transport arrete)
};

class Moteur
{
public:
    // --- Commandes (fil audio) ---

    /** Premier appel : les reglages s'appliquent tout de suite. Ensuite, un changement de tonalite est arme
        et tombe a la prochaine frontiere de quantification. */
    void regler (const Reglages& r) noexcept
    {
        if (! initialise)
        {
            courant = r;
            initialise = true;
            appliquerTonalite (r.tonique, r.mode, r.transposition);
            return;
        }
        // Un geste sur le potard d'energie reprend la main sur le snapshot.
        if (std::abs (r.energie - courant.energie) > 1e-6f)
            glisse = false;
        const bool tonaliteDifferente = r.tonique != courant.tonique || r.mode != courant.mode
                                        || r.transposition != courant.transposition;
        courant = r;
        if (tonaliteDifferente)
        {
            tonaliteArmee = true;
            toniqueArmee = r.tonique;
            modeArme = r.mode;
            transpoArmee = r.transposition;
        }
    }

    /** Lance un drop : la montee part a la prochaine mesure. Relancer pendant un drop ne fait rien. */
    void declencherDrop() noexcept
    {
        if (drop == b::PhaseDrop::aucun && ! dropDemande)
            dropDemande = true;
    }

    /** Annule le drop en cours (avant l'impact). */
    void annulerDrop() noexcept
    {
        dropDemande = false;
        if (drop == b::PhaseDrop::montee || drop == b::PhaseDrop::respiration)
        {
            drop = b::PhaseDrop::aucun;
            noter (Entree::Quoi::annule, 0, nullptr);
        }
    }

    /** Garde l'etat courant dans la case i (0 a 15). */
    void sauverSnapshot (int i, bool avecTonalite, int fondu, bool avecPartie = false) noexcept
    {
        if (i < 0 || i >= nbSnapshots)
            return;
        auto& s = snapshots[(size_t) i];
        s.plein = true;
        s.energie = courant.energie;
        s.energieBus = energieBusVerrouillee;
        s.verrous = verrous;
        s.avecTonalite = avecTonalite;
        s.tonique = (int8_t) tonique;
        s.mode = (uint8_t) mode;
        s.transposition = (int8_t) transposition;
        s.fondu = (uint8_t) std::clamp (fondu, 0, 32);
        s.avecPartie = avecPartie;
        s.partie = partie;
        s.jeu = jeuCourant;
        s.jeu.plein = true;
    }

    /** 0.7 : les options d'une scene deja gardee (tonalite, partie, fondu), sans toucher a son contenu. */
    void reglerSnapshot (int i, bool avecTonalite, int fondu, bool avecPartie) noexcept
    {
        if (i < 0 || i >= nbSnapshots || ! snapshots[(size_t) i].plein)
            return;
        auto& s = snapshots[(size_t) i];
        s.avecTonalite = avecTonalite;
        s.avecPartie = avecPartie;
        s.fondu = (uint8_t) std::clamp (fondu, 0, 32);
    }

    /** Ou tombe l'impact du drop en cours, en noires (0 = pas de drop). */
    double mesureImpactNoires() const noexcept { return drop == b::PhaseDrop::aucun ? 0.0 : impactPrevu; }

    /** Le jeu a la main du moment, a ranger dans le prochain snapshot garde (le processeur le pose a chaque bloc). */
    void poserJeu (const JeuSnap& j) noexcept { jeuCourant = j; }

    /** Arme une nouvelle partie : elle tombe a la quantification (ou a l'impact pendant un drop). */
    void armerPartie (int type, const char* nom) noexcept
    {
        partieArmee.type = (uint8_t) std::clamp (type, 0, 7);
        partieArmee.nommer (nom);
        partieEnAttente = true;
    }

    /** Renomme la partie en cours, tout de suite (sans entree au journal si le nom ne change pas). */
    void renommerPartie (const char* nom) noexcept
    {
        Partie p = partie;
        p.nommer (nom);
        if (p == partie)
            return;
        partie = p;
        noter (Entree::Quoi::partie, partie.type, partie.nom);
    }

    void viderJournal() noexcept { nbEntrees = 0; ++versionJ; }

    // --- Grilles ---
    /** Choisit la grille qui joue : elle prend la suite a la fin de la grille en cours (ou a la quantification si
        la grille en cours est vide). */
    void armerGrille (int i) noexcept
    {
        if (i < 0 || i >= nbGrilles)
            return;
        grilleArmee = i == grilleActive ? -1 : i;
    }
    /** Ajoute un pas a la grille qui joue (saisie au clavier). Faux si elle est pleine. */
    bool ajouterPas (const b::Accord& a) noexcept
    {
        // Saisie : l'accord se pose dans la premiere case vide, sur sa duree ; la grille grandit au besoin.
        auto& g = grilles[(size_t) grilleActive];
        int t0 = edition::total (g);
        for (int i = 0, x = 0; i < g.nb; x += g.pas[(size_t) i].duree, ++i)
            if (g.pas[(size_t) i].degre == 0 && ! g.pas[(size_t) i].tenu) { t0 = x; break; }
        const int t1 = t0 + std::max (1, (int) a.duree);
        while (edition::total (g) < t1)
            if (! edition::insererMesure (g, 1 << 20))
                return false;
        b::Accord c = a;
        c.tenu = 0;
        if (! edition::poser (g, t0, t1, c))
            return false;
        ++versionG;
        return true;
    }
    void chargerGrilles (const std::array<Grille, nbGrilles>& g) noexcept
    {
        grilles = g;
        ++versionG;
    }
    const std::array<Grille, nbGrilles>& toutesGrilles() const noexcept { return grilles; }
    uint32_t versionGrilles() const noexcept { return versionG; }
    int grilleQuiJoue() const noexcept { return grilleActive; }
    int grilleEnAttente() const noexcept { return grilleArmee; }
    int pasQuiJoue() const noexcept { return pasCourant; }
    void choisirGrilleSansAttendre (int i) noexcept { if (i >= 0 && i < nbGrilles) { grilleActive = i; grilleArmee = -1; } }

    /** Arme le rappel de la case i : il tombe a la quantification, ou a l'impact si un drop est en cours.
        0.8 : tout de suite = au prochain avancer (la bascule de Preparer a deja attendu son moment). */
    void armerSnapshot (int i, bool toutDeSuite = false) noexcept
    {
        if (i >= 0 && i < nbSnapshots && snapshots[(size_t) i].plein)
        {
            snapshotArme = i;
            snapshotImmediat = toutDeSuite;
        }
    }
    /** 0.8 : la case i, a completer (grille, rangs, pads) juste apres sauverSnapshot. Fil audio. */
    Snapshot* snapshotModifiable (int i) noexcept { return i >= 0 && i < nbSnapshots ? &snapshots[(size_t) i] : nullptr; }
    /** 0.8 : la premiere case vide, -1 si les 16 sont pleines. */
    int premiereCaseVide() const noexcept
    {
        for (int i = 0; i < nbSnapshots; ++i)
            if (! snapshots[(size_t) i].plein)
                return i;
        return -1;
    }
    /** 0.8 : la grille i joue a partir de t (sa premiere mesure tombe en t). */
    void lancerGrille (int i, double t) noexcept
    {
        if (i < 0 || i >= nbGrilles)
            return;
        grilleActive = i;
        grilleArmee = -1;
        grilleDepart = t;
    }
    /** 0.8 : une frontiere (quantification q) tombe-t-elle dans [debut, fin) ? Transport arrete : tout de suite. */
    bool tombeA (double debut, double fin, b::Quantif q, double& t) const noexcept { return frontiere (debut, fin, q, t); }

    void verrouillerBus (int bus, bool verrou, float valeur) noexcept
    {
        if (bus < 0 || bus >= b::nbBus)
            return;
        verrous[(size_t) bus] = verrou ? 1 : 0;
        energieBusVerrouillee[(size_t) bus] = std::clamp (valeur, 0.0f, 1.0f);
    }

    // --- Avancer le temps ---

    /** Avance de [debut, fin) en noires. noiresParMesure : 4 en 4/4, 3 en 3/4, 3.5 en 7/8. */
    Sortie avancer (double debut, double fin, double noiresParMesure, bool enLecture, double bpm) noexcept
    {
        Sortie out;
        mesure = noiresParMesure > 0.0 ? noiresParMesure : 4.0;
        position = fin;
        tempo = bpm;
        lecture = enLecture;

        // Saut en arriere (boucle de l'hote, retour au debut) : on reprend a la nouvelle position.
        if (fin < debut)
            debut = fin;

        // 1. Ordres de tonalite
        if (tonaliteArmee)
        {
            double t = 0.0;
            if (frontiere (debut, fin, (b::Quantif) courant.quantif, t))
            {
                appliquerTonalite (toniqueArmee, modeArme, transpoArmee);
                tonaliteArmee = false;
                out.tonaliteChangee = true;
            }
        }

        // 1 bis. Partie armee : a la quantification, sauf pendant un drop (elle tombe alors sur l'impact).
        if (partieEnAttente && drop == b::PhaseDrop::aucun && ! dropDemande)
        {
            double t = 0.0;
            if (frontiere (debut, fin, (b::Quantif) courant.quantif, t))
                changerPartie (partieArmee, t);
        }

        // 1 ter. Grille : changement de grille a sa fin, puis le pas qui joue.
        {
            const double L = grilles[(size_t) grilleActive].longueurMesures() * mesure;
            if (grilleArmee >= 0)
            {
                double t = 0.0;
                bool tombe = false;
                if (L <= 0.0 || ! lecture)
                    tombe = frontiere (debut, fin, (b::Quantif) courant.quantif, t);
                else
                {
                    t = grilleDepart + std::ceil ((debut - grilleDepart) / L - 1e-9) * L;
                    tombe = t < fin;
                }
                if (tombe)
                {
                    grilleActive = grilleArmee;
                    grilleArmee = -1;
                    grilleDepart = lecture ? t : std::floor (debut / mesure + 1e-9) * mesure;
                    pasCourant = -2; // force l'annonce du pas
                    noter (Entree::Quoi::grille, grilleActive, nullptr, t);
                }
            }
            int pas = -1;
            double debutPas = 0.0;
            if (lecture)
                pas = pasA (fin - 1e-9, debutPas);
            if (pas != pasCourant)
            {
                out.pasChange = true;
                out.pas = pas;
                out.positionPas = std::clamp (debutPas, debut, fin);
                pasCourant = pas;
            }
        }

        // 2. Drop demande : la montee commence a la prochaine mesure (ou tout de suite si on y est pile).
        if (dropDemande)
        {
            const double debutMontee = std::ceil (debut / mesure - 1e-9) * mesure;
            if (debutMontee < fin || ! lecture)
            {
                const double depart = lecture ? debutMontee : debut;
                impactPrevu = depart + std::clamp (courant.montee, 1, 32) * mesure;
                monteeDepart = depart;
                monteeMesures = (uint8_t) std::clamp (courant.montee, 1, 32);
                respirationFigee = courant.respiration;
                intensiteFigee = std::clamp (courant.intensite, 1, 5);
                drop = b::PhaseDrop::montee;
                dropDemande = false;
                noter (Entree::Quoi::montee, monteeMesures, nullptr, depart);
            }
        }

        // 3. Phases du drop
        if (drop == b::PhaseDrop::montee || drop == b::PhaseDrop::respiration)
        {
            const double debutRespiration = impactPrevu - dureeRespiration (respirationFigee);
            if (fin > debutRespiration && respirationFigee > 0)
                drop = b::PhaseDrop::respiration;
            if (fin > impactPrevu || (fin >= impactPrevu && debut < impactPrevu))
            {
                drop = b::PhaseDrop::impact;
                finImpact = impactPrevu + mesure;
                out.impact = true;
                out.positionImpact = impactPrevu;
                noter (Entree::Quoi::impact, intensiteFigee, nullptr, impactPrevu);
                if (partieEnAttente)
                    changerPartie (partieArmee, impactPrevu);
                // Un snapshot arme pendant le drop tombe sur l'impact (Nova).
                if (snapshotArme >= 0)
                {
                    rappeler (snapshotArme, impactPrevu);
                    out.snapshotRappele = snapshotArme;
                    out.positionSnapshot = impactPrevu;
                    snapshotArme = -1;
                }
            }
        }
        else if (drop == b::PhaseDrop::impact && fin >= finImpact)
        {
            drop = b::PhaseDrop::aucun;
        }

        // 4. Snapshot arme hors drop : a la quantification.
        if (snapshotArme >= 0 && drop == b::PhaseDrop::aucun && ! dropDemande)
        {
            double t = 0.0;
            if (frontiere (debut, fin, snapshotImmediat ? b::Quantif::immediat : (b::Quantif) courant.quantif, t))
            {
                snapshotImmediat = false;
                rappeler (snapshotArme, t);
                out.snapshotRappele = snapshotArme;
                out.positionSnapshot = t;
                snapshotArme = -1;
            }
        }

        // 5. Glissement d'un snapshot
        if (glisse)
        {
            const double p = std::clamp ((fin - glisseDepart) / std::max (1e-9, glisseFin - glisseDepart), 0.0, 1.0);
            energieBase = glisseDe + (float) p * (glisseVers - glisseDe);
            // Arrive au bout, l'energie du snapshot reste tenue (glisse reste vrai) jusqu'au prochain geste.
        }
        return out;
    }

    // --- Lecture ---

    /** Energie generale entendue : le reglage (ou le snapshot qui glisse), poussee pendant la montee et a l'impact. */
    float energieEffective() const noexcept
    {
        const float base = glisse ? energieBase : courant.energie;
        const float force = 0.04f * (float) intensiteFigee; // 1 : +4 %, 5 : +20 %
        float poussee = 0.0f;
        if (drop == b::PhaseDrop::montee)
            poussee = force * (float) std::clamp ((position - monteeDepart) / std::max (1e-9, impactPrevu - monteeDepart), 0.0, 1.0);
        else if (drop == b::PhaseDrop::respiration)
            poussee = -0.5f * base; // le vide avant l'impact
        else if (drop == b::PhaseDrop::impact)
            poussee = force;
        return std::clamp (base + poussee, 0.0f, 1.0f);
    }

    /** Remplit l'etat Boson (sans le numero, que le Lien pose). */
    void remplir (b::Etat& e) const noexcept
    {
        e.tonique = (int8_t) tonique;
        e.mode = b::gamme (mode).parente; // la gamme exacte (25 de Compost) part dans la zone de jeu
        e.transposition = (int8_t) transposition;
        e.lecture = lecture ? 1 : 0;
        e.energie = energieEffective();
        for (size_t i = 0; i < (size_t) b::nbBus; ++i)
            e.energieBus[i] = verrous[i] ? energieBusVerrouillee[i] : e.energie;
        e.drop = drop;
        e.monteeMesures = drop == b::PhaseDrop::aucun ? (uint8_t) std::clamp (courant.montee, 1, 32) : monteeMesures;
        e.respiration = (uint8_t) std::clamp (courant.respiration, 0, 4);
        e.intensite = (uint8_t) std::clamp (courant.intensite, 1, 5);
        e.snapshotArme = (int16_t) snapshotArme;
        e.snapshotCourant = (int16_t) snapshotCourant;
        e.mesureImpact = drop == b::PhaseDrop::aucun ? 0.0 : impactPrevu;
        e.positionNoires = position;
        e.tempo = tempo;
        // Boson : la grille depuis son premier pas, avec le vrai pas qui joue, durees en double-croches. 25/12 : avant, elle
        // partait du pas qui joue (tournee) : la grille publiee changeait a chaque pas et Orbiter, qui la pose sur son cycle,
        // sautait de degre a chaque mesure. Au-dela de 32 pas seulement : une fenetre qui part du pas qui joue (pasCourant 0).
        const auto& g = grilles[(size_t) grilleActive];
        const int nbPub = std::min<int> (g.nb, b::maxPas);
        const bool fenetre = g.nb > b::maxPas;
        const int depart = fenetre ? std::max (0, pasCourant) : 0;
        for (int k = 0; k < nbPub; ++k)
        {
            auto a = g.pas[(size_t) ((depart + k) % std::max<int> (1, g.nb))];
            a.duree = (uint16_t) std::max (1L, std::lround (a.duree * mesure * 4.0 / ticksMesure));
            e.grille[(size_t) k] = a;
        }
        e.nbPas = (uint8_t) nbPub;
        e.pasCourant = (uint8_t) (fenetre ? 0 : std::clamp (pasCourant, 0, std::max (0, nbPub - 1)));
        e.partie = (b::TypePartie) partie.type;
        std::memcpy (e.nomPartie, partie.nom, sizeof (e.nomPartie));
    }

    const Partie& partieCourante() const noexcept { return partie; }
    bool partieArmeeEnAttente() const noexcept { return partieEnAttente; }
    const Partie& prochainePartie() const noexcept { return partieArmee; }

    /** Journal : entrees de la plus ancienne a la plus recente (au plus tailleJournal, les plus anciennes s'effacent). */
    int nbJournal() const noexcept { return std::min (nbEntrees, tailleJournal); }
    const Entree& entreeJournal (int i) const noexcept
    {
        const int debutAnneau = nbEntrees > tailleJournal ? nbEntrees % tailleJournal : 0;
        return journal[(size_t) ((debutAnneau + i) % tailleJournal)];
    }
    /** Augmente a chaque entree (et a chaque vidage) : pour savoir s'il faut recopier. */
    uint32_t versionJournal() const noexcept { return versionJ; }
    void chargerJournal (const Entree* e, int n) noexcept
    {
        nbEntrees = 0;
        for (int i = 0; i < std::min (n, tailleJournal); ++i)
            journal[(size_t) nbEntrees++] = e[i];
        ++versionJ;
    }
    void chargerPartie (const Partie& p) noexcept { partie = p; }

    int toniqueCourante() const noexcept { return tonique; }
    int modeCourant() const noexcept { return mode; }
    int transpositionCourante() const noexcept { return transposition; }
    b::PhaseDrop phaseDrop() const noexcept { return drop; }
    bool dropEnAttente() const noexcept { return dropDemande; } // demande, attend la prochaine mesure
    double debutMonteeNoires() const noexcept { return monteeDepart; }
    bool tonaliteEnAttente() const noexcept { return tonaliteArmee; }
    int snapshotEnAttente() const noexcept { return snapshotArme; }
    int snapshotActuel() const noexcept { return snapshotCourant; }
    bool verrou (int bus) const noexcept { return verrous[(size_t) bus] != 0; }
    float energieBus (int bus) const noexcept { return energieBusVerrouillee[(size_t) bus]; }
    const std::array<Snapshot, nbSnapshots>& tousSnapshots() const noexcept { return snapshots; }
    void chargerSnapshots (const std::array<Snapshot, nbSnapshots>& s) noexcept { snapshots = s; }

private:
    JeuSnap jeuCourant {};
    static double dureeRespiration (int r) noexcept
    {
        switch (r)
        {
            case 1: return 0.5;
            case 2: return 1.0;
            case 3: return 2.0;
            case 4: return 4.0; // une mesure de 4/4 ; volontairement fixe pour rester lisible
            default: return 0.0;
        }
    }

    /** Vrai si une frontiere de la quantification tombe dans [debut, fin) ; t = sa position.
        Transport arrete : l'ordre tombe tout de suite. */
    bool frontiere (double debut, double fin, b::Quantif q, double& t) const noexcept
    {
        if (! lecture || q == b::Quantif::immediat)
        {
            t = debut;
            return true;
        }
        double pas = 1.0;
        switch (q)
        {
            case b::Quantif::temps: pas = 1.0; break;
            case b::Quantif::mesure: pas = mesure; break;
            case b::Quantif::finGrille:
            {
                const double L = grilles[(size_t) grilleActive].longueurMesures() * mesure;
                if (L > 0.0)
                {
                    t = grilleDepart + std::ceil ((debut - grilleDepart) / L - 1e-9) * L;
                    return t < fin;
                }
                pas = mesure * 4.0; // sans grille : 4 mesures
                break;
            }
            case b::Quantif::cycle: pas = mesure * 8.0; break;
            case b::Quantif::immediat: break;
        }
        t = std::ceil (debut / pas - 1e-9) * pas;
        return t < fin;
    }

    void appliquerTonalite (int t, int m, int tr) noexcept
    {
        const int t2 = std::clamp (t, 0, 11), m2 = std::clamp (m, 0, b::nbGammes - 1), tr2 = std::clamp (tr, -12, 12);
        const bool change = t2 != tonique || m2 != mode || tr2 != transposition;
        tonique = t2;
        mode = m2;
        transposition = tr2;
        if (change && initialise)
            noter (Entree::Quoi::tonalite, (int16_t) (tonique + 12 * mode), nullptr);
    }

    /** Le pas de la grille qui joue a la position t (noires), et ou il a commence. -1 si grille vide. */
    int pasA (double t, double& debutPas) const noexcept
    {
        const auto& g = grilles[(size_t) grilleActive];
        const double L = g.longueurMesures() * mesure;
        if (L <= 0.0 || t < grilleDepart)
            return -1;
        const double tours = std::floor ((t - grilleDepart) / L);
        double x = grilleDepart + tours * L;
        for (int i = 0; i < g.nb; ++i)
        {
            const double d = g.pas[(size_t) i].duree * mesure / ticksMesure;
            if (t < x + d)
            {
                debutPas = x;
                return i;
            }
            x += d;
        }
        debutPas = x;
        return g.nb - 1;
    }

    void changerPartie (const Partie& p, double t) noexcept
    {
        partieEnAttente = false;
        partie = p;
        noter (Entree::Quoi::partie, partie.type, partie.nom, t);
    }

    void noter (Entree::Quoi quoi, int valeur, const char* nom, double t = -1.0) noexcept
    {
        auto& e = journal[(size_t) (nbEntrees % tailleJournal)];
        e = Entree {};
        e.position = t >= 0.0 ? t : position;
        e.mesure = std::floor (e.position / mesure + 1e-9) + 1.0;
        e.quoi = quoi;
        e.valeur = (int16_t) valeur;
        e.transposition = (int8_t) transposition;
        copierNom (e.nom, sizeof (e.nom), nom);
        ++nbEntrees;
        if (nbEntrees >= 2 * tailleJournal)
            nbEntrees -= tailleJournal; // garde l'anneau coherent sans deborder
        ++versionJ;
    }

    void rappeler (int i, double depuis) noexcept
    {
        const auto& s = snapshots[(size_t) i];
        snapshotCourant = i;
        verrous = s.verrous;
        energieBusVerrouillee = s.energieBus;
        noter (Entree::Quoi::snapshot, i, nullptr, depuis);
        if (s.avecTonalite)
            appliquerTonalite (s.tonique, s.mode, s.transposition);
        if (s.avecPartie)
            changerPartie (s.partie, depuis);
        if (s.fondu > 0 && lecture)
        {
            glisseDe = glisse ? energieBase : courant.energie;
            glisse = true;
            glisseVers = s.energie;
            glisseDepart = depuis;
            glisseFin = depuis + s.fondu * mesure;
            energieBase = glisseDe;
        }
        else
        {
            glisse = true; // l'energie du snapshot remplace le reglage jusqu'au prochain geste sur le potard
            glisseDe = glisseVers = energieBase = s.energie;
            glisseDepart = glisseFin = depuis;
        }
    }

    Reglages courant {};
    bool initialise = false;

    int tonique = 9, mode = 1, transposition = 0;
    bool tonaliteArmee = false;
    int toniqueArmee = 9, modeArme = 1, transpoArmee = 0;

    b::PhaseDrop drop = b::PhaseDrop::aucun;
    bool dropDemande = false;
    bool snapshotImmediat = false;
    double impactPrevu = 0.0, monteeDepart = 0.0, finImpact = 0.0;
    uint8_t monteeMesures = 4;
    int respirationFigee = 2, intensiteFigee = 3;

    std::array<Grille, nbGrilles> grilles = [] { std::array<Grille, nbGrilles> g {}; for (auto& x : g) x = grilleNeuve(); return g; }();
    int grilleActive = 0, grilleArmee = -1, pasCourant = -1;
    double grilleDepart = 0.0;
    uint32_t versionG = 0;

    Partie partie {}, partieArmee {};
    bool partieEnAttente = false;
    std::array<Entree, tailleJournal> journal {};
    int nbEntrees = 0;
    uint32_t versionJ = 0;

    std::array<Snapshot, nbSnapshots> snapshots {};
    int snapshotArme = -1, snapshotCourant = -1;
    bool glisse = false;
    float glisseDe = 0.5f, glisseVers = 0.5f, energieBase = 0.5f;
    double glisseDepart = 0.0, glisseFin = 0.0;

    std::array<uint8_t, b::nbBus> verrous {};
    std::array<float, b::nbBus> energieBusVerrouillee { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };

    double position = 0.0, mesure = 4.0, tempo = 120.0;
    bool lecture = false;
};
} // namespace cosmo
