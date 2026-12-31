#pragma once

#include "master/ChaineMaster.h"
#include "modele/ModeleSnare.h"
#include "moteur/Moteur.h"
#include "plugin/Parametres.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <atomic>
#include <deque>

/** Le plugin Droz Snare : moteur + chaine master, pilotes par le modele. C'est aussi l'Hote du modele. */
class PluginProcessor final : public juce::AudioProcessor, public snare::Hote
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Hote du modele
    void publier (const snare::Modele& m) override;
    double frequence() const override { return frequenceCourante.load(); }
    std::uint64_t generationVue() const override { return genVue.load(); }
    void ecouter() override { ecouteDemandee.store (true); }
    void auditionner (snare::EchPtr e) override;
    void auditionnerSansFx (snare::EchPtr e) override;
    double positionCoup() const override { return posCoup.load(); }
    float reductionLimiteur() const override { return chaine.reductionDb(); }
    snare::fx::Mesures* mesuresFx() override { return &mesures; }

    juce::AudioProcessorValueTreeState apvts;
    std::unique_ptr<snare::ModeleSnare> modele;

    std::atomic<int> editorWidth { 1180 }, editorHeight { 820 };
    static constexpr int largeurMin = 960, hauteurMin = 700, largeurMax = 2600, hauteurMax = 1700;

private:
    void rendre (float* L, float* R, int n) noexcept;

    snare::ParamsHote hote;
    snare::Moteur moteur;
    snare::ChaineMaster chaine;
    snare::fx::Mesures mesures;
    snare::Params params;
    snare::ReglagesMaster master;

    // modele publie par l'interface : copie de taille fixe, le fil audio la prend sans attendre (ScopedTryLock)
    juce::SpinLock verrouModele;
    snare::Modele aPublier;
    std::atomic<bool> nouveauModele { false };

    std::atomic<double> frequenceCourante { 48000.0 };
    std::atomic<std::uint64_t> genVue { 0 };
    std::atomic<double> posCoup { -1.0 };
    std::atomic<bool> ecouteDemandee { false };
    bool aCaler = true;
    std::uint32_t compteurCoups = 1;

    // audition d'un sample brut (Bibliotheque)
    std::atomic<const snare::Echantillon*> audition { nullptr };
    std::atomic<bool> auditionNeuve { false };
    std::deque<snare::EchPtr> auditionsGardees;
    double auditionPos = 0.0;
    // ecoute d'un layer seul : jouee apres la chaine FX (on entend le layer, pas les effets)
    std::atomic<const snare::Echantillon*> ecouteSeul { nullptr };
    std::atomic<bool> ecouteSeulNeuve { false };
    int ecouteSeulPos = 0;

    juce::AudioBuffer<float> travail;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
