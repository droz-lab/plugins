// La bibliotheque visuelle (0.8, Zomban) : des patterns ou des kits en cartes, par style, avec favoris, dossiers et masques.
// Elle s'ouvre par-dessus les pages. Ce qu'on y choisit arrive a la bascule, comme une memoire.
#pragma once

#include "../Sequenceur.h"
#include "Outils.h"

#include <set>

namespace ddm::ui
{
/** Le nom d'une idee du generateur : toujours le meme pour la meme idee. */
juce::String nomIdee (int style, uint32_t graine);

/** Ce que la main a range : dossiers, masques, noms donnes, derniers joues. Un petit fichier par sorte de carte, commun aux
    Drum Machine ouvertes. Fil des messages. Les favoris sont ceux de la bibliotheque de sons (Dossiers). */
class Rangement
{
public:
    explicit Rangement (const juce::String& fichier) : nom (fichier) {}
    juce::StringArray dossiers, derniers;
    std::map<juce::String, juce::String> dans, noms; // cle de carte : dossier, nom donne
    std::set<juce::String> masques;
    /** Relit le fichier s'il a change. */
    void lire();
    /** Relit, change, ecrit. Faux : le disque refuse. */
    bool changer (const std::function<void (Rangement&)>& f);

private:
    juce::String nom;
    juce::Time vu;
};

/** Joue une mesure ou deux d'un pattern quand l'hote est arrete. */
class Apercu final : private juce::HighResolutionTimer
{
public:
    explicit Apercu (PluginProcessor& proc) : p (proc) {}
    ~Apercu() override { arreter(); }
    void jouer (const SeqProcessor::PhraseKit& k, double bpm);
    void arreter() { stopTimer(); enCours = false; }
    bool joue() const noexcept { return enCours; }

private:
    void hiResTimerCallback() override;
    PluginProcessor& p;
    SeqProcessor::PhraseKit kit;
    int pas = 0;
    std::atomic<bool> enCours { false };
};

class Cartes final : public juce::Component, public juce::TooltipClient, private juce::ScrollBar::Listener
{
public:
    explicit Cartes (Contexte&);
    void ouvrir (bool kits, uint32_t roles = 0);
    void fermer();
    void tic();
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
    juce::String getTooltip() override;

    // Le pattern en cours, pour la carte de la page Sequences
    juce::String nomEnCours() const;
    bool aimeEnCours() const;
    void aimerEnCours();
    void voisin (int sens);

    // Pour les tests et les captures
    struct Carte
    {
        juce::String cle, nom, groupe, famille, detail;
        int energie = 3, style = -1;
        uint32_t graine = 1;
        const usine::Kit* kit = nullptr;
        std::shared_ptr<const droz::biblio::Preset> preset; // a moi
    };
    const std::vector<Carte>& visibles() const noexcept { return vues; }
    void choisir (const juce::String& cle) { choisie = cle; repaint(); }
    void charger (const Carte&);
    enum class Genre { tout, favoris, derniers, miens, dossier, famille, groupe, masques };
    void montrer (Genre g, const juce::String& nom = {});
    bool rangerEnCours (const juce::String& nom);
    void deplacer (const juce::String& cle, const juce::String& dossier);
    void masquer (const juce::String& cle, bool oui);
    Rangement& rangement() noexcept { return modeKits ? rKits : rPatterns; }

private:
    struct Zone { juce::Rectangle<int> r; std::function<void()> f; juce::String aide; };
    void relire();
    void filtrer();
    void ajouterIdee (int style, uint32_t graine, int energie);
    const Carte* trouver (const juce::String& cle) const;
    juce::String cleEnCours() const;
    SeqProcessor::PhraseKit phrase (const Carte&) const;
    const droz::reperes::Miniature& miniature (const Carte&);
    bool aime (const Carte& q) const { return c.p.dossiers->favori (q.cle); }
    void menuDossier (const juce::String& cle);
    void menuCarte (const juce::String& cle);
    void demander (juce::Rectangle<int> ou, const juce::String& depart, std::function<void (juce::String)> f);
    void renommer (const juce::String& cle, const juce::String& nom);
    void dupliquer (const Carte&);
    void supprimer (const Carte&);
    void ecouter (const Carte&);
    void noterDernier (const juce::String& cle);
    void zone (juce::Rectangle<int> r, std::function<void()> f, const juce::String& aide = {}) { zones.push_back ({ r, std::move (f), aide }); }
    bool sous (juce::Rectangle<int> r) const { return isMouseOver (true) && r.contains (getMouseXYRelative()); }
    void bouton (juce::Graphics&, juce::Rectangle<int>, const juce::String& texte, bool allume, std::function<void()> f, const juce::String& aide, int repere = -1, juce::Colour teinte = couleurs::accent);
    void peindreGauche (juce::Graphics&);
    void peindreCartes (juce::Graphics&);
    void peindreDroite (juce::Graphics&);
    void peindreDessin (juce::Graphics&, juce::Rectangle<float>, const Carte&);
    void scrollBarMoved (juce::ScrollBar*, double) override { repaint(); }

    static constexpr int xCentre = 244, largeurDroite = 330, haut = 56, largeurCarte = 197, hauteurCarte = 120, ecartCarte = 10;
    juce::Rectangle<int> zGauche() const { return { 12, haut, 214, getHeight() - haut - 12 }; }
    juce::Rectangle<int> zCentre() const { return { xCentre, haut, getWidth() - xCentre - largeurDroite - 34, getHeight() - haut - 12 }; }
    juce::Rectangle<int> zDroite() const { return { getWidth() - largeurDroite - 12, haut, largeurDroite, getHeight() - haut - 12 }; }

    Contexte& c;
    Rangement rPatterns { "patterns.xml" }, rKits { "kits.xml" };
    Apercu apercu;
    bool modeKits = false;
    std::vector<Carte> toutes, vues;
    std::map<juce::String, int> totaux; // par groupe, avant les filtres
    std::map<int, int> plus;            // par style : idees de plus demandees
    Genre genre = Genre::famille;
    juce::String quoi, choisie;
    std::set<juce::String> plies, ouvertes;
    uint32_t energies = 0;
    bool seulFavoris = false;
    juce::TextEditor recherche;
    juce::ScrollBar barre { true }, barreGauche { true };
    droz::reperes::ChoixRoles roles;
    std::vector<Zone> zones;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> rectsCartes, rectsDossiers;
    juce::String tenue, visee; // la carte tenue, le dossier vise
    bool enMain = false;
    std::map<juce::String, droz::reperes::Miniature> dessins;
    uint32_t versionKitVue = 0, versionFavoris = 0;
    int budget = 0;
    bool manque = false;
    int compteur = 0;
    juce::Rectangle<int> zRoles;
    std::unique_ptr<juce::TextEditor> champ;
};
} // namespace ddm::ui
