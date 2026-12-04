#pragma once

#include "compost/accords.h"
#include "compost/savoir.h"

#include <string>
#include <string_view>
#include <vector>

// Conduite des voix et critique minimale (paliers/PALIER-1.md, modules 8 et 9).
//
// Une realisation donne a chaque accord d'une progression N hauteurs absolues, de la voix la plus
// grave a la plus aigue. Hauteur absolue : pas du systeme, notation scientifique (en 12-tet, do4 = 60
// et la4 = 69, comme en MIDI) : hauteur = pas de la note + periode x (octave + 1).
//
// 1. Candidats : pour chaque accord, toutes les dispositions qui tiennent dans les tessitures, ont la
//    basse de l'accord (son renversement) dans la voix grave, contiennent tous ses sons (seule la
//    quinte peut manquer, et seulement s'il n'y a pas assez de voix) et ne croisent pas.
// 2. Cout d'une realisation = les verdicts du critique, compares dans l'ordre : nombre d'erreurs,
//    puis nombre d'avertissements, puis somme des deplacements des voix en pas (Tymoczko 2008 :
//    "smoothness", norme taxicab), puis ecart au milieu des tessitures (do4 pour fa2-sol5, la tessiture
//    de Huron 2001, D2). Une licence ne coute rien.
// 3. Plus court chemin dans le graphe en couches (un accord = une couche), exact. En boucle, le
//    retour du dernier accord au premier compte aussi. A egalite parfaite, ordre fixe des candidats
//    (le plus grave voix par voix, basse d'abord).
// Le critique est le meme pour generer et pour analyser une realisation ecrite a la main.
namespace compost
{
enum class Texture
{
    independantes, // les voix doivent s'entendre separees : les regles de Huron 2001 s'appliquent toutes
    fusion         // les voix doivent se souder (pads, power chords, psytrance) : fusion et mouvement parallele sont voulus
};

enum class Gravite
{
    erreur,
    avertissement,
    licence // observe, voulu par la texture ou le style : ne coute rien
};

struct Verdict
{
    std::string regle;   // identifiant dans la base
    Gravite gravite = Gravite::erreur;
    int accord = 0;      // rang de l'accord (pour une regle entre deux accords : le second)
    int voix = -1;       // 0 = la plus grave ; -1 = tout l'accord
    int autre = -1;      // seconde voix concernee, ou -1
    std::string texte;   // ce qui est constate, en clair
};

struct Cout
{
    int erreurs = 0;
    int avertissements = 0;
    int deplacement = 0; // somme des deplacements des voix, en pas
    int registre = 0;    // ecart au milieu des tessitures, en demi-pas : departage seulement
    auto operator<=> (const Cout&) const = default;
    Cout& operator+= (const Cout& c)
    {
        erreurs += c.erreurs;
        avertissements += c.avertissements;
        deplacement += c.deplacement;
        registre += c.registre;
        return *this;
    }
};

// Le contexte de la critique : ce qui decide quelles regles sont actives et comment elles pesent.
struct Ecriture
{
    std::string id = "ecriture-libre"; // profil d'ecriture (savoir/ecritures/) : ses regles stylistiques s'ajoutent
    Texture texture = Texture::independantes;
    std::vector<std::string> eteintes; // regles perceptives debrayees
};

// Note imposee (etape Z de la chaine 5 ; PALIER-4.md 4.7 volet 3 ; regle voix-note-imposee) : une note deplacee a la
// main dans la portee devient une contrainte de la conduite, qui se refait autour. L'accord "accord" (rang dans la
// demande) doit porter "hauteur" (hauteur absolue) dans la voix "voix" (0 = la plus grave), ou dans une voix
// quelconque si voix = -1. Seules les dispositions qui la portent restent candidates ; les autres accords se
// realisent au mieux autour. Impossible (pas un son de l'accord, hors tessiture, aucune disposition qui la porte) :
// la realisation est refusee, le message nomme la regle et la raison.
struct NoteImposee
{
    int accord = 0;
    int voix = -1;
    int hauteur = 60;
    bool operator== (const NoteImposee&) const = default;
};

struct DemandeVoix
{
    std::string mode;            // identifiant ou alias : sert a la sensible et a l'orthographe
    std::string tonique;         // nom de note : "la", "do#"...
    std::vector<Accord> accords; // un par case ; deux voisins identiques = accord tenu, meme disposition
    int voix = 0;                // nombre de voix ; 0 = "auto", propose par Compost avec sa raison
    std::vector<Tessiture> tessitures; // vide : celles du profil d'ecriture. Une seule : pour toutes les voix
    Ecriture ecriture;
    bool boucle = true;          // la progression se rejoue : le dernier accord mene au premier
    // Basse jouee a part (voix elastiques, regle voix-basse-libre) : une ligne de basse posee porte la basse de
    // l'accord ; la voix la plus grave de la realisation est alors une voix d'accord comme les autres (regle voix-basse
    // eteinte) et, dans un accord d'au moins quatre sons en etat fondamental, la fondamentale peut manquer au lieu de
    // la quinte (voicing sans fondamentale). Faux : comme avant.
    bool basseLibre = false;
    // Notes imposees (regle voix-note-imposee). Vide : comme avant, a l'octet.
    std::vector<NoteImposee> imposees;
};

struct Realisation
{
    int voix = 0;
    std::vector<std::vector<int>> hauteurs; // [accord][voix], de la basse vers le haut
    std::vector<Verdict> verdicts;          // tries par accord, puis voix
    Cout cout;
    std::vector<std::string> remarques;     // ce que le rapport doit dire (choix du nombre de voix, quinte omise...)
    std::string erreur;                     // non vide : rien n'a ete produit, le message nomme le champ

    explicit operator bool() const { return erreur.empty(); }
};

Realisation realiser (const Base&, const DemandeVoix&);

// Critique d'une realisation donnee (ecrite a la main ou par realiser) : memes regles, memes verdicts.
// "hauteurs" a autant de lignes que "demande.accords", chacune de demande.voix hauteurs croissantes ou non.
// Rend aussi le cout. Erreur de demande : un seul verdict, regle vide, texte = le message.
Realisation critiquer (const Base&, const DemandeVoix&, const std::vector<std::vector<int>>& hauteurs);

const char* nomGravite (Gravite);

// Ce qui se passe entre deux voix d'un accord au suivant : la voix "basse" passe de basAvant a basApres,
// la voix "haute" de hautAvant a hautApres (hauteurs absolues). Memes definitions que music21 10.5.2
// (VoiceLeadingQuartet) : paralleles avec intervalles composes ; par mouvement contraire, consecutives (ou
// unisson et octave se confondent ; music21 les compte comme paralleles), directes = mouvement semblable vers la categorie sans etre parallele,
// chevauchement et croisement stricts. Les intervalles sont lus en pas : une sixte diminuee compte comme
// une quinte. Sert au critique et a l'oracle.
struct Quatuor
{
    bool unissonsParalleles = false, octavesParalleles = false, quintesParalleles = false; // mouvement semblable
    bool octavesContraires = false, quintesContraires = false; // consecutives par mouvement contraire (octave ou unisson)
    bool unissonDirect = false, octaveDirecte = false, quinteDirecte = false;
    bool pasConjoint = false; // une des deux voix bouge d'une seconde au plus (sans rester immobile)
    bool chevauchement = false, croisement = false;
};
Quatuor quatuor (const Systeme&, int basAvant, int basApres, int hautAvant, int hautApres);
}
