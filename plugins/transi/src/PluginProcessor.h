#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "modele/Banque.h"
#include "modele/Hasard.h"
#include "modele/Presets.h"
#include "moteur/Atelier.h"
#include "moteur/Moteur.h"

#include <atomic>

/** Droz Transi. Le modele (Etat) vit sur le fil message ; chaque changement est publie au moteur (Plan fige) et a l'atelier
    (rendu en arriere-plan). L'hote voit 44 parametres : duree, centre, dose du random, entree du master, et quatre par place de lane. */
class PluginProcessor final : public juce::AudioProcessor, private juce::Timer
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

    // ---------------------------------------------------------------- modele, fil message seulement
    const transi::Etat& etat() const noexcept { return courant; }
    /** Change l'etat et le fait entendre. Pendant un geste, appeler valider() une seule fois a la fin. */
    template <typename F> void modifier (F&& f)
    {
        if (absorber()) // l'hote vient de bouger un parametre : on part de sa valeur, on ne l'ecrase pas
            ++versionModele;
        const auto nom = courant.preset;
        f (courant);
        if (courant.preset == nom && nom.isNotEmpty() && ! nom.endsWithChar ('*'))
            courant.preset << " *"; // retouche
        publier();
    }
    /** Change ce qui ne s'entend pas (lane ouverte, reglage montre) : ni son, ni historique. */
    template <typename F> void montrer (F&& f)
    {
        f (courant);
        if (place >= 0)
            histoire[(size_t) place] = courant;
        const juce::ScopedLock sl (verrou);
        dernier = courant;
    }
    /** Range l'etat actuel dans l'historique (annuler). */
    void valider();
    template <typename F> void changer (F&& f) { modifier (std::forward<F> (f)); valider(); }
    bool peutAnnuler() const noexcept { return place > 0; }
    bool peutRetablir() const noexcept { return place + 1 < (int) histoire.size(); }
    void annuler() { aller (-1); }
    void retablir() { aller (1); }
    /** Monte a chaque changement qui ne vient pas de l'interface (projet, hote, annuler). */
    int version() const noexcept { return versionModele; }
    /** Monte quand tout l'etat est remplace (projet, annuler) : un geste en cours n'a plus de sens. */
    int remplacements() const noexcept { return nbRemplacements; }

    float dose() const noexcept { return pDose->get(); }
    juce::AudioParameterFloat& parametreDose() noexcept { return *pDose; }

    /** Reglages de l'ecran, gardes quand la fenetre se ferme, pas dans le projet. Un rang : une lane (son uid), le master (0) ou
        une courbe maitresse (-1, -2...). */
    struct Vue
    {
        int rang = 1, onglet = 0, module = -1;
        bool crayon = false, boucle = false;
        float grille = 0.25f; // en mesures, 0 = libre
        double debut = 0, fin = 1;
    } vue;

    transi::Banque banque;
    transi::Atelier atelier;
    transi::Ecoute ecoute;
    double bpm() const noexcept { return tempo.load(); }
    /** Part d'un coeur prise en ce moment par le plugin (1 = le temps reel entier), lissee. */
    float chargeActuelle() const noexcept { return charge.load(); }
    /** Compte les blocs audio : immobile, l'hote ne fait plus tourner le plugin. */
    juce::uint32 blocs() const noexcept { return nbBlocs.load(); }
    double frequenceActuelle() const noexcept { return frequence.load(); }
    /** Place de la transition lancee par une note (0..1), -1 au repos. */
    double placeNote() const noexcept { return moteur.place(); }
    void lancerNote() noexcept { noteInterface = true; }

    // Taille de la fenetre : gardee dans l'etat du plugin, sinon le DAW la perd a la reouverture.
    std::atomic<int> editorWidth { 1280 }, editorHeight { 820 };

private:
    void timerCallback() override;
    void publier();
    void aller (int d);
    void pousserParametres (const transi::Etat& e);
    void recevoirParametres();
    bool absorber();
    void lacher();
    transi::Directs directs() const noexcept;
    void lireParametres (transi::Etat& e) const;
    void rendreFond();

    juce::AudioParameterInt* pMesures = nullptr;
    juce::AudioParameterFloat *pCentre = nullptr, *pDose = nullptr, *pEntree = nullptr;
    struct ParLane { juce::AudioParameterFloat *volume = nullptr, *hauteur = nullptr, *coupe = nullptr, *passe = nullptr; };
    std::array<ParLane, transi::Etat::maxLanes> pLanes;
    /** Tous les parametres qui doublent une valeur du modele, avec la derniere valeur connue des deux cotes. */
    struct Double { juce::RangedAudioParameter* p; std::atomic<float> connu { -1.0f }; int lane, id; bool tenu = false; };
    std::vector<std::unique_ptr<Double>> doubles;
    static float& champ (transi::Etat& e, int lane, int id);

    transi::Etat courant;
    std::vector<transi::Etat> histoire;
    int place = -1, versionModele = 0, nbRemplacements = 0;

    juce::CriticalSection verrou;             // ce que d'autres fils que le fil message peuvent lire ou poser
    transi::Etat dernier;                     // copie de l'etat publie, pour la sauvegarde
    std::unique_ptr<transi::Etat> aAdopter;   // etat recu hors du fil message
    transi::PlanPtr plan;

    transi::Moteur moteur;
    std::atomic<double> tempo { 120.0 }, tempoFond { 0.0 }, frequence { 0.0 };
    std::atomic<bool> noteInterface { false };
    std::atomic<float> charge { 0.0f };
    std::atomic<juce::uint32> nbBlocs { 0 };
    std::atomic<double> queue { 10.0 };
    juce::AudioBuffer<float> sortie;
    int rendusVus = 0;
    bool lecturePrecedente = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
