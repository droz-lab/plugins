// Facade (24/12, Zomban) : les grands reglages des generateurs (style, clave, energie, vie...) lus et changes dans les
// deux sens. Chaque generateur (Drum Sequencer, Orbiter, ...) publie ses grands reglages ici : leur role, leur valeur et,
// pour un menu, la liste de ses choix. Cosmogony les affiche et les change en ecrivant une ligne de Reglages
// (mappage.h), que le Mappeur du generateur applique comme une automation. Un changement fait dans le generateur se
// voit donc tout de suite dans Cosmogony, et l'inverse.
// Le Mappeur (droz_ui/mappeur.h) publie tout seul : un plugin n'a qu'a declarer ses grands reglages (declarerGrands).
// Zone partagee "DrozBosonFacade1". Une case par instance, prise par compare-and-swap ; une case muette depuis 10 s est
// reprise. Ecriture et lecture sans verrou ni allocation (seqlock). L'ouverture : jamais dans processBlock.
#pragma once

#include <droz/boson.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace droz::boson
{
/** Ce que represente un grand reglage, pour que Cosmogony relie le meme role d'un generateur a l'autre. */
enum class Grand : uint8_t
{
    autre = 0,
    style,      // style ou genre du generateur
    clave,      // modele de clave / accents
    energie,
    densite,
    complexite,
    symetrie,
    vie,        // variation, evolution
    swing,
    humain,
    role,       // role d'un Orbiter (basse, lead...)
    jeu,        // jeu / motif (arpege, phrase...)
    registre,
    ecosysteme, // Biocycles : l'ecosysteme qui relie les courbes
    nb
};

inline const char* nomGrand (Grand g) noexcept
{
    static const char* noms[] = { "Autre", "Style", "Clave", "Energie", "Densite", "Complexite", "Symetrie", "Vie",
                                  "Swing", "Humain", "Role", "Jeu", "Registre", "Ecosysteme" };
    const auto i = (size_t) g;
    return i < sizeof (noms) / sizeof (noms[0]) ? noms[i] : "Autre";
}

/** Copie au plus taille-1 octets sans couper un caractere UTF-8 ; dest est toujours terminee. */
inline void copierUtf8 (char* dest, const char* src, int taille) noexcept
{
    std::memset (dest, 0, (size_t) taille);
    if (src == nullptr)
        return;
    int n = 0;
    while (n < taille - 1 && src[n] != 0)
        ++n;
    if (src[n] != 0)
        while (n > 0 && (((unsigned char) src[n]) & 0xC0) == 0x80)
            --n;
    std::memcpy (dest, src, (size_t) n);
}

constexpr int maxGrands = 16;
constexpr int maxChoixGrand = 48;
constexpr int tailleChoix = 24;
constexpr int maxFacades = 32;

struct GrandReglage
{
    int16_t numero = -1;         // index du parametre (le meme que pour les Reglages et les gestes)
    Grand role = Grand::autre;
    uint8_t nbChoix = 0;         // 0 = continu (valeur 0-1)
    float valeur = 0.0f;         // valeur normalisee 0-1 (comme l'hote)
    char nom[tailleChoix] {};    // nom du reglage, UTF-8
    char texte[tailleChoix] {};  // valeur affichee (« Techno », « 62 % »)
    char choix[maxChoixGrand][tailleChoix] {};
};

struct CaseFacade
{
    std::atomic<uint64_t> instance { 0 }; // 0 = case libre
    std::atomic<uint64_t> vuMs { 0 };
    std::atomic<uint32_t> seq { 0 };      // impair = ecriture en cours
    uint32_t version = 0;                 // augmente a chaque publication qui change quelque chose
    Source source = Source::inconnue;
    uint8_t nbGrands = 0;
    uint8_t reserve[2] {};
    char nom[tailleNom] {};
    std::array<GrandReglage, maxGrands> grands {};
};

struct SegmentFacade
{
    std::atomic<uint32_t> magique { 0 };
    std::array<CaseFacade, maxFacades> cases {};
};

/** Copie lue d'une case. */
struct Facade
{
    uint64_t instance = 0;
    uint32_t version = 0;
    Source source = Source::inconnue;
    int nbGrands = 0;
    char nom[tailleNom] {};
    std::array<GrandReglage, maxGrands> grands {};

    /** Le premier grand reglage de ce role, ou nullptr. */
    const GrandReglage* trouver (Grand r) const noexcept
    {
        for (int i = 0; i < nbGrands && i < maxGrands; ++i)
            if (grands[(size_t) i].role == r)
                return &grands[(size_t) i];
        return nullptr;
    }
};

class LienFacade
{
public:
    LienFacade() noexcept
    {
        void* p = ouvrirPartage (nomSegment, sizeof (SegmentFacade), poignee);
        if (p != nullptr) { seg = static_cast<SegmentFacade*> (p); partage_ = true; }
        else seg = &local;
    }
    ~LienFacade() { if (partage_) fermerPartage (seg, sizeof (SegmentFacade), poignee); }
    LienFacade (const LienFacade&) = delete;
    LienFacade& operator= (const LienFacade&) = delete;

    bool partage() const noexcept { return partage_; }

    /** Publie (ou met a jour) la facade d'une instance. Hors fil audio. Faux si la zone est pleine. */
    bool publier (uint64_t instance, Source source, const char* nom, const GrandReglage* grands, int nbGrands, uint64_t maintenantMs) noexcept
    {
        CaseFacade* c = trouver (instance);
        if (c == nullptr)
            for (auto& x : seg->cases)
            {
                uint64_t attendu = x.instance.load (std::memory_order_acquire);
                uint64_t vu = x.vuMs.load (std::memory_order_acquire);
                if (attendu != 0 && maintenantMs < vu + 10000)
                    continue;
                if (attendu != 0 && ! x.vuMs.compare_exchange_strong (vu, maintenantMs, std::memory_order_acq_rel))
                    continue; // un autre la reprend en meme temps
                if (x.instance.compare_exchange_strong (attendu, instance, std::memory_order_acq_rel))
                {
                    c = &x;
                    break;
                }
            }
        if (c == nullptr)
            return false;
        const int n = nbGrands < 0 ? 0 : (nbGrands > maxGrands ? maxGrands : nbGrands);
        char nomCopie[tailleNom];
        copierUtf8 (nomCopie, nom, tailleNom);
        const bool pareil = c->source == source && c->nbGrands == n && std::memcmp (c->nom, nomCopie, tailleNom) == 0
                            && std::memcmp (c->grands.data(), grands, sizeof (GrandReglage) * (size_t) n) == 0;
        if (! pareil)
        {
            const uint32_t s = c->seq.load (std::memory_order_relaxed);
            c->seq.store (s | 1u, std::memory_order_relaxed);
            std::atomic_thread_fence (std::memory_order_release);
            c->source = source;
            copierUtf8 (c->nom, nom, tailleNom);
            c->nbGrands = (uint8_t) n;
            for (int i = 0; i < maxGrands; ++i)
                c->grands[(size_t) i] = i < n ? grands[i] : GrandReglage {};
            c->version += 1;
            std::atomic_thread_fence (std::memory_order_release);
            c->seq.store ((s | 1u) + 1u, std::memory_order_release);
        }
        c->vuMs.store (maintenantMs, std::memory_order_release);
        return true;
    }

    void quitter (uint64_t instance) noexcept
    {
        if (auto* c = trouver (instance))
        {
            uint64_t attendu = instance;
            c->instance.compare_exchange_strong (attendu, 0, std::memory_order_acq_rel);
        }
    }

    /** Copie la case i (0 a maxFacades-1) si elle est vivante (vue depuis moins de 3 s). */
    bool lire (int i, Facade& f, uint64_t maintenantMs) const noexcept
    {
        if (i < 0 || i >= maxFacades)
            return false;
        const auto& x = seg->cases[(size_t) i];
        const uint64_t inst = x.instance.load (std::memory_order_acquire);
        if (inst == 0 || maintenantMs > x.vuMs.load (std::memory_order_acquire) + 3000)
            return false;
        for (int essai = 0; essai < 4; ++essai)
        {
            const uint32_t a = x.seq.load (std::memory_order_acquire);
            if (a & 1u)
                continue;
            f.instance = inst;
            f.version = x.version;
            f.source = x.source;
            f.nbGrands = x.nbGrands;
            std::memcpy (f.nom, x.nom, sizeof (f.nom));
            f.grands = x.grands;
            std::atomic_thread_fence (std::memory_order_acquire);
            if (x.seq.load (std::memory_order_relaxed) == a && x.instance.load (std::memory_order_relaxed) == inst)
            {
                f.nom[tailleNom - 1] = 0;
                return true;
            }
        }
        return false;
    }

    /** La facade d'une instance donnee. */
    bool lireInstance (uint64_t instance, Facade& f, uint64_t maintenantMs) const noexcept
    {
        for (int i = 0; i < maxFacades; ++i)
            if (seg->cases[(size_t) i].instance.load (std::memory_order_acquire) == instance)
                return lire (i, f, maintenantMs);
        return false;
    }

    static constexpr const char* nomSegment = "DrozBosonFacade1";

private:
    CaseFacade* trouver (uint64_t instance) noexcept
    {
        for (auto& x : seg->cases)
            if (x.instance.load (std::memory_order_acquire) == instance)
                return &x;
        return nullptr;
    }

    SegmentFacade local {};
    SegmentFacade* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};

/** Cherche le choix de meme nom (sans casse ni accents ASCII) dans un grand reglage ; -1 si absent. */
inline int choixDuNom (const GrandReglage& g, const char* nom) noexcept
{
    const auto egal = [] (const char* a, const char* b)
    {
        for (; *a != 0 && *b != 0; ++a, ++b)
        {
            char x = *a, y = *b;
            if (x >= 'A' && x <= 'Z') x = (char) (x - 'A' + 'a');
            if (y >= 'A' && y <= 'Z') y = (char) (y - 'A' + 'a');
            if (x != y) return false;
        }
        return *a == *b;
    };
    for (int i = 0; i < g.nbChoix && i < maxChoixGrand; ++i)
        if (egal (g.choix[i], nom))
            return i;
    return -1;
}

/** Valeur normalisee (0-1) du choix k d'un menu de n choix, comme l'hote la voit. */
inline float valeurDuChoix (int k, int n) noexcept { return n <= 1 ? 0.0f : (float) k / (float) (n - 1); }
/** Choix courant d'un menu. */
inline int choixDeValeur (float v, int n) noexcept
{
    if (n <= 1) return 0;
    const int k = (int) (v * (float) (n - 1) + 0.5f);
    return k < 0 ? 0 : (k >= n ? n - 1 : k);
}
} // namespace droz::boson
