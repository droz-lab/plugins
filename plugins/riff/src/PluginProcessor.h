#pragma once

#include "Reglages.h"
#include "Textes.h"
#include "moteur/Algos.h"
#include "moteur/Effets.h"
#include "moteur/Synthe.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/boson.h>
#include <droz/dsp.h>
#include <droz/mappeur.h>

#include <atomic>
#include <limits>

/** Deux sequences, deux sons, une evolution. Le motif vit dans `Partage`, sous un SpinLock : l'interface le change sous le
    verrou, le fil audio n'essaie que le verrou et joue sa propre copie. */
class PluginProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    void updateTrackProperties (const TrackProperties&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0 + 2.0 * valeur (riff::fDuree); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> editorWidth { 1120 }, editorHeight { 760 };

    //==================================================================================================================
    // Le motif. Tout ce qui suit : fil de l'interface.
    static constexpr int nbMemoires = 16, maxTrajet = 12;
    using Valeurs = std::array<float, riff::nbPar>;

    struct Etape
    {
        riff::Compte quoi;
        riff::Riff riff;
    };
    struct Memoire
    {
        bool pleine = false;
        int couleur = 0;
        riff::Riff riff;
        Valeurs valeurs {};
    };
    struct Vue // ce que l'interface dessine
    {
        riff::Riff riff;
        riff::Liste<Etape, maxTrajet> trajet;
        int ici = 0;
        uint32_t version = 0;
    };
    /** Copie le motif et son trajet si quelque chose a change depuis `v.version`. */
    bool lireVue (Vue& v) const;
    riff::Riff motif() const;

    void varierMotif (riff::Famille f);
    void varierMotif() { varierMotif (motif().fam); }
    void varierSon (int seq);
    void choisirSon (int seq, int rang);
    void choisirIdee (int rang);
    void unPas();
    void developper();
    void contraster();
    void depouiller();
    void seulNoyau();
    void ornements();
    void noyauNeuf();
    void seconde();
    void revenir();
    void allerA (int etape);
    /** Entendre la version d'avant, puis de nouveau celle d'apres. */
    void avantApres();
    bool ecouteAvant() const noexcept { return avant.load(); }
    void longueur (int seq, int len);
    /** Edition a la main : f change le motif, puis l'etape « Ecrit a la main » se met a jour. debut : premier geste (annulable). */
    void editer (const std::function<void (riff::Riff&)>& f, bool debut);

    void annuler();
    void retablir();
    bool peutAnnuler() const noexcept { return ! passe.empty(); }
    bool peutRetablir() const noexcept { return ! futur.empty(); }

    void rangerMemoire (int i);
    void rappelerMemoire (int i);
    void viderMemoire (int i);
    void nommerMemoire (int i, const juce::String& n);
    void colorerMemoire (int i, int c);
    bool memoirePleine (int i) const;
    juce::String nomMemoire (int i) const { return noms[(size_t) i]; }
    int couleurMemoire (int i) const;
    /** La phase a montrer : un drop demande a l'arret attend deja. */
    int phaseDropVue() const noexcept { return demandeDrop.load() == 1 ? 4 : phaseDrop.load(); }
    int memoireActive() const noexcept { return active.load(); }
    int memoireAttendue() const noexcept { return demandeMemoire.load(); }

    void drop();
    void annulerDrop();
    /** Une note de la carte commune (droz/gestes.h), venue du canal 16 ou de la tablette. */
    void commande (int note);

    float valeur (int i) const noexcept { return bruts[(size_t) i]->load(); }
    void poser (int i, float v);
    juce::RangedAudioParameter& parametre (int i) const { return *params[(size_t) i]; }

    // Ce qui joue, pour l'interface
    std::atomic<double> positionVue { 0 };      // en doubles croches depuis l'origine du riff
    std::atomic<bool> joueVu { false }, relie { false }, ecoute { false }; // ecoute : lecture sans l'hote
    std::atomic<int> toniqueVue { 9 }, modeVu { 1 }, decalageVu { 0 }, phaseDrop { 0 };
    std::atomic<float> avancementDrop { 0 };
    std::array<std::atomic<int>, 2> pasVu { -1, -1 };
    std::array<std::atomic<float>, 2> reductionVue { 1.0f, 1.0f };
    std::array<std::atomic<bool>, 2> calcule { false, false };
    std::atomic<float> ecraseVu { 1 };

    /** Hauteur entendue pour une note du motif, avec la tonalite, le mode et l'octave de la sequence. */
    int hauteurEntendue (int m, int seq) const noexcept;
    static int transposer (int m, int tonique, int mode) noexcept;

    /** Pour les tests : le travail de la minuterie, tout de suite. */
    void traiterMaintenant() { timerCallback(); }

private:
    struct Partage
    {
        riff::Riff riff, depart;
        riff::Liste<Etape, maxTrajet> trajet;
        int ici = 0;
        uint32_t version = 1, graine = 7;
        std::array<Memoire, nbMemoires> memoires;
    };
    struct Instant
    {
        riff::Riff riff, depart;
        Valeurs valeurs;
    };

    void ajouterEtape (Partage&, const riff::Compte&) noexcept;
    void appliquer (const std::function<riff::Compte (riff::Riff&)>& f, bool nouveauDepart = false);
    void retenir();
    Instant instant() const;
    void restaurer (const Instant&);
    riff::Consigne consigne() const noexcept;
    static uint32_t graineNeuve();
    void timerCallback() override;

    // fil audio
    void lireValeurs() noexcept;
    void suivreCosmogony (double ppq) noexcept;
    void suivreClavier() noexcept;
    void lireMidi (const juce::MidiMessageMetadata&) noexcept;
    void jouerPas (long long k, double secondesParPas) noexcept;
    void arrivee() noexcept;
    void oublierDrop() noexcept;
    void changerMotif (long long k) noexcept;
    void quitterAvant (Partage&) noexcept;
    void poserSon (int seq, int rang);
    void rappeler (int i) noexcept;

    std::vector<juce::RangedAudioParameter*> params;
    std::array<std::atomic<float>*, riff::nbPar> bruts {};

    mutable juce::SpinLock verrou;
    std::unique_ptr<Partage> partage = std::make_unique<Partage>();
    std::vector<Instant> passe, futur;
    std::array<juce::String, nbMemoires> noms;
    std::atomic<bool> avant { false };

    // copie du fil audio
    riff::Riff joue;
    uint32_t versionJouee = 0;
    Valeurs v {};       // valeurs du bloc
    Valeurs forcees {}; // d'une memoire tout juste rappelee, jusqu'a ce que l'interface ait pose les parametres
    std::atomic<bool> force { false };
    std::atomic<int> tombee { -1 }, demandeMemoire { -1 }, active { -1 }, demandeGarde { -1 };
    std::atomic<int> demandeDrop { 0 }; // 1 : lancer, 2 : annuler
    std::array<std::atomic<int>, 8> gestes;
    std::atomic<uint32_t> ecritGeste { 0 };
    uint32_t luGeste = 0;

    std::array<riff::Voix, 2> voix;
    riff::Effets effets;
    double sr = 48000;
    static constexpr int tranche = 256;
    std::array<float, tranche> tL {}, tR {};
    droz::Smoother volume;

    long long prochain = 0, origine = 0;
    double attendu = -1.0e9, ppqInterne = 0;
    bool jouait = false;
    bool premiere = true, evolutionDue = false; // premiere mesure depuis un depart ; une etape attend le verrou
    int depuis = 0, arriveeDue = 0;             // mesures jouees depuis la derniere etape ; 1 developper, 2 revenir
    struct Precedente { bool lie = false; long long fin = -1; };
    std::array<Precedente, 2> prec;
    std::array<bool, 128> tenues {};
    int transpoClavier = 0;
    int dernierClavier = 0;

    static constexpr long long aucunDrop = std::numeric_limits<long long>::min() / 4;
    long long dropDebut = aucunDrop, dropFin = aucunDrop;
    bool dropArme = false, dropLocal = false, respiration = false;

    droz::boson::Lien boson;
    droz::boson::Etat etat;
    uint32_t curseur = 0;
    bool vivant = false;
    uint64_t instance = 1;
    int compteurPresence = 0;
    std::atomic<uint32_t> dernierBloc { 0 };

    std::shared_ptr<std::atomic<bool>> vie = std::make_shared<std::atomic<bool>> (true);
    droz::boson::Mappeur mappeur { *this, droz::boson::Source::inconnue, "Riff" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
