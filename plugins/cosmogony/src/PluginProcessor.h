#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>
#include <droz/boson.h>
#include <droz/pulsar.h>
#include <droz/boson2.h>
#include <droz/jeu.h>
#include <droz/mappage.h>
#include <droz/clave.h>
#include <chrono>

#include "Moteur.h"
#include "Harmonie.h"
#include "Clave.h"
#include "Recepteur.h"
#include "Tablette.h"
#include "Launchpad.h"
#include "Looper.h"
#include "Musiciens.h"
#include "Preparer.h"
#include <droz/conduite.h>
#include <droz/facade.h>

#include <atomic>
#include <vector>

class PluginProcessor final : public juce::AudioProcessor, private juce::Timer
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
    enum class Ordre : uint8_t { drop, annulerDrop, sauverSnapshot, armerSnapshot, verrouBus, recGeste, effacerGeste, longueurGeste,
                                 armerPartie, renommerPartie, viderJournal, armerGrille, choisirGrille,
                                 nouvellePrise, finirPrise, supprimerPrise, muterPrise, toutSupprimerPrises, recLooper,
                                 optionsSnapshot }; // 0.7 : option bit 1 tonalite, bit 2 partie ; fondu en mesures
    struct Commande { Ordre ordre; int8_t index = 0; int8_t option = 0; uint8_t fondu = 0; float valeur = 0.0f; };
    /** Appelable depuis l'interface. Faux si la file est pleine (l'ordre est perdu, rien ne casse). */
    bool envoyer (const Commande& c) noexcept;
    /** Le nom tape pour la partie (interface ou OSC) : a poser AVANT d'envoyer armerPartie ou renommerPartie. */
    void poserNomPartie (const juce::String& nom);
    /** 0.9 : couper, solo, fige ou regenerer une piste du live (ligne du panneau Pistes a partir de 0, sinon par nom de
        piste). Fil de l'interface. Rend le nombre de pistes touchees. */
    int piloterPiste (int ligne, const juce::String& nom, const juce::String& action, bool oui);

    // --- Parties et journal, lus par l'interface (copies sous verrouSnapshots) ---
    struct VuePartie { cosmo::Partie courante, armee; bool enAttente = false; };
    VuePartie vuePartie();
    std::vector<cosmo::Entree> journal();
    std::atomic<uint32_t> versionJournalVue { 0 };
    static juce::String texteEntree (const cosmo::Entree& e);
    std::array<cosmo::Snapshot, cosmo::nbSnapshots> snapshots();

    // --- Grilles d'accords ---
    std::array<cosmo::Grille, cosmo::nbGrilles> grilles();
    /** L'interface envoie toutes les grilles modifiees (le fil audio les prend au bloc suivant). */
    void poserGrilles (const std::array<cosmo::Grille, cosmo::nbGrilles>& g);
    std::atomic<bool> saisieClavier { false };   // les notes recues ajoutent des accords a la grille qui joue
    std::atomic<int> dureeSaisie { cosmo::ticksMesure }; // duree d'un accord saisi ou genere, en ticks (48 = 1 mesure)
    std::atomic<bool> sortieAccords { false };   // joue la grille en notes MIDI (canal 16)
    static constexpr int canalAccords = 16;
    std::atomic<int> grilleVue { 0 }, grilleArmeeVue { -1 }, pasVue { -1 };
    std::atomic<uint32_t> versionGrillesVue { 0 };
    static constexpr int baseWidth = 1280, baseHeight = 860; // l'interface se dessine a cette taille, puis a l'echelle

    // --- Galaxies (themes prepares : snapshots, grilles, tonalite) et dossier de live. Fil de l'interface seulement. ---
    static constexpr int maxGalaxies = 16;
    juce::StringArray nomsGalaxies();
    int galaxieCourante() const noexcept { return galaxieActive.load(); }
    /** Passe a la Galaxy i : la courante est d'abord gardee ; snapshots et grilles changent tout de suite, la
        tonalite de la Galaxy tombe a la quantification. */
    void changerGalaxie (int i);
    /** Ajoute une Galaxy (vide, ou copie de la courante) et y passe. Renvoie son indice, -1 si 16 deja. */
    int nouvelleGalaxie (const juce::String& nom, bool copier);
    void renommerGalaxie (int i, const juce::String& nom);
    bool supprimerGalaxie (int i);
    std::atomic<uint32_t> versionGalaxies { 0 };
    /** Le dossier de live commun (droz::univers) : Cosmogony y range ses Galaxies (cosmogony/galaxies.xml). */
    juce::String liveCourant();
    juce::StringArray lives();
    bool enregistrerLive (juce::String& erreur);
    /** Ouvre (ou cree) un live : ses Galaxies remplacent les courantes s'il en a. */
    bool ouvrirLive (const juce::String& nom, juce::String& erreur);
    bool enregistrerLiveSous (const juce::String& nom, juce::String& erreur);
    juce::File dossierLiveCosmogony();

    // --- Ce que l'interface affiche (ecrit par le fil audio) ---
    std::atomic<int> phaseDrop { 0 }, snapshotArme { -1 }, snapshotCourant { -1 };
    /** Program Change (entree MIDI) : programme 1 a 16 = case, Bank Select (CC 0) 0 a 15 = Galaxy. Une autre Galaxy
        passe par le fil de l'interface (timerCallback), puis la case est armee. */
    std::atomic<int> galaxiePC { -1 }, galaxieDemandee { -1 }, caseDemandee { -1 };
    std::atomic<int> toniqueEntendue { 9 }, modeEntendu { 1 }, transpoEntendue { 0 };
    std::atomic<bool> launchpad { false }; // notes = page master du Launchpad Mini (sinon 36 drop, 48-63 snapshots)
    std::atomic<bool> actif { false }, meneur { false }, tonaliteEnAttente { false };
    std::atomic<float> energieEntendue { 0.5f };
    std::array<std::atomic<bool>, droz::boson::nbBus> busVerrou {};
    std::array<std::atomic<float>, droz::boson::nbBus> busValeur {};
    std::atomic<int> phaseGeste { 0 };          // droz::pulsar::Phase (premiere prise sur l'energie)
    // Jeu a la main par bus (mode Entrer) : un bus verrouille garde les siens, sinon il suit les valeurs globales.
    std::array<std::atomic<float>, droz::boson::nbBus> densiteBus {}, complexiteBus {}, symetrieBus {};
    std::atomic<int> busEntre { -1 };            // bus vise par le mode Entrer, -1 = tout le live
    /** 24/12 (homogeneisation, Zomban) : notes de commande communes au DS et a Orbiter, sur un seul canal (16 par defaut).
        36-51 scenes, 52 Varier, 53 Drop (second appui = annuler), 58 Garder la scene qui joue, 59 Developper, 60 Contraster,
        61 Depouiller, 62 Annuler le drop. */
    std::atomic<int> canalCommandes { 16 };
    std::atomic<int> gesteMidi { -1 }; // geste demande par note, joue par la minuterie (fil de l'interface)
    std::atomic<int> canalLooper { 2 };          // canal MIDI des prises MIDI du looper (entree et sortie)
    // Valeurs effectives (apres looper et scenes), pour l'interface et TouchOSC
    std::atomic<float> densiteEntendue { 0.5f }, complexiteEntendue { 0.5f }, symetrieEntendue { 0.5f },
        swingEntendu { 0.0f }, humainEntendu { 0.0f };
    // Pour la grille vivante : ou on en est
    /** Valeur de l'arc (-0.5..0.5, par pas de 0.05) a la mesure `dans` d'un arc de `longueur` mesures. Meme formule que le
        Drum Sequencer. forme : 0 montee, 1 montee 2e moitie, 2 vague, 3 montee puis chute ; profondeur : 0..3 (10 a 50 %). */
    static float arcA (int forme, int profondeur, int longueur, int dans) noexcept
    {
        static constexpr float P[] = { 0.1f, 0.2f, 0.35f, 0.5f };
        if (longueur < 2)
            return 0.0f;
        const double ph = dans / double (longueur - 1);
        double a = 0.0;
        switch (juce::jlimit (0, 3, forme))
        {
            case 1: a = ph < 0.5 ? -0.5 : -0.5 + 1.4 * (ph - 0.5) / 0.5; break;
            case 2: a = -0.8 * std::cos (2.0 * juce::MathConstants<double>::pi * ph); break;
            case 3: a = ph < 0.75 ? -0.6 + 1.6 * ph / 0.75 : -0.9; break;
            default: a = -0.8 + 1.6 * ph; break;
        }
        return (float) (std::floor (a * P[juce::jlimit (0, 3, profondeur)] * 20.0 + 0.5) / 20.0);
    }
    /** Ctrl+Z (fil de l'interface) : l'historique garde l'etat apres chaque changement fait a la main (reglages, grilles,
        scenes, prises du looper, verrous), une fois stable 0.4 s. Le journal, les Galaxies, la partie en cours et la
        taille de la fenetre n'en font pas partie : annuler ne les touche pas. 64 pas. */
    void suivreHistorique();
    bool annuler();
    bool refaire();
    bool peutAnnuler() const { return ! pileAnnuler.empty(); }
    /** 0.7 : les derniers changements, le plus recent en premier (pour revenir de plusieurs pas d'un coup). */
    juce::StringArray historique() const;
    bool peutRefaire() const { return ! pileRefaire.empty(); }
    std::atomic<float> arcValeurVue { 0.0f }, arcPhaseVue { 0.0f };
    std::atomic<int> arcMesuresVue { 0 };
    std::atomic<int> longueurPriseVue { 2 };
    std::atomic<bool> recLooper { false };   // mode mapping : tout ce qu'on touche devient une prise
    std::atomic<double> positionVue { 0.0 }, debutPasVue { 0.0 }, mesureImpactVue { 0.0 }, noiresParMesureVue { 4.0 };
    std::atomic<double> debutMonteeVue { 0.0 }; // bouton Drop anime : ou la montee a commence (noires)
    std::atomic<bool> dropArmeVue { false };    // drop demande, attend la prochaine mesure
    std::atomic<bool> lectureVue { false };
    // Oreilles (Droz Oreille, un par musicien) : propositions a valider et mix subtil
    int musiciensVus (std::array<droz::boson::ecoute::VueMusicien, droz::boson::ecoute::maxMusiciens>& vues) const noexcept;
    std::array<std::atomic<int>, cosmo::Musiciens::nbTypes> propositionVue {};
    std::atomic<int> musiciensActifs { 0 };
    std::atomic<float> decalageMusiciensVu { 0.0f };
    void validerProposition (int type);  // appliquee a la prochaine mesure (message thread)
    void ignorerProposition (int type);
    void suivreMusiciens(); // 5 fois par seconde (minuterie) ; public pour les tests
    // 0.7 : un musicien exclu ne compte plus dans les propositions ni le mix (fil de l'interface)
    bool musicienExclu (uint64_t instance) const;
    void exclureMusicien (uint64_t instance, bool exclu);
    std::vector<uint64_t> musiciensExclus;
    std::array<std::atomic<bool>, cosmo::Musiciens::nbTypes> propositionArmee {};
    struct VuePrise
    {
        std::atomic<bool> utilisee { false }, muette { false };
        std::atomic<int> cible { 0 }, phase { 0 }, mesures { 0 };
        std::atomic<float> progression { 0.0f };
        std::atomic<uint64_t> instance { 0 };
        std::atomic<int> numero { 0 }, source { 0 }, mesure { 0 };
        std::atomic<int64_t> heureMs { 0 };
    };
    std::array<VuePrise, cosmo::looper::nbPrises> prisesVues;
    /** « Plugin · reglage » d'une prise (fil de l'interface) : l'annuaire Boson, sinon le nom garde avec le projet. */
    juce::String nomPrise (int i);
    /** Le plugin d'une prise (« Cosmogony » pour ses propres gestes). */
    juce::String pluginDePrise (int i);
    /** Ses tags : plugin, famille du reglage (Filtre, Volume, Geste...), MIDI. */
    juce::StringArray tagsPrise (int i);
    std::array<juce::String, cosmo::looper::nbPrises> nomsGardes;
    std::unique_ptr<droz::boson::Annuaire> annuaire = std::make_unique<droz::boson::Annuaire>();
    /** La forme d'une prise d'automation (64 points), pour la dessiner. Fil de l'interface. */
    std::array<float, 64> formePrise (int i);
    std::atomic<uint32_t> versionLooperVue { 0 };
    static juce::StringArray nomsStylesDS();
    static juce::StringArray nomsGrooves();
    static juce::StringArray nomsGammes();
    std::atomic<float> progressionGeste { 0.0f };
    std::atomic<uint32_t> snapshotsPleins { 0 }; // un bit par case
    bool bosonPartage() const noexcept { return lien.partage(); }
    int portOsc() const noexcept { return recepteur.port(); }
    uint32_t messagesOsc() const noexcept { return recepteur.recus(); }
    static constexpr int portOscDefaut = 9100;
    static constexpr int portTempo = 9102; // script Bitwig « Droz Cosmogony » (meme machine)

    // Taille de la fenetre : gardee dans l'etat du plugin, sinon le DAW la perd a la reouverture.
    std::atomic<int> editorWidth { baseWidth }, editorHeight { baseHeight };
    std::atomic<bool> generauxOuverts { true };
    // 0.10 : fenetres du bas et de droite (droz::ui::Disposition) ; l'hote peut lire l'etat hors du fil de l'interface
    juce::String disposition() const { const juce::SpinLock::ScopedLockType l (verrouDisposition); return dispositionTexte; }
    void poserDisposition (const juce::String& t) { const juce::SpinLock::ScopedLockType l (verrouDisposition); dispositionTexte = t; }
    std::atomic<bool> grilleSeule { false };
    std::atomic<uint32_t> lignesRepliees { 0 };
    /** 0.7.1 : la clave que tout le live suit (imposee par un Cosmogony, sinon celle d'un DS). Tout fil. */
    bool claveDuMorceau (droz::boson::Clave& k) const noexcept
    {
        return claves.claveDuMorceau (k, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    }
    void publierClave() noexcept; // fil de l'interface (minuterie), public pour les tests
    std::atomic<int> claveEffective { 0 }; // 0 = suivre le DS, sinon modele impose (reglage ou scene rappelee)
    juce::StringArray nomsEffets; // 0.7 : nom court de chaque FX (message thread seulement, garde dans l'etat ; vide = defaut) // 0.7 : un bit par ligne de la vue du live (gardee dans l'etat)     // 0.6.1 : scenes et cadres du bas replies (garde dans l'etat) // en-tete des parametres generaux deplie (garde dans l'etat)

    // --- 0.8 : Preparer la suite ---
    cosmo::prepa::Preparer& preparation() noexcept { return prepa; }
    /** Identifiant APVTS du reglage preparable k (meme ordre que Preparer). */
    juce::StringArray idsPrepa;
    static constexpr const char* idsConduite[cosmo::nbConduite] = { "registre", "brillance", "groupe", "dialogue",
                                                                    "dissonance", "mouvement", "batt_hats", "batt_ks" };
    /** Les 8 dernieres bascules (« Avant ») : les valeurs des reglages preparables juste apres. Ecrit par le fil audio. */
    struct Avant
    {
        std::array<std::atomic<float>, cosmo::prepa::maxLocaux> v {};
        std::atomic<int> grille { -1 };
    };
    static constexpr int nbAvants = 8;
    std::array<Avant, nbAvants> avants;
    std::atomic<int> avantsPleins { 0 }, teteAvants { 0 }, basculesVues { 0 };
    /** Reprendre une bascule d'avant : ses valeurs sont preparees (et armees). Fil de l'interface. */
    void reprendreAvant (int i);
    /** Les gestes de developpement (0.8) : remplissent Preparer et arment la suite. Fil de l'interface.
        0 Varier, 1 Developper, 2 Contraster, 3 Depouiller. */
    void gesteDeveloppement (int geste);
    // --- 0.10 : les generateurs (DS, Orbiter...) et leurs grands reglages, lus et changes dans les deux sens ---
    struct GenerateurVu
    {
        uint64_t instance = 0;
        droz::boson::Source source = droz::boson::Source::inconnue;
        juce::String nom; // nom de la piste (ou du plugin)
        std::vector<droz::boson::GrandReglage> grands;
    };
    /** Copie de ce que les generateurs publient (fil de l'interface). */
    std::vector<GenerateurVu> generateurs() const;
    /** Change un grand reglage d'un generateur (valeur 0-1, comme l'hote). Fil de l'interface. */
    void reglerGenerateur (uint64_t instance, int numero, float valeur, const juce::String& quoi = {});
    /** Relit les generateurs et relie style et clave dans les deux sens (minuterie, 4 fois par seconde ; public pour
        les tests). */
    void suivreGenerateurs();
    /** Le style de Cosmogony en texte (nom du style du DS), vide pour « Aucun ». */
    juce::String nomStyleCosmo (int index) const;

    // --- 0.10 : journal des actions (ce que font Varier, Developper, Generer, Regenerer...). Fil de l'interface. ---
    struct Action { int mesure = 0; juce::String texte; };
    std::vector<Action> actions() const;
    void noterAction (const juce::String& texte);
    juce::StringArray textesPrepa() const;
    juce::String differencesPrepa (const juce::StringArray& avant) const;
    std::atomic<uint32_t> versionActions { 0 };
    std::atomic<int> mesureVue { 1 };

    /** Raccourcis de preparation : 0 Apres le drop, 1 Breakdown, 2 Nouveau style. Fil de l'interface. */
    void raccourciPrepa (int r);
    /** Regle un reglage depuis l'interface (comme une souris : l'hote le voit). */
    void reglerValeur (const juce::String& id, float valeurReelle);
    /** Allume le mode Preparer s'il ne l'est pas (fil de l'interface). */
    void commencerPreparation();
    /** Arme ce qui est prepare (relache le bouton Preparer). */
    void armerPreparation();
    /** Retire la pastille locale k : le reglage revient a la valeur qui joue. */
    void retirerPastille (int k);
    /** Mes preparations : enregistrer les pastilles locales sous un nom, et les reprendre (gardees dans l'etat). */
    void garderPreparation (const juce::String& nom);
    juce::StringArray mesPreparations() const;
    void reprendrePreparation (int i);
    juce::ValueTree preparationsGardees { "PREPARATIONS" };
    void renommerIdee (int i, const juce::String& nom);
    std::atomic<int> paireA { 0 }, paireB { 1 }; // paires d'axes des deux pads de la Main (gardees dans l'etat)
    std::atomic<float> conduiteEntendue[cosmo::nbConduite] {};

    ~PluginProcessor() override;

    cosmo::Tablette tablette; // TouchOSC : publique pour les tests. Avant le recepteur : son fil s'arrete d'abord

    /** Le looper depuis la tablette (/droz/looper/<quoi>, voir Tablette.h) ; fil de l'interface. Public pour les tests. */
    void commanderLooper (const juce::String& quoi, float v, bool sansValeur);

private:
    cosmo::prepa::Preparer prepa;
    std::array<std::atomic<float>*, cosmo::nbConduite> pConduite {};
    std::atomic<float>* pPreparer = nullptr;
    std::atomic<float>* pQuantif = nullptr; // 24/12 : publiee dans Boson (Etat::quantif)
    std::atomic<float>* pQuand = nullptr;
    std::atomic<float>* pGarderPrepa = nullptr;
    droz::boson::LienConduite lienConduite;
    std::array<int, cosmo::prepa::maxDistants> blocsLignePrepa {};
    std::array<float, cosmo::nbConduite> conduiteScene {}, conduitePrecedente {};
    bool conduiteTient = false;
    bool garderALaBascule = false;
    void appliquerRangs (const cosmo::Snapshot& s) noexcept;
    void completerIdee (int i) noexcept;
    void timerCallback() override; // Galaxy demandee par Program Change
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    cosmo::Reglages lireReglages() const noexcept;
    void executer (const Commande& c) noexcept;
    void echangerSnapshots() noexcept;

    droz::boson::Lien lien;
    droz::boson::LienJeu lienJeu;
    droz::boson::v2::Live live2;                      // Boson v2 : tableau des parties (et pistes, lues par l'interface)
    droz::boson::v2::TableauParties partiesPubliees {};
    void publierParties() noexcept;
    cosmo::Moteur moteur;
    // Looper : prises d'automation (gestes enregistres, nom de l'univers : Pulsar) et MIDI, calees sur la mesure.
    cosmo::looper::Looper looper;
    std::array<float, cosmo::looper::nbCiblesAutomation> precedentes { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f };
    std::array<int, cosmo::looper::nbCiblesAutomation> blocsDepuisMain { 1000, 1000, 1000, 1000, 1000, 1000 };
    // Copie du looper pour l'etat du plugin et l'interface, sous le meme SpinLock que les snapshots.
    cosmo::looper::Looper copieLooper, looperEntrant;
    std::atomic<bool> looperArrive { false };
    uint32_t versionLooperCopiee = 0xffffffffu;
    // Scene rappelee : son jeu a la main remplace les curseurs jusqu'a ce que la main y touche.
    cosmo::JeuSnap jeuScene {};
    std::array<bool, 5> sceneTient { false, false, false, false, false };
    uint8_t effetsScene = 0;
    bool effetsSceneTiennent = false;
    int claveScene = 0, clavePrecedente = -1; // 0.7.1 : clave d'une scene rappelee, tient jusqu'au prochain geste
    bool claveSceneTient = false;
    droz::boson::Claves claves;
    droz::boson::CaseClave* maCaseClave = nullptr;
    int ticksClave = 0;
    uint8_t effetsPrecedents = 0;
    // MIDI recu sur le canal du looper, renvoye tel quel en sortie (on entend ce qu'on joue)
    struct NoteRecue { int offset; bool on; int note; int force; };
    std::array<NoteRecue, 256> notesRecues {};
    int nbNotesRecues = 0;
    int longueurPrise = 2;
    // Mappage (looper sur les reglages des autres plugins Droz)
    uint32_t curseurGestes = 0;
    std::unique_ptr<droz::boson::Reglages> reglagesBoson = std::make_unique<droz::boson::Reglages>();
    struct LigneEcrite { bool actif = false; uint64_t instance = 0; int numero = 0; float valeur = 0.0f; };
    std::array<LigneEcrite, cosmo::looper::nbPrises> lignesEcrites {};
    int mesureCourante = 1;
    // 0.10 : generateurs (facade)
    std::unique_ptr<droz::boson::LienFacade> facades = std::make_unique<droz::boson::LienFacade>();
    std::unique_ptr<droz::boson::Facade> facadeLue = std::make_unique<droz::boson::Facade>();
    mutable juce::CriticalSection verrouGenerateurs;
    std::vector<GenerateurVu> vusGenerateurs;
    static constexpr int premiereLigneGen = 192, nbLignesGen = 32; // lignes de Reglages ecrites par le fil de l'interface
    struct LigneGen { uint64_t instance = 0; int numero = -1; uint32_t ms = 0; };
    std::array<LigneGen, nbLignesGen> lignesGen {};
    struct Suivi { uint64_t instance = 0; int style = -1, clave = -1; uint64_t attenteStyle = 0, attenteClave = 0; };
    mutable juce::SpinLock verrouDisposition;
    juce::String dispositionTexte;
    std::vector<Suivi> suivis;
    int styleSuivi = -1, claveSuivie = -1, ticksGenerateurs = 0, basculesNotees = 0;
    void ecrireGenerateur (uint64_t instance, int numero, float valeur);
    void relier (droz::boson::Grand role, const char* idCosmo, std::vector<GenerateurVu>& vus);
    mutable juce::CriticalSection verrouActions;
    std::vector<Action> journalActions;
    static int64_t heureMs() noexcept
    {
        return (int64_t) std::chrono::duration_cast<std::chrono::milliseconds> (std::chrono::system_clock::now().time_since_epoch()).count();
    }
    /** Rec sur une cible : boucle tout de suite la prise qui enregistre, sinon en arme une nouvelle. */
    void recSur (cosmo::looper::Cible c, int mesures) noexcept;
    void supprimerCible (cosmo::looper::Cible c) noexcept;
    uint64_t instance = 0;

    void recevoirOsc (droz::osc::Lecteur& l);
    void brancherTablette();
    /** Le looper de la tablette : six places, une prise garde la sienne tant qu'elle existe. Fil du recepteur. */
    struct PlacePrise { int prise = -1; int64_t heureMs = 0; };
    std::array<PlacePrise, 6> placesPrises {};
    /** Un preset ou un menu touche sur la tablette n'est pas un mouvement : avec Rec, il ne devient pas une boucle (sinon la
        boucle remettrait le meme preset sans fin). Ecrit par le recepteur, lu par le fil audio. */
    struct SansPrise { std::atomic<uint64_t> instance { 0 }; std::atomic<int> numero { 0 }; std::atomic<uint32_t> ms { 0 }; };
    std::array<SansPrise, 16> sansPrises {};
    int prochaineSansPrise = 0; // fil du recepteur
    bool priseRefusee (uint64_t instanceVisee, int numero) const noexcept;
    void retoursLooper (const cosmo::Tablette::Emettre& emettre);
    void retoursLive (const cosmo::Tablette::Emettre& emettre);
    /** Une note de la carte commune venue de la tablette. Fil de l'interface. */
    void commandeTablette (int note);
    juce::String nomPriseGarde (const cosmo::looper::Prise& pr, int i);
    juce::ValueTree etatComplet();
    static juce::ValueTree partieAnnulable (juce::ValueTree complet);
    void restaurer (const juce::String& annulable);
    std::vector<juce::String> pileAnnuler, pileRefaire;
    std::vector<juce::String> descAnnuler, descRefaire; // 0.7 : ce que chaque pas a change (pour la liste de l'historique)
    juce::String decrire (const juce::String& avant, const juce::String& apres) const;
    juce::String etatStable, etatCandidat;
    juce::uint32 candidatDepuis = 0;
    void reglerDepuisOsc (const char* id, float valeurReelle);

    std::shared_ptr<std::atomic<bool>> vivant = std::make_shared<std::atomic<bool>> (true); // pour les appels differes
    juce::SpinLock verrouEcrivains; // plusieurs ecrivains (interface, OSC) ; le fil audio lit sans verrou
    juce::AbstractFifo fileCommandes { 64 };
    std::array<Commande, 64> commandes {};

    // Snapshots : copie de taille fixe sous SpinLock (etat du plugin <-> fil audio).
    juce::SpinLock verrouSnapshots;
    std::array<cosmo::Snapshot, cosmo::nbSnapshots> copieSnapshots {}, snapshotsEntrants {};
    std::atomic<bool> snapshotsArrives { false };
    bool snapshotsAPublier = false;
    // Parties et journal : memes regles (copie de taille fixe, essai de verrou cote audio).
    char nomEntrant[droz::boson::tailleNom] {}, nomAudio[droz::boson::tailleNom] {};
    cosmo::Partie copiePartie {}, copiePartieArmee {}, partieEntrante {};
    bool copiePartieEnAttente = false;
    std::atomic<bool> partieArrivee { false }, journalArrive { false };
    std::array<cosmo::Entree, cosmo::tailleJournal> copieJournal {}, journalEntrant {};
    int nbCopieJournal = 0, nbJournalEntrant = 0;
    uint32_t versionJournalCopiee = 0xffffffffu;
    std::array<cosmo::Grille, cosmo::nbGrilles> copieGrilles = neuves(), grillesEntrantes = neuves();
    static std::array<cosmo::Grille, cosmo::nbGrilles> neuves() { std::array<cosmo::Grille, cosmo::nbGrilles> g {}; for (auto& x : g) x = cosmo::grilleNeuve(); return g; }
    std::atomic<bool> grillesArrivees { false };
    void poserSnapshots (const std::array<cosmo::Snapshot, cosmo::nbSnapshots>& s);
    struct Galaxie
    {
        juce::String nom;
        std::array<cosmo::Snapshot, cosmo::nbSnapshots> snaps {};
        std::array<cosmo::Grille, cosmo::nbGrilles> grilles = neuves();
        int tonique = 9, mode = 1, transposition = 0;
    };
    juce::CriticalSection verrouGalaxies;
    std::vector<Galaxie> galaxies { Galaxie { "Galaxy 1" } };
    std::atomic<int> galaxieActive { 0 };
    void figerGalaxie();      // copie l'etat courant dans la Galaxy active (sous verrouGalaxies)
    juce::ValueTree ecrireGalaxies();
    void lireGalaxies (const juce::ValueTree& v, bool poser = true);
    void reglerParametre (const char* id, int valeur);
    uint32_t versionGrillesCopiee = 0xffffffffu;
    int grilleChargee = 0; // grille qui joue, gardee dans l'etat
    // Saisie au clavier : notes tenues, classes de hauteur du geste en cours, note la plus grave.
    int notesTenues = 0, basseSaisie = 127;
    uint16_t classesSaisie = 0;
    // Sortie des accords : notes en cours sur le canal des accords.
    std::array<int, 5> notesJouees {};
    int nbNotesJouees = 0;
    bool sortieEtait = false;
    void couperAccord (juce::MidiBuffer& midi, int offset);

    // Horloge propre quand l'hote ne joue pas (pour que les drops marchent aussi transport arrete).
    Recepteur recepteur { [this] (droz::osc::Lecteur& l, const juce::String& ip) {
                              const auto ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
                              tablette.voir (ip, ms);
                              if (cosmo::Tablette::pourNous (l.adresse())) tablette.recevoir (l, ip, ms);
                              else recevoirOsc (l);
                          },
                          [this] (juce::DatagramSocket& s, int port) { tablette.tour (s, port, (uint64_t) juce::Time::getMillisecondCounter() + 1); },
                          [this] (juce::DatagramSocket& s) { envoyerTempo (s); } };
    // Tempo : envoye au script Bitwig (fil OSC seulement)
    void envoyerTempo (juce::DatagramSocket&);
    float tempoEnvoye = 0.0f, rampeEnvoyee = -1.0f;
    uint32_t tempoEnvoyeMs = 0;
    std::atomic<float>* pTempoPilote = nullptr;
    std::atomic<float>* pTempo = nullptr;
    std::atomic<float>* pTempoRampe = nullptr;
    static float rampeEnMesures (int rang) noexcept { static constexpr float r[] { 0, 1, 2, 4, 8, 16 }; return r[juce::jlimit (0, 5, rang)]; }

    // Launchpad : voyants deja envoyes (on n'envoie que ce qui change), bouton Garder tenu.
    std::array<cosmo::launchpad::Voyant, 100> voyantsEnvoyes {};
    bool launchpadPret = false, garderTenu = false;

    double horloge = 0.0, sampleRate = 48000.0, dernierTempo = 120.0;

    // Valeurs lues sur le fil audio (pointeurs de l'APVTS, jamais d'allocation).
    std::atomic<float>* energie = nullptr;
    std::atomic<float>* p[7] {}; // tonique, mode, transposition, quantification, montee, respiration, intensite
    // densite, complexite, symetrie, swing, humain (0-100), groove, style_ds, style_compost
    std::atomic<float>* pj[8] {};
    std::atomic<float>* pStyleGeneral = nullptr;
    std::atomic<float>* pClave = nullptr;
    std::atomic<float>* pArc = nullptr;
    std::atomic<float>* pArcForme = nullptr;
    std::atomic<float>* pArcProfondeur = nullptr;
    std::atomic<float>* pArcDrop = nullptr;
    std::atomic<float>* pArcCible = nullptr;
    int arcMesuresCourant = 0, arcDropFait = -1;
    float arcValeurCourante = 0.0f, arcPhaseCourante = 0.0f;
    std::unique_ptr<droz::boson::ecoute::Zone> zoneEcoute;
    std::array<droz::boson::ecoute::VueMusicien, droz::boson::ecoute::maxMusiciens> vuesMusiciens {};
    cosmo::Musiciens musiciens;
    int ticksMusiciens = 0;
    std::array<int, cosmo::Musiciens::nbTypes> valeurArmee {};
    std::array<double, cosmo::Musiciens::nbTypes> mesureArmee {};
    std::atomic<float> decalageMusiciens { 0.0f };
    juce::SmoothedValue<float> mixLisse;
    std::atomic<float>* pMixMusiciens = nullptr;
    std::array<std::atomic<float>*, droz::boson::nbEffets> pEffets {};
    droz::Smoother energieLissee;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
