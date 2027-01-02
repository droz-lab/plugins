// Les macros de la page Live : chacune bouge ensemble le jeu (le sequenceur) et le son (la piece, les familles de sons).
// Elles s'ajoutent aux reglages sans les changer : au neutre, tout sonne comme si elles n'existaient pas.
// Ajouter une macro : a la fin du tableau (son rang est garde dans les projets). C++ pur, sans JUCE.
#pragma once

#include "moteur/Types.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iterator>

namespace ddm::live
{
enum Famille : uint8_t { fKick = 0, fSnare, fHats, fCymbales, fPercs, nbFamilles };
inline Famille famille (Machine m) noexcept
{
    switch (m)
    {
        case Machine::kick: case Machine::kickFantome: return fKick;
        case Machine::snare: case Machine::snareFantome: case Machine::clap: return fSnare;
        case Machine::hat: case Machine::grains: return fHats;
        case Machine::cymbale: return fCymbales;
        case Machine::peau: case Machine::lame: case Machine::fm: case Machine::tole: case Machine::nb: break;
    }
    return fPercs;
}

/** La macro d'une machine qui ouvre le son (sens -1 : elle le ferme), et celle qui l'allonge. */
struct Place { int8_t macro, sens; };
inline Place macroClarte (Machine m) noexcept
{
    static constexpr Place t[] = { { 7, 1 }, { 2, -1 }, { 3, 1 }, { 3, 1 }, { 4, 1 }, { 4, 1 }, { 3, 1 }, { 2, 1 }, { 6, 1 }, { 7, 1 }, { 7, 1 }, { 1, 1 } };
    static_assert (std::size (t) == (size_t) nbMachines);
    return t[(int) m < nbMachines ? (int) m : 0];
}
inline int macroLongueur (Machine m) noexcept
{
    static constexpr int8_t t[] = { 2, 1, 4, 4, 3, 1, 1, 3, 3, 3, 3, 3 };
    static_assert (std::size (t) == (size_t) nbMachines);
    return t[(int) m < nbMachines ? (int) m : 0];
}

/** Ce qu'une macro peut bouger. Jeu : unites des reglages du sequenceur. Piece : unites de ParamsKit (volume en dB).
    Son : par famille, niveau en dB, hauteur en demi-tons, le reste de 0 a 1. */
enum But : uint8_t
{
    jDensite = 0, jComplexite, jSymetrie, jEnergie, jVariation, jSwing, jHumain, jEvolution, jVie, nbJeu,
    kFiltre = nbJeu, kDisto, kClipper, kPunch, kGrave, kCourt, kSale, kLoin, kLargeur, kVolume, kTaille, kRetour, finPiece,
    sNiveau = finPiece, sDelai, sReverb, sClarte, sLongueur, sHauteur,
    sEcart, sVivant, nbButs // ecart : pistes posees en alternance a gauche et a droite ; vivant : aucun coup tout a fait pareil
};
constexpr int nbPiece = finPiece - nbJeu, nbSon = nbButs - finPiece;
constexpr uint8_t K = 1, S = 2, H = 4, C = 8, P = 16, tous = 31, saufKick = 30;

struct Cible
{
    uint8_t but = nbButs;
    float plus = 0.0f, moins = 0.0f; // a fond a droite, a fond a gauche
    uint8_t familles = tous;
    float depuis = 0.0f;             // n'agit qu'au-dela de cette dose
};
struct Macro
{
    const char* id;    // stable a vie : live_<id>
    const char* nom;
    const char* aide;
    bool deuxSens;     // -100 a 100, sinon 0 a 100
    Cible cibles[7];
};

inline constexpr Macro macros[] = {
    { "energie", "Frappe", "Le batteur appuie : plus de coups, plus fort, plus claquant. À gauche il se calme.", true,
      { { jDensite, 30, -35 }, { jEnergie, 45, -45 }, { kPunch, 0.3f, -0.3f }, { kClipper, 0.25f, 0 } } },
    { "densite", "Densité", "Plus ou moins de coups. Le kick et la snare de fond restent.", true, { { jDensite, 50, -50 } } },
    { "complexite", "Complexité", "À quel point le rythme est imprévisible : tout droit à gauche, très tordu à droite. Le 1 du kick et la snare de fond ne bougent pas.", true, { { jComplexite, 60, -40 } } },
    { "vie", "Vie", "Plus de variations et de fills, ou un motif qui se fixe.", true, { { jVie, 50, -50 }, { jVariation, 30, -30 } } },
    { "swing", "Swing", "Le groove penche.", false, { { jSwing, 16, 0 } } },
    { "main", "Main", "Moins machine : placements plus humains, sons un peu différents.", false, { { jHumain, 14, 0 }, { jEvolution, 40, 0 } } },
    { "poids", "Poids", "Plus lourd : grave, kick long et devant. À gauche tout s'allège.", true,
      { { kGrave, 0.6f, -0.7f }, { sLongueur, 0.22f, -0.2f, K }, { sNiveau, 2.0f, -3.0f, K }, { sNiveau, -2.0f, 1.0f, H | C } } },
    { "salete", "Saleté", "Grain numérique et saturation.", false, { { kSale, 0.55f, 0 }, { kDisto, 0.45f, 0 }, { kVolume, -1.5f, 0 } } },
    { "ecrase", "Écrasement", "Le kit passe dans un clipper : dense, collé, fort.", false, { { kClipper, 0.95f, 0 }, { kDisto, 0.25f, 0 }, { kPunch, -0.2f, 0 }, { kVolume, -2.0f, 0 } } },
    { "ouverture", "Ouverture", "Clair et ouvert à droite. À gauche ça s'étouffe, puis ça passe sous l'eau.", true,
      { { kFiltre, 0.0f, -0.8f }, { sClarte, 0.35f, -0.3f }, { sLongueur, 0.2f, -0.12f, H | C }, { kLoin, 0, 0.4f, tous, 0.35f }, { kPunch, 0, -0.35f, tous, 0.4f } } },
    { "nerf", "Nerf", "Attaques pointues et sons serrés, ou tout en rondeur.", true, { { kPunch, 0.8f, -0.8f }, { kCourt, 0.25f, 0 }, { sClarte, 0.12f, -0.1f } } },
    { "sec", "Sec", "Tout raccourcit, la pièce disparaît. À gauche les queues s'allongent.", true,
      { { kCourt, 0.85f, 0 }, { sReverb, -0.6f, 0.12f }, { sLongueur, -0.05f, 0.45f }, { kTaille, -0.3f, 0.15f } } },
    { "espace", "Espace", "Le kit recule dans une grande pièce.", false, { { kLoin, 0.7f, 0 }, { kTaille, 0.3f, 0 }, { sReverb, 0.3f, 0, saufKick } } },
    { "echo", "Écho", "Le délai prend la snare et les percussions.", false, { { sDelai, 0.7f, 0, S | P }, { sDelai, 0.3f, 0, H }, { kRetour, 0.35f, 0 } } },
    { "largeur", "Largeur", "Du mono au très large : les hats et les percussions s'écartent.", true, { { kLargeur, 0.9f, -1.0f }, { sEcart, 0.85f, 0, H | C | P } } },
    { "hauteur", "Hauteur", "Tous les sons montent ou descendent, sauf le kick.", true, { { sHauteur, 12, -12, saufKick } } },
    { "plongee", "Plongée", "Tout descend et s'assombrit, comme une bande qui ralentit.", false, { { sHauteur, -14, 0 }, { kFiltre, -0.55f, 0 }, { sLongueur, 0.25f, 0 }, { kLoin, 0.25f, 0 } } },
    { "queues", "Queues", "Longueur de tous les sons.", true, { { sLongueur, 0.45f, -0.45f } } },
    { "clarte", "Clarté", "Le timbre de chaque son, plus clair ou plus sombre, sans filtre.", true, { { sClarte, 0.5f, -0.5f } } },
    { "noye", "Sous l'eau", "Étouffé et lointain.", false, { { kFiltre, -0.8f, 0 }, { kLoin, 0.45f, 0 }, { kPunch, -0.4f, 0 } } },
    { "radio", "Radio", "Petit haut-parleur : ni grave ni largeur, du grain.", false, { { kFiltre, 0.5f, 0 }, { kLargeur, -1.0f, 0 }, { kSale, 0.35f, 0 }, { kDisto, 0.3f, 0 } } },
    { "tension", "Tension", "Avant un drop : le grave s'en va, tout monte et se resserre.", false,
      { { kFiltre, 0.45f, 0 }, { sHauteur, 5, 0, saufKick }, { jDensite, 25, 0 }, { kLoin, 0.35f, 0 }, { sLongueur, -0.15f, 0, S | P } } },
    { "vide", "Vide", "Retire les couches une par une : percussions, cymbales, hats, puis snare.", false,
      { { sNiveau, -90, 0, P }, { sNiveau, -70, 0, C }, { sNiveau, -48, 0, H }, { sNiveau, -26, 0, S } } },
    { "chaos", "Chaos", "Le motif se dérègle : variations, écarts, rythmes tordus.", false, { { jVariation, 50, 0 }, { jComplexite, 45, 0 }, { jVie, 45, 0 }, { jHumain, 6, 0 } } },
    { "poussee", "Poussée", "Pour une reprise : claquant, dense, plus large.", false, { { kPunch, 0.5f, 0 }, { kClipper, 0.5f, 0 }, { jEnergie, 35, 0 }, { kLargeur, 0.35f, 0 }, { sClarte, 0.12f, 0 } } },
    { "kick", "Kick", "Kick devant ou derrière.", true, { { sNiveau, 6, -40, K } } },
    { "snare", "Snare", "Snare, rim et clap devant ou derrière.", true, { { sNiveau, 6, -40, S }, { sClarte, 0.1f, 0, S } } },
    { "hats", "Hats", "Hats et cymbales devant ou derrière.", true, { { sNiveau, 6, -40, H | C }, { sClarte, 0.12f, 0, H } } },
    { "percs", "Percus", "Percussions devant ou derrière.", true, { { sNiveau, 6, -40, P } } },
    { "tribal", "Tribal", "Les percussions prennent la place des hats, avec de la pièce.", false, { { sNiveau, 5, 0, P }, { sNiveau, -14, 0, H | C }, { sReverb, 0.25f, 0, P }, { sLongueur, 0.18f, 0, P }, { jComplexite, 20, 0 } } },
    { "dub", "Dub", "Snare, percussions et hats s'envolent en échos, le reste se retient.", false,
      { { sDelai, 0.8f, 0, S }, { sDelai, 0.5f, 0, P | H }, { sReverb, 0.4f, 0, S | P }, { kRetour, 0.42f, 0 }, { jDensite, -25, 0 }, { kGrave, 0.25f, 0 } } },
    { "metal", "Froid", "Clair, dur et court : une pièce en tôle.", false, { { sClarte, 0.35f, 0 }, { sHauteur, 3, 0, H | P }, { kTaille, -0.35f, 0 }, { sReverb, 0.3f, 0, saufKick }, { kSale, 0.2f, 0 }, { sLongueur, -0.12f, 0 } } },
    { "vivant", "Vivant", "Un batteur : le motif évolue, aucun coup n'est tout à fait pareil. À gauche, une machine qui répète.", true,
      { { jVie, 60, -50 }, { jVariation, 45, -40 }, { jHumain, 20, -20 }, { jEvolution, 60, -60 }, { sVivant, 1.0f, 0 } } },
    { "balance", "Balance", "À gauche, les hats et les percussions seuls. À droite, le kick et la snare seuls.", true,
      { { sNiveau, 2, -45, K | S }, { sNiveau, -45, 2, H | C | P } } },
    { "claque", "Claque", "Nerf et Sec ensemble : pointu, court, sans pièce. À gauche, rond et long.", true,
      { { kPunch, 0.7f, -0.7f }, { kCourt, 0.7f, 0 }, { sClarte, 0.12f, -0.1f }, { sReverb, -0.6f, 0.12f }, { sLongueur, -0.05f, 0.45f }, { kTaille, -0.3f, 0.15f } } },
    { "asymetrie", "Asymétrie", "À gauche, la seconde moitié de la mesure répète la première. À droite, elle s'en éloigne.", true, { { jSymetrie, -60, 40 } } },
};
constexpr int nbLive = (int) std::size (macros);

/** 0.9 : un meme nom, un meme bouton. Ces macros SONT un reglage d'une autre page : leur potard le montre et le tourne
    (PluginProcessor::accorderRaccourcis). Leurs cibles ne servent plus qu'a la poussee du drop et des fills. */
struct Raccourci
{
    const char* id;
    const char* reglage;
    bool sequences;             // un reglage de Sequences, sinon de Synthese
    bool envers;                // « Asymetrie » a l'ecran, « symetrie » dans le reglage
    float bas, depart, haut;    // comme on les lit a l'ecran
};
inline constexpr Raccourci raccourcis[] = {
    { "densite", "densite", true, false, 0, 50, 100 }, { "complexite", "complexite", true, false, 0, 40, 100 }, { "asymetrie", "symetrie", true, true, 0, 40, 100 },
    { "swing", "swing", true, false, 50, 50, 75 }, { "largeur", "kit_largeur", false, false, 0, 100, 200 },
};
constexpr int nbRaccourcis = (int) std::size (raccourcis);
/** La valeur lue a l'ecran pour une position du potard (-100 a 100, 0 = depart), et l'inverse. */
constexpr float lu (const Raccourci& r, float v) noexcept { return r.depart + v * 0.01f * (v < 0.0f ? r.depart - r.bas : r.haut - r.depart); }
constexpr float position (const Raccourci& r, float x) noexcept
{
    const float d = x - r.depart, e = d < 0.0f ? r.depart - r.bas : r.haut - r.depart;
    return e > 0.0f ? 100.0f * d / e : 0.0f;
}
constexpr float versReglage (const Raccourci& r, float x) noexcept { return r.envers ? r.bas + r.haut - x : x; }

/** Un pad = deux macros. « Rolls » est a part : tant qu'on le tient, il joue des rolls. Un pad nouveau s'ajoute a la fin. */
struct PadLive { const char* nom; const char* x; const char* y; };
inline constexpr PadLive padsLive[] = {
    { "Frappe", "ouverture", "energie" }, { "Forme", "complexite", "densite" }, { "Matière", "salete", "poids" }, { "Air", "echo", "espace" },
    { "Impact", "nerf", "ecrase" }, { "Montée", "vide", "tension" }, { "Bande", "queues", "hauteur" }, { "Devant", "kick", "snare" },
    { "Dessus", "hats", "percs" }, { "Lumière", "largeur", "clarte" }, { "Groove", "swing", "main" }, { "Dérapage", "radio", "chaos" },
    { "Fond", "noye", "dub" }, { "Terre", "tribal", "vie" }, { "Chute", "sec", "plongee" }, { "Acier", "poussee", "metal" },
    { "Rolls", nullptr, nullptr },
    { "Air", "dub", "espace" }, { "Groove", "swing", "vivant" }, { "Scène", "largeur", "balance" }, { "Ailleurs", "radio", "metal" }, { "Couleur", "hauteur", "tribal" },
};
constexpr int nbPadsLive = (int) std::size (padsLive);
constexpr int trouverRolls() noexcept
{
    for (int i = 0; i < nbPadsLive; ++i)
        if (padsLive[i].x == nullptr)
            return i;
    return -1;
}
constexpr int padRolls = trouverRolls();

/** 0.8 : les doublons sortent des menus. Leur reglage reste (son rang est dans les projets et sur la tablette), un projet
    d'avant recoit la macro qui les remplace. */
struct Retrait { const char* id; const char* vers; };
inline constexpr Retrait retraits[] = {
    { "vie", "vivant" }, { "main", "vivant" }, { "echo", "dub" }, { "queues", "sec" }, { "clarte", "ouverture" }, { "noye", "ouverture" },
    { "chaos", "complexite" }, { "poussee", "energie" }, { "kick", "balance" }, { "snare", "balance" }, { "hats", "balance" }, { "percs", "balance" },
    { "vide", "tension" }, // 0.9 : Build retire et ajoute les pistes mieux qu'elle
};
/** Le pad de remplacement, son propre rang s'il est toujours la. */
inline constexpr int8_t padActuel[] = { 0, 1, 2, 17, 4, 21, 21, 19, 19, 19, 18, 20, 17, 21, 14, 20, 16, 17, 18, 19, 20, 21 };
static_assert (std::size (padActuel) == (size_t) nbPadsLive);

/** La bibliotheque de macros : par famille, dans l'ordre du menu. */
struct Rayon { const char* nom; const char* ids[8]; };
inline constexpr Rayon rayons[] = {
    { "Jeu", { "energie", "densite", "complexite", "asymetrie", "vivant", "swing" } },
    { "Son", { "poids", "salete", "ecrase", "ouverture", "claque", "nerf", "sec" } },
    { "Espace", { "espace", "dub", "largeur", "hauteur" } },
    { "Moments", { "tension", "plongee", "radio", "tribal", "metal" } },
    { "Mix", { "balance" } },
};

constexpr bool memeTexte (const char* a, const char* b) noexcept
{
    while (*a != 0 && *a == *b) { ++a; ++b; }
    return *a == *b;
}
constexpr int rangMacro (const char* id) noexcept
{
    for (int i = 0; id != nullptr && i < nbLive; ++i)
        if (memeTexte (macros[i].id, id))
            return i;
    return -1;
}
constexpr const Raccourci* raccourci (int rang) noexcept
{
    for (const auto& r : raccourcis)
        if (rang >= 0 && rang < nbLive && memeTexte (r.id, macros[rang].id))
            return &r;
    return nullptr;
}
/** La macro a montrer a la place de celle-ci : elle-meme, ou celle qui remplace un doublon retire. */
constexpr int macroActuelle (int rang) noexcept
{
    if (rang < 0 || rang >= nbLive)
        return -1;
    for (const auto& x : retraits)
        if (memeTexte (x.id, macros[rang].id))
            return rangMacro (x.vers);
    return rang;
}
constexpr bool retiree (int rang) noexcept { return macroActuelle (rang) != rang; }
constexpr bool padRetire (int rang) noexcept { return padActuel[rang] != rang; }
/** La suivante (ou la precedente) parmi celles des menus. */
constexpr int macroVoisine (int rang, int sens) noexcept
{
    do
        rang = (rang + sens + nbLive) % nbLive;
    while (retiree (rang));
    return rang;
}
constexpr int padVoisin (int rang, int sens) noexcept
{
    do
        rang = (rang + sens + nbPadsLive) % nbPadsLive;
    while (padRetire (rang));
    return rang;
}
constexpr bool tableauxComplets() noexcept
{
    for (int i = 0; i < nbPadsLive; ++i)
    {
        if (i != padRolls && (rangMacro (padsLive[i].x) < 0 || rangMacro (padsLive[i].y) < 0))
            return false;
        if (i != padRolls && ! padRetire (i) && (retiree (rangMacro (padsLive[i].x)) || retiree (rangMacro (padsLive[i].y))))
            return false;
        if (padRetire (padActuel[i]))
            return false;
    }
    int menus = 0;
    for (const auto& r : rayons)
        for (const char* id : r.ids)
            if (id != nullptr)
            {
                if (rangMacro (id) < 0 || retiree (rangMacro (id)))
                    return false;
                ++menus;
            }
    for (const auto& x : retraits)
        if (rangMacro (x.id) < 0 || rangMacro (x.vers) < 0 || retiree (rangMacro (x.vers)))
            return false;
    return menus + (int) std::size (retraits) == nbLive;
}
static_assert (tableauxComplets());

/** Tout ce que les macros ajoutent, en ce moment. */
struct Effets
{
    std::array<float, nbJeu> jeu {};
    std::array<float, nbPiece> piece {};
    std::array<std::array<float, nbFamilles>, nbSon> son {};
    float dePiece (But b) const noexcept { return piece[(size_t) (b - nbJeu)]; }
    float deSon (But b, Famille f) const noexcept { return son[(size_t) (b - finPiece)][f]; }
};

/** valeurs : une par macro, -1 a 1. */
inline Effets calculer (const std::array<float, (size_t) nbLive>& valeurs) noexcept
{
    Effets e;
    for (int i = 0; i < nbLive; ++i)
    {
        const float v = std::clamp (valeurs[(size_t) i], macros[i].deuxSens ? -1.0f : 0.0f, 1.0f);
        if (std::abs (v) < 0.001f)
            continue;
        for (const auto& c : macros[i].cibles)
        {
            const float d = std::abs (v) <= c.depuis ? 0.0f : (std::abs (v) - c.depuis) / (1.0f - c.depuis);
            const float x = d * (v > 0.0f ? c.plus : c.moins);
            if (c.but < nbJeu)
                e.jeu[c.but] += x;
            else if (c.but < finPiece)
                e.piece[(size_t) (c.but - nbJeu)] += x;
            else if (c.but < nbButs)
                for (int f = 0; f < nbFamilles; ++f)
                    if ((c.familles >> f & 1) != 0)
                        e.son[(size_t) (c.but - finPiece)][(size_t) f] += x;
        }
    }
    return e;
}

/** Ce que montre la page Live, au choix, garde dans le projet. */
struct Montre
{
    static constexpr int nbM = 8, nbP = 4;
    std::array<int8_t, nbM> m {};
    std::array<int8_t, nbP> p { 0, 1, 2, 17 };
    bool ressort = false; // un pad lache revient au neutre
    Montre() noexcept
    {
        constexpr const char* depart[nbM] = { "energie", "vivant", "hauteur", "ouverture", "claque", "salete", "dub", "tension" };
        for (int i = 0; i < nbM; ++i)
            m[(size_t) i] = (int8_t) rangMacro (depart[i]);
    }
};

/** Les layouts livres (02/01/2027, Zomban : « une logique facile pour le live »). Le texte est celui de PageLive::layoutEnCours :
    huit macros, quatre pads, le ressort. */
struct LayoutDroz { const char* nom; const char* idee; const char* texte; };
inline constexpr LayoutDroz layoutsDroz[] = {
    { "Familles", "deux macros et un pad pour le jeu, le son, l'espace, les moments", "energie densite poids ouverture espace dub tension plongee 1 2 17 16 0" },
    { "Montée", "tout vers la droite fait monter, tout au milieu rend le kit", "ouverture densite energie poids claque ecrase largeur tension 0 4 19 16 0" },
    { "Ambiance et coups", "les potards posent l'ambiance, les pads lancent un effet et reviennent", "energie complexite vivant swing ouverture hauteur espace balance 20 14 17 16 1" },
};
} // namespace ddm::live
