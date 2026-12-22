// Boson, deuxieme zone : les reglages de jeu du live (en-tete de partition et jeu a la main). Cosmogony les publie,
// tous les plugins Droz les lisent. Zone a part du segment Boson : les plugins deja publies (protocole 1) ne voient
// aucun changement. Lecture et ecriture sans verrou ni allocation (seqlock), utilisables dans processBlock.
// L'ouverture (constructeur de LienJeu) fait des appels systeme : jamais dans processBlock.
#pragma once

#include <droz/boson.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <type_traits>

namespace droz::boson
{
constexpr uint32_t versionJeu = 1;
constexpr int nbGammes = 25;
constexpr int nbEffets = 8;
constexpr int nbGrooves = 5;
constexpr uint8_t aucunRang = 255;

/** Une gamme : les 25 modes de Compost (base savoir/modes, de Fx). Les 8 premiers sont les modes de Boson (Etat::mode),
    dans le meme ordre ; les suivants publient dans Etat::mode leur parente a 7 notes, et leur gamme exacte ici. */
struct InfoGamme
{
    const char* id;      // identifiant dans la base de Compost
    const char* nom;     // pour l'interface (UTF-8)
    uint16_t masque;     // bit n : la note n demi-tons au-dessus de la tonique est dans la gamme
    Mode parente;        // le mode de Boson le plus proche (pour un ecouteur qui ne connait que les 8)
    const char* famille; // rubrique du menu
};

namespace detail
{
constexpr uint16_t masque (std::initializer_list<int> notes)
{
    uint16_t m = 0;
    for (int n : notes)
        m = (uint16_t) (m | (1u << n));
    return m;
}
} // namespace detail

inline const std::array<InfoGamme, nbGammes>& gammes() noexcept
{
    using detail::masque;
    static const std::array<InfoGamme, nbGammes> g { {
        { "ionien", "Majeur (ionien)", masque ({ 0, 2, 4, 5, 7, 9, 11 }), Mode::majeur, "Modes diatoniques" },
        { "eolien", "Mineur (éolien)", masque ({ 0, 2, 3, 5, 7, 8, 10 }), Mode::mineur, "Modes diatoniques" },
        { "dorien", "Dorien", masque ({ 0, 2, 3, 5, 7, 9, 10 }), Mode::dorien, "Modes diatoniques" },
        { "phrygien", "Phrygien", masque ({ 0, 1, 3, 5, 7, 8, 10 }), Mode::phrygien, "Modes diatoniques" },
        { "lydien", "Lydien", masque ({ 0, 2, 4, 6, 7, 9, 11 }), Mode::lydien, "Modes diatoniques" },
        { "mixolydien", "Mixolydien", masque ({ 0, 2, 4, 5, 7, 9, 10 }), Mode::mixolydien, "Modes diatoniques" },
        { "locrien", "Locrien", masque ({ 0, 1, 3, 5, 6, 8, 10 }), Mode::locrien, "Modes diatoniques" },
        { "mineur-harmonique", "Mineur harmonique", masque ({ 0, 2, 3, 5, 7, 8, 11 }), Mode::mineurHarmonique, "Mineur harmonique et ses modes" },
        { "locrien-becarre-6", "Locrien bécarre 6", masque ({ 0, 1, 3, 5, 6, 9, 10 }), Mode::locrien, "Mineur harmonique et ses modes" },
        { "ionien-diese-5", "Ionien dièse 5", masque ({ 0, 2, 4, 5, 8, 9, 11 }), Mode::majeur, "Mineur harmonique et ses modes" },
        { "dorien-diese-4", "Dorien dièse 4", masque ({ 0, 2, 3, 6, 7, 9, 10 }), Mode::dorien, "Mineur harmonique et ses modes" },
        { "phrygien-dominant", "Phrygien dominant", masque ({ 0, 1, 4, 5, 7, 8, 10 }), Mode::phrygien, "Mineur harmonique et ses modes" },
        { "lydien-diese-2", "Lydien dièse 2", masque ({ 0, 3, 4, 6, 7, 9, 11 }), Mode::lydien, "Mineur harmonique et ses modes" },
        { "superlocrien-double-bemol-7", "Superlocrien double bémol 7", masque ({ 0, 1, 3, 4, 6, 8, 9 }), Mode::locrien, "Mineur harmonique et ses modes" },
        { "mineur-melodique", "Mineur mélodique", masque ({ 0, 2, 3, 5, 7, 9, 11 }), Mode::dorien, "Mineur mélodique et ses modes" },
        { "dorien-bemol-2", "Dorien bémol 2", masque ({ 0, 1, 3, 5, 7, 9, 10 }), Mode::dorien, "Mineur mélodique et ses modes" },
        { "lydien-augmente", "Lydien augmenté", masque ({ 0, 2, 4, 6, 8, 9, 11 }), Mode::lydien, "Mineur mélodique et ses modes" },
        { "lydien-dominant", "Lydien dominant", masque ({ 0, 2, 4, 6, 7, 9, 10 }), Mode::lydien, "Mineur mélodique et ses modes" },
        { "mixolydien-bemol-6", "Mixolydien bémol 6", masque ({ 0, 2, 4, 5, 7, 8, 10 }), Mode::mixolydien, "Mineur mélodique et ses modes" },
        { "locrien-becarre-2", "Locrien bécarre 2", masque ({ 0, 2, 3, 5, 6, 8, 10 }), Mode::locrien, "Mineur mélodique et ses modes" },
        { "altere", "Altéré", masque ({ 0, 1, 3, 4, 6, 8, 10 }), Mode::locrien, "Mineur mélodique et ses modes" },
        { "pentatonique-majeure", "Pentatonique majeure", masque ({ 0, 2, 4, 7, 9 }), Mode::majeur, "Pentatoniques" },
        { "pentatonique-mineure", "Pentatonique mineure", masque ({ 0, 3, 5, 7, 10 }), Mode::mineur, "Pentatoniques" },
        { "union-pentatonique", "Union pentatonique (rock)", masque ({ 0, 2, 3, 4, 5, 7, 9, 10 }), Mode::dorien, "Pentatoniques" },
        { "fx-mineur-plus", "Fx mineur+", masque ({ 0, 2, 3, 5, 7, 8, 10, 11 }), Mode::mineur, "Fx" },
    } };
    return g;
}

inline const InfoGamme& gamme (int rang) noexcept
{
    return gammes()[(size_t) (rang < 0 || rang >= nbGammes ? 1 : rang)];
}

/** Un groove : decalage de chaque double-croche de la mesure (en fraction de double-croche, + = en retard) et
    force relative. Le swing (Jeu::swing) s'ajoute par-dessus sur les double-croches impaires. */
struct Groove
{
    const char* nom;
    std::array<float, 16> decalage;
    std::array<float, 16> force;
};

inline const std::array<Groove, nbGrooves>& grooves() noexcept
{
    static const std::array<Groove, nbGrooves> g { {
        { "Droit", {}, { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 } },
        { "Shuffle", { 0, .33f, 0, .33f, 0, .33f, 0, .33f, 0, .33f, 0, .33f, 0, .33f, 0, .33f },
                     { 1, .75f, .9f, .75f, 1, .75f, .9f, .75f, 1, .75f, .9f, .75f, 1, .75f, .9f, .75f } },
        { "Dilla", { 0, .22f, -.05f, .18f, .03f, .25f, -.04f, .2f, 0, .22f, -.06f, .17f, .04f, .26f, -.03f, .21f },
                   { 1, .7f, .85f, .72f, .95f, .68f, .86f, .74f, 1, .7f, .84f, .71f, .96f, .69f, .85f, .73f } },
        { "En avant", { 0, -.06f, -.04f, -.08f, 0, -.06f, -.04f, -.08f, 0, -.06f, -.04f, -.08f, 0, -.06f, -.04f, -.08f },
                      { 1, .8f, .9f, .8f, 1, .8f, .9f, .8f, 1, .8f, .9f, .8f, 1, .8f, .9f, .8f } },
        { "En arrière", { 0, .08f, .05f, .1f, .06f, .08f, .05f, .1f, 0, .08f, .05f, .1f, .06f, .08f, .05f, .1f },
                        { 1, .78f, .88f, .78f, 1, .78f, .88f, .78f, 1, .78f, .88f, .78f, 1, .78f, .88f, .78f } },
    } };
    return g;
}

/** Les reglages de jeu publies par Cosmogony. Taille fixe, copiable telle quelle. */
struct Jeu
{
    uint32_t version = versionJeu;
    uint32_t numero = 0;          // 0 = rien de publie
    // Jeu a la main : valeurs globales (0 a 1) et par bus (un bus non verrouille suit la globale)
    float densite = 0.5f;
    float complexite = 0.5f;
    float symetrie = 0.5f;
    std::array<float, nbBus> densiteBus { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };
    std::array<float, nbBus> complexiteBus { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };
    std::array<float, nbBus> symetrieBus { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };
    uint8_t effets = 0;           // bit n : effet n active a la main
    uint8_t busEntre = aucunRang; // bus vise par le mode Entrer (0-7), aucunRang = tout le live
    uint8_t verrousBus = 0;       // bit n : bus n verrouille (ne suit plus les valeurs globales)
    // En-tete de partition
    uint8_t gamme = 1;            // rang dans gammes()
    uint16_t masqueGamme = 0;     // copie de gammes()[gamme].masque
    uint8_t groove = 0;           // rang dans grooves()
    uint8_t styleDS = aucunRang;  // rang dans les styles du Drum Sequencer ; aucunRang = chacun garde le sien
    float swing = 0.0f;           // 0 droit a 1 (double-croche impaire retardee d'un tiers)
    float humain = 0.0f;          // 0 a 1 : ecart de temps et de force (graine fixe : rendu deterministe)
    uint8_t styleCompost = aucunRang;
    uint8_t styleGeneral1 = 0;    // style du live pour tous les generateurs : rang dans les styles du DS + 1 ; 0 = aucun
    uint16_t reserve1 = 0;
    // Tempo demande a l'hote (le script Bitwig l'applique) : 0 = aucune demande
    float tempoCible = 0.0f;
    float rampeMesures = 0.0f;    // 0 = d'un coup a la mesure, sinon sur N mesures
    // Arc de Cosmogony (12/12) : deja applique aux valeurs publiees (energie, densite...) ; ici pour l'afficher et
    // pour qu'un ecouteur coupe son propre arc tant que celui de Cosmogony tourne. 0 mesure = pas d'arc.
    float arcMesures = 0.0f;
    float arcPhase = 0.0f;        // 0 a 1 : ou on en est dans l'arc
    float arcValeur = 0.0f;       // -1 a 1 : le deplacement en cours (x profondeur)
    float looperRec = 0.0f;       // 1 : le looper de Cosmogony enregistre les gestes (voir mappage.h)
    // 22/12 : « Preparer la suite » de Cosmogony. 0 = rien, 1 = on prepare (ce qu'on touche est note et ne joue pas
    // encore : voir mappeur.h), 2 = prepare, en attente du moment ou tout bascule.
    float preparer = 0.0f;
    std::array<float, 3> reserve {};
};
static_assert (std::is_trivially_copyable_v<Jeu>);

/** La zone en memoire partagee. */
struct SegmentJeu
{
    std::atomic<uint32_t> magique { 0 };
    std::atomic<uint32_t> seq { 0 }; // impair = ecriture en cours
    Jeu jeu {};
};

/** Ouvre (ou cree) une zone partagee nommee de `taille` octets mise a zero au premier appel. nullptr si le systeme
    refuse. `poignee` sert a la fermer. Appels systeme : jamais dans processBlock. */
void* ouvrirPartage (const char* nom, std::size_t taille, void*& poignee) noexcept;
void fermerPartage (void* zone, std::size_t taille, void* poignee) noexcept;

/** Acces a la zone de jeu. Un seul ecrivain (Cosmogony), plusieurs lecteurs. */
class LienJeu
{
public:
    LienJeu() noexcept
    {
        void* p = ouvrirPartage (nomSegmentJeu, sizeof (SegmentJeu), poignee);
        if (p != nullptr)
        {
            seg = static_cast<SegmentJeu*> (p);
            partage_ = true;
        }
        else
            seg = &local;
    }
    ~LienJeu()
    {
        if (partage_)
            fermerPartage (seg, sizeof (SegmentJeu), poignee);
    }
    LienJeu (const LienJeu&) = delete;
    LienJeu& operator= (const LienJeu&) = delete;

    bool partage() const noexcept { return partage_; }

    void publier (Jeu j) noexcept
    {
        auto& s = *seg;
        const uint32_t n = s.seq.load (std::memory_order_relaxed);
        s.seq.store (n + 1, std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_release);
        j.numero = n / 2 + 1;
        j.version = versionJeu;
        j.masqueGamme = gamme (j.gamme).masque;
        std::memcpy (static_cast<void*> (&s.jeu), &j, sizeof (Jeu));
        std::atomic_thread_fence (std::memory_order_release);
        s.seq.store (n + 2, std::memory_order_release);
    }

    /** Faux si rien n'est publie ou si une ecriture etait en cours : garder l'ancienne copie. A croiser avec
        Lien::meneurVivant (un Cosmogony ferme laisse sa derniere publication). */
    bool lire (Jeu& sortie) const noexcept
    {
        const auto& s = *seg;
        for (int essai = 0; essai < 4; ++essai)
        {
            const uint32_t a = s.seq.load (std::memory_order_acquire);
            if (a & 1u)
                continue;
            Jeu copie;
            std::memcpy (&copie, static_cast<const void*> (&s.jeu), sizeof (Jeu));
            std::atomic_thread_fence (std::memory_order_acquire);
            if (s.seq.load (std::memory_order_relaxed) != a)
                continue;
            if (copie.numero == 0 || copie.version != versionJeu)
                return false;
            sortie = copie;
            return true;
        }
        return false;
    }

    static constexpr const char* nomSegmentJeu = "DrozBosonJeu1";

private:
    SegmentJeu local {};
    SegmentJeu* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};

/** Style du live (-1 = aucun) : rang dans les styles du Drum Sequencer, que chaque generateur traduit dans les siens. */
inline int styleGeneral (const Jeu& j) noexcept { return (int) j.styleGeneral1 - 1; }

/** Valeur effective d'un reglage pour un bus : la sienne s'il est verrouille, sinon la globale. */
inline float pourBus (const Jeu& j, const std::array<float, nbBus>& parBus, float global, int bus) noexcept
{
    if (bus < 0 || bus >= nbBus)
        return global;
    return (j.verrousBus >> bus) & 1u ? parBus[(size_t) bus] : global;
}
} // namespace droz::boson
