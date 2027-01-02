// Droz Riff : la table des parametres, et ce que les macros en font. Identifiants stables a vie ; ajouter en fin seulement.
#pragma once

#include "moteur/Chaine.h"
#include "moteur/Effets.h"
#include "moteur/Synthe.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <vector>

namespace riff
{
/** Reglages du son d'une sequence, dans l'ordre de la table. */
enum ParSon
{
    sOn = 0,
    sSource, sPoly, sOnde, sSub, sUnisson, sDesaccord, sFmType, sRatio, sIndice, sRetour, sFmDec, sTable, sPosition, sWarp,
    sCorde, sDoigt, sPlace, sMute, sCaisse, sClaque, sPupitre, sMatiere, sDurete, sAnneau, sClair, sTube, sTenue,
    sFiltre, sCut, sRes, sEnv, sDec, sAccent, sGlide,
    sEq1, sEq1Bas, sEq1F1, sEq1G1, sEq1F2, sEq1G2, sEq1Haut,
    sSat, sDrive, sChaud, sGraves, sAttaque,
    sEq2, sEq2Bas, sEq2F1, sEq2G1, sEq2F2, sEq2G2, sEq2Haut,
    sComp, sForce, sPompe, sPompeDe, sMake, sNiveau,
    sOctave, nbParSon,
    // Arrives avec la 0.3 : ranges en fin de table, `parSon` les retrouve
    sFiltreOn = nbParSon, sSatOn, sCompOn, sAttaqueA, sSustain, sRelache, sEnvAtt, finParSon
};
constexpr int nbPlusSon = finParSon - nbParSon;
constexpr int nbMacros = 6, nbAxes = 4;
/** Reglages communs, apres les deux sequences. */
enum ParCommun
{
    gTonalite = 2 * nbParSon, gMode, gTransposition, gSuivre, gClavier, gVolume,           // le morceau
    gSwing, gAccents, gImbrication, gRichesse, gLiaisons, gAir, gOrnements,                // l'ecriture du motif
    gEvolution, gCaractere, gBeaucoup, eNoyau, eOrnements, eAccents, eHauteurs, eLongueurs, eCourbes, eAmplitudes, // l'evolution
    gDensite, gMouvement,
    fOrdre,
    fConv, fConvType, fConvTaille, fConvTon, fConvMix, fConvSur,
    fLarge, fLargeType, fLargeur, fVitesse, fLargeMix, fLargeSur,
    fLofi, fLofiType, fUsure, fWow, fLofiMix, fLofiSur,
    fDelay, fDelayMode, fDelayTemps, fFeedback, fDelayTon, fDelayAge, fDelayDuck, fDelay1, fDelay2,
    fReverb, fRevType, fDuree, fAmorti, fTaille, fAvance, fBasse, fRevLargeur, fNage, fRevDuck, fReverb1, fReverb2,
    fLimiter, fLimType, fPousse, fRendu, fLimMix, fDosage,
    mValeur1, mRole1 = mValeur1 + nbMacros, aValeur1 = mRole1 + nbMacros, aRole1 = aValeur1 + nbAxes, // macros, puis axes des deux pads
    lMontee = aRole1 + nbAxes, lAuDrop, lFiger, lMotif, lSons, lEffets, lCourbes,           // le live
    lDelayThrow, lReverbThrow, lStutter, lNoyau, lMute,
    xSon, // les reglages de plus des deux sons
    fConvDecay = xSon + 2 * nbPlusSon, fConvAvance, fConvBas, fConvLargeur,
    fAigu, fDiffusion, fGrave, fPremieres, fNageVite, fDuckFin,
    fOttTemps, fOttStyle, fOttEntree, fOttGrave, fOttMedium, fOttAigu,
    iAvec, iRelation = iAvec + 2, iAdapte = iRelation + 2, // avec qui chaque sequence joue
    fBypass = iAdapte + 2, fDelta, iSortie, nbPar = iSortie + 2 // iSortie : un par son
};
constexpr int parSon (int seq, int p) noexcept { return p < nbParSon ? seq * nbParSon + p : xSon + seq * nbPlusSon + p - nbParSon; }
/** L'inverse : a quel son ce parametre appartient (-1 : aucun), et lequel c'est. */
struct PlaceSon { int seq = -1, p = 0; };
constexpr PlaceSon placeSon (int i) noexcept
{
    return i < 0 ? PlaceSon {} : i < 2 * nbParSon ? PlaceSon { i / nbParSon, i % nbParSon }
         : i >= xSon && i < xSon + 2 * nbPlusSon ? PlaceSon { (i - xSon) / nbPlusSon, nbParSon + (i - xSon) % nbPlusSon } : PlaceSon {};
}
/** Le son sans son interrupteur ni son octave : ce qu'un preset de son contient. */
constexpr bool duSon (int p) noexcept { return p >= sSource && p < finParSon && p != sOctave; }

/** A quoi un reglage appartient : c'est par groupe qu'une memoire se rappelle et qu'un preset s'applique. */
enum class Groupe : uint8_t { aucun = 0, motif, son1, son2, effets, courbes };

struct Def
{
    juce::String id, nom, unite;
    float min = 0, max = 1, defaut = 0, milieu = 0; // milieu : valeur au centre de la course, 0 = lineaire
    juce::StringArray choix;
    bool entier = false, bascule = false;
    Groupe groupe = Groupe::aucun;
    float pente = 1; // de la course lineaire a la valeur
    juce::String bulle;
    bool part() const noexcept { return ! entier && unite.isEmpty() && max <= 2.01f; } // se lit en %
    bool continu() const noexcept { return ! entier && ! bascule && choix.isEmpty(); }
    bool memoire() const noexcept { return groupe != Groupe::aucun; }
    /** Une courbe peut le piloter. */
    bool courbable() const noexcept { return continu() && memoire(); }
    float versPart (float v) const noexcept;  // valeur -> 0..1
    float dePart (float p) const noexcept;
};
const std::vector<Def>& table();
/** L'indice d'un identifiant, -1 si aucun. Fil de l'interface. */
int indice (const juce::String& id);
juce::AudioProcessorValueTreeState::ParameterLayout disposition();

using Valeurs = std::array<float, nbPar>;
/** Sustain et Release qui vont a la source : une ligne tient, le reste retombe. Pour un son ecrit avant la 0.3. */
void enveloppeDe (Valeurs& v, int seq) noexcept;
Son versSon (const Valeurs& v, int seq) noexcept;
ReglagesChaine versChaine (const Valeurs& v, int seq) noexcept;
ReglagesEffets versEffets (const Valeurs& v) noexcept;

/** Ce qu'une macro ou un axe de pad peut faire. Au centre, elle ne change rien. */
struct RoleMacro
{
    const char* nom;
    const char* dit;
};
const std::vector<RoleMacro>& rolesMacro();
/** Applique les six macros et les quatre axes aux valeurs. Fil audio. */
void appliquerMacros (Valeurs& v) noexcept;
/** Le reglage qui porte le caractere d'une source : Wave, Amount, Position, Finger ou Hardness. */
int timbre (const Valeurs& v, int seq) noexcept;
} // namespace riff
