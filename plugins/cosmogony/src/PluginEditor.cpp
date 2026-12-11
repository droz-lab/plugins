#include "PluginEditor.h"

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p)
{
    struct Reglage { const char* id; const char* nom; const char* aide; const char* suffixe; };
    static const Reglage reglages[nombre] = {
        { "energie", "Énergie", "Densité, ouverture et niveau de tous les générateurs qui écoutent (sauf pistes verrouillées).", " %" },
        { "tonique", "Tonique", "La tonalité de tout le live, appliquée à la quantification choisie.", "" },
        { "mode", "Mode", "La couleur de la gamme suivie par les générateurs.", "" },
        { "transposition", "Transposition", "Tout le live monte ou descend d'un geste, en demi-tons.", " dt" },
        { "quantification", "Quantification", "Quand un ordre armé tombe : tout de suite, au temps, à la mesure, en fin de grille ou de cycle.", "" },
        { "montee", "Montée", "Longueur de la montée avant l'impact d'un drop, en mesures.", " mes" },
        { "respiration", "Respiration", "Le vide juste avant l'impact.", "" },
        { "intensite", "Intensité", "Force du drop : 1 très léger, 3 naturel, 5 abusé.", "" },
    };
    for (int i = 0; i < nombre; ++i)
    {
        const auto& r = reglages[i];
        knobs[(size_t) i] = std::make_unique<droz::ui::Knob> (juce::String::fromUTF8 (r.nom),
            juce::String::fromUTF8 (r.aide) + juce::String::fromUTF8 (" Double-clic : valeur par défaut."), r.suffixe);
        attachments[(size_t) i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, r.id, knobs[(size_t) i]->slider);
        addAndMakeVisible (*knobs[(size_t) i]);
    }

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (480, 300, 1600, 1200);
    setSize (width, height);
    ready = true;
}

PluginEditor::~PluginEditor()
{
    setLookAndFeel (nullptr);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);

    // Texte accentue : toujours passer par fromUTF8, jamais une chaine brute dans juce::String.
    auto name = juce::String::fromUTF8 ("Droz Cosmogony");
    if (name.startsWithIgnoreCase ("droz "))
        name = name.substring (5);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), name, JucePlugin_VersionString);
    // Pied : la description de plugin.json. A remplacer par un etat utile (tempo, aide) quand le plugin en a un.
    droz::ui::drawFooter (g, area, juce::String::fromUTF8 (JucePlugin_Desc));
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }

    namespace m = droz::ui::metrics;
    auto area = getLocalBounds();
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area = area.reduced (m::margin);
    // Deux rangees de quatre potards.
    const int largeur = area.getWidth() / 4, hauteur = area.getHeight() / 2;
    for (int i = 0; i < nombre; ++i)
    {
        juce::Rectangle<int> cellule (area.getX() + (i % 4) * largeur, area.getY() + (i / 4) * hauteur, largeur, hauteur);
        knobs[(size_t) i]->setBounds (cellule.withSizeKeepingCentre (juce::jmin (largeur, m::knobWidth), juce::jmin (hauteur, m::knobHeight)));
    }
}
