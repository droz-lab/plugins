// Ce que le plugin garde en plus des parametres automatisables : quel son sur quelle piste, les groupes, la page Kick,
// les samples. Lecture et ecriture en XML, tolerantes : une valeur abimee revient dans ses bornes.
#pragma once

#include "moteur/Timbre.h"
#include "moteur/Usine.h"
#include "moteur/Voix.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <memory>

namespace ddm
{
/** Un sample charge. Jamais modifie apres sa creation. */
struct Sample
{
    juce::AudioBuffer<float> audio;
    double frequence = 48000.0;

    Son2 vue() const noexcept
    {
        return { audio.getReadPointer (0), audio.getReadPointer (audio.getNumChannels() > 1 ? 1 : 0), audio.getNumSamples(), frequence };
    }
};
using SamplePtr = std::shared_ptr<const Sample>;

constexpr double secondesSample = 12.0;
/** Lit un fichier audio (12 s au plus). nullptr s'il est illisible. Jamais dans processBlock. */
/** Les derniers coups de la snare de YoY, par leurs reglages : annuler, rappeler une memoire ou exporter les retrouve sans
    attendre le fichier. Commun a toutes les instances, borne, jamais depuis le fil audio. */
struct CoupsYoy
{
    static SamplePtr trouver (const juce::String& yoy);
    static void garder (const juce::String& yoy, const SamplePtr& a);
    static void vider(); // tests
};
SamplePtr lireSample (const juce::File& f, bool rogner = true); // rogner : retire le silence du debut

/** Un sample a jouer seul sur une piste. */
struct SampleChoisi { juce::File fichier; juce::String nom; Machine famille; timbre::Empreinte e; };
/** Le meme, lu et pese : il ne reste qu'a le poser. */
struct SamplePret
{
    SamplePtr audio; // nullptr : illisible
    const usine::Son* proche = nullptr; // la synthese qui attend derriere
    usine::Pesee pesee;
    juce::String chemin, nom;
    juce::int64 taille = 0, date = 0; // du fichier lu : reexporte sous le meme nom, il se relit
    bool ajour() const { const juce::File f (chemin); return f.getSize() == taille && f.getLastModificationTime().toMilliseconds() == date; }
};
/** Un sample deja en memoire (la snare de YoY), pese comme les autres. */
SamplePret preparerAudio (SamplePtr audio, Machine famille, const timbre::Empreinte& e, const juce::String& chemin, const juce::String& nom);
/** La partie longue (disque, mesure), sans toucher au kit : tout fil sauf l'audio. */
SamplePret preparerSample (const SampleChoisi& s);

/** Un kit d'usine pret a poser : pistes placees et pesees, macros, mixage de depart. */
struct KitPret
{
    Reglages r;
    std::array<Macros, nbPistes> macros {};
    std::array<float, nbPistes> niveaux {}, delais {}, reverbs {}; // dB, puis 0 a 1 (valeurs des parametres)
};
KitPret preparerKit (const usine::Kit& k);
/** Le kit qui s'ouvre avec le plugin. Prepare une fois. */
const usine::Kit& kitDeDepart();
const KitPret& kitDeDepartPret();
/** Envois de depart d'un son (0 a 1), pour une piece et un delai de cette force. */
float envoiReverb (droz::kit::Son s, float force) noexcept;
float envoiDelai (droz::kit::Son s, float force) noexcept;
/** Une note qu'aucune autre piste ne joue : celle-ci si elle est libre. */
uint8_t noteLibre (const Reglages& r, int piste, int note) noexcept;
/** Un hat qui arrive dans le kit : le ferme et la pedale coupent l'ouvert. avant : ce que la piste jouait. */
void accorderHats (Reglages& r, int piste, droz::kit::Son avant) noexcept;
/** Pese un son d'usine, en gardant le resultat (la mesure rend un coup complet). */
float poidsSon (const Piste& p, const Macros& m, const juce::String& cle, const Piste* mere, const Macros* mMere);

struct Modele
{
    struct Extra
    {
        juce::String son;        // id du son d'usine de depart ("" = son personnel)
        juce::String sample;     // chemin du fichier, vide = pas de sample
        SamplePtr audio;         // nullptr si le fichier manque
        bool rogne = true;       // faux : projet d'avant la 0.3, le silence du debut fait partie du calage
        Macros macros {};        // valeurs d'origine du son : retour au double-clic
        bool cadenas = false;    // le de n'y touche pas
        juce::String yoy;        // les reglages de Droz Snare (yoy/SnareYoy.h) si elle a fait ce sample : le fichier se refait s'il manque
    };

    Reglages r;
    std::array<Extra, nbPistes> extra {};
    juce::String kit, nomKit;    // id du kit d'usine (ou de la bibliotheque) et nom affiche
    std::array<int8_t, nbPistes> places = sansPlaces(); // case choisie a la main sur la page Kit, -1 = rangee toute seule

    static constexpr std::array<int8_t, nbPistes> sansPlaces() noexcept
    {
        std::array<int8_t, nbPistes> v {};
        v.fill (-1);
        return v;
    }
    /** La piste de chaque case, -1 = libre. 0 a 7 : les principales ; 8 a 15 : les secondaires, chacune sous la sienne. */
    std::array<int, nbPistes> cases() const;
    /** Echange deux cases (l'une peut etre libre) et garde tout le rangement. */
    void echangerCases (int a, int b);

    /** Etat complet, hors parametres. */
    std::unique_ptr<juce::XmlElement> versXml() const;
    /** Remplace tout. Charge les samples (fichiers) : jamais dans processBlock. */
    /** Un sample deja charge n'est pas relu : le coup qui sonne continue. */
    void depuisXml (const juce::XmlElement& x);

    /** Une seule piste (presets de son) : le son, pas sa place dans le kit. */
    static std::unique_ptr<juce::XmlElement> pisteVersXml (const Piste& p, const Extra& e);
    static void pisteDepuisXml (const juce::XmlElement& x, Piste& p, Extra& e, bool avecPlace, const std::array<Extra, nbPistes>* connus = nullptr);

    /** La piste d'origine d'un fantome, ou nullptr. */
    /** Chaque fantome suit un kick ou une snare qui existe ; les autres pistes ne suivent personne. */
    void relierVariantes() noexcept;
    const Piste* mere (int i) const noexcept
    {
        const int m = r.pistes[(size_t) i].varianteDe;
        return m >= 0 && m < nbPistes && m != i && r.pistes[(size_t) m].active != 0 ? &r.pistes[(size_t) m] : nullptr;
    }
    /** Vrai si la piste joue son sample seul, la synthese eteinte derriere. */
    bool sampleSeul (int i) const noexcept;
    /** Le sample joue seul, pese comme un son d'usine. Rend les macros de la synthese qui attend derriere. Faux : illisible, rien n'a change. */
    bool poserSample (int i, const SamplePret& s, Macros& m);
    bool poserSample (int i, const SampleChoisi& s, Macros& m) { return poserSample (i, preparerSample (s), m); }
    juce::String nom (int i) const { return juce::String::fromUTF8 (r.pistes[(size_t) i].nom); }
    juce::String nomGroupe (int g) const { return juce::String::fromUTF8 (r.groupes[(size_t) g].nom); }
    int nbActives() const noexcept
    {
        int n = 0;
        for (const auto& p : r.pistes)
            n += p.active != 0 ? 1 : 0;
        return n;
    }
};
} // namespace ddm
