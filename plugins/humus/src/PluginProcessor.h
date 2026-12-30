#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>

#include "Cibles.h"
#include "Sons.h"

#include <array>
#include <atomic>
#include <utility>
#include <vector>

class PluginProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    PluginProcessor();
    ~PluginProcessor() override { stopTimer(); }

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

    //==============================================================================
    // Les sons d'usine (src/Sons.h). Tout se passe sur le fil de l'interface, sauf la reception du numero envoye par
    // Compost (CC 119), que le fil audio depose dans `codeRecu`.

    /** Le rang du dernier son pose, -1 si aucun (Humus tout neuf, ou projet d'avant les sons). */
    int sonCourant() const noexcept { return rangSon.load(); }
    /** Vrai si un reglage du son a bouge depuis qu'il est pose. */
    bool sonModifie() const;
    /** Pose un son d'un coup. Le Role, le Volume et les macros jouees ne changent pas. Le son d'avant est garde pour `revenir`. */
    void poserSon (int rang);
    /** Pose un son sans bruit : la sortie s'efface, le son change, la sortie revient (moins d'un dixieme de seconde). */
    void demanderSon (int rang);
    /** Le son qui sera la dans un instant : celui qui attend d'etre pose, sinon `sonCourant`. */
    int sonVoulu() const noexcept;
    /** Remet le son d'avant d'un coup, retouches comprises. Un second appel revient : on compare deux sons. */
    void revenir();
    /** Pareil, sans bruit : c'est ce que fait le bouton « Avant ». */
    void demanderRetour();
    bool peutRevenir() const noexcept { return ! avant.empty(); }
    /** A appeler quand la personne vient de choisir un role : un son non retouche suit le role, dans son preset. */
    void roleChoisi();
    /** La valeur du CC 119 que Compost vient d'envoyer (humus::presetDuCode). N'agit que s'il est nouveau et si le cadenas est ouvert. */
    void suivreCompost (int code);
    bool cadenasFerme() const noexcept { return lu.cadenas->load() > 0.5f; }
    humus::Role role() const noexcept { return lireReglages().role; }
    /** La derniere chose a dire dans le pied de la fenetre ; `numeroAnnonce` change a chaque nouvelle. */
    juce::String annonce;
    int numeroAnnonce = 0;

    juce::AudioProcessorValueTreeState apvts;

    // Taille de la fenetre : gardee dans l'etat du plugin, sinon le DAW la perd a la reouverture.
    // Zero : pas encore de taille gardee, l'editeur choisit la sienne a la premiere ouverture.
    std::atomic<int> editorWidth { 0 }, editorHeight { 0 };
    // Pour le visuel : niveau de sortie (crete du dernier bloc) et nombre de voix qui sonnent.
    std::atomic<float> niveauSortie { 0.0f };
    std::atomic<int> voixActives { 0 };
    // Le mouvement a la fin du dernier bloc : la valeur de chaque source, et ce qui s'ajoute a chaque reglage (en part
    // de sa course).
    std::array<std::atomic<float>, humus::nombreDeSources> sources {};
    std::array<std::atomic<float>, humus::nombreDeCibles> mouvements {};

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void lireTransport() noexcept;
    void poser (const juce::String& id, float valeur); // en unites du parametre
    void convertirMouvement (bool present);

    void timerCallback() override;
    /** Les reglages que porte un son, en unites des parametres. */
    using Valeurs = std::vector<std::pair<juce::RangedAudioParameter*, float>>;
    Valeurs valeursDe (const humus::Reglages&) const;
    Valeurs valeursDuMoment() const;
    void appliquer (const Valeurs&);
    static bool pareil (const Valeurs&);
    void demander (int quoi);
    void annulerDemande();

    std::atomic<int> rangSon { -1 };     // garde dans l'etat (son identifiant)
    std::atomic<int> dernierCode { 0 };  // la derniere valeur recue de Compost, garde dans l'etat
    std::atomic<int> codeRecu { 0 };     // depose par le fil audio, repris par la minuterie
    std::atomic<int> sonDemande { -1 };  // attend que la sortie soit effacee : un rang, -1 rien, -2 « Avant »
    std::atomic<bool> effacer { false }; // la sortie s'efface tant que c'est vrai
    std::atomic<bool> oublierAvant { false };
    int echantillonsEffaces = 0;         // fil audio : depuis quand la sortie est effacee
    int ticsAvantDePoser = 0;
    Valeurs avant;                       // le son d'avant, pour `revenir`
    int rangAvant = -1;
    droz::Smoother voile;

    /** Les parametres lus par le fil audio, dans l'ordre de `createLayout`. */
    struct Lecture
    {
        std::atomic<float>*volume, *formeA, *epaisseurA, *coupure1, *resonance1, *balayage1, *duree, *saturation, *role,
            *geste, *filtre1, *glisse, *modeGlisse, *accent, *suivi1, *phase,
            *moteurA, *niveauA, *octaveA, *accordA, *finA,
            *moteurB, *formeB, *epaisseurB, *niveauB, *octaveB, *accordB, *finB,
            *grave, *graveOctave, *graveForme, *bruit, *bruitCouleur,
            *filtre2, *coupure2, *resonance2, *balayage2, *suivi2, *routage,
            *energie, *souffle, *eclat, *timbre, *epaisseur, *mouvement, *espace, *hauteur, *cadenas, *baffle, *niveauSon;
        struct { std::atomic<float>*forme, *calage, *pas, *hertz, *depart; } ondes[humus::nombreDOndes];
        struct { std::atomic<float>*source, *cible, *dose; } liens[humus::nombreDeLiens];
    } lu {};
    droz::Smoother volume;
    humus::Moteur moteur;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
