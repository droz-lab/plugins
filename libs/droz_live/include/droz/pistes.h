// Pistes (18/12) : chaque plugin Droz qui ecoute Cosmogony y inscrit le nom de la piste de l'hote ou il est pose
// (juce::AudioProcessor::updateTrackProperties), pour que « Qui ecoute » de Cosmogony dise « Orbiter · Basse acide ».
// Zone partagee "DrozBosonPistes1", a part de l'annuaire du mappage (dont la forme est figee par les plugins publies).
// La cle est l'instance envoyee dans l'evenement presence (48 bits). Sans verrou ni allocation apres l'ouverture ;
// l'ouverture fait des appels systeme : jamais dans processBlock (poser et lire non plus : fil de l'interface).
#pragma once

#include <droz/boson.h>
#include <droz/jeu.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace droz::boson
{
constexpr int maxPistes = 64;
constexpr int tailleNomPiste = 64;

struct CasePiste
{
    std::atomic<uint64_t> instance { 0 }; // 0 = case libre
    std::atomic<uint64_t> vuMs { 0 };     // derniere inscription (meme horloge que le meneur)
    std::atomic<uint32_t> seq { 0 };      // impair = ecriture en cours
    Source source = Source::inconnue;
    uint8_t reserve[3] {};
    char nom[tailleNomPiste] {};
};

struct SegmentPistes
{
    std::atomic<uint32_t> magique { 0 };
    std::array<CasePiste, maxPistes> cases {};
};

class Pistes
{
public:
    Pistes() noexcept
    {
        void* p = ouvrirPartage (nomSegment, sizeof (SegmentPistes), poignee);
        if (p != nullptr) { seg = static_cast<SegmentPistes*> (p); partage_ = true; }
        else seg = &local;
    }
    ~Pistes() { if (partage_) fermerPartage (seg, sizeof (SegmentPistes), poignee); }
    Pistes (const Pistes&) = delete;
    Pistes& operator= (const Pistes&) = delete;

    /** Inscrit (ou renomme) la piste d'une instance : au chargement et a chaque updateTrackProperties suffit. Case libre,
        sinon la plus ancienne inscription est reprise. Nom coupe a 63 octets sans casser un caractere UTF-8. */
    bool poser (uint64_t instance, Source source, const char* nom, uint64_t maintenantMs) noexcept
    {
        instance &= 0xffffffffffffull;
        if (instance == 0)
            return false;
        CasePiste* c = trouver (instance);
        // une case libre, sinon la plus ancienne inscription (un plugin qui a plante sans quitter)
        for (int essai = 0; c == nullptr && essai < 4; ++essai)
        {
            CasePiste* vieille = nullptr;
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
        std::memset (c->nom, 0, sizeof (c->nom));
        if (nom != nullptr)
        {
            int k = 0;
            while (k < tailleNomPiste - 1 && nom[k] != 0)
                ++k;
            if (nom[k] != 0)
                while (k > 0 && (((unsigned char) nom[k]) & 0xC0) == 0x80)
                    --k;
            std::memcpy (c->nom, nom, (size_t) k);
        }
        std::atomic_thread_fence (std::memory_order_release);
        c->seq.store ((n | 1u) + 1u, std::memory_order_release);
        c->vuMs.store (maintenantMs, std::memory_order_release);
        return true;
    }

    /** Libere la case (plugin ferme). */
    void quitter (uint64_t instance) noexcept
    {
        instance &= 0xffffffffffffull;
        if (auto* c = trouver (instance))
        {
            uint64_t attendu = instance;
            c->instance.compare_exchange_strong (attendu, 0, std::memory_order_acq_rel);
        }
    }

    /** Copie le nom de piste d'une instance dans nom (tailleNomPiste octets). Faux si inconnue ou nom vide. */
    bool lire (uint64_t instance, char* nom) const noexcept
    {
        instance &= 0xffffffffffffull;
        nom[0] = 0;
        for (const auto& x : seg->cases)
        {
            if (x.instance.load (std::memory_order_acquire) != instance)
                continue;
            for (int essai = 0; essai < 4; ++essai)
            {
                const uint32_t a = x.seq.load (std::memory_order_acquire);
                if (a & 1u)
                    continue;
                std::memcpy (nom, x.nom, tailleNomPiste);
                std::atomic_thread_fence (std::memory_order_acquire);
                if (x.seq.load (std::memory_order_relaxed) == a)
                {
                    nom[tailleNomPiste - 1] = 0;
                    return nom[0] != 0;
                }
            }
            nom[0] = 0;
            return false;
        }
        return false;
    }

    /** (20/12) Les instances d'une source inscrites sous ce nom de piste (comparaison exacte), au plus max. Sert a lier
        deux plugins poses sur la meme piste (liens.h). Rend le nombre trouve. */
    int chercher (Source source, const char* nom, uint64_t* instances, int max) const noexcept
    {
        if (nom == nullptr || nom[0] == 0 || max <= 0)
            return 0;
        int n = 0;
        char lu[tailleNomPiste];
        for (const auto& x : seg->cases)
        {
            const uint64_t inst = x.instance.load (std::memory_order_acquire);
            if (inst == 0 || x.source != source)
                continue;
            if (lire (inst, lu) && std::strncmp (lu, nom, tailleNomPiste - 1) == 0)
            {
                instances[n++] = inst;
                if (n >= max)
                    break;
            }
        }
        return n;
    }

    bool partage() const noexcept { return partage_; }
    static constexpr const char* nomSegment = "DrozBosonPistes1";

private:
    CasePiste* trouver (uint64_t instance) noexcept
    {
        for (auto& x : seg->cases)
            if (x.instance.load (std::memory_order_acquire) == instance)
                return &x;
        return nullptr;
    }

    SegmentPistes local {};
    SegmentPistes* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};
} // namespace droz::boson
