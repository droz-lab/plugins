#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/boson.h>
#include <droz/dsp.h>
#include <droz/jeu.h>

#include "moteur/Compositeur.h"
#include "moteur/Interprete.h"

#include <array>
#include <atomic>
#include <vector>

/** Droz Orbiter : un generateur MIDI a roles qui suit Cosmogony (FICHE.md). */
class PluginProcessor final : public juce::AudioProcessor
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
    std::atomic<int> editorWidth { 1000 }, editorHeight { 700 };

    // --- Gestes (interface, notes de commande) : traites par l'atelier, hors temps reel ---
    enum class Geste : int { regenerer = 0, muter, revenir, garder };
    void demander (Geste g) noexcept;

    // --- Ce que l'interface lit (copies sous verrou court, jamais depuis le fil audio) ---
    struct Vue
    {
        gen::Table table;
        gen::Harmonie harmonie;
        double position = 0.0;  // en noires dans le cycle
        bool relie = false, lecture = false, gele = false;
        int palier = 0;
        juce::String message;
    };
    void lireVue (Vue&) const;

    /** Pour les tests : compose et interprete tout de suite (sans attendre l'atelier). */
    void composerMaintenant();

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct Atelier;
    friend struct Atelier;
    void travailler();       // un tour de l'atelier
    void appliquerNote (int note) noexcept;

    // Parametres
    std::atomic<float>* pRole = nullptr;
    std::atomic<float>* pMoteur = nullptr;
    std::atomic<float>* pJeu = nullptr;
    std::atomic<float>* pVie = nullptr;
    std::atomic<float>* pOctave = nullptr;
    std::atomic<float>* pEnergieSource = nullptr;
    std::atomic<float>* pEnergieFixe = nullptr;
    std::atomic<float>* pStyle = nullptr;
    std::atomic<float>* pQuantif = nullptr;
    std::atomic<float>* pFreeze = nullptr;
    std::atomic<float>* pFreezeMesures = nullptr;
    std::atomic<float>* pBus = nullptr;
    std::atomic<float>* pCanal = nullptr;
    std::atomic<float>* pCanalCmd = nullptr;
    std::atomic<float>* pEcoute = nullptr;

    // Idee : graine et mutation (gardees dans l'etat), historique pour Revenir
    std::atomic<uint64_t> graine { 0x5EEDull };
    std::atomic<uint32_t> mutation { 0 };
    std::vector<std::pair<uint64_t, uint32_t>> historique; // atelier seulement
    std::atomic<uint32_t> gestes { 0 };                    // bits : Geste demandes

    // Boson
    droz::boson::Lien boson;
    droz::boson::LienJeu bosonJeu;
    uint64_t instance = 0;
    uint32_t curseurEvenements = 0;
    int compteurPresence = 0;

    // Atelier (fil hors temps reel)
    std::unique_ptr<Atelier> atelier;
    gen::Idee idee;
    uint64_t cleIdee = 0;
    uint64_t cleTable = 0;
    uint32_t versionTable = 0;
    juce::String message;

    // Table publiee (atelier -> audio) et table jouee
    juce::SpinLock verrouTable;
    gen::Table tablePubliee;
    bool tableChange = false;          // vrai : un changement de contenu (quantifie), faux : l'evolution d'un cycle
    uint32_t cycleTablePubliee = 0;
    gen::Table tableJouee, tableAttente;
    bool attente = false, attenteChange = false;
    uint32_t attenteCycle = 0;
    uint32_t versionVue = 0;

    // Vue (atelier et audio -> interface)
    mutable juce::SpinLock verrouVue;
    gen::Harmonie harmonieVue;
    std::atomic<double> positionVue { 0.0 };
    std::atomic<bool> lectureVue { false }, relieVue { false }, geleVue { false };
    std::atomic<int> palierVue { 0 };

    // Lecture (fil audio)
    std::atomic<uint32_t> cycleCourant { 0 };
    double sr = 44100.0;
    bool jouait = false;
    double dernierPpq = -1.0;
    struct Active { int8_t note = -1; double fin = 0.0; };
    std::array<Active, 128> actives {};
    double freezeDebut = -1.0;
    int dernierCanal = 1;

    // Ecoute : petite synthese d'esquisse
    struct Voix { int note = -1; double phase = 0.0, inc = 0.0; float env = 0.0f; bool relache = true; float force = 0.0f; };
    std::array<Voix, 8> voix {};
    void ecouteNote (int note, int force, bool on) noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
