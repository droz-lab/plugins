// Les dossiers de samples de la personne : lus en arriere-plan, chaque fichier recoit une empreinte, une famille et une
// place sur la carte. Rien n'est copie : l'index garde des chemins et des mesures, sur cet ordinateur seulement.
// Une seule instance pour toutes les Drum Machine d'un meme processus (juce::SharedResourcePointer).
#pragma once

#include "moteur/Timbre.h"

#include <droz/bibliotheque.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <vector>

namespace ddm
{
/** Un fichier analyse. Jamais modifie apres sa creation. */
struct Echantillon : std::enable_shared_from_this<Echantillon>
{
    juce::String chemin, nom, racine, sous; // sous : premier sous-dossier dans la racine, "" = pose a la racine
    Machine famille = Machine::nb;          // nb = laisse de cote (boucle, trop long)
    float secondes = 0.0f;
    juce::int64 taille = 0, date = 0;
    timbre::Empreinte e {};
    std::array<int8_t, 96> onde {};         // creux et crete de 48 colonnes, -127 a 127
    float x = 0.0f, y = 0.0f;               // place voulue, avant d'ecarter les points qui se couvrent
    juce::String cle;                       // cleSous (racine, sous), pour les filtres
    uint32_t styles = 0;                    // lus dans les noms, sinon ceux du son d'usine le plus proche
    std::string pli;                        // nom et dossiers sans accents ni majuscules, pour la recherche
    void finir()
    {
        cle = cleSous (racine, sous);
        pli = droz::biblio::pli ((nom + " " + juce::File::createFileWithoutCheckingPath (racine).getFileName() + " " + sous).toStdString());
    }
    static juce::String cleSous (const juce::String& racine, const juce::String& sous) { return racine + "|" + sous; }
};
using EchantillonPtr = std::shared_ptr<const Echantillon>;

class Dossiers : private juce::Thread
{
public:
    struct Vue { EchantillonPtr s; float x, y; }; // place finale, 0 a 1
    struct Racine { juce::String chemin; bool absente = false; std::map<juce::String, int> sous; int nb = 0, ecartes = 0; };
    /** Une photo de la bibliotheque : ne change plus une fois publiee. */
    struct Liste
    {
        std::vector<Vue> v; // par chemin
        std::vector<Racine> racines;
        bool plein = false; // nbMax atteint : la suite est ignoree
        const Vue* trouver (const juce::String& chemin) const noexcept;
    };

    Dossiers();
    ~Dossiers() override;

    /** Lit l'index et verifie les dossiers, une fois ; ensuite, seulement si un autre plugin a change la liste. */
    void ouvrir();
    std::shared_ptr<const Liste> liste() const;
    /** Augmente a chaque publication et a chaque changement de filtre. */
    std::atomic<uint32_t> version { 1 };
    std::atomic<bool> enCours { false };
    std::atomic<int> faits { 0 }, aFaire { 0 };

    enum class Ajout { ok, deja, refuse };
    Ajout ajouter (const juce::File& dossier);
    void retirer (const juce::String& racine);
    void relire();

    static constexpr const char* usine = "usine";
    /** cle : `usine`, une racine, ou Echantillon::cleSous. */
    bool visible (const juce::String& cle) const;
    bool visible (const Echantillon& s) const { return filtre().voit (s); }
    /** Les dossiers caches a cet instant : pour filtrer des milliers de sons d'un coup. */
    struct Filtre
    {
        std::set<juce::String> caches;
        bool voit (const Echantillon& s) const { return caches.empty() || (caches.count (s.racine) == 0 && caches.count (s.cle) == 0); }
    };
    Filtre filtre() const;
    void montrer (const juce::String& cle, bool oui);
    /** Cette cle seule : tout le reste se cache. "" : tout revient. */
    void seulement (const juce::String& cle);

    /** Favoris (cles : Passage::cle), gardes sur cet ordinateur. Les presets portent leurs etoiles eux-memes. */
    std::set<juce::String> favoris() const;
    bool favori (const juce::String& cle) const;
    void aimer (const juce::String& cle, bool oui);

    static bool lisible (const juce::File& f) { return f.hasFileExtension ("wav;aif;aiff;flac;ogg;mp3"); }
    static constexpr const char* motifs = "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3";
    static constexpr int nbMax = 30000;
    static constexpr double secondesMax = 10.0;

    /** Famille lue dans un nom ; nb = le nom ne dit rien. `boucle` : le nom annonce une boucle. */
    static Machine familleDuNom (const juce::String& nom, bool& boucle);
    /** Lit et mesure un fichier. nullptr s'il est illisible. */
    static EchantillonPtr analyser (const juce::File& f, const juce::String& racine, juce::AudioFormatManager& formats);
    static juce::File dossierDonnees();

private:
    void run() override;
    void scanner();
    void publier (const std::map<juce::String, EchantillonPtr>& connus, const std::vector<juce::String>& racines, const std::set<juce::String>& absentes, size_t prevus);
    bool lireListe();   // verrou pris ; faux : fichier occupe, rien n'a change
    void ecrireListe(); // verrou pris
    /** Relit la liste si un autre plugin l'a changee, applique `f`, enregistre. Un seul processus a la fois. */
    void changer (const std::function<void()>& f);
    std::map<juce::String, EchantillonPtr> lireIndex() const;
    static void ecrireIndex (const std::map<juce::String, EchantillonPtr>& connus);

    mutable juce::CriticalSection verrou;
    std::vector<juce::String> racines;
    std::set<juce::String> caches, aimes;
    juce::Time dateListe;
    std::shared_ptr<const Liste> publiee = std::make_shared<Liste>();
    std::atomic<bool> demande { false }, plein { false };
    bool ouvert = false;
};
} // namespace ddm
