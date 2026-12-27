// Liens (20/12) : deux plugins Droz poses sur la MEME piste de l'hote se parlent directement. Premier usage : Orbiter
// et Biocycles. Orbiter (le meneur de la piste) ecrit sa case : son energie, la longueur de sa grille, ses drops.
// Biocycles retrouve l'Orbiter de sa piste par le nom de piste (zone Pistes, voir pistes.h), lit sa case et y signe
// sa presence : chacun sait ainsi que l'autre est vivant (signe de moins de 2 s).
// Zone partagee "DrozBosonLiens1", a part des autres (dont la forme est figee par les plugins publies).
// Champs atomiques sans verrou : lire et ecrire une case se fait aussi depuis processBlock. Ouvrir la zone, prendre
// une case (prendre) et chercher l'Orbiter d'une piste : hors fil audio.
#pragma once

#include <droz/jeu.h>
#include <droz/pistes.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace droz::boson
{
constexpr int maxLiens = 32;
constexpr uint64_t vivantLienMs = 2000; // un signe plus vieux : l'autre est parti

struct CaseLien
{
    std::atomic<uint64_t> meneur { 0 };       // instance de l'Orbiter (48 bits) ; 0 = case libre
    std::atomic<uint64_t> vuMeneurMs { 0 };   // son dernier signe
    std::atomic<uint64_t> suiveur { 0 };      // instance du Biocycles qui le suit
    std::atomic<uint64_t> vuSuiveurMs { 0 };  // son dernier signe
    std::atomic<float> energie { 0.5f };      // 0 a 1 : l'energie que joue Orbiter
    std::atomic<float> cycleNoires { 0.0f };  // longueur de sa grille, en noires (0 = inconnue)
    std::atomic<uint32_t> phaseDrop { 0 };    // PhaseDrop
    std::atomic<uint32_t> numeroImpact { 0 }; // change a chaque nouvel impact
    std::atomic<double> impactNoires { -1.0 };// position du dernier impact annonce, en noires de l'hote
};

struct SegmentLiens
{
    std::atomic<uint32_t> magique { 0 };
    std::array<CaseLien, maxLiens> cases {};
};

inline bool vivant (uint64_t vuMs, uint64_t maintenantMs) noexcept
{
    return vuMs != 0 && maintenantMs + 50 >= vuMs && maintenantMs < vuMs + vivantLienMs;
}

class Liens
{
public:
    Liens() noexcept
    {
        void* p = ouvrirPartage (nomSegment, sizeof (SegmentLiens), poignee);
        if (p != nullptr) { seg = static_cast<SegmentLiens*> (p); partage_ = true; }
        else seg = &local;
    }
    ~Liens() { if (partage_) fermerPartage (seg, sizeof (SegmentLiens), poignee); }
    Liens (const Liens&) = delete;
    Liens& operator= (const Liens&) = delete;

    /** Le meneur prend (ou retrouve) sa case : une libre, sinon une dont le meneur ne fait plus signe. Hors fil audio.
        Le pointeur rendu reste valable tant que cet objet vit ; le meneur y ecrit ensuite depuis n'importe quel fil. */
    CaseLien* prendre (uint64_t meneur, uint64_t maintenantMs) noexcept
    {
        meneur &= 0xffffffffffffull;
        if (meneur == 0)
            return nullptr;
        if (auto* c = trouver (meneur))
            return c;
        for (int essai = 0; essai < 4; ++essai)
            for (auto& x : seg->cases)
            {
                uint64_t a = x.meneur.load (std::memory_order_acquire);
                if (a != 0 && vivant (x.vuMeneurMs.load(), maintenantMs))
                    continue;
                if (x.meneur.compare_exchange_strong (a, meneur, std::memory_order_acq_rel))
                {
                    x.suiveur.store (0);
                    x.vuSuiveurMs.store (0);
                    x.phaseDrop.store (0);
                    x.impactNoires.store (-1.0);
                    x.vuMeneurMs.store (maintenantMs, std::memory_order_release);
                    return &x;
                }
            }
        return nullptr;
    }

    /** Libere la case du meneur (plugin ferme). */
    void quitter (uint64_t meneur) noexcept
    {
        meneur &= 0xffffffffffffull;
        if (auto* c = trouver (meneur))
        {
            uint64_t a = meneur;
            c->meneur.compare_exchange_strong (a, 0, std::memory_order_acq_rel);
        }
    }

    /** La case d'un meneur, s'il en a une. */
    CaseLien* trouver (uint64_t meneur) noexcept
    {
        meneur &= 0xffffffffffffull;
        if (meneur == 0)
            return nullptr;
        for (auto& x : seg->cases)
            if (x.meneur.load (std::memory_order_acquire) == meneur)
                return &x;
        return nullptr;
    }

    /** Le suiveur cherche le meneur vivant de sa piste (meme nom de piste dans la zone Pistes, source donnee). Le plus
        recent s'il y en a plusieurs. nullptr : aucun. Hors fil audio. */
    CaseLien* meneurDeLaPiste (const Pistes& pistes, Source source, const char* nomPiste, uint64_t maintenantMs) noexcept
    {
        if (nomPiste == nullptr || nomPiste[0] == 0)
            return nullptr;
        std::array<uint64_t, 8> candidats {};
        const int n = pistes.chercher (source, nomPiste, candidats.data(), (int) candidats.size());
        CaseLien* meilleur = nullptr;
        for (int k = 0; k < n; ++k)
            if (auto* c = trouver (candidats[(size_t) k]); c != nullptr && vivant (c->vuMeneurMs.load(), maintenantMs))
                if (meilleur == nullptr || c->vuMeneurMs.load() > meilleur->vuMeneurMs.load())
                    meilleur = c;
        return meilleur;
    }

    bool partage() const noexcept { return partage_; }
    static constexpr const char* nomSegment = "DrozBosonLiens1";

private:
    SegmentLiens local {};
    SegmentLiens* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};
} // namespace droz::boson
