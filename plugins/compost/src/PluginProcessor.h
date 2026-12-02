#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>

#include "Chef.h"
#include "Motifs.h"

#include <atomic>
#include <cstdint>

/** Etat commun aux instances chargees dans le meme processus : le chef y ecrit, les pupitres y lisent.
    C'est l'hypothese que l'essai dans Live verifie. Un hote qui isole ses plugins donne un etat par instance. */
struct Partage
{
    std::atomic<int> instances { 0 };
    std::atomic<int> chefs { 0 };
    std::atomic<int> tonique { 9 };
};
Partage& partage() noexcept;

class PluginProcessor final : public juce::AudioProcessor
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
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    /** Ecrit 4 mesures du role courant dans un fichier MIDI temporaire (fil de l'interface). */
    juce::File ecrireClip() const;

    static juce::StringArray nomsDesRoles();   // Basse, Accords (version_etat 2)
    static juce::StringArray nomsDesModes();   // modesDuPlugin, nommes comme dans la base
    static juce::StringArray nomsDesNotes();

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<int> editorWidth { 640 }, editorHeight { 400 };

    // Lu par l'interface, ecrit par le fil audio.
    std::atomic<double> vuPpq { 0.0 }, vuBpm { 0.0 };
    std::atomic<bool> vuLecture { false };
    std::atomic<int> vuTonique { 9 };
    std::atomic<bool> vuChefPresent { false };

    // Base de connaissances embarquee (src/Savoir.h), lue a la construction, sur le fil de message : la premiere
    // instance du processus l'analyse (environ 50 ms), les suivantes la retrouvent.
    const bool baseValide;

    // Reglages du chef lus dans les parametres (atomiques) : le fil du chef s'en sert. Faux si l'instance est pupitre.
    bool reglagesDuChef (compost_plugin::Reglages&) const noexcept;

    // Le chef (src/Chef.h) : compose hors du fil audio, publie une table fixe. Cree a la construction.
    compost_plugin::Chef& chef() noexcept { return *compositeur; }

    // Copie de la table vue par le fil audio au dernier bloc (pour les tests : numero de la table utilisee).
    std::atomic<std::uint32_t> vuNumeroTable { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct Active
    {
        bool tenue = false;
        int canal = 1, hauteur = 60;
        double finPpq = 0.0;
    };

    struct Voix
    {
        bool libre = true, tenue = false, attaque = false;
        int canal = 1, hauteur = 60;
        double phase = 0.0, increment = 0.0;
        float enveloppe = 0.0f, niveau = 0.0f;
    };

    void declarerChef (bool chef) noexcept;
    void toutCouper (int echantillon) noexcept;
    Active* jouer (int canal, const compost_essai::Note& note, double debutPpq, int echantillon) noexcept;
    void rendreTemoin (juce::AudioBuffer<float>& buffer) noexcept;
    void voixOn (int canal, int hauteur, int velocite) noexcept;
    void voixOff (int canal, int hauteur) noexcept;

    std::atomic<float>* pMode = nullptr;
    std::atomic<float>* pRole = nullptr;
    std::atomic<float>* pTonique = nullptr;
    std::atomic<float>* pSortie = nullptr;
    std::atomic<float>* pTemoin = nullptr;
    std::atomic<float>* pGamme = nullptr;
    std::atomic<float>* pStyle = nullptr;
    std::atomic<float>* pSurprise = nullptr;
    std::atomic<float>* pGraine = nullptr;
    std::atomic<float>* pAccords = nullptr;
    std::atomic<float>* pSons = nullptr;
    std::atomic<float>* pRythme = nullptr;
    std::atomic<float>* pTexture = nullptr;

    std::unique_ptr<compost_plugin::Chef> compositeur;
    compost_plugin::Table tableAudio; // copie du fil audio, mise a jour par Chef::lire (lecture : etape 3)

    static constexpr int maxActives = 48;
    static constexpr int maxVoix = 8;
    Active actives[maxActives];
    Voix voix[maxVoix];
    juce::MidiBuffer sortieMidi; // reservee dans prepareToPlay, recopiee dans le tampon de l'hote

    droz::Smoother temoin;
    double frequence = 48000.0;
    float coefAttaque = 0.0f, coefTenue = 0.0f, coefRelache = 0.0f;

    bool enLecture = false;
    bool chefDeclare = false;
    double ppqAttendu = 0.0;
    std::int64_t prochainPas = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
