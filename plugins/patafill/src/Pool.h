// Pool de samples, cote interface (fil des messages) : fichiers, tranches, tags, poids, reglages par son.
// Le fil audio ne lit jamais ce modele : il lit une photo immuable (DonneesPool) publiee a chaque changement.
#pragma once

#include "moteur/DonneesPool.h"
#include "moteur/Types.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>

#include <memory>
#include <vector>

namespace pf
{
enum class Genre { oneShot = 0, boucle, tranche };

struct Source
{
    juce::String id;
    juce::String nom;
    std::shared_ptr<juce::AudioBuffer<float>> audio;
    double sr = 48000.0;
    int usine = -1;          // index du kit d'usine (resynthetise au chargement), -1 = fichier
    juce::MemoryBlock flac;  // audio compresse pour l'etat (vide pour l'usine)
};

struct Son
{
    int uid = 0; // identifiant stable pendant la session (sert au remap des index)
    juce::String nom;
    juce::String source; // id de la Source
    Genre genre = Genre::oneShot;
    int debut = 0, fin = 0; // region dans la source
    Tag tag = Tag::perc;
    float poids = 0.5f; // 0..1 ; 50 % par defaut : on peut monter un son prefere sans baisser les autres
    bool exclu = false;
    float fonduDebut = 0.0f, fonduFin = 0.0f; // ms
    float hauteur = 0.0f;
    ReglagesSon reglages;
    // Boucles : sensibilite de la decoupe et points de coupe (relatifs a `debut`).
    float sensibilite = 0.5f;
    std::vector<int> coupes;
};

/** Audio d'un son du kit d'usine (ressources compilees). */
bool lireUsine (int index, juce::AudioBuffer<float>& out, double& sr);

class Pool
{
public:
    static constexpr int maxNbSons = maxSons;
    static constexpr double maxSecondesTotal = 120.0;
    static constexpr double maxSecondesFichier = 30.0;

    Pool();

    /** Remap des index apres une operation : ancien index -> nouvel index (-1 = retire). */
    using Remap = std::vector<int>;

    /** Ajoute un fichier. Renvoie un message d'erreur (vide si tout va bien). */
    juce::String ajouterFichier (const juce::File& fichier, Remap& remap);
    /** Ajoute de l'audio deja decode (tests, glisser depuis la memoire). */
    juce::String ajouterAudio (const juce::String& nom, const juce::AudioBuffer<float>& audio, double sr, Remap& remap);
    void ajouterUsine();
    /** Un seul son du kit d'usine (explorateur). Faux s'il est deja la ou si le pool est plein. */
    bool ajouterUsine (int index);
    /** Vrai si le son d'usine `index` est dans le pool. */
    bool aUsine (int index) const;
    void supprimer (int index, Remap& remap);
    void vider (Remap& remap);

    /** One-shot <-> boucle. Une boucle est redecoupee sur ses transitoires. */
    void changerGenre (int index, Genre g, Remap& remap);
    /** Decoupe une boucle sur ses transitoires (sensibilite 0..1). */
    void redecouper (int index, float sensibilite, Remap& remap);
    /** Remplace les coupes d'une boucle (edition a la main) et refait ses tranches. */
    void appliquerCoupes (int index, std::vector<int> coupes, Remap& remap);
    /** Coupes qu'une sensibilite donnerait, sans rien changer (apercu en direct de l'editeur de decoupe). */
    std::vector<int> coupesPour (int index, float sensibilite) const;

    double secondesTotal() const;
    int nb() const { return static_cast<int> (sons.size()); }
    const Son& son (int i) const { return sons[static_cast<size_t> (i)]; }
    Son& son (int i) { return sons[static_cast<size_t> (i)]; }
    const Source* source (const juce::String& id) const;

    /** Types que la generation peut tirer (un bit par tag ; les cases de la page Pool). */
    std::uint8_t typesGen = tousLesTypes;
    /** Temoin Fade All de la page Pool : derniers fondus donnes a tous les sons (ms). */
    float fadeTousDebut = 0.0f, fadeTousFin = 0.0f;

    /** Photo pour le fil audio. */
    std::shared_ptr<DonneesPool> photo() const;

    /** Etat : avecAudio = false garde seulement les reglages (presets sans pool). */
    juce::ValueTree enregistrer (bool avecAudio) const;
    void charger (const juce::ValueTree& v, Remap& remap);
    /** Preset sans pool : applique les reglages aux sons de meme nom. */
    void appliquerReglagesParNom (const juce::ValueTree& v);

    static juce::ValueTree reglagesEnArbre (const ReglagesSon& r);
    static ReglagesSon reglagesDepuis (const juce::ValueTree& v);

private:
    void analyserSon (Son& s) const;
    void refaireTranches (int indexBoucle, Remap& remap);
    juce::String nouvelId() const;
    std::vector<float> mono (const Son& s) const;
    std::vector<int> uids() const;
    Remap remapDepuis (const std::vector<int>& anciens) const;
    int nouvelUid() { return ++dernierUid; }

    std::vector<Son> sons;
    std::vector<Source> sources;
    juce::AudioFormatManager formats;
    int dernierUid = 0;
};
} // namespace pf
