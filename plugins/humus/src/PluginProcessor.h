#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/boson.h>
#include <droz/dsp.h>

#include "Cibles.h"
#include "Effets.h"
#include "EffetsParametres.h"
#include "Equilibre.h"
#include "Sons.h"
#include "canopee/Canopee.h"
#include "canopee/Live.h"
#include "frappes/Batterie.h"
#include "frappes/Fx.h"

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
    double getTailLengthSeconds() const override
    {
        // La reverb d'un kit, ou le plus long relachement (Frotte) ; avec un saule ou un sequoia, leur queue en plus.
        // Une queue peut aussi naitre du mouvement : un lien compte comme une dose.
        const auto bouge = [this] (int cible) {
            for (const auto& l : lu.liens)
                if (juce::roundToInt (l.cible->load()) == cible && l.source->load() > 0.5f)
                    return true;
            return false;
        };
        double queue = arbres.sequoia.dose->load() > 0.0f || bouge (humus::cSequoia) ? 12.0 : 0.0;
        if (arbres.saule.dose->load() > 0.0f || bouge (humus::cSaule))
        {
            // Jusqu'a -60 dB, compte a 60 a la noire, une minute au plus.
            const double retours = bouge (humus::cRetours) ? 0.97 : juce::jlimit (0.01, 0.97, 0.0097 * arbres.saule.retours->load());
            queue += juce::jmin (60.0, canopee::noires (juce::roundToInt (arbres.saule.pas->load())) * (1.0 + std::ceil (-3.0 / std::log10 (retours))));
        }
        return (joueDesFrappes (role()) ? 12.0 : 4.0) + queue;
    }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    /** Les reglages du moteur lus dans les parametres : sert au fil audio et au dessin de l'interface. */
    humus::Reglages lireReglages() const noexcept;
    /** Pareil pour les roles Batterie et FX : les huit pieces, et les macros telles que le mouvement les deplace. */
    humus::ReglagesFrappes lireFrappes (const humus::Reglages&) const noexcept;
    /** Les effets, tels que les parametres les reglent (sans le mouvement). */
    canopee::Reglages lireCanopee (const humus::Reglages&) const noexcept;
    static constexpr bool joueDesFrappes (humus::Role r) noexcept { return r == humus::Role::batterie || r == humus::Role::fx; }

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
    /** Le preset (CC 119, humus::presetDuCode) et la variante (CC 118) que Compost demande, voir humus::codeAvecVariante. N'agit que s'il est nouveau et si le cadenas est ouvert. */
    void suivreCompost (int demande);
    bool cadenasFerme() const noexcept { return lu.cadenas->load() > 0.5f; }
    humus::Role role() const noexcept { return static_cast<humus::Role> (juce::jlimit (0, humus::nombreDeRoles - 1, juce::roundToInt (lu.role->load()))); }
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
    std::atomic<float> ouverturePompe { 1.0f }; // ce que la pompe laisse passer
    /** Qui a donne le dernier coup de kick : 0 personne, 1 Compost (par un Humus Batterie), 2 le Drum Sequencer,
        3 un Humus Batterie sans Compost, ou un autre plugin. */
    std::atomic<int> sourceDuKick { 0 };
    // Le mouvement a la fin du dernier bloc : la valeur de chaque source, et ce qui s'ajoute a chaque reglage (en part
    // de sa course).
    std::array<std::atomic<float>, humus::nombreDeSources> sources {};
    std::array<std::atomic<float>, humus::nombreDeCibles> mouvements {};

    // Batterie et FX : combien de fois chaque piece a ete frappee (pour l'eclair a l'ecran), et la piece qu'un clic fait
    // sonner, -1 si aucune (le fil audio la prend et la remet a -1).
    std::array<std::atomic<std::uint32_t>, humus::nombreDePieces> frappees {};
    std::atomic<int> essai { -1 };

    // Pour la plante de l'ecran : la sortie des derniers instants, voie gauche puis droite, dans un anneau que le fil
    // audio remplit seulement quand une fenetre l'ecoute. `teteEcoute` est la prochaine case, donc la plus ancienne.
    static constexpr int tailleEcoute = 4096;
    std::array<std::array<std::atomic<float>, tailleEcoute>, 2> ecoute {};
    std::atomic<std::uint32_t> teteEcoute { 0 };
    std::atomic<int> ecoutes { 0 };
    std::atomic<std::uint32_t> notesJouees { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void lireTransport() noexcept;
    void poser (const juce::String& id, float valeur); // en unites du parametre
    void convertirMouvement (bool present);

    void timerCallback() override;
    /** Les reglages que porte un son, en unites des parametres. */
    using Valeurs = std::vector<std::pair<juce::RangedAudioParameter*, float>>;
    Valeurs valeursDe (const humus::SonUsine&) const;
    void poserLeKit(); // jamais depuis le fil audio : le premier appel pour un kit le pese
    Valeurs valeursDuMoment() const;
    void appliquer (const Valeurs&);
    static bool pareil (const Valeurs&);
    void demander (int quoi);
    void annulerDemande();

    std::atomic<int> rangSon { -1 };     // garde dans l'etat (son identifiant)
    std::atomic<int> dernierCode { 0 };  // la derniere valeur recue de Compost, garde dans l'etat
    std::atomic<int> codeRecu { 0 };     // depose par le fil audio, repris par la minuterie
    std::atomic<int> varianteRecue { 1 }; // la derniere variante recue (CC 118) : l'hote peut la livrer avant ou apres le CC 119
    bool codeVu = false;                 // minuterie : le code attend un tour, le temps que sa variante arrive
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
            *energie, *souffle, *eclat, *timbre, *epaisseur, *mouvement, *espace, *hauteur, *cadenas, *baffle, *niveauSon, *kit, *equilibre, *kick;
        struct { std::atomic<float>*forme, *calage, *pas, *hertz, *depart; } ondes[humus::nombreDOndes];
        struct { std::atomic<float>*source, *cible, *dose; } liens[humus::nombreDeLiens];
        struct { std::atomic<float>*hauteur, *longueur, *couleur, *niveau; } pieces[humus::nombreDePieces];
    } lu {};
    /** Le gain de sortie, apres les effets : Volume, equilibre du preset et, pour les frappes, Niveau du son. */
    float gainDeSortie (const humus::Reglages&) const noexcept;
    canopee::Parametres arbres; // les vingt reglages des effets
    droz::Smoother volume;
    humus::Moteur moteur;
    // Batterie et FX. Le moteur ci-dessus tourne toujours : il finit ses notes quand on change de role, et ses Ondes
    // font bouger les macros des frappes.
    humus::Batterie batterie;
    humus::Fx fx;
    int reposBatterie = 0, reposFx = 0; // echantillons de silence exact depuis le dernier son
    int reposMax = 0; // quatre secondes, plus long que l'echo le plus lent (2,25 s a 20 BPM) : passe ce temps, plus de calcul
    bool etaitEnFx = false;
    int grille = 0; // le mouvement regle les frappes tous les 64 echantillons, quelle que soit la taille du bloc
    bool enLecture = false;

    // Les effets, apres tout le reste. Le kick vient de Boson : un Humus Batterie l'y ecrit au nom de Compost, le Drum
    // Sequencer y ecrit le sien.
    void ecouterBoson (int numSamples) noexcept;
    void reglerLesEffets (const humus::Reglages&) noexcept;
    canopee::Canopee effets;
    droz::boson::Lien boson;
    canopee::Live live;
    double frequence = 48000.0;                  // celle de prepareToPlay
    double tempo = 120.0, positionNoires = 0.0; // au debut du bloc
    bool compostLa = false;                     // Compost a parle : il passe devant Cosmogony

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
