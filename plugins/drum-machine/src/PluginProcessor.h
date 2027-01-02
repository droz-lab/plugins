#pragma once

#include "Affichage.h"
#include "Chargeur.h"
#include "Fil.h"
#include "Live.h"
#include "Miroir.h"
#include "Matieres.h"
#include "Modele.h"
#include "moteur/Annonces.h"
#include "moteur/Moteur.h"

#include "yoy/SnareYoy.h"

#include <droz/bibliotheque.h>
#include <droz/boson.h>
#include <droz/dsp.h>
#include <droz/gestes.h>
#include <droz/mappeur.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include <atomic>
#include <bitset>
#include <functional>
#include <map>
#include <set>

class SeqProcessor; // le Drum Sequencer (Sequenceur.h)
class ExportAudio;
namespace ddm { class Relais; }

class PluginProcessor final : public juce::AudioProcessor, private juce::Timer, private juce::AudioProcessorParameter::Listener
{
public:
    /** horsLigne : pour le rendu d'un export. Les autres plugins Droz ne le voient pas. */
    explicit PluginProcessor (bool horsLigne = false);
    ~PluginProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; } // l'option « Sortie MIDI »
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> editorWidth { 1460 }, editorHeight { 950 };
    std::atomic<int> pageVue { -1 }; // la page ouverte, tant que le plugin est charge ; -1 : au choix de l'interface
    /** Canal des notes de commande communes a la serie (droz/gestes.h). 0 : aucune. */
    std::atomic<int> canalCommandes { droz::gestes::canalParDefaut };
    void updateTrackProperties (const TrackProperties&) override; // le nom de la piste, montre par Cosmogony

    //==========================================================================
    // Le kit, cote interface (fil des messages). Lire : modele(). Changer : modifier(), qui l'envoie a l'audio.
    ddm::Modele modele() const
    {
        const juce::ScopedLock l (verrou);
        return kit;
    }
    void modifier (const std::function<void (ddm::Modele&)>& f);
    /** Augmente a chaque changement du kit : l'interface relit alors le modele. */
    std::atomic<uint32_t> revision { 0 };

    void chargerKit (const ddm::usine::Kit& k);
    /** Charge un son d'usine sur une piste ; une piste vide prend le son et le groupe donnes. */
    void chargerSon (int piste, const ddm::usine::Son& s);
    void ajouterPiste (int piste, droz::kit::Son son, int groupe, const ddm::usine::Son& s, int laCase = -1); // laCase : ou la montrer sur la page Kit, -1 = au mieux
    void retirerPiste (int piste);
    /** Une matiere de base sur la couche de sample (Matieres.h), nullptr : rien. Le reste du son ne bouge pas. */
    bool poserMatiere (int piste, const ddm::matieres::Info* quoi);
    bool chargerSample (int piste, const juce::File& f);
    /** Un sample de la bibliotheque prend la piste, seul. Faux : le fichier a disparu ou ne se lit plus. */
    bool chargerEchantillon (int piste, const ddm::Echantillon& s) { return chargerEchantillon (piste, ddm::preparerSample (ddm::Chargeur::choix (s))); }
    /** Le meme, deja lu et pese (ddm::Chargeur) : immediat. */
    bool chargerEchantillon (int piste, const ddm::SamplePret& s);
    /** La snare de YoY prend la piste : son coup fini joue comme un sample seul. La premiere fois les macros repartent de la
        leur ; ensuite (le son change sous la main) elles restent ou elles sont. Fil de l'interface. Faux : silence, rien ne change. */
    bool poserSnareYoy (int piste, const yoy::Snare& s, const juce::String& nomAvant = {}); // nomAvant : le nom que la snare avait donne ; un nom ecrit a la main reste
    /** Le coup de YoY en fichier, pour que le projet se rouvre sans le refaire. */
    void ecrireSnareYoy (int piste) const;
    /** Joue un son une fois, a part du kit. nullptr : silence. */
    void essayer (std::shared_ptr<const juce::AudioBuffer<float>> son, double frequence);
    static juce::File dossierSnares();
    void refaireSnaresYoy(); // leur fichier a disparu (autre ordinateur) : rendues depuis leurs reglages. Par l'horloge
    /** Pour essayer un son puis rendre la piste comme elle etait. */
    struct Avant { ddm::Modele kit; int piste = -1; /* la seule rendue */ ddm::Macros macros {}; };
    Avant garder (int piste) const { return { modele(), piste, macros (piste) }; }
    void rendre (const Avant& a);
    /** Les macros que montrent les pages (Affichage.h). Fil des messages, ou celui de l'hote pour l'etat. */
    ddm::Affichage affichage() const
    {
        const juce::ScopedLock l (verrou);
        return vueMacros;
    }
    void changerAffichage (const std::function<void (ddm::Affichage&)>& f);
    /** A l'ouverture de l'interface : un projet sans choix prend celui garde sur l'ordinateur. */
    void ouvrirAffichage();
    /** Les derniers sons essayes : temporaire, jamais dans le projet. */
    ddm::Fil fil;
    /** Les dossiers de samples, communs a toutes les Drum Machine ouvertes. */
    juce::SharedResourcePointer<ddm::Dossiers> dossiers;
    /** 0 : tout dans la principale. 1 : trois bus (kick et snare, hats et cymbales, le reste). */
    void repartirSorties (bool troisBus);

    // Presets de la bibliotheque commune
    static constexpr const char* formatKit = "drum-machine-kit-1";
    static constexpr const char* formatSon = "drum-machine-son-1";
    bool enregistrerKit (const juce::String& nom);
    bool enregistrerSon (int piste, const juce::String& nom);
    void chargerPreset (const droz::biblio::Preset& p, int piste);
    /** Etat du kit (sans les macros du kit) : pour revenir a celui d'avant. */
    std::unique_ptr<juce::XmlElement> photo() const;
    void remettre (const juce::XmlElement& x);

    //==========================================================================
    // Le de. Rend le nombre de pistes changees (0 : tout est au cadenas).
    int varier (const std::vector<int>& pistes) { return varier (pistes, juce::Random::getSystemRandom().nextInt64()); }
    int varier (const std::vector<int>& pistes, juce::int64 graine);
    int varierKit (juce::int64 graine = 0); // 0 : au hasard
    /** Une partie, comme les notes 55 a 57 : 0 kick et snare, 1 hats et cymbales, 2 le reste. */
    int varierPartie (int partie, juce::int64 graine = 0);
    void cadenas (int piste, bool ferme);

    // Annuler et retablir : l'etat du kit (photo) apres chaque geste. Un glisser ne compte qu'une fois.
    bool annuler() { return reculer (passe, futur); }
    bool retablir() { return reculer (futur, passe); }
    bool peutAnnuler() const noexcept { return ! passe.empty() || sale.load(); }
    bool peutRetablir() const noexcept { return ! futur.empty(); }
    /** Execute les notes de commande recues par le fil audio (25 fois par seconde ; public pour les tests). */
    void traiterCommandes();
    /** TouchOSC (droz/telecommande.h) : une commande de la tablette, les noms qu'elle affiche. Fil de l'interface. */
    void commanderTablette (int note);
    void etiqueterTablette();
    uint32_t pourBoson() const noexcept { return (uint32_t) (instance & 0xffffffu); }
    void suivreMiroir(); // public pour les tests
    void kitVoisin (int sens);
    void sonVoisin (int piste, int sens);
    /** Termine les gestes en cours : a appeler avant de detruire un controle que la main tient peut-etre. */
    void finirGestes();
    /** Range l'etat du moment dans l'historique, s'il a change. */
    void figer();

    /** Joue une piste depuis l'interface. couche : -1 = toutes. */
    void ecouter (int piste, float force = 0.8f, int couche = -1) noexcept
    {
        if (piste >= 0 && piste < ddm::nbPistes)
            ecoutes[(size_t) piste].store ((uint32_t) (juce::jlimit (1, 255, juce::roundToInt (force * 255.0f)) | ((couche + 2) << 8)));
    }

    /** Joue l'elan d'une piste, puis son coup, comme dans le morceau. */
    void ecouterElan (int piste) noexcept
    {
        if (piste >= 0 && piste < ddm::nbPistes)
            ecoutes[(size_t) piste].store (204u | drapeauElan);
    }

    ddm::Macros macros (int piste) const noexcept;
    /** Les reglages de mixage d'une piste tels que le moteur les lit. */
    juce::RangedAudioParameter* parametre (int piste, const char* suffixe) const { return apvts.getParameter (id (piste, suffixe)); }
    static juce::String id (int piste, const char* suffixe) { return "p" + juce::String (piste + 1) + "_" + suffixe; }

    //==========================================================================
    // Le sequenceur (0.6, Fusion.cpp). Eteint : la Drum Machine d'avant, jouee par des notes.
    std::unique_ptr<SeqProcessor> seq;
    bool seqActif() const noexcept { return pSeq->load() > 0.5f; }
    /** Eteinte : aucun son, le sequenceur continue (sa sortie MIDI aussi). */
    bool sonActif() const noexcept { return pSon->load() > 0.5f; }
    std::atomic<bool> sortieMidi { false }; // les notes du sequenceur sortent aussi en MIDI
    /** Ce qu'une memoire rappelle, et ce que « Varier » tire. */
    enum Portee { pTout = 0, pPattern, pSons };
    std::atomic<int> porteeMemoire { pTout }, porteeVarier { pTout };
    /** Une memoire rangee depuis Live garde aussi la position des macros ; ce bouton dit si le rappel les reprend. */
    std::atomic<bool> rappelMacros { true };
    using MacrosLive = std::array<float, (size_t) ddm::live::nbLive>; // unites des parametres
    bool memoireAvecMacros (int i) const { const juce::ScopedLock l (verrou); return memoiresMacros.count (i) != 0; }
    bool memoireAvecSons (int i) const { const juce::ScopedLock l (verrou); return memoiresSons.count (i) != 0; }
    /** Ce que la page Live fait au pattern, aux sons, ou aux deux (porteeVarier). Tombe a la prochaine bascule, comme une
        memoire ; tout de suite a l'arret. Faux : rien n'a change (tout est au cadenas). */
    enum Geste { gVarier = 0, gDevelopper, gContraster, gDepouiller };
    bool transformer (Geste g, juce::int64 graine = 0);
    bool varierPortee() { return transformer (gVarier); }
    /** La meme chose avec un pattern ou un kit choisi : pattern nul ou kit vide, il ne bouge pas. */
    bool arriver (const std::function<void()>& pattern, const juce::String& kitTexte);
    /** La photo d'un kit d'usine ou d'un preset, sans le charger. Vide : illisible. */
    juce::String photoDe (const ddm::usine::Kit& k) const;
    juce::String photoDe (const droz::biblio::Preset& p) const;
    juce::String photoDuKit() const { return texteDuKit(); }

    /** « Build » (page Live, ex-Base) : quelques sons, partie A, ni fill, ni variation, ni arc, ni crash. Les elements entrent
        etape par etape, dans l'ordre du chemin (Fusion.cpp). Un second appui rend les sequences completes ; un drop aussi. */
    static constexpr int nbChemins = 5, nbEtapes = 5;
    std::atomic<int> cheminBuild { 0 }, etapeBuild { 0 };
    void basculerBuild();
    void reglerBuild (int chemin, int etape);
    bool buildActif() const noexcept;
    static const char* nomChemin (int chemin) noexcept;
    static const char* nomEtape (int chemin, int etape) noexcept;

    /** Ce que le bouton Roll (et le pad Rolls) fait rouler. */
    enum Rouleur { rHat = 0, rSnare, rKick, rPercs, rSnareHat, rTourne, nbRouleurs };
    std::atomic<int> rouleur { rHat };
    /** La part d'un coeur que prend le plugin, 0 a 1, lissee sur un tiers de seconde ; nbBlocs dit si l'hote nous appelle. */
    std::atomic<float> charge { 0.0f };
    std::atomic<uint32_t> nbBlocs { 0 };
    std::atomic<int> nbRolls { 4 }; // coups par pas du bouton Roll, 2 a 6 (le pad Rolls, lui, suit la main)
    void reglerNbRolls (int n);
    float baisseBuild = 0.0f; // fil audio : 1 a la premiere etape de Build, 0 quand tout joue
    void reglerRouleur (int r);
    /** Accorde le sequenceur au kit : pistes, noms, muets, canal des commandes. 25 fois par seconde (public : tests). */
    void accorder();
    /** Le potard d'un raccourci de Live et son reglage d'origine : le dernier qui a bouge a raison. */
    void accorderRaccourcis();
    juce::RangedAudioParameter* reglageDuRaccourci (int k);
    /** Ce que les macros ajoutent en ce moment aux effets du kit, dans l'ordre de live::But depuis kFiltre. */
    std::array<std::atomic<float>, (size_t) ddm::live::nbPiece> decalagesPiece {};
    droz::kit::Kit kitPartage() const;
    /** L'export audio : il continue si la fenetre se ferme. Fil des messages. */
    ExportAudio& exporteur();

    /** Les derniers patterns poses par la bibliotheque de cartes : celui qui joue se reconnait a son style et a sa graine, avant
        comme apres la bascule, et quand Avant le ramene. */
    struct PatternGarde { juce::String cle, nom; int style = -1; uint32_t graine = 0; };
    PatternGarde patternGarde() const;
    void garderPattern (const PatternGarde&);

    // La page Live
    static juce::String idLive (int i) { return "live_" + juce::String (ddm::live::macros[i].id); }
    ddm::live::Montre montre() const { const juce::ScopedLock l (verrou); return vueLive; }
    void changerMontre (const std::function<void (ddm::live::Montre&)>& f);
    /** Toutes les macros de la page Live au neutre. */
    void neutreLive();
    /** Sans kick, snares, hats ou percussions : un bit par groupe de la piste, comme les tuiles de la page Live. Toutes coupees : on les rend. */
    void couperGroupes (uint32_t groupes);
    /** Met une macro a une place de la page Live ; deja montree ailleurs, les deux places s'echangent. */
    void montrerMacro (int place, int macro);
    /** « Avant » de la page Live : le dernier Varier, pattern et sons selon sa portee. Rend faux s'il n'y a rien avant. */
    bool avantLive();
    std::vector<int> porteesLive;   // la portee de chaque idee, de la plus vieille a la derniere (Avant les remonte)
    /** Ce qu'une macro vaut en ce moment, drop et fills compris (-1 a 1). Affichage. */
    std::array<std::atomic<float>, (size_t) ddm::live::nbLive> valeursLive {};

    ddm::Moteur moteur;
    /** Le coup que vise l'elan en cours d'une piste (noires de l'hote), tres negatif sinon. Pour les tests. */
    double elanVise (int piste) const noexcept { return elanVers[(size_t) piste]; }

    // Les derniers pas joues, pour l'affichage : ce que le Drum Sequencer envoie.
    static constexpr int maxPas = 32;
    std::array<std::array<std::atomic<float>, maxPas>, ddm::nbPistes> pasJoues {};
    std::atomic<int> nbPas { 16 }, pasCourant { -1 };
    std::atomic<bool> cosmogonyVivant { false }, sequenceurVivant { false }, basseBranchee { false };
    std::atomic<int> tonique { -1 };
    std::atomic<double> frequence { 48000.0 };

private:
    std::set<juce::String> snaresPerdues; // celles qui ne se refont pas
    struct Essai { std::shared_ptr<const juce::AudioBuffer<float>> son; double position = 0.0, pas = 1.0; };
    juce::SpinLock verrouEssai;
    Essai essai;
    std::vector<PatternGarde> gardes; // sous verrou ; le plus recent a la fin
    int tourDuBuild = 0;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void parameterValueChanged (int, float) override {} // peut venir du fil audio (automation) : ce n'est pas un geste
    void parameterGestureChanged (int, bool debut) override;
    ddm::Affichage vueMacros; // sous verrou
    bool affichageConnu = false;
    void pousser();       // verrou deja pris : envoie le kit a l'audio
    void publierKit();
    void poserParams (int piste, const ddm::Macros& m, float niveauDb, float delai, float reverb);
    void poserMacros (int piste, const ddm::Macros& m);
    void poser (const char* identifiant, float valeur);
    void lireParametres() noexcept;
    static double noiresDuDelai (int choix) noexcept;
    void lireBoson (double positionNoires, bool joue) noexcept;
    /** Cherche les elans a lancer dans ce bloc, d'apres les mesures deja jouees. */
    void prevoirElans (double ppq, double noiresParEch, double mesure, double barre, int n, bool joue, bool demarre) noexcept;
    void jouerNote (int note, float force, double position, bool joue) noexcept;
    void jouerPiste (int piste, float force, float tons, float duree, double position) noexcept;
    void afficherCoup (int piste, float force, double position) noexcept;

    // Kit
    juce::CriticalSection verrou; // interface, hote (etat) : jamais l'audio
    ddm::Modele kit;
    juce::SpinLock verrouAudio;   // protege aEnvoyer ; l'audio essaie, sinon garde l'ancien
    struct Envoi { ddm::Reglages r; ddm::Moteur::Samples s {}; uint32_t generation = 0; bool neuf = false; } aEnvoyer;
    uint32_t generation = 0;
    struct Retire { ddm::SamplePtr s; uint32_t generation; };
    std::vector<Retire> retires;                                       // samples enleves, liberes quand plus rien ne les lit
    std::array<ddm::SamplePtr, ddm::nbPistes> envoyes {};

    // Historique (fil des messages)
    std::vector<juce::String> passe, futur;
    juce::String present;
    std::atomic<bool> sale { false }, etatNeuf { true };
    std::vector<int> tenus;      // reglages que la main tient
    std::vector<bool> dansPhoto; // par numero de parametre : la photo du kit le garde
    std::atomic<int64_t> graineCommande { 0 };
    juce::String texteDuKit() const;
    /** Ce qui a bouge sans geste (automation, Cosmogony) entre dans l'etat present, sans creer un pas. */
    void rattraper();
    std::atomic<uint32_t> dernierGeste { 0 };
    bool reculer (std::vector<juce::String>& de, std::vector<juce::String>& vers);
    std::atomic<uint32_t> commandes { 0 }; // notes de commande recues, un bit chacune : 0 varier, 1 a 3 une partie, 4 annuler
    int battements = 0;

    // Parametres
    struct Liens
    {
        std::array<std::atomic<float>*, ddm::nbMacros> m {};
        std::atomic<float>*niveau = nullptr, *pan = nullptr, *delai = nullptr, *reverb = nullptr, *coupe = nullptr, *solo = nullptr;
    };
    std::array<Liens, ddm::nbPistes> liens {};
    std::atomic<float>*pFiltre, *pDisto, *pClipper, *pPunch, *pGrave, *pCourt, *pSale, *pLoin, *pLargeur, *pBasse, *pVolume, *pTaille, *pTon, *pTemps, *pRetour, *pEcart;

    // Audio
    std::array<std::atomic<uint32_t>, ddm::nbPistes> ecoutes {};
    static constexpr uint32_t drapeauElan = 1u << 20;
    std::array<ddm::Devin, ddm::nbPistes> devins {};
    ddm::Annonces annonces;                              // les coups de fond dits par le Drum Sequencer
    struct Guide { int confiance = 0; uint64_t vu = 0; }; // une piste suit les annonces tant que ses coups arrivent bien
    std::array<Guide, ddm::nbPistes> guides {};
    std::array<double, ddm::nbPistes> elanVers = [] { std::array<double, ddm::nbPistes> a; a.fill (-1.0e18); return a; }(); // date du coup que vise le dernier elan de la piste
    struct Depart { int piste, quand, duree; float force; uint32_t graine; };
    std::array<Depart, 64> departs {};
    int nbDeparts = 0;
    double ppqAttendu = 0.0;
    std::vector<float> basse;
    double tempo = 120.0;
    bool jouait = false;
    std::array<std::array<int64_t, maxPas>, ddm::nbPistes> datePas {};
    int64_t dernierPas = -1;

    // Boson
    droz::boson::Lien boson;
    droz::kit::Kits kits;
    std::unique_ptr<droz::boson::Mappeur> mappeur; // le looper de Cosmogony ; vide hors ligne
    uint64_t instance = 0;
    ddm::Miroir miroir;
    uint32_t tenueTabletteMs = 0; // fill ou roll tenu depuis la tablette (0 : rien)
    uint32_t revisionTablette = 0xffffffffu;
    uint32_t curseur = 0;
    double depuisPresence = 0.0;
    std::atomic<uint64_t> vuSequenceur { 0 };
    struct Modulation { float tons = 0.0f, decay = 0.5f; double position = -1.0e9; };
    std::array<Modulation, 128> modulations {};

    //==========================================================================
    // Le sequenceur et la page Live (Fusion.cpp)
    struct Pont; // dds::Integration
    std::unique_ptr<Pont> pont;
    const bool horsLigne;
    std::atomic<float>*pSeq = nullptr, *pSon = nullptr;
    void creerSequenceur();
    void detacherSequenceur();
    std::vector<ddm::Relais*> relais; // a l'hote, qui les detruit apres le sequenceur
    std::unique_ptr<ExportAudio> exportAudio;
    // Fil audio : le sequenceur qu'on eteint (ou le plugin contourne) s'arrete comme si l'hote s'arretait
    void arreterSequenceur (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);
    /** Laisse sortir les notes si `sort`, sinon les retire ; aucune note deja partie ne reste tenue. */
    void sortirNotes (juce::MidiBuffer& midi, bool sort);
    struct TeteArretee final : juce::AudioPlayHead
    {
        juce::Optional<PositionInfo> getPosition() const override { return PositionInfo {}; }
    } teteArretee;
    bool seqTournait = false;
    std::array<std::bitset<128>, 16> notesSorties {};
    void ecrireFusion (juce::XmlElement& etat);
    bool lireFusion (juce::XmlElement& etat); // retire ses elements ; faux : etat d'avant le sequenceur
    void poserPhoto (const juce::XmlElement& x); // les reglages d'une photo, sans le modele
    uint32_t revisionSeq = 0xffffffffu;
    std::array<bool, ddm::nbPistes> muetVu {}, soloVu {};
    bool muetConnu = false;
    bool raccourcisConnus = false;
    std::array<std::atomic<float>, (size_t) ddm::live::nbRaccourcis> liveVu {};
    std::array<float, (size_t) ddm::live::nbRaccourcis> reglageVu {};
    std::array<std::atomic<float>*, (size_t) ddm::live::nbRaccourcis> pRaccourci {}; // le reglage d'origine
    /** Avant la 0.9, ces cinq macros s'ajoutaient au reglage : leur dose passe dedans, une fois, a l'ouverture. */
    void convertirRaccourcis();

    // Fil audio
    struct NoteRecue { int quand; uint8_t o[3]; };
    std::array<NoteRecue, 2048> recues {};
    int nbRecues = 0;
    struct EvSeq
    {
        enum Type : uint8_t { coup, courbe } type = coup;
        int quand = 0, piste = 0, valeur = 0, parametre = 0, cc = 0; // courbe : piste = son numero
        uint32_t pistes = 0;
        float force = 0.0f, tons = 0.0f, duree = 1.0f;
        double noires = 0.0;
    };
    std::array<EvSeq, 1024> evsSeq {};
    int nbEvsSeq = 0;
    /** Une piste annoncee par le sequenceur d'ici : 128 + son numero, a la place d'une note. */
    int pisteAnnoncee (int note, float& t) const noexcept { return note >= 128 ? note - 128 : moteur.pisteDeNote (note, t); }

    struct CourbeSon { int parametre = 0, cc = 0; uint32_t pistes = 0; float valeur = 0.0f; double date = -1.0e18; };
    std::array<CourbeSon, 16> courbesSon {};
    double ppqBloc = 0.0;

    std::array<std::atomic<float>*, (size_t) ddm::live::nbLive> pLive {};
    std::atomic<float>*pDropMacro = nullptr, *pDropDose = nullptr, *pDropIntensite = nullptr, *pFillMacro = nullptr, *pFillDose = nullptr;
    ddm::live::Effets effets;
    std::array<std::atomic<float>, ddm::live::nbJeu> decalagesJeu {};
    std::array<float, ddm::nbPistes> tonsLive {}, vivantLive {};
    float niveauDrop = 0.0f, niveauFill = 0.0f, doseDuFill = 1.0f;
    bool dansUnFill = false;
    void calculerLive (double ppq, int n, bool joue) noexcept;
    ddm::live::Montre vueLive; // sous verrou

    // Memoires : le pattern est chez le sequenceur, le kit ici (sa photo, meme rang)
    std::map<int, juce::String> memoiresSons; // sous verrou
    std::map<int, MacrosLive> memoiresMacros; // sous verrou
    juce::String kitPropose;                  // le kit qui arrive avec la prochaine idee (fil des messages)
    juce::String kitTransforme (Geste g, juce::int64 graine) const;
    juce::String texteDe (const ddm::Modele& m, const std::array<ddm::Macros, ddm::nbPistes>& macros) const;
    bool tirer (const std::vector<int>& pistes, juce::int64 graine, ddm::Modele& k, std::array<ddm::Macros, ddm::nbPistes>& mac, std::vector<int>& changees) const;
    uint32_t masqueDuBuild() const;
    void accorderRolls();
    /** Les pistes (bits) de chaque famille d'elements, dans le kit et le pattern du moment. */
    struct Elements { uint32_t kick, snare, hat, hats, percs, clave, tout; };
    Elements elements() const;
    static void poserKit (ddm::Modele& m, const ddm::usine::Kit& k, const ddm::KitPret& pret);
    struct Prets
    {
        int memoire = -1;
        Envoi kit;
        std::array<ddm::Macros, ddm::nbPistes> macros {};
        std::array<float, ddm::nbPistes> niveau {}, pan {}, delai {}, reverb {};
        float taille = 0.5f, ton = 0.2f;
        int memoireLive = -1; // les macros de la page Live, avec ou sans kit
        MacrosLive macrosLive {};
    };
    Prets prets;                              // sous verrouAudio
    std::unique_ptr<Prets> pretsAudio;        // fil audio
    uint32_t versionPrets = 0, versionPretsVue = 0; // sous verrouAudio
    // A la bascule, l'audio joue les reglages de pretsAudio et les muets de la memoire, jusqu'a ce que l'interface ait
    // pose ceux de cette bascule-la (son numero).
    bool sonsForces = false, muetsForces = false, macrosForcees = false;
    MacrosLive macrosMemoire {};
    std::atomic<uint32_t> numeroBascule { 0 }, sonsPoses { 0 }, muetsPoses { 0 };
    uint32_t basculeForcee = 0;
    std::atomic<uint64_t> muetsAttendus { 0 }; // un bit par piste : muets, puis solos a partir du 32e
    uint64_t muetsMemoire = 0;
    int basculeA = -1, basculeVers = -1;
    std::unique_ptr<ddm::Modele> modelePret;
    std::unique_ptr<juce::XmlElement> photoPrete;
    int memoirePreparee = -1, macrosPreparees = -1;
    MacrosLive macrosPretes {};
    void lacherPret();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
