// Boson : l'etat commun du live et les evenements partages entre plugins Droz (Cosmogony, Drum Sequencer,
// Biocycles, Compost...). Memoire partagee nommee : marche entre plugins differents, dans le meme processus ou non
// (Bitwig, quel que soit son mode d'hebergement). Lecture et ecriture sans verrou ni allocation : utilisables dans
// processBlock. L'ouverture (constructeur de Lien) fait des appels systeme : jamais dans processBlock.
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace droz::boson
{
constexpr uint32_t versionProtocole = 1;
constexpr int nbBus = 8;
constexpr int maxPas = 32;
constexpr int tailleNom = 32;

/** Type d'une partie (nom de l'univers : Era). Le nom libre est a cote. */
enum class TypePartie : uint8_t { libre = 0, intro, couplet, montee, drop, respiration, pont, outro };

/** Quand un ordre arme tombe. */
enum class Quantif : uint8_t { immediat = 0, temps, mesure, finGrille, cycle };

/** Ou en est le drop (montee = Inflation, respiration = Void, impact = Nova). */
enum class PhaseDrop : uint8_t { aucun = 0, montee, respiration, impact };

enum class Mode : uint8_t { majeur = 0, mineur, dorien, phrygien, lydien, mixolydien, locrien, mineurHarmonique };

/** Un pas de grille, en degres : reste juste quand la tonalite change. */
struct Accord
{
    int8_t degre = 1;        // 1 a 7 ; 0 = pas vide
    int8_t alteration = 0;   // -1 bemol, +1 diese (bVI, #iv...)
    uint8_t qualite = 0;     // 0 selon la gamme, 1 majeur, 2 mineur, 3 diminue, 4 augmente, 5 sus2, 6 sus4
    uint8_t ajouts = 0;      // bits : 1 septieme, 2 neuvieme, 4 onzieme, 8 treizieme
    uint16_t duree = 16;     // en double-croches (16 = une mesure de 4/4)
    uint8_t tenu = 0;        // 1 : prolonge l'accord precedent sans le rejouer
    int8_t octave = 0;       // 25/12 (ex-reserve) : -2 a +2 ; 0 = la fondamentale de 0 a 11 demi-tons AU-DESSUS de la tonique,
                             // -1 = l'octave en dessous (le V sous la tonique), +1 = au-dessus. Voir demiTonsDepuisTonique.
};

/** Ou tombe la fondamentale d'un accord, en demi-tons depuis la tonique (transposition comprise a part) : `degreDemiTons`
    = le degre dans la gamme (0 a 11), plus l'alteration, plus l'octave choisie. Un I a l'octave 0 vaut 0 ; un V vaut 7, ou
    -5 a l'octave -1. Le meme repere pour tous les generateurs : le registre ne change plus avec la tonalite. */
inline int demiTonsDepuisTonique (const Accord& a, int degreDemiTons) noexcept
{
    const int o = a.octave < -2 ? -2 : (a.octave > 2 ? 2 : a.octave);
    return degreDemiTons + a.alteration + 12 * o;
}

/** Ce que Cosmogony publie. Taille fixe, copiable telle quelle. */
struct Etat
{
    uint32_t version = versionProtocole;
    uint32_t numero = 0;                 // 0 = rien de publie ; augmente a chaque publication
    int8_t tonique = 9;                  // 0 = do ... 11 = si
    Mode mode = Mode::mineur;
    int8_t transposition = 0;            // -12 a +12 demi-tons, en plus de la tonique
    uint8_t lecture = 0;                 // 1 si le transport de l'hote joue
    float energie = 0.5f;                // 0 a 1
    std::array<float, nbBus> energieBus { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };
    TypePartie partie = TypePartie::libre;
    uint8_t nbPas = 0;                   // grille active : 0 = aucune
    uint8_t pasCourant = 0;
    uint8_t quantif = 0;      // 24/12 : quand tombent les changements (droz::gestes::Quand) ; 0 = pas dit (lire Mesure)
    char nomPartie[tailleNom] {};
    std::array<Accord, maxPas> grille {};
    PhaseDrop drop = PhaseDrop::aucun;
    uint8_t monteeMesures = 4;           // 1 a 32
    uint8_t respiration = 2;             // 0 aucune, 1 croche, 2 temps, 3 deux temps, 4 mesure
    uint8_t intensite = 3;               // 1 a 5
    int16_t snapshotArme = -1;
    int16_t snapshotCourant = -1;
    double mesureImpact = 0.0;           // en noires depuis le debut du morceau
    double positionNoires = 0.0;         // position de l'hote au moment de la publication
    double tempo = 120.0;
};
static_assert (std::is_trivially_copyable_v<Etat>);

/** Qui parle. */
enum class Source : uint8_t { inconnue = 0, cosmogony, drumSequencer, biocycles, compost, touchosc, orbiter, oreille, drumMachine, riff };

/** Ce qui arrive a une date precise (une frappe de kick pour la basse, un fill pour les transitions...). */
/** geste : un reglage touche a la main dans un plugin Droz (pour le looper de Cosmogony, voir mappage.h). */
enum class TypeEvenement : uint8_t { aucun = 0, frappe, fill, impact, commande, presence, geste, note, modulation, annonce, lien };

struct Evenement
{
    TypeEvenement type = TypeEvenement::aucun;
    Source source = Source::inconnue;
    uint8_t note = 0;          // frappe : 36 kick, 38 snare... ; commande : son numero
    uint8_t valeur = 0;        // force 0-127, type de fill...
    float extra = 0.0f;
    double positionNoires = 0.0;
};
static_assert (std::is_trivially_copyable_v<Evenement>);

/** Presence (« Qui ecoute ») : chaque plugin Droz qui ecoute l'envoie environ chaque seconde, depuis processBlock.
    note = version majeure, valeur = mineure, extra = correctif, positionNoires = identifiant de l'instance. */
inline Evenement presence (Source source, uint64_t instance, int versionCode) noexcept
{
    Evenement e;
    e.type = TypeEvenement::presence;
    e.source = source;
    e.note = (uint8_t) ((versionCode >> 16) & 0xff);
    e.valeur = (uint8_t) ((versionCode >> 8) & 0xff);
    e.extra = (float) (versionCode & 0xff);
    e.positionNoires = (double) (instance & 0xffffffffffffull); // exact en double (48 bits)
    return e;
}

/** Note jouee par un generateur (Orbiter...) : Cosmogony la montre dans sa grille vivante (18/12). Type a part de
    « frappe » : un ancien plugin qui ecoute les frappes du Drum Sequencer (kick = 36) ne la prend pas pour un kick.
    note = hauteur MIDI, valeur = velocite (0 = relachee), extra = les 24 bits bas de l'instance (exact en float),
    positionNoires = ou elle tombe, en noires de l'hote. Depuis processBlock : rien d'alloue. */
inline Evenement noteJouee (Source source, uint64_t instance, int note, int velocite, double positionNoires) noexcept
{
    Evenement e;
    e.type = TypeEvenement::note;
    e.source = source;
    e.note = (uint8_t) (note < 0 ? 0 : (note > 127 ? 127 : note));
    e.valeur = (uint8_t) (velocite < 0 ? 0 : (velocite > 127 ? 127 : velocite));
    e.extra = (float) (instance & 0xffffffull);
    e.positionNoires = positionNoires;
    return e;
}
/** Modulation d'un coup (Drum Sequencer, 18/12) : pitch, decay ou Haas qui varient dans les fills, envoyes en Boson
    pour qu'un autre plugin (synthe, drum rack pilote) les applique. note = note MIDI de la piste, valeur = parametre,
    extra = valeur (pitch en demi-tons -12..12, decay 0..1, Haas en ms -20..20), positionNoires = date du coup. */
enum class ParametreModulation : uint8_t { pitch = 0, decay = 1, haas = 2 };
inline Evenement modulation (Source source, int note, ParametreModulation p, float valeur, double positionNoires) noexcept
{
    Evenement e;
    e.type = TypeEvenement::modulation;
    e.source = source;
    e.note = (uint8_t) (note < 0 ? 0 : (note > 127 ? 127 : note));
    e.valeur = (uint8_t) p;
    e.extra = valeur;
    e.positionNoires = positionNoires;
    return e;
}

/** Un coup de fond a venir (Drum Sequencer, 26/12), pour que la Drum Machine fasse partir sa presnare devant.
    Jamais pour un fill, un roll, un drop, une note fantome ou un coup incertain (chance, condition).
    - Quand : une fois par coup, au moins `avanceAnnonce` noires avant, comptees depuis la fin du bloc. Trop tard
      (depart, saut, retour de boucle) : l'envoyer quand meme, dans le premier bloc, pour les coups deja proches.
    - note = note MIDI de la piste ; valeur = force 1-127, plus 128 si c'est le dernier coup de fond de cette piste dans
      la phrase (ou avant son fill). Force 0 : le coup annonce a cette note et cette date ne viendra plus.
    - extra = place libre avant le coup, en noires : le temps depuis le coup precedent de cette note, quel qu'il soit
      (ghost, fill...). positionNoires = date du coup, en noires de l'hote, jamais ramenee au debut d'une boucle. */
constexpr double avanceAnnonce = 1.25;
inline Evenement annonce (Source source, int note, int velocite, bool finDePhrase, float placeLibre, double positionNoires) noexcept
{
    const int force = velocite < 0 ? 0 : (velocite > 127 ? 127 : velocite);
    Evenement e;
    e.type = TypeEvenement::annonce;
    e.source = source;
    e.note = (uint8_t) (note < 0 ? 0 : (note > 127 ? 127 : note));
    e.valeur = (uint8_t) (force > 0 && finDePhrase ? force | 128 : force);
    e.extra = placeLibre;
    e.positionNoires = positionNoires;
    return e;
}
inline int forceAnnonce (const Evenement& e) noexcept { return e.valeur & 127; }
inline bool finAnnonce (const Evenement& e) noexcept { return (e.valeur & 128) != 0; }

/** L'instance d'une note (24 bits bas) : la comparer a (instance de presence & 0xffffff). */
inline uint32_t instanceNote (const Evenement& e) noexcept { return (uint32_t) e.extra; }

/** Lien miroir entre deux plugins (Riff et la Drum Machine, 02/01) : « cette partie joue avec celle-la ». Regle d'un cote, il
    se regle aussi de l'autre. Envoye une fois, quand la personne change le lien ; chacun le garde ensuite dans son projet.
    - Les parties ont un vocabulaire commun ; chaque plugin range les siennes dedans. Le nom de la piste se lit dans `Pistes`.
    - Un seul des deux s'adapte, sinon deux « Evite » se vident l'un l'autre. `destAdapte` : celui qui recoit.
    - `numero` avance de un a chaque changement. On prend un lien recu si `plusRecent (recu, le mien)`, et on ne le renvoie pas.
      Meme numero des deux cotes en meme temps : l'instance la plus grande l'emporte.
    - relation ignore : le lien est retire. */
enum class Relation : uint8_t { ignore = 0, suit, evite, unisson, reponse };
enum class Partie : uint8_t { tout = 0, kick, snare, hats, percs, voix1, voix2 };
struct LienMiroir
{
    uint32_t source = 0, dest = 0; // 24 bits bas de l'instance, comme instanceNote
    Partie partSource = Partie::tout, partDest = Partie::tout;
    Relation relation = Relation::ignore;
    bool destAdapte = false;
    uint8_t numero = 0;
};
inline Evenement lienMiroir (Source source, const LienMiroir& l) noexcept
{
    Evenement e;
    e.type = TypeEvenement::lien;
    e.source = source;
    e.note = (uint8_t) l.partSource;
    e.valeur = l.numero;
    e.extra = (float) (l.source & 0xffffffu);
    e.positionNoires = (double) ((uint64_t) (l.dest & 0xffffffu) | (uint64_t) l.partDest << 24 | (uint64_t) l.relation << 32 | (uint64_t) (l.destAdapte ? 1 : 0) << 40);
    return e;
}
/** Faux si l'evenement n'est pas un lien, ou vient d'une version qui parle autrement. */
inline bool lireLien (const Evenement& e, LienMiroir& l) noexcept
{
    if (e.type != TypeEvenement::lien || ! (e.positionNoires >= 0 && e.positionNoires < 9.0e15) || ! (e.extra >= 0 && e.extra < 16777216.0f))
        return false;
    const auto x = (uint64_t) e.positionNoires;
    const auto pd = (uint8_t) (x >> 24 & 0xff), re = (uint8_t) (x >> 32 & 0xff);
    if (e.note > (uint8_t) Partie::voix2 || pd > (uint8_t) Partie::voix2 || re > (uint8_t) Relation::reponse)
        return false;
    l.source = (uint32_t) e.extra;
    l.dest = (uint32_t) (x & 0xffffffu);
    l.partSource = (Partie) e.note;
    l.partDest = (Partie) pd;
    l.relation = (Relation) re;
    l.destAdapte = (x >> 40 & 1) != 0;
    l.numero = e.valeur;
    return true;
}
inline bool plusRecent (uint8_t recu, uint8_t mien) noexcept { return (uint8_t) (recu - mien - 1) < 127; }

/** Commandes de Cosmogony aux autres plugins (evenement `commande`, numero dans `note`). */
enum class Commande : uint8_t { aucune = 0, snapshotArme, snapshotTombe, snapshotGarde };

/** Snapshot arme (les ecouteurs preparent leur memoire) puis tombe (a positionNoires, en noires de l'hote).
    valeur = Galaxy (0-15), extra = case du snapshot (0-15). Un Drum Sequencer rappelle la memoire de la banque de la
    Galaxy, a la meme case ; Biocycles rappelle sa memoire de la meme case (16 par Galaxy).
    snapshotGarde : « garder partout », chaque ecouteur range son etat actuel dans cette case de cette Galaxy. */
inline Evenement commandeSnapshot (Commande c, int galaxie, int snapshot, double positionNoires) noexcept
{
    Evenement e;
    e.type = TypeEvenement::commande;
    e.source = Source::cosmogony;
    e.note = (uint8_t) c;
    e.valeur = (uint8_t) (galaxie < 0 ? 0 : (galaxie > 255 ? 255 : galaxie));
    e.extra = (float) snapshot;
    e.positionNoires = positionNoires;
    return e;
}

/** Ce que Cosmogony sait de qui ecoute : taille fixe, sans allocation. Une instance muette depuis 3 s est oubliee. */
struct Presences
{
    struct Ecouteur
    {
        Source source = Source::inconnue;
        uint64_t instance = 0;
        int majeur = 0, mineur = 0, correctif = 0;
        uint64_t vuMs = 0;
    };
    static constexpr int maxEcouteurs = 32;
    std::array<Ecouteur, maxEcouteurs> liste {};

    void noter (const Evenement& e, uint64_t maintenantMs) noexcept
    {
        if (e.type != TypeEvenement::presence)
            return;
        int libre = -1, vieux = 0;
        for (int i = 0; i < maxEcouteurs; ++i)
        {
            auto& x = liste[(size_t) i];
            if (x.vuMs != 0 && x.source == e.source && x.instance == (uint64_t) e.positionNoires)
            {
                remplir (x, e, maintenantMs);
                return;
            }
            if (x.vuMs == 0 && libre < 0)
                libre = i;
            if (x.vuMs < liste[(size_t) vieux].vuMs)
                vieux = i;
        }
        remplir (liste[(size_t) (libre >= 0 ? libre : vieux)], e, maintenantMs);
    }

    /** Oublie ceux qui se taisent depuis plus de 3 s ; renvoie le nombre de vivants. */
    int nettoyer (uint64_t maintenantMs) noexcept
    {
        int n = 0;
        for (auto& x : liste)
        {
            if (x.vuMs != 0 && maintenantMs > x.vuMs + 3000)
                x = Ecouteur {};
            if (x.vuMs != 0)
                ++n;
        }
        return n;
    }

private:
    static void remplir (Ecouteur& x, const Evenement& e, uint64_t ms) noexcept
    {
        x.source = e.source;
        x.instance = (uint64_t) e.positionNoires;
        x.majeur = e.note;
        x.mineur = e.valeur;
        x.correctif = (int) e.extra;
        x.vuMs = ms;
    }
};

/** Nom affichable d'une source. */
inline const char* nomSource (Source s) noexcept
{
    switch (s)
    {
        case Source::cosmogony: return "Cosmogony";
        case Source::drumSequencer: return "Drum Sequencer";
        case Source::biocycles: return "Biocycles";
        case Source::compost: return "Compost";
        case Source::touchosc: return "TouchOSC";
        case Source::orbiter: return "Orbiter";
        case Source::oreille: return "Oreille";
        case Source::drumMachine: return "Drum Machine";
        case Source::riff: return "Riff";
        case Source::inconnue: break;
    }
    return "Plugin Droz";
}

constexpr int tailleAnneau = 256;

struct Case
{
    std::atomic<uint32_t> seq { 0 }; // indice + 1 une fois ecrite
    Evenement ev {};
};

/** Le bloc en memoire partagee. Ses atomiques 32 bits sont sans verrou sur toutes nos cibles. */
struct Segment
{
    std::atomic<uint32_t> magique { 0 };
    std::atomic<uint32_t> seqEtat { 0 };          // impair = ecriture en cours
    std::atomic<uint64_t> meneur { 0 };           // instance de Cosmogony qui publie
    std::atomic<uint64_t> pouls { 0 };            // dernier signe de vie du meneur, en ms
    Etat etat {};
    std::atomic<uint32_t> tete { 0 };             // prochain indice d'evenement
    std::array<Case, tailleAnneau> anneau {};
};
static_assert (std::atomic<uint32_t>::is_always_lock_free);

/** Acces au segment commun. Ouvrir = constructeur (appels systeme). Tout le reste est temps reel. */
class Lien
{
public:
    Lien();
    ~Lien();
    Lien (const Lien&) = delete;
    Lien& operator= (const Lien&) = delete;

    /** Vrai si le segment est partage entre plugins (sinon : repli local au plugin, qui marche quand meme). */
    bool partage() const noexcept { return partage_; }

    // --- Etat (un seul ecrivain : Cosmogony) ---

    /** Publie l'etat. numero est mis a jour ici. */
    void publier (Etat e) noexcept
    {
        auto& s = *seg;
        const uint32_t n = s.seqEtat.load (std::memory_order_relaxed);
        s.seqEtat.store (n + 1, std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_release);
        e.numero = n / 2 + 1;
        std::memcpy (static_cast<void*> (&s.etat), &e, sizeof (Etat));
        std::atomic_thread_fence (std::memory_order_release);
        s.seqEtat.store (n + 2, std::memory_order_release);
    }

    /** Lit l'etat. Faux si rien n'est publie ou si une ecriture etait en cours (garder l'ancienne copie). */
    bool lire (Etat& sortie) const noexcept
    {
        const auto& s = *seg;
        for (int essai = 0; essai < 4; ++essai)
        {
            const uint32_t a = s.seqEtat.load (std::memory_order_acquire);
            if (a & 1u)
                continue;
            Etat copie;
            std::memcpy (&copie, static_cast<const void*> (&s.etat), sizeof (Etat));
            std::atomic_thread_fence (std::memory_order_acquire);
            if (s.seqEtat.load (std::memory_order_relaxed) != a)
                continue;
            if (copie.numero == 0 || copie.version != versionProtocole)
                return false;
            sortie = copie;
            return true;
        }
        return false;
    }

    /** Un seul Cosmogony publie : le premier, tant qu'il donne signe de vie (toutes les 2 s au plus). */
    bool devenirMeneur (uint64_t instance, uint64_t maintenantMs) noexcept
    {
        auto& s = *seg;
        uint64_t actuel = s.meneur.load (std::memory_order_acquire);
        const uint64_t dernier = s.pouls.load (std::memory_order_acquire);
        if (actuel == instance)
        {
            s.pouls.store (maintenantMs, std::memory_order_release);
            return true;
        }
        if (actuel != 0 && maintenantMs < dernier + 2000)
            return false;
        if (s.meneur.compare_exchange_strong (actuel, instance, std::memory_order_acq_rel))
        {
            s.pouls.store (maintenantMs, std::memory_order_release);
            return true;
        }
        return false;
    }

    /** Vrai si un Cosmogony publie en ce moment (signe de vie de moins de 2 s). Un etat laisse par un Cosmogony
        ferme, ou par un test, est ignore : les ecouteurs doivent verifier ceci avant de suivre l'etat.
        maintenantMs : la MEME horloge que le meneur, juce::Time::getMillisecondCounter() + 1 (millisecondes depuis le
        demarrage). Une date (currentTimeMillis) rend le meneur toujours invisible (bug d'Orbiter, 12/12). */
    bool meneurVivant (uint64_t maintenantMs) const noexcept
    {
        const auto& s = *seg;
        if (s.meneur.load (std::memory_order_acquire) == 0)
            return false;
        const uint64_t dernier = s.pouls.load (std::memory_order_acquire);
        return maintenantMs + 100 >= dernier && maintenantMs < dernier + 2000;
    }

    void quitterMeneur (uint64_t instance) noexcept
    {
        uint64_t attendu = instance;
        seg->meneur.compare_exchange_strong (attendu, 0, std::memory_order_acq_rel);
    }

    // --- Evenements (plusieurs ecrivains, plusieurs lecteurs) ---

    void envoyer (const Evenement& ev) noexcept
    {
        auto& s = *seg;
        const uint32_t i = s.tete.fetch_add (1, std::memory_order_acq_rel);
        auto& c = s.anneau[i % tailleAnneau];
        c.seq.store (0, std::memory_order_relaxed);
        std::atomic_thread_fence (std::memory_order_release);
        std::memcpy (static_cast<void*> (&c.ev), &ev, sizeof (Evenement));
        c.seq.store (i + 1, std::memory_order_release);
    }

    /** Ou commencer a lire : seulement ce qui arrive apres l'ouverture. */
    uint32_t teteActuelle() const noexcept { return seg->tete.load (std::memory_order_acquire); }

    /** Lit le prochain evenement apres `curseur` (qu'il avance). Faux s'il n'y en a pas (encore). Un lecteur trop
        lent saute ce qui a ete ecrase. */
    bool recevoir (uint32_t& curseur, Evenement& sortie) const noexcept
    {
        const auto& s = *seg;
        const uint32_t tete = s.tete.load (std::memory_order_acquire);
        if (tete - curseur > (uint32_t) tailleAnneau)
            curseur = tete - (uint32_t) tailleAnneau;
        while (curseur != tete)
        {
            const auto& c = s.anneau[curseur % tailleAnneau];
            const uint32_t a = c.seq.load (std::memory_order_acquire);
            if (a == curseur + 1)
            {
                Evenement copie;
                std::memcpy (&copie, static_cast<const void*> (&c.ev), sizeof (Evenement));
                std::atomic_thread_fence (std::memory_order_acquire);
                if (c.seq.load (std::memory_order_relaxed) == a)
                {
                    sortie = copie;
                    ++curseur;
                    return true;
                }
            }
            if ((int32_t) (a - (curseur + 1)) > 0)
            {
                ++curseur; // case deja reecrite : perdue pour ce lecteur
                continue;
            }
            return false; // ecriture en cours : on reessaiera au prochain bloc
        }
        return false;
    }

private:
    Segment* seg = nullptr;
    void* poignee = nullptr;
    bool partage_ = false;
};

/** Nom du segment partage (change avec la version du protocole). */
constexpr const char* nomSegment = "DrozBoson1";
} // namespace droz::boson
