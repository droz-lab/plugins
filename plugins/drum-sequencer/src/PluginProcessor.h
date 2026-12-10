#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>

#include "moteur/Generateur.h"

#include <array>
#include <atomic>

/** Boite a rythme generative : invente un groove par style, le joue cale sur l'hote et l'envoie en MIDI
    (une note par piste, sur un canal). La sortie audio ne porte que le son d'ecoute (optionnel). */
class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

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

    //==============================================================================
    // Fil de l'interface
    /** Reglages de generation tels qu'ils sont maintenant (parametres + mutations par piste). */
    dds::Reglages reglages() const;
    dds::Calques calques() const;
    /** Muter : dose 5 = nouvelle graine ; 1 a 4 = quelques pistes changent de cellules. */
    void muter();
    /** Charger un style : remet le swing du style. */
    void choisirStyle (int rang);
    bool piste_muette (int v) const;

    juce::AudioProcessorValueTreeState apvts;

    static constexpr int baseWidth = 1120, baseHeight = 760;
    std::atomic<int> editorWidth { 1120 }, editorHeight { 760 };

    // Audio -> interface (valeurs simples seulement)
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<bool> hostPlaying { false };
    std::atomic<int> mesureJouee { -1 }, pasJoue { -1 };
    std::array<std::atomic<uint32_t>, dds::nbPistes> coups {};
    std::array<std::atomic<int>, dds::nbPistes> decalage {}; // mutation piste par piste (gardee dans l'etat)

    // Pour les tests : un evenement joue (note MIDI, piste)
    struct Evenement
    {
        double ppq;
        int piste;
        int vel;
        bool on;
    };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void lireReglages();
    void toutesNotesOff (juce::MidiBuffer& midi, int sample);
    void rendreEcoute (juce::AudioBuffer<float>& buffer);
    void declencher (int piste, float vel);

    // Fil audio
    dds::Reglages courant, genere;
    dds::Calques cq;
    dds::Kit kit;
    dds::Motif partieA, partieB;
    bool aGenerer = true;
    bool wasPlaying = false;
    double expectedPpq = 0.0;
    double sampleRate = 48000.0;
    juce::MidiBuffer sortie, reserve; // reserves dans prepareToPlay : addEvent n'y alloue pas
    bool reserveEchangee = false;
    void livrer (juce::MidiBuffer& midi) noexcept;

    struct Ev
    {
        int sample;
        int piste;
        int note;
        int vel; // 0 = note-off
    };
    static constexpr int maxEv = 2048;
    std::array<Ev, maxEv> evs {};
    int nbEv = 0;

    // Son d'ecoute : une voix par piste
    struct Voix
    {
        double phase = 0.0, phase2 = 0.0, f0 = 100.0, f1 = 100.0, f2 = 0.0, sweep = 1.0, t = 0.0;
        float ton = 0.0f, envTon = 0.0f, decTon = 0.0f;
        float bruit = 0.0f, envBruit = 0.0f, decBruit = 0.0f;
        int forme = 0, filtre = 0; // forme : 0 sinus, 1 triangle, 2 carre ; filtre : 0 aucun, 1 passe-haut, 2 passe-bande
        float g = 0.0f, k = 1.0f, ic1 = 0.0f, ic2 = 0.0f;
        float pan = 0.5f;
        int claque = 0; // clap : 3 petits coups
        double tClaque = 0.0;
        bool metal = false;          // cymbales : six carres desaccordes (facon 808) au lieu du bruit blanc
        double phm[6] {};
        double echelleMetal = 1.0;
    };
    std::array<Voix, dds::nbPistes> voix;
    uint32_t alea = 0x12345678u;
    droz::Smoother volumeEcoute;

    // Parametres
    std::atomic<float>* pStyle = nullptr;
    std::atomic<float>* pIntensite = nullptr;
    std::atomic<float>* pDensite = nullptr;
    std::atomic<float>* pComplexite = nullptr;
    std::atomic<float>* pSymetrie = nullptr;
    std::atomic<float>* pEnergie = nullptr;
    std::atomic<float>* pVariation = nullptr;
    std::atomic<float>* pSwing = nullptr;
    std::atomic<float>* pHumain = nullptr;
    std::atomic<float>* pForme = nullptr;
    std::atomic<float>* pGraine = nullptr;
    std::atomic<float>* pDose = nullptr;
    std::atomic<float>* pFills = nullptr;
    std::atomic<float>* pLongueurFill = nullptr;
    std::atomic<float>* pCanal = nullptr;
    std::atomic<float>* pEcoute = nullptr;
    std::atomic<float>* pVolumeEcoute = nullptr;
    std::array<std::atomic<float>*, 4> pVar {}, pFill {};
    std::array<std::atomic<float>*, dds::nbPistes> pMuet {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};

namespace ddsui
{
const juce::StringArray& nomsStyles();
const juce::StringArray& nomsFormes();
juce::String nomPiste (const dds::Kit& kit, int v);
} // namespace ddsui
