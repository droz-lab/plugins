// Ecoute (21/12) : ce que les Oreilles entendent des musiciens du live, pour Cosmogony. Zone partagee a part,
// "DrozBosonEcoute1" : 16 musiciens au plus, une case chacun (instance de presence, 48 bits). Chaque Oreille ecrit sa
// case 20 fois par seconde (seqlock), Cosmogony les lit. Sans verrou ni allocation apres l'ouverture ; ecrire et lire
// sont utilisables dans processBlock. Forme figee une fois publiee : ajouter en fin de Mesures seulement.
#pragma once

#include <droz/boson.h>
#include <droz/boson2.h>
#include <droz/jeu.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace droz::boson::ecoute
{
constexpr uint32_t magique = 0x44454331; // "DEC1"
constexpr int maxMusiciens = 16;
constexpr uint8_t pasDeNote = 255;

/** Ce que le musicien joue surtout : dit a Cosmogony quelles mesures croire. Ajouter en fin seulement. */
enum class Jeu : uint8_t { autoDetecte = 0, melodique, harmonique, percussif, nb };

inline const char* nomJeu (Jeu j) noexcept
{
    static const char* n[] = { "Auto", "Mélodique", "Harmonique", "Percussif" };
    const int i = (int) j;
    return n[i < 0 || i >= (int) Jeu::nb ? 0 : i];
}

/** Ce qu'une Oreille publie. */
struct Mesures
{
    uint32_t numero = 0;          // avance a chaque publication
    Jeu jeu = Jeu::autoDetecte;   // reglage de l'Oreille (Auto = deduit)
    Jeu jeuDeduit = Jeu::autoDetecte;
    uint8_t silence = 1;          // 1 = sous le seuil
    uint8_t note = pasDeNote;     // note MIDI tenue (melodique), pasDeNote sinon
    float energie = 0.0f;         // 0..1 (-60 dB .. 0 dB)
    float niveauDb = -120.0f;
    float attaquesParTemps = 0.0f; // densite : attaques par noire, moyenne sur ~2 mesures
    uint32_t attaques = 0;        // compte total (pour voir chaque attaque)
    double positionAttaque = -1.0; // position (noires) de la derniere attaque, -1 = hote arrete
    float placement = 0.0f;       // ecart moyen a la double-croche : -0.5 (en avance) .. +0.5 (en retard)
    float placementMs = 0.0f;
    float confianceNote = 0.0f;   // 0..1
    float justesse = 0.0f;        // ecart en cents a la note
    float brillance = 0.0f;       // centre spectral en Hz
    std::array<float, 12> chroma {}; // cumul glissant, normalise (max = 1), do = 0
    float certitudeChroma = 0.0f; // 0..1 : combien de son a nourri le cumul
};

struct CaseMusicien
{
    std::atomic<uint64_t> instance { 0 };
    std::atomic<uint64_t> vuMs { 0 };
    std::atomic<uint32_t> seq { 0 };
    char nom[v2::tailleNom] {};
    Mesures m {};
};

struct Segment
{
    std::atomic<uint32_t> magique { 0 };
    std::atomic<uint32_t> taille { 0 };
    std::array<CaseMusicien, maxMusiciens> cases {};
};

struct VueMusicien
{
    uint64_t instance = 0;
    uint64_t vuMs = 0;
    char nom[v2::tailleNom] {};
    Mesures m {};
};

class Zone
{
public:
    Zone() noexcept
    {
        void* p = ouvrirPartage (nomSegment, sizeof (Segment), poignee);
        if (p != nullptr) { seg = static_cast<Segment*> (p); partage_ = true; }
        else seg = &local;
        uint32_t attendu = 0;
        if (seg->magique.compare_exchange_strong (attendu, magique))
            seg->taille.store ((uint32_t) sizeof (Segment));
    }
    ~Zone() { if (partage_) fermerPartage (seg, sizeof (Segment), poignee); }
    Zone (const Zone&) = delete;
    Zone& operator= (const Zone&) = delete;

    /** Oreille : ecrit ses mesures (et le nom de sa piste). Case libre, sinon la plus ancienne. Faux si impossible. */
    bool publier (uint64_t instance, const char* nom, const Mesures& m, uint64_t maintenantMs) noexcept
    {
        instance &= 0xffffffffffffull;
        if (instance == 0)
            return false;
        int i = trouver (instance);
        for (int essai = 0; i < 0 && essai < 4; ++essai)
        {
            int vieille = -1;
            for (int k = 0; k < maxMusiciens; ++k)
            {
                auto& x = seg->cases[(size_t) k];
                if (x.instance.load (std::memory_order_acquire) == 0) { vieille = k; break; }
                if (vieille < 0 || x.vuMs.load() < seg->cases[(size_t) vieille].vuMs.load())
                    vieille = k;
            }
            if (vieille < 0)
                break;
            uint64_t attendu = seg->cases[(size_t) vieille].instance.load();
            if (seg->cases[(size_t) vieille].instance.compare_exchange_strong (attendu, instance, std::memory_order_acq_rel))
                i = vieille;
        }
        if (i < 0)
            return false;
        auto& c = seg->cases[(size_t) i];
        const uint32_t n = c.seq.load (std::memory_order_relaxed);
        c.seq.store (n | 1u, std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_release);
        if (nom != nullptr)
            v2::detail::copierNom (c.nom, nom);
        std::memcpy (static_cast<void*> (&c.m), &m, sizeof (Mesures));
        std::atomic_thread_fence (std::memory_order_release);
        c.seq.store ((n | 1u) + 1u, std::memory_order_release);
        c.vuMs.store (maintenantMs, std::memory_order_release);
        return true;
    }

    void quitter (uint64_t instance) noexcept
    {
        instance &= 0xffffffffffffull;
        if (const int i = trouver (instance); i >= 0)
        {
            uint64_t attendu = instance;
            seg->cases[(size_t) i].instance.compare_exchange_strong (attendu, 0, std::memory_order_acq_rel);
        }
    }

    /** Cosmogony : les musiciens entendus depuis moins de vieMs, dans l'ordre des cases. Rend leur nombre. */
    int lister (std::array<VueMusicien, maxMusiciens>& vues, uint64_t maintenantMs, uint64_t vieMs = 2000) const noexcept
    {
        int n = 0;
        for (const auto& c : seg->cases)
        {
            const uint64_t inst = c.instance.load (std::memory_order_acquire);
            const uint64_t vu = c.vuMs.load (std::memory_order_acquire);
            if (inst == 0 || maintenantMs > vu + vieMs)
                continue;
            auto& v = vues[(size_t) n];
            bool ok = false;
            for (int essai = 0; essai < 8 && ! ok; ++essai)
            {
                const uint32_t a = c.seq.load (std::memory_order_acquire);
                if (a & 1u)
                    continue;
                std::memcpy (v.nom, c.nom, sizeof (v.nom));
                std::memcpy (static_cast<void*> (&v.m), &c.m, sizeof (Mesures));
                std::atomic_thread_fence (std::memory_order_acquire);
                ok = c.seq.load (std::memory_order_relaxed) == a;
            }
            if (! ok)
                continue;
            v.nom[v2::tailleNom - 1] = 0;
            v.instance = inst;
            v.vuMs = vu;
            ++n;
        }
        return n;
    }

    bool partage() const noexcept { return partage_; }
    static constexpr const char* nomSegment = "DrozBosonEcoute1";

private:
    int trouver (uint64_t instance) const noexcept
    {
        for (int k = 0; k < maxMusiciens; ++k)
            if (seg->cases[(size_t) k].instance.load (std::memory_order_acquire) == instance)
                return k;
        return -1;
    }

    Segment local {};
    Segment* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};

/** Tonalite la plus probable d'un chroma (profils de Krumhansl, majeur et mineur naturel) : tonique 0-11, mineur ou non,
    et l'ecart avec la deuxieme (0..1, plus c'est grand plus c'est sur). Pour les propositions de Cosmogony. */
struct Tonalite { int tonique = 0; bool mineur = false; float score = 0.0f, avance = 0.0f; };

inline Tonalite tonaliteDe (const std::array<float, 12>& c) noexcept
{
    static const float maj[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
    static const float min[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
    const auto correl = [&c] (const float* prof, int t) {
        float mc = 0, mp = 0;
        for (int i = 0; i < 12; ++i) { mc += c[(size_t) i]; mp += prof[i]; }
        mc /= 12.0f; mp /= 12.0f;
        float num = 0, dc = 0, dp = 0;
        for (int i = 0; i < 12; ++i)
        {
            const float a = c[(size_t) ((i + t) % 12)] - mc, b = prof[i] - mp;
            num += a * b; dc += a * a; dp += b * b;
        }
        return (dc <= 1.0e-9f || dp <= 0.0f) ? 0.0f : num / std::sqrt (dc * dp);
    };
    Tonalite best, second;
    best.score = second.score = -2.0f;
    for (int t = 0; t < 12; ++t)
        for (int m = 0; m < 2; ++m)
        {
            const float s = correl (m ? min : maj, t);
            if (s > best.score) { second = best; best = { t, m == 1, s, 0.0f }; }
            else if (s > second.score) second = { t, m == 1, s, 0.0f };
        }
    best.avance = best.score - second.score;
    return best;
}
} // namespace droz::boson::ecoute
