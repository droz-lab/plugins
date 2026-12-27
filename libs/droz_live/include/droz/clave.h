// Clave (21/12, Zomban) : la phrase d'accents qui donne son identite au groove (3-3-2, tresillo, son 3-2...).
// Le Drum Sequencer publie la sienne ; Cosmogony peut imposer une clave au morceau ; Orbiter, Biocycles et les autres
// la lisent pour poser leurs accents dessus, et tout le live respire sur la meme phrase.
// Zone partagee "DrozBosonClave1", a part des autres (dont la forme est figee par les plugins publies).
// Ecrire et lire une case : sans verrou ni allocation, aussi depuis processBlock (sequence paire / impaire).
// Ouvrir la zone et prendre une case : hors fil audio.
#pragma once

#include <droz/boson.h>
#include <droz/jeu.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace droz::boson
{
constexpr int maxClaves = 16;
constexpr uint64_t vivantClaveMs = 2000; // une clave plus vieille : son plugin est parti

/** Une clave : jusqu'a 2 mesures de 32 pas au plus. Bit s de accents[m] = accent fort au pas s de la mesure m. */
struct Clave
{
    Source source = Source::inconnue;
    uint8_t pas = 16;          // pas par mesure (2 a 32)
    uint8_t mesures = 1;       // 1 ou 2
    uint8_t impose = 0;        // 1 : la clave du morceau (Cosmogony), les autres la suivent
    uint32_t accents[2] {};    // accents forts : la clave elle-meme
    uint32_t reponses[2] {};   // accents faibles : la piste qui repond dans les trous (0 = aucun)
    double origineNoires = 0.0;   // debut de la phrase, en noires de l'hote (la mesure 1 de la clave)
    double noiresParMesure = 4.0; // 4/4 = 4, 7/8 = 3.5...
    uint32_t numero = 0;       // change a chaque nouvelle clave (lu seulement)

    bool vide() const noexcept { return (accents[0] | accents[1]) == 0; }
    /** Accent au pas s (compte depuis origineNoires, toutes mesures confondues). */
    bool accent (int64_t pasAbsolu) const noexcept
    {
        if (pas == 0 || mesures == 0)
            return false;
        const int64_t n = (int64_t) pas * mesures;
        const int64_t k = ((pasAbsolu % n) + n) % n;
        return ((accents[k / pas] >> (k % pas)) & 1u) != 0;
    }
};
static_assert (std::is_trivially_copyable_v<Clave>);

struct CaseClave
{
    std::atomic<uint64_t> instance { 0 }; // 48 bits ; 0 = case libre
    std::atomic<uint64_t> vuMs { 0 };     // dernier signe de vie
    std::atomic<uint32_t> sequence { 0 }; // impaire pendant une ecriture
    std::atomic<uint32_t> numero { 0 };
    std::atomic<uint32_t> source { 0 };
    std::atomic<uint32_t> forme { 0 };    // pas | mesures << 8 | impose << 16
    std::atomic<uint32_t> accents[2] {};
    std::atomic<uint32_t> reponses[2] {};
    std::atomic<double> origineNoires { 0.0 };
    std::atomic<double> noiresParMesure { 4.0 };
};

struct SegmentClaves
{
    std::atomic<uint32_t> magique { 0 };
    std::array<CaseClave, maxClaves> cases {};
};

inline bool claveVivante (uint64_t vuMs, uint64_t maintenantMs) noexcept
{
    return vuMs != 0 && maintenantMs + 50 >= vuMs && maintenantMs < vuMs + vivantClaveMs;
}

class Claves
{
public:
    Claves() noexcept
    {
        void* p = ouvrirPartage (nomSegment, sizeof (SegmentClaves), poignee);
        if (p != nullptr) { seg = static_cast<SegmentClaves*> (p); partage_ = true; }
        else seg = &local;
    }
    ~Claves() { if (partage_) fermerPartage (seg, sizeof (SegmentClaves), poignee); }
    Claves (const Claves&) = delete;
    Claves& operator= (const Claves&) = delete;

    /** Prend (ou retrouve) la case d'une instance : une libre, sinon une dont le plugin ne fait plus signe. Hors fil audio. */
    CaseClave* prendre (uint64_t instance, uint64_t maintenantMs) noexcept
    {
        instance &= 0xffffffffffffull;
        if (instance == 0)
            return nullptr;
        if (auto* c = trouver (instance))
            return c;
        for (int essai = 0; essai < 4; ++essai)
            for (auto& x : seg->cases)
            {
                uint64_t a = x.instance.load (std::memory_order_acquire);
                if (a != 0 && claveVivante (x.vuMs.load(), maintenantMs))
                    continue;
                if (x.instance.compare_exchange_strong (a, instance, std::memory_order_acq_rel))
                {
                    x.accents[0].store (0);
                    x.accents[1].store (0);
                    x.vuMs.store (maintenantMs, std::memory_order_release);
                    return &x;
                }
            }
        return nullptr;
    }

    void quitter (uint64_t instance) noexcept
    {
        if (auto* c = trouver (instance))
        {
            uint64_t a = instance & 0xffffffffffffull;
            c->instance.compare_exchange_strong (a, 0, std::memory_order_acq_rel);
        }
    }

    CaseClave* trouver (uint64_t instance) noexcept
    {
        instance &= 0xffffffffffffull;
        if (instance == 0)
            return nullptr;
        for (auto& x : seg->cases)
            if (x.instance.load (std::memory_order_acquire) == instance)
                return &x;
        return nullptr;
    }

    /** Ecrit une clave dans sa case (tout fil, sans verrou). Le numero ne change que si la clave change. */
    static void ecrire (CaseClave& c, const Clave& k, uint64_t maintenantMs) noexcept
    {
        const uint32_t forme = (uint32_t) k.pas | ((uint32_t) k.mesures << 8) | ((uint32_t) k.impose << 16);
        const bool pareille = c.forme.load (std::memory_order_relaxed) == forme
                              && c.accents[0].load (std::memory_order_relaxed) == k.accents[0]
                              && c.accents[1].load (std::memory_order_relaxed) == k.accents[1]
                              && c.reponses[0].load (std::memory_order_relaxed) == k.reponses[0]
                              && c.reponses[1].load (std::memory_order_relaxed) == k.reponses[1]
                              && c.origineNoires.load (std::memory_order_relaxed) == k.origineNoires
                              && c.noiresParMesure.load (std::memory_order_relaxed) == k.noiresParMesure
                              && c.source.load (std::memory_order_relaxed) == (uint32_t) k.source;
        if (! pareille)
        {
            const uint32_t s = c.sequence.load (std::memory_order_relaxed);
            c.sequence.store (s + 1, std::memory_order_release);
            std::atomic_thread_fence (std::memory_order_release);
            c.source.store ((uint32_t) k.source, std::memory_order_relaxed);
            c.forme.store (forme, std::memory_order_relaxed);
            for (int m = 0; m < 2; ++m)
            {
                c.accents[m].store (k.accents[m], std::memory_order_relaxed);
                c.reponses[m].store (k.reponses[m], std::memory_order_relaxed);
            }
            c.origineNoires.store (k.origineNoires, std::memory_order_relaxed);
            c.noiresParMesure.store (k.noiresParMesure, std::memory_order_relaxed);
            c.numero.store (c.numero.load (std::memory_order_relaxed) + 1, std::memory_order_relaxed);
            std::atomic_thread_fence (std::memory_order_release);
            c.sequence.store (s + 2, std::memory_order_release);
        }
        c.vuMs.store (maintenantMs, std::memory_order_release);
    }

    /** Lit une case (tout fil, sans verrou). Faux si elle est en cours d'ecriture trop longtemps ou vide. */
    static bool lire (const CaseClave& c, Clave& k) noexcept
    {
        for (int essai = 0; essai < 8; ++essai)
        {
            const uint32_t s1 = c.sequence.load (std::memory_order_acquire);
            if ((s1 & 1u) != 0)
                continue;
            k.source = (Source) c.source.load (std::memory_order_relaxed);
            const uint32_t forme = c.forme.load (std::memory_order_relaxed);
            k.pas = (uint8_t) (forme & 0xff);
            k.mesures = (uint8_t) ((forme >> 8) & 0xff);
            k.impose = (uint8_t) ((forme >> 16) & 0xff);
            for (int m = 0; m < 2; ++m)
            {
                k.accents[m] = c.accents[m].load (std::memory_order_relaxed);
                k.reponses[m] = c.reponses[m].load (std::memory_order_relaxed);
            }
            k.origineNoires = c.origineNoires.load (std::memory_order_relaxed);
            k.noiresParMesure = c.noiresParMesure.load (std::memory_order_relaxed);
            k.numero = c.numero.load (std::memory_order_relaxed);
            std::atomic_thread_fence (std::memory_order_acquire);
            if (c.sequence.load (std::memory_order_acquire) == s1)
                return k.pas >= 2 && k.pas <= 32 && k.mesures >= 1 && k.mesures <= 2;
        }
        return false;
    }

    /** La clave que tout le monde suit : celle qu'impose Cosmogony si elle vit, sinon celle du Drum Sequencer vivant le
        plus recent. sauf : une instance a ignorer (soi-meme). Tout fil. */
    bool claveDuMorceau (Clave& k, uint64_t maintenantMs, uint64_t sauf = 0) const noexcept
    {
        sauf &= 0xffffffffffffull;
        const CaseClave* imposee = nullptr;
        const CaseClave* ds = nullptr;
        for (const auto& x : seg->cases)
        {
            const uint64_t i = x.instance.load (std::memory_order_acquire);
            if (i == 0 || i == sauf || ! claveVivante (x.vuMs.load(), maintenantMs))
                continue;
            const bool impose = ((x.forme.load() >> 16) & 0xff) != 0;
            if (impose && (imposee == nullptr || x.vuMs.load() > imposee->vuMs.load()))
                imposee = &x;
            if (! impose && x.source.load() == (uint32_t) Source::drumSequencer && (ds == nullptr || x.vuMs.load() > ds->vuMs.load()))
                ds = &x;
        }
        for (const auto* c : { imposee, ds })
            if (c != nullptr && lire (*c, k) && ! k.vide())
                return true;
        return false;
    }

    bool partage() const noexcept { return partage_; }
    static constexpr const char* nomSegment = "DrozBosonClave1";

private:
    SegmentClaves local {};
    SegmentClaves* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};
} // namespace droz::boson
