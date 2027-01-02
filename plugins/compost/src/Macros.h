#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

// Bandeau des macros (etape XM de la chaine 5, retour 3 de Fx du 04/12). Huit reglages de l'hote, "macro_1" a "macro_8"
// (0 a 100 %, automatisables, mappables dans Live) ; chaque macro pilote un ou plusieurs reglages du plugin, chacun avec
// sa plage (min, max ; min au-dessus de max : le sens est inverse). Comme le Rack d'Ableton (Map, plages Min / Max par
// assignation, Rand) et les pages de Remote Controls de Bitwig (8 controles par page, plusieurs pages). Sources lues le
// 04/12/2026 : Live 12, manuel, chapitre 24 "Instrument, Drum and Effect Racks" (Macro Controls, Map, Min / Max,
// Rand) ; Bitwig Studio, guide, chapitre "MIDI Controllers" (Remote Controls, pages, 8 controles).
//
// Regles (CHAINE-5.md) : une macro ecrit dans les reglages sur le fil de message (minuterie de l'instance), jamais dans
// processBlock ; un reglage que l'hote vient de changer (automation : un changement hors geste) n'est pas touche par la
// macro pendant tenueHote ms : l'hote gagne. Tout se fait sur le fil de message, sauf les rappels des parametres
// (parameterValueChanged peut venir du fil audio) qui n'ecrivent que des atomiques.
namespace compost_plugin
{
struct CibleMacro
{
    juce::String id;  // identifiant du reglage
    float min = 0.0f; // valeurs normalisees (0 a 1) du reglage aux deux bouts de la macro
    float max = 1.0f;
    // Etape CD (R3) : la macro parcourt le reglage dans l'ordre de son echelle (du plus simple au plus dense, comme le
    // curseur de motif de la voix), pas dans l'ordre de ses valeurs. Seulement pour un reglage qui a une echelle
    // (definirEchelle) ; sinon sans effet.
    bool echelle = false;
};

struct Macro
{
    juce::String nom; // vide : le nom du reglage (une cible) ou "Macro n"
    std::vector<CibleMacro> cibles;
};

struct PageMacros
{
    juce::String nom;
    std::array<Macro, 8> macros;
};

/** Une macro vue par l'hote. Son texte porte le nom de ce qu'elle pilote ("Densité de mélodie : 45 %"), sinon "45 %" :
    c'est par ce texte que le device Max montre le nom sous son potard (m4l/build.py). Le nom vient du fil de message
    (Macros::suivre) ; l'hote lit le texte d'ou il veut, jamais processBlock. */
class ReglageMacro final : public juce::AudioParameterFloat
{
public:
    explicit ReglageMacro (int k);
    void nommer (const juce::String& n);
    juce::String getText (float v, int longueurMax) const override;
    float getValueForText (const juce::String&) const override;

private:
    juce::String nom;
    mutable juce::CriticalSection verrouNom;
};

class Macros final : private juce::AudioProcessorParameter::Listener
{
public:
    static constexpr int nb = 8;         // macros par page (et reglages de l'hote)
    static constexpr int nbPages = 5;    // Jeu, Rythme, Melodie, Libre, Motifs (etape CD : la 5e, a la fin : les etats
                                         // d'avant gardent le numero de leurs pages)
    static constexpr int pageMotifs = 4; // etape CD (R3) : un curseur de motif par voix
    static constexpr int pageLibre = 3;  // etape BA1 : la page d'une instance neuve
    static constexpr int ciblesMax = 6;  // reglages par macro
    static constexpr juce::uint32 tenueHote = 2000; // ms : un reglage change par l'hote reste a l'hote
    static constexpr int historiqueMax = 16;       // tirages du de qu'on peut annuler
    static const char* const ids[nb];   // "macro_1" ... "macro_8"

    explicit Macros (juce::AudioProcessor&);
    ~Macros() override;

    // Les pages proposees par defaut (une instance neuve, un etat d'avant l'etape XM, "Defaut" d'une page).
    static PageMacros pageParDefaut (int page);

    int page() const noexcept { return pageCourante; }
    const PageMacros& pageVue (int k) const { return pages[static_cast<size_t> (juce::jlimit (0, nbPages - 1, k))]; }
    const Macro& macro (int k) const { return pages[static_cast<size_t> (pageCourante)].macros[static_cast<size_t> (juce::jlimit (0, nb - 1, k))]; }
    /** Etape CD : l'echelle d'un reglage (ses valeurs normalisees, dans l'ordre ou une cible "echelle" les parcourt).
        Appele une fois, a la construction (avant le fil audio) ; 4 echelles de 256 valeurs au plus. */
    void definirEchelle (const juce::String& id, const std::vector<float>& normalisees);
    float versReglage (const CibleMacro& c, float x) const noexcept;    // position 0..1 -> valeur normalisee du reglage
    float depuisReglage (const CibleMacro& c, float v) const noexcept;  // l'inverse (la position la plus proche)

    /** Change de page : les macros se posent sur la valeur actuelle de leur premier reglage (rien ne saute). */
    void choisirPage (int page);
    /** Remet la page courante comme a sa creation (et recale les macros). */
    void retablirPage();

    /** Ajoute un reglage a une macro de la page courante, plage min / max (normalisee). Faux : macro pleine, reglage
        inconnu, ou c'est une macro. Deja la : sa plage est remise. La premiere cible recale la macro sur elle. */
    bool assigner (int macro, const juce::String& id, float min = 0.0f, float max = 1.0f, bool garderPlage = false);
    void retirer (int macro, int cible);
    void reglerPlage (int macro, int cible, float min, float max);

    /** Apprentissage (bouton "Assigner") : le prochain reglage touche (un geste sur un controle) va a cette macro.
        -1 : arrete. */
    void apprendre (int macro) noexcept { enApprentissage = juce::jlimit (-1, nb - 1, macro); }
    int apprentissage() const noexcept { return enApprentissage; }

    /** Le de : tire les valeurs des macros qui ont des cibles (seme : le n-ieme tirage donne toujours les memes
        valeurs), puis les applique. */
    void tirer();
    bool annuler(); // remet les macros et leurs reglages d'avant le dernier tirage
    bool peutAnnuler() const noexcept { return ! historique.empty(); }
    std::uint32_t tirages() const noexcept { return tirage; }
    static float valeurTiree (std::uint32_t tirage, int macro) noexcept; // 0 a 1, au centieme

    /** Minuterie de l'instance (fil de message) : une macro qui a bouge (geste, automation, de) ecrit dans ses reglages,
        sauf ceux que l'hote tient. */
    void suivre();
    /** Etape AA (audit du 05/12, regle "l'export sonne comme l'ecoute") : en rendu hors temps reel, processBlock
        l'appelle en tete de chaque bloc. Fil audio, sans allocation, sans verrou ni chaine : les macros qui ont bouge
        (automation de l'hote) ecrivent dans leurs cibles d'apres une copie atomique des plages de la page courante,
        refaite par suivre(). Les reglages tenus par l'hote ou en geste ne sont pas touches, comme sur le fil de message.
        Limite : un reglage que lit le chef (motif, duree, texture...) s'entend quand le chef a recompose, sur son fil,
        avec un retard qui depend de la vitesse du rendu (comme une automation directe de ce reglage). */
    void suivreHorsTempsReel() noexcept;
    bool tenuParHote (const juce::String& id) const noexcept;
    /** Une macro ou le plugin lui-meme ecrit en ce moment (pas un geste de la personne). */
    bool ecritureEnCours() const noexcept { return ecriture.load() || ecritureAudio.load() || interne.load() > 0; }

    // Textes de l'interface.
    juce::String nomDe (int macro) const; // "Densité de mélodie", "Macro 3"
    juce::String texteValeur (int macro) const; // "Croches" (une cible : sa valeur), sinon "45 %"
    juce::String nomReglage (const juce::String& id) const;

    // Etat : un enfant "MACROS" (page courante, tirages, pages avec leurs macros et cibles). Lecture tolerante : page
    // absente ou illisible = page par defaut, reglage inconnu ignore.
    juce::ValueTree ecrire() const;
    void lire (const juce::ValueTree&); // arbre invalide (etat d'avant XM) : pages par defaut, macros recalees
    /** Apres replaceState : les macros relues ne s'appliquent pas (le Set sonne comme il a ete sauve). */
    void apresChargement (bool macrosDansLEtat);

    // Ecritures du plugin lui-meme (emplacements, pupitres, etat relu) : pas un geste de l'hote.
    struct Interne
    {
        explicit Interne (Macros& m) noexcept : macros (m) { macros.interne.fetch_add (1); }
        ~Interne() { macros.interne.fetch_sub (1); }
        Macros& macros;
    };

private:
    void parameterValueChanged (int index, float) override;
    void parameterGestureChanged (int index, bool debut) override;

    juce::RangedAudioParameter* parametre (const juce::String& id) const;
    float valeurMacro (int k) const noexcept;
    void poserMacro (int k, float v);         // sans l'appliquer
    void appliquer (int k, float v);          // aux cibles (sauf celles de l'hote)
    void ecrireCible (juce::RangedAudioParameter&, float normalisee);
    void recaler (int k);                     // la macro sur sa premiere cible
    bool estMacro (int index) const noexcept;

    juce::AudioProcessor& processor;
    std::array<PageMacros, nbPages> pages;
    int pageCourante = 0;
    int enApprentissage = -1;
    std::uint32_t tirage = 0;
    // Derniere valeur appliquee de chaque macro : partagee par le fil de message (suivre) et le fil audio en rendu hors
    // temps reel (suivreHorsTempsReel), d'ou l'atomique.
    std::array<std::atomic<float>, nb> vues {};

    // Etape AA : la page courante en rangs de parametres et plages, pour le fil audio (copie atomique, rang -1 : vide).
    struct PlanCible
    {
        std::atomic<int> rang { -1 };
        std::atomic<float> min { 0.0f }, max { 1.0f };
        std::atomic<int> echelle { -1 }; // etape CD : rang dans echelles, -1 : aucune
    };
    struct Echelle
    {
        juce::String id;
        int n = 0;
        std::array<float, 256> valeurs {};
    };
    std::array<Echelle, 4> echelles {}; // ecrites a la construction seulement (lues par le fil audio)
    int nbEchelles = 0;
    int echelleDe (const juce::String& id) const noexcept;
    static float parEchelle (const Echelle& e, float x) noexcept;
    std::array<std::array<PlanCible, ciblesMax>, nb> plan;
    void publierPlan(); // fil de message
    void publierNoms(); // fil de message : le nom de chaque macro qui a des cibles, dans son texte

    struct Instantane
    {
        std::array<float, nb> macros {};
        std::vector<std::pair<juce::String, float>> reglages; // normalises
    };
    std::vector<Instantane> historique;

    // Par rang de parametre (getParameters) : date du dernier changement hors geste (ms, 0 : jamais), geste en cours.
    int nbParametres = 0;
    std::unique_ptr<std::atomic<juce::uint32>[]> hote;
    std::unique_ptr<std::atomic<int>[]> gestes; // gestes en cours (compteur)
    std::atomic<int> appris { -1 }; // rang du reglage touche pendant l'apprentissage, pris par suivre()
    int rangDe (const juce::String& id) const noexcept;
    static bool recent (juce::uint32 date) noexcept; // moins de tenueHote ms
    std::array<int, nb> rangsMacros {};
    mutable juce::CriticalSection verrou; // les pages : fil de message, et la sauvegarde (un autre fil chez certains hotes)
    std::atomic<int> interne { 0 };
    std::atomic<bool> ecriture { false };
    std::atomic<bool> ecritureAudio { false }; // etape AA : ecritures du fil audio (rendu hors temps reel)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Macros)
};
} // namespace compost_plugin
