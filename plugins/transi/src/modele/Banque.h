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

/** Un son que l'on peut choisir : deja dans la banque (id), ou un fichier du dossier de samples, pas encore charge (fichier). */
struct Echantillon
{
    juce::String id;
    juce::File fichier;
    juce::String nom, famille;
    juce::String cle() const { return id.isNotEmpty() ? id : fichier.getFullPathName(); }
    bool operator== (const Echantillon& o) const { return cle() == o.cle(); }
};

class Banque
{
public:
    static constexpr double maxSecondes = 60.0;
    static constexpr int maxFichiers = 2000; // du dossier de samples

    Banque();
    /** Le son, decode au premier appel. Nul s'il n'existe pas ici. */
    SonPtr son (const juce::String& id);
    juce::String nomDe (const juce::String& id) const;

    struct Entree { juce::String id, nom, famille; int cle = -1; }; // cle : tonalite mesuree (0 = do), -1 = aucune
    static const std::vector<Entree>& usine();
    std::vector<Entree> charges() const;
    /** Tonalite d'un son : mesuree pour l'usine, lue a la fin du nom pour un fichier charge ("..._A", "Bb"). -1 = aucune. */
    int cleDe (const juce::String& id) const;
    static int cleUsine (const juce::String& id);
    int cleTirage (const Echantillon& s) const { return s.id.isNotEmpty() ? cleTirage (s.id) : cleDuFichier (s.nom); }
    static int cleDuFichier (const juce::String& nom);
    /** Pour les tirages : -2 si c'est un fichier charge dont le nom ne dit rien. */
    int cleTirage (const juce::String& id) const { const int k = cleDe (id); return k < 0 && id.startsWith ("perso-") ? -2 : k; }
    /** Duree d'un son, 0 s'il manque. Pour les gestes sur les blocs. */
    Durees durees() { return [this] (const juce::String& id) { const auto s = son (id); return s != nullptr ? s->secondes() : 0.0; }; }
    /** Le nom d'un fichier sans ce que l'export y ajoute : crochets, date et heure. */
    static juce::String nomPropre (juce::String nom);
    static int cleDansNom (const juce::String& nom);
    juce::StringArray tous() const; // usine puis charges
    /** Ou piochent les tirages : l'usine et les sons du projet, pas ceux qu'on a seulement parcourus. */
    juce::StringArray tirables (const juce::StringArray& duProjet) const;

    /** Charge un fichier audio. Renvoie son identifiant, ou vide avec le message d'erreur. */
    juce::String charger (const juce::File& f, juce::String& erreur);

    /** Lit un fichier sans le garder. Nul s'il est illisible, avec le message d'erreur. */
    SonPtr lire (const juce::File& f, juce::String& erreur);
    /** Tout ce qui se choisit : l'usine, le dossier de samples, puis les sons charges d'ailleurs. */
    std::vector<Echantillon> choix (const juce::File& dossier) const;
    /** Le dossier de samples sera relu au prochain choix(). */
    void relireDossier() { lu = false; }
    /** L'identifiant dans la banque, en chargeant le fichier s'il le faut. Vide si c'est illisible. */
    juce::String prendre (const Echantillon& e, juce::String& erreur) { return e.id.isNotEmpty() ? e.id : charger (e.fichier, erreur); }
    /** Le son pour la pre-ecoute : rien n'entre dans la banque. */
    SonPtr apercu (const Echantillon& e, juce::String& erreur);
    /** Sa petite waveform, si elle est deja calculee ; sinon vide. calculer : la fait maintenant, sans garder l'audio. */
    static constexpr int nbCretes = 150;
    std::vector<float> cretes (const Echantillon& e, bool calculer);
    /** D'ou vient un son charge, s'il est dans le dossier. */
    juce::String fichierDe (const juce::String& id) const;

    /** Sons charges qui servent encore, en FLAC dans l'arbre du projet. */
    juce::ValueTree versArbre (const juce::StringArray& utiles) const;
    void depuisArbre (const juce::ValueTree& t);

private:
    mutable bool lu = false; // fil message, comme les trois suivants
    mutable juce::File luDans;
    mutable juce::Array<juce::File> fichiers; // du dossier de samples : un gros dossier ne se parcourt pas a chaque clic
    static std::shared_ptr<Son> fabriquer (const juce::String& id, const juce::String& nom, juce::AudioBuffer<float>&& a, double sr);
    SonPtr usineSeule (const juce::String& id);
    std::map<juce::String, std::vector<float>> petites; // cle d'un Echantillon -> waveform
    std::map<juce::String, juce::String> origines;      // id -> chemin
    SonPtr ranger (const juce::String& id, const juce::String& nom, juce::AudioBuffer<float>&& a, double sr);
    juce::AudioFormatManager formats;
    mutable juce::CriticalSection verrou;
    std::map<juce::String, SonPtr> sons;
    mutable std::map<juce::String, juce::String> flacs; // deja en texte : une sauvegarde de projet n'attend pas
};
} // namespace transi
