#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>
#include <droz/boson.h>

#include "Moteur.h"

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
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // --- Commandes de l'interface vers le fil audio (file sans verrou ni allocation) ---
    enum class Ordre : uint8_t { drop, annulerDrop, sauverSnapshot, armerSnapshot, verrouBus };
    struct Commande { Ordre ordre; int8_t index = 0; int8_t option = 0; uint8_t fondu = 0; float valeur = 0.0f; };
    /** Appelable depuis l'interface. Faux si la file est pleine (l'ordre est perdu, rien ne casse). */
    bool envoyer (const Commande& c) noexcept;

    // --- Ce que l'interface affiche (ecrit par le fil audio) ---
    std::atomic<int> phaseDrop { 0 }, snapshotArme { -1 }, snapshotCourant { -1 };
    std::atomic<int> toniqueEntendue { 9 }, modeEntendu { 1 }, transpoEntendue { 0 };
    std::atomic<bool> meneur { false }, tonaliteEnAttente { false };
    std::atomic<float> energieEntendue { 0.5f };
    std::atomic<uint32_t> snapshotsPleins { 0 }; // un bit par case
    bool bosonPartage() const noexcept { return lien.partage(); }

    // Taille de la fenetre : gardee dans l'etat du plugin, sinon le DAW la perd a la reouverture.
    std::atomic<int> editorWidth { 800 }, editorHeight { 420 };

    ~PluginProcessor() override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    cosmo::Reglages lireReglages() const noexcept;
    void executer (const Commande& c) noexcept;
    void echangerSnapshots() noexcept;

    droz::boson::Lien lien;
    cosmo::Moteur moteur;
    uint64_t instance = 0;

    juce::AbstractFifo fileCommandes { 64 };
    std::array<Commande, 64> commandes {};

    // Snapshots : copie de taille fixe sous SpinLock (etat du plugin <-> fil audio).
    juce::SpinLock verrouSnapshots;
    std::array<cosmo::Snapshot, cosmo::nbSnapshots> copieSnapshots {}, snapshotsEntrants {};
    std::atomic<bool> snapshotsArrives { false };
    bool snapshotsAPublier = false;

    // Horloge propre quand l'hote ne joue pas (pour que les drops marchent aussi transport arrete).
    double horloge = 0.0, sampleRate = 48000.0, dernierTempo = 120.0;

    // Valeurs lues sur le fil audio (pointeurs de l'APVTS, jamais d'allocation).
    std::atomic<float>* energie = nullptr;
    std::atomic<float>* p[7] {}; // tonique, mode, transposition, quantification, montee, respiration, intensite
    droz::Smoother energieLissee;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
