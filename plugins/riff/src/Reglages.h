// Droz Riff : la table des parametres. Identifiants stables a vie apres la premiere sortie ; ajouter en fin seulement.
#pragma once

#include "moteur/Effets.h"
#include "moteur/Synthe.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <vector>

namespace riff
{
/** Reglages du son d'une sequence, dans l'ordre de la table. */
enum ParSon { sOn = 0, sSource, sFiltre, sSat, sOnde, sSub, sRatio, sIndice, sEtouffe, sTenue, sCut, sRes, sEnv, sDec, sDrive, sChaud, sComp, sPomp, sMake, sLarg, sNiveau, sOctave, nbParSon };
/** Reglages communs, apres les deux sequences. */
enum ParCommun { gEvolution = 2 * nbParSon, gAuDrop, gMontee, gSuivre, gTonalite, gMode, gTransposition, gSwing, gAccents, gClavier, gVolume,
                 gImbrication, gRichesse, gLiaisons, gAir, gOrnements,
                 fCorps, fCorpsDose, fCorpsPlace, fEcrase, fEcraseSortie, fReverb, fLieu, fDuree, fAvance, fGraves, fAigus, fLargeur, nbPar };
constexpr int parSon (int seq, int p) noexcept { return seq * nbParSon + p; }

struct Def
{
    juce::String id, nom, unite;
    float min = 0, max = 1, defaut = 0, milieu = 0; // milieu : valeur au centre de la course, 0 = lineaire
    juce::StringArray choix;
    bool entier = false, bascule = false;
    bool memoire = true; // rangee et rappelee avec une memoire
    bool part() const noexcept { return ! entier && unite.isEmpty() && max <= 1.5f; } // se lit en %
};
const std::vector<Def>& table();
juce::AudioProcessorValueTreeState::ParameterLayout disposition();

/** Valeurs d'un son d'usine pour une sequence (index de 0 a nbParSon - 1, sauf sOn et sOctave, laisses tels quels). */
void depuisSon (const Son& s, std::array<float, nbPar>& v, int seq) noexcept;
Son versSon (const std::array<float, nbPar>& v, int seq) noexcept;
ReglagesEffets versEffets (const std::array<float, nbPar>& v) noexcept;
} // namespace riff
