#pragma once

#include "compost/accords.h"
#include "compost/motifs.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Retouches faites dans Live (etape BE de la chaine 7 ; regles retouche-clip, retouche-ligne, retouche-accords).
//
// On a joue la piece dans Live, on a deplace ou change des notes d'un clip, et on redonne ce clip a Compost. Il le relit
// (fichier MIDI standard), range ses notes par role (nom de la piste, sinon canal de la table des sorties, sinon le role
// choisi), puis :
// - pour un role ligne (basse, arpege, melodie, nappe, contrechant, batterie) : les notes du clip deviennent la ligne de
//   ce role, telle quelle ; les roles composes apres lui (le contrechant apres la melodie) et la critique se refont
//   autour ;
// - pour les accords : il reconnait l'accord de chaque case (sons presents ponderes par leur duree, basse) et l'ecrit en
//   chiffrage classique dans le mode ; les notes deviennent des notes imposees (etape Z) et la conduite se refait autour.
namespace compost
{
struct Base;
struct Recette;
struct Composition;

// Une note d'un clip relu : dates en noires depuis le debut du fichier, canal 0 a 15, piste depuis 0.
struct NoteClip
{
    double debut = 0.0, fin = 0.0;
    int hauteur = 60;
    int force = 85;
    int canal = 0;
    int piste = 0;
    bool operator== (const NoteClip&) const = default;
};

struct Clip
{
    std::vector<NoteClip> notes;     // triees par debut, puis hauteur
    std::vector<std::string> pistes; // le nom de chaque piste (meta 0x03), "" sans nom
    double longueur = 0.0;           // en noires : la fin de la derniere piste (fin de piste ou derniere note)
    double tempo = 120.0;            // le premier tempo du fichier (noires par minute)
    int numerateur = 4, denominateur = 4; // la premiere signature
    std::string erreur;              // non vide : rien n'a ete lu, le message dit ou
    explicit operator bool() const { return erreur.empty(); }
};

// Lit un fichier MIDI standard (format 0 ou 1, division en ticks par noire). Une note sans fin se ferme a la fin de sa
// piste ; un note-on de velocite 0 est une fin ; les notes d'une meme hauteur sur un meme canal se ferment dans l'ordre
// ou elles ont commence. Fichier abime, format 2, division SMPTE, plus de 64 pistes ou de 20 000 notes : erreur nommee.
Clip lireClip (const std::uint8_t* octets, size_t taille);
inline Clip lireClip (const std::vector<std::uint8_t>& o) { return lireClip (o.data(), o.size()); }

// Les roles que Compost sait retoucher, dans l'ordre de la table des sorties : "basse", "accords", "arpege", "melodie",
// "nappe", "contrechant", "batterie".
const std::vector<std::string>& rolesRetouchables();
bool roleRetouchable (std::string_view role);

// Le role d'un nom de piste, lu mot par mot ("Basse", "Compost-Melodie-la-eolien-i-VI" : melodie, "Voix 2" et
// "Accords 1" : accords, "Nappe 3" : nappe ; accents et casse ignores, quelques noms anglais). Vide si le nom ne dit rien.
std::string roleDePiste (std::string_view nom);

// Les notes du clip rangees par role (regle retouche-clip) : par le nom de la piste d'abord ; sinon, si le clip joue sur
// plusieurs canaux, par la table des sorties par roles de Compost (canal 1 basse, 2 accords, 3 arpege, 4 melodie,
// 5 nappe, 6 contrechant, 10 batterie) ; sinon tout va au role "parDefaut". Ordre des roles : celui de
// rolesRetouchables. Un role sans note n'apparait pas.
struct NotesDuRole
{
    std::string role;
    std::vector<NoteClip> notes;
};
std::vector<NotesDuRole> separerRoles (const Clip&, std::string_view parDefaut);

// Un accord reconnu (regle retouche-accords). "chiffrage" vide : la case n'avait aucune note.
struct AccordReconnu
{
    std::string chiffrage;      // chiffrage classique dans le mode, renversement compris ("V65")
    Accord accord;
    std::vector<int> classes;   // classes absolues presentes (0 = do), croissantes
    int basse = -1;             // classe absolue de la basse jouee, -1 sans note
    double part = 0.0;          // part de la duree des notes que l'accord explique, de 0 a 1
    bool diatonique = false;    // tous ses sons sont dans le mode
};

// L'accord que font des sons (hauteur MIDI, poids = duree entendue) dans le mode "mode" (degres de la tonique) d'une
// tonique de classe "tonique". Candidats : toutes les qualites du systeme sur chaque nom, naturel ou altere d'un cran ;
// note de chacun : duree des sons de l'accord, moins celle des sons etrangers, moins les sons de l'accord absents ;
// a egalite la fondamentale a la basse, puis un accord du mode, puis moins de sons, puis moins d'alterations.
// Le renversement suit la basse jouee ("basse" ; -1 : la plus grave des sons ; -2 : aucune, etat fondamental).
AccordReconnu reconnaitreAccord (const Systeme&, const std::vector<Degre>& mode, int tonique,
                                 const std::vector<std::pair<int, double>>& sons, int basse = -1);
// Un accord par case de "noiresParCase" noires, "cases" cases depuis 0 : chaque note pese la duree qu'elle sonne dans la
// case. "basse" (facultatif : la ligne de basse jouee a part) : seule sa note du debut de la case compte, comme basse et
// pour une demi-case (une basse qui marche passe par des notes etrangeres a l'accord). "basseAilleurs" sans "basse" : la
// basse est un role a part, absent du clip ; le grave des notes n'est pas la basse et l'accord s'ecrit a l'etat fondamental.
std::vector<AccordReconnu> reconnaitreAccords (const Systeme&, const std::vector<Degre>& mode, int tonique,
                                               const std::vector<NoteClip>&, int cases, double noiresParCase,
                                               const std::vector<NoteClip>& basse = {}, bool basseAilleurs = false);

// Une ligne retouchee dans une recette ("retouches" : [{ "role", "longueur", "notes" }]) : les notes d'un role sur
// "longueur" noires de la grille de composition, rejouees en boucle sur toute la piece a la place de la ligne composee.
struct Retouche
{
    std::string role;
    double longueur = 0.0;
    std::vector<NoteRythmee> notes; // voix 0 ; hauteur MIDI (note General MIDI pour la batterie)
    bool operator== (const Retouche&) const = default;
};

// Ce qu'une retouche a fait, pour le dire.
struct RetoucheFaite
{
    std::string erreur;                 // non vide : la recette n'a pas change
    std::vector<std::string> remarques; // ce qui a ete garde, laisse, reconnu
    int notes = 0;                      // notes du clip prises
    int casesReconnues = 0;             // accords : cases dont l'accord a ete reconnu
    int imposees = 0;                   // accords : notes imposees gardees
};

// La ligne du role "role" devient "notes" (dates en vraies noires depuis le debut de la piece, comme le fichier MIDI) :
// le role est pose s'il ne l'etait pas, ses notes sont ramenees a la grille de composition (mesures hors x/4) et rejouees
// tous les "longueur" noires (0 : la piece entiere ; sinon au moins une noire). Refus : role inconnu ou "accords", aucune note, plus de 4096 notes.
RetoucheFaite retoucherLigne (const Base&, Recette&, std::string_view role, const std::vector<NoteClip>& notes, double longueur = 0.0);

// Les accords : la composition "c" de la recette donne les cases ; l'accord de chaque case que le clip couvre est
// reconnu et ecrit dans le cycle de sa section (la premiere fois que le clip passe sur cette case du cycle), puis les
// notes qui sonnent au debut de chaque case et appartiennent a l'accord reconnu deviennent des notes imposees. Si la
// conduite ne les tient pas toutes, seule la note haute de chaque case reste ; si elle ne tient pas non plus, aucune
// (dit dans les remarques). Refus : section qui module (ses cases de passage se calculent a la lecture), aucune case
// reconnue.
// "basse" (facultatif) : la ligne de basse du meme clip, qui donne la basse de chaque case.
RetoucheFaite retoucherAccords (const Base&, Recette&, const Composition& c, const std::vector<NoteClip>& notes,
                                const std::vector<NoteClip>& basse = {});

// Pose dans la composition "c" les lignes retouchees de sa recette (composer() l'appelle apres chaque role : "role").
// Rend faux sans retouche pour ce role.
bool appliquerRetouche (const Recette&, std::string_view role, double longueurPiece, std::vector<NoteRythmee>& ligne,
                        std::vector<std::string>& raisons);
}
