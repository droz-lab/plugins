// Boson v2 (21/12) : le live au-dela de 8 bus. Une zone partagee a part, "DrozBosonLive2" : rien ne change dans les zones
// v1 (DrozBoson, DrozBosonJeu1, DrozBosonPistes1), les plugins publies continuent de les lire telles quelles.
//
//   Pistes   : jusqu'a 32 generateurs du live. Chacun inscrit sa case (instance, source, role, bus, nom de piste) ;
//              Cosmogony y ecrit le jeu propre a la piste (energie, densite, complexite, symetrie, verrou) et l'etat
//              qu'il impose (coupee, solo, figee) ; une commande ponctuelle (regenerer, garder ou rappeler une memoire)
//              part avec un numero qui avance : le generateur l'execute une fois quand le numero change.
//   Parties  : le tableau des parties du live (type, nom, Galaxy, snapshot, longueur), ecrit par Cosmogony, lisible par tous.
//
// Chaque case a deux sequences (seqlock) : une pour ce que le generateur ecrit, une pour ce que Cosmogony ecrit, pour
// qu'ils ne s'attendent jamais. Sans verrou ni allocation apres l'ouverture ; lecture et ecriture utilisables dans
// processBlock (copie de quelques dizaines d'octets). L'ouverture fait des appels systeme : jamais dans processBlock.
// Formes figees une fois publiees : ajouter en fin de structure (la taille de la zone est dans l'en-tete) et ajouter
// des valeurs en fin d'enum seulement.
#pragma once

#include <droz/boson.h>
#include <droz/jeu.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace droz::boson::v2
{
constexpr uint32_t magique = 0x44425632; // "DBV2"
constexpr int maxPistes = 32;
constexpr int maxParties = 64;
constexpr int tailleNom = 48;

/** Role d'une piste du live. Ajouter en fin seulement (la valeur est publiee). */
enum class Role : uint8_t
{
    autre = 0, sub, basse, drone, pad, accords, arpege, lead, contrechant, acid, percsSynthe, earcandy, transitions,
    batterie, courbes, musicien, nb
};

inline const char* nomRole (Role r) noexcept
{
    static const char* n[] = { "Autre", "Sub", "Basse", "Drone", "Pad", "Accords", "Arpège", "Lead", "Contrechant", "Acid",
                               "Percs synthé", "Ear candy", "Transitions", "Batterie", "Courbes", "Musicien" };
    const int i = (int) r;
    return n[i < 0 || i >= (int) Role::nb ? 0 : i];
}

/** Bus du live par defaut pour un role (0-7, voir docs du live : 1 kick+snare, 2 sub+basse, 3 hats, 4 percs,
    5 drone+pad, 6 accords+arpege, 7 leads, 8 FX). */
inline uint8_t busDuRole (Role r) noexcept
{
    switch (r)
    {
        case Role::sub: case Role::basse: return 1;
        case Role::drone: case Role::pad: return 4;
        case Role::accords: case Role::arpege: return 5;
        case Role::lead: case Role::contrechant: case Role::acid: return 6;
        case Role::percsSynthe: return 3;
        case Role::earcandy: case Role::transitions: return 7;
        case Role::batterie: return 0;
        case Role::autre: case Role::courbes: case Role::musicien: case Role::nb: break;
    }
    return aucunRang;
}

/** Ce que le generateur ecrit dans sa case. */
struct Identite
{
    Source source = Source::inconnue;
    Role role = Role::autre;
    uint8_t bus = aucunRang;   // 0-7, aucunRang = pas de bus (suit seulement les valeurs globales)
    uint8_t reserve = 0;
    char nom[tailleNom] {};    // nom de la piste de l'hote (UTF-8, coupe proprement)
};

/** Commande ponctuelle de Cosmogony a une piste. */
enum class Ordre : uint8_t { aucun = 0, regenerer, garderMemoire, rappelerMemoire };

/** 22/12 : comment une piste joue avec le lead (rang 1). Ajouter en fin seulement. */
enum class Facon : uint8_t { libre = 0, unisson, harmonise, memeRythme, reponse, echo, contrechant, pedale, nb };
inline const char* nomFacon (Facon f) noexcept
{
    static const char* n[] = { "Libre", "Unisson", "Harmonise", "Même rythme", "Réponse", "Écho", "Contrechant", "Pédale" };
    return (int) f < (int) Facon::nb ? n[(int) f] : "Libre";
}
/** 22/12 : ce que fait une piste en fin de phrase. Ajouter en fin seulement. */
enum class FinPhrase : uint8_t { continue_ = 0, simplifie, seTait, ornemente, repond, varie, nb };
inline const char* nomFinPhrase (FinPhrase f) noexcept
{
    static const char* n[] = { "Continue", "Simplifie", "Se tait", "Ornemente", "Répond", "Varie" };
    return (int) f < (int) FinPhrase::nb ? n[(int) f] : "Continue";
}

/** Ce que Cosmogony ecrit dans la case d'une piste. */
struct Pilotage
{
    // Jeu propre a la piste : utilise seulement si verrou, sinon la piste suit son bus (puis les valeurs globales)
    float energie = 0.5f, densite = 0.5f, complexite = 0.5f, symetrie = 0.5f;
    uint8_t verrou = 0;        // 1 = la piste joue ses propres valeurs
    uint8_t coupee = 0;        // 1 = mute impose par Cosmogony
    uint8_t solo = 0;          // 1 = solo : une piste du live au moins en solo coupe toutes celles qui ne le sont pas
    uint8_t figee = 0;         // 1 = la piste garde ce qu'elle joue (plus de regeneration ni de variation)
    // Commande ponctuelle : executee une fois quand numeroOrdre change
    uint32_t numeroOrdre = 0;
    Ordre ordre = Ordre::aucun;
    // 22/12 : qui mene (rangs lead -> suiveur). rang 0 = libre (le generateur fait comme avant), 1 = lead ... 5 = suiveur.
    uint8_t rang = 0;
    uint8_t facon = 0;         // Facon : comment la piste joue avec le lead
    uint8_t finPhrase = 0;     // FinPhrase : ce qu'elle fait en fin de phrase
    int32_t valeurOrdre = 0;   // case de memoire pour garder / rappeler (banque * 16 + case)
};

struct CasePiste
{
    std::atomic<uint64_t> instance { 0 }; // 48 bits de presence, 0 = case libre
    std::atomic<uint64_t> vuMs { 0 };     // derniere inscription du generateur
    std::atomic<uint32_t> seqId { 0 }, seqPilote { 0 };
    Identite id {};
    Pilotage pilote {};
};

/** Une partie du live (Cosmogony). */
struct Partie
{
    uint8_t type = 0;          // rang du type de partie de Cosmogony (intro, montee, drop...)
    uint8_t galaxie = 0;       // Galaxy de la partie
    int8_t snapshot = -1;      // case 0-15 de la Galaxy rappelee au depart, -1 = aucune
    uint8_t reserve = 0;
    float mesures = 0.0f;      // longueur prevue, 0 = libre
    char nom[32] {};
};

struct TableauParties
{
    uint16_t nb = 0;
    int16_t courante = -1;
    uint32_t reserve = 0;
    std::array<Partie, maxParties> liste {};
};

struct Segment
{
    std::atomic<uint32_t> magique { 0 };
    std::atomic<uint32_t> taille { 0 };
    std::atomic<uint32_t> seqParties { 0 };
    uint32_t reserve = 0;
    TableauParties parties {};
    std::array<CasePiste, maxPistes> cases {};
};

namespace detail
{
template <typename T>
inline void ecrire (std::atomic<uint32_t>& seq, T& dst, const T& src) noexcept
{
    const uint32_t n = seq.load (std::memory_order_relaxed);
    seq.store (n | 1u, std::memory_order_relaxed);
    std::atomic_thread_fence (std::memory_order_release);
    std::memcpy (static_cast<void*> (&dst), &src, sizeof (T));
    std::atomic_thread_fence (std::memory_order_release);
    seq.store ((n | 1u) + 1u, std::memory_order_release);
}

template <typename T>
inline bool lire (const std::atomic<uint32_t>& seq, const T& src, T& dst) noexcept
{
    for (int essai = 0; essai < 8; ++essai)
    {
        const uint32_t a = seq.load (std::memory_order_acquire);
        if (a & 1u)
            continue;
        std::memcpy (static_cast<void*> (&dst), &src, sizeof (T));
        std::atomic_thread_fence (std::memory_order_acquire);
        if (seq.load (std::memory_order_relaxed) == a)
            return true;
    }
    return false;
}

inline void copierNom (char* dst, const char* src) noexcept
{
    std::memset (dst, 0, tailleNom);
    if (src == nullptr)
        return;
    int k = 0;
    while (k < tailleNom - 1 && src[k] != 0)
        ++k;
    if (src[k] != 0)
        while (k > 0 && (((unsigned char) src[k]) & 0xC0) == 0x80)
            --k;
    std::memcpy (dst, src, (size_t) k);
}
} // namespace detail

/** Vue d'une piste pour Cosmogony (liste du live). */
struct VuePiste
{
    int index = -1;
    uint64_t instance = 0;
    uint64_t vuMs = 0;
    Identite id {};
    Pilotage pilote {};
};

class Live
{
public:
    Live() noexcept
    {
        void* p = ouvrirPartage (nomSegment, sizeof (Segment), poignee);
        if (p != nullptr) { seg = static_cast<Segment*> (p); partage_ = true; }
        else seg = &local;
        uint32_t attendu = 0;
        if (seg->magique.compare_exchange_strong (attendu, magique))
            seg->taille.store ((uint32_t) sizeof (Segment));
    }
    ~Live() { if (partage_) fermerPartage (seg, sizeof (Segment), poignee); }
    Live (const Live&) = delete;
    Live& operator= (const Live&) = delete;

    //==== Cote generateur ========================================================================================
    /** Inscrit ou met a jour la piste d'une instance (au chargement, au changement de role ou de nom, et une fois par
        seconde pour rester vivante). Case libre, sinon la plus ancienne. Rend l'index de la case, -1 si impossible. */
    int inscrire (uint64_t instance, const Identite& id, uint64_t maintenantMs) noexcept
    {
        instance &= 0xffffffffffffull;
        if (instance == 0)
            return -1;
        int i = trouver (instance);
        for (int essai = 0; i < 0 && essai < 4; ++essai)
        {
            int vieille = -1;
            for (int k = 0; k < maxPistes; ++k)
            {
                auto& x = seg->cases[(size_t) k];
                if (x.instance.load (std::memory_order_acquire) == 0) { vieille = k; break; }
                if (vieille < 0 || x.vuMs.load() < seg->cases[(size_t) vieille].vuMs.load())
                    vieille = k;
            }
            if (vieille < 0)
                break;
            auto& c = seg->cases[(size_t) vieille];
            uint64_t attendu = c.instance.load();
            if (c.instance.compare_exchange_strong (attendu, instance, std::memory_order_acq_rel))
            {
                detail::ecrire (c.seqPilote, c.pilote, Pilotage {}); // un nouveau venu repart neutre
                i = vieille;
            }
        }
        if (i < 0)
            return -1;
        auto& c = seg->cases[(size_t) i];
        Identite propre = id;
        detail::copierNom (propre.nom, id.nom);
        detail::ecrire (c.seqId, c.id, propre);
        c.vuMs.store (maintenantMs, std::memory_order_release);
        return i;
    }

    /** Libere la case (plugin ferme). */
    void quitter (uint64_t instance) noexcept
    {
        instance &= 0xffffffffffffull;
        if (const int i = trouver (instance); i >= 0)
        {
            uint64_t attendu = instance;
            seg->cases[(size_t) i].instance.compare_exchange_strong (attendu, 0, std::memory_order_acq_rel);
        }
    }

    /** Ce que Cosmogony impose a cette instance. Faux si la piste n'est pas inscrite. */
    bool pilotage (uint64_t instance, Pilotage& p) const noexcept
    {
        instance &= 0xffffffffffffull;
        const int i = trouver (instance);
        return i >= 0 && detail::lire (seg->cases[(size_t) i].seqPilote, seg->cases[(size_t) i].pilote, p);
    }

    /** Une piste du live au moins est-elle en solo ? (un generateur sans solo se tait alors) Avec l'heure, une piste
        en solo qui ne donne plus signe de vie depuis vieMs (plugin plante) ne fait plus taire les autres. */
    bool soloQuelquePart (uint64_t maintenantMs = 0, uint64_t vieMs = 10000) const noexcept
    {
        for (const auto& c : seg->cases)
        {
            if (c.instance.load (std::memory_order_acquire) == 0)
                continue;
            if (maintenantMs != 0 && maintenantMs > c.vuMs.load (std::memory_order_acquire) + vieMs)
                continue;
            Pilotage p;
            if (detail::lire (c.seqPilote, c.pilote, p) && p.solo != 0)
                return true;
        }
        return false;
    }

    //==== Cote Cosmogony =========================================================================================
    /** Les pistes inscrites (vivantes depuis moins de vieMs), dans l'ordre des cases. Rend leur nombre. */
    int lister (std::array<VuePiste, maxPistes>& vues, uint64_t maintenantMs, uint64_t vieMs = 5000) const noexcept
    {
        int n = 0;
        for (int k = 0; k < maxPistes; ++k)
        {
            const auto& c = seg->cases[(size_t) k];
            const uint64_t inst = c.instance.load (std::memory_order_acquire);
            const uint64_t vu = c.vuMs.load (std::memory_order_acquire);
            if (inst == 0 || maintenantMs > vu + vieMs)
                continue;
            VuePiste v;
            v.index = k;
            v.instance = inst;
            v.vuMs = vu;
            if (! detail::lire (c.seqId, c.id, v.id) || ! detail::lire (c.seqPilote, c.pilote, v.pilote))
                continue;
            v.id.nom[tailleNom - 1] = 0;
            vues[(size_t) n++] = v;
        }
        return n;
    }

    /** Ecrit le pilotage d'une piste (garde le numero d'ordre de la case : utiliser ordonner pour une commande). */
    bool piloter (uint64_t instance, const Pilotage& p) noexcept
    {
        instance &= 0xffffffffffffull;
        const int i = trouver (instance);
        if (i < 0)
            return false;
        auto& c = seg->cases[(size_t) i];
        Pilotage ancien;
        Pilotage neuf = p;
        if (detail::lire (c.seqPilote, c.pilote, ancien))
        {
            neuf.numeroOrdre = ancien.numeroOrdre;
            neuf.ordre = ancien.ordre;
            neuf.valeurOrdre = ancien.valeurOrdre;
        }
        detail::ecrire (c.seqPilote, c.pilote, neuf);
        return true;
    }

    /** Envoie une commande ponctuelle a une piste (le numero avance). */
    bool ordonner (uint64_t instance, Ordre o, int32_t valeur = 0) noexcept
    {
        instance &= 0xffffffffffffull;
        const int i = trouver (instance);
        if (i < 0)
            return false;
        auto& c = seg->cases[(size_t) i];
        Pilotage p;
        if (! detail::lire (c.seqPilote, c.pilote, p))
            return false;
        p.ordre = o;
        p.valeurOrdre = valeur;
        ++p.numeroOrdre;
        detail::ecrire (c.seqPilote, c.pilote, p);
        return true;
    }

    void publierParties (const TableauParties& t) noexcept { detail::ecrire (seg->seqParties, seg->parties, t); }
    bool lireParties (TableauParties& t) const noexcept { return detail::lire (seg->seqParties, seg->parties, t); }

    bool partage() const noexcept { return partage_; }
    static constexpr const char* nomSegment = "DrozBosonLive2";

private:
    int trouver (uint64_t instance) const noexcept
    {
        for (int k = 0; k < maxPistes; ++k)
            if (seg->cases[(size_t) k].instance.load (std::memory_order_acquire) == instance)
                return k;
        return -1;
    }

    Segment local {};
    Segment* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};

/** Petit suivi cote generateur : rend l'ordre a executer une seule fois (numero vu garde par l'instance). */
struct SuiviOrdres
{
    uint32_t vu = 0;
    bool premier = true;
    /** Vrai si p porte une commande nouvelle. La premiere lecture ne fait que se caler (pas d'ordre rejoue au chargement). */
    bool nouveau (const Pilotage& p) noexcept
    {
        if (premier) { premier = false; vu = p.numeroOrdre; return false; }
        if (p.numeroOrdre == vu) return false;
        vu = p.numeroOrdre;
        return p.ordre != Ordre::aucun;
    }
};

/** Ce que Cosmogony impose a un generateur, relu a chaque bloc (fil audio, sans allocation). Sans Cosmogony vivant,
    rien n'est impose : une piste coupee ne le reste pas quand on ferme Cosmogony. */
struct SuiviPilotage
{
    Pilotage p {};
    bool muette = false;    // coupee, ou une autre piste est en solo
    bool regenerer = false; // vrai pour ce bloc seulement
    void lire (const Live& live, uint64_t instance, bool cosmogonyVivant, uint64_t maintenantMs) noexcept
    {
        regenerer = false;
        if (! cosmogonyVivant)
        {
            p = {};
            muette = false;
            return;
        }
        Pilotage lu;
        if (live.pilotage (instance, lu)) // sinon : ecriture en cours, on garde ce qu'on savait
        {
            regenerer = ordres.nouveau (lu) && lu.ordre == Ordre::regenerer && lu.figee == 0; // une piste figee garde ce qu'elle joue
            p = lu;
        }
        muette = p.coupee != 0 || (p.solo == 0 && live.soloQuelquePart (maintenantMs));
    }

private:
    SuiviOrdres ordres;
};
} // namespace droz::boson::v2
