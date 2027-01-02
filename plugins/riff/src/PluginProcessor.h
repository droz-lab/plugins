#pragma once

#include "Ecriture.h"
#include "Reglages.h"
#include "Voisins.h"
#include "Textes.h"
#include "Usine.h"
#include "moteur/Algos.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/boson.h>
#include <droz/dsp.h>
#include <droz/mappeur.h>
#include <droz/pistes.h>

#include <atomic>
#include <functional>
#include <limits>

/** Deux sequences, deux sons, des courbes, une evolution. Le motif et les courbes vivent dans `Partage`, sous un SpinLock : l'interface le change sous le
    verrou, le fil audio n'essaie que le verrou et joue sa propre copie. */
class PluginProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    bool sortieActive (int son) const; // sa sortie separee est allumee dans l'hote
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    void updateTrackProperties (const TrackProperties&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override
    {
        // le plus long des deux : la reverb, ou les repetitions du Delay jusqu'a -60 dB (une minute au plus)
        const double temps = ccb::DelayProcessor::divisionMs (juce::roundToInt (valeur (riff::fDelayTemps)), bpmVu.load()) * 0.001;
        const double echos = valeur (riff::fDelay) > 0.5f ? temps * (1 + 6.9 / -std::log (juce::jlimit (0.01, 0.95, (double) valeur (riff::fFeedback)))) : 0;
        return 2.0 + juce::jmin (60.0, juce::jmax (2.0 * valeur (riff::fDuree), echos));
    }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> editorWidth { 1280 }, editorHeight { 820 };

    //==================================================================================================================
    // Le motif. Tout ce qui suit : fil de l'interface.
    static constexpr int nbMemoires = 16, maxTrajet = 12;
    using Valeurs = riff::Valeurs;

    struct Etape
    {
        riff::Compte quoi;
        riff::Riff riff;
        riff::Mouvements mouv;
    };
    struct Memoire
    {
        bool pleine = false;
        int couleur = 0;
        riff::Riff riff;
        riff::Mouvements mouv;
        Valeurs valeurs {};
    };
    struct Vue // ce que l'interface dessine
    {
        riff::Riff riff;
        riff::Mouvements mouv;
        riff::Liste<Etape, maxTrajet> trajet;
        int ici = 0;
        uint32_t version = 0;
    };
    /** Copie le motif et son trajet si quelque chose a change depuis `v.version`. */
    bool lireVue (Vue& v) const;
    riff::Riff motif() const;

    void varierMotif (riff::Famille f);
    void reecrirePremiere(); // un nouveau motif pour la sequence 1 seule
    /** La part d'un coeur que prend le plugin ; 0 quand l'hote ne l'appelle plus. */
    float chargeActuelle() const noexcept { return juce::Time::getMillisecondCounter() - dernierBloc.load() < 500 ? charge.load() : 0.0f; }
    std::atomic<float> charge { 0 };
    void varierMotif() { varierMotif (motif().fam); }

    // Les sons et les effets, bloc par bloc : 0 a 5 pour un son, 6 a 11 pour les effets
    enum Bloc { bSource = 0, bFiltre, bEq1, bSat, bEq2, bComp, bConv, bStereo, bLofi, bDelay, bReverb, bLimiter, bEnv, nbBlocs };
    static constexpr bool estSon (int bloc) noexcept { return bloc < bConv || bloc == bEnv; }
    static constexpr int placeCadenas (int seq, int bloc) noexcept { return bloc == bEnv ? 18 + seq : estSon (bloc) ? bloc + 6 * seq : bloc + 6; }
    void varierBloc (int seq, int bloc);          // un tirage neuf
    void varierSon (int seq, bool unPeu = false); // les blocs sans cadenas
    /** Les reglages continus, sans changer de source, de filtre ni d'instrument. bloc -1 : tous ceux sans cadenas. */
    void varierReglages (int seq, int bloc = -1);
    void varierEffets();
    bool cadenas (int seq, int bloc) const noexcept { return (verrous.load() >> placeCadenas (seq, bloc) & 1) != 0; }
    void cadenasser (int seq, int bloc, bool oui) noexcept;
    void choisirSon (int seq, int rang);
    void choisirEffets (int rang);
    void choisirPreset (int rang);
    void copierSon (int de, int vers);
    void echangerSons();
    // En texte, pour la bibliotheque
    juce::String texteSon (int seq) const;
    juce::String texteEffets() const;
    juce::String texteComplet() const;
    void poserTexteSon (int seq, const juce::String& t, const juce::String& nom);
    void poserTexteEffets (const juce::String& t, const juce::String& nom);
    void poserTexteMotif (const juce::String& t);
    bool poserTexteComplet (const juce::String& t, const juce::String& nom);
    struct Noms
    {
        juce::String preset, effets;
        std::array<juce::String, 2> son;
    };
    Noms affiches; // ce qui est charge, pour les menus

    void unPas();
    void developper();
    void contraster();
    void depouiller();
    void seulNoyau();
    void ornements();
    void noyauNeuf();
    void seconde();
    void allumer (int seq, bool oui);
    void revenir();
    void allerA (int etape);
    /** Entendre la version d'avant, puis de nouveau celle d'apres. */
    void avantApres();
    bool ecouteAvant() const noexcept { return avant.load(); }
    void longueur (int seq, int len);
    /** Edition a la main : f change le motif, puis l'etape « Ecrit a la main » se met a jour. debut : premier geste (annulable). */
    void editer (const std::function<void (riff::Riff&)>& f, bool debut);

    // Les courbes
    riff::Mouvements mouvements() const;
    /** f change les courbes. debut : premier geste (annulable). */
    void editerCourbes (const std::function<void (riff::Mouvements&)>& f, bool debut);
    /** Relie un reglage a une courbe (-1 : une nouvelle), autour de sa valeur. Renvoie la courbe, -1 si plus de place. */
    int relier (int param, int courbe);
    void delier (int param);
    /** Une courbe qui ne pilote encore rien. -1 si plus de place. */
    int nouvelleCourbe();
    /** Une courbe qui va avec le son et le motif. `courbe` : sa place, -1 si rien a faire. Renvoie ce qu'elle fait, en clair. */
    juce::String genererCourbe (int& courbe);
    /** Ou est le potard d'une cible (un parametre, ou le reglage d'une courbe), de 0 a 1. */
    float partCible (int cible) const;

    void annuler();
    void retablir();
    /** A appeler avant un geste de souris sur un reglage : il devient annulable. */
    /** Avant qu'on touche un reglage ; ceux qu'Annuler ne rend pas ne comptent pas. */
    void retenirGeste (int param = -1)
    {
        if (param < 0 || riff::table()[(size_t) param].memoire())
            retenir();
    }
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
    riff::Riff riffMemoire (int i) const;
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

    /** Les notes recues au clavier s'ecrivent dans le noyau. */
    std::atomic<bool> ecritClavier { false };

    // Ce qui joue, pour l'interface
    std::atomic<double> positionVue { 0 };      // en doubles croches depuis l'origine du riff
    std::atomic<bool> joueVu { false }, relie { false }, ecoute { false }; // ecoute : lecture sans l'hote
    std::atomic<int> toniqueVue { 9 }, modeVu { 1 }, decalageVu { 0 }, phaseDrop { 0 };
    std::atomic<float> avancementDrop { 0 };
    std::array<std::atomic<int>, 2> pasVu { -1, -1 };
    std::array<std::atomic<float>, 2> reductionVue { 1.0f, 1.0f };
    std::array<std::atomic<bool>, 2> calcule { false, false };
    std::atomic<float> ecraseVu { 1 };
    std::array<std::atomic<float>, riff::nbCourbes> tetes {}; // ou en est chaque courbe, de 0 a 1
    std::array<std::atomic<float>, riff::nbPar> entendu {}; // les reglages avec courbes, macros et gestes
    std::atomic<int> mesuresAvantEtape { -1 };
    void ecouterChaine (int seq, std::array<float, riff::Chaine::tailleEcoute>& s) const noexcept { chaines[(size_t) seq].ecouter (s); }
    int latenceChaine() const noexcept { return chaines[0].latence(); }

    // « Joue avec » : chaque sequence, avec une partie de la batterie ou la piste d'un autre synthe Droz
    struct Voisin { uint64_t instance = 0; droz::boson::Source source {}; juce::String nom; };
    /** Les autres synthes Droz qui jouent en ce moment, avec le nom de leur piste. Fil de l'interface. */
    std::vector<Voisin> synthes() const;
    /** La Drum Machine est la ? */
    bool batterieLa() const;
    juce::String nomAvec (int seq) const;
    /** La piste de l'hote ou nous sommes, pour les menus des autres. */
    void nommerPiste (const juce::String&);
    void jouerAvec (int seq, riff::Avec avec, const juce::String& piste = {}, uint64_t qui = 0);
    std::array<std::atomic<uint32_t>, 2> masqueVu {}; // les coups de l'autre a la mesure d'avant, un bit par pas

    /** Hauteur entendue pour une note du motif, avec la tonalite, le mode et l'octave de la sequence. */
    int hauteurEntendue (int m, int seq) const noexcept;
    static int transposer (int m, int tonique, int mode) noexcept;

    /** Pour les tests : le travail de la minuterie, tout de suite. */
    void traiterMaintenant() { timerCallback(); }

private:
    struct Partage
    {
        riff::Riff riff, depart;
        riff::Mouvements mouv, mouvDepart;
        riff::Liste<Etape, maxTrajet> trajet;
        int ici = 0;
        uint32_t version = 1, graine = 7;
        std::array<Memoire, nbMemoires> memoires;
    };
    struct Instant
    {
        riff::Riff riff, depart;
        riff::Mouvements mouv, mouvDepart;
        Valeurs valeurs;
        Noms noms;
    };

    void ajouterEtape (Partage&, const riff::Compte&) noexcept;
    void appliquer (const std::function<riff::Compte (riff::Riff&)>& f, bool nouveauDepart = false);
    void retenir();
    Instant instant() const;
    void restaurer (const Instant&);
    riff::Consigne consigne() const noexcept;
    riff::Compte composerSeconde (riff::Riff&) const;
    static uint32_t graineNeuve();
    void timerCallback() override;
    void suivreVoisins();
    void envoyerLien (int seq, int avec, int relation, bool lAutreSAdapte);
    void poserTombee();
    void nommerRappel (int);
    static bool pareils (const Instant&, const Instant&);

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
    void calculer (double position) noexcept;
    void finirNotes (int seq, double noires) noexcept;
    void jouerNotes (int seq, const int* m, int nb, float force, bool glisse, float duree, bool lie) noexcept;
    bool faireEvoluerCourbes (Partage&, uint32_t graine) noexcept;
    riff::algos::Permis permis() const noexcept;
    static bool rappele (riff::Groupe g, const Valeurs& v) noexcept;
    /** Pose ces reglages d'un coup : le son ne passe pas par les etats du milieu. Fil de l'interface. */
    void poserTout (const Valeurs& x);
    Valeurs valeurs() const noexcept;
    void retouche (int seq, int bloc);
    void tirer (Valeurs& x, int seq, int bloc, bool unPeu);
    void poserRiff (const riff::Riff& r, const riff::Mouvements* m);
    void rappeler (int i) noexcept;

    std::vector<juce::RangedAudioParameter*> params;
    std::array<std::atomic<float>*, riff::nbPar> bruts {};

    mutable juce::SpinLock verrou;
    std::unique_ptr<Partage> partage = std::make_unique<Partage>();
    std::vector<Instant> passe, futur;
    std::array<juce::String, nbMemoires> noms;
    std::array<Noms, nbMemoires> nomsDe; // les presets charges quand chaque memoire a ete rangee
    std::atomic<bool> avant { false };

    // copie du fil audio
    riff::Riff joue;
    riff::Mouvements courbes;
    riff::JeuCourbes jeu;
    uint32_t versionJouee = 0;
    Valeurs v {};       // valeurs du bloc, telles que les potards les donnent
    Valeurs e {};       // avec les courbes, les macros et les gestes
    Valeurs forcees {}; // d'une memoire tout juste rappelee, jusqu'a ce que l'interface ait pose les parametres
    std::atomic<double> bpmVu { 120 };
    std::atomic<bool> gestesAOter { false };
    std::atomic<bool> force { false };
    std::atomic<uint32_t> verrous { 0 };
    std::atomic<int> tombee { -1 }, demandeMemoire { -1 }, active { -1 }, demandeGarde { -1 };
    std::atomic<int> demandeDrop { 0 }; // 1 : lancer, 2 : annuler
    std::array<std::atomic<int>, 8> gestes;
    std::atomic<uint32_t> ecritGeste { 0 };
    uint32_t luGeste = 0;
    std::array<std::atomic<int>, 32> recues; // note | pas << 8, pour l'ecriture au clavier
    std::atomic<uint32_t> ecritRecue { 0 };
    uint32_t luRecue = 0, derniereNote = 0;
    int curseurClavier = -2;
    void ecrireNote (int pas, int note);

    std::array<riff::Voix, 2> voix;
    std::array<riff::Chaine, 2> chaines;
    std::array<int, 2> calme {}; // echantillons de silence a la sortie d'une chaine : elle s'endort
    riff::Effets effets;
    double sr = 48000;
    static constexpr int tranche = 64;
    std::array<std::array<std::array<float, tranche>, 2>, 2> brut {};
    std::array<float, tranche> tL {}, tR {};
    droz::Smoother volume;

    long long prochain = 0, origine = 0;
    double attendu = -1.0e9, ppqInterne = 0;
    bool jouait = false;
    bool premiere = true, evolutionDue = false; // premiere mesure depuis un depart ; une etape attend le verrou
    int depuis = 0, arriveeDue = 0;             // mesures jouees depuis la derniere etape ; 1 developper, 2 revenir
    struct Precedente { bool lie = false; long long fin = -1; };
    struct Derniere { std::array<int, riff::maxVoix> m {}; int nb = 0; };
    std::array<Derniere, 2> derniere; // pour le Stutter
    double libre = 0, kick = -1;      // horloge des courbes a l'arret ; un kick a venir, en noires
    std::array<Precedente, 2> prec;
    std::array<bool, 128> tenues {};
    int transpoClavier = 0;
    int dernierClavier = 0;

    static constexpr long long aucunDrop = std::numeric_limits<long long>::min() / 4;
    long long dropDebut = aucunDrop, dropFin = aucunDrop;
    bool dropArme = false, dropLocal = false, respiration = false;

    droz::boson::Lien boson;
    droz::boson::Etat etat;
    droz::boson::Pistes pistes;
    riff::Voisins voisins;
    struct Lie // ce que l'autre sait de ce lien
    {
        int avec = 0, relation = 0, adapte = 0;
        juce::String piste; // le nom de la piste du synthe suivi : il survit au projet, pas l'instance
        uint32_t partenaire = 0;
        droz::boson::Partie part = droz::boson::Partie::tout; // sa sequence, quand c'est un autre Riff ; tout : pas encore dite
        uint8_t numero = 0;
        bool aEnvoyer = false;
    };
    std::array<Lie, 2> lies;
    std::array<juce::String, 2> pisteAvec;
    std::array<uint32_t, 2> voulu {}; // le synthe choisi dans le menu : deux pistes peuvent porter le meme nom
    int compteurVoisins = 0;
    struct Sonne { std::array<int, riff::maxVoix> m {}; int nb = 0; long long fin = 0; };
    std::array<Sonne, 2> sonne;  // les notes annoncees aux autres plugins, a relacher
    std::array<int, 2> reporte { -1, -1 }; // une note du noyau que l'autre a poussee d'un pas
    double noiresPas = 0;
    uint32_t curseur = 0;
    bool vivant = false;
    uint64_t instance = 1;
    int compteurPresence = 0;
    std::atomic<uint32_t> dernierBloc { 0 };
    int dernierTirage = -1; // ce que Generer a choisi la derniere fois : annuler puis recommencer donne autre chose

    std::shared_ptr<std::atomic<bool>> vie = std::make_shared<std::atomic<bool>> (true);
    droz::boson::Mappeur mappeur { *this, droz::boson::Source::riff, "Riff" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
