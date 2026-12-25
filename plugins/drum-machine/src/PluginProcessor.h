#pragma once

#include "Affichage.h"
#include "Chargeur.h"
#include "Fil.h"
#include "Modele.h"
#include "moteur/Annonces.h"
#include "moteur/Moteur.h"

#include <droz/bibliotheque.h>
#include <droz/boson.h>
#include <droz/dsp.h>
#include <droz/gestes.h>
#include <droz/mappeur.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include <atomic>
#include <functional>

class PluginProcessor final : public juce::AudioProcessor, private juce::Timer, private juce::AudioProcessorParameter::Listener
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
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> editorWidth { 1100 }, editorHeight { 800 };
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
    bool chargerSample (int piste, const juce::File& f);
    /** Un sample de la bibliotheque prend la piste, seul. Faux : le fichier a disparu ou ne se lit plus. */
    bool chargerEchantillon (int piste, const ddm::Echantillon& s) { return chargerEchantillon (piste, ddm::preparerSample (ddm::Chargeur::choix (s))); }
    /** Le meme, deja lu et pese (ddm::Chargeur) : immediat. */
    bool chargerEchantillon (int piste, const ddm::SamplePret& s);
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
    void lireBoson (double positionNoires, bool joue) noexcept;
    /** Cherche les elans a lancer dans ce bloc, d'apres les mesures deja jouees. */
    void prevoirElans (double ppq, double noiresParEch, double mesure, double barre, int n, bool joue, bool demarre) noexcept;
    void jouerNote (int note, float force, double position, bool joue) noexcept;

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
    droz::boson::Mappeur mappeur { *this, droz::boson::Source::drumMachine, "Drum Machine" }; // le looper de Cosmogony
    uint64_t instance = 0;
    uint32_t revisionTablette = 0xffffffffu;
    uint32_t curseur = 0;
    double depuisPresence = 0.0;
    std::atomic<uint64_t> vuSequenceur { 0 };
    struct Modulation { float tons = 0.0f, decay = 0.5f; double position = -1.0e9; };
    std::array<Modulation, 128> modulations {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
