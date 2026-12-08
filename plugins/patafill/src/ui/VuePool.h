// Tableau des sons (page Fill) : une ligne par son du pool, ses reglages en colonnes, a la maniere d'une
// boite a rythmes : ecoute, nom et forme d'onde, tag, type, poids, enveloppe, pitch, filtre, transient,
// enveloppe de pitch, volume. Chaque reglage a une base et une plage de hasard tiree a chaque generation.
// Zone de depot pour WAV, AIFF, FLAC, MP3. L'editeur de coupes d'une boucle s'ouvre par-dessus le tableau.
#pragma once

#include "../PluginProcessor.h"
#include "Commun.h"

namespace pf::ui
{
class LigneSon;

/** Potard compact a deux valeurs : la base (glisser) et la plage de hasard autour d'elle (clic droit glisse,
    ou Alt + glisser), dessinee en anneau exterieur. Libelle sous le potard, remplace par la valeur au survol. */
class MiniPotard final : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Hasard { aucun, absolu, octaves, proportion };
    struct Def
    {
        const char* libelle;
        const char* aide;
        float mini, maxi, defaut, centre; // centre > 0 : echelle courbee (frequences, temps)
        const char* unite;
        int decimales;
        Hasard hasard;
        float hasardMax, hasardFacteur; // absolu : demi-largeur = hasard x facteur (unite de la valeur)
        float echelle = 1.0f;           // valeur rangee dans le son = valeur affichee x echelle (base et hasard)
    };

    explicit MiniPotard (const Def& d);
    void definir (float base, float hasard);
    void couleur (juce::Colour c) { teinte = c; repaint(); }
    bool enCours() const { return glisse != Mode::rien; }
    std::function<void (float base, float hasard)> change;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    static juce::String texte (const Def& d, float v);

private:
    enum class Mode { rien, base, hasard };
    float norm (float v) const { return plage.convertTo0to1 (juce::jlimit (def.mini, def.maxi, v)); }
    void bornesHasard (float& lo, float& hi) const;

    Def def;
    juce::NormalisableRange<float> plage;
    float base = 0.0f, hasard = 0.0f;
    float normDepart = 0.0f, hasardDepart = 0.0f;
    Mode glisse = Mode::rien;
    juce::Colour teinte { 0xffe3b341 };
};

/** Enveloppe de volume A / D / R dessinee et editable : glisser un point (attaque, decay, release) le deplace,
    clic droit glisse (ou Alt) regle sa plage de hasard. */
class VueEnveloppe final : public juce::Component, public juce::SettableTooltipClient
{
public:
    VueEnveloppe();
    void definir (const ReglagesSon& r);
    void couleur (juce::Colour c) { teinte = c; repaint(); }
    bool enCours() const { return point >= 0; }
    std::function<void (int point, float base, float hasard)> change; // point 0 = A, 1 = D, 2 = R

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

private:
    float xDe (int p, float v) const;
    void majAide();

    juce::NormalisableRange<float> plages[3];
    float bases[3] {}, hasards[3] {};
    int point = -1;
    bool modeHasard = false;
    float departBase = 0.0f, departHasard = 0.0f;
    juce::Colour teinte { 0xffe3b341 };
};

class VueOnde final : public juce::Component, public juce::SettableTooltipClient
{
public:
    VueOnde (PluginProcessor& p, Selection& s);
    void rafraichir();
    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

    juce::TextButton fermer { "Fermer" };

private:
    juce::Rectangle<int> zoneOnde() const;
    float xDe (int echantillon) const;
    int echantillonDe (float x) const;
    int coupeProche (float x) const;
    void calculerOnde();

    PluginProcessor& proc;
    Selection& selection;
    int index = -1, longueur = 0, genre = 0;
    juce::String nom;
    std::vector<float> mini, maxi;
    std::vector<int> coupes;
    int glisse = -1;
    bool modifie = false;

    juce::Slider sensibilite { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::TextButton redecouper { u8 ("Redécouper") };
};

class VuePool final : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    VuePool (PluginProcessor& p, Selection& s);
    ~VuePool() override;

    void rafraichir();
    void paint (juce::Graphics& g) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { survol = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { survol = false; repaint(); }

    /** Ouvre l'editeur de coupes de la boucle `index` par-dessus le tableau. */
    void ouvrirOnde (int index);
    /** Fait defiler le tableau jusqu'au son choisi. */
    void montrerSon (int index);

    std::function<void (const juce::String&)> message;

    /** Colonnes d'une ligne (x et largeur dans la ligne), partagees avec l'en-tete. */
    struct Colonnes
    {
        juce::Range<int> c[19];
    };
    static Colonnes colonnes (int largeur);

private:
    void reconstruire();

    PluginProcessor& proc;
    Selection& selection;
    juce::Viewport defilement;
    juce::Component liste;
    std::vector<std::unique_ptr<LigneSon>> lignes;
    VueOnde onde;
    juce::TextButton ajouter { u8 ("Ajouter") }, vider { u8 ("Vider") }, usine { u8 ("Kit usine") };
    std::unique_ptr<juce::FileChooser> choix;
    bool survol = false;
};
} // namespace pf::ui
