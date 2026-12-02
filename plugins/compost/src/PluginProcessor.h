#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>

#include "Chef.h"

#include <atomic>
#include <cstdint>

/** Etat commun aux instances chargees dans le meme processus (verifie dans Live 12.4.16, Windows) : les chefs s'y
    declarent, le premier declare (le meneur) y diffuse sa table, les pupitres la lisent. Un hote qui isole ses
    plugins donne un etat par instance : le pupitre s'y tait et le dit. */
struct Partage
{
    std::atomic<int> instances { 0 };
    std::atomic<int> chefs { 0 };
    std::atomic<std::uint64_t> meneur { 0 }; // identifiant de l'instance chef que suivent les pupitres, 0 : aucune
    compost_plugin::Diffusion diffusion;
};
Partage& partage() noexcept;

class PluginProcessor final : public juce::AudioProcessor, private juce::Timer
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

    /** Ecrit le cycle d'un role (roleBasse ou roleAccords, accords tenus) dans un fichier MIDI temporaire nomme
        d'apres le role, la tonique, le mode et les chiffrages (fil de l'interface). Fichier inexistant si aucune table
        n'est la (pupitre sans chef, chef qui n'a encore rien compose). */
    juce::File ecrireClip (int role) const;
    static juce::String nomDuClip (const compost_plugin::Table&, int role); // ASCII, sans extension

    //==============================================================================
    // Saisie accord par accord (palier 2, etape 4). Fil de l'interface (ou des tests), jamais le fil audio.
    /** Impose un chiffrage a la case i du cycle (0 a 7), ou la libere si "chiffrage" est vide. Faux, avec le message,
        si le chiffrage ne se lit pas dans la gamme courante. Le chef recompose. "tape" : texte tape a la main, lu d'abord
        dans l'ecriture affichee (reglage "chiffrage"), l'autre en repli ; sinon (boutons, tests) : chiffrage classique. */
    bool saisirCase (int i, const juce::String& chiffrage, juce::String& erreur, bool tape = false);
    compost_plugin::CasesSaisies casesSaisies() const;
    /** Les accords qu'on peut poser a la case i, classes par probabilite dans le style (compost::suggestions). */
    compost::Suggestions suggestions (int i) const;

    /** Ecoute au clic (retours de Fx sur le 0.0.4) : fait entendre un accord (quatre hauteurs, de la basse vers le
        haut) pendant une seconde, sur la sortie MIDI et dans le temoin, a l'arret comme en lecture. Comme la lecture :
        les voix du role de l'instance (ou les quatre en sortie "les quatre voix"), basse canal 1, accords canal 2. Une
        note que la lecture fait deja sonner n'est ni rejouee ni coupee. Fil de l'interface : rien n'attend le fil audio. */
    void ecouter (const int (&hauteurs)[compost_plugin::voixTable]) noexcept;
    /** Une note seule (clic sur sa tete dans la portee) : la voix "voix" a la hauteur "hauteur", sur le canal de son role,
        meme si l'instance joue l'autre role (on a clique dessus pour l'entendre). */
    void ecouterNote (int voix, int hauteur) noexcept;
    /** La meme chose pour un chiffrage du mode courant (bouton du selecteur), dispose par dispositionEcoute. */
    bool ecouterChiffrage (const juce::String& chiffrage);
    static constexpr double dureeEcoute = 1.0; // secondes

    //==============================================================================
    // Emplacements de presets (palier 2, etape 4) : le parametre "emplacement" (1 a 8, automatisable) choisit une case
    // ou sont ranges les reglages du chef (tonique, gamme, style, surprise, graine, accords, sons, duree d'un accord,
    // motif, texture) et
    // les cases saisies. Changer d'emplacement remet ces reglages ; tourner un reglage le range dans l'emplacement
    // courant ; un emplacement vide prend une copie des reglages du moment. Fil de message (minuterie, 20 fois par
    // seconde), appele aussi par les tests.
    void synchroniserEmplacement();
    static constexpr int nbEmplacements = 8;
    static const char* const idsEmplacement[]; // les reglages du chef ranges par emplacement
    static constexpr int nbReglagesEmplacement = 10;
    int emplacementCourant() const; // 0 a 7, -1 avant la premiere synchronisation

    static juce::StringArray nomsDesRoles();   // Basse, Accords (version_etat 2)
    static juce::StringArray nomsDesModes();   // modesDuPlugin, nommes comme dans la base
    static juce::StringArray nomsDesNotes();
    static juce::StringArray nomsDesMotifs(); // motifsDuPlugin, nommes par leur titre court

    // Ce que joue un role : les voix de la table (0 = basse ; 1 a 3 = les trois voix du haut).
    static constexpr int roleBasse = 0, roleAccords = 1;
    static constexpr int velociteBasse = 96, velociteAccords = 80; // fixes au 0.1 : les nuances viennent au palier 3

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<int> editorWidth { 960 }, editorHeight { 720 }; // PluginEditor::largeurDefaut, hauteurDefaut

    // Identifiant unique de l'instance dans le processus (Diffusion::nouvelIdentifiant).
    const std::uint64_t identifiant;

    // Lu par l'interface et les tests, ecrit par le fil audio.
    std::atomic<double> vuPpq { 0.0 }, vuBpm { 0.0 };
    std::atomic<bool> vuLecture { false };
    std::atomic<bool> vuChefPresent { false };  // pupitre : un chef diffuse dans ce processus
    std::atomic<int> vuCase { -1 };             // case du cycle jouee, -1 si rien ne joue
    std::atomic<double> vuMesureNoires { 4.0 }; // longueur de la mesure de l'hote, en noires
    std::atomic<std::uint32_t> vuNumeroTable { 0 }; // numero de la table recue par le fil audio (tests)

    // Base de connaissances embarquee (src/Savoir.h), lue a la construction, sur le fil de message : la premiere
    // instance du processus l'analyse (environ 50 ms), les suivantes la retrouvent.
    const bool baseValide;

    // Reglages du chef lus dans les parametres (atomiques) : le fil du chef s'en sert. Faux si l'instance est pupitre.
    bool reglagesDuChef (compost_plugin::Reglages&) const noexcept;

    // Le chef (src/Chef.h) : compose hors du fil audio, publie une table fixe. Cree a la construction.
    compost_plugin::Chef& chef() noexcept { return *compositeur; }

    // La table que montre l'interface : celle du chef sur un chef, la table diffusee sur un pupitre qui voit un chef.
    // Fil de l'interface seulement (verrou bloquant bref).
    compost_plugin::Table tableVue() const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void timerCallback() override { synchroniserEmplacement(); }

    struct Emplacement
    {
        bool rempli = false;
        float valeurs[nbReglagesEmplacement] {}; // valeurs des parametres (pas normalisees), dans l'ordre d'idsEmplacement
        compost_plugin::CasesSaisies cases {};
    };
    Emplacement releve() const;            // reglages courants (verrouEmplacements tenu)
    void appliquer (const Emplacement&);   // fil de message (verrouEmplacements tenu)

    // Cases saisies : ecrites par l'interface, lues par le fil du chef (jamais le fil audio).
    mutable juce::SpinLock verrouCases;
    compost_plugin::CasesSaisies saisies {};

    mutable juce::CriticalSection verrouEmplacements; // fil de message et sauvegarde de l'etat ; jamais le fil audio
    Emplacement emplacements[nbEmplacements];
    int courant = -1;
    // Jamais tenu pendant qu'on previent l'hote (risque d'interblocage avec un hote qui sauve depuis un autre fil).
    std::atomic<bool> chargement { false };   // setStateInformation en cours : la minuterie ne touche a rien
    std::atomic<bool> enApplication { false }; // un emplacement est remis : la sauvegarde garde ce qu'il range
    bool rappeler = false;                     // apres un chargement, l'emplacement courant fait foi (verrou tenu)

    struct Active
    {
        bool tenue = false;
        int canal = 1, hauteur = 60;
        double fin = 0.0;     // date de fin, en noires depuis le debut du morceau
        bool entiere = false; // dure toute sa case (notes communes tenues : regle motif-notes-communes)
    };

    // Une attaque du motif a une date : voix de la table (masque), fin, force, duree de toute la case.
    struct Attaque
    {
        std::uint32_t voix = 0;
        double fin = 0.0;
        int force = 85;
        bool entiere = false;
    };
    static constexpr int attaquesMax = compost_plugin::frappesMax + 1;

    struct Voix
    {
        bool libre = true, tenue = false, attaque = false;
        int canal = 1, hauteur = 60;
        double phase = 0.0, increment = 0.0;
        float enveloppe = 0.0f, niveau = 0.0f;
    };

    enum class Source { aucune, chef, diffusion };

    void declarerChef (bool chef) noexcept;
    void toutCouper (int echantillon) noexcept;
    void entrerCase (std::int64_t indice, double date, int echantillon) noexcept;
    bool prochaineFrappe (double& date) const noexcept;
    void frapper (const Attaque* attaques, int n, double date, int echantillon) noexcept;
    void finir (double date, int echantillon) noexcept;
    void adopter() noexcept;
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
    std::atomic<float>* pRythme = nullptr; // muet depuis 0.0.7 (la conversion des anciens etats lit l'arbre)
    std::atomic<float>* pDuree = nullptr;
    std::atomic<float>* pMotif = nullptr;
    std::atomic<float>* pTexture = nullptr;
    std::atomic<float>* pEmplacement = nullptr;
    std::atomic<float>* pCommunes = nullptr;
    std::atomic<float>* pChiffrage = nullptr;

    std::unique_ptr<compost_plugin::Chef> compositeur;

    // Fil audio. "recue" : la derniere table arrivee de la source ; "jouee" : celle qu'on lit, remplacee par "recue"
    // seulement a un debut de mesure (ou a la reprise de la lecture).
    compost_plugin::Table tableRecue, tableJouee;
    Source source = Source::aucune;

    static constexpr int maxActives = 16; // au plus 4 voix sonnent a la fois ; marge
    static constexpr int maxVoix = 8;
    Active actives[maxActives];

    // Ecoute au clic : demandee par l'interface (copie fixe sous SpinLock, numero qui monte), jouee par le fil audio.
    struct DemandeEcoute
    {
        int hauteurs[compost_plugin::voixTable] {};
        bool seule[compost_plugin::voixTable] {}; // note seule : cette voix, quel que soit le role ; les autres muettes
        bool noteSeule = false;
        std::uint32_t numero = 0;
    };
    juce::SpinLock verrouEcoute;
    DemandeEcoute demandeEcoute; // ecrite sous verrouEcoute
    std::uint32_t ecouteVue = 0; // fil audio
    struct NoteEcoute
    {
        int canal = 0, hauteur = 0;
        bool sonne = false;
    };
    NoteEcoute ecoute[compost_plugin::voixTable];
    std::int64_t resteEcoute = 0; // echantillons avant la fin de l'ecoute (fil audio)
    bool ecouteEnCours() const noexcept { return resteEcoute > 0; }
    void jouerEcoute (int numSamples) noexcept;
    void couperEcoute (int echantillon) noexcept;
    void oublierEcoute() noexcept;
    bool lectureFaitSonner (int canal, int hauteur) const noexcept;
    Voix voix[maxVoix];
    juce::MidiBuffer sortieMidi; // reservee dans prepareToPlay, recopiee dans le tampon de l'hote

    droz::Smoother temoin;
    double frequence = 48000.0;
    float coefAttaque = 0.0f, coefTenue = 0.0f, coefRelache = 0.0f;

    // Lecture : la grille des cases est ancree au debut du morceau (case k = [k, k+1[ x longueurCase noires). Dans une
    // case, le motif repart de son debut ; "repFrappe" et "indiceFrappe" disent la prochaine frappe a jouer.
    bool enLecture = false;
    bool chefDeclare = false;
    double ppqAttendu = 0.0;
    double mesureNoires = 4.0;     // de l'hote ; 4/4 s'il ne la donne pas
    double longueurCase = 4.0;     // en noires, celle de la table jouee
    std::int64_t caseCourante = 0;
    int repFrappe = 0, indiceFrappe = 0;
    int roleJoue = -1;
    bool joueTout = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
