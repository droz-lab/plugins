// Droz Riff : les petites pieces de l'ecran. Potard qu'une courbe peut piloter, choix en grille, bouton a tenir, vue reduite du motif.
#pragma once

#include "../PluginProcessor.h"

#include <droz/bibliotheque.h>
#include <droz/boutons.h>
#include <droz/controles.h>
#include <droz/icones.h>
#include <droz/ui.h>

/** Ce que toutes les pages partagent : le motif affiche, et la courbe en cours d'assignation. */
struct Partage
{
    PluginProcessor& proc;
    PluginProcessor::Vue vue;
    bool assigne = false;      // chaque clic sur un potard le relie a `courbe`
    int courbe = 0;            // la courbe choisie
    std::function<void()> ouvrirCourbes, changer; // aller a l'onglet Courbes ; tout redessiner
    std::function<void (int param, juce::Component&)> detail; // la petite fenetre d'une courbe, a cote du potard
};

juce::Colour couleurCourbe (int i);
/** « Cutoff 1 », « Reverb Decay » : le nom d'un reglage hors de sa page. */
juce::String nomReglage (int param);

/** Un potard. Clic droit : les courbes. Un point de couleur : une courbe le fait bouger, un clic dessus la montre.
    En ligne : le nom, la valeur et un trait fin ; c'est la forme des reglages qui se prennent deja sur le dessin. */
class Pot final : public juce::Component, public juce::DragAndDropTarget
{
public:
    static constexpr int l = 72, h = 86;
    Pot (Partage&, int parametre, const char* nom, bool enLigne = false);
    static constexpr int hLigne = 20;
    void suivre();
    void nommer (const juce::String& n);
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { if (ligne) repaint(); }
    void mouseExit (const juce::MouseEvent&) override { if (ligne) repaint(); }
    bool isInterestedInDragSource (const SourceDetails& d) override { return courbable && d.description.isInt(); }
    void itemDragEnter (const SourceDetails&) override { vise = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { vise = false; repaint(); }
    void itemDropped (const SourceDetails&) override;
    const int param;
    juce::Colour teinte { droz::ui::colours::accent }; // du trait, en ligne

private:
    void menu();
    juce::Rectangle<float> rond() const;
    juce::Rectangle<float> pastille() const;
    Partage& ctx;
    juce::String nom;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::AudioProcessorValueTreeState::SliderAttachment lien;
    const bool courbable, ligne;
    void peindreLigne (juce::Graphics&);
    bool vise = false, armee = false;
    int courbe = -1;
    float bas = 0, haut = 0, vu = -1; // la course : autour du potard, et elle le suit
};

/** La part d'un coeur que prend le plugin, en bas a droite, comme dans Droz Transi. */
class JaugeCpu final : public juce::Component, public juce::SettableTooltipClient
{
public:
    JaugeCpu();
    void paint (juce::Graphics&) override;
    void montrer (int pourCent);

private:
    int cpu = 0;
};

/** Un choix a plusieurs valeurs, en boutons ranges par lignes. */
class GrilleChoix final : public juce::Component
{
public:
    GrilleChoix (PluginProcessor&, int parametre, std::initializer_list<int> parLigne, const juce::StringArray& noms = {}, const juce::StringArray& bulles = {});
    void resized() override;

private:
    std::vector<int> lignes;
    juce::OwnedArray<juce::TextButton> boutons;
    juce::ParameterAttachment lien;
};

/** Un menu deroulant avec son nom au-dessus. */
class Choix final : public juce::Component
{
public:
    Choix (PluginProcessor&, int parametre, const char* nom);
    void paint (juce::Graphics&) override;
    void resized() override { boite.setBounds (getLocalBounds().withTrimmedTop (nom.isEmpty() ? 0 : 14)); }
    struct Boite final : juce::ComboBox
    {
        std::function<void()> avant; // pour Annuler
        void showPopup() override
        {
            avant();
            juce::ComboBox::showPopup();
        }
    } boite;

private:
    juce::String nom;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment lien;
};

/** Une case ou un bouton relie a un parametre oui / non. */
template <typename Bouton>
class Bascule final : public Bouton
{
public:
    Bascule (PluginProcessor& p, int param, const juce::String& texte) : lien (p.apvts, riff::table()[(size_t) param].id, *this)
    {
        this->setButtonText (texte);
        this->setClickingTogglesState (true);
        this->setTooltip (riff::table()[(size_t) param].bulle);
        this->setWantsKeyboardFocus (false);
        avant = [&p, param] { p.retenirGeste (param); };
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        avant();
        Bouton::mouseDown (e);
    }

private:
    std::function<void()> avant;
    juce::AudioProcessorValueTreeState::ButtonAttachment lien;
};

/** A quels sons un effet s'applique : un bouton par son, sur un meme choix « Son 1, Son 2, Les deux ». Il en reste toujours un. */
class DeuxSons final : public juce::Component
{
public:
    DeuxSons (PluginProcessor&, int parametre);
    void resized() override;

private:
    int voulu = 2;
    std::array<juce::TextButton, 2> b;
    juce::ParameterAttachment lien;
};

/** Allume ou eteint une sequence ; une sequence vide se compose en s'allumant. */
class BoutonSequence final : public juce::TextButton
{
public:
    BoutonSequence (PluginProcessor& p, int seq) : juce::TextButton (juce::String::fromUTF8 ("Séq. ") + juce::String (seq + 1)), lien (p.parametre (riff::parSon (seq, riff::sOn)), [this] (float v) { setToggleState (v > 0.5f, juce::dontSendNotification); })
    {
        setTooltip (juce::String::fromUTF8 (seq == 0 ? "Allume ou éteint cette séquence. Éteinte, elle ne coûte rien au processeur."
                                                     : "Allume ou éteint cette séquence. Éteinte, elle ne coûte rien. Si elle est vide, l'allumer en compose une contre la première."));
        setWantsKeyboardFocus (false);
        onClick = [&p, seq] { p.allumer (seq, p.valeur (riff::parSon (seq, riff::sOn)) < 0.5f); };
        lien.sendInitialUpdate();
    }

private:
    juce::ParameterAttachment lien;
};

/** L'interrupteur d'un effet ou d'un EQ. */
class Interrupteur final : public juce::ToggleButton
{
public:
    Interrupteur() { setClickingTogglesState (true); setWantsKeyboardFocus (false); }
    std::function<void()> avant; // pour Annuler
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (avant != nullptr)
            avant();
        juce::ToggleButton::mouseDown (e);
    }
    juce::Colour couleur { droz::ui::colours::accent };
    void paintButton (juce::Graphics&, bool, bool) override;
};

/** A tenir : vrai tant que la souris appuie. Clic droit : reste enfonce, ou se relache. */
class Tenu final : public juce::TextButton
{
public:
    Tenu (PluginProcessor&, int param, const juce::String& nom, const juce::String& dessous);
    ~Tenu() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void paintButton (juce::Graphics&, bool, bool) override;
    void suivre();

private:
    PluginProcessor& proc;
    const int param;
    juce::String dessous;
    bool tenu = false;
};

/** Le cadenas : le de n'y touche pas. */
class Cadenas final : public juce::Button
{
public:
    Cadenas();
    void paintButton (juce::Graphics&, bool, bool) override;
};

/** Une ou deux sequences en tout petit. */
void dessinerMini (juce::Graphics&, juce::Rectangle<float>, const riff::Voie&, int pas, float alpha = 1.0f, bool gris = false);

/** Demande un nom, puis appelle f. */
void demanderNom (juce::Component& parent, const juce::String& titre, const juce::String& depart, std::function<void (const juce::String&)> f);

/** Le menu d'une famille de presets : ceux d'usine, les siens, enregistrer, supprimer. */
struct MenuPresets
{
    juce::String titre, format;
    droz::biblio::Type type = droz::biblio::Type::sons;
    std::string sousCat;
    juce::StringArray usine;
    std::function<void (int)> choisirUsine;
    std::function<juce::String()> ecrire;
    std::function<void (const juce::String& texte, const juce::String& nom)> lire;
    juce::StringArray genres; // un par preset d'usine, ou vide
};
void montrerPresets (juce::Component& cible, juce::Component& parent, const MenuPresets&, const juce::String& actuel);
