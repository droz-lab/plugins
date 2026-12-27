// Conduite (22/12, Zomban) : les pads XY de « la Main » de Cosmogony, au-dela du jeu (densite, energie, complexite,
// symetrie, swing, humain, deja dans jeu.h). Cosmogony les publie ; chaque generateur les traduit dans ses reglages :
//   Lumiere  : registre (grave -> aigu) et brillance (filtre, CC des synthes) ;
//   Conduite : groupe (le lead seul -> tout le groupe) et dialogue (unisson -> reponses) ;
//   Tension  : dissonance (tensions, 7e, 9e) et mouvement harmonique (stable -> bouge) ;
//   Batterie : hats et percs, kick et snare (sobre -> charge).
// Toutes les valeurs vont de 0 a 1, 0.5 = neutre (le generateur joue comme sans Cosmogony).
// Zone partagee "DrozBosonConduite1", a part des autres. Un seul ecrivain (le Cosmogony meneur), plusieurs lecteurs ;
// lecture et ecriture sans verrou ni allocation (seqlock), aussi dans processBlock. L'ouverture : jamais dans processBlock.
#pragma once

#include <droz/jeu.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace droz::boson
{
constexpr uint32_t versionConduite = 1;

struct Conduite
{
    uint32_t version = versionConduite;
    uint32_t numero = 0; // 0 = rien de publie
    float registre = 0.5f, brillance = 0.5f;
    float groupe = 0.5f, dialogue = 0.5f;
    float dissonance = 0.5f, mouvement = 0.5f;
    float hats = 0.5f, kickSnare = 0.5f;
    float reserve[8] {};
};
static_assert (std::is_trivially_copyable_v<Conduite>);

struct SegmentConduite
{
    std::atomic<uint32_t> magique { 0 };
    std::atomic<uint32_t> seq { 0 };
    Conduite conduite {};
};

class LienConduite
{
public:
    LienConduite() noexcept
    {
        void* p = ouvrirPartage (nomSegment, sizeof (SegmentConduite), poignee);
        if (p != nullptr) { seg = static_cast<SegmentConduite*> (p); partage_ = true; }
        else seg = &local;
    }
    ~LienConduite() { if (partage_) fermerPartage (seg, sizeof (SegmentConduite), poignee); }
    LienConduite (const LienConduite&) = delete;
    LienConduite& operator= (const LienConduite&) = delete;

    bool partage() const noexcept { return partage_; }

    void publier (Conduite c) noexcept
    {
        auto& s = *seg;
        const uint32_t n = s.seq.load (std::memory_order_relaxed);
        s.seq.store (n + 1, std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_release);
        c.numero = n / 2 + 1;
        c.version = versionConduite;
        std::memcpy (static_cast<void*> (&s.conduite), &c, sizeof (Conduite));
        std::atomic_thread_fence (std::memory_order_release);
        s.seq.store (n + 2, std::memory_order_release);
    }

    /** Faux si rien n'est publie ou si une ecriture etait en cours : garder l'ancienne copie (ou les valeurs neutres).
        A croiser avec Lien::meneurVivant : un Cosmogony ferme laisse sa derniere publication. */
    bool lire (Conduite& sortie) const noexcept
    {
        const auto& s = *seg;
        for (int essai = 0; essai < 4; ++essai)
        {
            const uint32_t a = s.seq.load (std::memory_order_acquire);
            if (a & 1u)
                continue;
            Conduite copie;
            std::memcpy (&copie, static_cast<const void*> (&s.conduite), sizeof (Conduite));
            std::atomic_thread_fence (std::memory_order_acquire);
            if (s.seq.load (std::memory_order_relaxed) != a)
                continue;
            if (copie.numero == 0 || copie.version != versionConduite)
                return false;
            sortie = copie;
            return true;
        }
        return false;
    }

    static constexpr const char* nomSegment = "DrozBosonConduite1";

private:
    SegmentConduite local {};
    SegmentConduite* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};
} // namespace droz::boson
