#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>

#include "Jeu.h"

#include <atomic>

class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override { instrument.couper(); }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; } // la tenue entre deux notes, puis le relachement

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    /** Le profil de joueur : garde sur cette machine, repris par chaque nouvelle instance. Un projet rouvert garde
        le sien. Fil de l'interface seulement. Rend faux si le fichier n'a pas pu s'ecrire. */
    bool garderProfil() const;

    bool auClavier() const noexcept { return lireProfil().source == roseau::Source::clavier; }

    juce::AudioProcessorValueTreeState apvts;

    // Taille de la fenetre : gardee dans l'etat du plugin, sinon le DAW la perd a la reouverture.
    // Zero tant que la fenetre n'a jamais ete ouverte : l'interface choisit alors selon l'ecran.
    static constexpr int largeurDeBase = 1100, hauteurDeBase = 640;
    std::atomic<int> editorWidth { 0 }, editorHeight { 0 };
    std::atomic<int> page { 0 }; // 0 = Jouer, 1 = Profil

    // Pour le visuel : les gestes tels que le plugin les comprend, au dernier bloc.
    std::atomic<float> souffle { 0.0f }, tangage { 0.0f }, tempsDeGlisse { 0.0f }, roulis { 0.0f };
    std::atomic<bool> souffleRecu { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::File fichierDuProfil();
    void reprendreProfil();
    void publierGestes() noexcept;
    roseau::Profil lireProfil() const noexcept;
    roseau::Facade lireFacade() const noexcept;

    struct Lecture
    {
        std::atomic<float>*son, *ouverture, *eclat, *timbre, *epaisseur, *chaleur, *glisse, *tangage, *volume,
            *source, *courbe, *lissage, *glisseMin, *glisseCourbe, *roulisRepos, *ccGlisse, *zone, *ccTimbre, *molette;
    } lu {};
    droz::Smoother volume;
    roseau::Instrument instrument;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
