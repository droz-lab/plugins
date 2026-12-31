#pragma once

#include <array>

#include "compost/accords.h"
#include "compost/fx.h"
#include "compost/groove.h"
#include "compost/messages.h"
#include "compost/lignes.h"
#include "compost/modulation.h"
#include "compost/ornements.h"
#include "compost/progression.h"
#include "compost/retouche.h"
#include "compost/savoir.h"
#include "compost/voix.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Recette, composition et exports (paliers/PALIER-1.md, modules 10 et 11 ; regles recette-* et export-*).
//
// Une recette est un fichier JSON lisible (format : savoir/FORMAT.md, "La recette"). Elle dit la tonique,
// le mode, le style, la graine, les sections et la conduite des voix. Le moteur en tire une composition :
// une progression par section (un cycle d'accords repete pour remplir la section), puis une realisation a
// plusieurs voix de la piece entiere. Les exports en font un fichier MIDI et une partition MusicXML.
//
// Meme recette, meme graine, meme base, meme version du moteur : memes fichiers, a l'octet (regle
// export-deterministe, verifiee par les fichiers de reference de recettes/reference/).
namespace compost
{
struct SectionRecette
{
    std::string nom;
    int mesures = 0;
    // Le cycle d'accords : des chiffrages classiques ou "?" (libre). Vide : "auto", "accords" cases libres.
    std::vector<std::string> progression;
    int accords = 0;                   // longueur du cycle en "auto" ; 0 = toute la section
    double surprise = 0.5;
    std::vector<std::string> emprunts;
    // Etape AE (regle forme-profil) : la partie de la forme (compost::partiesConnues ; absente : le nom de la section
    // s'il en est une, sinon "boucle") et son energie de 0 a 1 (-1 : celle du profil). Ne servent qu'avec "tension".
    std::string partie = "boucle";
    double energie = -1.0;
    // Etape AI (regles modulation-*) : "modulation": { "depuis": { "tonique", "mode" }, "passage", "retour" }. La section
    // est dans le ton de la recette et vient du ton "depuis" (le ton principal du morceau) : ses cases de passage
    // (pivot ou dominante du nouveau ton a l'entree, dominante du ton principal en derniere case) remplacent ce que la
    // section ecrit a leur place. Absent : comme avant, a l'octet.
    bool module = false;
    Tonalite depuis;
    Passage passage = Passage::pivot;
    bool retour = true;                 // defaut : vrai, sauf passage "directe"
    std::vector<std::string> passages;  // calculees a la lecture : un chiffrage par case du cycle, "" hors passage (et
                                        // hors des cases "garder" : rangs depuis 1 dont l'accord ecrit l'emporte)
};

enum class Pistes
{
    une,  // une piste "Harmonie", toutes les voix, canal 1
    voix  // une piste par voix, canal = rang de la voix + 1
};

// Sorties combinables (paliers/PALIER-4.md 8.4, reponse 7 de Fx du 03/12 ; regle export-sorties).
enum class Sorties
{
    roles,        // par role : Basse 1, Accords 2 (toutes leurs voix), Arpege 3, Melodie 4 (la table d'avant)
    unCanal,      // tout dans une piste, canal 1 ; deux notes de meme hauteur qui se chevauchent n'en font qu'une
    voixSeparees  // tout separe en voix monophoniques : Basse, chaque voix d'accord, Arpege, Melodie, chacune son canal
};

// Une sortie de la table : le nom de la piste, son canal (0 = canal 1), le role et la voix d'accord (-1 : tout le role).
struct SortieMidi
{
    std::string nom;
    int canal = 0;
    std::string role; // "basse", "accords", "arpege", "melodie", "batterie" (canal 10), "tout"
    int voix = -1;    // rang de la voix d'accord (0 = la plus grave des voix d'accord), -1 : toutes
};

struct Recette
{
    std::string titre = "Compost";
    std::string tonique;
    std::string mode;
    std::string style;                 // identifiant d'un profil de style
    // Facultatif (regle style-ponderation) : (identifiant de profil, poids). Non vide : le modele est le melange de ces
    // styles ; "style" garde la theorie (fonctions). Vide : le modele de "style", comme avant.
    std::vector<std::pair<std::string, double>> styles;
    int tempo = 120;                   // noires par minute
    std::uint64_t graine = 0;
    int temps = 4;                     // mesure a temps/4 : 2, 3 ou 4 ; avec mesureNum, les temps de la grille (ci-dessous)
    // Etape AL (regle batterie-mesures) : une mesure ecrite autrement que 2/4, 3/4, 4/4 ("mesure": "5/4", "6/8", "7/8",
    // "12/8"). 0 : la mesure est temps/4, comme avant. Sinon toute la piece se compose sur une grille de "temps" noires
    // (5/4 : 5 ; 6/8 : 2 temps, la noire pointee ; 12/8 : 4 ; 7/8 : 4, etire) et l'export la joue a la duree reelle de la
    // mesure (facteurMesure) ; la batterie se lit dans sa vraie mesure (compost/batterie.h).
    int mesureNum = 0;
    int mesureDen = 4;
    int accordsParMesure = 1;          // rythme harmonique : 1, ou 2 si temps est pair
    std::string motif;                 // jeu d'accords (savoir/motifs/) ; vide = plaque, l'export d'avant a l'octet
    int sons = 3;
    bool departTonique = true;
    bool boucle = true;
    // Etape AD : harmonie.cadence (0 a 2, 1 par defaut : la cadence telle que le style la mesure), harmonie.phrase
    // (cases par phrase, 0 = auto), harmonie.repetition et harmonie.acceleration ("style" par defaut = -1).
    double cadence = 1.0;
    int phrase = 0;
    double repetition = -1.0;
    double acceleration = -1.0;
    std::vector<SectionRecette> sections;
    // Etape AE : "tension": true. La courbe de tension pilote velocites, registre, densite et cadence de chaque partie
    // (compost/tension.h). Faux : les fichiers d'avant, a l'octet.
    bool tension = false;
    // Etape AG (regle rythme-ternaire ; question 25 a) : toute la piece en ternaire, a l'export MIDI (la partition et le
    // rapport restent ecrits droit). Faux : comme avant, a l'octet.
    bool ternaire = false;
    // Etape AH (regles groove-gabarits, accents-grille-commune) : le groove de toute la piece, pose a l'export MIDI
    // ("groove", racine ; aucun : comme avant, a l'octet) ; les accords sur les accents de la batterie
    // ("harmonie.accents": "batterie" ; faux : leur motif, comme avant).
    Groove groove = Groove::aucun;
    bool accentsAccords = false;
    ReglagesOrnements ornements;       // etape AF : harmonie.ornements (quantite 0 : aucun, l'export d'avant)
    // Etape AK (regles messages-*) : "messages", un objet par role ton ("basse", "accords", "arpege", "melodie" :
    // { "courbe", "cc", "ducking" }). Ecrits a l'export MIDI, sur la piste du role (sorties "roles" seulement). Aucun :
    // l'export d'avant, a l'octet. Rang : 0 basse, 1 accords, 2 arpege, 3 melodie.
    std::array<ReglagesMessages, 4> messages {};

    int voix = 0;                      // 0 = "auto"
    std::vector<Tessiture> tessitures; // vide = "defaut" (celles du profil d'ecriture)
    Ecriture ecriture;

    Pistes pistes = Pistes::une;
    int velocite = 80;
    Sorties sorties = Sorties::roles;  // export.sorties : sert quand des roles sont poses
    bool sortiesDonnees = false;       // le champ est ecrit dans la recette
    // Etape BH (regle accordage-micro) : "export.accordage", un accordage du systeme (compost/accordage.h) ; vide : tempere.
    // L'export MIDI accorde chaque touche par des messages MTS en tete de la carte de tempo. Vide : comme avant, a l'octet.
    std::string accordage;

    // Voix elastiques (paliers/PALIER-4.md 8.1 ; regle voix-elastiques) : voix.elastiques. Faux : comme avant.
    bool voixElastiques = false;

    // Notes imposees (etape Z de la chaine 5 ; regle voix-note-imposee) : voix.imposees. "accord" = rang de l'accord
    // dans la piece entiere (0 = le premier ; la recette l'ecrit a partir de 1). Vide : comme avant.
    std::vector<NoteImposee> imposees;

    // Section "roles" (paliers/PALIER-3.md, etape M) : lignes posees sur les accords. Vide : les fichiers d'avant.
    Roles roles;

    // Etape BE (regle retouche-ligne) : "retouches", les lignes rejouees telles quelles a la place de celles du role (un
    // clip retouche dans Live et relu). Le role est pose ; sa ligne n'est pas composee, ni nuancee ni eclaircie ; les
    // roles composes apres lui et la critique se refont autour. Vide : comme avant, a l'octet.
    std::vector<Retouche> retouches;
};

// Etape AL (regle batterie-mesures). La mesure de la recette : numerateur et denominateur (temps/4 sans "mesureNum").
inline int numerateurMesure (const Recette& r) noexcept { return r.mesureNum > 0 ? r.mesureNum : r.temps; }
inline int denominateurMesure (const Recette& r) noexcept { return r.mesureNum > 0 ? r.mesureDen : 4; }
// Duree reelle d'une mesure, en noires (7/8 : 3,5).
inline double noiresParMesure (const Recette& r) noexcept { return 4.0 * numerateurMesure (r) / denominateurMesure (r); }
// Duree reelle d'une noire de la grille de composition (1 sauf 6/8, 12/8 : 1,5 ; 7/8 : 0,875).
inline double facteurMesure (const Recette& r) noexcept { return r.temps > 0 ? noiresParMesure (r) / r.temps : 1.0; }
// Les temps de la grille pour une mesure num/den (0 si elle n'est pas connue) : x/4 jusqu'a 5 temps, 6/8 et 12/8 en noires
// pointees (2 et 4 temps), 7/8 en 4 temps etires (comme le plugin depuis l'etape P).
inline int tempsDeGrille (int num, int den) noexcept
{
    if (den == 4 && num >= 2 && num <= 5)
        return num;
    if (den == 8 && (num == 6 || num == 12))
        return num / 3;
    if (den == 8 && num == 7)
        return 4;
    return 0;
}

// Etape AH : le motif que jouent les accords de la composition (harmonie.accents "batterie" : les accents de la batterie ;
// sinon harmonie.motif compile ; sans motif : vide, le plaque).
struct Composition;
MotifCompile motifDesAccords (const Base&, const Composition&);

// Lit une recette JSON. Un champ inconnu, d'un mauvais type ou hors bornes, un mode, un style, une tonique
// ou un profil d'ecriture absents de la base : erreur qui nomme le champ, aucune recette rendue.
Lu<Recette> lireRecette (const Base&, std::string_view json);

struct Composition
{
    Recette recette;
    // Etape AJ : la recette telle que lue, avant les reglages que composer() y pose (etape AE : reglerRoles, qui ne
    // s'applique qu'une fois). Refaire la piece (reparations, propositions) part d'elle.
    Recette lue;
    std::vector<Progression> progressions; // une par section : son cycle
    std::vector<Accord> accords;           // la piece entiere, une case par accord
    std::vector<std::string> chiffrages;   // memes cases
    std::vector<int> sectionDe;            // memes cases : rang de la section
    Realisation realisation;
    LigneRole basse, arpege, melodie;          // les lignes des roles poses (recette.roles), vides sinon
    LigneRole batterie;                        // la batterie (hauteur = note General MIDI, canal 10), vide sinon
    LigneRole nappe;                           // etape AN : la nappe (polyphonique, canal 5), vide sinon
    LigneRole contrechant;                     // etape AO : le contrechant (canal 6), vide sinon
    LigneRole fx;                              // etape CF : les frappes FX / Transitions (canal 8), vide sinon
    std::vector<RampeFx> rampesFx;             // etape CF : la courbe de leur CC
    std::vector<CoupureFx> coupuresFx;         // etape DB : les mesures ou les roles tons se taisent (vide sans "coupure")
    // Etape AH : le motif des accents de la batterie (harmonie.accents "batterie"), pris sur le patron avant les reglages
    // de jeu et la tension (une note fantome rendue plus forte ne devient pas un accent). Vide sinon.
    MotifCompile motifAccents;
    // Voix elastiques : la basse posee joue a part (la realisation ne contient que des voix d'accord) ; sinon la voix
    // grave de la realisation est celle de la basse quand une basse est posee, comme avant.
    bool basseLibre = false;
    std::vector<int> basseDe;                  // en basse libre : classe absolue (0 = do) de la basse de chaque case
    std::vector<Avis> avis;                    // critique "melodie contre accords" (vide sans melodie)
    std::vector<double> tension;               // etape AE : courbe de tension par case, de 0 a 1 (vide sans "tension")
    std::string erreur;                    // non vide : rien n'a ete produit, le message nomme le champ

    explicit operator bool() const { return erreur.empty(); }
};

Composition composer (const Base&, const Recette&);

// Etape BB (regle grille-texte) : la section "section" de la recette prend la grille "texte" (compost/grille.h) comme
// cycle ; elle garde ses mesures si le cycle les remplit (il s'y repete), sinon prend celles de la grille. Rend le
// message d'erreur (vide : fait). Refuse une section qui module (ses cases de passage se calculent a la lecture).
std::string poserGrille (const Base&, Recette&, size_t section, std::string_view texte);
// La grille de chaque section d'une composition (les accords joues, tires compris), dans l'ordre des sections.
std::vector<std::string> grillesDe (const Base&, const Composition&, bool moderne = false);

// Rang de la premiere voix de la realisation qui joue dans les accords : 1 quand une basse posee prend la voix grave
// (comme avant), 0 sinon (pas de basse, ou basse libre).
int premiereVoixAccords (const Composition&);

// La table des sorties d'une composition (regle export-sorties). Vide si elle ne tient pas dans 16 canaux (le 10, la
// batterie en General MIDI, est saute en voix separees).
std::vector<SortieMidi> tableSorties (const Composition&);

// Les propositions du critique "melodie contre accords" (regle critique-propositions), du plus simple au plus fort,
// chacune avec le nombre d'avis avant et apres, calcule en refaisant la piece. Vide sans melodie ou sans avis.
std::vector<Proposition> proposer (const Base&, const Composition&);

const char* nomSorties (Sorties);

// La demande de progression de la section "i" (rang valide), telle que composer() la fait : le cycle ecrit, ou
// "accords" cases libres (toute la section si 0), les emprunts, le depart et la boucle, Surprise, graine et rang de la
// section. Sert aussi au catalogue de la ligne de commande.
Demande demandeDe (const Recette&, size_t i);

// Etape BH (regle accordage-micro) : les ecarts en cents de chaque classe absolue dans le ton de la recette, selon son
// accordage (compost::ecartsDuTon) ; vide pour le tempere ou si la recette ne se lit pas dans la base.
std::vector<double> ecartsDeRecette (const Base&, const Recette&);

// Fichier MIDI standard, format 1 (regle export-midi). Rien si la composition a echoue.
std::vector<std::uint8_t> exporterMidi (const Base&, const Composition&);

// Partition MusicXML 4.0 (regles export-musicxml, export-orthographe, export-armature, export-portees).
// Vide si la composition a echoue, ou si le systeme n'est pas celui des sept noms de notes en douze pas.
std::string exporterMusicXml (const Base&, const Composition&);

// Orthographe d'une composition, pour la dessiner (regles export-orthographe et export-armature, les memes que
// l'export MusicXML) : l'armature en quintes (positif = dieses), et par case et par voix (de la basse vers le haut) le
// nom de la note (lettre 0 = do ... 6 = si, alteration -2 a +2) et son octave (4 = celle du do central, comme
// MusicXML : la4 = 440 Hz). Rien si la composition a echoue ou si le systeme n'est pas celui des sept noms en douze pas.
struct NoteEcrite
{
    int lettre = 0;
    int alteration = 0;
    int octave = 4;
};
struct Orthographe
{
    int quintes = 0;
    std::vector<std::vector<NoteEcrite>> notes; // [case][voix]
};
std::optional<Orthographe> orthographier (const Base&, const Composition&);

// Rapport lisible : accords, contenu d'information, verdicts du critique, remarques.
std::string rapport (const Base&, const Composition&);

// Armature d'un mode pour une tonique (regle export-armature) : nombre de quintes (positif = dieses) et
// mode au sens de MusicXML ("major", "dorian"...). "modale" : le mode est une rotation de la gamme majeure,
// l'armature n'a alors aucune note a alterer. Rend faux si le systeme ne s'y prete pas.
struct Armature
{
    int quintes = 0;
    std::string mode;
    bool modale = false;
};
bool armature (const Systeme&, const Mode&, Degre tonique, Armature&);

// Ecriture de la tonique pour une classe de hauteur (regle tonique-ecriture) : parmi les noms qui tombent sur cette
// classe (deux alterations au plus), celui dont l'armature, dans ce mode, a le moins de dieses ou de bemols (sib
// majeur, pas la# majeur ; sol# mineur, pas lab mineur). A egalite : le nom le moins altere, puis l'armature en
// dieses (fa# majeur plutot que solb majeur, re# mineur plutot que mib mineur : decision de Fx, 2026-12-02). Rien si
// le systeme ne s'y prete pas.
std::optional<Degre> toniqueSimple (const Systeme&, const Mode&, int classe);

// Quantite a longueur variable du Standard MIDI File (de 0 a 0x0FFFFFFF). Exposee pour ses tests.
std::vector<std::uint8_t> quantiteVariable (std::uint32_t valeur);
}
