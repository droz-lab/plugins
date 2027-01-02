#pragma once
#include "Reperes.h"
#include <droz/kit.h>


#include "moteur/Cartes.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/boson2.h>
#include <droz/dsp.h>

#include "moteur/Generateur.h"
#include "moteur/Courbes.h"
#include "moteur/Drop.h"
#include "moteur/Interactions.h"

#include <droz/bibliotheque.h>
#include <droz/boson.h>
#include <droz/pistes.h>
#include <droz/clave.h>
#include <droz/scenes.h>
#include <droz/jeu.h>
#include <droz/mappeur.h>

#include <array>
#include <atomic>
#include <vector>

namespace dds
{
/** Parametres qui font le pattern (gardes par les memoires et l'annulation). L'ordre ne sert qu'en memoire vive. */
enum Valeur : int
{
    vStyle, vIntensite, vDensite, vComplexite, vSymetrie, vEnergie, vVariation, vSwing, vHumain, vForme, vGraine,
    vFills, vLongueurFill, vVar1, vFill1 = vVar1 + 4, vMuet1 = vFill1 + 4,
    vArc = vMuet1 + nbPistes, vArcForme, vArcProfondeur, // 0.4 : ajoutes a la fin (les memoires 0.2-0.3 se relisent)
    vDialogue, vTypeFill, vVarChangent,                    // 0.6
    vMesure,                                               // 0.7
    vGamme,                                                // 0.8
    vEvolution,                                            // 0.9
    nbValeurs,
    nbValeurs03 = vArc,     // nombre de valeurs avant la 0.4
    nbValeurs05 = vDialogue, // nombre de valeurs avant la 0.6
    nbValeurs06 = vMesure,   // nombre de valeurs avant la 0.7
    nbValeurs07 = vGamme,    // nombre de valeurs avant la 0.8
    nbValeurs08 = vEvolution // nombre de valeurs avant la 0.9
};

/** Mesures proposees : pas par mesure (4/4, 12/8, 6/8, 5/4, 7/8, 9/8, 5/8). Ternaire : un pas = un tiers de noire. */
inline constexpr int pasDesMesures[] = { 16, 12, 6, 20, 14, 18, 10 };
inline int pasDeMesure (float val) noexcept { return pasDesMesures[val < 0.0f ? 0 : (val > 6.0f ? 6 : static_cast<int> (val))]; }
inline double dureePas (int N) noexcept { return ternaire (N) ? 1.0 / 3.0 : 0.25; }

/** Un pattern complet : valeurs des parametres, mutations par piste, pas ecrits a la main et verrous. */
struct Instantane
{
    float val[nbValeurs] {};
    int32_t decalage[nbPistes] {};
    Editions ed {};
};

Reglages reglagesDe (const float* val, const int32_t* decalage, const Editions* ed = nullptr) noexcept;
/** Relit un instantane range par une version plus ancienne (taille differente) ; false si illisible. */
void preparerCourbes (Editions& ed, float style) noexcept;
bool lireInstantane (const void* data, size_t taille, Instantane& out) noexcept;
Calques calquesDe (const float* val) noexcept;
/** Ajoute aux calques ce qui est garde dans les editions (break verrouille, variations gardees). */
void calquesEditions (Calques& c, const Editions& ed) noexcept;
/** Groove importe : coefficient de velocite et decalage (en pas) de la double-croche s. */
double grooveVel (const Editions& ed, int s) noexcept;
double grooveDecal (const Editions& ed, int s) noexcept;
/** Lit un clip .mid et en tire un groove (grooveFrom du prototype). Message d'erreur en cas d'echec. */
juce::String importerGroove (const juce::MemoryBlock& mid, const juce::String& nom, Editions& ed);

/** 0.39 : le sequenceur dans un plugin qui a ses propres sons (Droz Drum Machine). Il lui parle directement, piste par
    piste, sans passer par des notes. nullptr (le Drum Sequencer seul) : rien ne change. */
struct Integration
{
    virtual ~Integration() = default;
    // Fil audio, dans processBlock, ranges par echantillon (sauf bascule et annonce, appeles avant)
    virtual void coup (int echantillon, int piste, int velocite, int demiTons, float decay, double noires) noexcept = 0; // decay 0..1, 0,5 = neutre
    virtual void annonce (int piste, int velocite, bool finDePhrase, float place, double noires) noexcept = 0;            // velocite 0 : ne viendra plus
    virtual void courbe (int echantillon, int numero, int parametre, int cc, uint32_t pistes, int valeur) noexcept = 0;
    virtual void bascule (int echantillon, int memoire) noexcept = 0; // la memoire rappelee commence ici
    /** Ce que les macros ajoutent a un reglage du jeu (Valeur, ou nbValeurs pour la Vie), en unites du parametre. */
    virtual float decalage (int valeur) const noexcept = 0;
    // Fil de l'interface
    /** Les noms des macros qui poussent quelque chose, separes par des virgules ; celles qui poussent le jeu seulement, ou toutes. */
    virtual juce::String macrosPoussees (bool jeuSeul = false) const = 0;
    /** « Build 2/5 : Kick + Snare », vide s'il est eteint. */
    virtual juce::String texteBuild() const = 0;
    virtual void memoireRangee (int i, bool avecSons) = 0;
    virtual void memoireVidee (int i) = 0;
    virtual void banqueRetiree (int banque, int nbBanques) = 0;
    /** Un rappel commence (avant que l'audio ne le voie). Faux : le pattern reste, seuls les sons changent. */
    virtual bool memoirePrete (int i) = 0;
    /** Puis les muets et les solos du pattern qui va jouer, un bit par piste : ils tombent avec lui. */
    virtual void muetsPrets (uint32_t muets, uint32_t solos) noexcept = 0;
    virtual void memoireAppliquee (int i) = 0;
    virtual juce::String nomPiste (int v) const = 0;
    virtual void choisirSon (int v, int son) = 0;
    virtual void choisirGroupe (int v, int groupe) = 0;
    virtual void changerGroupe (int g, const droz::kit::Groupe& groupe) = 0;
    virtual void ajouterPiste() = 0;
    virtual void retirerPiste (int v) = 0;
    /** Une piste recopiee sur une autre : son son suit. marque : l'etape d'annulation du sequenceur, pour defaire les deux. */
    virtual bool copiePossible (int de, int vers) const = 0;
    virtual void copier (int de, int vers, int marque) = 0;
    virtual void copieDefaite (int marque) = 0;
    virtual void copieRefaite (int marque) = 0;
    /** Une nouvelle action : ce qui etait defait ne se refera plus. */
    virtual void copiesOubliees() = 0;
};
} // namespace dds

/** Boite a rythme generative : invente un groove par style, le joue cale sur l'hote et l'envoie en MIDI
    (une note par piste, sur un canal). La sortie audio ne porte que le son d'ecoute (optionnel). */
class PluginProcessor final : public juce::AudioProcessor
{
public:
    /** Drum Machine : ou une macro de Live pousse ce reglage, de 0 a 1 ; -1 si rien ne le pousse. */
    float pousseVers (const juce::String& id) const;
    PluginProcessor();
    ~PluginProcessor() override
    {
        minuterieScenes.stopTimer();
        scenesBoson->quitter (instanceBoson);
        pistesBoson.quitter (instanceBoson);
        kitsBoson.quitter (instanceBoson);
        live2->quitter (instanceBoson);
        clavesBoson.quitter (instanceBoson);
    }
    /** Grille des scenes de Cosmogony : publie les memoires (banques A a P = Galaxies 1 a 16). Fil de l'interface. */
    void publierScenes();
    void commanderNote (int note) noexcept;
    uint64_t instancePresence() const noexcept { return instanceBoson; }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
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
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Fil de l'interface
    /** Reglages de generation tels qu'ils sont maintenant (parametres + mutations par piste). */
    dds::Reglages reglages() const;
    dds::Calques calques() const;
    /** Muter : dose 5 = nouvelle graine ; 1 a 4 = quelques pistes changent de cellules. Les pas ecrits a la main
        des pistes non verrouillees sont effaces (comme dans le prototype). */
    /** Regenerer. groupe -1 = tout ; 0 = kick+snare (pistes 1-4), 1 = hats (5-8), 2 = percus (9-12) : les autres pistes
        gardent exactement ce qu'elles jouent (0.13, Zomban). */
    void muter (int groupe = -1, uint32_t masque = 0);
    // 0.22 : par role (de, coupure, solo des tuiles)
    void muterRole (int role);
    /** Plusieurs roles d'un coup (bit role - 1) : une seule idee, un seul pas d'annulation. */
    void muterRoles (uint32_t roles);
    bool roleMuet (int role) const;
    bool roleSolo (int role) const;
    void basculerMuetRole (int role);
    void basculerSoloRole (int role);
    // 0.24 (Zomban) : bibliotheque visuelle a cote des des (piste, role, selection, tout). Une phrase = les pas A et B
    // de quelques pistes ; on la pose sur d'autres pistes comme des pas ecrits (une annulation, gardee dans « Avant »).
    struct PhraseKit
    {
        uint32_t pistes = 0; // bit v : la piste v est dans la phrase
        int pas = 16;
        uint8_t role[dds::maxPistes] {};
        dds::Pas a[dds::maxPistes][dds::maxPas] {}, b[dds::maxPistes][dds::maxPas] {};
    };
    /** Ce que jouent ces pistes maintenant (A et B, sans calques). */
    PhraseKit phraseActuelle (uint32_t pistes) const;
    /** La meme chose pour un pattern range (memoire, « Avant »). */
    PhraseKit phraseDe (const dds::Instantane& x) const;
    /** 28/12 : la phrase en petit, aux couleurs des groupes de sons d'ici. */
    droz::reperes::Miniature miniature (const PhraseKit& p) const;
    /** Une idee du generateur : style, graine et intensite donnes, sans mes pas ecrits. */
    PhraseKit phraseDroz (int style, uint32_t graine, int intensite) const;
    /** Pose la phrase sur les pistes cibles (non verrouillees) : meme piste si elle y est, sinon meme role, sinon dans l'ordre. */
    void appliquerPhrase (uint32_t cibles, const PhraseKit& p, bool annulable = true);
    /** Un pattern garde : le style et l'idee dont il vient (ses fills et variations), puis ses pas. Une seule annulation. */
    void poserPattern (int style, uint32_t graine, int intensite, const PhraseKit& p);
    /** Tout le groove : style + graine + intensite (le groove reste vivant, rien n'est ecrit a la main). */
    void choisirGroove (int style, uint32_t graine, int intensite);
    /** La graine de l'idee k de la bibliotheque, et le rang de celle qui joue (-1 : une autre). */
    static constexpr int nbIdeesDroz = 240;
    static uint32_t graineIdee (int k) noexcept { return static_cast<uint32_t> (1 + (k * 7919 + 101) % 9999); }
    /** Des pas ecrits a la main, ou des pistes retirees au de : ce n'est plus tout a fait l'idee de depart. */
    bool retouche() const;
    int ideeDroz() const;
    uint32_t pistesDuRole (int role) const;
    // 0.22 : « Avant », les 8 dernieres idees (fil de l'interface)
    int nbIdees() const noexcept { return (int) idees.size(); }
    const dds::Instantane& idee (int i) const { return *idees[(size_t) i]; }
    void rappelerIdee (int i);
    uint32_t versionIdees = 0;
    /** Charger un style : remet le swing du style et efface les pas ecrits des pistes non verrouillees. */
    void choisirStyle (int rang);
    bool enApplication = false;
    /** Style par groupe (G1) : g = 0 kick+snare, 1 hats, 2 percus ; k = -1 : le style principal. Efface les notes ecrites du groupe. */
    void reglerStyleGroupe (int g, int k);
    int styleGroupe (int g) const noexcept;

    /** Bibliotheque sur le poste (dossier Droz/Drum Sequencer) : mes styles (melanges) et mes patterns. */
    static juce::File dossierBibliotheque();
    //== Bibliotheque de presets commune (src/Presets.cpp, docs/BIBLIOTHEQUE.md) ===========================
    /** Le pattern complet (valeurs, pas ecrits, styles par groupe, courbes) en base64, sans les sons des pistes. */
    std::string presetPattern() const;
    /** Charge un pattern ; les sons des pistes (notes, sortie de la hauteur, solo) restent ceux de la piste. */
    bool chargerPresetPattern (const std::string& base64);
    /** Les sons des pistes : note MIDI, sortie de la hauteur (notes ou CC), CC et amplitude de hauteur. */
    std::string presetSons() const;
    bool chargerPresetSons (const std::string& texte);
    /** Les pas de la partie A, a plat (velocite, probabilite), par note MIDI : le rythme neutre lisible par tous. */
    droz::biblio::Rythme rythmeNeutre() const;
    /** Cadenas R M S : un chargement ou une memoire ne change pas les types verrouilles. Garde dans le projet. */
    droz::biblio::Cadenas cadenas;
    /** Le dernier preset charge par type (refs "@id") : une memoire rangee les cite, et les emporte dans le live. */
    std::array<std::string, droz::biblio::nombreTypes> refsCourantes;
    void noterRef (const droz::biblio::Preset& p);
    /** La memoire `cible` vue a travers les cadenas (ce qui est verrouille reste comme maintenant). */
    dds::Instantane aTraversCadenas (const dds::Instantane& cible) const;
    /** Nouveau pattern : grille vide (pistes non verrouillees, A et B), a dessiner. */
    void grilleVide();
    /** Completer (completeGrid du prototype) : lit la grille, prend le style le plus proche, garde les pistes dessinees,
        regenere les autres, B reprend les pistes de A, tire forme, variations et fills. Rend "Style (lu a 72 %)" ou "" si la grille est vide. */
    juce::String completer();
    bool piste_muette (int v) const;
    void basculerMuet (int v);
    // 0.16 (Zomban) : coupure et solo par groupe (0 kick + snare, 1 hats, 2 percus, 3 pistes ajoutees)
    static int debutGroupe (int g) noexcept { return g * 4; }
    int finGroupe (int g) const noexcept { return g < 3 ? g * 4 + 4 : nbPistesActives(); }
    bool groupeMuet (int g) const;
    bool groupeSolo (int g) const;
    void basculerMuetGroupe (int g);
    void basculerSoloGroupe (int g);
    // 0.16 : mesures du cycle qui jouent (petites croix), dosages des fills et des variations
    bool mesureCoupee (int k) const noexcept { return ((editionsUI.mesuresCoupees >> k) & 1) != 0; }
    void basculerMesure (int k);
    int doseFill (int t) const noexcept { return editionsUI.doseFill[t] == 0 ? 100 : editionsUI.doseFill[t] - 1; }
    int doseVar (int i) const noexcept { return editionsUI.doseVar[i] == 0 ? 100 : editionsUI.doseVar[i] - 1; }
    void doserFill (int t, int pourcent);
    void doserVar (int i, int pourcent);
    void dosagesParDefaut();
    // 0.16 : coller un bloc de pas (selection multipiste, Ctrl+V / Ctrl+D / Ctrl+X), une seule annulation
    struct CasePas
    {
        int v, s;
        dds::Pas x;
    };
    void ecrireCases (int partie, const std::vector<CasePas>& cases);
    // 0.16 : nom de la piste du DAW, pour « Qui ecoute » de Cosmogony (Boson)
    void updateTrackProperties (const TrackProperties& proprietes) override;
    void annoncerPiste();
    void creerMappeur();
    uint64_t instanceMappage = 0; // gardee pendant le sommeil
    void inscrireLive(); // 0.26 : liste des pistes de Cosmogony, chaque seconde
    // 0.17 (Zomban) : roles des pistes, clave, swing et placement par groupe (gardes par les memoires)
    int rolePiste (int v) const noexcept { return v >= 0 && v < dds::maxPistes ? editionsUI.role[v] : 0; }
    int roleEffectif (int v) const;
    // 0.28 (Zomban, 24/12) : pistes a sons et groupes variables, le modele commun avec la boite a rythme (droz/kit.h).
    // Le son et le groupe d'une piste se choisissent ; -1 = celui du style (son) ou celui du son (groupe).
    struct KitPerso
    {
        uint8_t version = 1;
        int8_t son[dds::maxPistes];
        int8_t groupe[dds::maxPistes];
        droz::kit::Groupe groupes[droz::kit::maxGroupes];
        KitPerso()
        {
            std::fill (std::begin (son), std::end (son), (int8_t) -1);
            std::fill (std::begin (groupe), std::end (groupe), (int8_t) -1);
            droz::kit::Kit k;
            droz::kit::groupesDeDepart (k);
            std::copy (k.groupes.begin(), k.groupes.end(), groupes);
        }
    };
    KitPerso kitPerso; // fil de l'interface
    // 0.29 (metiers) : copie des sons choisis pour le fil audio (le moteur ecrit la partie du metier de chaque son)
    std::array<std::atomic<int8_t>, dds::maxPistes> sonMoteur {};
    /** 0.29 : avec la carte "Droz Drum Machine", le DS prend le son et la note de chaque piste de la Drum Machine
        (sa derniere instance vivante), et autant de pistes qu'elle. Seulement quand son kit change. Fil de l'interface. */
    void suivreDrumMachine();
    void suivreKit (const droz::kit::Kit& k, bool annulable);
    /** 0.39 : branche le plugin qui porte les sons. Une fois, avant la lecture. */
    void integrer (dds::Integration* i);
    static constexpr float ornementsDeDepart = 33.0f; // dans la Drum Machine
    /** Combien Varier s'eloigne du pattern : un ecart moyen dans la Drum Machine, le reglage Amount sinon. */
    int doseVarier() const noexcept { return integration != nullptr ? 3 : static_cast<int> (pDose->load()); }
    dds::Integration* sons() const noexcept { return integration; }
    bool kitOublie() const noexcept { return signatureDM == 0; } // apres une memoire, une annulation : redonner le kit
    /** Endormi : les autres plugins Droz ne voient et n'entendent plus ce sequenceur (eteint dans la Drum Machine, ou
        rendu d'un export). Fil de l'interface. */
    void veiller (bool endormi);
    /** La copie qui rend un export : Cosmogony et les autres plugins ne la touchent pas. Une fois, avant la lecture. */
    void isoler() noexcept { isole = true; }
    /** 28/12 : ce que `f` change au pattern (de, geste, bibliotheque) arrive a la prochaine bascule, comme une memoire ;
        tout de suite a l'arret. Les sons prepares par l'integration sous le rang caseIdee tombent avec. f vide : les sons seulement. */
    static constexpr int caseIdee = 16 * 26;
    void changerALaBascule (const std::function<void()>& f);
    /** Oublie ce qui attend sa bascule. Faux : rien n'attendait. */
    bool desarmer();
    /** Applique tout de suite ce qui attend (le sequenceur s'est arrete avant la bascule). */
    void tomberMaintenant();
    /** « Build » (Drum Machine) : seules ces pistes jouent (un bit chacune), partie A, sans fill, variation, evolution ni arc. 0 : tout
        revient, rien n'a ete ecrit dans le pattern. */
    std::atomic<uint32_t> baseMasque { 0 };
    int memoireArmee() const noexcept { return memoireEnAttente.load(); } // rappelee, pas encore tombee (-1 : aucune)
    std::atomic<bool> horsLigne { false };
    std::atomic<bool> fillEnCours { false }; // le pas qui joue est dans un fill
    uint64_t signatureDM = 0;
    bool drumMachineVue = false; // une Drum Machine publie son kit (affiche dans les reglages)
    void publierSons() noexcept
    {
        for (int v = 0; v < dds::maxPistes; ++v)
            sonMoteur[(size_t) v].store (kitPerso.son[v], std::memory_order_relaxed);
    }
    droz::kit::Son sonDe (int v) const;
    bool sonChoisi (int v) const noexcept { return v >= 0 && v < dds::maxPistes && kitPerso.son[v] >= 0; }
    int groupeDe (int v) const;
    juce::String nomPiste (int v) const;
    juce::String nomGroupe (int g) const;
    /** s < 0 : le son du style. Donne aussi la note de la piste (carte de notes). */
    void choisirSon (int v, int s);
    void choisirGroupe (int v, int g);
    void renommerGroupe (int g, const juce::String& nom);
    void colorerGroupe (int g, int couleur);
    /** Un groupe de plus (le premier libre), -1 s'il y en a deja 8. */
    int ajouterGroupe();
    bool ajouterGroupeLibre() const noexcept { for (const auto& g : kitPerso.groupes) if (! g.actif) return true; return false; }
    droz::kit::Kit kitPublie() const;
    std::atomic<uint32_t> versionKit { 0 };
    void reglerRole (int v, int role);
    int claveModele() const noexcept { return editionsUI.claveModele; }
    int claveDuStyle() const;
    void reglerClaveModele (int m, bool annulable = true);
    int claveDose() const noexcept { return editionsUI.claveDose == 0 ? 50 : editionsUI.claveDose - 1; }
    void reglerClaveDose (int pourcent);
    // g : le groupe (kick + snare, hats, percus, ajoutees) ; dans la Drum Machine, le role - 1 (0 a 4)
    /** Drum Machine : un projet d'avant la 0.8 regle swing et placement par groupe ; chaque role prend ceux de son groupe. */
    void groupesEnRoles();
    int swingGroupe (int g) const noexcept { return g >= 0 && g < 5 && editionsUI.swingDe (g) != 0 ? editionsUI.swingDe (g) - 1 : 0; } // 0 = suit le general
    void reglerSwingGroupe (int g, int pourcent, bool annulable = true);
    int placeGroupe (int g) const noexcept { return g >= 0 && g < 5 ? editionsUI.placeDe (g) : 0; }
    void reglerPlaceGroupe (int g, int ms, bool annulable = true);
    uint32_t claveJouee() const; // accents de la mesure A, tels que le moteur les suit
    bool claveSuivie() const noexcept { return claveDeCosmogony; }
    // 0.22 (Zomban) : onglets Structure (arc et fills au crayon, drop pose) et Interactions (rang, lien, relation, fin de phrase).
    // Garde dans l'etat du plugin, pas dans les memoires : c'est le morceau, pas le pattern.
    const dds::Structure& structure() const noexcept { return structureUI; }
    /** Modifie la structure (fil de l'interface) puis la publie a l'audio. annulable : pousse l'etat dans l'historique. */
    void modifierStructure (const std::function<void (dds::Structure&)>& f);
    /** Longueur de l'arc en mesures (0, 8, 16 ou 32). */
    int longueurArc() const noexcept;
    /** Pistes du live inscrites dans Boson (hors Drum Sequencer) : noms, pour le menu « Joue avec ». */
    juce::StringArray pistesDuLive() const;
    /** Les 24 bits bas de l'instance liee a un role (0 a 4), 0 si elle n'est pas la. */
    uint32_t instanceLiee (int i) const noexcept { return lienInstance[(size_t) i].load (std::memory_order_relaxed); }
    /** Le nom de piste d'un plugin Droz entendu, par les 24 bits bas de son instance. */
    bool nomDuVoisin (uint32_t bas, juce::String& n) const;
    bool lieARiff (int role) const; // ce role est lie a un Droz Riff : lui sait s'adapter
    bool voisinPresent (uint32_t bas) const { juce::String n; return nomDuVoisin (bas, n); }
    /** Vrai si la piste liee au role (1..5) a ete entendue dans les 2 dernieres secondes. */
    bool lienEntendu (int role) const noexcept;
    /** Role effectif (1..6) de chaque piste, et la premiere piste d'un role (-1 = aucune). */
    int premierePisteDuRole (int role) const;
    void publierClave(); // fil de l'interface (Synchro)
    void resoudreLiens(); // 0.22 : noms des pistes liees -> instances Boson (fil de l'interface, Synchro)
    std::atomic<bool> suitClaveCosmogony { true };
    /** Pistes libres (12 a 15), hors styles : dessinees a la main ou tirees au de. */
    void ajouterPiste();
    void retirerPiste (int v);
    int nbPistesActives() const noexcept { return dds::nbActives (&editionsUI); }

    /** 0.37 (Zomban) : nom du parametre que chaque courbe pilote dans la cible (« vers… »), tape a la main
        (un VST ne voit pas le mapping de l'hote). Fil de l'interface seulement, garde dans l'etat. */
    std::array<juce::String, dds::Courbes::max> nomsCourbes;

    // Edition a la main (fil de l'interface)
    const dds::Editions& editions() const noexcept { return editionsUI; }
    uint32_t versionEditionsUI() const noexcept { return versionUI; }
    /** Avant un geste d'edition : une etape d'annulation. */
    void debutGeste();
    /** Ecrit (ou efface, x.on == false) un pas de la partie 0 = A, 1 = B. */
    void ecrirePas (int partie, int v, int s, const dds::Pas& x);
    /** Drum Machine : recopie une piste (pas, longueur, role, son) sur une autre. Faux : l'autre est au cadenas. */
    bool dupliquerPiste (int de, int vers);
    /** Toute une piste d'un coup (parties A et B), en une seule annulation. */
    void ecrirePiste (int v, const dds::Pas (&pas)[2][dds::maxPas], int n);
    /** Une partie d'une piste (glisser le nom) ; annuler = nouvelle etape d'annulation. */
    void ecrirePartiePiste (int partie, int v, const dds::Pas* pas, int n, bool annuler);
    /** Rend le pas au generateur. */
    void oublierPas (int partie, int v, int s);
    void effacerEditions();
    void verrouiller (int v, bool on);
    bool verrouillee (int v) const noexcept { return editionsUI.verrou[v]; }
    /** De de la piste : nouvelle graine pour cette piste (ses pas ecrits en A sont effaces), comme le prototype. */
    void tirerPiste (int v);
    void copierPartie (int depuis); // A -> B (0) ou B -> A (1), pistes non verrouillees

    // Onglet Jeu (fil de l'interface)
    /** Cadenas du fill : garder le break qui vient de jouer, ou le liberer. */
    void verrouillerFill();
    /** ◀ : revenir au break precedent (et le verrouiller). */
    void fillPrecedent();
    bool fillVerrouille() const noexcept { return editionsUI.fillVerrou != 0; }
    bool aFillPrecedent() const noexcept { return ! historiqueFills.empty(); }
    /** Type du break verrouille, ou du prochain fill. */
    juce::String typeFillAffiche() const;
    /** 0.12 : le type du prochain fill de la case q (0..3) de la sequence : a l'arret celui du premier cycle, en lecture la prochaine occurrence. */
    juce::String typeFillCase (int q) const;
    /** Cadenas des variations : garder celles du cycle en cours. */
    void garderVariations();
    bool variationsGardees() const noexcept { return editionsUI.varVerrou >= 0; }
    /** Groove : toucher et placement d'un clip .mid. Retourne un message d'erreur (vide si tout va bien). */
    juce::String importerGroove (const juce::File& f);
    void retirerGroove();
    void doserGroove (float dose); // 0..1, sans etape d'annulation (a faire au debut du geste)
    bool annuler();
    bool retablir();
    bool peutAnnuler() const noexcept { return ! annulations.empty(); }
    bool peutRetablir() const noexcept { return ! retablissements.empty(); }

    // Export MIDI (fil de l'interface) : exactement ce qui joue (memes coups, velocites, placement).
    struct OptionsExport
    {
        int cycles = 1;         // cycles de 4 mesures (1, 2 ou 4)
        bool variations = true;
        bool fills = true;
        int partie = -1;        // 0 = A, 1 = B : une mesure de la partie, sans calques ; -1 = le cycle
        int piste = -1;         // une seule piste, ou -1 = toutes
        bool tempoDuStyle = false; // tempo du clip : celui du DAW (false) ou le milieu du tempo usuel du style
        bool courbes = true;       // courbes CC dans le clip (le cycle entier seulement)
    };
    struct CCExport
    {
        double debut; // en noires
        int cc, val;
    };
    std::vector<CCExport> ccExport (const OptionsExport&) const;
    struct NoteExport
    {
        double debut, fin; // en noires depuis le debut du clip
        int piste, note, vel;
        int cc = -1, ccv = 0; // CC de hauteur envoye juste avant la note (sortie pitch = CC)
    };
    std::vector<NoteExport> notesExport (const OptionsExport&) const;
    double longueurExport (const OptionsExport& o) const { return mesurePpq() * (o.partie >= 0 ? 1.0 : dds::mesuresDuCycle (editionsUI.mesuresCoupees) * o.cycles) / facteurExport (o); }
    /** Pas par mesure et duree d'une mesure en noires (4/4 : 16 pas, 4 noires ; 12/8 : 12 triolets, 4 noires ; 7/8 : 14 pas, 3,5 noires). */
    int pasParMesure() const noexcept { return dds::pasDeMesure (apvts.getRawParameterValue ("mesure")->load()); }
    double mesurePpq() const noexcept { return pasParMesure() * dds::dureePas (pasParMesure()); }
    /** Longueur d'une piste (0 = la mesure) et changement (fil de l'interface, une etape d'annulation). */
    int longueurPiste (int v) const noexcept { return editionsUI.longueur[v]; }
    void reglerLongueur (int v, int pas);
    /** Evolution : ecrit dans le pattern ce que l'evolution a fait jusqu'au cycle qui joue (elle repart de la). */
    bool garderEvolution(); // faux : il n'y avait rien a garder
    /** Courbes CC (0.8) : lues par l'interface, modifiees ici (annulables). */
    const dds::Courbes& courbes() const noexcept { return editionsUI.courbes; }
    void modifierCourbe (int i, const dds::Courbe& c, bool nouvelleAnnulation = true);
    void ajouterCourbe();
    void supprimerCourbe (int i);
    void courbeAuDe (int i);
    /** La courbe passe en dessin : ses valeurs actuelles sur le cycle deviennent des points (ccSample du prototype). */
    void dessinerCourbe (int i);
    /** Bibliotheque (Motifs > Courbe) : la courbe i echantillonnee sur le cycle (4 mesures, valeurs 0..1). */
    std::vector<float> echantillonCourbe (int i);
    /** Remplace la courbe i, ou l'ajoute si i depasse les courbes existantes (annulable). */
    bool poserCourbe (int i, const dds::Courbe& c);
    int courbeVisee = 0; // la derniere carte de courbe touchee (fil de l'interface) : c'est elle que la bibliotheque range ou remplace
    /** Reglages de piste (engrenage) : note MIDI, sortie de la hauteur, solo. */
    enum class ChampPiste { note, sortiePitch, ccPitch, ampPitch, solo, evolue };
    void reglerPiste (int v, ChampPiste champ, int valeur);
    int reglagePiste (int v, ChampPiste champ) const;
    /** Vitesse ×½ / ×1 / ×2 (half-time, double-time) : le motif avance plus lentement ou plus vite que le DAW. */
    double vitesse() const noexcept;
    double tempoExport (const OptionsExport& o) const;
    double facteurExport (const OptionsExport& o) const noexcept { return o.tempoDuStyle ? 1.0 : vitesse(); }
    juce::MemoryBlock midiExport (const OptionsExport&) const;
    juce::String nomExport (const OptionsExport&) const;

    // Memoires (fil de l'interface)
    struct Memoire
    {
        bool pleine = false;
        std::unique_ptr<dds::Instantane> contenu; // alloue au premier rangement (26 banques x 16 : on ne reserve que le necessaire)
        juce::String nom;  // par defaut : le style au moment du rangement
        int couleur = 0;   // rang dans la palette des memoires
        uint32_t version = 0; // change avec le contenu (les miniatures se refont)
        std::string refs;  // presets de la bibliotheque cites (refs "@id" separees par des espaces)
    };
    static constexpr int nbBanques = 26, nbMemoires = 16 * nbBanques; // banques A a Z, 16 pads chacune
    std::atomic<int> banquesVisibles { 4 };                            // A a D au depart, bouton + jusqu'a Z
    void ajouterBanque();
    /** Retire une banque vide (les suivantes remontent). */
    bool retirerBanque (int b);
    bool banqueVide (int b) const noexcept;
    static constexpr int nbCouleursMemoire = 12;
    void renommerMemoire (int i, const juce::String& nom);
    void colorerMemoire (int i, int couleur);
    const Memoire& memoire (int i) const noexcept { return memoires[(size_t) i]; }
    /** avecSons (Drum Machine) : le kit qui joue y va aussi ; sinon la case garde celui qu'elle avait. */
    void rangerMemoire (int i, bool avecSons = true);
    /** Rappel : tout de suite a l'arret, sinon a la prochaine bascule (temps, mesure ou cycle). */
    void rappelerMemoire (int i);
    void viderMemoire (int i);
    std::atomic<int> memoireEnAttente { -1 }, memoireActive { -1 };
    /** A appeler souvent depuis l'interface : recopie dans les parametres une memoire que l'audio vient de basculer. */
    void synchroniser();

    juce::AudioProcessorValueTreeState apvts;
    // 0.15 : ce que la main touche part vers le looper de Cosmogony, ce qu'il rejoue revient ici (apres l'APVTS)
    // (vide quand le sequenceur dort, voir veiller)
    std::unique_ptr<droz::boson::Mappeur> mappeur;

    static constexpr int baseWidth = 1460, baseHeight = 950; // 0.12 : grille plus grande ; 24/12 : fenetre de droite
    std::atomic<int> editorWidth { baseWidth }, editorHeight { 950 };
    std::atomic<int> sortieModsFills { 0 };      // 0.16 : pitch / decay / Haas des fills : 0 Boson, 1 MIDI (CC 72 decay, CC 76 Haas), 2 aucune
    std::atomic<bool> suitCosmogony { true };     // 0.13 : le Drop se cale sur celui de Cosmogony (garde dans l'etat)
    std::atomic<bool> cosmogonyEntendu { false }; // 0.13 : un Cosmogony publie (pour l'interface)
    std::atomic<bool> vieCosmogony { true };      // 0.13 : l'energie de Cosmogony (bus 1, 3, 4) pousse ou retient la Vie
    std::atomic<int> paliersVieCosmo { 0 };       // 0.13 : -2..+2, ce que l'energie fait a la Vie (pour l'interface)
    std::atomic<bool> tonaliteCosmogony { true }; // 0.13 : kick, snare et percus suivent la tonalite de Cosmogony (0.26 : par CC, jamais en changeant la note)
    std::atomic<bool> snapshotsCosmogony { true }; // 0.13 : un snapshot de Cosmogony rappelle la meme case (banque = Galaxy)
    std::atomic<int> commandeMemoireCosmo { -1 };  // 0.13 : memoire a preparer (banque * 16 + case), pour synchroniser()
    std::atomic<int> commandeGardeCosmo { -1 };    // 0.14 : « garder partout » de Cosmogony : ranger l'etat dans cette case
    std::atomic<bool> jeuCosmogony { true };       // 0.14 : style, swing, humain, groove et gestes suivent le jeu de Cosmogony
    /** 0.19 : les effets FX1 a FX8 de Cosmogony. Chacun declenche une action du DS tant qu'il est allume (garde dans l'etat). */
    enum class ActionEffet : uint8_t { rien = 0, freeze, halfTime, doubleTime, coupeKickSnare, coupeHats, coupePercus, nb };
    static const char* nomActionEffet (int a) noexcept;
    std::array<std::atomic<uint8_t>, 8> actionsEffets { { 1, 2, 3, 4, 5, 6, 0, 0 } };
    std::atomic<uint8_t> effetsAllumes { 0 };      // 0.19 : bits des effets de Cosmogony allumes (pour l'interface)
    std::atomic<int> groupeEntreCosmo { -1 };      // 0.19 : groupe vise par le mode Entrer de Cosmogony (0 K+S, 1 hats, 2 percus), -1 aucun
    std::atomic<int> decalTonalVu { 0 };          // 0.13 : demi-tons appliques (pour l'interface)
    std::atomic<bool> compoRepliee { false }; // 0.23 : bandeau Compo Groove replie (garde dans l'etat)
    // 24/12 : fenetres du bas et de droite (droz::ui::Disposition, texte court) et barre d'edition repliee, gardees dans l'etat
    std::atomic<int> hauteurBasUI { 172 }; // 25/12 : hauteur de la fenetre du bas (reglee a la souris)
    std::atomic<int> dispositionUI { -1 }; // bas | droite << 4 | basReplie << 8 | droiteReplie << 9 ; -1 = par defaut
    std::atomic<bool> editionRepliee { false };
    std::atomic<int> carteNotes { 0 }; // 0.24 : carte de notes (dds::Carte : GM, Addictive Drums 2), gardee dans l'etat
    uint32_t carteVue = 0;
    std::atomic<bool> courbesMasquees { false }; // 0.12 : panneau des courbes replie (garde dans l'etat)
    /** Mes regles (G7) : gardees dans le projet, et sur le poste comme choix par defaut des nouvelles instances. */
    uint32_t mesRegles() const noexcept { return reglesActives.load(); }
    void reglerRegles (uint32_t m);

    // Audio -> interface (valeurs simples seulement)
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<bool> hostPlaying { false };
    std::atomic<int> mesureJouee { -1 }, pasJoue { -1 };
    /** Drum Machine : le pattern du cycle qui joue (evolution comprise), pour la grille. Faux : rien n'a evolue. */
    bool evoluerVue (dds::Evolution& e, const dds::Reglages& r, dds::Motif& a, dds::Motif& b) const;
    int cycleEvolution() const noexcept { return hostPlaying.load() ? cycleEvoVu.load() : 0; }
    std::atomic<int> cycleEvoVu { 0 };
    std::atomic<uint32_t> versionEvo { 0 };
    /** Drum Machine : ce qui sonne vraiment pendant le cycle de 4 mesures de cette mesure (tirages, liens, regles, fills compris ;
        ni muets, ni Build, ni pads tenus). Velocite, 0 = rien. */
    struct CarteJouee
    {
        uint8_t vel[4][dds::maxPistes][dds::maxPas] {};
        dds::Pas pas[4][dds::maxPistes][dds::maxPas] {}; // le coup qui part, avec ce qui l'a change
    };
    void carteJouee (CarteJouee& c, int barre, uint32_t sansEnPlus = 0) const;

    /** Drum Machine (02/01/2027, Zomban : « entre tous les modificateurs on peut se perdre ») : tout ce qui change ce que dit
        la grille. Un bit chacun : suspendu, il n'agit plus, sans que son reglage bouge. Rien n'est garde dans le projet. */
    enum Effet : uint32_t
    {
        eVariations = 1, eFills = 2, eArc = 4, eEvolution = 8, eCourbes = 16, eMacros = 32, eTirage = 64, eLiens = 128, ePads = 256, eBuild = 512,
        eRegles = 1024, // seulement pour comparer (fiche d'une case)
        telQuel = 1023
    };
    std::atomic<uint32_t> suspendus { 0 };
    /** Ceux qui agissent en ce moment (suspendus ou non). */
    uint32_t effetsActifs() const;
    juce::String texteBuild() const { return integration != nullptr ? integration->texteBuild() : juce::String(); }
    juce::String macrosPoussees (bool jeuSeul) const { return integration != nullptr ? integration->macrosPoussees (jeuSeul) : juce::String(); }
    /** La piste attend son etape de Build. */
    bool horsBuild (int v) const noexcept
    {
        const uint32_t b = baseMasque.load (std::memory_order_relaxed);
        return b != 0 && (suspendus.load (std::memory_order_relaxed) & eBuild) == 0 && (b >> v & 1u) == 0;
    }
    /** L'evolution repart du pattern de depart, maintenant. */
    void oublierEvolution() noexcept { retourDemande = true; }
    // 0.12 : Drop (progression de la montee 0..1, -1 = aucun ; 2 = armee, pas encore partie) et Freeze
    std::atomic<float> dropProgression { -1.0f };
    std::atomic<bool> gelEnCours { false };
    std::atomic<int> banqueVue { 0 }; // banque affichee : les notes MIDI 36-51 rappellent ses 16 memoires
    /** Drop : arme une montee (a la mesure suivante, ou finissant avec l'arc s'il tourne) ; pendant une montee, l'annule. */
    void demanderDrop() noexcept { dropDemande.store (true); }
    /** 24/12 (gestes communs) : 1 Developper, 2 Contraster, 3 Depouiller. Fil de l'interface. */
    void geste (int g);
    int quantifCosmo = 0; // 24/12 : fil audio, Etat::quantif de Cosmogony (0 = pas dit)
    std::atomic<int> commandeGeste { 0 }; // 24/12 : 1-3 gestes, 4 Garder, 5 Avant (notes 58-62, depuis le fil audio)
    std::atomic<int> dropPhase { 0 }; // 0.16 : 0 rien, 1 montee, 2 respiration, 3 impact, 4 arme (pour le bouton anime)
    /** Vie : applique le curseur Vie et ses details aux reglages et aux calques (interface et audio). */
    static void appliquerVie (double vie, double vieFills, double vieCourbes, dds::Reglages& r, dds::Calques& cq, double& evolution) noexcept;
    std::array<std::atomic<uint32_t>, dds::maxPistes> coups {};
    std::array<std::atomic<int>, dds::nbPistes> decalage {}; // mutation piste par piste (gardee dans l'etat)

    // Pour les tests : un evenement joue (note MIDI, piste)
    struct Evenement
    {
        double ppq;
        int piste;
        int vel;
        bool on;
    };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void toutesNotesOff (juce::MidiBuffer& midi, int sample);
    dds::Instantane instantane() const;
    void appliquer (const dds::Instantane& x);
    void publierEditions();
    void pousserAnnulation();
    void rendreEcoute (juce::AudioBuffer<float>& buffer);
    void declencher (int piste, float vel, const char* son, float energie, int pt = 0);

    // Fil de l'interface
    dds::Editions editionsUI {};
    dds::Structure structureUI {};
    droz::boson::Pistes pistesBoson;
    droz::boson::Claves clavesBoson; // 0.17
    droz::boson::CaseClave* maCaseClave = nullptr;
    bool claveDeCosmogony = false;
    juce::uint32 claveVueMs = 0;
    std::unique_ptr<droz::boson::Scenes> scenesBoson = std::make_unique<droz::boson::Scenes>();
    struct Minuterie : juce::Timer
    {
        std::function<void()> f;
        void timerCallback() override { if (f) f(); }
    };
    Minuterie minuterieScenes;
    droz::kit::Kits kitsBoson; // 0.28 : le kit publie pour la boite a rythme
    juce::SpinLock verrouNom;
    juce::String nomPisteDaw;
    juce::uint32 pisteAnnonceeMs = 0;
    uint32_t versionUI = 1;
    std::vector<dds::Instantane> annulations, retablissements;
    std::vector<std::unique_ptr<dds::Instantane>> idees;
    void noterIdee();
    void synchroClave();
    std::atomic<int> claveParamVu { -1 }; // -1 : relire (apres un etat charge, les editions font foi)
    std::array<Memoire, nbMemoires> memoires {};

    // Partage interface -> audio : copies de taille fixe sous SpinLock, l'audio fait seulement un try-lock.
    juce::SpinLock verrouPartage;
    dds::Editions editionsPartagees {};
    dds::Structure structurePartagee {};
    // 0.22 : pistes liees aux roles (instance Boson, 24 bits) et ce qu'elles ont joue (attaques par pas, mesure d'avant)
    std::array<std::atomic<uint32_t>, 5> lienInstance {};
    std::array<std::atomic<uint32_t>, 5> lienVuMs {};
    std::array<std::atomic<uint64_t>, 32> instancesVues {};
public:
    std::atomic<float> padRollX { -1.0f }, padRollY { 0.5f }; // 0.22 : pad Rolls (fil de l'interface -> audio)
    /** Les pistes que les rolls font rouler (Drum Machine) ; tourne : une seule a la fois, a tour de role a chaque temps. */
    std::atomic<uint32_t> rollPistes { 1u << 4 };
    std::atomic<bool> rollTourne { false };
    std::atomic<bool> fillTenu { false }; // 0.39 : tant qu'il est vrai, la mesure joue son fill entier (page Live de la Drum Machine)
private: // autres plugins Droz entendus (presence), pour « Joue avec »
    std::atomic<uint32_t> versionEditions { 1 };
    dds::Instantane attentePartagee {};
    std::atomic<uint32_t> versionAttente { 0 };
    bool ideeSansPattern = false; // l'idee qui attend ne change que les sons
    std::atomic<bool> enPreparation { false }; // changerALaBascule : l'audio garde ce qu'il joue
    void armer (const dds::Instantane& x, int i);
    uint32_t versionMemoires = 0;
    std::atomic<bool> synchroFaite { false };
    std::atomic<int> memoireBasculee { -1 };
    // 0.12 : commandes (notes MIDI entrantes, bouton Drop) ; le fil de l'interface fait le reste
    std::atomic<int> commandeRegenerer { 0 }; // 0 = rien, 1 = tout, 2-4 = groupe 0-2
    std::atomic<bool> dropDemande { false }, commandeFreeze { false }, dropRotation { false };
    std::atomic<int> commandeMemoire { -1 };
    std::atomic<int> fillJoue { -1 }; // mesure du dernier fill commence (historique des breaks)
    // Historique des breaks joues (fil de l'interface) : ◀ revient au precedent, le cadenas garde le dernier
    std::vector<dds::DescFill> historiqueFills;
    int positionHistorique = -1, dernierFillLu = -1;

    struct MasqueLien
    {
        int64_t bar = -1, barPrec = -1;
        uint64_t m = 0, prec = 0;
        uint64_t pour (int64_t b) const noexcept { return bar == b - 1 ? m : (barPrec == b - 1 ? prec : 0); }
    };
    std::array<MasqueLien, 5> masquesLiens {};
    // Fil audio : le pattern qui joue (jeu), celui d'avant une bascule (avant) et celui qui attend (prochain).
    struct Jeu
    {
        dds::Instantane x;
        dds::Reglages r;
        dds::Calques cq;
        dds::Kit kit;
        dds::Motif a, b;
        dds::CacheArc arc; // motifs deplaces par l'arc, calcules a la demande
        dds::Evolution evo; // evolution cycle apres cycle (0.9)
        dds::Structure st;  // 0.22 : structure dessinee et interactions (copie de l'interface)
        const MasqueLien* liens = nullptr; // 0.22 : attaques des pistes liees (lecture seulement, pas l'export)
        float rollX = -1.0f, rollY = 0.5f;  // 0.22 : pad Rolls tenu (x = vitesse, y = montee de velocite), -1 = relache
        uint32_t rollPistes = 1u << 4;
        bool rollTourne = false, fillTenu = false;
        bool leger = false;  // dans la Drum Machine : crashs rares, drops plus legers
        uint32_t sans = 0; // Effet suspendus
        CarteJouee* noter = nullptr; // hors lecture : ou ranger les coups
        uint32_t base = 0; // « Build » : les pistes gardees (0 : tout joue)
        int arcCycle = -1;  // cycle d'evolution des motifs du cache de l'arc
        int N = 16;        // pas par mesure
        double p = 0.25;   // duree d'un pas en noires
        double evolution = 0.0;
        // 0.12 : Vie (facteur 0..2 sur variation, evolution, fills, courbes) et retour a l'idee (cycles, 0 = jamais)
        double vie = 1.0, vieFills = 1.0, vieCourbes = 1.0;
        int retour = 0;
        uint32_t regles = 0; // Mes regles (G7)
        int carte = 0;       // 0.24 : carte de notes
        int8_t sons[dds::maxPistes] { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }; // 0.29 : sons choisis (metiers)
        // 0.40.2 : un reglage bouge tard dans le morceau ne refait plus toute l'evolution dans un seul bloc (jusqu'a 128 cycles).
        // L'ancienne joue pendant que la nouvelle se refait, parBloc cycles par 128 echantillons. Seulement en temps reel.
        static constexpr int parBloc = 8;
        dds::Evolution nouvelle;
        dds::Reglages rNouvelle;
        double evolutionNouvelle = 0.0;
        bool parTranches = false, enRattrapage = false, encore = false;
        int cycleVise = 0, viseRattrapage = 0;
        // Drum Machine (02/01/2027) : la dose de chaque cycle telle qu'elle etait a son debut, et les mesures ajoutees par les
        // boucles du DAW (sans elles, une boucle de 4 mesures rejouerait toujours le meme cycle)
        const dds::Evolution::Doses* doses = nullptr;
        int sautEvo = 0;
        /** Cycle d'evolution de cette mesure, 0 = le pattern de depart. */
        int cycleDe (int bar) const noexcept;
        void repartir() noexcept;
        void rattraper (int nbMax) noexcept; // une fois par bloc
        void calculer() noexcept;
        /** Motifs joues a la mesure bar : evolution du cycle, puis arc. */
        void motifs (int bar, bool arcPermis, const dds::Motif*& A, const dds::Motif*& B) noexcept;
    };
    std::array<Jeu, 3> jeux;
    dds::Evolution::Doses dosesNulles {}; // un pattern rappele, pas encore tombe : rien n'a evolue
    dds::Evolution::Doses dosesEvo {}; // ecrites par le fil audio, lues par la grille
    std::atomic<int> sautEvoVu { 0 };
    int cycleNote = -1;
    void noterCycle (int bar) noexcept;
    void reposerEvolution (int cycle) noexcept; // tout repart du pattern, a partir de ce cycle
    std::atomic<bool> retourDemande { false };
    std::atomic<uint32_t> reglesActives { 0 };
    uint32_t reglesVues = 0;
    Jeu* jeu = &jeux[0];
    Jeu* avant = &jeux[1];
    Jeu* prochain = &jeux[2];
    bool avantActif = false, prochainActif = false, forcage = false;
    double ppqBascule = 0.0; // position de la bascule (en noires du motif)
    int memoireProchaine = -1;
    uint32_t versionEditionsLue = 0, versionAttenteLue = 0;
    float valParams[dds::nbValeurs] {};
    void lireParametres() noexcept;
    bool aGenerer = true;
    dds::Kit kitBlocPrecedent {};

    /** Recopie des memoires basculees dans les parametres, meme interface fermee (fil de l'interface). */
    struct Synchro final : juce::Timer
    {
        PluginProcessor* p = nullptr;
        void timerCallback() override
        {
            if (p != nullptr)
            {
                p->synchroniser();
                p->synchroClave();
                if (juce::Time::getMillisecondCounter() - p->pisteAnnonceeMs > 5000)
                    p->annoncerPiste();
                if (juce::Time::getMillisecondCounter() - p->inscritMs > 1000)
                    p->inscrireLive();
                if (juce::Time::getMillisecondCounter() - p->claveVueMs > 400)
                {
                    p->publierClave();
                    p->resoudreLiens();
                }
            }
        }
    } synchro;
    bool wasPlaying = false;
    double expectedPpq = 0.0;
    double sampleRate = 48000.0;
    juce::MidiBuffer sortie, reserve; // reserves dans prepareToPlay : addEvent n'y alloue pas
    bool reserveEchangee = false;
    void livrer (juce::MidiBuffer& midi) noexcept;

    /** Les coups d'un pas (comme a la lecture), pour la lecture et pour l'export. emit (piste, debut, fin, note, vel). */
    /** 0.12 : T (lecture seulement) = pas de contenu (cycle recale sur le dernier drop, boucle du freeze) et montee du drop ;
        nullptr = le pas n tel quel (export). */
    /** 0.16 : pitch, decay et Haas d'un coup de fill (comme Patafill). */
    struct ModFill
    {
        bool actif = false;
        int pitch = 0;      // demi-tons
        float decay = 0.5f; // 0..1
        float haas = 0.0f;  // ms, -20..20
    };
    template <typename Emettre>
    static void coupsDuPas (Jeu& J, int64_t n, double secParPpq, int partieForcee, bool variations, bool fillsPermis, Emettre&& emit,
                            const dds::drop::Temps* T = nullptr, int decalTonal = 0, int modsFills = -1, bool tonalEnCC = false) noexcept;
    /** Courbes CC au pas n : envoie (cc, valeur) quand la valeur change (dernier[128] garde ce qui est parti). */
    template <typename EmettreCC>
    static void courbesDuPas (Jeu& J, int64_t n, bool variations, bool fillsPermis, int* dernier, EmettreCC&& emit,
                              const dds::drop::Temps* T = nullptr, bool parCourbe = false) noexcept; // parCourbe : emit (numero de la courbe, valeur), a chaque pas

    // 0.12 : Drop et Freeze (fil audio)
    struct EtatDrop
    {
        int64_t debut = 0, fin = 0;          // montee [debut, fin) en pas reels ; fin = impact
        int64_t decalAvant = 0, decalApres = 0; // le cycle se recale sur l'impact (pas de contenu = n - decalage)
        uint32_t numero = 0;
        bool actif = false;                  // une montee est en cours ou a venir
        bool rotationFaite = true;
    } drop;
    // 0.13 : Cosmogony (Boson). Lecture sans verrou ni allocation sur le fil audio.
    droz::boson::Lien boson;
    droz::boson::Etat cosmo {};
    // 0.14 : zone « jeu » de Cosmogony, lue par synchroniser() (fil de l'interface) : on ne recopie que ce qui a change
    droz::boson::LienJeu lienJeu;
    droz::boson::Jeu jeuVu {};
    bool jeuVuValide = false;
    bool grooveDeCosmo = false;
    float energieVue = 0.5f;
    bool energieVueValide = false;
    int arcAvantCosmo = 0;
    void suivreJeu();
    void appliquerEffets (uint8_t bits); // 0.19 : fil de l'interface, depuis suivreJeu
    bool freezeParCosmo = false;
    int vitesseAvantCosmo = -1;
    uint8_t coupesParCosmo = 0;
    bool dropDeCosmo = false;          // le drop en cours vient de Cosmogony
    int decalTonal = 0;
    bool tonalEnvoye = false;          // 0.26 : un CC de hauteur est parti pour la tonalite : on continue (0 = 64) pour ne pas laisser l'ancien
    // 0.26 : panneau Pistes de Cosmogony (Boson v2) : couper, solo, figer, regenerer
    std::unique_ptr<droz::boson::v2::Live> live2 = std::make_unique<droz::boson::v2::Live>();
    droz::boson::v2::SuiviPilotage pilotage; // fil audio
    uint32_t inscritMs = 0;            // 0.26 : fil de l'interface
    uint64_t presenceMs = 0;           // 0.13 : derniere presence envoyee
    uint32_t curseurBoson = 0;         // 0.13 : evenements Boson lus
    bool attenteCosmo = false;         // 0.13 : une memoire rappelee par Cosmogony attend sa position
    double cibleCosmo = -1.0;          // 0.13 : ou elle tombe (noires de l'hote), -1 : pas encore annoncee
    const uint64_t instanceBoson = (uint64_t) juce::Random::getSystemRandom().nextInt64();                // 0.13 : -5..+6 demi-tons, tonique de Cosmogony (sons de reference en do)
    int intensiteCosmo = 3, respirationCosmo = 2;
    int palierVie = 0;                 // -2..+2 : Vie x (1 + 0,25 x palier), change seulement en debut de mesure
    int64_t mesureVieVue = -1;
    bool gelActif = false;
    int64_t gelDebut = 0, gelLongueur = 16;  // boucle du freeze, en pas de contenu
    dds::drop::Temps tempsDe (const Jeu& J, int64_t n) const noexcept;
    void reglerVie (Jeu& J) const noexcept;
    float vieVue[4] { -1.0f, -1.0f, -1.0f, -1.0f };
    int64_t decalageDe (int64_t n) const noexcept { return n >= drop.fin ? drop.decalApres : drop.decalAvant; }
    int dernierCC[128] {};
    std::array<bool, 128> tenue {}; // notes en cours (relance propre quand deux pistes tombent sur la meme note)

    struct Ev
    {
        int sample;
        int piste;
        int note;
        int vel; // 0 = note-off
        const char* son;
        float energie;
        int cc = -1, ccv = 0, pt = 0;
        ModFill mf {};
    };
    // Raccord d'un saut (boucle du DAW) : coups dont la place est passee mais pas le son, et pistes parties en avance
    std::array<Ev, 64> enRetard {}, reste {};
    int enRetardNb = 0, resteNb = 0;
    std::array<uint8_t, dds::maxPistes> enAvance {}, avanceSaut {}; // coups du pas suivant deja partis, par piste
    double sautA = -1.0e18;
    bool ccFillsPoses = false; // 0.16 : decay / Haas d'un fill partis en CC, a remettre au centre apres le fill
    // 0.38 (fil Drum Machine) : annonces Boson des coups de fond, avanceAnnonce noires avant (presnare devant une vraie snare)
    struct Annonce
    {
        double pos = 0.0;    // date du coup, en noires de l'hote
        int64_t n = 0;       // pas du coup (pour la reverifier)
        int note = 0, v = 0;
        bool actif = false;
    };
    static constexpr int maxAnnonces = 256;
    std::array<Annonce, maxAnnonces> annonces {};
    double annonceJusqua = -1.0; // ppq interne jusqu'ou les coups sont deja annonces (-1 : apres un depart ou un saut)
    int64_t pasVerifie = -1;
    bool muetteAvant = false;
    std::array<double, 128> dernierCoupNote {}; // date (noires de l'hote) du dernier coup de chaque note, pour la place libre
    void annulerAnnonces (double depuisPos) noexcept;
    void envoyerAnnonce (int v, int note, int vel, bool fin, float place, double pos) noexcept;
    dds::Integration* integration = nullptr;
    uint8_t marqueMain() const noexcept { return integration != nullptr ? 2 : 1; } // Editions::def
    void marquer (int partie, int v, int s, bool note) noexcept;
    int annulationsOubliees = 0;
    int marqueAnnulation() const noexcept { return (int) annulations.size() + annulationsOubliees; }
    bool isole = false;
    bool meneurVivant (uint64_t ms) const noexcept { return ! isole && boson.meneurVivant (ms); }
    void appliquerBascule(); // fil de l'interface : le pattern tombe cote audio devient celui qu'on edite
    juce::CriticalSection verrouMappeur; // l'hote peut lire l'etat d'un autre fil pendant que le sequenceur s'endort
    void emettre (const droz::boson::Evenement& e) noexcept
    {
        if (! horsLigne)
            boson.envoyer (e);
    }
    /** Un reglage du jeu tel qu'il joue : le parametre, plus ce que les macros y ajoutent. */
    float valeurJouee (int i, uint32_t sansEnPlus = 0) const noexcept;
    float vieJouee() const noexcept;
    void ajouterMacros (float* val) const noexcept;
    bool dernierDeLaPhrase (Jeu& J, int64_t m, int v) const noexcept;
    static constexpr int maxEv = 2048;
    std::array<Ev, maxEv> evs {};
    int nbEv = 0;

    // Son d'ecoute : une voix par piste
    struct Voix
    {
        double phase = 0.0, phase2 = 0.0, f0 = 100.0, f1 = 100.0, f2 = 0.0, sweep = 1.0, t = 0.0;
        float ton = 0.0f, envTon = 0.0f, decTon = 0.0f;
        float bruit = 0.0f, envBruit = 0.0f, decBruit = 0.0f;
        int forme = 0, filtre = 0; // forme : 0 sinus, 1 triangle, 2 carre ; filtre : 0 aucun, 1 passe-haut, 2 passe-bande
        float g = 0.0f, k = 1.0f, ic1 = 0.0f, ic2 = 0.0f;
        float pan = 0.5f;
        int claque = 0; // clap : 3 petits coups
        double tClaque = 0.0;
        bool metal = false;          // cymbales : six carres desaccordes (facon 808) au lieu du bruit blanc
        double phm[6] {};
        double echelleMetal = 1.0;
    };
    std::array<Voix, dds::maxPistes> voix;
    uint32_t alea = 0x12345678u;
    droz::Smoother volumeEcoute;

    // Parametres
    std::atomic<float>* pStyle = nullptr;
    std::atomic<float>* pIntensite = nullptr;
    std::atomic<float>* pDensite = nullptr;
    std::atomic<float>* pComplexite = nullptr;
    std::atomic<float>* pSymetrie = nullptr;
    std::atomic<float>* pEnergie = nullptr;
    std::atomic<float>* pVariation = nullptr;
    std::atomic<float>* pSwing = nullptr;
    std::atomic<float>* pHumain = nullptr;
    std::atomic<float>* pForme = nullptr;
    std::atomic<float>* pGraine = nullptr;
    std::atomic<float>* pDose = nullptr;
    std::atomic<float>* pFills = nullptr;
    std::atomic<float>* pLongueurFill = nullptr;
    std::atomic<float>* pCanal = nullptr;
    std::atomic<float>* pEcoute = nullptr;
    std::atomic<float>* pVolumeEcoute = nullptr;
    std::atomic<float>* pBascule = nullptr;
    std::atomic<float>* pVitesse = nullptr;
    std::atomic<float>* pVie = nullptr;
    std::atomic<float>* pVieFills = nullptr;
    std::atomic<float>* pVieCourbes = nullptr;
    std::atomic<float>* pRetour = nullptr;
    std::atomic<float>* pFreeze = nullptr;
    std::atomic<float>* pFreezeLongueur = nullptr;
    std::atomic<float>* pDropMontee = nullptr;
    std::atomic<float>* pDropRespiration = nullptr;
    std::atomic<float>* pDropIntensite = nullptr;
    std::atomic<float>* pDropRotation = nullptr;
    std::atomic<float>* pCanalCommandes = nullptr;
    std::array<std::atomic<float>*, 4> pVar {}, pFill {};
    std::array<std::atomic<float>*, dds::nbPistes> pMuet {};
    std::array<std::atomic<float>*, dds::nbValeurs> pVal {};
    std::array<juce::RangedAudioParameter*, dds::nbValeurs> paramVal {};

    JUCE_DECLARE_WEAK_REFERENCEABLE (PluginProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};

namespace ddsui
{
const juce::StringArray& nomsStyles();
/** Les styles rangés par famille (sous-menus), identifiants base + rang. */
void ajouterStylesParFamille (juce::PopupMenu& m, int base, int coche);
const juce::StringArray& nomsFormes();
juce::String nomPiste (const dds::Kit& kit, int v);
/** Tempo usuel du style (BPM mini, maxi), comme RNG du prototype ; {0, 0} si inconnu. */
std::pair<int, int> tempoUsuel (int rangStyle);
} // namespace ddsui
