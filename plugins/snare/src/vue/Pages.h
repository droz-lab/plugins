// Droz Snare : les pages sous le visuel (Layer, Master, Jeu, Bibliotheque) et le panneau Details de SYNTH.
// Chaque page : 8 reglages au plus, une rangee de boutons au-dessus.
#pragma once

#include "vue/Commun.h"

namespace snare::vue
{
using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

/** Un potard relie a un parametre, rebranchable (le layer choisi change). */
struct Potard
{
    Potard (const juce::String& nom, const juce::String& aide, const juce::String& suffixe = {}) : knob (nom, aide, suffixe) {}
    void relier (juce::AudioProcessorValueTreeState& s, const juce::String& id)
    {
        att.reset();
        if (s.getParameter (id) != nullptr)
            att = std::make_unique<SliderAtt> (s, id, knob.slider);
    }
    droz::ui::Knob knob;
    std::unique_ptr<SliderAtt> att;
};

/** Interrupteur relie a un parametre (liste a deux choix). */
struct Inter
{
    Inter (const juce::String& texte, const juce::String& aide) : bouton (texte)
    {
        bouton.setClickingTogglesState (true);
        bouton.setTooltip (aide);
    }
    void relier (juce::AudioProcessorValueTreeState& s, const juce::String& id)
    {
        att.reset();
        if (s.getParameter (id) != nullptr)
            att = std::make_unique<ButtonAtt> (s, id, bouton);
    }
    juce::TextButton bouton;
    std::unique_ptr<ButtonAtt> att;
};

//==============================================================================
class PageLayer : public juce::Component
{
public:
    explicit PageLayer (Contexte& c);
    void majLayer();
    void majEtat();
    void resized() override;
    std::function<void()> basculerDetails;
    juce::TextButton details { fr ("Détails") };

private:
    Contexte& ctx;
    Inter on { "On", fr ("Allume ou éteint ce layer (éteint : il ne joue plus, ses réglages restent).") },
        mute { "Mute", fr ("Coupe ce layer.") }, solo { "Solo", fr ("N'écoute que les layers en solo.") },
        inv { fr ("Ø"), fr ("Inverse la polarité de ce layer.") },
        key { "Key", fr ("Keytrack : la note jouée change le pitch (référence : do 3, note 60).") },
        envp { "Pitch", fr ("Allume l'enveloppe de pitch de ce layer (onglet Pitch du visuel).") };
    juce::TextButton aligner { "Aligner" };
    Icone prec { Icone::Forme::precedent, fr ("Sample précédent du même dossier") },
        suiv { Icone::Forme::suivant, fr ("Sample suivant du même dossier") };
    juce::ComboBox role;
    std::unique_ptr<ComboAtt> roleAtt;
    juce::Label nom;
    std::vector<std::unique_ptr<Potard>> potards;
};

//==============================================================================
class PanneauDetails : public juce::Component
{
public:
    explicit PanneauDetails (Contexte& c);
    void paint (juce::Graphics& g) override;
    void resized() override;
    std::function<void()> fermer;

private:
    struct Ligne
    {
        juce::Slider s[4];
        std::unique_ptr<SliderAtt> a[4];
    };
    Contexte& ctx;
    Ligne lignes[nbHarmoniques];
    juce::Slider fin, decal, reso;
    std::unique_ptr<SliderAtt> finA, decalA, resoA;
    juce::TextButton ok { "Fermer" };
};

//==============================================================================
class PageMaster : public juce::Component
{
public:
    explicit PageMaster (Contexte& c);
    void majEtat();
    void resized() override;
    void paint (juce::Graphics& g) override;

private:
    void choisirModule (int m);
    Contexte& ctx;
    int module = 0;
    juce::TextButton choix[7];
    Inter allume { fr ("Allumé"), fr ("Allume ou éteint ce module de la chaîne master.") };
    juce::ComboBox mode;
    std::unique_ptr<ComboAtt> modeAtt;
    std::vector<std::unique_ptr<Potard>> potards;
};

//==============================================================================
class PageJeu : public juce::Component
{
public:
    explicit PageJeu (Contexte& c);
    void majLayer();
    void majEtat();
    void resized() override;

private:
    Contexte& ctx;
    Inter expr { "Expressive", fr ("Vélocité expressive : frappé fort = plus d'attaque et un son plus ouvert, doux = plus sourd.") },
        queues { "Queues", fr ("Laisse les queues des coups se superposer au lieu de couper le coup précédent.") };
    juce::ComboBox hasard, reference;
    juce::Slider doseHasard { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::Label doseTexte;
    std::vector<std::unique_ptr<Potard>> potards;
};

//==============================================================================
class PageBibliotheque : public juce::Component, private juce::ListBoxModel
{
public:
    explicit PageBibliotheque (Contexte& c);
    void rafraichir();
    void resized() override;
    void paint (juce::Graphics& g) override;

private:
    int getNumRows() override { return liste.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent& e) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent& e) override;
    juce::var getDragSourceDescription (const juce::SparseSet<int>& rows) override;
    juce::String getTooltipForRow (int row) override;

    Contexte& ctx;
    juce::TextEditor recherche;
    juce::TextButton favoris { "Favoris" }, ajouter { "Ajouter un dossier" }, usine { fr ("Dossier Usine") },
        relire { "Relire" }, charger { fr ("Charger dans le layer") };
    juce::ListBox boite { {}, this };
    juce::Array<Entree> liste;
    std::unique_ptr<juce::FileChooser> choix;
};
} // namespace snare::vue
