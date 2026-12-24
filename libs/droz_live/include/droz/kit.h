// Kit (24/12, Zomban) : le modele de pistes commun au Drum Sequencer (qui joue) et a la Drum Machine (qui sonne).
// Une piste porte un son, un groupe et un role musical. Trois choses a part :
//  - le son dit ce qu'on entend (kick, shaker, taiko...) et donne sa note GM par defaut ;
//  - le groupe range les pistes (Kick, Snare, Hats...) : 8 au plus, de taille variable, nom et couleur modifiables ;
//  - le role musical (pouls, backbeat, clave...) reste a la piste quand elle change de groupe.
// Le numero de piste (0 a 15) est stable : changer le son, l'ordre ou le groupe ne coupe pas le lien.
// Zone partagee "DrozBosonKit1", a part des autres : chaque plugin publie son kit dans sa case, sans verrou.
#pragma once

#include <droz/boson.h>
#include <droz/jeu.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace droz::kit
{
constexpr int maxPistes = 16;
constexpr int maxGroupes = 8;
constexpr int tailleNom = 20; // octets UTF-8, zero final compris

/** Les sons. L'ordre est fige (il voyage entre plugins) : un nouveau son s'ajoute a la fin. */
enum class Son : uint8_t
{
    kick = 0, kickFantome, snare, snareFantome, rim, clap, hatFerme, hatPedale, hatOuvert, shaker, cabasa, tambourin,
    ride, clocheRide, crash, tomAigu, tom, tomBasse, conga, woodblock, clave, cloche, triangle, peau, metal, glitch, nb
};
constexpr int nbSons = (int) Son::nb;

/** Groupes de depart. Un groupe est un numero (0 a 7) : son nom peut changer, son numero non. */
enum GroupeDepart : uint8_t { gKick = 0, gSnare, gHats, gCymbales, gPercs1, gPercs2, nbGroupesDepart };

/** Roles musicaux du Drum Sequencer, dans son ordre (duStyle = celui que le style donne). */
enum class Role : uint8_t { duStyle = 0, pouls, backbeat, clave, reponse, accompagnement, libre };

struct InfoSon
{
    const char* id;  // stable, pour les etats et les presets
    const char* nom; // affiche, UTF-8
    uint8_t note;    // note GM par defaut
    uint8_t groupe;  // groupe de depart
};

inline const InfoSon& info (Son s) noexcept
{
    static constexpr InfoSon t[] = {
        { "kick", "Kick", 36, gKick },              { "kick-fantome", "Kick fantôme", 35, gKick },
        { "snare", "Snare", 38, gSnare },           { "snare-fantome", "Snare fantôme", 40, gSnare },
        { "rim", "Rim", 37, gSnare },               { "clap", "Clap", 39, gSnare },
        { "hat-ferme", "Hat fermé", 42, gHats },    { "hat-pedale", "Hat pédale", 44, gHats },
        { "hat-ouvert", "Hat ouvert", 46, gHats },  { "shaker", "Shaker", 70, gHats },
        { "cabasa", "Cabasa", 69, gHats },          { "tambourin", "Tambourin", 54, gHats },
        { "ride", "Ride", 51, gCymbales },          { "cloche-ride", "Cloche ride", 53, gCymbales },
        { "crash", "Crash", 49, gCymbales },        { "tom-aigu", "Tom aigu", 50, gPercs1 },
        { "tom", "Tom", 45, gPercs1 },              { "tom-basse", "Tom basse", 41, gPercs1 },
        { "conga", "Conga", 63, gPercs1 },          { "woodblock", "Woodblock", 76, gPercs1 },
        { "clave", "Clave", 75, gPercs1 },          { "cloche", "Cloche", 56, gPercs2 },
        { "triangle", "Triangle", 81, gPercs2 },    { "peau", "Peau", 60, gPercs1 },
        { "metal", "Métal", 58, gPercs2 },          { "glitch", "Glitch", 67, gPercs2 },
    };
    static_assert (sizeof (t) / sizeof (t[0]) == (size_t) Son::nb);
    return t[(int) s < nbSons ? (int) s : 0];
}

inline uint8_t groupeParDefaut (Son s) noexcept { return info (s).groupe; }

/** Le son qu'une note GM designe (les notes du Drum Sequencer comprises). Faux si la note ne dit rien. */
inline bool sonDeNote (int note, Son& s) noexcept
{
    for (int k = 0; k < nbSons; ++k)
        if (info ((Son) k).note == note)
        {
            s = (Son) k;
            return true;
        }
    switch (note)
    {
        case 43: s = Son::tomBasse; return true;
        case 47: s = Son::tom; return true;
        case 48: case 65: s = Son::tomAigu; return true;
        case 52: case 55: case 57: s = Son::crash; return true;
        case 59: s = Son::ride; return true;
        case 61: case 62: s = Son::conga; return true;
        case 64: case 66: s = Son::peau; return true;
        case 77: s = Son::woodblock; return true;
        case 80: s = Son::triangle; return true;
        case 82: s = Son::shaker; return true;
        default: return false;
    }
}

inline const char* nomGroupe (int g) noexcept
{
    static const char* n[] = { "Kick", "Snare", "Hats", "Cymbales", "Percs 1", "Percs 2", "Groupe 7", "Groupe 8" };
    return g >= 0 && g < maxGroupes ? n[g] : n[0];
}

/** Copie un nom UTF-8 dans un champ fixe, sans couper un caractere accentue. */
inline void copierNom (char (&sortie)[tailleNom], const char* nom) noexcept
{
    int n = 0;
    while (nom != nullptr && n < tailleNom - 1 && nom[n] != 0)
        ++n;
    while (n > 0 && nom[n] != 0 && ((unsigned char) nom[n] & 0xc0) == 0x80)
        --n;
    std::memset (sortie, 0, sizeof (sortie));
    if (n > 0)
        std::memcpy (sortie, nom, (size_t) n);
}

struct Piste
{
    uint8_t active = 0;
    Son son = Son::kick;
    uint8_t groupe = 0;
    Role role = Role::duStyle;
    uint8_t note = 36;
    int8_t varianteDe = -1; // numero de la piste dont celle-ci est une variante (kick fantome -> kick), -1 = aucune
    uint8_t coupee = 0;
    uint8_t reserve = 0;
    char nom[tailleNom] {}; // nom du son choisi, UTF-8
};

struct Groupe
{
    uint8_t actif = 0;
    uint8_t couleur = 0; // index de droz::ui::colours::track
    char nom[tailleNom] {};
};

struct Kit
{
    std::array<Piste, maxPistes> pistes {};
    std::array<Groupe, maxGroupes> groupes {};
    char nom[tailleNom] {};
};
static_assert (std::is_trivially_copyable_v<Kit>);

/** Les six groupes de depart. */
inline void groupesDeDepart (Kit& k) noexcept
{
    for (int g = 0; g < maxGroupes; ++g)
    {
        auto& x = k.groupes[(size_t) g];
        x.actif = g < nbGroupesDepart ? 1 : 0;
        x.couleur = (uint8_t) g;
        copierNom (x.nom, nomGroupe (g));
    }
}

//==============================================================================
// Echange entre plugins
constexpr int maxKits = 8;
constexpr uint64_t vivantMs = 3000;

struct CaseKit
{
    std::atomic<uint64_t> instance { 0 }; // 48 bits ; 0 = case libre
    std::atomic<uint64_t> vuMs { 0 };
    std::atomic<uint32_t> source { 0 };
    std::atomic<uint32_t> sequence { 0 }; // impaire pendant une ecriture
    Kit kit {};
};

struct SegmentKits
{
    std::atomic<uint32_t> magique { 0 };
    std::array<CaseKit, maxKits> cases {};
};

inline bool vivant (uint64_t vuMs, uint64_t maintenantMs) noexcept
{
    return vuMs != 0 && maintenantMs + 100 >= vuMs && maintenantMs < vuMs + vivantMs;
}

/** Acces a la zone. Ouvrir (constructeur) : hors fil audio. Publier : un seul fil par instance. */
class Kits
{
public:
    Kits() noexcept
    {
        void* p = boson::ouvrirPartage (nomSegment, sizeof (SegmentKits), poignee);
        if (p != nullptr) { seg = static_cast<SegmentKits*> (p); partage_ = true; }
        else seg = &local;
    }
    ~Kits() { if (partage_) boson::fermerPartage (seg, sizeof (SegmentKits), poignee); }
    Kits (const Kits&) = delete;
    Kits& operator= (const Kits&) = delete;

    /** Publie (ou rafraichit) le kit d'une instance, environ une fois par seconde et a chaque changement. */
    bool publier (uint64_t instance, boson::Source source, const Kit& k, uint64_t maintenantMs) noexcept
    {
        auto* c = prendre (instance & masque, maintenantMs);
        if (c == nullptr)
            return false;
        if (std::memcmp (&c->kit, &k, sizeof (Kit)) != 0 || c->source.load() != (uint32_t) source)
        {
            const uint32_t s = c->sequence.load (std::memory_order_relaxed) | 1u;
            c->sequence.store (s, std::memory_order_relaxed);
            std::atomic_thread_fence (std::memory_order_release);
            std::memcpy (static_cast<void*> (&c->kit), &k, sizeof (Kit));
            c->source.store ((uint32_t) source, std::memory_order_relaxed);
            c->sequence.store (s + 1, std::memory_order_release);
        }
        c->vuMs.store (maintenantMs, std::memory_order_release);
        return true;
    }

    void quitter (uint64_t instance) noexcept
    {
        for (auto& c : seg->cases)
        {
            uint64_t a = instance & masque;
            if (a != 0)
                c.instance.compare_exchange_strong (a, 0, std::memory_order_acq_rel);
        }
    }

    /** Le kit vivant le plus recent d'un type de plugin. Rend son instance, 0 s'il n'y en a pas. */
    uint64_t lire (boson::Source source, Kit& sortie, uint64_t maintenantMs) const noexcept
    {
        const CaseKit* mieux = nullptr;
        for (const auto& c : seg->cases)
            if (c.instance.load (std::memory_order_acquire) != 0 && c.source.load() == (uint32_t) source
                && vivant (c.vuMs.load(), maintenantMs) && (mieux == nullptr || c.vuMs.load() > mieux->vuMs.load()))
                mieux = &c;
        if (mieux == nullptr)
            return 0;
        for (int essai = 0; essai < 8; ++essai)
        {
            const uint32_t a = mieux->sequence.load (std::memory_order_acquire);
            if ((a & 1u) != 0)
                continue;
            Kit copie;
            std::memcpy (static_cast<void*> (&copie), &mieux->kit, sizeof (Kit));
            std::atomic_thread_fence (std::memory_order_acquire);
            if (mieux->sequence.load (std::memory_order_relaxed) != a)
                continue;
            sortie = copie;
            return mieux->instance.load();
        }
        return 0;
    }

    bool partage() const noexcept { return partage_; }
    static constexpr const char* nomSegment = "DrozBosonKit1";

private:
    static constexpr uint64_t masque = 0xffffffffffffull;

    CaseKit* prendre (uint64_t instance, uint64_t maintenantMs) noexcept
    {
        if (instance == 0)
            return nullptr;
        for (auto& c : seg->cases)
            if (c.instance.load (std::memory_order_acquire) == instance)
                return &c;
        for (auto& c : seg->cases)
        {
            uint64_t a = c.instance.load (std::memory_order_acquire);
            if (a != 0 && vivant (c.vuMs.load(), maintenantMs))
                continue;
            if (c.instance.compare_exchange_strong (a, instance, std::memory_order_acq_rel))
                return &c;
        }
        return nullptr;
    }

    SegmentKits local {};
    SegmentKits* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};
} // namespace droz::kit
