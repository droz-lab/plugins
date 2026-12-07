#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/FilterProcessor.h"
#include "dsp/MultibandProcessor.h"
#include "dsp/granular/GranularEngine.h"
#include "dsp/granular/GranularWarp.h"

/** CCB Granular : instrument granulaire a trois lanes de samples.
    Chaine : moteur de grains (voix + enveloppe) -> CCB Filter -> Master. */
class CCBGranularProcessor : public juce::AudioProcessor,
                             private juce::Timer
{
public:
    CCBGranularProcessor();
    ~CCBGranularProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return engine.getTailSeconds(); }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
    ccb::granular::GranularEngine& getEngine() noexcept { return engine; }
    ccb::FilterProcessor& getFilter() noexcept { return filter; }
    ccb::MultibandProcessor& getMultiband() noexcept { return multiband; }

    //==========================================================================
    // Presets (fil de l'interface). Un preset = l'etat complet (samples embarques compris),
    // dans Documents/CCB Granular/Presets, extension .ccbgran.
    static juce::File getPresetFolder();
    static constexpr const char* presetExtension = ".ccbgran";
    juce::Array<juce::File> getPresetList() const;
    bool loadPreset (const juce::File&);
    bool savePreset (const juce::File&);
    /** Preset suivant / precedent dans le dossier (en boucle). */
    void stepPreset (int delta);
    juce::String getPresetName() const { return presetName; }
    juce::File getPresetFile() const { return presetFile; }

    //==========================================================================
    // Samples (fil de l'interface)

    /** Charge un fichier dans une lane, en arriere-plan. */
    void loadSampleAsync (int lane, const juce::File& file);
    void clearSample (int lane);
    /** Dernier message d'erreur de chargement (vide si tout va bien). */
    juce::String getLoadError (int lane) const;
    bool isLoading (int lane) const noexcept { return loading[(size_t) lane].load() > 0; }

    //==========================================================================
    // Warp (fil de l'interface)

    std::vector<ccb::granular::WarpMarker> getMarkers (int lane) const;
    /** Remplace les marqueurs (remis en ordre) ; le warp est recalcule en arriere-plan. */
    void setMarkers (int lane, std::vector<ccb::granular::WarpMarker> markers);
    std::vector<double> getTransients (int lane) const;
    /** Vrai tant que la version warpee n'est pas a jour. */
    bool isWarpPending (int lane) const;
    /** Vrai pendant le calcul des couches tonal / transitoires. */
    bool isSeparating (int lane) const noexcept { return separating[(size_t) lane].load(); }
    /** Travail de fond du fil principal (corbeille, tempo detecte, warp) : appele par
        le timer, ou directement par les outils de test sans boucle de messages. */
    void pollBackgroundWork() { timerCallback(); }

    /** Reglage propre au plugin (non automatisable). */
    static constexpr const char* analyzerID = "ccb_analyzer";

    /** Taille de la fenetre, gardee dans l'etat du projet. */
    static constexpr int baseWidth = 1480, baseHeight = 1000;
    std::atomic<int> uiWidth { 1110 }, uiHeight { 750 };   // 75 % par defaut

    static constexpr int stateVersion = 1;

private:
    void timerCallback() override;
    void updateWarp (int lane);
    void updateLayers (int lane);
    juce::String warpKey (int lane) const;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    ccb::granular::GranularEngine engine;
    ccb::FilterProcessor filter;
    ccb::MultibandProcessor multiband;
    juce::String presetName { "Sans titre" };
    juce::File presetFile;
    std::atomic<float>* masterParam = nullptr;
    juce::SmoothedValue<float> masterGain;

    juce::ThreadPool loader { 1 };
    std::array<std::atomic<int>, ccb::granular::numLanes> loading {};
    std::array<juce::String, ccb::granular::numLanes> loadErrors;

    struct WarpState
    {
        std::vector<ccb::granular::WarpMarker> markers;
        std::vector<double> transients;
        double markerBpm = 120.0;      // tempo d'origine pour lequel les marqueurs sont poses
        int markerVersion = 0;
        bool resetPending = false;     // sample tout juste charge : tempo detecte + marqueurs par defaut
        double detectedBpm = 120.0;
        juce::String renderedKey;
        bool rendering = false;
    };
    std::array<WarpState, ccb::granular::numLanes> warpStates;
    mutable juce::CriticalSection warpLock;
    std::array<std::atomic<bool>, ccb::granular::numLanes> separating {};
    std::atomic<bool> shuttingDown { false };
    mutable juce::CriticalSection errorLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBGranularProcessor)
};
