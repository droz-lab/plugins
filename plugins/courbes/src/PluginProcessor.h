#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>
#include <droz/boson.h>
#include <droz/pistes.h>
#include <droz/scenes.h>
#include <droz/liens.h>
#include <droz/courbes_partagees.h>
#include <droz/gestes.h>
#include <droz/mappeur.h>

#include "Courbe.h"
#include "Memoire.h"
#include "Relatif.h"
#include "Ecosysteme.h"
#include "Hote.h"
#include "Preferences.h"
#include "Variante.h"

#include <array>
#include <atomic>
#include <bitset>
#include <limits>
#include <vector>

/** Une longueur de cycle (ou de case de grille), en noires ou en mesures. */
struct Duree
{
    const char* nom;
    double noires;   // > 0 : duree fixe en noires
    double mesures;  // > 0 : duree en mesures (depend de la signature rythmique)
    bool ternaire;
};

constexpr int nombreOnglets = 8;

/** Reglages d'evolution : garder, revenir, varier, changer, intensite, cycles, puis un poids par famille. */
namespace evo
{
enum : int
{
    garder = 0,
    revenir,
    varier,
    changer,
    intensite,
    cycles,
    poids0,
    total = poids0 + courbes::nombreFamilles
};
}

/** Droz Courbes : 8 courbes en boucle (onglets), calees sur le tempo, chacune envoyee sur son CC.
    Instrument (pour qu'Ableton et Bitwig laissent router sa sortie MIDI) ; il ne fait du son
    que si "Ecoute" est allume : un son test module par la courbe de l'onglet affiche. */
class PluginProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    PluginProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { hote.liberer(); }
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

    /** 0.9.2 : Program Change. Programme 1 a 40 = les ensembles Droz, 41 a 128 = Mes ensembles (ordre du dossier).
        Un Program Change MIDI ou le programme choisi dans le DAW charge l'ensemble (chaine et mappings gardes). */
    static constexpr int nombreProgrammes = 128;
    int getNumPrograms() override { return nombreProgrammes; }
    int getCurrentProgram() override { return programmeCourant.load(); }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    /** Fil de l'interface : charge le programme `p` (ensemble Droz ou fichier de Mes ensembles). Faux si vide. */
    bool chargerProgramme (int p);
    std::atomic<int> programmeCourant { 0 }, programmeDemande { -1 };
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void updateTrackProperties (const TrackProperties&) override; // nom de piste -> Qui ecoute de Cosmogony
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    /** Identifiant d'un parametre d'onglet : "o<numero>_<base>". */
    static juce::String id (int onglet, const char* base);
    juce::RangedAudioParameter* param (int onglet, const char* base) const;
    float valeur (int onglet, const char* base) const;

    // Interface : taille, aimant, onglet affiche (garde avec le projet).
    std::atomic<int> editorWidth { 1400 }, editorHeight { 1000 };

    // Cosmogony (Boson) : l'energie choisie ouvre ou ferme toutes les courbes. 0 non, 1 energie generale, 2 a 9 bus 1 a 8.
    std::atomic<int> suitEnergie { 0 };
    std::atomic<bool> cosmogonyEntendu { false };
    std::atomic<bool> cosmogonyPresent { false }; // 0.11 : un Cosmogony mene (pour le voyant), qu'on le suive ou non
    // 0.14 : un Orbiter pose sur la meme piste. Suivi (par defaut) : son energie ouvre les courbes (a la place de celle
    // de Cosmogony), l'evolution par mesures se cale sur sa grille, et ses drops relancent les courbes a l'impact.
    // 0.14.2 : le lien avec Orbiter est coupe par defaut (plantage signale dans Bitwig avec les deux sur la meme piste,
    // pas reproduit ailleurs) ; on l'allume a la main (case Suivre Orbiter). Nouvelle cle d'etat : suit_orbiter_2.
    std::atomic<bool> suitOrbiter { false };
    std::atomic<bool> orbiterLie { false };
    /** 0.14.2 : journal du lien (Documents/Droz/Journal/lien.txt), fil de l'interface seulement. */
    static void journalLien (const juce::String& ligne);
    std::atomic<float> cycleOrbiter { 0.0f }; // longueur de la grille d'Orbiter suivie, en noires (0 : aucune)
    void chercherOrbiter(); // fil de l'interface (minuteur, aussi appele par les tests)
    // 0.17 (Zomban 25/12 : « les courbes d'Orbiter se sync avec celles de Biocycles ; le second ouvert ouvre les courbes
    // deja chargees dans le premier ») : avec un Orbiter sur la meme piste, les memes courbes des deux cotes
    // (droz/courbes_partagees.h). Allume par defaut, independant de Suivre Orbiter. Gardé dans l'etat (partage_courbes).
    std::atomic<bool> partageCourbes { true };
    std::atomic<bool> orbiterPartage { false }; // un Orbiter de la piste partage les courbes en ce moment
    std::atomic<int> courbesReprises { 0 };     // +1 a chaque reprise des courbes d'Orbiter (l'interface se rafraichit)
    void synchroniserCourbes(); // fil de l'interface (minuteur, aussi appele par les tests)
    std::atomic<bool> aimant { true };
    std::atomic<int> ongletAffiche { 0 };
    std::array<std::atomic<bool>, nombreOnglets> visible {};
    std::atomic<bool> insectes { true }, panneauEvolution { true };
    std::atomic<int> tiroirs { 0b00100 }; // v1.0 : tiroirs ouverts (Forme, Sortie, Evolution, Memoire, Parties), gardes avec le projet

    //== Durees ===================================================================================
    static const std::vector<Duree>& longueurs();
    static const std::vector<Duree>& grilles();
    static constexpr int longueurParDefaut = 12; // 2 mesures
    static int longueurJouee (int index, bool ternaireAutorise);
    static double enNoires (const Duree&, double noiresParMesure);
    /** Longueur du cycle et taille d'une case de grille de l'onglet, en noires. */
    double cycleNoires (int onglet, double npm) const;
    double caseNoires (int onglet) const;

    //== Courbes (fil de l'interface) =============================================================
    /** Courbe en cours de l'onglet (celle qu'on modifie ; l'evolution repart d'elle). */
    courbes::Courbe getCourbe (int onglet) const;
    courbes::Reglage getReglage (int onglet) const;
    void setCourbe (int onglet, const courbes::Courbe&, int famille, int membre, const courbes::Reglage&);

    /** Seed : la courbe de depart de l'evolution (a la relecture, l'evolution repart d'elle). */
    struct Seed
    {
        courbes::Courbe courbe;
        int famille = 0;
        courbes::Reglage reglage;
        juce::String nom;
    };
    Seed getSeed (int onglet) const;
    void setSeed (int onglet, const Seed&);
    std::vector<Seed> getSeedsStockees (int onglet) const;
    void stockerSeed (int onglet, const Seed&);
    void supprimerSeed (int onglet, int index);
    int getFamille (int onglet) const noexcept { return famille[static_cast<size_t> (onglet)].load(); }
    int getMembre (int onglet) const noexcept { return membre[static_cast<size_t> (onglet)].load(); }
    int getVersionCourbe (int onglet) const noexcept { return versionCourbe[static_cast<size_t> (onglet)].load(); }

    /** Ce que joue l'evolution : courbe en cours, prochaine courbe, dans combien de cycles. */
    struct Lecture
    {
        courbes::Courbe jouee, prochaine;
        int familleJouee = 0, familleProchaine = 0;
        courbes::Reglage reglageJouee;
        int versionCourbe = 0; // version de la courbe en cours que l'audio a deja prise en compte
        static constexpr int tailleHistorique = 8;
        std::array<courbes::Courbe, tailleHistorique> historique {};   // du plus recent au plus ancien
        std::array<int, tailleHistorique> famillesHistorique {};
        std::array<courbes::Reglage, tailleHistorique> reglagesHistorique {};
        int nbHistorique = 0;
        bool prochaineValide = false, joueeEstLaBase = true;
        int cyclesAvant = 0;
    };
    void getLecture (int onglet, Lecture&) const;
    int getVersionLecture (int onglet) const noexcept { return versionLecture[static_cast<size_t> (onglet)].load(); }

    //== Reglages d'evolution =====================================================================
    /** Reglages communs (parametres du DAW) ou propres a un onglet (gardes dans le projet). */
    float getEvo (int onglet, bool communs, int champ) const;
    void setEvo (int onglet, bool communs, int champ, float v);
    static juce::String idEvoCommun (int champ);
    /** Multi-solo des familles : si au moins une famille est en solo, seules celles-la sont tirees (a parts egales). */
    bool getSolo (int onglet, bool communs, int famille) const;
    void setSolo (int onglet, bool communs, int famille, bool solo);
    static const std::vector<std::pair<const char*, double>>& mesuresEvolution(); // nom, duree en mesures
    uint32_t getGraine() const noexcept { return graineEvolution.load(); }
    void setGraine (uint32_t g) noexcept { graineEvolution = g; }

    //== v0.5 : hote, courbes ouvertes, Map ======================================================
    /** La chaine de plugins chargee dans Courbes. */
    Hote hote;

    /** Nombre de courbes ouvertes (1 a 8). Les suivantes ne jouent pas. */
    int getNbCourbes() const noexcept { return nbCourbes.load(); }
    /** Ouvre une courbe de plus (reglages par defaut). Renvoie son numero, ou -1 s'il y en a deja 8. */
    int ajouterCourbe();
    /** Ferme la courbe `t` : les suivantes prennent sa place. Il en reste toujours une. */
    void retirerCourbe (int t);

    /** Le reglage pilote par une courbe : emplacement dans la chaine et numero du reglage (-1 : aucun). */
    struct Cible
    {
        int emplacement = -1, parametre = -1;
        bool valide() const noexcept { return emplacement >= 0 && parametre >= 0; }
    };
    Cible getCible (int t) const noexcept;
    void setCible (int t, int emplacement, int parametre);
    void oublierCible (int t) { setCible (t, -1, -1); }
    /** Oublie les cibles qui visent l'emplacement `e` (plugin retire ou remplace). */
    void oublierCibles (int e);
    juce::String nomCible (int t) const;
    /** Map : le reglage (e, p) vient d'etre touche. Le donne a une courbe (celle affichee si elle est libre,
        sinon la premiere libre, sinon une nouvelle). Renvoie la courbe, ou -1 (deja 8 courbes occupees). */
    int mapper (int e, int p);
    std::atomic<bool> modeMap { false };

    /** Change la courbe `t` de famille (une autre, au hasard) : l'evolution reste ensuite dans la nouvelle famille. */
    void changerDeFamille (int t, uint32_t graine);

    //== v0.6 : memoire et roles ================================================================
    /** Epingle la courbe que joue `t` : "Revenir" y reviendra. Au-dela de 4, le plus ancien motif part. */
    void epingler (int t);
    int getNbEpingles (int t) const;
    /** Vide la memoire et les motifs epingles de `t`. */
    void oublier (int t);
    //== Memoires (v0.7 : parties A a D ; 0.11 : 16 memoires par Galaxie, comme Cosmogony) ==========
    static constexpr int nombreParties = 16;  // memoires (cases) d'une Galaxie
    static constexpr int nombreGalaxies = 16; // comme dans Cosmogony et le Drum Sequencer
    /** Garde les courbes jouees en ce moment dans la memoire `p` (0 a 15) de la Galaxie affichee, et la choisit. */
    void enregistrerPartie (int p);
    void effacerPartie (int p);
    bool partieValide (int p) const;
    /** Passe a la memoire `p` (0 a 15) de la Galaxie affichee : reglage "memoire" automatisable. -1 : aucune. */
    void allerALaPartie (int p);
    int getPartie() const noexcept;
    /** 0.11 : Galaxie affichee (0 a 15) : ses 16 memoires sont celles des boutons et du reglage "memoire". */
    void setGalaxie (int g);
    int getGalaxie() const noexcept { return galaxie.load(); }
    /** 0.11 : un snapshot de Cosmogony rappelle la meme memoire (Galaxie et case) au meme moment. Garde dans l'etat. */
    std::atomic<bool> suivreSnapshots { true };
    /** 0.15 : canal des notes de commande communes (droz/gestes.h) : 36 a 51 memoires, 52 Varier, 58 Garder. 0 = aucune.
        Garde dans le projet. Ces notes ne vont pas a la chaine et ne relancent pas les courbes. */
    std::atomic<int> canalCommandes { droz::gestes::canalParDefaut };
    /** 0.11 : range les courbes jouees dans la memoire `p` de la Galaxie `g` (sans la choisir). */
    void enregistrerDans (int g, int p);
    /** Fil de l'interface (minuteur) : Galaxie a preparer, snapshot a garder, memoire a afficher, demandes du fil audio. */
    void demandesDuFilAudio();
    bool estCommande (const juce::MidiMessage&) const noexcept;
    bool commandeNote (const juce::MidiMessage&) noexcept;
    /** Avance chaque fois que le fil audio a applique une partie. */
    std::atomic<int> partiesAppliquees { 0 };
    /** v0.8 : modes d'evolution : chances, memoire et roles de toutes les courbes ouvertes d'un coup. */
    static juce::StringArray nomsModesEvolution();
    static juce::String aideModeEvolution (int m);
    void appliquerModeEvolution (int m);
    std::atomic<int> modeEvolution { -1 }; // dernier mode choisi (affichage), garde avec le projet
    /** Allume ou eteint l'evolution de toutes les courbes ouvertes. */
    void evolutionPourTous (bool allumee);

    //== v0.7 : ensembles (presets de tout Courbes) et annuler ====================================
    /** Etat complet ; `ensemble` : sans la chaine hebergee, les cibles ni la fenetre. */
    juce::ValueTree ecrireEtat (bool ensemble);
    /** Charge un ensemble : courbes et reglages, en gardant la chaine, les cibles et la sortie CC. */
    void chargerEnsemble (const juce::ValueTree& ensemble, const juce::String& nom);
    static juce::StringArray nomsEnsemblesUsine();
    static juce::String groupeEnsembleUsine (int i); // v1.0 : 40 ensembles en 5 groupes
    void chargerEnsembleUsine (int i);
    juce::String getNomEnsemble() const { const juce::ScopedLock sl (verrouInterface); return nomEnsemble; }

    /** Annuler / retablir : instantanes de l'ensemble pris quand quelque chose change (60 pas). */
    bool annuler();
    bool retablir();
    bool peutAnnuler() const noexcept { return ! annulations.empty(); }
    bool peutRetablir() const noexcept { return ! retablissements.empty(); }
    /** Prend un instantane tout de suite si l'etat a change (avant une action, et toutes les 0,4 s). */
    void noterPourAnnuler();

    //== v1.0 : export et sorties automatisables ===================================================
    /** Rend `generations` generations de la courbe 1 depuis le debut du morceau en clip MIDI (CC de chaque courbe
        ouverte) dans `dossier`. Un fichier, ou un par courbe. Renvoie les fichiers ecrits. Fil de l'interface. */
    juce::Array<juce::File> exporterMidi (const juce::File& dossier, int generations, bool parCourbe);
    /** Les reglages "Sortie 1" a "Sortie 8" suivent la valeur jouee des courbes (le DAW peut les enregistrer). */
    std::atomic<bool> sortiesAutomatisables { false };

    /** Courbe que `t` ecoute pour son role (-1 : aucune, ou role Libre). */
    int referenceAffichee (int t) const noexcept
    {
        t = juce::jlimit (0, nombreOnglets - 1, t);
        return juce::roundToInt (lire (t, role)) == 0 ? -1 : referenceDe (t, getNbCourbes());
    }

    //== Grand visuel ===========================================================================
    /** Valeurs jouees, poussees par le fil audio tous les 32 echantillons pendant la lecture. */
    struct Trace
    {
        double temps = 0.0; // temps joue en noires (toujours croissant)
        float valeur = 0.0f;
        float energie = 1.0f; // v1.0 : energie de l'ecosysteme a ce moment (epaisseur du trait)
    };
    static constexpr int tailleTrace = 8192;
    /** Recupere les points traces depuis le dernier appel (fil de l'interface). */
    int lireTrace (int t, Trace* dest, int maxi) noexcept;
    std::atomic<int> iterationsVisibles { 4 };
    std::array<std::atomic<int>, nombreOnglets> compteGenerations {};
    std::array<std::atomic<double>, nombreOnglets> debutGeneration {};
    std::atomic<double> tempsAffiche { 0.0 };
    /** Duree d'une generation de la courbe `t`, en noires. */
    double dureeGeneration (int t) const;

    // Pour l'affichage.
    std::array<std::atomic<float>, nombreOnglets> phaseAffichee {}, valeurAffichee {};
    std::array<std::atomic<int>, nombreOnglets> ccAffiche {};
    std::atomic<double> noiresParMesure { 4.0 };
    std::atomic<double> tempoAffiche { 120.0 };
    // 0.12.1 : de quoi dessiner l'apercu en pointilles exactement comme l'audio va jouer.
    std::array<std::atomic<double>, nombreOnglets> positionAffichee {}; // position lue (en cycles, decalage compris) au temps tempsAffiche
    std::array<std::atomic<float>, nombreOnglets> decalageEcoAffiche {}; // decalage de lecture de l'ecosysteme (synchronisation)
    std::atomic<float> densiteAffichee { 0.0f }, facteurCosmoAffiche { 1.0f };
    std::array<std::atomic<float>, nombreOnglets> energieAffichee {}; // v0.8 : energie de l'ecosysteme (0..1) // v0.8 : pour l'apercu du lissage dans l'editeur

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void suivrePartie (int p);
    void lireEtat (juce::ValueTree state, bool annulation = false, bool garderRoutage = false);
    std::vector<juce::String> annulations, retablissements;
    juce::String dernierInstantane, nomEnsemble;
    juce::ValueTree etatInitial;
    int tictac = 0;

    struct Voix
    {
        courbes::Courbe base, jouee, prochaine, ancienne; // ancienne : courbe d'avant, pendant le fondu
        courbes::Reglage rBase, rJouee, rProchaine;
        int fBase = 0, fJouee = 0, fProchaine = 0;
        bool prochaineValide = false, prochaineEstLaBase = false, joueeEstLaBase = true;
        int64_t cycleProchaine = 0, dernierCycle = std::numeric_limits<int64_t>::min();
        int64_t iterations = 0, changements = 0, dernierePeriode = std::numeric_limits<int64_t>::min();
        int cyclesAvant = 0;
        double derniereP = 0.0;
        bool reprise = true; // premier cycle apres un depart de lecture : on joue la courbe en cours, sans changer
        double fondu = 1.0; // 0 -> 1 pendant le passage de l'ancienne courbe a la nouvelle
        std::array<courbes::Courbe, Lecture::tailleHistorique> historique {};
        std::array<int, Lecture::tailleHistorique> famillesHistorique {};
        std::array<courbes::Reglage, Lecture::tailleHistorique> reglagesHistorique {};
        int nbHistorique = 0;
        courbes::Memoire memoire;
        std::array<courbes::Souvenir, courbes::maxEpingles> epingles {};
        int nbEpingles = 0, versionEpinglesAudio = 0;
        bool joueeDessinee = false, prochaineDessinee = false, baseDessinee = false; // v0.7 : voir Souvenir::dessinee
        droz::Smoother tilt;
        droz::Smoother energie, decalageEco; // v0.8 : ecosysteme
        bool aPublier = true;
        double phaseLibre = 0.0, positionNote = 0.0;
        droz::Smoother sortie, decalage, bas, haut;
        // 0.19 : courbe relative au potard, et pilotee par d'autres courbes.
        droz::Smoother potard, amount, ecartLisse;
        double derive = 0.0;     // avance de lecture accumulee quand une courbe pilote la vitesse (en cycles)
        float potardVu = 0.0f;
        int cleCible = -100001; // reglage de la chaine vise au dernier bloc (-1, -1 : aucun)
        bool etaitVu = false, etaitMuette = false, manuel = false, regleArret = false;
        courbes::Courbe transformee; // la forme jouee, macros pilotees
        courbes::Reglage rTransformee;
        int fTransformee = -1;
        bool transformeeValide = false;
        int dernierCc = -1, numero = -1, canal = -1, compteurEnvoi = 0;
        float valeur = 0.0f;
        int versionAudio = 0, versionSeedAudio = 0;
    };

    void surCycle (int onglet, double position, bool saut, double cycleNoires, double npm, double tempsNoires) noexcept;
    void preparerProchaine (int onglet, double cycleNoires, double npm, double tempsNoires, double positionMesures) noexcept;
    void repartirDeLaSeed (int onglet) noexcept;
    courbes::Evolution lireEvolution (int onglet, bool communs, int& cycles) const noexcept;
    void publier (int onglet) noexcept;

    std::array<Voix, nombreOnglets> voix;

public:
    /** Parametres de chaque onglet, dans l'ordre de nomsParametresOnglet(). */
    enum Champ : int { mute = 0, solo, longueur, ternaire, grille, grilleTernaire, phase, cc, canal, moins, plus, lissage,
                       swing, depart, evolution, lie, coherence, fondu, verrou, sortieCc, role, reference, couplage, grain,
                       tilt, zone, potard, amount, vers, versReglage, nombreChamps };
    /** L'onglet envoie-t-il son CC (mute / solo, comme sur une table de mixage) ? */
    bool envoie (int onglet) const noexcept;
    static const char* nomParametreOnglet (int champ);

private:
    droz::boson::Lien boson;
    droz::boson::Etat cosmo {};
    uint64_t presenceMs = 0; // 0.11 : derniere presence envoyee a Cosmogony
    const uint64_t instanceBoson = (uint64_t) juce::Random::getSystemRandom().nextInt64();
    // Nom de la piste de l'hote, pour « Qui ecoute » de Cosmogony (zone Pistes, 18/12). Libere a la destruction.
    struct NomPiste
    {
        explicit NomPiste (uint64_t i) : instance (i) {}
        ~NomPiste() { zone.quitter (instance); }
        droz::boson::Pistes zone;
        uint64_t instance;
    } nomPiste { instanceBoson };
    // Grille des scenes de Cosmogony (21/12) : les memoires publiees chaque seconde (minuteur). Liberees a la destruction.
    struct ScenesPubliees
    {
        explicit ScenesPubliees (uint64_t i) : instance (i) {}
        ~ScenesPubliees() { zone->quitter (instance); }
        std::unique_ptr<droz::boson::Scenes> zone = std::make_unique<droz::boson::Scenes>();
        uint64_t instance;
    } scenesPubliees { instanceBoson };
public:
    /** Publie les memoires pour la grille des scenes de Cosmogony (fil de l'interface). */
    void publierScenes();
    uint64_t instancePresence() const noexcept { return instanceBoson; }
private:
    droz::boson::Liens liens;                                  // 0.14 : l'Orbiter de la piste
    droz::boson::CourbesPartagees zoneCourbes;                 // 0.17 : les courbes partagees avec lui
    std::unique_ptr<droz::boson::SynchroCourbes> synchroCourbes;
    const uint64_t ouvertureMs = (uint64_t) juce::Time::getMillisecondCounter() + 1; // 0.17 : le premier ouvert gagne
    uint64_t meneurCourbes = 0;                                // l'Orbiter dont on partage les courbes (0 : aucun)
    std::atomic<droz::boson::CaseLien*> lienOrbiter { nullptr }; // fil de l'interface -> fil audio
    uint32_t impactVu = 0;                                     // fil audio
    double impactAttendu = -1.0;
    droz::Smoother facteurCosmo;
    std::array<std::array<std::atomic<float>*, nombreChamps>, nombreOnglets> pOnglet {};
    float lire (int onglet, int champ) const noexcept { return pOnglet[static_cast<size_t> (onglet)][static_cast<size_t> (champ)]->load(); }

    // Courbe de base : copie de l'interface, copie partagee sous SpinLock.
    mutable juce::CriticalSection verrouInterface;
    std::array<courbes::Courbe, nombreOnglets> courbeInterface;
    std::array<courbes::Reglage, nombreOnglets> reglageInterface;
    juce::SpinLock verrouPartage;
    std::array<courbes::Courbe, nombreOnglets> courbePartagee;
    std::array<courbes::Reglage, nombreOnglets> reglagePartage;
    std::array<int, nombreOnglets> famillePartagee {};
    std::array<std::atomic<int>, nombreOnglets> versionCourbe {}, famille {}, membre {}, versionSeed {};
    std::array<Seed, nombreOnglets> seedInterface;
    std::array<std::vector<Seed>, nombreOnglets> seedsStockees;
    std::array<courbes::Courbe, nombreOnglets> seedPartagee;
    std::array<courbes::Reglage, nombreOnglets> reglageSeedPartage;
    std::array<int, nombreOnglets> familleSeedPartagee {};
    std::array<std::array<std::atomic<bool>, courbes::nombreFamilles>, nombreOnglets> soloPropre {};
    std::array<std::atomic<bool>, courbes::nombreFamilles> soloCommun {};

    // Retour vers l'interface de ce que joue l'evolution.
    mutable juce::SpinLock verrouLecture;
    std::array<Lecture, nombreOnglets> lectureUI;
    std::array<std::atomic<int>, nombreOnglets> versionLecture {};

    // Reglages d'evolution propres a chaque onglet (non automatisables).
    std::array<std::array<std::atomic<float>, evo::total>, nombreOnglets> evoPropre;
    std::array<std::atomic<float>*, evo::total> evoCommun {};
    std::atomic<uint32_t> graineEvolution { 12345 };

    std::atomic<int> nbCourbes { 1 };
    std::array<std::atomic<int>, nombreOnglets> cibleEmplacement {}, cibleParametre {};
    std::array<juce::String, nombreOnglets> nomsCibles; // sous verrouInterface
    std::array<std::array<float, 1024>, nombreOnglets> valeursTranche {}; // valeur au debut de chaque tranche de la chaine
    std::array<float, nombreOnglets> derniereEnvoyee { -1, -1, -1, -1, -1, -1, -1, -1 }; // derniere valeur donnee au plugin heberge
    std::array<int, nombreOnglets> cleEnvoyee { -1, -1, -1, -1, -1, -1, -1, -1 };      // a quel reglage (emplacement, parametre)
    std::array<bool, nombreOnglets> module {};
    juce::MidiBuffer midiEntree;
    struct FileTrace
    {
        juce::AbstractFifo fifo { tailleTrace };
        std::array<Trace, tailleTrace> points {};
    };
    std::array<FileTrace, nombreOnglets> traces;
    void pousserTrace (int t, double temps, float v, float energie) noexcept;

    // Motifs epingles : copie de l'interface (sous verrouInterface), copie partagee sous SpinLock.
    std::array<std::array<courbes::Souvenir, courbes::maxEpingles>, nombreOnglets> epinglesInterface {}, epinglesPartagees {};
    std::array<int, nombreOnglets> nbEpinglesInterface {}, nbEpinglesPartagees {};
    std::array<std::atomic<int>, nombreOnglets> versionEpingles {};
    std::array<std::atomic<bool>, nombreOnglets> oublierDemande {};
    void partagerEpingles (int t); // sous verrouInterface

    struct Partie
    {
        std::array<courbes::Souvenir, nombreOnglets> courbes {};
        bool valide = false;
    };
    // 0.11 : toutes les memoires (Galaxie * 16 + case), sous verrouInterface ; le fil audio n'a que la Galaxie partagee.
    std::vector<Partie> partiesInterface = std::vector<Partie> (nombreGalaxies * nombreParties);
    std::array<Partie, nombreParties> partiesPartagees {};
    int galaxiePartagee = 0; // sous verrouPartage
    std::atomic<int> galaxie { 0 };
    std::atomic<int> versionParties { 0 };
    void partagerParties(); // sous verrouInterface
    int partiesVuesInterface = 0;
    std::atomic<float>* pPartie = nullptr, *pMemoire = nullptr;
    // Fil audio : derniere valeur vue des reglages "memoire" et "partie" (A-D, gardee pour les anciens projets).
    int memoireVue = 0, partieVue = 0;
    std::atomic<int> memoireIgnoree { -1 };  // valeur du reglage "memoire" deja appliquee (ne pas rejouer)
    std::atomic<int> memoireAAfficher { -1 }; // 0.11 : memoire appliquee par le fil audio, que le reglage doit suivre
    // 0.11 : snapshots de Cosmogony (fil audio).
    uint32_t curseurBoson = 0;
    bool attenteCosmo = false;
    double cibleCosmo = -1.0;
    int galaxieCosmo = 0, caseCosmo = 0;
    std::atomic<int> galaxieDemandee { -1 }; // le fil audio demande a l'interface de partager cette Galaxie
    std::atomic<bool> varierDemande { false }, garderDemande { false }; // 0.15 : notes de commande, faites par le minuteur
    std::bitset<16 * 128> notesCommande; // 0.15 : fil audio, notes d'appui prises comme commandes (leur relache aussi)
    std::atomic<int> memoireCommandee { -1 }; // 0.15 : case demandee par une note (fil audio) ou la tablette
    std::atomic<int> gardeDemandee { -1 };   // 0.11 : Cosmogony "garder partout" : Galaxie * 16 + case a remplir
    bool appliquerPartieAudio (int c) noexcept; // memoire `c` de la Galaxie partagee (sous verrouPartage tente)
    std::atomic<float>* pEco = nullptr, *pEcoCycle = nullptr, *pEcoVie = nullptr, *pEcoDensite = nullptr;
    void timerCallback() override; // remet l'interface a jour apres une partie appliquee par le fil audio
    static bool estDessinee (const courbes::Courbe&, int famille, const courbes::Reglage&) noexcept;
    /** Courbe de reference du role de `t` (-1 : aucune). */
    int referenceDe (int t, int nb) const noexcept;
    void reglerParDefaut (int t);
    void reglerSortieParDefaut (int t);
    std::array<juce::RangedAudioParameter*, nombreOnglets> pSorties {};
    std::array<float, nombreOnglets> derniereSortie {};

    std::atomic<float>* pEcoute = nullptr;
    std::atomic<float>* pSeedDepart = nullptr;
    double tempsNoires = 0.0;     // temps joue en noires, toujours croissant (meme quand le DAW boucle)
    bool etaitEnLecture = false;
    std::atomic<float>* pRythme = nullptr;
    std::atomic<float>* pMesures = nullptr;
    double sr = 48000.0;
    double phaseTon = 0.0;
    droz::Smoother ecoute, ton;

public:
    /** Potard de la courbe t : le point autour duquel elle bouge (reglage oN_potard, 0.19 ; avant, il remplacait la courbe).
        Le geste part au looper de Cosmogony. Fil interface. */
    void tenirMain (int t, bool oui);
    void bougerMain (int t, float v);
    float valeurPotard (int t) const { return valeur (t, "potard") * 0.01f; }

    // 0.19 : une courbe peut piloter un reglage d'une autre courbe (relatif::Reglage). Une courbe a une seule cible :
    // un reglage de la chaine ou un reglage d'une autre courbe. Fil interface.
    struct Liaison
    {
        int courbe = -1, reglage = 0;
        bool valide() const noexcept { return courbe >= 0; }
    };
    Liaison getLiaison (int t) const;
    bool peutPiloter (int source, int courbe) const; // faux : elle-meme, courbe fermee ou boucle
    /** `source` (-1 : une courbe libre, sinon une nouvelle) pilote ce reglage. Renvoie la source, -1 si impossible. */
    int piloter (int courbe, int reglage, int source = -1);
    void retirerLiaison (int t);
    juce::String nomReglageCourbe (int t, int reglage) const;
    /** Ce que pilote la courbe t : un reglage de la chaine ou d'une autre courbe (vide : rien). */
    juce::String nomPilote (int t) const;
    /** La plage parcourue (bas, haut), 0..1. */
    std::pair<float, float> plageAbsolue (int t) const;
    std::array<std::array<std::atomic<float>, relatif::nombreReglages>, nombreOnglets> ecartAffiche {}; // ce que les autres courbes ajoutent
    std::array<std::atomic<double>, nombreOnglets> deriveAffichee {};

    /** La courbe t est-elle remplacee par une prise de Cosmogony sur « Sortie N » ? */
    bool relaisActif (int t) const noexcept { return t >= 0 && t < nombreOnglets && relais[static_cast<size_t> (t)].load (std::memory_order_relaxed); }

private:
    std::array<std::atomic<float>*, nombreOnglets> pSortieBrut {};
    std::array<int, nombreOnglets> indexSortie {};
    std::array<std::atomic<bool>, nombreOnglets> mainTenue {}, relais {};
    std::array<std::atomic<bool>, nombreOnglets> hoteTient {}; // la main tourne le reglage dans la fenetre du plugin
    std::array<std::pair<int, int>, nombreOnglets> priseHote {}; // ce reglage (emplacement, parametre), valable si hoteTient
    /** Potards changes par un chargement, pas par la main : 0 rien, 1 en cours, 2 places, 3 projet rouvert. */
    std::atomic<int> potardsCharges { 0 };
    std::array<std::vector<float>, nombreOnglets> ecartsSource;         // ecart de chaque courbe qui en pilote une autre, par echantillon
    std::array<std::vector<uint8_t>, nombreOnglets> toursSource;        // 1 : elle recommence un tour
    std::array<std::array<float, relatif::nombreReglages>, nombreOnglets> ecartDebut {}; // fil audio : au debut du bloc
    float lirePilote (int onglet, int champ) const noexcept;
    void regler (int t, const char* base, float v);
    void poserPlage (int t, float position);
    bool plageNeuve (int t) const;
    float positionReglage (int t, int reglage) const;
    void potardTourne (int emplacement, int parametre, float v);
    void potardLache (int emplacement, int parametre);
private:
    std::unique_ptr<droz::boson::Reglages> lignesCosmo = std::make_unique<droz::boson::Reglages>();

public:
    /** 0.12 : looper de Cosmogony (mode mapping). Declare en dernier : construit apres l'APVTS, detruit en premier. */
    droz::boson::Mappeur mappeur { *this, droz::boson::Source::biocycles, variante::fx ? "Biocycles FX" : "Biocycles" };

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
