#pragma once

#include "Chef.h"

#include <droz/ui.h>

#include <array>
#include <functional>

// Portee du cycle (retours d'ecoute du 0.1, etape B) et premier pas de la page "Partition" (paliers/CADRAGE-PARTITION.md,
// option A : dessin maison droz::ui et police SMuFL OFL). Deux parties separees, pour servir a la future page :
//  - un modele de dessin, sans JUCE graphique : ou va chaque note (en pas de portee), sur quelle portee, quelle
//    alteration se dessine, quelle tete se decale (seconde). C'est lui que les tests verifient, pas des pixels ;
//  - le rendu : lignes, cles, armature, rondes, alterations, lignes supplementaires, noms des notes.
// Le modele se fait sur le fil de message, depuis une Table (taille fixe, aucune allocation).

namespace compost_plugin::portee
{
// Un pas = une ligne ou un interligne ; 0 = do central (do4 en octave MusicXML), positif vers l'aigu.
// Portee du haut (cle de sol) : lignes aux pas 2 a 10 (mi4 a fa5) ; du bas (cle de fa) : -2 a -10 (la3 a sol2).
constexpr int pas (int lettre, int octave) noexcept { return (octave - 4) * 7 + lettre; }

// Les deux voix graves sur la portee du bas, les deux aigues sur celle du haut (regle export-portees, comme le MusicXML).
constexpr bool enBas (int voix) noexcept { return voix < voixTable / 2; }

// Nom francais d'une note : "Do", "Fa#", "Sib", "Rex", "Labb". Avec "octave" (convention MusicXML, 4 = do central),
// l'octave a la francaise suit : "La3" pour le la a 440 Hz (octave MusicXML 4), "Do3" pour le do central.
juce::String nom (int lettre, int alteration);
juce::String nom (int lettre, int alteration, int octave);

// Alteration que l'armature donne a chaque lettre (do = 0 ... si = 6).
std::array<int, 7> alterationsArmature (int quintes) noexcept;

// Pas ou se dessine la k-ieme alteration de l'armature (0 a 6), portee du haut ; celle du bas est 14 pas plus bas.
int pasArmature (int quintes, int k) noexcept;

struct Note
{
    int voix = 0;
    int pas = 0;
    int lettre = 0, alteration = 0, octave = 4;
    bool bas = false;               // portee du bas
    bool alterationVisible = false; // differe de ce qui court dans la mesure (armature, puis notes deja ecrites)
    int colonneAlteration = 0;      // 0 : contre la tete ; 1, 2 : plus a gauche (alterations trop proches)
    bool decalee = false;           // tete a droite de la hampe (seconde avec la note du dessous)
    bool unisson = false;           // meme hauteur qu'une voix deja ecrite sur la meme portee : une seule tete
};

struct Accord
{
    int n = 0;
    std::array<Note, voixTable> notes {}; // dans l'ordre des voix (basse d'abord)
};

struct Modele
{
    bool valide = false; // faux : table vide ou sans orthographe
    int cases = 0;
    int quintes = 0;
    int accordsParMesure = 1;
    std::array<Accord, casesMax> accords {};
};

// Le modele de dessin d'une table : orthographe du moteur, alterations par mesure (comme l'export MusicXML : une
// mesure = accordsParMesure cases), secondes decalees, colonnes d'alterations.
Modele modeleDe (const Table&) noexcept;

//==============================================================================
// Pas ajoutes de part et d'autre du do central entre les deux portees, au dessin.
constexpr int ecartPortees = 3;

// Rendu. "y" d'un pas sur une portee : les deux portees s'ecartent de "ecart" pas chacune autour du do central (un
// grand systeme grave d'ordinaire ses portees plus loin que le seul do central entre elles), chaque note restant a
// sa place sur sa portee.
struct Mise
{
    float interligne = 8.0f;
    float yDoCentral = 0.0f;
    float ecart = static_cast<float> (ecartPortees);
    float y (int p, bool bas) const noexcept
    {
        return yDoCentral - (static_cast<float> (p) + (bas ? -ecart : ecart)) * interligne * 0.5f;
    }
};

// Hauteur d'un grand systeme avec l'ecart et la place des lignes supplementaires courantes (jusqu'a 4 pas au-dela de
// chaque portee), en interlignes.
constexpr float interlignesSysteme = 19.0f;

// Largeur des cles et de l'armature, en pixels.
float largeurDebut (int quintes, float interligne) noexcept;
// Largeur d'une case : tete, seconde, alterations ; plus les noms si "noms".
float largeurAccord (float interligne, bool noms) noexcept;
// L'interligne le plus grand dont l'accord tient dans "largeur" (inverse de largeurAccord).
float interligneMax (float largeur, bool noms) noexcept;

void dessinerLignes (juce::Graphics&, float x0, float x1, const Mise&, juce::Colour);
void dessinerBarre (juce::Graphics&, float x, const Mise&, juce::Colour);
// Accolade simple (trait), cles, armature ; rend le x de fin.
float dessinerDebut (juce::Graphics&, float x, const Mise&, int quintes, juce::Colour);
// La boite de la tete d'une note dessinee par dessinerAccord a "x" (meme geometrie), un peu elargie pour le clic.
juce::Rectangle<float> boiteTete (float x, const Mise&, const Note&) noexcept;
// La voix dont la tete est sous "point", -1 si aucune (unissons : la voix dessinee).
int voixSous (juce::Point<float> point, float x, const Mise&, const Accord&) noexcept;

// Un accord, tetes centrees sur "x" ; "couleur" donne celle de chaque voix ; noms a droite des tetes si "noms".
void dessinerAccord (juce::Graphics&, float x, const Mise&, const Accord&, const std::function<juce::Colour (int voix)>& couleur,
                     bool noms);

//==============================================================================
// Melodie (etape P) : la ligne de la melodie sur la portee du haut (cle de sol), une tete noire par note, placee dans
// sa case selon sa date ; montree quand l'instance joue la Melodie (les accords passent en gris). Orthographe : celle de
// la table (NoteLigne::lettre, l'accord de la case puis la gamme) ; alterations par mesure, comme modeleDe.
struct NoteMelodie // serree (12 octets) : le modele entier tient sur la pile du fil de message
{
    float debut = 0.0f; // en cases
    short pas = 0;
    signed char lettre = 0, alteration = 0, octave = 4;
    bool alterationVisible = false;
};
struct ModeleMelodie
{
    bool valide = false; // faux : pas de melodie, ou une note sans orthographe
    int n = 0;
    std::array<NoteMelodie, notesLigneMax> notes {};
};
ModeleMelodie modeleMelodie (const Table&) noexcept;
// Une note, tete centree sur "x", lignes supplementaires et alteration de la couleur de la note.
void dessinerNoteMelodie (juce::Graphics&, float x, const Mise&, const NoteMelodie&, juce::Colour);

//==============================================================================
// Notes MIDI entrantes (etape R, retour 11 volet 2) : une note jouee au clavier, montree sur la portee le temps qu'elle
// sonne. Orthographe simple dans l'armature (dieses, ou bemols si l'armature en a) ; sous le do central : portee du bas.
struct NoteEntrante
{
    int pas = 0;
    int lettre = 0, alteration = 0, octave = 4;
    bool bas = false;
    bool alterationVisible = false;
};
NoteEntrante noteEntrante (int hauteur, int quintes) noexcept;
void dessinerNoteEntrante (juce::Graphics&, float x, const Mise&, const NoteEntrante&, juce::Colour);
} // namespace compost_plugin::portee
