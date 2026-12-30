#pragma once

// Les sons des lanes sample et granulaire : ceux d'usine (dans le binaire) et ceux charges par la personne, gardes dans le projet.
// Fil message, ou chargement d'un projet. Un son charge ne change plus jamais : le moteur le lit sans verrou.

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>
#include <functional>
#include <map>
#include <memory>
#include <vector>

namespace transi
{
using Durees = std::function<double (const juce::String& id)>;
struct Son
{
    juce::String id, nom;
    juce::AudioBuffer<float> audio; // toujours stereo
    double sr = 44100.0;
    std::vector<float> cretes;      // 600 valeurs 0..1, pour l'ecran
    std::vector<float> fines;       // pareil, une toutes les 3 ms, pour la lane audio
    std::vector<float> mono;        // pour caler les grains de lecture
    int longueur() const noexcept { return audio.getNumSamples(); }
    double secondes() const noexcept { return longueur() / sr; }
    /** La plus forte crete entre deux places du sample (0..1). */
    float crete (double a, double b) const noexcept;
};
using SonPtr = std::shared_ptr<const Son>;

class Banque
{
public:
    static constexpr double maxSecondes = 60.0;

    Banque();
    /** Le son, decode au premier appel. Nul s'il n'existe pas ici. */
    SonPtr son (const juce::String& id);
    juce::String nomDe (const juce::String& id) const;

    struct Entree { juce::String id, nom, famille; int cle = -1; }; // cle : tonalite mesuree (0 = do), -1 = aucune
    static const std::vector<Entree>& usine();
    std::vector<Entree> charges() const;
    /** Tonalite d'un son : mesuree pour l'usine, lue a la fin du nom pour un fichier charge ("..._A", "Bb"). -1 = aucune. */
    int cleDe (const juce::String& id) const;
    /** Duree d'un son, 0 s'il manque. Pour les gestes sur les blocs. */
    Durees durees() { return [this] (const juce::String& id) { const auto s = son (id); return s != nullptr ? s->secondes() : 0.0; }; }
    /** Le nom d'un fichier sans ce que l'export y ajoute : crochets, date et heure. */
    static juce::String nomPropre (juce::String nom);
    static int cleDansNom (const juce::String& nom);
    juce::StringArray tous() const; // usine puis charges

    /** Charge un fichier audio. Renvoie son identifiant, ou vide avec le message d'erreur. */
    juce::String charger (const juce::File& f, juce::String& erreur);

    /** Sons charges qui servent encore, en FLAC dans l'arbre du projet. */
    juce::ValueTree versArbre (const juce::StringArray& utiles) const;
    void depuisArbre (const juce::ValueTree& t);

private:
    SonPtr ranger (const juce::String& id, const juce::String& nom, juce::AudioBuffer<float>&& a, double sr);
    juce::AudioFormatManager formats;
    mutable juce::CriticalSection verrou;
    std::map<juce::String, SonPtr> sons;
    mutable std::map<juce::String, juce::String> flacs; // deja en texte : une sauvegarde de projet n'attend pas
};
} // namespace transi
