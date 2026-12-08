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
    /** Le pad densite / complexite a bouge : meme graine, nouvelle grille ; courbes gardees ; pas d'historique. */
    void regenererEnDirect();
    /** Des du break : 0 = accents, 1 = pitch, 2 = tightness, 3 = Haas. */
    void aleaCourbe (int quelle);
    /** Page Effets : Random (gaussien autour du depart, largeur = Chaos) et Reset (tout au depart, ordre compris). */
    void effetsAuHasard();
    void effetsAuDepart();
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
    void modifierSon (int index, const std::function<void (pf::Son&)>& f, bool retirer);
    void viderPool();
    void ajouterKitUsine();
    const pf::Pool& pool() const { return modele; }
    int versionPool() const { return compteurPool.load(); }

    // Presets
    bool sauverPreset (const juce::File& f, bool avecPool);
    bool chargerPreset (const juce::File& f);

    // Glisser vers le DAW : rend le fill courant en WAV dans le dossier temporaire.
    juce::File rendreFichier (bool queue);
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

    juce::ValueTree etatComplet (bool avecAudio);
    void chargerEtat (const juce::ValueTree& racine, bool depuisPreset);

    // Modele du pool : fil des messages, et getState / setState (verrou ordinaire, jamais pris par l'audio).
    juce::CriticalSection verrouModele;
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
    std::atomic<pf::Ordre> ordre { pf::ordreDefaut };
    double sampleRateCourant = 48000.0;

    // Fil des messages
    juce::CriticalSection verrouCourant;
    pf::Fill courant;
    std::vector<pf::Fill> historique;
    int indexHisto = -1;
    std::uint32_t compteurMutation = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
