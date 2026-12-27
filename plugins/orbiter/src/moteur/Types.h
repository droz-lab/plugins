// Types communs du moteur du generateur. C++ pur.
#pragma once

#include <array>
#include <cstdint>

namespace gen
{
/** Les roles (l'ordre est celui du parametre `role` : ne jamais le changer, ajouter au bout). 0.3 : les 8 premiers ;
    0.5 : acid, percs synthe, ear candy FX, transitions (moteurs de libs/droz_gen et FX de Compost). */
enum class Role : int { sub = 0, basse, drone, pad, accords, arpege, lead, contrechant, acid, percs, earcandy, transitions };
constexpr int nbRoles = 12;

/** Le bus de Cosmogony suivi par defaut (0 = bus 1). */
constexpr int busDefaut (Role r) noexcept
{
    switch (r)
    {
        case Role::sub: case Role::basse: return 1;
        case Role::drone: case Role::pad: return 4;
        case Role::accords: case Role::arpege: return 5;
        case Role::lead: case Role::contrechant: case Role::acid: return 6;
        case Role::percs: return 3;
        case Role::earcandy: case Role::transitions: return 7;
    }
    return 1;
}

/** Moteurs de la 0.3. */
enum class Moteur : int { compost = 0, markov };

/** Styles de depart (ordre du parametre `style`, 0 = suit Cosmogony). */
enum class Style : int { suit = 0, ambient, dubTechno, tech, dubstep, idm, folktronica,
                         // 0.19 (a la fin : l'ordre du parametre « style » ne change pas)
                         tripHop, deepDubstep, electro, downtempo, organicHouse, psytrance, drumBass, acidHouse,
                         lofi, afroHouse, ukBass, riddim, glitchHop, futureGarage };
constexpr int nbStyles = 21;

/** Une note brute (hauteur MIDI absolue), en noires depuis le debut du cycle. hauteur -1 : pas de note, seulement les
    CC (une rafale). ccA, ccB : valeur (0-127) envoyee avec l'attaque sur les CC `cc_a` et `cc_b`, -1 aucune. fixe : la
    hauteur ne suit pas la grille (frappes de transitions, bruits). groupe : l'objet (ear candy) dont elle fait partie. */
struct Note
{
    double debut = 0.0, fin = 0.0;
    int16_t hauteur = 60;
    uint8_t force = 90;
    int8_t ccA = -1, ccB = -1;
    uint8_t fixe = 0;
    uint16_t groupe = 0;
};

/** Une note de l'idee, ecrite en fonction de l'accord sous elle : `pas` notes de gamme au-dessus de la fondamentale
    (octaves comprises), plus un ecart chromatique. La meme idee se rejoue juste sur n'importe quelle grille. */
struct NoteFonction
{
    double debut = 0.0, fin = 0.0; // en noires depuis le debut du cycle
    int16_t pas = 0;
    int8_t reste = 0;
    uint8_t force = 90;
    int16_t hauteurOrigine = 60;   // pour garder le registre a la re-realisation
    uint8_t poids = 0;             // 0 = note de structure (temps fort, accord), plus = ornement (part la premiere)
    int8_t ccA = -1, ccB = -1;     // CC avec l'attaque (voir Note)
    uint8_t fixe = 0;              // hauteur absolue (hauteurOrigine), -1 = CC seuls
    uint16_t groupe = 0;           // objet d'ear candy (0 = aucun)
    uint8_t liee = 0;              // 0.21 : liee par-dessus la barre (pas coupee a la fin de sa case)
};

constexpr int maxNotes = 2048;

/** Les reglages propres a un role (repris des reglages de Compost ; -1 = selon le jeu choisi). */
struct ReglagesRole
{
    // Sub, basse
    int subdivision = 0;      // 0 selon le jeu, 1 noires, 2 croches, 3 doubles croches, 4 triolets de croches
    int approche = 0;         // 0 selon le jeu, 1 aucune, 2 diatonique, 3 chromatique
    // Drone, pad
    int voix = 0;             // 0 selon le jeu, sinon 3 a 6
    int ouverture = 0;        // 0 selon le jeu, 1 serree, 2 ouverte, 3 large
    int rejeu = 0;            // 0 selon le jeu, 1 tenue, 2 par accord, 3 par mesure
    int place = 0;            // 0 autour, 1 dessus
    // Accords
    bool quatreSons = false;  // septiemes
    bool avecBasse = false;   // garder la voix grave (sinon le role Basse la joue)
    // Arpege
    int arpVitesse = 3;       // 0 1/4, 1 1/8, 2 1/8 triolet, 3 1/16, 4 1/16 triolet, 5 1/32
    int arpOctaves = 2;       // 1 a 4
    float arpGate = 0.8f;     // part du pas (0,1 a 1,5)
    int arpRedemarrage = 3;   // 0 accord, 1 mesure, 2 continu, 3 proche
    // Lead (et la melodie sous le contrechant)
    int melForme = 0;         // 0 selon le jeu, puis egale, ab, aaba, abac, periode, sentence, melangee
    int melPhrase = 0;        // 0 la grille, sinon 1, 2, 4 ou 8 mesures
    int melAmbitus = 12;      // 11 a 24 demi-tons
    float melOrnements = 0.2f;
    float melPassage = 0.3f;
    bool melLiees = false;
    // Contrechant
    int contrePlace = 0;      // 0 dessous, 1 dessus
    float contreContraire = 0.6f;
    int reponseMax = 4;       // jeu Reponse, phrase « la grille » : mesures au plus (8 dans un projet d'avant la 0.13)
    // Acid (0.5)
    float acidSilences = 0.5f; // 0 roule, 0,5 comme le corpus, 1 plein de trous
    float acidSlides = 0.5f;
    float acidAccents = 0.5f;
    int acidLongueur = 0;      // 0 une mesure, 1 deux mesures
    // Percs synthe (0.5)
    int percCouleur = 0;       // 0 pluck, 1 bois et peau, 2 bruit
    bool percEvite = true;     // laisse les temps (kick, caisse claire)
    // Ear candy (0.5)
    float rarete = 0.6f;       // 0 un objet par mesure, 1 un toutes les 16 mesures
    // Transitions (0.5)
    bool transFins = true;     // un petit passage en fin de grille (coup inverse, bruit montant)
    // Phrase (0.21) : sub, basse, pad, accords, arpege
    int planPhrase = 1;        // 0 aucun (la cellule se repete), 1 AAAB, 2 AAAB AAAC, 3 ABAC
    float liaisons = 0.3f;     // part des barres ou la note tenue passe sur l'accord suivant
};

/** Le detail de Vie : une dose par sorte de variation (0 a 1), multipliee par le potard Vie. */
struct ReglagesVie
{
    float silences = 0.5f, ornements = 0.3f, tonales = 0.5f, rythme = 0.2f, velocite = 0.3f, humain = 0.0f, longueur = 0.0f;
    int evolution = 4;        // cycles du groupe A A B A (0 : pas d'evolution, la meme variation chaque tour)
    float memoire = 0.0f;     // 0 : variations neuves a chaque groupe ; 1 : les memes reviennent a chaque groupe
};

/** La table que lit le fil audio : taille fixe, copiable telle quelle. */
struct Table
{
    int nb = 0;
    double cycle = 16.0;          // longueur en noires (la grille)
    uint32_t version = 0;
    std::array<Note, maxNotes> notes {};
};
} // namespace gen
