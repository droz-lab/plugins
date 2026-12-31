#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/boson.h>
#include <droz/dsp.h>

// Presets.h et canopee/ : par leur chemin, dans plugins/humus/src.
#include "Huit.h"
#include "Presets.h"
#include "canopee/Canopee.h"
#include "canopee/Dosages.h"
#include "canopee/Live.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <utility>
#include <vector>

class PluginProcessor final : public juce::AudioProcessor, private juce::AsyncUpdater, private juce::AudioProcessorValueTreeState::Listener
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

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
    /** Le nom de la piste donne le role, tant que personne n'en a choisi un. */
    void updateTrackProperties (const TrackProperties&) override;

    static constexpr int nombreDeRoles = 9;
    canopee::Role role() const noexcept { return static_cast<canopee::Role> (juce::jlimit (0, nombreDeRoles - 1, juce::roundToInt (roleLu->load()))); }
    /** Le role qu'un nom de piste laisse deviner, Libre s'il ne dit rien. */
    static canopee::Role roleDuNom (const juce::String& nomDePiste);

    //==============================================================================
    // Les presets, sur le fil de l'interface. Un preset pose les reglages du mode Piste, les huit arbres et la pompe ; le role,
    // Espace, Sortie, Volume et tout le mode Mix restent.

    /** 1 a humus::nombreDePresets, 0 si aucun. */
    int presetCourant() const noexcept { return preset.load(); }
    bool presetModifie() const;
    void poserPreset (int numero);
    /** Rend les reglages d'avant le dernier preset. Un second appel revient. */
    void revenir();
    bool peutRevenir() const noexcept { return ! avant.empty() && ! avantPerime.load(); }
    /** A appeler quand la personne vient de choisir un role : un preset non retouche le suit. */
    void roleChoisi (canopee::Role ancien);

    // Le mode Mix : un morceau entier, un geste par arbre, rien au repos.
    bool enMix() const noexcept { return arbres.enMix(); }
    /** Tous les gestes du mode Mix a zero. Sur le fil de l'interface. Les queues finissent seules. */
    void toutRelacher();

    juce::AudioProcessorValueTreeState apvts;

    // Taille de la fenetre : gardee dans l'etat du plugin, sinon le DAW la perd a la reouverture. Zero : pas encore choisie.
    std::atomic<int> editorWidth { 0 }, editorHeight { 0 };

    // Pour l'ecran.
    std::atomic<double> lieu { 0.0 };           // la position du morceau, en noires
    std::atomic<float> ouverturePompe { 1.0f }; // ce que la pompe laisse passer
    std::atomic<float> ouvertureDuLive { 0.0f }; // ou en est la montee de Cosmogony
    std::atomic<int> sourceDuKick { 0 };         // canopee::Live::Kick
    // Ce que chaque arbre ajoute au son, voie gauche puis droite, dans un anneau rempli seulement quand une fenetre
    // l'ecoute. `teteEcoute` est la prochaine case, donc la plus ancienne.
    static constexpr int tailleEcoute = 4096;
    using Anneau = std::array<std::array<std::atomic<float>, tailleEcoute>, 2>;
    std::array<Anneau, canopee::Prises::nombre> ecoute {}; // dans l'ordre du signal
    std::atomic<std::uint32_t> teteEcoute { 0 };
    std::atomic<int> ecoutes { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleAsyncUpdate() override; // le nom de la piste est arrive, ou « Tout relacher » vient de l'hote
    void parameterChanged (const juce::String&, float) override;
    void suivreLeNom();
    canopee::Reglages lire() const noexcept;
    float gainDeSortie() const noexcept;
    void suivre (int numSamples); // le transport, Boson et les reglages, au debut d'un bloc
    using Valeurs = std::vector<std::pair<juce::RangedAudioParameter*, float>>; // en unites des parametres
    Valeurs valeursDe (int numero, canopee::Role) const;
    Valeurs valeursDuMoment() const;
    static void appliquer (const Valeurs&);
    static bool pareil (const Valeurs&);

    std::atomic<float>*roleLu = nullptr, *espaceLu = nullptr, *sortieLue = nullptr, *volumeLu = nullptr;
    canopee::ParametresHuit arbres;
    std::atomic<int> preset { 0 };
    std::atomic<bool> roleFixe { false }; // quelqu'un a choisi le role : le nom de la piste ne compte plus
    Valeurs avant;
    int presetAvant = 0;
    std::atomic<bool> avantPerime { false }; // un etat charge, peut-etre d'un autre fil, rend « Avant » caduc
    juce::CriticalSection verrouDuNom; // jamais pris par le fil audio
    juce::String nomDePiste;

    static constexpr int tranche = 256;
    std::atomic<bool> aRelacher { false }, nomArrive { false };
    canopee::Canopee effets;
    canopee::JeunesArbres jeunes;
    canopee::Live live;
    droz::boson::Lien boson;
    droz::Smoother volume;
    std::array<float, tranche> gauche {}, droite {};
    std::array<std::array<canopee::Stereo, tranche>, canopee::Prises::nombre> prises {};
    double frequence = 48000.0, noires = 0.0;
    std::atomic<double> bpm { 120.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
