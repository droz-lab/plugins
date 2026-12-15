#pragma once

#include "Parametres.h"
#include "Pool.h"
#include "moteur/DonneesPool.h"
#include "moteur/Lecteur.h"
#include "moteur/Master.h"
#include "moteur/Types.h"

#include <juce_audio_utils/juce_audio_utils.h>

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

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

    juce::AudioProcessorValueTreeState apvts;
    pf::LecteurParametres params { apvts };

    std::atomic<int> editorWidth { 1120 }, editorHeight { 704 };
    /** Interrupteur Animations de l'interface (confettis, Generate magique, break vivant), garde dans l'etat. */
    std::atomic<bool> animations { true };
    bool animationsAllumees() const { return animations.load(); }

    //==========================================================================
    // Cote interface (fil des messages).

    /** Lit ce que le fil audio a publie (fill genere sur une note). Vrai si le fill courant a change. */
    bool recevoirDuFilAudio();

    const pf::Fill& fillCourant() const { return courant; }
    /** Remplace le fill courant (generation, edition, historique). */
    void definirFill (const pf::Fill& f, bool historique);

    void generer (std::uint32_t seed, bool ecouter);
    void genererAuHasard (bool ecouter);
    void muter();
    /** Generate et Mutate sur la selection du break : seuls les coups qui partent dans [debut, fin[ changent. */
    void genererDans (int debut, int fin);
    void muterDans (int debut, int fin);
    /** Le pad densite / complexite a bouge : meme graine, nouvelle grille ; courbes gardees ; pas d'historique. */
    void regenererEnDirect (int debut = -1, int fin = -1);
    /** Boutons reset des courbes : 0 = accents (80 %), 1 = pitch, 2 = tightness, 3 = Haas (a 0). */
    void resetCourbe (int quelle);
    /** Des du break : 0 = accents, 1 = pitch, 2 = tightness, 3 = Haas. */
    /** De d'une courbe : tire la courbe entiere, ou seulement les pas de [debut, fin) (en tics) si fin > debut. */
    void aleaCourbe (int quelle, int debut = 0, int fin = 0);
    /** Page Effets : Random (gaussien autour du depart, largeur = Chaos) et Reset (tout au depart, ordre compris). */
    void effetsAuHasard();
    void effetsAuDepart();
    /** Lanes "+" : un coup du son `son` sur le premier pas libre. Renvoie un message d'erreur, vide si c'est fait. */
    juce::String ajouterSonAuFill (int son);
    /** Un son du tag `tag` absent du fill, tire selon les poids ; -1 s'il n'y en a pas. */
    int sonAuHasard (int tag) const;
    /** Le son k peut-il sortir d'un Generate : one-shot ou tranche, non exclu, poids > 0, son type coche dans le pool. */
    bool sonTirable (int k) const;
    /** Lanes : le son `ancien` est remplace par `nouveau` dans tout le fill. */
    void remplacerSon (int ancien, int nouveau);
    void ecouterFill();
    void ecouterSon (int index);

    bool annuler();
    bool refaire();
    int positionHistorique() const { return indexHisto; }
    int tailleHistorique() const { return static_cast<int> (historique.size()); }
    bool allerA (int index);

    // Pool
    juce::String ajouterFichiers (const juce::StringArray& fichiers);
    void supprimerSon (int index);
    void changerGenre (int index, pf::Genre g);
    void redecouper (int index, float sensibilite);
    void appliquerCoupes (int index, const std::vector<int>& coupes);
    std::vector<int> coupesPour (int index, float sensibilite) const;
    void modifierSon (int index, const std::function<void (pf::Son&)>& f, bool retirer);
    /** Fade All : le meme fondu d'entree et de sortie (ms) pour tous les sons du pool. */
    void fondusPourTous (float entreeMs, float sortieMs);
    void viderPool();
    void ajouterKitUsine();
    /** Explorateur du kit d'usine : ajouter un son, savoir s'il est la, l'ecouter sans l'ajouter. */
    bool ajouterSonUsine (int index);
    bool aSonUsine (int index) const;
    /** Types que la generation peut tirer (cases de la page Pool, un bit par tag, gardees avec le pool). */
    std::uint8_t typesGeneration() const;
    void typesGeneration (std::uint8_t masque);
    void ecouterUsine (int index);
    const pf::Pool& pool() const { return modele; }
    int versionPool() const { return compteurPool.load(); }

    // Presets (un preset rappelle tout : sons du pool, break, generation, FX).
    bool sauverPreset (const juce::File& f, bool avecPool = true);
    bool chargerPreset (const juce::File& f);
    /** Dossier des presets de l'utilisateur (Droz/Patafill/Presets dans ses donnees d'application). */
    static juce::File dossierPresets();
    /** Presets de l'utilisateur, sous-dossiers compris, tries par chemin. */
    static juce::Array<juce::File> presetsUtilisateur();
    /** Presets d'usine compiles dans le plugin (fichiers .patafill du dossier presets), par categorie puis par nom ;
        le premier est toujours « Init ». */
    static juce::StringArray presetsUsine();
    /** Categorie (dossier) du preset d'usine i, vide pour Init. */
    static juce::String categorieUsine (int index);
    bool chargerPresetUsine (int index);
    /** Nom du preset charge ou sauve en dernier (vide : aucun). Fil des messages. */
    juce::String nomPreset;
    /** Fichier du preset de l'utilisateur charge ou sauve en dernier (vide : preset d'usine ou aucun) : la
        disquette l'ecrase directement. Garde dans l'etat du projet, jamais dans un preset. */
    juce::File fichierPreset;

    // Glisser vers le DAW : rend le fill courant en WAV dans le dossier temporaire.
    juce::File rendreFichier (bool queue);
    /** Un son du pool en WAV (sa region, ses fondus), a glisser dans l'arrangement. Fichier vide si impossible. */
    juce::File exporterSon (int index);
    juce::AudioBuffer<float> rendreFillCourant (bool queue, double& srOut);

    // Etat de lecture pour l'interface
    double ticLecture() const { return tic.load(); }
    double bpmHote() const { return bpm.load(); }
    int signatureNum() const { return sigNum.load(); }
    int signatureDen() const { return sigDen.load(); }

    juce::String dernierMessage;

    /** Ordre des modules de la chaine master (4 bits par place, voir pf::ordreDefaut). */
    pf::Ordre ordreEffets() const { return ordre.load(); }
    void definirOrdreEffets (pf::Ordre o)
    {
        if (pf::ordreValide (o))
            ordre.store (o);
    }

    /** Mesures de la chaine master (ecrans de la page Effets). */
    pf::Mesures mesures;
    double frequence() const { return sampleRateCourant; }

private:
    void publierPhoto();
    void appliquerRemap (const pf::Pool::Remap& r);
    void envoyerAuFilAudio (const pf::Fill& f);
    pf::ParamsGen paramsGenMessage() const;
    void pousserHistorique (const pf::Fill& f);
    void genererCouvrant (pf::Fill& neuf, const pf::InfoPool& info, std::uint32_t seed, int ticsBase) const;

    juce::ValueTree etatComplet (bool avecAudio);
    void chargerEtat (const juce::ValueTree& racine, bool depuisPreset);

    // Modele du pool : fil des messages, et getState / setState (verrou ordinaire, jamais pris par l'audio).
    mutable juce::CriticalSection verrouModele;
    pf::Pool modele;
    std::atomic<int> compteurPool { 0 };

    // Photo publiee pour le fil audio (SpinLock, l'audio ne fait qu'essayer).
    juce::SpinLock verrouPhoto;
    std::shared_ptr<const pf::DonneesPool> photoPubliee;
    std::vector<std::shared_ptr<const pf::DonneesPool>> retenues; // liberees hors du fil audio
    std::shared_ptr<const pf::DonneesPool> photoAudio, photoAncienne;

    // Fill : interface -> audio
    juce::SpinLock verrouDemande;
    pf::Fill fillDemande;
    bool demandeNouvelle = false;
    // Fill : audio -> interface
    juce::SpinLock verrouGenere;
    pf::Fill fillGenere;
    bool genereNouveau = false;
    bool aPublier = false;

    // Fil audio
    pf::Fill fillAudio;
    pf::Lecteur lecteur;
    pf::Master master;
    std::uint32_t seedSuite = 1;
    std::atomic<std::uint32_t> seedSuiteEtat { 1 }, seedSuiteDemandee { 0 };
    std::atomic<bool> demandeEcoute { false };
    std::atomic<int> demandeSon { -1 };
    std::atomic<double> tic { -1.0 }, bpm { 120.0 };
    std::atomic<int> sigNum { 4 }, sigDen { 4 };
    bool notesTenues[128] {}; // fil audio : notes tenues (Gate)
    std::atomic<pf::Ordre> ordre { pf::ordreDefaut };
    // Apercu du kit d'usine : audio charge une fois (jamais libere avant le processeur), pointeur passe sous SpinLock.
    std::vector<std::unique_ptr<juce::AudioBuffer<float>>> cacheApercu;
    std::vector<double> srCacheApercu;
    juce::SpinLock verrouApercu;
    const juce::AudioBuffer<float>* apercuDemande = nullptr;
    double srApercuDemande = 48000.0;
    bool apercuNouveau = false;
    const juce::AudioBuffer<float>* apercuAudio = nullptr; // fil audio
    double posApercu = 0.0, pasApercu = 1.0;
    double sampleRateCourant = 48000.0;

    // Fil des messages
    juce::CriticalSection verrouCourant;
    pf::Fill courant;
    std::vector<pf::Fill> historique;
    int indexHisto = -1;
    std::uint32_t compteurMutation = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
