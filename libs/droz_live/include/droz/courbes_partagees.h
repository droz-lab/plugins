// Courbes partagees (26/12, Zomban) : un Orbiter et le Biocycles de la meme piste (voir liens.h) ont les memes courbes.
// Le second ouvert reprend les courbes du premier ; ensuite, une courbe changee d'un cote est reprise de l'autre.
// Zone partagee "DrozBosonCourbes1", a part des autres (dont la forme est figee par les plugins publies). Un ensemble par
// Orbiter (meme cle que sa case de liens.h : l'instance de l'Orbiter).
// Tout se fait hors fil audio (minuteur de l'interface ou atelier) : un petit verrou par ensemble, pris sans attendre
// (essayer, sinon on reessaie au tour suivant) et repris s'il est tenu depuis plus d'une seconde (plugin plante).
// Le format est neutre : chaque plugin traduit ses reglages (Orbiter : base + dose ; Biocycles : minimum + maximum).
#pragma once

#include <droz/courbes/courbe.h>
#include <droz/jeu.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace droz::boson
{
constexpr int maxEnsemblesCourbes = 32;
constexpr int courbesPartagees = 8;
constexpr int tailleNomCourbe = 32;

struct PointPartage
{
    float x = 0.0f, y = 0.0f, tension = 0.0f;
    uint32_t type = 0; // droz::courbes::Segment
};

/** Une courbe, dans le format commun. */
struct CourbePartagee
{
    int32_t cc = 20;             // 0-127
    int32_t famille = 0;         // droz::courbes : famille d'ou vient la courbe
    int32_t membre = 0;          // et son membre (forme) ; -1 : dessinee a la main
    float longueurNoires = 16.0f;
    float bas = 0.0f, haut = 1.0f; // la plage parcourue, 0-1 (CC = 127 * (bas + (haut - bas) * y))
    int32_t muette = 0;
    int32_t nbPoints = 0;
    std::array<PointPartage, droz::courbes::maxPoints> pts {};
    char nom[tailleNomCourbe] {}; // le parametre que pilote ce CC (vide : inconnu, l'autre garde le sien)
};

/** Les courbes d'une piste. */
struct JeuCourbes
{
    int32_t nb = 0; // courbes ouvertes (1 a 8)
    std::array<CourbePartagee, courbesPartagees> c {};
};
static_assert (std::is_trivially_copyable_v<JeuCourbes>);

namespace detailCourbes
{
inline void versPartage (const droz::courbes::Courbe& src, CourbePartagee& dst) noexcept
{
    dst.nbPoints = std::min (src.taille(), droz::courbes::maxPoints);
    for (int i = 0; i < dst.nbPoints; ++i)
    {
        const auto& p = src.point (i);
        dst.pts[(size_t) i] = { p.x, p.y, p.tension, (uint32_t) p.type };
    }
}
} // namespace detailCourbes

/** Copie les points d'une courbe du moteur dans le format commun, et inversement. */
inline void ecrirePoints (const droz::courbes::Courbe& src, CourbePartagee& dst) noexcept { detailCourbes::versPartage (src, dst); }
inline void lirePoints (const CourbePartagee& src, droz::courbes::Courbe& dst) noexcept
{
    dst.vider();
    for (int i = 0; i < std::min ((int) src.nbPoints, droz::courbes::maxPoints); ++i)
    {
        const auto& p = src.pts[(size_t) i];
        dst.ajouter (p.x, p.y, p.tension, (droz::courbes::Segment) std::min (p.type, 2u));
    }
    dst.trier();
}

/** Empreinte d'un jeu de courbes (pour savoir si on l'a change depuis la derniere synchro). */
inline uint64_t empreinte (const JeuCourbes& j) noexcept
{
    uint64_t h = 1469598103934665603ull;
    const auto mixer = [&h] (const void* p, size_t n) {
        const auto* b = static_cast<const unsigned char*> (p);
        for (size_t i = 0; i < n; ++i) { h ^= b[i]; h *= 1099511628211ull; }
    };
    mixer (&j.nb, sizeof (j.nb));
    for (int k = 0; k < std::clamp ((int) j.nb, 0, courbesPartagees); ++k)
    {
        const auto& c = j.c[(size_t) k];
        mixer (&c, offsetof (CourbePartagee, pts));
        mixer (c.pts.data(), sizeof (PointPartage) * (size_t) std::clamp ((int) c.nbPoints, 0, droz::courbes::maxPoints));
        mixer (c.nom, sizeof (c.nom));
    }
    return h;
}

struct EnsembleCourbes
{
    std::atomic<uint64_t> meneur { 0 };          // instance de l'Orbiter (48 bits) ; 0 = libre
    std::atomic<uint64_t> verrou { 0 };          // 0 = libre, sinon l'heure (ms) de la prise
    std::atomic<uint32_t> version { 0 };         // +1 a chaque publication ; 0 = rien de publie
    std::atomic<uint64_t> auteur { 0 };          // instance qui a publie la version
    std::atomic<uint64_t> ouvertureMeneur { 0 }; // heure d'ouverture de l'Orbiter (ms)
    std::atomic<uint64_t> ouvertureSuiveur { 0 };// heure d'ouverture du Biocycles qui le suit (ms)
    JeuCourbes jeu {};
};

struct SegmentCourbes
{
    std::atomic<uint32_t> magique { 0 };
    std::array<EnsembleCourbes, maxEnsemblesCourbes> ensembles {};
};

class CourbesPartagees
{
public:
    CourbesPartagees() noexcept
    {
        void* p = ouvrirPartage (nomSegment, sizeof (SegmentCourbes), poignee);
        if (p != nullptr) { seg = static_cast<SegmentCourbes*> (p); partage_ = true; }
        else seg = &local;
    }
    ~CourbesPartagees() { if (partage_) fermerPartage (seg, sizeof (SegmentCourbes), poignee); }
    CourbesPartagees (const CourbesPartagees&) = delete;
    CourbesPartagees& operator= (const CourbesPartagees&) = delete;

    /** L'ensemble d'un Orbiter (le cree si besoin et si `creer`). Une case reprise est remise a zero. */
    EnsembleCourbes* ensemble (uint64_t meneur, bool creer, uint64_t maintenantMs) noexcept
    {
        meneur &= 0xffffffffffffull;
        if (meneur == 0)
            return nullptr;
        for (auto& e : seg->ensembles)
            if (e.meneur.load (std::memory_order_acquire) == meneur)
                return &e;
        if (! creer)
            return nullptr;
        // une case libre (ou celle d'un Orbiter qui ne s'en sert plus : rendue par quitter). Reservee d'abord, remise a
        // zero, puis donnee au meneur : personne ne lit l'ancien contenu sous le nouveau nom
        for (auto& e : seg->ensembles)
        {
            uint64_t a = 0;
            if (e.meneur.compare_exchange_strong (a, reserve, std::memory_order_acq_rel))
            {
                e.version.store (0);
                e.auteur.store (0);
                e.ouvertureMeneur.store (0);
                e.ouvertureSuiveur.store (0);
                e.verrou.store (0);
                (void) maintenantMs;
                e.meneur.store (meneur, std::memory_order_release);
                return &e;
            }
        }
        return nullptr;
    }

    void quitter (uint64_t meneur) noexcept
    {
        meneur &= 0xffffffffffffull;
        for (auto& e : seg->ensembles)
        {
            uint64_t a = meneur;
            if (meneur != 0 && e.meneur.compare_exchange_strong (a, 0, std::memory_order_acq_rel))
                return;
        }
    }

    /** Le suiveur est parti : plus rien de publie (le prochain lien repart de « le premier ouvert gagne »). Le meneur
        l'appelle. false : verrou pris (reessayer plus tard). */
    static bool effacer (EnsembleCourbes& e, uint64_t maintenantMs) noexcept
    {
        if (! prendre (e, maintenantMs))
            return false;
        e.auteur.store (0, std::memory_order_relaxed);
        e.version.store (0, std::memory_order_relaxed);
        e.ouvertureSuiveur.store (0, std::memory_order_relaxed);
        e.verrou.store (0, std::memory_order_release);
        return true;
    }

    /** Publie un jeu de courbes. false : verrou pris (reessayer plus tard). Rend la nouvelle version. */
    static bool publier (EnsembleCourbes& e, const JeuCourbes& j, uint64_t auteur, uint64_t maintenantMs, uint32_t& version) noexcept
    {
        if (! prendre (e, maintenantMs))
            return false;
        std::memcpy (&e.jeu, &j, sizeof (JeuCourbes));
        e.auteur.store (auteur & 0xffffffffffffull, std::memory_order_relaxed);
        version = e.version.load (std::memory_order_relaxed) + 1;
        if (version == 0)
            version = 1;
        e.version.store (version, std::memory_order_release);
        e.verrou.store (0, std::memory_order_release);
        return true;
    }

    /** Lit le jeu publie. false : verrou pris ou rien de publie. */
    static bool lire (EnsembleCourbes& e, JeuCourbes& j, uint32_t& version, uint64_t& auteur, uint64_t maintenantMs) noexcept
    {
        if (e.version.load (std::memory_order_acquire) == 0 || ! prendre (e, maintenantMs))
            return false;
        std::memcpy (&j, &e.jeu, sizeof (JeuCourbes));
        version = e.version.load (std::memory_order_relaxed);
        auteur = e.auteur.load (std::memory_order_relaxed);
        e.verrou.store (0, std::memory_order_release);
        return version != 0;
    }

    bool partage() const noexcept { return partage_; }
    static constexpr const char* nomSegment = "DrozBosonCourbes1";

private:
    static bool prendre (EnsembleCourbes& e, uint64_t maintenantMs) noexcept
    {
        const uint64_t marque = maintenantMs == 0 ? 1 : maintenantMs;
        uint64_t a = e.verrou.load (std::memory_order_relaxed);
        if (a != 0 && maintenantMs >= a && maintenantMs < a + 1000) // tenu depuis moins d'une seconde (horloge repassee a 0 : repris)
            return false;
        return e.verrou.compare_exchange_strong (a, marque, std::memory_order_acquire);
    }

    static constexpr uint64_t reserve = ~0ull; // jamais une instance (48 bits)
    SegmentCourbes local {};
    SegmentCourbes* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};

/** La regle de synchro, la meme des deux cotes. Un objet par plugin ; appeler pas() regulierement (minuteur) quand le
    lien est vivant, oublier() quand il tombe. `remplir` decrit les courbes du plugin ; `appliquer` les remplace. */
class SynchroCourbes
{
public:
    enum class Cote { orbiter, biocycles };
    SynchroCourbes (Cote c, uint64_t instance, uint64_t ouvertureMs) noexcept
        : cote (c), moi (instance & 0xffffffffffffull), ouverture (ouvertureMs == 0 ? 1 : ouvertureMs) {}

    /** Ce qui s'est passe a ce tour. */
    enum class Fait { rien, attente, publie, repris };

    template <typename Remplir, typename Appliquer>
    Fait pas (EnsembleCourbes& e, uint64_t maintenantMs, Remplir&& remplir, Appliquer&& appliquer) noexcept
    {
        (cote == Cote::orbiter ? e.ouvertureMeneur : e.ouvertureSuiveur).store (ouverture, std::memory_order_relaxed);
        const uint64_t autre = (cote == Cote::orbiter ? e.ouvertureSuiveur : e.ouvertureMeneur).load (std::memory_order_relaxed);
        const uint32_t publiee = e.version.load (std::memory_order_acquire);
        remplir (local);
        const uint64_t h = empreinte (local);
        if (publiee == 0)
        {
            // rien de publie : le premier ouvert publie, le second attend. Ouverts a moins de 5 s d'ecart (un projet
            // recharge) : Biocycles publie, ses courbes dessinees ou evoluees sont gardees dans son projet
            if (autre == 0)
                return Fait::attente;
            const uint64_t ecart = ouverture > autre ? ouverture - autre : autre - ouverture;
            const bool jePublie = ecart < 5000 ? cote == Cote::biocycles : ouverture < autre;
            if (! jePublie)
                return Fait::attente;
            return publierLocal (e, h, maintenantMs);
        }
        if (publiee != vue)
        {
            uint32_t v = 0;
            uint64_t auteur = 0;
            if (! CourbesPartagees::lire (e, recu, v, auteur, maintenantMs))
                return Fait::attente;
            vue = v;
            if (auteur != moi)
            {
                appliquer (recu);
                remplir (local);
                empreinteVue = empreinte (local); // apres traduction : pas de renvoi en ping-pong
                return Fait::repris;
            }
            // notre propre publication, deja vue
        }
        if (h != empreinteVue)
            return publierLocal (e, h, maintenantMs);
        return Fait::rien;
    }

    /** Le lien est tombe : la prochaine fois, on repart de la regle « le premier ouvert gagne ». */
    void oublier() noexcept { vue = 0; empreinteVue = 0; }
    uint64_t ouvertureMs() const noexcept { return ouverture; }

private:
    Fait publierLocal (EnsembleCourbes& e, uint64_t h, uint64_t maintenantMs) noexcept
    {
        uint32_t v = 0;
        if (! CourbesPartagees::publier (e, local, moi, maintenantMs, v))
            return Fait::attente;
        vue = v;
        empreinteVue = h;
        return Fait::publie;
    }

    Cote cote;
    uint64_t moi, ouverture;
    uint32_t vue = 0;
    uint64_t empreinteVue = 0;
    JeuCourbes local {}, recu {};
};
} // namespace droz::boson
