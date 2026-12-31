// Les sons d'usine de Humus : les presets de la banque principale de Compost, memes noms, meme rangement, plus Acid.
// Chaque preset a huit sons, un par voix de Compost (les cinq derniers dans SonsVoix.h). C++ pur, sans JUCE, comme le moteur : le plugin, les tests et
// l'outil de demonstration lisent la meme table, et Compost pourra l'embarquer avec le moteur.
//
// Un son ne touche ni au Role, ni au Volume, ni au cadenas : ils appartiennent au morceau.
// Numeros et identifiants stables a vie : Compost envoie le numero (CC 119), un projet garde l'identifiant.
// Un preset nouveau de Compost s'ajoute apres le dernier des siens, avant Acid ; on ne renumerote jamais.
#pragma once

#include "Niveaux.h"
#include "NiveauxFrappes.h"
#include "NiveauxVoix.h"
#include "frappes/Frappes.h"
#include "moteur/Moteur.h"

#include <cstring>
#include <iterator>
#include <string>
#include <vector>

namespace humus
{
constexpr int nombreDePresetsCompost = 61;
constexpr int nombreDePresets = nombreDePresetsCompost + 1; // et Acid, toujours en dernier : Compost ne le connait pas
constexpr int presetDeDepart = 37;    // Psytrance : quand on choisit un role sur un Humus tout neuf
constexpr int controleurDuPreset = 119; // CC envoye par Compost, voir `presetDuCode`
constexpr int premierCode = 20;         // la valeur envoyee est 20 + le numero du preset

struct Preset
{
    const char* id;      // celui de plugins/compost/recettes/banque/repertoire.json, sans « banque- »
    const char* nom;     // le nom montre (UTF-8), le meme que dans Compost
    int famille;         // colonne de la grille
    int tempo;           // conseille par Compost
    int esthetique;      // 1 a 15 : le numero qu'envoie Compost 0.1.52 pour ce preset (16 : Acid)
};

constexpr int nombreDeFamilles = 5;
inline const char* nomDeFamille (int famille) noexcept
{
    static const char* const noms[nombreDeFamilles] = { "Savant", "Chanson et guitares", "Blues, jazz, soul, hip-hop",
                                                        "Caraïbes et Amérique latine", "Électronique" };
    return noms[std::clamp (famille, 0, nombreDeFamilles - 1)];
}

/** Le preset numero 1 a 62. Les numeros sont ceux de Compost (champ `numero` de son repertoire.json) : figes, les plus recents a la fin. */
inline const Preset& preset (int numero) noexcept
{
    static const Preset presets[nombreDePresets] = {
        { "blues-lent", "Blues lent (12/8)", 2, 60, 6 },
        { "jazz-ballade", "Ballade jazz", 2, 66, 7 },
        { "soul-ballade", "Soul (6/8)", 2, 66, 8 },
        { "classique-prelude", "Prélude (arpèges)", 0, 70, 1 },
        { "metal-lent", "Metal lent (doom)", 1, 70, 4 },
        { "ambient", "Ambient", 4, 70, 12 },
        { "pop-ballade", "Ballade pop", 1, 72, 2 },
        { "reggae", "Reggae (one drop)", 3, 75, 10 },
        { "lofi", "Lo-fi hip-hop", 2, 80, 9 },
        { "dub", "Dub (steppers)", 3, 80, 10 },
        { "trip-hop", "Trip-hop", 4, 85, 12 },
        { "blues", "Blues", 2, 90, 6 },
        { "hip-hop", "Hip-hop (boom bap)", 2, 90, 9 },
        { "chillout", "Chillout et downtempo", 4, 90, 12 },
        { "reggaeton", "Reggaeton", 3, 95, 11 },
        { "classique", "Classique", 0, 100, 1 },
        { "folk", "Folk", 1, 100, 3 },
        { "metal-six-huit", "Metal (6/8)", 1, 100, 4 },
        { "soul-funk", "Soul et funk", 2, 100, 8 },
        { "country-boom-chicka", "Country (boom-chicka)", 1, 110, 3 },
        { "pop-rock", "Pop rock", 1, 110, 2 },
        { "afrobeat", "Afrobeat", 2, 110, 8 },
        { "pop-synthe", "Pop synthé", 1, 118, 2 },
        { "country", "Country (train)", 1, 120, 3 },
        { "blues-rock", "Blues rock", 2, 120, 6 },
        { "deep-house", "Deep house", 4, 120, 13 },
        { "dub-techno", "Dub techno", 4, 122, 14 },
        { "house", "Electro (house)", 4, 124, 13 },
        { "bossa", "Bossa nova", 3, 130, 11 },
        { "techno", "Techno", 4, 130, 14 },
        { "techno-roulante", "Techno roulante", 4, 134, 14 },
        { "goa", "Goa", 4, 135, 15 },
        { "metal", "Metal", 1, 140, 4 },
        { "jazz", "Jazz", 2, 140, 7 },
        { "trap", "Trap", 2, 140, 9 },
        { "ska", "Ska", 3, 140, 10 },
        { "psytrance", "Psytrance", 4, 145, 15 },
        { "jazz-valse", "Jazz valse", 2, 150, 7 },
        { "dark-psy", "Dark psy", 4, 150, 15 },
        { "classique-valse", "Valse", 0, 160, 1 },
        { "drum-and-bass", "Drum and bass", 4, 174, 13 },
        { "punk", "Punk", 1, 175, 5 },
        { "pop-punk", "Pop punk", 1, 180, 5 },
        { "salsa", "Son et salsa (montuno)", 3, 180, 11 },
        { "punk-hardcore", "Hardcore", 1, 200, 5 },
        { "psychill", "Psychill", 4, 100, 12 },
        { "psybient", "Psybient", 4, 80, 12 },
        { "chillgressive", "Chillgressive", 4, 120, 12 },
        { "psy-progressive", "Psy progressive", 4, 136, 15 },
        { "psy-groovy", "Psy groovy (offbeat)", 4, 138, 15 },
        { "full-on", "Full-on", 4, 144, 15 },
        { "forest", "Forest", 4, 155, 15 },
        { "hitech", "Hitech", 4, 185, 15 },
        { "mentalcore", "Mentalcore", 4, 170, 14 },
        { "acidcore", "Acidcore", 4, 165, 14 },
        { "tribe", "Tribe", 4, 160, 14 },
        { "disco", "Disco", 2, 115, 8 },
        { "synthwave", "Synthwave", 4, 100, 13 },
        { "cloud", "Cloud rap", 2, 75, 9 },
        { "post-rock", "Post-rock", 1, 110, 2 },
        { "rock-psyche", "Rock psyché", 1, 95, 2 },
        { "acid", "Acid", 4, 138, 16 }
    };
    return presets[std::clamp (numero, 1, nombreDePresets) - 1];
}

/** Les seize jeux de la 0.5.0, un par esthetique : l'ancien nom et le preset qui le remplace. Compost 0.1.52 envoie encore
    leurs numeros, et un projet enregistre avec la 0.5.0 nomme leurs sons. */
struct JeuAncien { const char* id; int preset; };
constexpr int nombreDeJeuxAnciens = 16;
constexpr JeuAncien jeuxAnciens[nombreDeJeuxAnciens] = {
    { "classique", 16 },
    { "pop", 23 },
    { "folk", 17 },
    { "metal", 33 },
    { "punk", 42 },
    { "blues", 12 },
    { "jazz", 34 },
    { "soul", 19 },
    { "hiphop", 13 },
    { "reggae", 8 },
    { "latin", 44 },
    { "chillout", 14 },
    { "electro", 28 },
    { "techno", 30 },
    { "psytrance", 37 },
    { "acid", nombreDePresets }
};

/** Le preset que designe une valeur du CC 119, 0 si elle ne veut rien dire. 21 et plus : un preset. 1 a 16 : un jeu ancien. */
inline int presetDuCode (int code) noexcept
{
    if (code > premierCode && code <= premierCode + nombreDePresetsCompost)
        return code - premierCode;
    return code >= 1 && code <= nombreDeJeuxAnciens ? jeuxAnciens[code - 1].preset : 0;
}

/** Vrai si les deux valeurs du CC 119 peuvent dire le meme choix dans Compost : la meme valeur, ou une esthetique et un de
    ses presets. L'ancien Compost ne disait que l'esthetique : quand il est mis a jour, le morceau n'a pas change pour autant. */
inline bool memeChoix (int code, int autre) noexcept
{
    if (code == autre)
        return true;
    if ((code > premierCode) == (autre > premierCode))
        return false;
    const int p = presetDuCode (std::max (code, autre));
    return p > 0 && preset (p).esthetique == std::min (code, autre);
}

struct SonUsine
{
    std::string id;    // humus-<preset>-<role>
    const char* nom = "";
    int preset = 0;    // 1 a 62
    Role role = Role::basse;         // tous sauf Libre
    Reglages reglages;
    // Batterie et FX seulement : le kit de la Drum Machine (son identifiant) et les huit pieces.
    const char* kit = nullptr;
    std::array<ReglagesPiece, nombreDePieces> pieces {};
};

/** La fin de l'identifiant d'un son. Stable a vie. */
inline const char* suffixeDuRole (Role role) noexcept
{
    switch (role)
    {
        case Role::basse:       return "basse";
        case Role::melodie:     return "melodie";
        case Role::nappe:       return "nappe";
        case Role::accords:     return "accords";
        case Role::arpege:      return "arpege";
        case Role::contrechant: return "contrechant";
        case Role::batterie:    return "batterie";
        case Role::fx:          return "fx";
        case Role::libre:       break;
    }
    return "libre";
}

namespace detail
{
// Raccourcis d'ecriture de la table.
enum : int { analogique, harmoniques, voyelles, resonance, creuse, fmDouce, fmCreuse, fmCloche };
enum : int { p8mes, p4mes, p2mes, p1mes, p2, p4p, p4, p8p, p4t, p8, p16p, p8t, p16, p16t, p32 }; // rangs de noiresParTour

/** Le depart de chaque role : tout ce qu'un son ne precise pas. */
inline Reglages base (Role role) noexcept
{
    Reglages r;
    r.role = role;
    r.mouvement = 1.0f;
    r.liens = {};
    r.ondes[0] = { FormeOnde::sinus, true, p1mes, 1.0f, false };
    r.ondes[1] = { FormeOnde::sinus, true, p4, 1.0f, false };
    r.ondes[2] = { FormeOnde::sinus, true, p16, 1.0f, false };
    r.phaseZero = role != Role::nappe;
    return r;
}
/** Vibrato : l'Onde 3, libre, sur la Hauteur. `dose` 0,008 = environ un cinquieme de demi-ton de chaque cote. */
inline void vibrato (Reglages& r, float hertz, float dose) noexcept
{
    r.ondes[2] = { FormeOnde::sinus, false, p16, hertz, false };
    r.liens[7] = { sOnde3, cHauteur, dose };
}
/** Une source de plus sur un reglage, dans la premiere place libre. */
inline void lier (Reglages& r, int source, int cible, float dose) noexcept
{
    for (auto& l : r.liens)
        if (l.source == sAucune)
        {
            l = { source, cible, dose };
            return;
        }
}
/** Regle la force d'un son de la 0.5.0 par ses sources (elle change aussi ce qui entre dans la saturation). Les sons
    d'apres se reglent par `niveau`, tout au bout. */
inline void calibrer (Reglages& r, float facteur) noexcept
{
    for (float* v : { &r.a.niveau, &r.b.niveau, &r.grave, &r.bruit })
        *v = std::round (std::clamp (*v * facteur, 0.0f, 1.0f) * 1000.0f) / 1000.0f;
}

using enum TypeFiltre;
using enum Geste;

// Des instruments que plusieurs presets partagent, chacun avec sa nuance.
/** Guitare electrique saturee : une scie et son octave grave poussees dans la saturation, puis le baffle. */
inline void guitareSaturee (Reglages& r, float force, float duree) noexcept
{
    r.a = { analogique, 0.12f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { analogique, 0.0f, 0.0f, 0.55f, -1, 0.0f, 3.0f };
    r.f1 = { passeBas, 3200.0f, 0.1f, 0.15f, 0.5f };
    r.f2 = { passeHaut, 160.0f, 0.1f, 0.0f, 0.5f }; // le grave retire avant la saturation : l'attaque reste nette
    r.routage = Routage::serie;
    r.geste = pince; r.duree = duree; r.saturation = force; r.baffle = 0.95f; r.accent = 0.4f;
}
/** Mur de guitares : les accords de la meme guitare, larges, moins pousses pour que les notes restent lisibles. */
inline void murDeGuitares (Reglages& r, float force) noexcept
{
    guitareSaturee (r, force, 0.6f);
    r.a.epaisseur = 0.22f; r.b.niveau = 0.4f; r.espace = 0.75f; r.phaseZero = false;
}
/** Basse au mediator : des harmoniques qui claquent puis tombent, un ampli leger. */
inline void basseMediator (Reglages& r, float force, float coupure) noexcept
{
    r.a = { harmoniques, 0.75f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { fmDouce, 0.35f, 0.0f, 0.6f, 0, 0.0f, 3.0f };
    r.f1 = { passeBas, coupure, 0.12f, 0.35f, 0.4f };
    r.geste = pince; r.duree = 0.5f; r.saturation = force; r.baffle = 0.55f; r.accent = 0.4f;
}
/** Violoncelle joue a l'archet : un frottement, une attaque lente, la caisse qui arrondit le haut. */
inline void archetGrave (Reglages& r, float duree) noexcept
{
    r.a = { harmoniques, 0.62f, 0.1f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { resonance, 0.12f, 0.0f, 0.35f, 0, 0.0f, 4.0f };
    r.bruit = 0.05f; r.bruitCouleur = 0.35f;
    r.f1 = { passeBas, 620.0f, 0.05f, 0.1f, 0.3f };
    r.geste = souffle; r.duree = duree; r.saturation = 0.12f; r.baffle = 0.45f; r.glisse = 0.03f; r.accent = 0.2f;
    vibrato (r, 5.4f, 0.006f);
    r.ondes[0] = { FormeOnde::derive, false, p1mes, 3.0f, false };
    lier (r, sOnde1, cSouffle, 0.05f); // la pression de l'archet n'est jamais fixe
}
/** Piano feutre : le marteau (FM courte) et la corde (harmoniques douces). */
inline void pianoFeutre (Reglages& r, float coupure, float duree) noexcept
{
    r.a = { harmoniques, 0.38f, 0.06f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { fmDouce, 0.3f, 0.0f, 0.55f, 0, 0.0f, 2.0f };
    r.bruit = 0.02f; r.bruitCouleur = 0.25f;
    r.f1 = { passeBas, coupure, 0.04f, 0.3f, 0.6f };
    r.geste = pince; r.duree = duree; r.saturation = 0.1f; r.accent = 0.35f; r.espace = 0.55f; r.phaseZero = true;
}
/** Guitare a cordes nylon ou metal : `metal` ouvre les harmoniques. */
inline void guitareSeche (Reglages& r, float metal, float duree) noexcept
{
    r.a = { harmoniques, 0.4f + 0.45f * metal, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { fmDouce, 0.3f, 0.0f, 0.5f, 0, 0.0f, 4.0f };
    r.bruit = 0.03f; r.bruitCouleur = 0.5f;
    r.f1 = { passeBas, 550.0f + 650.0f * metal, 0.06f, 0.36f, 0.6f };
    r.geste = pince; r.duree = duree; r.saturation = 0.08f; r.accent = 0.4f; r.espace = 0.5f; r.phaseZero = true;
}
/** Vibraphone : la lame (FM), son moteur qui fait trembler le niveau. */
inline void vibraphone (Reglages& r, float duree) noexcept
{
    r.a = { fmDouce, 0.12f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
    r.b = { fmCloche, 0.1f, 0.0f, 0.3f, 1, 0.0f, 0.0f };
    r.f1 = { passeBas, 2000.0f, 0.03f, 0.15f, 0.6f };
    r.geste = pince; r.duree = duree; r.saturation = 0.05f; r.accent = 0.3f;
    r.ondes[2] = { FormeOnde::sinus, false, p16, 4.8f, false };
    lier (r, sOnde3, cSouffle, 0.14f);
}
/** Orgue a roues : trois tirettes, un tremblement discret. */
inline void orgue (Reglages& r, float force, float vibre) noexcept
{
    r.a = { creuse, 0.22f, 0.0f, 0.9f, 0, 0.0f, 0.0f };
    r.b = { harmoniques, 0.16f, 0.0f, 0.8f, 0, 0.0f, 0.0f };
    r.f1 = { passeBas, 2200.0f, 0.06f, 0.05f, 0.4f };
    r.geste = tenu; r.duree = 0.5f; r.saturation = force; r.baffle = 0.4f; r.espace = 0.55f;
    vibrato (r, 6.0f, 0.002f * vibre);
    lier (r, sOnde3, cEspace, 0.1f * vibre);
}
/** Basse psy : scie, filtre en echelle, note seche. Une octave sous la note ecrite. */
inline void bassePsy (Reglages& r, float coupure, float force, float duree) noexcept
{
    r.a.octave = -1;
    r.f1 = { echelle, coupure, 0.22f, 0.58f, 0.3f };
    r.geste = frappe; r.duree = duree; r.saturation = force;
}

} // namespace detail
} // namespace humus

#include "SonsVoix.h" // Accords, Arpege, Contrechant, Batterie, FX

namespace humus
{
namespace detail
{
inline std::vector<SonUsine> fabriquer()
{
    std::vector<SonUsine> s;
    s.reserve (static_cast<size_t> (nombreDePresets) * 8);
    const auto ajouter = [&s] (int numero, Role role, const char* nom, auto&& regler) {
        auto r = base (role);
        regler (r);
        r.niveau = std::pow (10.0f, niveauxDesSons[s.size()] / 20.0f); // mesure : tous les sons d'un role au meme niveau
        s.push_back ({ std::string ("humus-") + preset (numero).id + "-" + suffixeDuRole (role), nom, numero, role, r, nullptr, {} });
    };
    constexpr auto B = Role::basse, M = Role::melodie, N = Role::nappe;

    // --- 1. Blues lent (12/8)
    ajouter (1, B, "Basse ronde", [] (Reglages& r) {
        r.a = { fmDouce, 0.2f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.3f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 380.0f, 0.1f, 0.28f, 0.5f };
        r.geste = pince; r.duree = 0.48f; r.saturation = 0.28f; r.glisse = 0.025f; r.accent = 0.4f;
        calibrer (r, 0.783f);
        r.duree = 0.56f;
    });
    ajouter (1, M, "Guitare blues", [] (Reglages& r) {
        guitareSaturee (r, 0.5f, 0.62f);
        r.a.octave = -1; r.b.octave = -1; r.b.niveau = 0.3f; r.f1.coupure = 1500.0f; r.baffle = 0.8f; r.glisse = 0.04f;
        vibrato (r, 5.2f, 0.007f);
    });
    ajouter (1, N, "Orgue de velours", [] (Reglages& r) {
        orgue (r, 0.25f, 0.6f);
        r.f1.coupure = 1300.0f;
    });

    // --- 2. Ballade jazz
    ajouter (2, B, "Contrebasse jazz", [] (Reglages& r) {
        r.a = { fmDouce, 0.38f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.15f, 0.0f, 0.6f, 0, 0.0f, 0.0f };
        r.bruit = 0.06f; r.bruitCouleur = 0.35f;
        r.f1 = { passeBas, 320.0f, 0.15f, 0.33f, 0.5f };
        r.geste = pince; r.duree = 0.52f; r.saturation = 0.1f; r.glisse = 0.03f; r.accent = 0.35f;
        calibrer (r, 0.946f);
        r.duree = 0.58f;
    });
    ajouter (2, M, "Vibraphone", [] (Reglages& r) {
        vibraphone (r, 0.66f);
    });
    ajouter (2, N, "Piano électrique doux", [] (Reglages& r) {
        r.a = { fmDouce, 0.32f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCloche, 0.12f, 0.0f, 0.35f, 1, 0.0f, 3.0f };
        r.f1 = { passeBas, 1800.0f, 0.05f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.62f; r.saturation = 0.25f; r.espace = 0.5f; r.phaseZero = true;
        r.ondes[2] = { FormeOnde::sinus, false, p16, 4.6f, false };
        lier (r, sOnde3, cSouffle, 0.07f); // le tremolo
        r.f1.coupure = 1300.0f; r.duree = 0.68f;
    });

    // --- 3. Soul (6/8)
    ajouter (3, B, "Basse veloutée", [] (Reglages& r) {
        r.a = { fmDouce, 0.24f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.4f, 0.0f, 0.45f, 0, 0.0f, 3.0f };
        r.f1 = { passeBas, 420.0f, 0.12f, 0.3f, 0.4f };
        r.geste = pince; r.duree = 0.55f; r.saturation = 0.3f; r.baffle = 0.3f; r.glisse = 0.03f;
    });
    ajouter (3, M, "Piano électrique", [] (Reglages& r) {
        r.a = { fmDouce, 0.32f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCloche, 0.12f, 0.0f, 0.35f, 1, 0.0f, 3.0f };
        r.f1 = { passeBas, 1800.0f, 0.05f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.62f; r.saturation = 0.25f; r.espace = 0.5f; r.phaseZero = true;
        r.ondes[2] = { FormeOnde::sinus, false, p16, 4.6f, false };
        lier (r, sOnde3, cSouffle, 0.07f); // le tremolo
        r.a.octave = -1; r.b.octave = 0; r.phaseZero = true; r.duree = 0.58f;
    });
    ajouter (3, N, "Cordes soul", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.45f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.4f, 0.6f, 1, 0.0f, -5.0f };
        r.f1 = { passeBas, 2600.0f, 0.1f, 0.15f, 0.4f };
        r.geste = souffle; r.duree = 0.55f; r.saturation = 0.12f; r.espace = 0.7f;
        vibrato (r, 5.7f, 0.004f);
        calibrer (r, 0.794f);
        r.b.octave = 0; r.b.epaisseur = 0.5f; r.f1.coupure = 1500.0f; r.duree = 0.66f;
    });

    // --- 4. Prélude (arpèges)
    ajouter (4, B, "Violoncelle", [] (Reglages& r) {
        archetGrave (r, 0.52f);
    });
    ajouter (4, M, "Piano feutré", [] (Reglages& r) {
        pianoFeutre (r, 900.0f, 0.62f);
        r.a.octave = -1; r.b.octave = -1;
    });
    ajouter (4, N, "Piano feutré", [] (Reglages& r) {
        pianoFeutre (r, 800.0f, 0.64f);
    });

    // --- 5. Metal lent (doom)
    ajouter (5, B, "Basse fuzz", [] (Reglages& r) {
        basseMediator (r, 0.95f, 1400.0f);
        r.grave = 0.7f; r.baffle = 0.7f; r.geste = tenu;
    });
    ajouter (5, M, "Guitare doom", [] (Reglages& r) {
        guitareSaturee (r, 1.0f, 0.75f);
        r.a.octave = -1; r.b.octave = -2; r.f1.coupure = 2200.0f; r.glisse = 0.06f;
        vibrato (r, 4.6f, 0.012f);
    });
    ajouter (5, N, "Chœur sombre", [] (Reglages& r) {
        r.a = { voyelles, 0.12f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { voyelles, 0.05f, 0.3f, 0.8f, -1, 0.0f, 6.0f };
        r.bruit = 0.08f; r.bruitCouleur = 0.4f;
        r.f1 = { passeBas, 520.0f, 0.12f, 0.12f, 0.4f };
        r.geste = frotte; r.duree = 0.55f; r.saturation = 0.2f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::derive, true, p2mes, 1.0f, false };
        lier (r, sOnde1, cTimbre, 0.1f);
        calibrer (r, 0.564f);
    });

    // --- 6. Ambient
    ajouter (6, B, "Grave doux", [] (Reglages& r) {
        r.a = { fmDouce, 0.14f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.25f, 0.2f, 0.4f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 300.0f, 0.1f, 0.22f, 0.4f };
        r.geste = souffle; r.duree = 0.3f; r.saturation = 0.18f; r.glisse = 0.06f; r.accent = 0.3f;
        calibrer (r, 0.653f);
        r.duree = 0.45f; r.f1.coupure = 220.0f;
    });
    ajouter (6, M, "Cloche lointaine", [] (Reglages& r) {
        r.a = { fmCloche, 0.28f, 0.15f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { creuse, 0.7f, 0.2f, 0.35f, 0, 0.0f, 5.0f };
        r.f1 = { passeBas, 2400.0f, 0.1f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.58f; r.saturation = 0.08f; r.espace = 0.5f; r.accent = 0.3f;
        r.ondes[0] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cFormeA, 0.05f);
        r.a.octave = -1; r.duree = 0.72f;
    });
    ajouter (6, N, "Brume épaisse", [] (Reglages& r) {
        r.a = { voyelles, 0.3f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.45f, 0.5f, 0.7f, -1, 0.0f, 7.0f };
        r.bruit = 0.14f; r.bruitCouleur = 0.75f;
        r.f1 = { passeBas, 480.0f, 0.18f, 0.16f, 0.5f };
        r.geste = frotte; r.duree = 0.62f; r.saturation = 0.08f; r.espace = 0.66f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
        lier (r, sOnde2, cTimbre, 0.18f);
        lier (r, sPression, cEclat, 0.15f);
        calibrer (r, 0.620f);
        r.duree = 0.75f; r.f1.coupure = 380.0f; r.espace = 0.8f;
    });

    // --- 7. Ballade pop
    ajouter (7, B, "Basse ronde pop", [] (Reglages& r) {
        r.a = { fmDouce, 0.26f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.45f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 480.0f, 0.1f, 0.28f, 0.4f };
        r.geste = pince; r.duree = 0.56f; r.saturation = 0.28f; r.baffle = 0.3f;
    });
    ajouter (7, M, "Piano clair", [] (Reglages& r) {
        pianoFeutre (r, 1500.0f, 0.55f);
        r.a.octave = -1; r.b.octave = -1; r.a.forme = 0.5f;
    });
    ajouter (7, N, "Cordes douces", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.4f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.1f, 0.35f, 0.6f, -1, 0.0f, 5.0f };
        r.f1 = { passeBas, 1500.0f, 0.08f, 0.15f, 0.5f };
        r.geste = frotte; r.duree = 0.4f; r.saturation = 0.08f; r.espace = 0.65f;
        vibrato (r, 4.8f, 0.003f);
        calibrer (r, 0.738f);
        r.f1.coupure = 1200.0f; r.duree = 0.5f; r.espace = 0.7f;
    });

    // --- 8. Reggae (one drop)
    ajouter (8, B, "Basse dub", [] (Reglages& r) {
        r.a = { harmoniques, 0.22f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.35f;
        r.f1 = { passeBas, 230.0f, 0.15f, 0.12f, 0.3f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.25f; r.glisse = 0.03f; r.accent = 0.3f;
        calibrer (r, 0.597f);
    });
    ajouter (8, M, "Mélodica", [] (Reglages& r) {
        r.a = { harmoniques, 0.6f, 0.0f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { creuse, 0.1f, 0.0f, 0.6f, -1, 0.0f, 7.0f };
        r.bruit = 0.05f; r.bruitCouleur = 0.5f;
        r.f1 = { passeBas, 1500.0f, 0.06f, 0.12f, 0.5f };
        r.geste = souffle; r.duree = 0.22f; r.saturation = 0.15f; r.baffle = 0.35f; r.accent = 0.3f;
        vibrato (r, 5.0f, 0.003f);
        lier (r, sOnde3, cSouffle, 0.06f);
    });
    ajouter (8, N, "Orgue bulle", [] (Reglages& r) {
        r.a = { creuse, 0.2f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.1f, 0.0f, 0.7f, 1, 0.0f, 0.0f };
        r.f1 = { passeBas, 1100.0f, 0.2f, 0.25f, 0.4f };
        r.geste = pince; r.duree = 0.4f; r.saturation = 0.2f; r.espace = 0.4f; r.phaseZero = true;
        vibrato (r, 6.0f, 0.003f);
        calibrer (r, 0.961f);
    });

    // --- 9. Lo-fi hip-hop
    ajouter (9, B, "Basse feutrée", [] (Reglages& r) {
        r.a = { fmDouce, 0.16f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.2f, 0.0f, 0.4f, 0, 0.0f, -5.0f };
        r.f1 = { passeBas, 260.0f, 0.08f, 0.22f, 0.4f };
        r.geste = pince; r.duree = 0.55f; r.saturation = 0.38f; r.glisse = 0.03f;
    });
    ajouter (9, M, "Piano sur cassette", [] (Reglages& r) {
        r.a = { fmDouce, 0.28f, 0.1f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.2f, 0.2f, 0.5f, 0, 0.0f, -6.0f };
        r.bruit = 0.1f; r.bruitCouleur = 0.7f;
        r.f1 = { passeBas, 900.0f, 0.1f, 0.2f, 0.4f };
        r.geste = pince; r.duree = 0.65f; r.saturation = 0.4f; r.espace = 0.45f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 1.1f, false };
        lier (r, sOnde1, cHauteur, 0.007f); // la bande qui pleure
        r.a.octave = -1; r.b.octave = -1; r.duree = 0.55f;
    });
    ajouter (9, N, "Clavier sur cassette", [] (Reglages& r) {
        r.a = { fmDouce, 0.28f, 0.1f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.2f, 0.2f, 0.5f, 0, 0.0f, -6.0f };
        r.bruit = 0.1f; r.bruitCouleur = 0.7f;
        r.f1 = { passeBas, 900.0f, 0.1f, 0.2f, 0.4f };
        r.geste = pince; r.duree = 0.65f; r.saturation = 0.4f; r.espace = 0.45f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 1.1f, false };
        lier (r, sOnde1, cHauteur, 0.007f); // la bande qui pleure
    });

    // --- 10. Dub (steppers)
    ajouter (10, B, "Basse dub profonde", [] (Reglages& r) {
        r.a = { harmoniques, 0.22f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.35f;
        r.f1 = { passeBas, 230.0f, 0.15f, 0.12f, 0.3f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.25f; r.glisse = 0.03f; r.accent = 0.3f;
        calibrer (r, 0.597f);
        r.grave = 0.55f; r.f1.coupure = 170.0f; r.saturation = 0.35f;
    });
    ajouter (10, M, "Mélodica dub", [] (Reglages& r) {
        r.a = { harmoniques, 0.5f, 0.0f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { creuse, 0.14f, 0.1f, 0.6f, -1, 0.0f, 9.0f };
        r.bruit = 0.05f; r.bruitCouleur = 0.4f;
        r.f1 = { passeBas, 950.0f, 0.12f, 0.12f, 0.5f };
        r.geste = souffle; r.duree = 0.4f; r.saturation = 0.25f; r.baffle = 0.5f; r.espace = 0.65f;
        vibrato (r, 4.6f, 0.004f);
        r.ondes[1] = { FormeOnde::sinus, true, p4p, 1.0f, false };
        lier (r, sOnde2, cSouffle, 0.18f);
    });
    ajouter (10, N, "Accord dub", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.3f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.2f, 0.6f, 0, 0.0f, 7.0f };
        r.bruit = 0.12f; r.bruitCouleur = 0.5f;
        r.f1 = { passeBande, 650.0f, 0.3f, 0.18f, 0.3f };
        r.geste = tenu; r.duree = 0.65f; r.saturation = 0.3f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
        lier (r, sOnde2, cSouffle, -0.5f); // l'accord qui retombe toutes les croches pointees
        calibrer (r, 0.757f);
        r.f1.coupure = 480.0f; r.duree = 0.55f;
    });

    // --- 11. Trip-hop
    ajouter (11, B, "Basse poussiéreuse", [] (Reglages& r) {
        r.a = { harmoniques, 0.22f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.35f;
        r.f1 = { passeBas, 230.0f, 0.15f, 0.12f, 0.3f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.25f; r.glisse = 0.03f; r.accent = 0.3f;
        calibrer (r, 0.597f);
        r.saturation = 0.6f; r.f1.coupure = 260.0f; r.baffle = 0.4f;
    });
    ajouter (11, M, "Piano électrique usé", [] (Reglages& r) {
        r.a = { fmDouce, 0.32f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCloche, 0.12f, 0.0f, 0.35f, 1, 0.0f, 3.0f };
        r.f1 = { passeBas, 1800.0f, 0.05f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.62f; r.saturation = 0.25f; r.espace = 0.5f; r.phaseZero = true;
        r.ondes[2] = { FormeOnde::sinus, false, p16, 4.6f, false };
        lier (r, sOnde3, cSouffle, 0.07f); // le tremolo
        r.a.octave = -1; r.b.octave = 0; r.saturation = 0.45f; r.baffle = 0.6f; r.duree = 0.6f; r.phaseZero = true;
    });
    ajouter (11, N, "Nappe de velours", [] (Reglages& r) {
        r.a = { harmoniques, 0.5f, 0.5f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.35f, 0.4f, 0.7f, -1, 0.0f, 8.0f };
        r.bruit = 0.06f; r.bruitCouleur = 0.6f;
        r.f1 = { passeBas, 520.0f, 0.15f, 0.12f, 0.4f };
        r.geste = frotte; r.duree = 0.5f; r.saturation = 0.3f; r.baffle = 0.35f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 0.7f, false };
        lier (r, sOnde1, cHauteur, 0.006f);
        r.ondes[1] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde2, cCoupure1, 0.08f);
    });

    // --- 12. Blues
    ajouter (12, B, "Basse ronde", [] (Reglages& r) {
        r.a = { fmDouce, 0.2f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.3f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 380.0f, 0.1f, 0.28f, 0.5f };
        r.geste = pince; r.duree = 0.48f; r.saturation = 0.28f; r.glisse = 0.025f; r.accent = 0.4f;
        calibrer (r, 0.783f);
    });
    ajouter (12, M, "Guitare blues", [] (Reglages& r) {
        guitareSaturee (r, 0.6f, 0.52f);
        r.a.octave = -1; r.b.octave = -1; r.b.niveau = 0.3f; r.f1.coupure = 1800.0f; r.baffle = 0.8f; r.glisse = 0.03f;
        vibrato (r, 5.4f, 0.006f);
    });
    ajouter (12, N, "Orgue tournant", [] (Reglages& r) {
        orgue (r, 0.35f, 1.0f);
    });

    // --- 13. Hip-hop (boom bap)
    ajouter (13, B, "Basse boom bap", [] (Reglages& r) {
        r.a = { fmDouce, 0.2f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.3f, 0.0f, 0.4f, 0, 0.0f, 0.0f };
        r.grave = 0.25f;
        r.f1 = { passeBas, 340.0f, 0.1f, 0.26f, 0.4f };
        r.geste = pince; r.duree = 0.48f; r.saturation = 0.45f; r.glisse = 0.03f;
    });
    ajouter (13, M, "Sifflet west coast", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.0f, 0.8f, 1, 0.0f, 0.0f };
        r.b = { fmDouce, 0.05f, 0.0f, 0.8f, 1, 0.0f, 0.0f };
        r.f1 = { echelle, 1500.0f, 0.2f, 0.1f, 0.6f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.12f; r.glisse = 0.11f; r.modeGlisse = ModeGlisse::toujours;
        vibrato (r, 5.3f, 0.007f);
        calibrer (r, 0.727f);
        r.a.octave = 0; r.b.octave = 0; r.a.niveau *= 0.7f; r.f1.coupure = 900.0f; r.f1.resonance = 0.1f;
    });
    ajouter (13, N, "Clavier sur cassette", [] (Reglages& r) {
        r.a = { fmDouce, 0.28f, 0.1f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.2f, 0.2f, 0.5f, 0, 0.0f, -6.0f };
        r.bruit = 0.1f; r.bruitCouleur = 0.7f;
        r.f1 = { passeBas, 900.0f, 0.1f, 0.2f, 0.4f };
        r.geste = pince; r.duree = 0.65f; r.saturation = 0.4f; r.espace = 0.45f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 1.1f, false };
        lier (r, sOnde1, cHauteur, 0.007f); // la bande qui pleure
        r.f1.coupure = 1200.0f; r.duree = 0.55f;
    });

    // --- 14. Chillout et downtempo
    ajouter (14, B, "Grave doux", [] (Reglages& r) {
        r.a = { fmDouce, 0.14f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.25f, 0.2f, 0.4f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 300.0f, 0.1f, 0.22f, 0.4f };
        r.geste = souffle; r.duree = 0.3f; r.saturation = 0.18f; r.glisse = 0.06f; r.accent = 0.3f;
        calibrer (r, 0.653f);
    });
    ajouter (14, M, "Cloche de verre", [] (Reglages& r) {
        r.a = { fmCloche, 0.28f, 0.15f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { creuse, 0.7f, 0.2f, 0.35f, 0, 0.0f, 5.0f };
        r.f1 = { passeBas, 2400.0f, 0.1f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.58f; r.saturation = 0.08f; r.espace = 0.5f; r.accent = 0.3f;
        r.ondes[0] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cFormeA, 0.05f);
    });
    ajouter (14, N, "Brume", [] (Reglages& r) {
        r.a = { voyelles, 0.3f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.45f, 0.5f, 0.7f, -1, 0.0f, 7.0f };
        r.bruit = 0.14f; r.bruitCouleur = 0.75f;
        r.f1 = { passeBas, 480.0f, 0.18f, 0.16f, 0.5f };
        r.geste = frotte; r.duree = 0.62f; r.saturation = 0.08f; r.espace = 0.66f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
        lier (r, sOnde2, cTimbre, 0.18f);
        lier (r, sPression, cEclat, 0.15f);
        calibrer (r, 0.620f);
    });

    // --- 15. Reggaeton
    ajouter (15, B, "Basse dembow", [] (Reglages& r) {
        r.a = { fmDouce, 0.1f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 500.0f, 0.05f, 0.2f, 0.4f };
        r.geste = pince; r.duree = 0.6f; r.saturation = 0.42f; r.glisse = 0.09f; r.accent = 0.3f;
        calibrer (r, 0.649f);
        r.duree = 0.42f; r.glisse = 0.04f;
    });
    ajouter (15, M, "Pincé tropical", [] (Reglages& r) {
        r.a = { fmCloche, 0.12f, 0.0f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.4f, 0.12f, 0.45f, -1, 0.0f, 5.0f };
        r.f1 = { passeBas, 1100.0f, 0.1f, 0.4f, 0.6f };
        r.geste = pince; r.duree = 0.32f; r.saturation = 0.18f; r.espace = 0.6f; r.accent = 0.5f;
    });
    ajouter (15, N, "Accords pincés", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.4f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.4f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 480.0f, 0.25f, 0.55f, 0.6f };
        r.geste = pince; r.duree = 0.3f; r.saturation = 0.2f; r.espace = 0.55f; r.accent = 0.6f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.07f);
        r.phaseZero = false; r.espace = 0.65f; r.f1.balayage = 0.4f;
    });

    // --- 16. Classique
    ajouter (16, B, "Violoncelle", [] (Reglages& r) {
        archetGrave (r, 0.4f);
    });
    ajouter (16, M, "Flûte", [] (Reglages& r) {
        r.a = { fmDouce, 0.16f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.12f, 0.0f, 0.4f, 0, 0.0f, 3.0f };
        r.bruit = 0.22f; r.bruitCouleur = 0.6f;
        r.f1 = { passeBas, 2200.0f, 0.1f, 0.15f, 0.6f };
        r.geste = souffle; r.duree = 0.4f; r.saturation = 0.05f; r.glisse = 0.025f; r.accent = 0.3f;
        vibrato (r, 5.4f, 0.006f);
        calibrer (r, 0.954f);
        r.bruit = 0.05f;
    });
    ajouter (16, N, "Ensemble de cordes", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.4f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.1f, 0.35f, 0.6f, -1, 0.0f, 5.0f };
        r.f1 = { passeBas, 1500.0f, 0.08f, 0.15f, 0.5f };
        r.geste = frotte; r.duree = 0.4f; r.saturation = 0.08f; r.espace = 0.65f;
        vibrato (r, 4.8f, 0.003f);
        calibrer (r, 0.738f);
    });

    // --- 17. Folk
    ajouter (17, B, "Contrebasse folk", [] (Reglages& r) {
        r.a = { fmDouce, 0.3f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.25f; r.bruit = 0.05f; r.bruitCouleur = 0.3f;
        r.f1 = { passeBas, 420.0f, 0.12f, 0.3f, 0.4f };
        r.geste = pince; r.duree = 0.36f; r.saturation = 0.25f; r.accent = 0.35f;
    });
    ajouter (17, M, "Guitare pincée", [] (Reglages& r) {
        r.a = { harmoniques, 0.55f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmDouce, 0.35f, 0.0f, 0.5f, 0, 0.0f, 4.0f };
        r.f1 = { passeBas, 700.0f, 0.08f, 0.38f, 0.6f };
        r.geste = pince; r.duree = 0.34f; r.saturation = 0.1f; r.accent = 0.4f;
    });
    ajouter (17, N, "Harmonium", [] (Reglages& r) {
        r.a = { harmoniques, 0.6f, 0.12f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { creuse, 0.15f, 0.0f, 0.6f, 0, 0.0f, 7.0f };
        r.bruit = 0.08f; r.bruitCouleur = 0.55f;
        r.f1 = { passeBas, 1600.0f, 0.15f, 0.1f, 0.4f };
        r.geste = souffle; r.duree = 0.5f; r.saturation = 0.12f; r.espace = 0.45f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 0.6f, false };
        lier (r, sOnde1, cSouffle, 0.05f); // le soufflet n'est jamais tout a fait regulier
        calibrer (r, 0.954f);
    });

    // --- 18. Metal (6/8)
    ajouter (18, B, "Basse saturée", [] (Reglages& r) {
        basseMediator (r, 0.85f, 1500.0f);
        r.grave = 0.45f;
    });
    ajouter (18, M, "Guitare saturée", [] (Reglages& r) {
        guitareSaturee (r, 1.0f, 0.66f);
        r.a.octave = -1; r.glisse = 0.05f;
        vibrato (r, 5.2f, 0.010f);
    });
    ajouter (18, N, "Mur de guitares", [] (Reglages& r) {
        murDeGuitares (r, 0.9f);
    });

    // --- 19. Soul et funk
    ajouter (19, B, "Basse funk", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.5f, 0, 0.0f, 4.0f };
        r.f1 = { echelle, 230.0f, 0.55f, 0.58f, 0.4f };
        r.geste = frappe; r.duree = 0.45f; r.saturation = 0.3f; r.accent = 0.7f; r.glisse = 0.02f;
    });
    ajouter (19, M, "Clavinet", [] (Reglages& r) {
        r.a = { analogique, 0.72f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { harmoniques, 0.7f, 0.0f, 0.6f, -1, 0.0f, 4.0f };
        r.f1 = { passeBas, 900.0f, 0.18f, 0.42f, 0.5f };
        r.f2 = { passeHaut, 170.0f, 0.1f, 0.0f, 0.5f };
        r.routage = Routage::serie;
        r.geste = pince; r.duree = 0.26f; r.saturation = 0.4f; r.baffle = 0.55f; r.accent = 0.6f;
    });
    ajouter (19, N, "Cordes disco", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.45f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.4f, 0.6f, 1, 0.0f, -5.0f };
        r.f1 = { passeBas, 2600.0f, 0.1f, 0.15f, 0.4f };
        r.geste = souffle; r.duree = 0.55f; r.saturation = 0.12f; r.espace = 0.7f;
        vibrato (r, 5.7f, 0.004f);
        calibrer (r, 0.794f);
    });

    // --- 20. Country (boom-chicka)
    ajouter (20, B, "Contrebasse folk", [] (Reglages& r) {
        r.a = { fmDouce, 0.3f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.25f; r.bruit = 0.05f; r.bruitCouleur = 0.3f;
        r.f1 = { passeBas, 420.0f, 0.12f, 0.3f, 0.4f };
        r.geste = pince; r.duree = 0.36f; r.saturation = 0.25f; r.accent = 0.35f;
        r.duree = 0.3f;
    });
    ajouter (20, M, "Guitare métallique", [] (Reglages& r) {
        guitareSeche (r, 0.9f, 0.36f);
        r.a.octave = -1; r.b.octave = -1; r.baffle = 0.4f; r.saturation = 0.2f; r.glisse = 0.02f;
    });
    ajouter (20, N, "Guitare à cordes métal", [] (Reglages& r) {
        guitareSeche (r, 0.8f, 0.36f);
    });

    // --- 21. Pop rock
    ajouter (21, B, "Basse au médiator", [] (Reglages& r) {
        basseMediator (r, 0.55f, 900.0f);
    });
    ajouter (21, M, "Guitare crunch", [] (Reglages& r) {
        guitareSaturee (r, 0.72f, 0.58f);
        r.a.octave = -1; r.b.niveau = 0.4f; r.glisse = 0.03f;
        vibrato (r, 5.4f, 0.006f);
    });
    ajouter (21, N, "Orgue rock", [] (Reglages& r) {
        orgue (r, 0.55f, 0.7f);
        r.a.forme = 0.3f; r.f1.coupure = 2800.0f;
    });

    // --- 22. Afrobeat
    ajouter (22, B, "Basse afrobeat", [] (Reglages& r) {
        r.a = { fmDouce, 0.4f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.5f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 520.0f, 0.15f, 0.34f, 0.4f };
        r.geste = pince; r.duree = 0.36f; r.saturation = 0.4f; r.baffle = 0.4f; r.accent = 0.5f;
    });
    ajouter (22, M, "Orgue percussif", [] (Reglages& r) {
        orgue (r, 0.45f, 0.5f);
        r.a.octave = -1; r.b.octave = 0; r.geste = pince; r.duree = 0.42f;
    });
    ajouter (22, N, "Guitare étouffée", [] (Reglages& r) {
        guitareSeche (r, 0.6f, 0.3f);
        r.saturation = 0.55f; r.baffle = 0.6f; r.accent = 0.25f;
    });

    // --- 23. Pop synthé
    ajouter (23, B, "Basse synthwave", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.15f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.6f, 0, 0.0f, 6.0f };
        r.grave = 0.5f;
        r.f1 = { echelle, 260.0f, 0.3f, 0.5f, 0.4f };
        r.geste = frappe; r.duree = 0.55f; r.saturation = 0.4f;
        calibrer (r, 0.839f);
    });
    ajouter (23, M, "Lead années 80", [] (Reglages& r) {
        r.a = { analogique, 0.45f, 0.18f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.22f, 0.7f, -1, 0.0f, 7.0f };
        r.f1 = { echelle, 1100.0f, 0.12f, 0.3f, 0.6f };
        r.geste = tenu; r.duree = 0.66f; r.saturation = 0.22f; r.glisse = 0.045f; r.espace = 0.62f;
        vibrato (r, 5.2f, 0.004f);
        r.ondes[0] = { FormeOnde::sinus, false, p1mes, 0.6f, false };
        lier (r, sOnde1, cFormeA, 0.12f);
    });
    ajouter (23, N, "Nappe années 80", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.5f, 0.9f, 0, 0.0f, -4.0f };
        r.b = { analogique, 0.65f, 0.2f, 0.7f, 0, 0.0f, 6.0f };
        r.f1 = { echelle, 900.0f, 0.15f, 0.3f, 0.5f };
        r.geste = souffle; r.duree = 0.7f; r.saturation = 0.1f; r.espace = 0.62f;
        r.ondes[0] = { FormeOnde::sinus, false, p1mes, 0.45f, false };
        lier (r, sOnde1, cFormeB, 0.12f); // la largeur du carre qui respire
        r.ondes[1] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde2, cCoupure1, 0.05f);
        calibrer (r, 0.835f);
    });

    // --- 24. Country (train)
    ajouter (24, B, "Contrebasse folk", [] (Reglages& r) {
        r.a = { fmDouce, 0.3f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.25f; r.bruit = 0.05f; r.bruitCouleur = 0.3f;
        r.f1 = { passeBas, 420.0f, 0.12f, 0.3f, 0.4f };
        r.geste = pince; r.duree = 0.36f; r.saturation = 0.25f; r.accent = 0.35f;
        r.duree = 0.32f; r.f1.coupure = 480.0f;
    });
    ajouter (24, M, "Banjo", [] (Reglages& r) {
        guitareSeche (r, 1.0f, 0.32f);
        r.saturation = 0.5f; r.accent = 0.25f;
        r.f2 = { passeHaut, 220.0f, 0.1f, 0.0f, 0.5f }; r.routage = Routage::serie;
        r.f1.coupure = 1100.0f; r.baffle = 0.3f;
        r.a.octave = -1; r.b.octave = -1;
    });
    ajouter (24, N, "Guitare à cordes métal", [] (Reglages& r) {
        guitareSeche (r, 1.0f, 0.3f);
    });

    // --- 25. Blues rock
    ajouter (25, B, "Basse au médiator", [] (Reglages& r) {
        basseMediator (r, 0.5f, 700.0f);
    });
    ajouter (25, M, "Guitare saturée", [] (Reglages& r) {
        guitareSaturee (r, 0.82f, 0.6f);
        r.a.octave = -1; r.glisse = 0.035f; r.f1.coupure = 2400.0f;
        vibrato (r, 5.5f, 0.009f);
    });
    ajouter (25, N, "Guitare rythmique", [] (Reglages& r) {
        murDeGuitares (r, 0.5f);
        r.duree = 0.4f; r.a.epaisseur = 0.0f;
    });

    // --- 26. Deep house
    ajouter (26, B, "Basse organique", [] (Reglages& r) {
        r.a = { fmCreuse, 0.2f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.4f;
        r.f1 = { passeBas, 320.0f, 0.15f, 0.3f, 0.4f };
        r.geste = frappe; r.duree = 0.56f; r.saturation = 0.25f;
    });
    ajouter (26, M, "Orgue house", [] (Reglages& r) {
        orgue (r, 0.35f, 0.4f);
        r.a.octave = -1; r.b.octave = -1; r.geste = pince; r.duree = 0.38f; r.a.forme = 0.15f;
    });
    ajouter (26, N, "Accords profonds", [] (Reglages& r) {
        r.a = { fmDouce, 0.32f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCloche, 0.12f, 0.0f, 0.35f, 1, 0.0f, 3.0f };
        r.f1 = { passeBas, 1800.0f, 0.05f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.62f; r.saturation = 0.25f; r.espace = 0.5f; r.phaseZero = true;
        r.ondes[2] = { FormeOnde::sinus, false, p16, 4.6f, false };
        lier (r, sOnde3, cSouffle, 0.07f); // le tremolo
        r.a.epaisseur = 0.25f; r.espace = 0.7f; r.f1.coupure = 1300.0f; r.duree = 0.55f; r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false }; lier (r, sOnde1, cCoupure1, 0.1f);
    });

    // --- 27. Dub techno
    ajouter (27, B, "Grave pur", [] (Reglages& r) {
        r.a = { fmDouce, 0.08f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 200.0f, 0.1f, 0.15f, 0.4f };
        r.geste = frappe; r.duree = 0.6f; r.saturation = 0.35f;
    });
    ajouter (27, M, "Écho de dub", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.3f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.2f, 0.6f, 0, 0.0f, 7.0f };
        r.bruit = 0.12f; r.bruitCouleur = 0.5f;
        r.f1 = { passeBande, 650.0f, 0.3f, 0.18f, 0.3f };
        r.geste = tenu; r.duree = 0.65f; r.saturation = 0.3f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
        lier (r, sOnde2, cSouffle, -0.5f); // l'accord qui retombe toutes les croches pointees
        calibrer (r, 0.757f);
        r.a.octave = 0; r.geste = pince; r.duree = 0.4f; r.phaseZero = true;
    });
    ajouter (27, N, "Accord dub profond", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.3f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.2f, 0.6f, 0, 0.0f, 7.0f };
        r.bruit = 0.12f; r.bruitCouleur = 0.5f;
        r.f1 = { passeBande, 650.0f, 0.3f, 0.18f, 0.3f };
        r.geste = tenu; r.duree = 0.65f; r.saturation = 0.3f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
        lier (r, sOnde2, cSouffle, -0.5f); // l'accord qui retombe toutes les croches pointees
        calibrer (r, 0.757f);
        r.duree = 0.7f; r.f1.coupure = 560.0f; r.bruit = 0.12f;
    });

    // --- 28. Electro (house)
    ajouter (28, B, "Basse house", [] (Reglages& r) {
        r.a = { fmCreuse, 0.32f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.5f, 0, 0.0f, 0.0f };
        r.grave = 0.3f;
        r.f1 = { echelle, 380.0f, 0.2f, 0.4f, 0.5f };
        r.geste = frappe; r.duree = 0.52f; r.saturation = 0.25f;
        calibrer (r, 0.905f);
    });
    ajouter (28, M, "Piano house", [] (Reglages& r) {
        pianoFeutre (r, 2200.0f, 0.4f);
        r.a.octave = -1; r.b.octave = -1; r.a.forme = 0.65f; r.a.epaisseur = 0.12f; r.saturation = 0.3f; r.accent = 0.5f;
    });
    ajouter (28, N, "Nappe filtrée", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.55f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.25f, 0.4f, 0.6f, -1, 0.0f, 4.0f };
        r.f1 = { echelle, 650.0f, 0.35f, 0.2f, 0.4f };
        r.geste = tenu; r.duree = 0.6f; r.saturation = 0.18f; r.espace = 0.62f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p4, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.13f);
        lier (r, sOnde2, cSouffle, 0.18f); // creux sur le temps, plein sur le contretemps
        calibrer (r, 0.850f);
    });

    // --- 29. Bossa nova
    ajouter (29, B, "Contrebasse bossa", [] (Reglages& r) {
        r.a = { fmDouce, 0.45f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCreuse, 0.15f, 0.0f, 0.4f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 480.0f, 0.2f, 0.32f, 0.4f };
        r.geste = pince; r.duree = 0.38f; r.saturation = 0.2f; r.glisse = 0.02f; r.accent = 0.5f;
        calibrer (r, 0.998f);
        r.duree = 0.46f; r.a.forme = 0.34f; r.accent = 0.3f;
    });
    ajouter (29, M, "Guitare nylon", [] (Reglages& r) {
        guitareSeche (r, 0.2f, 0.42f);
        r.a.octave = -1; r.b.octave = -1; r.f1.coupure = 800.0f;
    });
    ajouter (29, N, "Guitare nylon", [] (Reglages& r) {
        guitareSeche (r, 0.15f, 0.4f);
    });

    // --- 30. Techno
    ajouter (30, B, "Basse roulante", [] (Reglages& r) {
        r.a = { analogique, 0.15f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.4f;
        r.f1 = { echelle, 210.0f, 0.38f, 0.4f, 0.3f };
        r.geste = frappe; r.duree = 0.46f; r.saturation = 0.55f;
        r.ondes[0] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.07f);
        calibrer (r, 0.664f);
        r.a.octave = -1; r.grave = 0.0f; r.saturation = 0.6f;
    });
    ajouter (30, M, "Séquence FM", [] (Reglages& r) {
        r.a = { fmCloche, 0.3f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.4f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 480.0f, 0.38f, 0.5f, 0.4f };
        r.geste = frappe; r.duree = 0.38f; r.saturation = 0.5f; r.accent = 0.7f;
        r.ondes[0] = { FormeOnde::hasard, true, p16, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        lier (r, sOnde1, cFormeA, 0.16f);
        lier (r, sOnde2, cCoupure1, 0.13f);
    });
    ajouter (30, N, "Accord dub", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.3f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.2f, 0.6f, 0, 0.0f, 7.0f };
        r.bruit = 0.12f; r.bruitCouleur = 0.5f;
        r.f1 = { passeBande, 650.0f, 0.3f, 0.18f, 0.3f };
        r.geste = tenu; r.duree = 0.65f; r.saturation = 0.3f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
        lier (r, sOnde2, cSouffle, -0.5f); // l'accord qui retombe toutes les croches pointees
        calibrer (r, 0.757f);
    });

    // --- 31. Techno roulante
    ajouter (31, B, "Basse sourde", [] (Reglages& r) {
        r.a = { analogique, 0.2f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 130.0f, 0.3f, 0.42f, 0.3f };
        r.geste = frappe; r.duree = 0.52f; r.saturation = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.05f);
    });
    ajouter (31, M, "Séquence hypnotique", [] (Reglages& r) {
        r.a = { fmCreuse, 0.34f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.0f, 0.4f, -1, 0.0f, 8.0f };
        r.f1 = { echelle, 380.0f, 0.55f, 0.36f, 0.3f };
        r.geste = frappe; r.duree = 0.4f; r.saturation = 0.55f; r.accent = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.08f);
        lier (r, sOnde2, cFormeA, 0.2f);
    });
    ajouter (31, N, "Bourdon", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.4f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { fmCreuse, 0.4f, 0.2f, 0.6f, 0, 0.0f, 6.0f };
        r.bruit = 0.1f; r.bruitCouleur = 0.3f;
        r.f1 = { echelle, 420.0f, 0.4f, 0.1f, 0.2f };
        r.geste = frotte; r.duree = 0.6f; r.saturation = 0.45f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.14f);
        lier (r, sOnde1, cFormeB, 0.2f);
    });

    // --- 32. Goa
    ajouter (32, B, "Basse goa", [] (Reglages& r) {
        bassePsy (r, 380.0f, 0.4f, 0.48f);
        r.f1.resonance = 0.34f;
    });
    ajouter (32, M, "Lead goa", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.12f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.5f, -1, 0.0f, 9.0f };
        r.f1 = { echelle, 700.0f, 0.66f, 0.42f, 0.5f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.5f; r.glisse = 0.05f; r.accent = 0.7f; r.espace = 0.6f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::hasard, true, p8, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.15f);
        lier (r, sOnde2, cResonance1, 0.14f);
    });
    ajouter (32, N, "Nappe orientale", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.5f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { voyelles, 0.4f, 0.3f, 0.7f, 0, 0.0f, 7.0f };
        r.f1 = { passeBande, 750.0f, 0.35f, 0.15f, 0.4f };
        r.geste = frotte; r.duree = 0.55f; r.saturation = 0.25f; r.espace = 0.75f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.16f);
        lier (r, sOnde2, cFormeB, 0.25f);
    });

    // --- 33. Metal
    ajouter (33, B, "Basse saturée", [] (Reglages& r) {
        basseMediator (r, 0.95f, 1800.0f);
        r.grave = 0.4f; r.baffle = 0.65f; r.duree = 0.42f;
    });
    ajouter (33, M, "Guitare solo", [] (Reglages& r) {
        guitareSaturee (r, 1.0f, 0.7f);
        r.a.octave = -1; r.glisse = 0.04f; r.f1.coupure = 4200.0f; r.f1.resonance = 0.2f;
        vibrato (r, 5.8f, 0.010f);
    });
    ajouter (33, N, "Chœur sombre", [] (Reglages& r) {
        r.a = { voyelles, 0.12f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { voyelles, 0.05f, 0.3f, 0.8f, -1, 0.0f, 6.0f };
        r.bruit = 0.08f; r.bruitCouleur = 0.4f;
        r.f1 = { passeBas, 520.0f, 0.12f, 0.12f, 0.4f };
        r.geste = frotte; r.duree = 0.55f; r.saturation = 0.2f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::derive, true, p2mes, 1.0f, false };
        lier (r, sOnde1, cTimbre, 0.1f);
        calibrer (r, 0.564f);
    });

    // --- 34. Jazz
    ajouter (34, B, "Contrebasse jazz", [] (Reglages& r) {
        r.a = { fmDouce, 0.38f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.15f, 0.0f, 0.6f, 0, 0.0f, 0.0f };
        r.bruit = 0.06f; r.bruitCouleur = 0.35f;
        r.f1 = { passeBas, 320.0f, 0.15f, 0.33f, 0.5f };
        r.geste = pince; r.duree = 0.52f; r.saturation = 0.1f; r.glisse = 0.03f; r.accent = 0.35f;
        calibrer (r, 0.946f);
    });
    ajouter (34, M, "Guitare jazz", [] (Reglages& r) {
        r.a = { fmDouce, 0.2f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { harmoniques, 0.45f, 0.0f, 0.55f, -1, 0.0f, 0.0f };
        r.f1 = { passeBas, 750.0f, 0.04f, 0.3f, 0.6f };
        r.geste = pince; r.duree = 0.42f; r.saturation = 0.18f; r.baffle = 0.5f; r.accent = 0.35f;
    });
    ajouter (34, N, "Piano électrique", [] (Reglages& r) {
        r.a = { fmDouce, 0.32f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCloche, 0.12f, 0.0f, 0.35f, 1, 0.0f, 3.0f };
        r.f1 = { passeBas, 1800.0f, 0.05f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.62f; r.saturation = 0.25f; r.espace = 0.5f; r.phaseZero = true;
        r.ondes[2] = { FormeOnde::sinus, false, p16, 4.6f, false };
        lier (r, sOnde3, cSouffle, 0.07f); // le tremolo
    });

    // --- 35. Trap
    ajouter (35, B, "Basse 808", [] (Reglages& r) {
        r.a = { fmDouce, 0.1f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 500.0f, 0.05f, 0.2f, 0.4f };
        r.geste = pince; r.duree = 0.6f; r.saturation = 0.42f; r.glisse = 0.09f; r.accent = 0.3f;
        calibrer (r, 0.649f);
        r.duree = 0.7f; r.saturation = 0.6f; r.glisse = 0.12f;
    });
    ajouter (35, M, "Cloche sombre", [] (Reglages& r) {
        r.a = { fmCloche, 0.22f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { fmDouce, 0.1f, 0.0f, 0.5f, -1, 0.0f, 6.0f };
        r.f1 = { passeBas, 1500.0f, 0.05f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.52f; r.saturation = 0.15f; r.accent = 0.3f; r.espace = 0.6f;
    });
    ajouter (35, N, "Chœur de nuit", [] (Reglages& r) {
        r.a = { voyelles, 0.12f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { voyelles, 0.05f, 0.3f, 0.8f, -1, 0.0f, 6.0f };
        r.bruit = 0.08f; r.bruitCouleur = 0.4f;
        r.f1 = { passeBas, 520.0f, 0.12f, 0.12f, 0.4f };
        r.geste = frotte; r.duree = 0.55f; r.saturation = 0.2f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::derive, true, p2mes, 1.0f, false };
        lier (r, sOnde1, cTimbre, 0.1f);
        calibrer (r, 0.564f);
        r.a.forme = 0.25f; r.f1.coupure = 700.0f; r.duree = 0.45f;
    });

    // --- 36. Ska
    ajouter (36, B, "Basse ska", [] (Reglages& r) {
        basseMediator (r, 0.35f, 650.0f);
        r.duree = 0.42f;
    });
    ajouter (36, M, "Cuivres ska", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.22f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.15f, 0.0f, 0.5f, -1, 0.0f, 5.0f };
        r.f1 = { echelle, 650.0f, 0.12f, 0.42f, 0.5f };
        r.geste = souffle; r.duree = 0.42f; r.saturation = 0.25f; r.espace = 0.5f;
        vibrato (r, 5.2f, 0.003f);
        r.a.octave = -1; r.b.octave = -1; r.b.fin = 9.0f; r.duree = 0.3f; r.f1.coupure = 900.0f; r.phaseZero = true;
    });
    ajouter (36, N, "Orgue de garage", [] (Reglages& r) {
        r.a = { creuse, 0.4f, 0.0f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.5f, 1, 0.0f, 3.0f };
        r.f1 = { passeBas, 2400.0f, 0.12f, 0.05f, 0.4f };
        r.geste = pince; r.duree = 0.34f; r.saturation = 0.4f; r.baffle = 0.5f; r.espace = 0.45f; r.phaseZero = true;
    });

    // --- 37. Psytrance
    ajouter (37, B, "Basse psy", [] (Reglages& r) {
        bassePsy (r, 300.0f, 0.35f, 0.5f);
    });
    ajouter (37, M, "Lead psy", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.34f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.55f, 0.0f, 0.6f, 0, 0.0f, 6.0f };
        r.f1 = { echelle, 850.0f, 0.5f, 0.4f, 0.5f };
        r.geste = tenu; r.duree = 0.55f; r.saturation = 0.55f; r.glisse = 0.07f; r.modeGlisse = ModeGlisse::toujours; r.accent = 0.6f; r.espace = 0.62f;
        r.ondes[0] = { FormeOnde::rampe, true, p16, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p2mes, 1.0f, false };
        r.ondes[2] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cSouffle, -0.32f); // le hachage a la double croche
        lier (r, sOnde2, cCoupure1, 0.13f);
        lier (r, sOnde3, cCoupure1, 0.08f);
    });
    ajouter (37, N, "Voix cosmiques", [] (Reglages& r) {
        r.a = { voyelles, 0.35f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.5f, 0.6f, -1, 0.0f, 8.0f };
        r.bruit = 0.1f; r.bruitCouleur = 0.8f;
        r.f1 = { passeBas, 700.0f, 0.2f, 0.18f, 0.5f };
        r.geste = frotte; r.duree = 0.5f; r.saturation = 0.12f; r.espace = 0.66f;
        r.ondes[0] = { FormeOnde::sinus, true, p2mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p2, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.11f);
        lier (r, sOnde2, cFormeA, 0.28f);
        lier (r, sPression, cEclat, 0.15f);
        calibrer (r, 0.583f);
    });

    // --- 38. Jazz valse
    ajouter (38, B, "Contrebasse jazz", [] (Reglages& r) {
        r.a = { fmDouce, 0.38f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.15f, 0.0f, 0.6f, 0, 0.0f, 0.0f };
        r.bruit = 0.06f; r.bruitCouleur = 0.35f;
        r.f1 = { passeBas, 320.0f, 0.15f, 0.33f, 0.5f };
        r.geste = pince; r.duree = 0.52f; r.saturation = 0.1f; r.glisse = 0.03f; r.accent = 0.35f;
        calibrer (r, 0.946f);
        r.duree = 0.6f;
    });
    ajouter (38, M, "Vibraphone", [] (Reglages& r) {
        vibraphone (r, 0.5f);
        r.a.forme = 0.16f;
    });
    ajouter (38, N, "Piano électrique", [] (Reglages& r) {
        r.a = { fmDouce, 0.32f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCloche, 0.12f, 0.0f, 0.35f, 1, 0.0f, 3.0f };
        r.f1 = { passeBas, 1800.0f, 0.05f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.62f; r.saturation = 0.25f; r.espace = 0.5f; r.phaseZero = true;
        r.ondes[2] = { FormeOnde::sinus, false, p16, 4.6f, false };
        lier (r, sOnde3, cSouffle, 0.07f); // le tremolo
        r.duree = 0.55f;
    });

    // --- 39. Dark psy
    ajouter (39, B, "Basse noire", [] (Reglages& r) {
        bassePsy (r, 210.0f, 0.6f, 0.44f);
        r.a.forme = 0.12f;
        r.ondes[0] = { FormeOnde::hasard, true, p16, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.05f);
    });
    ajouter (39, M, "Créature", [] (Reglages& r) {
        r.a = { fmCreuse, 0.55f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { resonance, 0.4f, 0.0f, 0.6f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 520.0f, 0.68f, 0.35f, 0.3f };
        r.geste = frappe; r.duree = 0.4f; r.saturation = 0.6f; r.accent = 0.8f; r.glisse = 0.04f;
        r.ondes[0] = { FormeOnde::hasard, true, p16, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p2, 1.0f, false };
        r.ondes[2] = { FormeOnde::rampe, true, p8p, 1.0f, false };
        lier (r, sOnde1, cFormeA, 0.3f);
        lier (r, sOnde2, cCoupure1, 0.2f);
        lier (r, sOnde3, cHauteur, 0.02f);
    });
    ajouter (39, N, "Forêt la nuit", [] (Reglages& r) {
        r.a = { voyelles, 0.15f, 0.4f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { fmCloche, 0.35f, 0.2f, 0.4f, 0, 0.0f, 11.0f };
        r.bruit = 0.14f; r.bruitCouleur = 0.45f;
        r.f1 = { passeBande, 420.0f, 0.45f, 0.12f, 0.3f };
        r.geste = frotte; r.duree = 0.6f; r.saturation = 0.35f; r.espace = 0.8f;
        r.ondes[0] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p2, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.22f);
        lier (r, sOnde2, cFormeA, 0.3f);
        lier (r, sOnde2, cHauteur, 0.01f);
    });

    // --- 40. Valse
    ajouter (40, B, "Pizzicato grave", [] (Reglages& r) {
        r.a = { harmoniques, 0.5f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmDouce, 0.3f, 0.0f, 0.6f, 0, 0.0f, 0.0f };
        r.bruit = 0.04f; r.bruitCouleur = 0.3f;
        r.f1 = { passeBas, 380.0f, 0.06f, 0.32f, 0.4f };
        r.geste = pince; r.duree = 0.36f; r.saturation = 0.1f; r.baffle = 0.3f; r.accent = 0.3f;
    });
    ajouter (40, M, "Clarinette", [] (Reglages& r) {
        r.a = { creuse, 0.0f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { fmCreuse, 0.14f, 0.0f, 0.5f, -1, 0.0f, 2.0f };
        r.bruit = 0.03f; r.bruitCouleur = 0.55f;
        r.f1 = { passeBas, 950.0f, 0.05f, 0.15f, 0.6f };
        r.geste = souffle; r.duree = 0.28f; r.saturation = 0.05f; r.glisse = 0.02f; r.accent = 0.3f;
        vibrato (r, 5.0f, 0.002f);
    });
    ajouter (40, N, "Pizzicato de cordes", [] (Reglages& r) {
        r.a = { harmoniques, 0.55f, 0.25f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmDouce, 0.25f, 0.0f, 0.5f, 0, 0.0f, 3.0f };
        r.f1 = { passeBas, 950.0f, 0.05f, 0.38f, 0.5f };
        r.geste = pince; r.duree = 0.26f; r.saturation = 0.08f; r.espace = 0.65f; r.phaseZero = true;
    });

    // --- 41. Drum and bass
    ajouter (41, B, "Basse reese", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.12f, 1.0f, 0, 0.0f, -9.0f };
        r.b = { analogique, 0.0f, 0.12f, 1.0f, 0, 0.0f, 11.0f };
        r.grave = 0.7f;
        r.f1 = { passeBas, 380.0f, 0.2f, 0.08f, 0.3f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.6f; r.glisse = 0.05f;
        r.ondes[0] = { FormeOnde::sinus, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.1f);
    });
    ajouter (41, M, "Voix hachée", [] (Reglages& r) {
        r.a = { voyelles, 0.35f, 0.15f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.3f, 0.2f, 0.35f, -1, 0.0f, 6.0f };
        r.f1 = { passeBas, 1600.0f, 0.1f, 0.2f, 0.5f };
        r.geste = pince; r.duree = 0.5f; r.saturation = 0.25f; r.glisse = 0.04f; r.espace = 0.65f;
        r.ondes[0] = { FormeOnde::hasard, true, p8, 1.0f, false };
        lier (r, sOnde1, cFormeA, 0.22f);
    });
    ajouter (41, N, "Nappe aérienne", [] (Reglages& r) {
        r.a = { voyelles, 0.3f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { harmoniques, 0.45f, 0.5f, 0.7f, -1, 0.0f, 7.0f };
        r.bruit = 0.14f; r.bruitCouleur = 0.75f;
        r.f1 = { passeBas, 480.0f, 0.18f, 0.16f, 0.5f };
        r.geste = frotte; r.duree = 0.62f; r.saturation = 0.08f; r.espace = 0.66f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
        lier (r, sOnde2, cTimbre, 0.18f);
        lier (r, sPression, cEclat, 0.15f);
        calibrer (r, 0.620f);
        r.b.octave = 0; r.f1.coupure = 900.0f; r.duree = 0.45f; r.espace = 0.8f;
    });

    // --- 42. Punk
    ajouter (42, B, "Basse au médiator", [] (Reglages& r) {
        basseMediator (r, 0.85f, 1500.0f);
        r.duree = 0.42f;
    });
    ajouter (42, M, "Guitare punk", [] (Reglages& r) {
        guitareSaturee (r, 0.92f, 0.5f);
        r.a.octave = -1; r.b = { analogique, 0.0f, 0.0f, 0.6f, -1, -5.0f, 0.0f }; // la quarte dessous : un accord de puissance
    });
    ajouter (42, N, "Mur de guitares", [] (Reglages& r) {
        murDeGuitares (r, 0.8f);
        r.duree = 0.45f;
    });

    // --- 43. Pop punk
    ajouter (43, B, "Basse au médiator", [] (Reglages& r) {
        basseMediator (r, 0.65f, 1200.0f);
        r.duree = 0.45f;
    });
    ajouter (43, M, "Guitare à l'octave", [] (Reglages& r) {
        guitareSaturee (r, 0.8f, 0.54f);
        r.a.octave = 0; r.b.octave = -1; r.b.niveau = 0.9f; r.f1.coupure = 2200.0f;
    });
    ajouter (43, N, "Mur de guitares", [] (Reglages& r) {
        murDeGuitares (r, 0.65f);
        r.duree = 0.5f;
    });

    // --- 44. Son et salsa (montuno)
    ajouter (44, B, "Basse tumbao", [] (Reglages& r) {
        r.a = { fmDouce, 0.45f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCreuse, 0.15f, 0.0f, 0.4f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 480.0f, 0.2f, 0.32f, 0.4f };
        r.geste = pince; r.duree = 0.38f; r.saturation = 0.2f; r.glisse = 0.02f; r.accent = 0.5f;
        calibrer (r, 0.998f);
    });
    ajouter (44, M, "Marimba", [] (Reglages& r) {
        r.a = { fmCloche, 0.14f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmDouce, 0.05f, 0.0f, 0.7f, 0, 0.0f, 0.0f };
        r.f1 = { passeBas, 1600.0f, 0.05f, 0.35f, 0.7f };
        r.geste = pince; r.duree = 0.24f; r.saturation = 0.08f; r.accent = 0.4f;
    });
    ajouter (44, N, "Section de cuivres", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.22f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.15f, 0.0f, 0.5f, -1, 0.0f, 5.0f };
        r.f1 = { echelle, 650.0f, 0.12f, 0.42f, 0.5f };
        r.geste = souffle; r.duree = 0.42f; r.saturation = 0.25f; r.espace = 0.5f;
        vibrato (r, 5.2f, 0.003f);
    });

    // --- 45. Hardcore
    ajouter (45, B, "Basse fuzz", [] (Reglages& r) {
        basseMediator (r, 1.0f, 2000.0f);
        r.grave = 0.3f; r.baffle = 0.75f; r.duree = 0.36f;
    });
    ajouter (45, M, "Guitare hardcore", [] (Reglages& r) {
        guitareSaturee (r, 1.0f, 0.42f);
        r.a.octave = -1; r.b = { analogique, 0.0f, 0.0f, 0.7f, -1, -5.0f, 0.0f }; r.f1.coupure = 4000.0f;
    });
    ajouter (45, N, "Mur de guitares", [] (Reglages& r) {
        murDeGuitares (r, 0.95f);
        r.duree = 0.36f;
    });

    // Les seize presets des styles prioritaires de Fx. D'ou viennent leurs reglages : NOTES.md, « Styles prioritaires ».
    // Les lignes de basse psy et tekno sonnent une octave sous la note ecrite, les melodies aussi : jamais percantes.
    // --- 46. Psychill
    ajouter (46, B, "Basse ronde et grave", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.0f, 0.8f, 0, 0.0f, 0.0f };
        r.grave = 0.75f;
        r.f1 = { echelle, 230.0f, 0.18f, 0.34f, 0.3f };
        r.geste = tenu; r.duree = 0.46f; r.saturation = 0.35f; r.glisse = 0.04f; r.accent = 0.35f;
    });
    ajouter (46, M, "Lead liquide", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.14f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { fmDouce, 0.22f, 0.1f, 0.5f, -1, 0.0f, 5.0f };
        r.f1 = { echelle, 780.0f, 0.34f, 0.22f, 0.5f };
        r.geste = souffle; r.duree = 0.58f; r.saturation = 0.28f; r.glisse = 0.09f; r.modeGlisse = ModeGlisse::toujours; r.espace = 0.7f;
        vibrato (r, 5.0f, 0.004f);
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.13f);
    });
    ajouter (46, N, "Nappe d'aurore", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.55f, 0.9f, 0, 0.0f, -4.0f };
        r.b = { voyelles, 0.34f, 0.4f, 0.6f, 0, 0.0f, 6.0f };
        r.bruit = 0.07f; r.bruitCouleur = 0.75f;
        r.f1 = { passeBas, 620.0f, 0.18f, 0.16f, 0.5f };
        r.geste = frotte; r.duree = 0.64f; r.saturation = 0.12f; r.espace = 0.8f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.15f);
        lier (r, sOnde2, cFormeB, 0.2f);
        lier (r, sPression, cEclat, 0.15f);
    });
    // --- 47. Psybient
    ajouter (47, B, "Bourdon des profondeurs", [] (Reglages& r) {
        r.a = { fmDouce, 0.1f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.1f, 0.35f, 0, 0.0f, 5.0f };
        r.grave = 0.4f;
        r.f1 = { passeBas, 270.0f, 0.14f, 0.12f, 0.3f };
        r.geste = souffle; r.duree = 0.56f; r.saturation = 0.3f; r.glisse = 0.08f; r.accent = 0.25f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.1f);
    });
    ajouter (47, M, "Cloche en orbite", [] (Reglages& r) {
        r.a = { fmCloche, 0.24f, 0.12f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.2f, 0.25f, -1, 0.0f, 7.0f };
        r.f1 = { passeBas, 1300.0f, 0.16f, 0.24f, 0.5f };
        r.geste = pince; r.duree = 0.74f; r.saturation = 0.1f; r.espace = 0.85f; r.accent = 0.3f;
        r.ondes[0] = { FormeOnde::derive, true, p2, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cFormeA, 0.1f);
        lier (r, sOnde2, cEspace, 0.15f); // elle tourne autour de la tete
    });
    ajouter (47, N, "Dérive spatiale", [] (Reglages& r) {
        r.a = { voyelles, 0.22f, 0.5f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.6f, 0.7f, -1, 0.0f, 8.0f };
        r.bruit = 0.14f; r.bruitCouleur = 0.7f;
        r.f1 = { passeBas, 430.0f, 0.28f, 0.12f, 0.4f };
        r.geste = frotte; r.duree = 0.74f; r.saturation = 0.14f; r.espace = 0.88f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p2, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.2f);
        lier (r, sOnde2, cFormeA, 0.25f);
        lier (r, sOnde2, cHauteur, 0.003f);
        lier (r, sPression, cEclat, 0.15f);
    });
    // --- 48. Chillgressive
    ajouter (48, B, "Basse roulante douce", [] (Reglages& r) {
        bassePsy (r, 230.0f, 0.3f, 0.5f);
        r.f1.resonance = 0.14f; r.grave = 0.0f;
    });
    ajouter (48, M, "Lead de brume", [] (Reglages& r) {
        r.a = { analogique, 0.5f, 0.16f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.3f, 0.5f, -1, 0.0f, 8.0f };
        r.f1 = { echelle, 720.0f, 0.3f, 0.28f, 0.5f };
        r.geste = tenu; r.duree = 0.6f; r.saturation = 0.3f; r.glisse = 0.07f; r.espace = 0.72f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.15f);
        lier (r, sOnde2, cSouffle, 0.14f);
        lier (r, sOnde1, cFormeA, 0.12f);
    });
    ajouter (48, N, "Nappe en vagues", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.6f, 1.0f, 0, 0.0f, -5.0f };
        r.b = { harmoniques, 0.4f, 0.4f, 0.6f, 0, 0.0f, 6.0f };
        r.f1 = { passeBas, 780.0f, 0.2f, 0.14f, 0.5f };
        r.geste = frotte; r.duree = 0.55f; r.saturation = 0.18f; r.espace = 0.8f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p4, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.15f);
        lier (r, sOnde2, cSouffle, 0.22f); // elle s'efface sous chaque kick
    });
    // --- 49. Psy progressive
    ajouter (49, B, "Basse progressive", [] (Reglages& r) {
        bassePsy (r, 260.0f, 0.42f, 0.53f);
        r.f1.resonance = 0.18f; r.accent = 0.55f;
    });
    ajouter (49, M, "Lead qui s'ouvre", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.3f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.1f, 0.5f, -1, 0.0f, 9.0f };
        r.f1 = { echelle, 640.0f, 0.46f, 0.3f, 0.5f };
        r.geste = tenu; r.duree = 0.6f; r.saturation = 0.45f; r.glisse = 0.06f; r.modeGlisse = ModeGlisse::toujours; r.accent = 0.55f; r.espace = 0.68f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.2f);  // le filtre met huit mesures a s'ouvrir et se refermer
        lier (r, sOnde2, cSouffle, -0.24f); // l'echo pointe
    });
    ajouter (49, N, "Nappe hypnotique", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.5f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { fmCreuse, 0.25f, 0.2f, 0.4f, 0, 0.0f, 7.0f };
        r.f1 = { echelle, 620.0f, 0.34f, 0.12f, 0.4f };
        r.geste = frotte; r.duree = 0.55f; r.saturation = 0.28f; r.espace = 0.76f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p4, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.18f);
        lier (r, sOnde2, cSouffle, 0.26f);
        lier (r, sOnde1, cFormeB, 0.2f);
    });
    // --- 50. Psy groovy (offbeat)
    ajouter (50, B, "Basse à contretemps", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.45f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 290.0f, 0.3f, 0.5f, 0.3f };
        r.geste = frappe; r.duree = 0.6f; r.saturation = 0.55f; r.accent = 0.55f;
    });
    ajouter (50, M, "Lead qui couine", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.1f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { resonance, 0.25f, 0.0f, 0.35f, -1, 0.0f, 4.0f };
        r.f1 = { echelle, 430.0f, 0.56f, 0.32f, 0.5f };
        r.geste = frappe; r.duree = 0.5f; r.saturation = 0.5f; r.glisse = 0.06f; r.modeGlisse = ModeGlisse::toujours; r.accent = 0.7f; r.espace = 0.6f;
        r.ondes[0] = { FormeOnde::sinus, true, p16, 1.0f, true };
        r.ondes[1] = { FormeOnde::sinus, true, p2mes, 1.0f, false };
        lier (r, sOnde1, cHauteur, 0.03f); // la hauteur qui se tord a la double croche
        lier (r, sOnde2, cCoupure1, 0.13f);
        lier (r, sOnde1, cFormeB, 0.2f);
    });
    ajouter (50, N, "Nappe qui rebondit", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.45f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.6f, 0.2f, 0.5f, 0, 0.0f, 7.0f };
        r.f1 = { echelle, 700.0f, 0.38f, 0.14f, 0.4f };
        r.geste = tenu; r.duree = 0.6f; r.saturation = 0.3f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::carre, true, p8, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.15f);
        lier (r, sOnde2, cSouffle, -0.24f); // elle joue sur le contretemps
    });
    // --- 51. Full-on
    ajouter (51, B, "Basse full-on", [] (Reglages& r) {
        bassePsy (r, 330.0f, 0.48f, 0.47f);
        r.f1.resonance = 0.28f; r.f1.balayage = 0.62f; r.accent = 0.6f;
    });
    ajouter (51, M, "Lead full-on", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.42f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.2f, 0.45f, 0, 0.0f, 7.0f };
        r.f1 = { echelle, 1000.0f, 0.48f, 0.42f, 0.5f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.55f; r.glisse = 0.045f; r.modeGlisse = ModeGlisse::toujours; r.accent = 0.65f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::rampe, true, p16, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde1, cSouffle, -0.24f);
        lier (r, sOnde2, cCoupure1, 0.15f);
        lier (r, sPression, cEclat, 0.2f);
    });
    ajouter (51, N, "Nappe de montée", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.7f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { voyelles, 0.4f, 0.3f, 0.5f, 0, 0.0f, 6.0f };
        r.bruit = 0.06f; r.bruitCouleur = 0.8f;
        r.f1 = { passeBas, 850.0f, 0.25f, 0.16f, 0.5f };
        r.geste = frotte; r.duree = 0.5f; r.saturation = 0.25f; r.espace = 0.8f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p4, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.17f);
        lier (r, sOnde2, cSouffle, 0.24f);
        lier (r, sOnde1, cFormeB, 0.2f);
    });
    // --- 52. Forest
    ajouter (52, B, "Basse de sous-bois", [] (Reglages& r) {
        bassePsy (r, 220.0f, 0.55f, 0.43f);
        r.b = { fmCreuse, 0.3f, 0.0f, 0.3f, -1, 0.0f, 0.0f };
        r.ondes[0] = { FormeOnde::derive, true, p4, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.05f);
    });
    ajouter (52, M, "Bestiole", [] (Reglages& r) {
        r.a = { resonance, 0.22f, 0.0f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { fmCreuse, 0.5f, 0.0f, 0.6f, -1, 0.0f, 9.0f };
        r.f1 = { passeBande, 440.0f, 0.42f, 0.26f, 0.4f };
        r.geste = frappe; r.duree = 0.46f; r.saturation = 0.5f; r.glisse = 0.08f; r.modeGlisse = ModeGlisse::toujours; r.accent = 0.7f; r.espace = 0.82f;
        r.ondes[0] = { FormeOnde::derive, true, p8, 1.0f, false };
        r.ondes[1] = { FormeOnde::hasard, true, p16t, 1.0f, false };
        lier (r, sOnde1, cHauteur, 0.05f); // un cri qui n'est jamais tout a fait une note
        lier (r, sOnde2, cCoupure1, 0.16f);
        lier (r, sOnde1, cFormeA, 0.3f);
    });
    ajouter (52, N, "Nuit humide", [] (Reglages& r) {
        r.a = { voyelles, 0.1f, 0.45f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { resonance, 0.3f, 0.2f, 0.5f, 0, 0.0f, 12.0f };
        r.bruit = 0.2f; r.bruitCouleur = 0.55f;
        r.f1 = { passeBande, 480.0f, 0.42f, 0.1f, 0.3f };
        r.geste = frotte; r.duree = 0.62f; r.saturation = 0.35f; r.espace = 0.86f;
        r.ondes[0] = { FormeOnde::derive, true, p2, 1.0f, false };
        r.ondes[1] = { FormeOnde::derive, true, p1mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.25f);
        lier (r, sOnde2, cFormeB, 0.35f);
        lier (r, sOnde2, cHauteur, 0.008f);
        lier (r, sOnde1, cBruit, 0.12f);
    });
    // --- 53. Hitech
    ajouter (53, B, "Basse éclair", [] (Reglages& r) {
        bassePsy (r, 340.0f, 0.55f, 0.36f);
        r.f1.resonance = 0.26f; r.f1.balayage = 0.6f; r.accent = 0.6f;
    });
    ajouter (53, M, "Laser tordu", [] (Reglages& r) {
        r.a = { fmCreuse, 0.45f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.0f, 0.5f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 680.0f, 0.6f, 0.45f, 0.4f };
        r.geste = frappe; r.duree = 0.32f; r.saturation = 0.6f; r.glisse = 0.03f; r.modeGlisse = ModeGlisse::toujours; r.accent = 0.8f; r.espace = 0.65f;
        r.ondes[0] = { FormeOnde::rampe, true, p16, 1.0f, true };
        r.ondes[1] = { FormeOnde::hasard, true, p16, 1.0f, false };
        lier (r, sOnde1, cHauteur, -0.12f); // chaque note tombe
        lier (r, sOnde2, cFormeA, 0.3f);
        lier (r, sOnde2, cCoupure1, 0.12f);
    });
    ajouter (53, N, "Machine qui respire", [] (Reglages& r) {
        r.a = { fmCreuse, 0.4f, 0.3f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { voyelles, 0.3f, 0.2f, 0.7f, 0, 0.0f, 9.0f };
        r.bruit = 0.1f; r.bruitCouleur = 0.6f;
        r.f1 = { echelle, 520.0f, 0.45f, 0.1f, 0.3f };
        r.geste = tenu; r.duree = 0.5f; r.saturation = 0.45f; r.espace = 0.75f;
        r.ondes[0] = { FormeOnde::hasard, true, p8, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p16, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.16f);
        lier (r, sOnde1, cFormeB, 0.3f);
        lier (r, sOnde2, cSouffle, -0.28f);
    });
    // --- 54. Mentalcore
    ajouter (54, B, "Basse mentale", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { fmCreuse, 0.35f, 0.0f, 0.5f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 240.0f, 0.34f, 0.46f, 0.2f };
        r.geste = frappe; r.duree = 0.5f; r.saturation = 0.78f; r.accent = 0.5f;
        r.ondes[0] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.06f);
    });
    ajouter (54, M, "Sirène mentale", [] (Reglages& r) {
        r.a = { analogique, 0.5f, 0.12f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { fmCreuse, 0.4f, 0.0f, 0.5f, -1, 0.0f, 11.0f };
        r.f1 = { echelle, 520.0f, 0.55f, 0.24f, 0.4f };
        r.geste = tenu; r.duree = 0.62f; r.saturation = 0.7f; r.glisse = 0.16f; r.modeGlisse = ModeGlisse::toujours; r.accent = 0.5f; r.espace = 0.75f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p8p, 1.0f, false };
        r.ondes[2] = { FormeOnde::sinus, true, p2, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.2f);
        lier (r, sOnde2, cSouffle, -0.26f);
        lier (r, sOnde3, cHauteur, 0.02f);
    });
    ajouter (54, N, "Vertige", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.35f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { fmCloche, 0.35f, 0.1f, 0.5f, 0, 0.0f, 14.0f };
        r.bruit = 0.14f; r.bruitCouleur = 0.35f;
        r.f1 = { echelle, 430.0f, 0.48f, 0.08f, 0.2f };
        r.geste = frotte; r.duree = 0.6f; r.saturation = 0.6f; r.espace = 0.8f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.22f);
        lier (r, sOnde2, cCoupure1, 0.07f);
        lier (r, sOnde1, cFormeB, 0.2f);
    });
    // --- 55. Acidcore
    ajouter (55, B, "Basse d'acier", [] (Reglages& r) {
        r.a = { analogique, 0.5f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 220.0f, 0.4f, 0.44f, 0.2f };
        r.geste = frappe; r.duree = 0.5f; r.saturation = 0.75f; r.accent = 0.55f;
    });
    ajouter (55, M, "303 hurlante", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 440.0f, 0.8f, 0.46f, 0.3f };
        r.geste = tenu; r.duree = 0.44f; r.saturation = 0.82f; r.baffle = 0.3f; r.accent = 0.9f; r.glisse = 0.06f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::hasard, true, p8, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.18f);
        lier (r, sOnde2, cBalayage1, 0.15f);
    });
    ajouter (55, N, "Nappe corrodée", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.4f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.4f, -1, 0.0f, 6.0f };
        r.f1 = { echelle, 460.0f, 0.62f, 0.12f, 0.3f };
        r.geste = frotte; r.duree = 0.5f; r.saturation = 0.6f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.2f);
        lier (r, sOnde2, cCoupure1, 0.06f);
    });
    // --- 56. Tribe
    ajouter (56, B, "Basse de mur", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { fmDouce, 0.35f, 0.0f, 0.7f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 260.0f, 0.36f, 0.52f, 0.3f };
        r.geste = frappe; r.duree = 0.48f; r.saturation = 0.68f; r.baffle = 0.2f; r.accent = 0.6f;
    });
    ajouter (56, M, "Lead de teuf", [] (Reglages& r) {
        r.a = { analogique, 0.5f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.1f, 0.6f, -1, 0.0f, 8.0f };
        r.f1 = { echelle, 700.0f, 0.5f, 0.44f, 0.4f };
        r.geste = frappe; r.duree = 0.44f; r.saturation = 0.62f; r.glisse = 0.05f; r.accent = 0.7f; r.espace = 0.6f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8t, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.16f);
        lier (r, sOnde2, cCoupure1, 0.06f);
    });
    ajouter (56, N, "Nappe de friche", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.45f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { voyelles, 0.2f, 0.2f, 0.6f, 0, 0.0f, 9.0f };
        r.bruit = 0.1f; r.bruitCouleur = 0.4f;
        r.f1 = { echelle, 520.0f, 0.34f, 0.1f, 0.3f };
        r.geste = frotte; r.duree = 0.56f; r.saturation = 0.45f; r.espace = 0.74f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::rampe, true, p4, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.2f);
        lier (r, sOnde2, cSouffle, 0.24f);
    });
    // --- 57. Disco
    ajouter (57, B, "Basse disco", [] (Reglages& r) {
        basseMediator (r, 0.28f, 620.0f);
        r.a.forme = 0.6f; r.duree = 0.42f; r.accent = 0.5f; r.glisse = 0.015f;
    });
    ajouter (57, M, "Violons disco", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.45f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.35f, 0.4f, 0, 0.0f, -6.0f };
        r.f1 = { passeBas, 1500.0f, 0.08f, 0.2f, 0.5f };
        r.geste = souffle; r.duree = 0.38f; r.saturation = 0.12f; r.glisse = 0.03f; r.espace = 0.72f; r.accent = 0.4f;
        vibrato (r, 5.6f, 0.005f);
    });
    ajouter (57, N, "Cordes tenues", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.5f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.4f, 0.5f, 1, 0.0f, -5.0f };
        r.f1 = { passeBas, 1700.0f, 0.08f, 0.14f, 0.4f };
        r.geste = souffle; r.duree = 0.6f; r.saturation = 0.1f; r.espace = 0.75f;
        vibrato (r, 5.5f, 0.004f);
        r.ondes[0] = { FormeOnde::sinus, false, p1mes, 0.6f, false };
        lier (r, sOnde1, cHauteur, 0.003f); // l'ensemble d'une machine a cordes
    });
    // --- 58. Synthwave
    ajouter (58, B, "Basse néon", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.12f, 1.0f, 0, 0.0f, -4.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.5f, 0, 0.0f, 6.0f };
        r.grave = 0.6f;
        r.f1 = { echelle, 230.0f, 0.26f, 0.48f, 0.4f };
        r.geste = frappe; r.duree = 0.5f; r.saturation = 0.42f; r.accent = 0.5f;
    });
    ajouter (58, M, "Lead de nuit", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.22f, 0.9f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.4f, 0.1f, 0.7f, -1, 0.0f, 8.0f };
        r.f1 = { echelle, 1050.0f, 0.18f, 0.26f, 0.6f };
        r.geste = tenu; r.duree = 0.68f; r.saturation = 0.3f; r.glisse = 0.06f; r.modeGlisse = ModeGlisse::toujours; r.espace = 0.7f; r.accent = 0.4f;
        vibrato (r, 5.4f, 0.006f);
        r.ondes[0] = { FormeOnde::sinus, false, p1mes, 0.5f, false };
        lier (r, sOnde1, cFormeB, 0.15f);
    });
    ajouter (58, N, "Nappe VHS", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.5f, 0.9f, 0, 0.0f, -5.0f };
        r.b = { analogique, 0.6f, 0.2f, 0.7f, 0, 0.0f, 7.0f };
        r.bruit = 0.04f; r.bruitCouleur = 0.7f;
        r.f1 = { echelle, 760.0f, 0.12f, 0.24f, 0.5f };
        r.geste = souffle; r.duree = 0.74f; r.saturation = 0.2f; r.espace = 0.75f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 1.2f, false };
        r.ondes[1] = { FormeOnde::sinus, false, p1mes, 0.4f, false };
        lier (r, sOnde1, cHauteur, 0.007f); // la bande qui pleure
        lier (r, sOnde2, cFormeB, 0.14f);
    });
    // --- 59. Cloud rap
    ajouter (59, B, "808 vaporeuse", [] (Reglages& r) {
        r.a = { fmDouce, 0.2f, 0.0f, 1.0f, 0, 0.0f, 0.0f };
        r.grave = 0.5f;
        r.f1 = { passeBas, 420.0f, 0.08f, 0.25f, 0.4f };
        r.geste = pince; r.duree = 0.78f; r.saturation = 0.6f; r.glisse = 0.09f; r.accent = 0.35f;
    });
    ajouter (59, M, "Cloche dans le brouillard", [] (Reglages& r) {
        r.a = { fmCloche, 0.12f, 0.16f, 1.0f, -1, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.5f, 0.3f, -1, 0.0f, 6.0f };
        r.f1 = { passeBas, 1250.0f, 0.08f, 0.18f, 0.5f };
        r.geste = pince; r.duree = 0.7f; r.saturation = 0.18f; r.espace = 0.86f; r.accent = 0.25f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 0.8f, false };
        lier (r, sOnde1, cHauteur, 0.005f);
    });
    ajouter (59, N, "Chœur de coton", [] (Reglages& r) {
        r.a = { voyelles, 0.22f, 0.5f, 0.9f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.0f, 0.7f, 0.45f, 0, 0.0f, 7.0f };
        r.bruit = 0.07f; r.bruitCouleur = 0.8f;
        r.f1 = { passeBas, 480.0f, 0.1f, 0.12f, 0.5f };
        r.geste = frotte; r.duree = 0.7f; r.saturation = 0.14f; r.espace = 0.9f;
        r.ondes[0] = { FormeOnde::derive, false, p1mes, 0.6f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde1, cHauteur, 0.006f);
        lier (r, sOnde2, cCoupure1, 0.1f);
        lier (r, sPression, cEclat, 0.15f);
    });
    // --- 60. Post-rock
    ajouter (60, B, "Basse qui porte", [] (Reglages& r) {
        basseMediator (r, 0.42f, 560.0f);
        r.duree = 0.66f; r.accent = 0.3f; r.glisse = 0.02f;
    });
    ajouter (60, M, "Guitare qui tient", [] (Reglages& r) {
        guitareSaturee (r, 0.42f, 0.6f);
        r.a.octave = -1; r.a.epaisseur = 0.14f; r.b.niveau = 0.3f; r.f1.coupure = 1150.0f;
        r.geste = frotte; r.glisse = 0.07f; r.modeGlisse = ModeGlisse::toujours; r.espace = 0.82f;
        vibrato (r, 4.8f, 0.006f);
    });
    ajouter (60, N, "Guitares au loin", [] (Reglages& r) {
        murDeGuitares (r, 0.4f);
        r.geste = frotte; r.duree = 0.62f; r.f1.coupure = 1150.0f; r.a.epaisseur = 0.4f; r.espace = 0.88f; r.bruit = 0.05f; r.bruitCouleur = 0.6f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.1f);
    });
    // --- 61. Rock psyche
    ajouter (61, B, "Basse à fuzz", [] (Reglages& r) {
        basseMediator (r, 0.72f, 720.0f);
        r.a = { analogique, 0.4f, 0.0f, 0.8f, 0, 0.0f, 0.0f }; r.baffle = 0.7f; r.duree = 0.54f;
    });
    ajouter (61, M, "Guitare à pédale wah", [] (Reglages& r) {
        guitareSaturee (r, 0.8f, 0.62f);
        r.a.octave = -1; r.f1 = { passeBande, 640.0f, 0.4f, 0.1f, 0.3f }; r.b.niveau = 0.4f;
        r.glisse = 0.035f; r.espace = 0.66f; r.accent = 0.55f;
        vibrato (r, 5.4f, 0.007f);
        r.ondes[0] = { FormeOnde::sinus, true, p2, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.13f); // le pied sur la pedale
    });
    ajouter (61, N, "Orgue tournant", [] (Reglages& r) {
        orgue (r, 0.45f, 2.2f);
        r.a.forme = 0.28f; r.f1.coupure = 1900.0f; r.espace = 0.72f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        lier (r, sOnde1, cFormeB, 0.12f);
    });

    // --- 62. Acid
    ajouter (nombreDePresets, B, "Acid en scie", [] (Reglages& r) {
        r.geste = tenu; r.duree = 0.45f; r.saturation = 0.62f; r.accent = 0.8f; r.glisse = 0.06f;
        r.f1 = { echelle, 330.0f, 0.84f, 0.45f, 0.2f };
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.12f);
        calibrer (r, 0.375f);
    });
    ajouter (nombreDePresets, M, "Acid en carré", [] (Reglages& r) {
        r.a = { analogique, 0.5f, 0.0f, 1.0f, -1, 0.0f, 0.0f };
        r.f1 = { echelle, 420.0f, 0.86f, 0.5f, 0.3f };
        r.geste = tenu; r.duree = 0.42f; r.saturation = 0.6f; r.accent = 0.85f; r.glisse = 0.06f;
        r.ondes[0] = { FormeOnde::sinus, true, p8mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::hasard, true, p8, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.15f);
        lier (r, sOnde2, cBalayage1, 0.15f);
    });
    ajouter (nombreDePresets, N, "Nappe acide", [] (Reglages& r) {
        r.a = { analogique, 0.0f, 0.35f, 1.0f, 0, 0.0f, 0.0f };
        r.b = { analogique, 0.5f, 0.0f, 0.4f, -1, 0.0f, 5.0f };
        r.f1 = { echelle, 550.0f, 0.66f, 0.3f, 0.3f };
        r.geste = tenu; r.duree = 0.7f; r.saturation = 0.3f; r.espace = 0.7f;
        r.ondes[0] = { FormeOnde::sinus, true, p4mes, 1.0f, false };
        r.ondes[1] = { FormeOnde::sinus, true, p8p, 1.0f, false };
        lier (r, sOnde1, cCoupure1, 0.14f);
        lier (r, sOnde2, cCoupure1, 0.05f);
        calibrer (r, 0.575f);
    });

    ajouterLesVoix (s);
    return s;
}
} // namespace detail

/** Tous les sons, ranges par preset : d'abord Basse, Melodie, Nappe, puis Accords, Arpege,
    Contrechant, puis Batterie, puis FX. Fabriques au premier appel : jamais depuis le fil audio. */
inline const std::vector<SonUsine>& sonsDUsine()
{
    static const std::vector<SonUsine> sons = detail::fabriquer();
    return sons;
}

/** Le numero d'un preset par son identifiant, 0 s'il est inconnu. */
inline int numeroDuPreset (const char* id) noexcept
{
    for (int n = 1; n <= nombreDePresets; ++n)
        if (std::strcmp (preset (n).id, id) == 0)
            return n;
    return 0;
}

/** Le rang du son d'un preset pour un role, -1 si le preset n'en a pas pour ce role (Libre) ou s'il est inconnu. */
inline int rangDuSon (int numero, Role role) noexcept
{
    const auto& tous = sonsDUsine();
    for (size_t i = 0; i < tous.size(); ++i)
        if (tous[i].preset == numero && tous[i].role == role)
            return static_cast<int> (i);
    return -1;
}

/** Le rang d'un son par son identifiant (ceux de la 0.5.0 compris), -1 s'il est inconnu. */
inline int rangDuSon (const char* id)
{
    const std::string voulu (id);
    const auto chercher = [] (const std::string& nom)
    {
        const auto& tous = sonsDUsine();
        for (size_t i = 0; i < tous.size(); ++i)
            if (tous[i].id == nom)
                return static_cast<int> (i);
        return -1;
    };
    if (const int rang = chercher (voulu); rang >= 0)
        return rang;
    for (const auto& ancien : jeuxAnciens)
        if (const std::string debut = std::string ("humus-") + ancien.id + "-"; voulu.compare (0, debut.size(), debut) == 0)
            return chercher (std::string ("humus-") + preset (ancien.preset).id + "-" + voulu.substr (debut.size()));
    return -1;
}
} // namespace humus
