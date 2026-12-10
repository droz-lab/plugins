#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "DeEsser.h"
#include "Dyn.h"
#include "Eq.h"
#include "Mesures.h"
#include "Reverbe.h"
#include "Tune.h"

#include <atomic>

// Lecture des parametres : un pointeur vers la valeur brute de chaque reglage, pris une fois au demarrage.
struct ParamsVox
{
    std::atomic<float>* sortie = nullptr;
    // tune
    std::atomic<float>*tuneOn {}, *tonique {}, *gamme {}, *vitesse {}, *vibrato {}, *force {}, *tolerance {}, *formant {}, *transpo {};
    std::array<std::atomic<float>*, 12> notes {};
    // eq
    std::atomic<float>*eqOn {}, *eqSortie {};
    struct BandeEq
    {
        std::atomic<float>*on {}, *type {}, *freq {}, *gain {}, *q {}, *pente {}, *dyn {}, *plage {}, *seuil {};
    };
    std::array<BandeEq, vox::nbBandesEq> eq {};
    // de-esser
    std::atomic<float>*dsOn {}, *dsBas {}, *dsHaut {}, *dsSeuil {}, *dsReduction {}, *dsLarge {}, *dsDelta {};
    // comp
    std::atomic<float>*cpOn {}, *cpEntree {}, *cpMix {}, *cpSortie {}, *cpAuto {};
    struct EtageCp
    {
        std::atomic<float>*type {}, *seuil {}, *ratio {}, *vitesse {};
    };
    std::array<EtageCp, 3> cp {};
    // multibande
    std::atomic<float>*mbOn {}, *mbEntree {}, *mbSortie {}, *mbQuantite {};
    std::array<std::atomic<float>*, 2> mbCoupure {};
    struct BandeMb
    {
        std::atomic<float>*gain {}, *seuil {}, *ratio {}, *seuilh {}, *ratioh {}, *maxh {}, *vitesse {}, *on {}, *solo {};
    };
    std::array<BandeMb, 3> mb {};
    // doubleur
    std::atomic<float>*dbOn {}, *dbVolume {}, *dbLargeur {}, *dbEcart {}, *dbDesaccord {}, *dbVariation {};
    // harmonies
    std::atomic<float>*haOn {}, *haSeules {};
    struct Voix
    {
        std::atomic<float>*on {}, *degre {}, *formant {}, *humain {}, *volume {}, *pan {}, *lc {}, *hc {}, *envoi {};
        struct BandeEqVoix
        {
            std::atomic<float>*f {}, *g {}, *q {};
        };
        std::array<BandeEqVoix, 4> eq {};
    };
    std::array<Voix, vox::nbHarmonies> h {};
    // reverbe
    std::atomic<float>*rvOn {}, *rvDecay {}, *rvTaille {}, *rvPredelai {}, *rvDiffusion {}, *rvAmorti {}, *rvGraves {}, *rvPremieres {},
        *rvProfondeur {}, *rvVitMod {}, *rvFocusBas {}, *rvFocusHaut {}, *rvLargeur {}, *rvRetour {}, *rvLead {};
};

constexpr int nbMb = 3; // multibande : trois bandes, fixes

class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Taille de la fenetre et page ouverte : gardees dans l'etat du plugin.
    std::atomic<int> editorWidth { 1180 }, editorHeight { 820 }, page { 0 };

    // Mesures pour l'interface (ecrites par le fil audio, lues par l'interface).
    vox::Tune tune;
    std::array<std::atomic<float>, vox::nbBandesEq> mesEq {};
    std::array<std::atomic<float>, 3> mesComp {};
    std::array<std::atomic<float>, nbMb> mesMb {}, mesMbNiv {};
    std::array<std::array<std::atomic<float>, 2>, 2> mesDerive {};
    vox::Sonde sEqAvant, sEqApres, sMb, sDbG, sDbD;
    std::array<vox::Sonde, vox::nbHarmonies> sVoix;
    vox::HistoComp histoComp;
    std::array<std::atomic<float>, vox::nbHarmonies> mesVoix {};
    std::atomic<float> mesDeEsser { 0 }, mesEntree { 0 }, mesSortie { 0 }, mesReverbe { 0 }, mesLimiteur { 0 };
    std::atomic<double> frequence { 48000.0 };

    // "+2 3ce" (court) ou "tierce au-dessus" (long)
    static juce::String nomDegre (int degre, bool court);
    const vox::DeEsser& lireDeEsser() const { return deesser; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void lireReglages();
    void preparerModules();

    ParamsVox P;
    double fs = 48000;
    bool pret = false;

    vox::ReglagesTune rTune;
    std::array<vox::ReglagesHarmonie, vox::nbHarmonies> rHarm {};
    std::array<std::array<vox::ReglageEqVoix, 4>, vox::nbHarmonies> rEqVoix {};
    vox::ReglagesEq rEq;
    vox::ReglagesDeEsser rDs;
    vox::ReglagesComp rCp;
    vox::ReglagesMb rMb;
    vox::ReglagesDoubleur rDb;
    vox::ReglagesReverbe rRv;

    vox::EqDyn eq;
    vox::DeEsser deesser;
    vox::Comp comp;
    vox::Multibande multi;
    vox::Doubleur doubleur;
    vox::Reverbe reverbe;

    // tranches d'harmonie : retard (de-esser + humain), coupe-bas / coupe-haut 24 dB/oct, volume, pan, envoi
    struct Tranche
    {
        vox::Anneau ret;
        vox::Svf hp[2], lp[2];
        vox::EqVoix eq;
        double retard = 0, vol = 0, pan = 0, envoi = 0, lc = 120, hc = 12000, crete = 0;
    };
    std::array<Tranche, vox::nbHarmonies> tranches {};
    int64_t ecrit = 0;
    uint32_t compteur = 0;
    double aLent = 0, aRapide = 0, leadAudible = 1, busH = 1, rvOn = 1, envoiLead = 0, gainSortie = 1;
    double limGain = 1, limAtt = 0, limRel = 0, creteSortie = 0, creteEntree = 0, creteRev = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
