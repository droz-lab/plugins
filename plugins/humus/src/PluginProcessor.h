#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>

#include "moteur/Moteur.h"

#include <atomic>

class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();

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
    double getTailLengthSeconds() const override { return 4.0; } // le plus long relachement (Frotte, Duree a fond)

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    /** Les reglages du moteur lus dans les parametres : sert au fil audio et au dessin de l'interface. */
    humus::Reglages lireReglages() const noexcept;

    juce::AudioProcessorValueTreeState apvts;

    // Taille de la fenetre : gardee dans l'etat du plugin, sinon le DAW la perd a la reouverture.
    std::atomic<int> editorWidth { 820 }, editorHeight { 480 };
    // Page de reglages montree (0 = les macros) : gardee dans l'etat, comme la taille.
    std::atomic<int> page { 0 };
    // Pour le visuel : niveau de sortie (crete du dernier bloc) et nombre de voix qui sonnent.
    std::atomic<float> niveauSortie { 0.0f };
    std::atomic<int> voixActives { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    /** Les parametres lus par le fil audio, dans l'ordre de `createLayout`. */
    struct Lecture
    {
        std::atomic<float>*volume, *formeA, *epaisseurA, *coupure1, *resonance1, *balayage1, *duree, *saturation, *role,
            *geste, *filtre1, *glisse, *modeGlisse, *accent, *suivi1, *phase,
            *moteurA, *niveauA, *octaveA, *accordA, *finA,
            *moteurB, *formeB, *epaisseurB, *niveauB, *octaveB, *accordB, *finB,
            *grave, *graveOctave, *graveForme, *bruit, *bruitCouleur,
            *filtre2, *coupure2, *resonance2, *balayage2, *suivi2, *routage,
            *energie, *souffle, *eclat, *timbre, *epaisseur, *mouvement, *espace;
    } lu {};
    droz::Smoother volume;
    humus::Moteur moteur;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
