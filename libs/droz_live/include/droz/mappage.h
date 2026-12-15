// Mappage (12/12) : le looper de Cosmogony enregistre ce qu'on touche dans n'importe quel plugin Droz, puis le rejoue.
// Trois pieces, toutes sans verrou ni allocation apres l'ouverture :
//  - geste (evenement Boson) : un plugin signale un reglage touche a la main (instance, numero, valeur 0-1) ;
//  - Annuaire (zone partagee "DrozBosonNoms1") : chaque plugin y inscrit son nom et les noms de ses reglages, pour que
//    Cosmogony affiche « Drum Sequencer · Densite » et pose ses tags ;
//  - Reglages (zone partagee "DrozBosonReglages1") : Cosmogony y ecrit la valeur que chaque prise impose ; chaque plugin
//    lit les lignes de son instance et regle ses parametres (comme une automation).
// L'instance d'un plugin est un identifiant tire au hasard une fois et garde dans son etat : une prise retrouve son
// plugin a la reouverture du projet.
#pragma once

#include <droz/boson.h>
#include <droz/jeu.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace droz::boson
{
constexpr int maxParamsAnnonces = 512; // Biocycles en a 253 : de la marge
constexpr int tailleNomParam = 28;
constexpr int maxInscrits = 32;
constexpr int maxReglages = 256;

/** Geste : note + valeur * 256 = numero du reglage (0-32767, bit 15 = fin du geste), extra = valeur 0-1,
    positionNoires = instance (48 bits, exact en double). */
inline Evenement geste (Source source, uint64_t instance, int numero, float valeur, bool fin) noexcept
{
    Evenement e;
    e.type = TypeEvenement::geste;
    e.source = source;
    const int n = (numero & 0x7fff) | (fin ? 0x8000 : 0);
    e.note = (uint8_t) (n & 0xff);
    e.valeur = (uint8_t) ((n >> 8) & 0xff);
    e.extra = valeur;
    e.positionNoires = (double) (instance & 0xffffffffffffull);
    return e;
}
inline int numeroGeste (const Evenement& e) noexcept { return (e.note | (e.valeur << 8)) & 0x7fff; }
inline bool finGeste (const Evenement& e) noexcept { return ((e.valeur << 8) & 0x8000) != 0; }
inline uint64_t instanceGeste (const Evenement& e) noexcept { return (uint64_t) e.positionNoires; }
/** Instance a 48 bits (pour tenir exactement dans un double), jamais 0. */
inline uint64_t instance48 (uint64_t brut) noexcept { const uint64_t v = brut & 0xffffffffffffull; return v == 0 ? 1 : v; }

// --- Annuaire ---

struct Inscrit
{
    std::atomic<uint64_t> instance { 0 }; // 0 = case libre
    std::atomic<uint64_t> vuMs { 0 };     // dernier signe de vie (meme horloge que le meneur)
    std::atomic<uint32_t> seq { 0 };      // impair = ecriture en cours
    Source source = Source::inconnue;
    uint8_t reserve[3] {};
    int32_t nbParams = 0;
    char nom[tailleNom] {};
    char params[maxParamsAnnonces][tailleNomParam] {};
};

struct SegmentAnnuaire
{
    std::atomic<uint32_t> magique { 0 };
    std::array<Inscrit, maxInscrits> inscrits {};
};

/** Ce qu'un lecteur obtient d'une inscription (copie). */
struct Fiche
{
    uint64_t instance = 0;
    Source source = Source::inconnue;
    int nbParams = 0;
    char nom[tailleNom] {};
};

class Annuaire
{
public:
    Annuaire() noexcept
    {
        void* p = ouvrirPartage (nomSegmentAnnuaire, sizeof (SegmentAnnuaire), poignee);
        if (p != nullptr) { seg = static_cast<SegmentAnnuaire*> (p); partage_ = true; }
        else seg = &local;
    }
    ~Annuaire() { if (partage_) fermerPartage (seg, sizeof (SegmentAnnuaire), poignee); }
    Annuaire (const Annuaire&) = delete;
    Annuaire& operator= (const Annuaire&) = delete;

    /** Inscrit (ou met a jour) un plugin. Hors fil audio. Faux si l'annuaire est plein. Une case muette depuis 10 s
        est reprise. noms : nbParams chaines (coupees a 27 caracteres). */
    bool inscrire (uint64_t instance, Source source, const char* nom, const char* const* noms, int nbParams, uint64_t maintenantMs) noexcept
    {
        Inscrit* c = trouver (instance);
        if (c == nullptr)
            for (auto& x : seg->inscrits)
            {
                uint64_t attendu = 0;
                const uint64_t vu = x.vuMs.load (std::memory_order_acquire);
                if (x.instance.load() != 0 && maintenantMs < vu + 10000)
                    continue;
                attendu = x.instance.load();
                if (x.instance.compare_exchange_strong (attendu, instance, std::memory_order_acq_rel))
                {
                    c = &x;
                    break;
                }
            }
        if (c == nullptr)
            return false;
        const uint32_t n = c->seq.load (std::memory_order_relaxed);
        c->seq.store (n | 1u, std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_release);
        c->source = source;
        copier (c->nom, nom, tailleNom);
        c->nbParams = nbParams < 0 ? 0 : (nbParams > maxParamsAnnonces ? maxParamsAnnonces : nbParams);
        for (int i = 0; i < c->nbParams; ++i)
            copier (c->params[i], noms[i], tailleNomParam);
        std::atomic_thread_fence (std::memory_order_release);
        c->seq.store ((n | 1u) + 1u, std::memory_order_release);
        c->vuMs.store (maintenantMs, std::memory_order_release);
        return true;
    }

    /** Signe de vie (environ chaque seconde). */
    void battre (uint64_t instance, uint64_t maintenantMs) noexcept
    {
        if (auto* c = trouver (instance))
            c->vuMs.store (maintenantMs, std::memory_order_release);
    }

    /** Libere la case (plugin ferme). */
    void quitter (uint64_t instance) noexcept
    {
        if (auto* c = trouver (instance))
        {
            uint64_t attendu = instance;
            c->instance.compare_exchange_strong (attendu, 0, std::memory_order_acq_rel);
        }
    }

    /** Copie la fiche d'une instance et, si nom != nullptr, le nom de son reglage `numero`. Faux si inconnue. */
    bool lire (uint64_t instance, Fiche& f, int numero = -1, char* nom = nullptr) const noexcept
    {
        for (const auto& x : seg->inscrits)
        {
            if (x.instance.load (std::memory_order_acquire) != instance)
                continue;
            for (int essai = 0; essai < 4; ++essai)
            {
                const uint32_t a = x.seq.load (std::memory_order_acquire);
                if (a & 1u)
                    continue;
                f.instance = instance;
                f.source = x.source;
                f.nbParams = x.nbParams;
                std::memcpy (f.nom, x.nom, sizeof (f.nom));
                if (nom != nullptr)
                {
                    if (numero >= 0 && numero < f.nbParams && numero < maxParamsAnnonces)
                        std::memcpy (nom, x.params[numero], tailleNomParam);
                    else
                        nom[0] = 0;
                }
                std::atomic_thread_fence (std::memory_order_acquire);
                if (x.seq.load (std::memory_order_relaxed) == a)
                {
                    f.nom[tailleNom - 1] = 0;
                    if (nom != nullptr)
                        nom[tailleNomParam - 1] = 0;
                    return true;
                }
            }
            return false;
        }
        return false;
    }

    static constexpr const char* nomSegmentAnnuaire = "DrozBosonNoms1";

private:
    Inscrit* trouver (uint64_t instance) noexcept
    {
        for (auto& x : seg->inscrits)
            if (x.instance.load (std::memory_order_acquire) == instance)
                return &x;
        return nullptr;
    }
    static void copier (char* dest, const char* src, int taille) noexcept
    {
        std::memset (dest, 0, (size_t) taille);
        if (src == nullptr)
            return;
        // coupe sans casser un caractere UTF-8 : si on coupe, on recule jusqu'au debut du caractere coupe
        int n = 0;
        while (n < taille - 1 && src[n] != 0)
            ++n;
        if (src[n] != 0)
            while (n > 0 && (((unsigned char) src[n]) & 0xC0) == 0x80)
                --n;
        std::memcpy (dest, src, (size_t) n);
    }

    SegmentAnnuaire local {};
    SegmentAnnuaire* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};

// --- Reglages imposes par Cosmogony ---

struct LigneReglage
{
    std::atomic<uint32_t> seq { 0 };      // impair = ecriture en cours
    uint64_t instance = 0;                // 0 = ligne libre
    int32_t numero = 0;
    float valeur = 0.0f;
    uint32_t version = 0;                 // augmente a chaque nouvelle valeur
};

struct SegmentReglages
{
    std::atomic<uint32_t> magique { 0 };
    std::array<LigneReglage, maxReglages> lignes {};
};

/** Un seul ecrivain (Cosmogony, sur son fil audio), plusieurs lecteurs. */
class Reglages
{
public:
    Reglages() noexcept
    {
        void* p = ouvrirPartage (nomSegmentReglages, sizeof (SegmentReglages), poignee);
        if (p != nullptr) { seg = static_cast<SegmentReglages*> (p); partage_ = true; }
        else seg = &local;
    }
    ~Reglages() { if (partage_) fermerPartage (seg, sizeof (SegmentReglages), poignee); }
    Reglages (const Reglages&) = delete;
    Reglages& operator= (const Reglages&) = delete;

    /** Ecrit la ligne i (0-255). instance 0 = liberer la ligne. */
    void ecrire (int i, uint64_t instance, int numero, float valeur) noexcept
    {
        if (i < 0 || i >= maxReglages)
            return;
        auto& l = seg->lignes[(size_t) i];
        const uint32_t n = l.seq.load (std::memory_order_relaxed);
        l.seq.store (n | 1u, std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_release);
        l.instance = instance;
        l.numero = numero;
        l.valeur = valeur;
        l.version += 1;
        std::atomic_thread_fence (std::memory_order_release);
        l.seq.store ((n | 1u) + 1u, std::memory_order_release);
    }

    /** Lit la ligne i. Faux si elle est libre ou en cours d'ecriture. */
    bool lire (int i, uint64_t& instance, int& numero, float& valeur, uint32_t& version) const noexcept
    {
        if (i < 0 || i >= maxReglages)
            return false;
        const auto& l = seg->lignes[(size_t) i];
        const uint32_t a = l.seq.load (std::memory_order_acquire);
        if (a & 1u)
            return false;
        instance = l.instance;
        numero = l.numero;
        valeur = l.valeur;
        version = l.version;
        std::atomic_thread_fence (std::memory_order_acquire);
        return l.seq.load (std::memory_order_relaxed) == a && instance != 0;
    }

    static constexpr const char* nomSegmentReglages = "DrozBosonReglages1";

private:
    SegmentReglages local {};
    SegmentReglages* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};

/** Famille d'un reglage d'apres son nom (tags du looper). */
inline const char* familleReglage (const char* nom) noexcept
{
    char b[64] {};
    int n = 0;
    for (; nom != nullptr && nom[n] != 0 && n < 63; ++n)
        b[n] = (char) ((nom[n] >= 'A' && nom[n] <= 'Z') ? nom[n] - 'A' + 'a' : nom[n]);
    const auto contient = [&] (const char* m) { return std::strstr (b, m) != nullptr; };
    if (contient ("filt") || contient ("cutoff") || contient ("reso") || contient ("coupure"))
        return "Filtre";
    if (contient ("volume") || contient ("gain") || contient ("niveau") || contient ("level"))
        return "Volume";
    if (contient ("densit") || contient ("complex") || contient ("sym") || contient ("nergie") || contient ("forme") || contient ("vie"))
        return "Geste";
    if (contient ("swing") || contient ("humain") || contient ("groove"))
        return "Groove";
    if (contient ("reverb") || contient ("delay") || contient ("effet") || contient ("fx") || contient ("echo"))
        return "Effet";
    if (contient ("pitch") || contient ("hauteur") || contient ("transpo") || contient ("ton"))
        return "Hauteur";
    if (contient ("drop") || contient ("mont") || contient ("intensit") || contient ("respiration"))
        return "Drop";
    return "Autre";
}
} // namespace droz::boson
