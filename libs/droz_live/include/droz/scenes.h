// Scenes (21/12) : chaque plugin Droz qui ecoute Cosmogony publie ses memoires (16 Galaxies x 16 cases : pleine ou
// non, et un nom court), pour que la page Scenes de Cosmogony montre une grille unique : une ligne par piste, une
// colonne par case. Zone partagee "DrozBosonScenes1", a part des autres (leur forme est figee par les plugins publies).
// La cle est l'instance envoyee dans l'evenement presence (48 bits), comme pour droz/pistes.h.
// Sans verrou ni allocation apres l'ouverture ; l'ouverture fait des appels systeme : jamais dans processBlock
// (publier et lire non plus : fil de l'interface).
#pragma once

#include <droz/boson.h>
#include <droz/jeu.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace droz::boson
{
constexpr int maxEcouteursScenes = 64;
constexpr int nbGalaxiesScenes = 16, nbCasesScenes = 16;
constexpr int tailleNomScene = 16;

/** Ce qu'un plugin publie : ses memoires. */
struct MemoiresPubliees
{
    std::array<uint16_t, nbGalaxiesScenes> pleines {};                                    // bit c : case c pleine
    std::array<std::array<std::array<char, tailleNomScene>, nbCasesScenes>, nbGalaxiesScenes> noms {}; // UTF-8, coupe
    int8_t galaxie = 0;      // la Galaxy affichee dans le plugin
    int8_t caseActive = -1;  // la derniere memoire rappelee dans cette Galaxy (-1 = aucune)

    bool pleine (int g, int c) const noexcept
    {
        return g >= 0 && g < nbGalaxiesScenes && c >= 0 && c < nbCasesScenes && ((pleines[(size_t) g] >> c) & 1u) != 0;
    }
    /** Pose une case (nom coupe sans casser un caractere UTF-8). */
    void poser (int g, int c, bool estPleine, const char* nom) noexcept
    {
        if (g < 0 || g >= nbGalaxiesScenes || c < 0 || c >= nbCasesScenes)
            return;
        auto& bits = pleines[(size_t) g];
        bits = (uint16_t) (estPleine ? (bits | (1u << c)) : (bits & ~(1u << c)));
        auto& n = noms[(size_t) g][(size_t) c];
        n.fill (0);
        if (! estPleine || nom == nullptr)
            return;
        int k = 0;
        while (k < tailleNomScene - 1 && nom[k] != 0)
            ++k;
        if (nom[k] != 0)
            while (k > 0 && (((unsigned char) nom[k]) & 0xC0) == 0x80)
                --k;
        std::memcpy (n.data(), nom, (size_t) k);
    }
};

struct CaseScenes
{
    std::atomic<uint64_t> instance { 0 }; // 0 = case libre
    std::atomic<uint64_t> vuMs { 0 };
    std::atomic<uint32_t> seq { 0 };      // impair = ecriture en cours
    Source source = Source::inconnue;
    uint8_t reserve[3] {};
    MemoiresPubliees m;
};

struct SegmentScenes
{
    std::atomic<uint32_t> magique { 0 };
    std::array<CaseScenes, maxEcouteursScenes> cases {};
};

class Scenes
{
public:
    Scenes() noexcept
    {
        void* p = ouvrirPartage (nomSegment, sizeof (SegmentScenes), poignee);
        if (p != nullptr) { seg = static_cast<SegmentScenes*> (p); partage_ = true; }
        else seg = &local;
    }
    ~Scenes() { if (partage_) fermerPartage (seg, sizeof (SegmentScenes), poignee); }
    Scenes (const Scenes&) = delete;
    Scenes& operator= (const Scenes&) = delete;

    /** Publie les memoires d'une instance (a chaque changement, ou une fois par seconde). Case libre, sinon la plus
        ancienne publication est reprise. */
    bool publier (uint64_t instance, Source source, const MemoiresPubliees& m, uint64_t maintenantMs) noexcept
    {
        instance &= 0xffffffffffffull;
        if (instance == 0)
            return false;
        CaseScenes* c = trouver (instance);
        for (int essai = 0; c == nullptr && essai < 4; ++essai)
        {
            CaseScenes* vieille = nullptr;
            for (auto& x : seg->cases)
            {
                if (x.instance.load (std::memory_order_acquire) == 0)
                {
                    vieille = &x;
                    break;
                }
                if (vieille == nullptr || x.vuMs.load() < vieille->vuMs.load())
                    vieille = &x;
            }
            if (vieille == nullptr)
                break;
            uint64_t attendu = vieille->instance.load();
            if (vieille->instance.compare_exchange_strong (attendu, instance, std::memory_order_acq_rel))
                c = vieille;
        }
        if (c == nullptr)
            return false;
        const uint32_t n = c->seq.load (std::memory_order_relaxed);
        c->seq.store (n | 1u, std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_release);
        c->source = source;
        std::memcpy (&c->m, &m, sizeof (MemoiresPubliees));
        std::atomic_thread_fence (std::memory_order_release);
        c->seq.store ((n | 1u) + 1u, std::memory_order_release);
        c->vuMs.store (maintenantMs, std::memory_order_release);
        return true;
    }

    void quitter (uint64_t instance) noexcept
    {
        instance &= 0xffffffffffffull;
        if (auto* c = trouver (instance))
        {
            uint64_t attendu = instance;
            c->instance.compare_exchange_strong (attendu, 0, std::memory_order_acq_rel);
        }
    }

    /** Les memoires publiees par une instance. Faux si elle n'a rien publie. */
    bool lire (uint64_t instance, MemoiresPubliees& m) const noexcept
    {
        instance &= 0xffffffffffffull;
        for (const auto& x : seg->cases)
        {
            if (x.instance.load (std::memory_order_acquire) != instance)
                continue;
            for (int essai = 0; essai < 4; ++essai)
            {
                const uint32_t a = x.seq.load (std::memory_order_acquire);
                if (a & 1u)
                    continue;
                std::memcpy (&m, &x.m, sizeof (MemoiresPubliees));
                std::atomic_thread_fence (std::memory_order_acquire);
                if (x.seq.load (std::memory_order_relaxed) == a)
                {
                    for (auto& g : m.noms)
                        for (auto& n : g)
                            n[tailleNomScene - 1] = 0;
                    return true;
                }
            }
            return false;
        }
        return false;
    }

    bool partage() const noexcept { return partage_; }
    static constexpr const char* nomSegment = "DrozBosonScenes1";

private:
    CaseScenes* trouver (uint64_t instance) noexcept
    {
        for (auto& x : seg->cases)
            if (x.instance.load (std::memory_order_acquire) == instance)
                return &x;
        return nullptr;
    }

    SegmentScenes local {};
    SegmentScenes* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};
} // namespace droz::boson
