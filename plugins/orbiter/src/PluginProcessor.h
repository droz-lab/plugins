#pragma once

#include <droz/gestes.h>

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/boson2.h>
#include <droz/boson.h>
#include <droz/pistes.h>
#include <droz/scenes.h>
#include <droz/liens.h>
#include <droz/courbes_partagees.h>
#include <droz/dsp.h>
#include <droz/jeu.h>
#include <droz/clave.h>
#include <droz/mappeur.h>
#include <droz/courbes/courbe.h>
#include <droz/courbe_phrase.h>
#include <droz/bibliotheque.h>

#include "moteur/Compositeur.h"
#include "moteur/Grille.h"
#include "moteur/Interprete.h"

#include <array>
#include <atomic>
#include <vector>

/** Droz Orbiter : un generateur MIDI a roles qui suit Cosmogony (FICHE.md). */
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
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void updateTrackProperties (const TrackProperties&) override; // nom de piste -> Qui ecoute de Cosmogony
    void poserNomPiste();
    void inscrireLive(); // 0.13 : liste des pistes de Cosmogony (Boson v2), chaque seconde
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    // Looper de Cosmogony en mode mapping : nos gestes partent par Boson, ses prises reglent nos parametres
    droz::boson::Mappeur mappeur { *this, droz::boson::Source::orbiter, "Orbiter" };
    std::atomic<int> editorWidth { 1080 }, editorHeight { 860 };
    std::atomic<int> pageAffichee { 0 }; // l'onglet ouvert, garde dans l'etat
    std::atomic<int> disposition { -1 };  // 0.16 : pages des fenetres bas et droite, replis (-1 : par defaut)
    std::atomic<bool> pianoGamme { true }; // rouleau : seulement les notes de la gamme (sinon chromatique)

    // --- Gestes (interface, notes de commande) : traites par l'atelier, hors temps reel ---
    enum class Geste : int { regenerer = 0, muter, revenir, garder, grille };
    void demander (Geste g) noexcept;

    // --- Ce que l'interface lit (copies sous verrou court, jamais depuis le fil audio) ---
    // 0.12 (Zomban 22/12 : « les courbes peuvent aussi être pensées et intégrées aux générateurs ») : une courbe CC
    // écrite avec les notes (droz/courbe_phrase.h, commune avec le DS). Sa forme dépend du rôle ; on peut la redessiner
    // au crayon sous la grille (64 points par tour, gardés dans le projet).
    static constexpr int pointsPhrase = 64;
    static droz::phrase::Reglages reglagesPhrase (int role) noexcept;
    static int evenementsPhrase (const gen::Table&, int role, droz::phrase::Evenement* out, int max) noexcept;
    std::array<std::atomic<float>, pointsPhrase> phraseMain {};
    std::atomic<bool> phraseDessinee { false };
    void effacerPhraseMain() noexcept { phraseDessinee = false; }

    struct Vue
    {
        gen::Table table;
        gen::Harmonie harmonie;
        double position = 0.0;  // en noires dans le cycle
        bool relie = false, lecture = false, gele = false;
        int palier = 0;
        bool autonome = false;   // la grille est celle d'Orbiter
        int style = 0;           // le style joue (celui du live si Suit Cosmogony)
        float arcMesures = 0.0f, arcPhase = 0.0f;
        juce::String message;
    };
    void lireVue (Vue&) const;

    // --- Memoires : 16 cases par Galaxie, 16 Galaxies (comme Cosmogony, le Drum Sequencer et Biocycles) ---
    static constexpr int nbGalaxies = 16, nbCasesMemoire = 16, nbMemoires = nbGalaxies * nbCasesMemoire;
    struct Memoire
    {
        bool pleine = false;
        int role = 1, jeu = 0, moteur = 0, style = 0, octave = 0;
        float vie = 40.0f;
        uint64_t graine = 0;
        uint32_t mutation = 0;
        bool pc = false;
        int pcMsb = 0, pcLsb = 0, pcProg = 1;
        bool sel = false;
        int selCc = 20, selVal = 0;
        std::string phrase; // 0.4.2 : la phrase chargee de la bibliotheque (preset Motifs > Phrase), vide si l'idee est composee
    };
    void garderDans (int index);                   // range le jeu actuel (pas sur le fil audio)
    void effacer (int index);
    void rappeler (int index) noexcept;            // a la quantif
    bool lireMemoire (int index, Memoire&) const;
    bool estPleine (int index) const noexcept;
    /** Publie les memoires pour la grille des scenes de Cosmogony (atelier : une fois par seconde ; forcer = tout de suite). */
    void publierScenes (bool forcer = false);
    uint64_t instancePresence() const noexcept { return instance; }
    std::atomic<int> galaxie { 0 }, caseChoisie { 0 }, caseJouee { -1 };
    std::atomic<int> caseEnAttente { -1 }; // rappelee, tombera a la quantification (la case clignote)

    // --- Courbes CC : 4 en facade, jusqu'a 8 ---
    static constexpr int nbCourbes = 8;
    std::atomic<int> courbesVisibles { 4 };

    // 0.5 : lien avec un Biocycles pose sur la meme piste. Lie : l'onglet Courbes se cache et les courbes d'Orbiter
    // n'envoient plus de CC (Biocycles fait mieux ce travail), sauf si l'on garde les courbes d'Orbiter.
    std::atomic<bool> biocyclesLie { false };
    std::atomic<bool> garderCourbes { false };
    bool courbesCoupees() const noexcept { return biocyclesLie.load() && ! garderCourbes.load(); }
    void entretenirLien() noexcept; // atelier (aussi appele par les tests)
    // 0.22 (Zomban 25/12 : « les courbes d'Orbiter se sync avec celles de Biocycles ; le second ouvert ouvre les courbes
    // deja chargees dans le premier ») : droz/courbes_partagees.h. Minuteur du processeur (aussi appele par les tests).
    void synchroniserCourbes();
    /** Les points joues par la courbe c (la forme de sa famille, ou la courbe reprise de Biocycles). Fil de l'interface. */
    void courbeAffichee (int c, droz::courbes::Courbe& out) const;
    std::atomic<int> courbesReprises { 0 };
    // 0.22 : Mes- / Mes+ en « Suit Cosmogony » : la longueur de phrase jouee (0 = celle de la grille) et la grille vue
    // (les deux ecrits par l'atelier, lus par l'interface)
    std::atomic<int> phraseMesuresJouee { 0 }, grilleMesuresVue { 4 }; // +1 a chaque reprise des courbes de Biocycles (l'interface se rafraichit)
    /** Valeur 0-127 envoyee par la courbe c (-1 : eteinte), pour l'interface. */
    int valeurCourbe (int c) const noexcept { return derniereCc[(size_t) c].load(); }
    /** Phase courante (0-1) de la courbe c, pour l'interface. */
    float phaseCourbe (int c) const noexcept { return phaseCc[(size_t) c].load(); }

    // --- Des : un par groupe (Rythme, Hauteurs, Timbre, Vie, Tout), petite ou grande dose ---
    enum class Groupe : int { rythme = 0, hauteurs, timbre, vie, tout };
    /** 0.16 (comme les gestes de Cosmogony) : 1 Developper, 2 Contraster, 3 Depouiller. Fil de l'interface. */
    void gesteDeveloppement (int geste);
    uint32_t gestesDemandesParNote() const noexcept { return gestesNotes.load(); } // pour les tests
    void lancerDe (Groupe, bool grand) noexcept;   // depuis l'interface ou une note (56-60), fait par l'atelier

    // --- Bibliotheque de presets commune (docs/BIBLIOTHEQUE.md), voir Presets.cpp ---
    /** Motifs > Phrase : l'idee qui joue (en fonctions), le role, ses reglages et la graine (fil de l'interface). */
    std::string presetPhrase() const;
    bool chargerPresetPhrase (const std::string& contenu);
    /** La phrase realisee sur la grille du moment, en demi-tons depuis la tonique (lisible par les autres plugins). */
    droz::biblio::Phrase phraseNeutre() const;
    /** L'harmonie qui joue (tonique transposee, gamme, grille) : pour la bibliotheque. Fil de l'interface. */
    droz::biblio::Contexte contexteActuel() const;
    droz::biblio::Cadenas cadenas;
    /** Motifs > Harmonie : la grille d'Orbiter prend cette grille (en degres) et passe en autonome ; Generer revient au generateur. */
    bool chargerGrille (const std::vector<droz::boson::Accord>& grille);
    /** 21/12 : grille retouchee a la main (cases au-dessus du rouleau) ; Revenir = la grille generee. */
    void oublierGrille();
    /** 0.8 : la partie editee a la main dans la grille devient la phrase jouee (gardee avec le projet). */
    void imposerNotes (std::vector<gen::Note> notes, const gen::Harmonie& h, double cycle);
    /** 0.8 : une phrase imposee joue (bibliotheque ou grille editee a la main). */
    /** Vrai si une clave du morceau (Drum Sequencer, Cosmogony) arrive et que le role la suit. */
    bool suitUneClave() const noexcept { return claveSuivie.load(); }
    bool phraseImposee() const
    {
        const juce::ScopedLock li (verrouIdee);
        return ideeFixeActive || ideeFixeNeuve;
    }
    bool grilleALaMain() const;
    /** La grille qui joue (celle d'Orbiter ou de Cosmogony), en degres, pour la ranger. */
    std::vector<droz::boson::Accord> grilleActuelle() const;

    // Banque de 16 patterns (Motifs > Phrase rangees dans le plugin, gardees dans l'etat)
    static constexpr int nbPatterns = 16;
    void rangerPattern (int i, const juce::String& nom);
    bool rappelerPattern (int i);
    void viderPattern (int i);
    juce::String nomPattern (int i) const;
    bool patternPlein (int i) const;
    std::atomic<int> patternJoue { -1 };

    /** Pour les tests : compose et interprete tout de suite (sans attendre l'atelier). */
    void composerMaintenant();

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct Atelier;
    friend struct Atelier;
    void travailler();       // un tour de l'atelier

public:
    /** Une note de commande (canal des commandes), carte commune Droz ; publique pour les tests. */
    void appliquerNote (int note) noexcept;
private:

    // Memoires (atelier et interface sous verrou ; le fil audio n'a que les bits "pleine" et les demandes)
    mutable juce::CriticalSection verrouMemoires;
    std::array<Memoire, nbMemoires> memoires {};
    std::array<std::atomic<uint64_t>, nbMemoires / 64> pleines {};
    std::atomic<int> rappelDemande { -1 }, gardeDemande { -1 };
    std::atomic<bool> rappelEnCours { false }; // l'atelier applique une memoire : le Program Change attend la bascule
    std::atomic<double> rappelPosition { -1.0 };   // -1 : quantif ; tres grand : attendre la chute (snapshot arme)
    void appliquerMemoire (const Memoire&);
    Memoire capturer() const;
    void ecrireMemoire (int index, const Memoire&);

    // Program Change et CC de selecteur : envoyes quand ils changent, ou a la bascule d'une memoire
    std::array<int, 6> pcEnvoye { -1, -1, -1, -1, -1, -1 };
    void envoyerPc (juce::MidiBuffer&, int position, int canal, bool force);
    int armeAttendu = -1;                          // memoire armee par Cosmogony (fil audio)
    double chuteForcee = -1.0;                     // sa chute (fil audio)

    // Courbes (fil audio)
    struct ParamsCourbe { std::atomic<float>* cc = nullptr, *famille = nullptr, *forme = nullptr, *mesures = nullptr, *base = nullptr, *dose = nullptr, *muette = nullptr; };
    std::array<ParamsCourbe, nbCourbes> pCourbes {};
    std::array<droz::courbes::Courbe, nbCourbes> courbes {};
    std::array<int, nbCourbes> courbeCle {};
    // 0.22 : une courbe reprise de Biocycles (dessinee, ou evoluee) : ses points, valables pour une famille/forme (cle)
    mutable juce::SpinLock verrouReprises;
    std::array<droz::courbes::Courbe, nbCourbes> courbesRecues {};      // sous verrouReprises
    std::array<int, nbCourbes> cleRecue { -1, -1, -1, -1, -1, -1, -1, -1 }; // sous verrouReprises (-1 : aucune)
    std::array<std::atomic<int>, nbCourbes> versionRecue {};
    std::array<int, nbCourbes> versionRecueJouee {};                    // fil audio
    void timerCallback() override;
    droz::boson::CourbesPartagees zoneCourbes;
    std::unique_ptr<droz::boson::SynchroCourbes> synchroCourbes;
    droz::boson::EnsembleCourbes* ensembleCourbes = nullptr;
    bool synchroActive = false;
    std::array<std::atomic<int>, nbCourbes> derniereCc {};
    std::array<std::atomic<float>, nbCourbes> phaseCc {};
    void jouerCourbes (int position, double positionNoires, bool lecture) noexcept;
    void jouerPhrase (int position, double positionNoires) noexcept;
    std::unique_ptr<std::array<droz::phrase::Evenement, gen::maxNotes>> evPhrase = std::make_unique<std::array<droz::phrase::Evenement, gen::maxNotes>>();
    int nbEvPhrase = 0, roleEvPhrase = -1, derniereCcPhrase = -1;
    float decalagePhrase = 0.0f; // les courbes libres sur le meme CC, ajoutees a la phrase
    uint32_t versionEvPhrase = 0xffffffffu;
    std::atomic<float>* pPhraseCc = nullptr;
    std::atomic<float>* pPhraseDose = nullptr;
    std::atomic<float>* pPhraseMuette = nullptr;
    std::atomic<float>* pPlanPhrase = nullptr;
    std::atomic<float>* pLiaisons = nullptr;
    std::atomic<float>* pPhraseMesures = nullptr;
    std::atomic<float>* pCourbesMuettes = nullptr;
    std::atomic<float>* pPhraseBase = nullptr;
    std::atomic<float>* pForce = nullptr; // 0.14 force de toutes les notes (%)
public:
    /** 0.14 : la force qui sort (et qu'affiche la grille) pour une note de force f. */
    int forceSortie (int f) const noexcept
    {
        const float k = pForce != nullptr ? pForce->load() / 100.0f : 1.0f;
        return juce::jlimit (1, 127, (int) std::lround ((float) f * k));
    }
private:

    // Kick du Drum Sequencer : les doubles-croches frappees dans la mesure en cours, et celles de la mesure finie
    std::atomic<uint16_t> kicksMesure { 0 };
    std::atomic<uint16_t> kicksDerniere { 0 };
    int64_t mesureKicks = -1;    // fil audio
    std::atomic<float>* pKick = nullptr;
    // Ear candy (0.5) : les doubles-croches ou les autres pistes ont attaque (notes des autres Orbiter, frappes du DS)
    std::atomic<uint16_t> autresMesure { 0 };
    std::atomic<uint16_t> autresDerniere { 0 };
    std::atomic<int64_t> mesureAutres { -1 }; // ecrit par le fil audio

    // 0.13 Nappe : evite le lead. Les notes des autres Orbiter melodiques, une case par double croche absolue
    // (20 bits de position, 8 bits de passage, 5 hauteurs de 7 bits), ecrites par le fil audio, lues par l'atelier.
public:
    uint16_t placesPrises() const noexcept; // ce que l'ear candy evite (0.13)
    static constexpr int nbCasesMelodie = 1024; // 64 mesures
    void noterMelodie (int hauteur, double positionNoires) noexcept;
    void eviterMelodie (gen::Table& t, uint32_t cycle) const noexcept;
private:
    std::unique_ptr<std::array<std::atomic<uint64_t>, nbCasesMelodie>> melodie = std::make_unique<std::array<std::atomic<uint64_t>, nbCasesMelodie>>();
    std::array<std::atomic<uint32_t>, 16> melodiques {}; // instances 24 bits des Orbiter lead, contrechant, arpege, acid
    uint8_t passageMelodie = 0; // fil audio : avance a chaque arret, saut ou boucle (les notes d'avant sont remplacees)
    void chercherMelodiques() noexcept;
    std::atomic<float>* pNappeEvite = nullptr;
    int64_t rafraichiPour = -1; // atelier : tour deja relu avec les dernieres notes

    // 0.13 : panneau Pistes de Cosmogony (couper, solo, figer, regenerer)
    std::unique_ptr<droz::boson::v2::Live> live2 = std::make_unique<droz::boson::v2::Live>();
    droz::boson::v2::SuiviPilotage pilotage; // fil audio
    bool etaitMuette = false;
    uint64_t inscritMs = 0; // atelier
    std::atomic<bool> reponseAvant { false }; // projet d'avant la 0.13 : le contrechant Reponse garde ses phrases de 8 mesures

    // 0.10 Nouvel ecran : apercus (vignettes) des jeux du role et des idees passees (bande « Avant »)
public:
    struct Apercu
    {
        int nb = 0;
        std::array<float, 48> x {}, y {}, l {}; // debut et longueur en part du cycle, hauteur de 0 (bas) a 1 (haut)
    };
    static constexpr int maxApercusJeux = 32;
    /** Vignette du jeu j du role affiche (faux tant qu'elle n'est pas calculee). */
    bool lireApercuJeu (int role, int j, Apercu& a) const
    {
        const juce::SpinLock::ScopedLockType l (verrouApercus);
        if (role != roleApercus || j < 0 || j >= maxApercusJeux || ! (*apercusJeux)[(size_t) j].first)
            return false;
        a = (*apercusJeux)[(size_t) j].second;
        return true;
    }
    /** Les idees passees, la plus recente en dernier. */
    int nbIdeesPassees() const { const juce::SpinLock::ScopedLockType l (verrouApercus); return (int) apercusHistorique.size(); }
    bool lireIdeePassee (int k, Apercu& a) const
    {
        const juce::SpinLock::ScopedLockType l (verrouApercus);
        if (k < 0 || k >= (int) apercusHistorique.size())
            return false;
        a = apercusHistorique[(size_t) k];
        return true;
    }
    /** 0.14 Selecteur d'idees (comme le Drum Sequencer) : 12 cartes du role affiche, d'un jeu (jeu >= 0) ou de tous. */
    static constexpr int nbCartes = 12;
    struct Carte
    {
        bool prete = false;
        int role = 0, jeu = 0;
        int style = 0;     // 0.20 : rang de gen::Style (0 = suit Cosmogony)
        int intensite = 0; // 0.20 : 1 a 5 (0 = celle de la piste)
        uint64_t graine = 0;
        uint32_t mutation = 0, version = 0;
        Apercu apercu;
    };
    /** 0.20 Bibliotheque facon DS : cartes d'un role (-1 = celui de la piste), d'un style (-1 = tous, sinon rang de
        gen::Style), d'une intensite (0 = toutes, 1 a 5) et d'un jeu (-1 = tous). */
    /** Le rang de l'idee qui joue parmi les premieres cartes de son jeu (-1 : une autre). Tablette. */
    static constexpr int nbIdeesDroz = 96;
    int ideeDroz() const noexcept;
    void demanderCartes (int jeu, int page, int role = -1, int style = -1, int intensite = 0);
    bool lireCarte (int k, Carte&) const;
    /** Pose la carte : le jeu et sa graine (l'idee d'avant part dans « Avant »). */
    void choisirCarte (int jeu, uint64_t graine, uint32_t mutation = 0);
    /** 0.20 : pose une carte entiere : son role (s'il change), son style, son intensite (energie fixe), son jeu, sa graine. */
    void choisirCarte (const Carte&);
    /** 0.20 : energie fixe (%) d'une intensite 1 a 5 (le palier du meme numero). */
    static float energieIntensite (int intensite) noexcept { return ((float) juce::jlimit (1, 5, intensite) - 0.5f) * 20.0f; }
    static uint64_t graineCarte (int jeu, int index) noexcept;
    /** Revient a l'idee passee k (0 = la plus ancienne). */
    void revenirA (int k) { revenirIndex = k; demanderTravail(); }
    void demanderTravail();
    /** 0.20 : la case « Pré-écoute » de la bibliotheque (gardee dans le projet). Cochee : un clic pose la carte et la fait
        jouer ; decochee : un clic la choisit seulement, double-clic ou « Poser » la pose. */
    std::atomic<bool> biblioPreecoute { false };
private:
    mutable juce::SpinLock verrouApercus;
    std::unique_ptr<std::array<std::pair<bool, Apercu>, maxApercusJeux>> apercusJeux = std::make_unique<std::array<std::pair<bool, Apercu>, maxApercusJeux>>();
    int roleApercus = -1;       // ecrit sous verrouApercus par l'atelier
    int apercuSuivant = 0;      // atelier
    std::vector<Apercu> apercusHistorique; // parallele a historique, sous verrouApercus
    std::atomic<int> revenirIndex { -1 };
    static Apercu apercuDe (const gen::Idee&);
public:
    /** Le style d'Orbiter d'un style du live (rang du Drum Sequencer). */
    static gen::Style styleDuLiveDe (int rangDS) noexcept;
private:
    static Apercu apercuCarte (const gen::Idee&, const gen::Harmonie&, const Carte&);
    std::unique_ptr<std::array<Carte, nbCartes>> cartes = std::make_unique<std::array<Carte, nbCartes>>();
    std::atomic<int> cartesJeu { -1 }, cartesPage { 0 }, cartesRole { -1 }, cartesStyle { -1 }, cartesIntensite { 0 };
    std::atomic<uint32_t> cartesDemande { 0 };
    uint32_t cartesVue = 0;  // atelier
    int roleCartes = -1, carteSuivante = 0; // atelier
    std::atomic<bool> carteChoisie { false };
    std::atomic<uint64_t> carteGraine { 0 };
    std::atomic<uint32_t> carteMutation { 0 };
    void calculerCartes (gen::Role role, const gen::Harmonie& harmonie);
    void pousserHistorique();
    void calculerApercus (gen::Role role, const gen::Harmonie& harmonie);

    // 0.10 Interactions : une mesure de frappes (bit = double-croche) par source, la mesure en cours et la derniere finie.
    // Sources : 0 kick, 1 snare, 2 hats (frappes du DS), 3 et 4 les Orbiter choisis (par nom de piste).
public:
    static constexpr int nbSources = 5;
    static constexpr int nbAutresVus = 8;
    /** Les autres Orbiter vus (presence Boson) : instance 48 bits, 0 = case vide. Lu par l'interface. */
    std::array<std::atomic<uint64_t>, nbAutresVus> autresVus {};
    /** Nom de piste de l'Orbiter suivi par la source 3 ou 4 (vide = aucun). Ecrit et lu hors fil audio. */
    juce::String pisteSuivie (int k) const { const juce::ScopedLock l (verrouPistesSuivies); return pistesSuivies[(size_t) juce::jlimit (0, 1, k)]; }
    /** Les noms de piste des autres Orbiter vus sur le Boson (interface). */
    juce::StringArray autresOrbiters() const
    {
        juce::StringArray noms;
        char nom[droz::boson::tailleNomPiste];
        for (const auto& a : autresVus)
            if (const auto q = a.load (std::memory_order_relaxed); q != 0 && pistes.lire (q, nom) && nom[0] != 0)
                noms.addIfNotAlreadyThere (juce::String::fromUTF8 (nom));
        noms.sort (true);
        return noms;
    }
    void suivrePiste (int k, const juce::String& nom) { const juce::ScopedLock l (verrouPistesSuivies); pistesSuivies[(size_t) juce::jlimit (0, 1, k)] = nom; }
    /** Ecrit par l'atelier : la source k a frappe dans la derniere mesure (pour l'interface). */
    /** Tests : pose la derniere mesure d'une source comme si elle venait de jouer (mesure 0 de l'hote). */
    void poserFrappesPourTest (int k, uint16_t m) noexcept { sourcesDerniere[(size_t) k] = m; mesureSources[(size_t) k] = 0; }
    uint16_t frappesSource (int k) const noexcept { return sourcesDerniere[(size_t) juce::jlimit (0, nbSources - 1, k)].load(); }
private:
    std::array<std::atomic<uint16_t>, nbSources> sourcesMesure {};
    std::array<std::atomic<uint16_t>, nbSources> sourcesDerniere {};
    std::array<std::atomic<int64_t>, nbSources> mesureSources { -1, -1, -1, -1, -1 }; // ecrit par le fil audio
    std::array<std::atomic<uint32_t>, 2> orbiterSuivi {}; // instance 24 bits de l'Orbiter suivi (0 = aucun), ecrit par l'atelier
    std::array<juce::String, 2> pistesSuivies;
    juce::CriticalSection verrouPistesSuivies;
    std::atomic<float>* pKickDose = nullptr;
    std::array<std::atomic<float>*, nbSources> pRelation {};
    std::array<std::atomic<float>*, nbSources> pDose {};
    std::atomic<float>* pClaveRel = nullptr;
    void noterFrappe (int source, double positionNoires) noexcept;

    // Des (demandes : bits groupe, bit 8 = grand)
    std::atomic<uint32_t> desDemandes { 0 };
    uint32_t compteurDes = 0;
    std::atomic<uint32_t> compteurGestes { 0 }; // 0.16 : interface ou atelier (notes 61-63)
    void appliquerDes (uint32_t demandes);

    // Parametres
    std::atomic<float>* pPc = nullptr, *pPcMsb = nullptr, *pPcLsb = nullptr, *pPcProg = nullptr;
    std::atomic<float>* pSel = nullptr, *pSelCc = nullptr, *pSelVal = nullptr;
    std::atomic<float>* pRole = nullptr;
    std::atomic<float>* pMoteur = nullptr;
    std::atomic<float>* pJeu = nullptr;
    std::atomic<float>* pVie = nullptr;
    std::atomic<float>* pOctave = nullptr;
    std::atomic<float>* pEnergieSource = nullptr;
    std::atomic<float>* pEnergieFixe = nullptr;
    std::atomic<float>* pEnergieDecalage = nullptr;
    std::atomic<float>* pStyle = nullptr;
    std::atomic<float>* pQuantif = nullptr;
    std::atomic<uint8_t> quantifCosmogony { 0 }; // la quantification que Cosmogony publie (droz::gestes::Quand), 0 = pas dit
    std::atomic<float>* pFreeze = nullptr;
    std::atomic<float>* pFreezeMesures = nullptr;
    std::atomic<float>* pBus = nullptr;
    std::atomic<float>* pCanal = nullptr;
    std::atomic<float>* pCanalCmd = nullptr;
    std::atomic<float>* pEcoute = nullptr;
    std::atomic<float>* pGrilleSource = nullptr, *pGrilleMacros = nullptr, *pGrilleStyle = nullptr, *pGrilleTonique = nullptr,
                       *pGrilleGamme = nullptr, *pGrilleMesures = nullptr, *pGrille7e = nullptr, *pGrilleSurprise = nullptr;
    std::atomic<float>* pSubdivision = nullptr, *pApproche = nullptr, *pGlide = nullptr, *pNappeVoix = nullptr, *pNappeOuverture = nullptr,
                       *pNappeRejeu = nullptr, *pNappePlace = nullptr, *pAccSons = nullptr, *pAccBasse = nullptr, *pArpVitesse = nullptr,
                       *pArpOctaves = nullptr, *pArpGate = nullptr, *pArpRedemarrage = nullptr, *pMelForme = nullptr, *pMelPhrase = nullptr,
                       *pMelAmbitus = nullptr, *pMelOrnements = nullptr, *pMelPassage = nullptr, *pMelLiees = nullptr,
                       *pContrePlace = nullptr, *pContreContraire = nullptr;
    // 0.5 : acid, percs synthe, ear candy, transitions ; deux CC envoyes avec les attaques (selon le role)
    std::atomic<float>* pAcidSilences = nullptr, *pAcidSlides = nullptr, *pAcidAccents = nullptr, *pAcidLongueur = nullptr,
                       *pPercCouleur = nullptr, *pPercEvite = nullptr, *pRarete = nullptr, *pTransFins = nullptr, *pClave = nullptr,
                       *pCcA = nullptr, *pCcB = nullptr;
    std::atomic<float>* pVieSilences = nullptr, *pVieOrnements = nullptr, *pVieTonales = nullptr, *pVieRythme = nullptr,
                       *pVieVelocite = nullptr, *pVieHumain = nullptr, *pVieLongueur = nullptr, *pVieEvolution = nullptr, *pVieMemoire = nullptr;
    gen::ReglagesRole reglagesRole() const noexcept;
    gen::ReglagesVie reglagesVie() const noexcept;

    // Grille autonome (atelier) : la graine, la cle de ce qui l'a ecrite, la derniere ecrite
    std::atomic<uint64_t> graineGrille { 0x6A1ull };
    uint64_t cleGrille = 0;
    gen::Harmonie grilleAutonome = gen::harmonieLocale();
    std::atomic<bool> ignorerMacros { false }; // grille autonome sans les macros de Cosmogony (fil audio)

    // Idee : graine et mutation (gardees dans l'etat), historique pour Revenir
    std::atomic<uint64_t> graine { 0x5EEDull };
    std::atomic<uint32_t> mutation { 0 };
    std::vector<std::pair<uint64_t, uint32_t>> historique; // atelier seulement
    std::atomic<uint32_t> gestes { 0 };                    // bits : Geste demandes
    std::atomic<uint32_t> gestesNotes { 0 };               // 0.16 : bits 1-3, Developper / Contraster / Depouiller par note

    // Boson
    droz::boson::Lien boson;
    droz::boson::LienJeu bosonJeu;
    uint64_t instance = 0;
    droz::boson::Claves claves; // 0.9 : la clave du morceau (Drum Sequencer ou Cosmogony)
    std::atomic<bool> claveSuivie { false };
    droz::boson::Pistes pistes; // nom de la piste de l'hote, pour Qui ecoute de Cosmogony
    std::unique_ptr<droz::boson::Scenes> scenesBoson = std::make_unique<droz::boson::Scenes>(); // grille des scenes de Cosmogony
    uint64_t scenesMs = 0;
    droz::boson::Liens liens;   // 0.5 : ce qu'Orbiter dit au Biocycles de sa piste (atelier seulement)
    droz::boson::CaseLien* caseLien = nullptr;
    std::atomic<float> energieLien { 0.5f };
    std::atomic<int> dropLien { 0 };
    std::atomic<double> impactLien { -1.0 };
    // 0.9.1 : le silence avant l'impact se joue a la note pres (la table ne se vide plus : elle basculait une mesure trop tard)
    std::atomic<double> respirationDebut { -1.0 }, respirationFin { -1.0 };
    std::atomic<float> cycleLien { 0.0f };
    double impactSigne = -1.0;
    juce::SpinLock verrouNomPiste;
    juce::String nomPiste;
    uint32_t curseurEvenements = 0;
    int compteurPresence = 0;

    // Phrase imposee par la bibliotheque (interface -> atelier, sous verrouIdee)
    mutable juce::CriticalSection verrouIdee;
    gen::Idee ideeFixe, ideeVue;
    bool ideeFixeNeuve = false, ideeFixeActive = false;
    uint64_t cleFixe = 0;
    uint64_t cleIdeeFixe() const noexcept;
    std::vector<droz::boson::Accord> grilleImposee;  // sous verrouIdee
    bool grilleImposeeNeuve = false, grilleImposeeActive = false;
    uint64_t graineImposee = 0;
    std::array<std::string, nbPatterns> patterns;   // sous verrouMemoires
    std::array<juce::String, nbPatterns> nomsPatterns;

    // Atelier (fil hors temps reel)
    std::unique_ptr<Atelier> atelier;
    gen::Idee idee;
    uint64_t cleIdee = 0;
    uint64_t cleTable = 0;
    uint32_t versionTable = 0;
    juce::String message;

    // Table publiee (atelier -> audio) et table jouee
    juce::SpinLock verrouTable;
    gen::Table tablePubliee;
    // 0.10 : ce que la grille montre = la table que le fil audio JOUE (pas celle preparee pour le tour suivant)
    std::unique_ptr<std::array<gen::Table, 3>> tablesRecentes = std::make_unique<std::array<gen::Table, 3>>();
    int tableRecente = 0;
    std::atomic<uint32_t> versionJouee { 0 };
    bool tableChange = false;          // vrai : un changement de contenu (quantifie), faux : l'evolution d'un cycle
    double tableBord = -1.0;           // changement venu d'une memoire : position de la bascule (-1 : quantif)
    bool tablePc = false;              // changement venu d'une memoire : envoyer le Program Change a la bascule
    int tableCase = -1;
    uint32_t cycleTablePubliee = 0;
    gen::Table tableJouee, tableAttente;
    // Transitions (0.5) : la montee et l'impact du drop de Cosmogony, dates depuis l'impact ; joues a la date de l'impact
    gen::Table tableDropPubliee, tableDropJouee;
    double impactPublie = -1.0e300, impactJoue = -1.0e300;
    uint32_t versionDropVue = 0;
    uint64_t cleDrop = 0;              // atelier
    bool attente = false, attenteChange = false, attentePc = false;
    double attenteBord = -1.0;
    int attenteCase = -1;
    uint32_t attenteCycle = 0;
    uint32_t versionVue = 0;

    // Vue (atelier et audio -> interface)
    mutable juce::SpinLock verrouVue;
    gen::Harmonie harmonieVue;
    std::atomic<double> positionVue { 0.0 };
    std::atomic<bool> lectureVue { false }, relieVue { false }, geleVue { false }, autonomeVue { false };
    std::atomic<int> palierVue { 0 }, styleVue { 0 };
    std::atomic<float> arcVue { 0.0f }, arcPhaseVue { 0.0f };

    // Lecture (fil audio)
    std::atomic<uint32_t> cycleCourant { 0 };
    double sr = 44100.0;
    bool jouait = false;
    double dernierPpq = -1.0;
    struct Active { int8_t note = -1; double fin = 0.0; };
    std::array<Active, 128> actives {};
    double freezeDebut = -1.0;
    int dernierCanal = 1;

    // Sortie MIDI ecrite dans un tampon prepare, puis echangee avec celui de l'hote (aucune allocation)
    juce::MidiBuffer sortie, reserve;
    bool reserveEchangee = false;

    // Ecoute : petite synthese d'esquisse
    struct Voix { int note = -1; double phase = 0.0, inc = 0.0; float env = 0.0f; bool relache = true; float force = 0.0f; };
    std::array<Voix, 8> voix {};
    void ecouteNote (int note, int force, bool on) noexcept;
    void publierNote (int note, int force, double positionNoires) noexcept;
    double noiresBloc = 0.0; // position (noires) du debut du bloc, pour les notes coupees d'un coup

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
