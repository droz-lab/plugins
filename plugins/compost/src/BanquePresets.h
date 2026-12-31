#pragma once

#include <droz/ui.h>

#include <functional>
#include <vector>

/** Etape EB (Fx, 31/12/2026 : « une symetrie dans le menu des presets, ainsi qu'une amelioration de son interface ») : tous
    les presets d'un coup d'oeil, dans un panneau centre sous le titre. Une colonne par famille : la plus fournie au milieu,
    sur deux colonnes, les autres de part et d'autre, de la plus grande a la plus petite. Dessous, les presets de
    l'utilisateur, centres, puis Sauver, Renommer, Dossier. Un clic pose le preset et laisse le panneau ouvert (on compare en
    ecoutant) ; un double-clic, Echap ou un clic ailleurs le ferme. Clavier : les fleches se deplacent, Entree pose. */
class BanquePresets final : public juce::Component, public juce::TooltipClient
{
public:
    struct Article
    {
        int id = 0;
        juce::String nom, detail, aide; // le detail : le tempo conseille, a droite
        bool coche = false, actif = true;
    };
    struct Groupe
    {
        juce::String nom;
        std::vector<Article> articles;
    };
    struct Liste
    {
        juce::String titre;          // la voix, quand le panneau choisit pour une seule ; vide : le morceau
        std::vector<Groupe> groupes; // les familles, dans l'ordre de la banque
        std::vector<Article> miens;
        bool avecMiens = false, renommable = false;
    };

    BanquePresets();
    std::function<void (int)> choisir;      // l'id de l'article clique
    std::function<void()> fermer;
    juce::TextButton sauver, renommer, dossier;

    void montrer (Liste); // la taille suit (largeurVoulue, hauteurVoulue)
    int largeurVoulue() const noexcept { return largeur; }
    int hauteurVoulue() const noexcept { return hauteur; }
    const Liste& liste() const noexcept { return donnees; }
    juce::Rectangle<int> zoneDe (int id) const; // la case d'un article (vide : il ne se voit pas)
    juce::Rectangle<int> zoneDuGroupe (int k) const { return cadres[static_cast<size_t> (k)]; } // ses colonnes (tests)

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
    juce::String getTooltip() override;

private:
    struct Case
    {
        Article article;
        juce::Rectangle<int> zone;
    };
    void disposer();
    int caseA (juce::Point<int>) const;

    Liste donnees;
    std::vector<Case> cases;
    std::vector<juce::Rectangle<int>> cadres; // par groupe, titre compris
    int largeur = 0, hauteur = 0, survolee = -1, visee = -1; // visee : la case du clavier
    int premiereLigne = 0, lignesMiens = 0;                  // la molette fait defiler les presets de l'utilisateur
    int yMiens = 0, yPied = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BanquePresets)
};
