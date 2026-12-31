// Droz Snare : le modele que l'interface (VueSnare) manipule. Il ne connait pas le processeur : il parle a
// l'hote par l'interface `Hote` (publier un modele, ecouter, auditionner). Un futur sequenceur peut fournir
// son propre Hote et afficher la meme VueSnare. Fil de l'interface, sauf versArbre() (tout fil, sous verrou).
#pragma once

#include "modele/Apercu.h"
#include "modele/Bibliotheque.h"
#include "plugin/Parametres.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>

namespace snare
{
/** Ce que le modele demande a celui qui joue le son (le plugin, ou plus tard le sequenceur). */
class Hote
{
public:
    virtual ~Hote() = default;
    /** Nouveau modele pour le fil audio (copie de taille fixe, prise sans attendre). */
    virtual void publier (const Modele& m) = 0;
    virtual double frequence() const = 0;
    /** Plus vieille generation de modele encore jouee (les samples plus vieux peuvent etre liberes). */
    virtual std::uint64_t generationVue() const = 0;
    /** Joue un coup (bouton Ecoute, ecoute auto apres un geste). */
    virtual void ecouter() = 0;
    /** Joue un sample brut (clic dans la Bibliotheque). nullptr : arrete. */
    virtual void auditionner (EchPtr e) = 0;
    /** Joue un son deja rendu sans passer par la chaine FX (ecoute d'un layer seul). nullptr : arrete. */
    virtual void auditionnerSansFx (EchPtr e) = 0;
    /** Position du dernier coup en secondes, -1 si rien ne joue (tete de lecture orange). */
    virtual double positionCoup() const = 0;
    virtual float reductionLimiteur() const = 0;
    /** Mesures de la chaine FX pour ses ecrans (nul : pas de mesure). */
    virtual fx::Mesures* mesuresFx() { return nullptr; }
};

struct LayerUi
{
    EchPtr ech;
    juce::String source;      // cle de la Bibliotheque (fleches precedent / suivant)
    int defil = 0;
    float duree = 0.0f, alignMs = 0.0f;
    bool alignInverse = false;
    Enveloppe env[3];
    int verrou = -1;
};

inline constexpr float dureeBruitMs = 300.0f; // un bruit charge : 300 ms...
inline constexpr float fonduBruitMs = 250.0f; // ... dont 250 ms de fondu de sortie, courbe vers le bas (tight)

struct InfoPreset
{
    juce::String nom, categorie;
    int usine = -1;     // indice du preset d'usine, -1 = fichier
    juce::File fichier;
};

struct EtatUi
{
    LayerUi l[nbLayers];
    bool verrouLayer[nbLayers] {};
    bool verrouPartie[3] {};      // Attaque, Corps, Queue
    int referenceAlign = -1;      // -1 : le plus fort dans le grave
    bool hasardReglages = false;  // false : samples seulement
    float doseHasard = 0.3f;
    bool ecouteAuto = true;
    fx::Ordre ordreFx = fx::ordreDefaut; // ordre des modules de l'onglet FX
    Enveloppe envMaster = enveloppePlate (1.0f); // Master env : volume du coup entier, a plat au depart
};

class ModeleSnare : public juce::ChangeBroadcaster,
                    private juce::Timer,
                    private juce::AudioProcessorValueTreeState::Listener
{
public:
    ModeleSnare (juce::AudioProcessorValueTreeState& apvts, Hote& hote);
    ~ModeleSnare() override;

    juce::AudioProcessorValueTreeState& apvts;

    //==========================================================================
    // Lecture
    const EtatUi& etat() const { return e; }
    Params lireParams() const;
    ReglagesMaster lireMaster() const;
    Modele construire() const;            // modele pour le moteur (pointeurs vers les samples retenus)
    float param (const juce::String& id) const;
    void setParam (const juce::String& id, float valeurReelle);
    Hote& hote() { return h; }
    /** Ordre des modules FX publie au fil audio (lu sans verrou). */
    fx::Ordre ordreFx() const noexcept { return ordrePublie.load (std::memory_order_relaxed); }
    void setOrdreFx (fx::Ordre o);

    //==========================================================================
    // Edition. Chaque changement est publie au fil audio et a l'ecran. Un geste de souris = une etape d'annulation.
    void modifier (const std::function<void (EtatUi&)>& f, bool valider = false);
    /** L'utilisateur touche l'interface (clic, touche) : les changements de parametres qui suivent comptent pour l'annulation. */
    void toucher();
    void valider();   // ferme l'etape d'annulation en cours

    bool chargerFichier (int layer, const juce::File& f);
    /** Ecoute du layer seul, avec ses reglages, sans les FX (meme coupe ou eteint). Rendu ici, joue par l'hote. */
    double ecouterLayer (int layer); // duree de l'ecoute en s, 0 : rien a entendre
    /** Le layer rendu seul (stereo, fin silencieuse retiree). nullptr : rien a entendre. Pour l'ecoute et les tests. */
    EchPtr rendreLayerSeul (int layer) const;
    bool chargerEntree (int layer, const Entree& en);
    void chargerEch (int layer, EchPtr ech, const juce::String& source);
    /** Premier layer sample vide, -1 si tous sont pris. */
    int premierLayerVide() const;
    void viderLayer (int layer);
    /** Tous les reglages du layer reviennent a leur valeur de depart (le son et le role restent). Un seul Annuler. */
    void reglagesParDefaut (int layer, bool viderAussi = false);
    void echanger (int a, int b);
    void dupliquer (int depuis, int vers);
    void sampleVoisin (int layer, int sens);
    void setRole (int layer, Role r);

    //==========================================================================
    void annuler();
    void retablir();
    bool peutAnnuler() const { return ! pileAnnuler.empty() || sale; }
    bool peutRetablir() const { return ! pileRetablir.empty(); }
    void basculerAB();
    int abActif() const { return ab; }

    // Hasard : un de par layer, par partie (Attaque, Corps, Queue) et global
    void tirerLayer (int layer);
    void tirerPartie (Role r);
    /** Parts vient d'etre allume : si aucun layer n'a encore de role, S1, S2, S3 deviennent Attaque, Corps,
        Queue (un layer vide est tire au hasard dans la Bibliotheque). Sinon, rien ne change. */
    void preparerParts();
    void tirerTout();

    // Phase
    void aligner (int layer = -1);

    // Export : le coup fini, master et queue compris, sans silence au debut, a la frequence du projet
    juce::AudioBuffer<float> rendreExport() const;
    /** WAV 24 bits, nouveau fichier a chaque fois dans Documents/Droz/Snare/Exports (jamais reecrit : un clip deja
        pose dans l'hote garde son son). Fichier vide en cas d'echec, la raison est dans `raison`. */
    juce::File ecrireExport (juce::String* raison = nullptr) const;
    bool ecrireExportDans (const juce::File& f, juce::String* raison = nullptr) const;
    static juce::File dossierExports();
    juce::String nomExport() const;

    //==========================================================================
    // Presets : un fichier .drozsnare contient ses samples
    static const juce::StringArray& categoriesPresets(); // Snare, Heavy snare, Clap, Rim, Mes presets
    std::vector<InfoPreset> listePresets() const;         // presets d'usine puis fichiers (avec leur categorie)
    void relirePresets() const { cachePresetsT = -1.0e9; } // le dossier a change : relu au prochain appel
    mutable std::vector<InfoPreset> cachePresets;          // lecture du disque gardee 3 s (l'ecran la demande souvent)
    mutable double cachePresetsT = -1.0e9;
    juce::StringArray nomsPresets() const;                // memes indices que listePresets()
    void chargerPreset (int index);
    int indexPreset() const;                              // preset en cours dans listePresets(), -1 si aucun
    void presetSuivant (int sens);
    /** categorie vide : le dossier du preset en cours (Enregistrer) ; "Mes presets" ou inconnue : Presets/. */
    bool sauverPreset (const juce::String& nom, const juce::String& categorie = {});
    bool renommerPreset (const juce::String& nouveau);
    bool supprimerPreset();
    juce::String nomPreset() const { return preset; }
    bool presetModifie() const { return modifiePreset; }
    bool presetFichier() const { return fichierPreset.existsAsFile(); }
    static int nbExemples();                  // presets d'usine
    void chargerExemple (int k);

    //==========================================================================
    // Etat (projet et presets)
    juce::ValueTree versArbre (bool avecAudio) const;
    bool depuisArbre (const juce::ValueTree& etatModele, juce::String& erreur);
    void etatInitial();

    // Apercu et messages
    std::shared_ptr<const ResultatApercu> apercu() const { return calcul.resultat(); }
    void demanderApercu();
    void setApercuActif (bool oui);
    juce::String message() const { return texte; }
    void dire (const juce::String& t);

    Bibliotheque bibliotheque;
    Decodeur decodeur;

private:
    struct Instantane
    {
        juce::ValueTree params;
        EtatUi etat;
    };
    Instantane capturer() const;
    void appliquer (const Instantane& i);
    void publier();
    void timerCallback() override;
    void parameterChanged (const juce::String&, float) override;
    juce::String nomLayer (int k) const;
    void tirer (int layer, juce::Random& r, const juce::Array<Entree>& choix);

    Hote& h;
    ParamsHote params;
    EtatUi e;
    mutable juce::CriticalSection verrou; // versArbre() peut venir d'un autre fil que l'interface
    std::vector<Instantane> pileAnnuler, pileRetablir;
    Instantane valide, abSlots[2];
    bool abRempli[2] {}, sale = false, ignorer = false, apercuActif = false;
    int ab = 0;
    double srPublie = 0.0;
    double dernierChangement = 0.0, derniereInteraction = -1.0e9;
    std::atomic<bool> paramsSales { false };
    std::atomic<fx::Ordre> ordrePublie { fx::ordreDefaut };
    std::uint64_t generation = 1;
    std::vector<std::pair<EchPtr, std::uint64_t>> enService; // samples publies et la derniere generation qui les a vus
    juce::String texte, preset { "Nouveau" };
    juce::File fichierPreset;
    bool modifiePreset = false;
    Apercu calcul;
};
} // namespace snare
