#include "vue/Presets.h"

namespace snare::vue
{
using namespace droz::ui;

PanneauPresets::PanneauPresets (Contexte& c) : ctx (c)
{
    const auto& noms = ModeleSnare::categoriesPresets();
    for (int i = 0; i < 5; ++i)
    {
        auto& b = categories[i];
        b.setButtonText (noms[i]);
        b.setClickingTogglesState (false);
        b.setTooltip (i < 4 ? fr ("Presets de la catégorie ") + noms[i] + fr (" (ceux d'usine, puis les vôtres)")
                            : fr ("Vos presets rangés hors catégorie"));
        b.onClick = [this, i] { choisirCategorie (i); };
        addAndMakeVisible (b);
    }
    boite.setRowHeight (24);
    boite.setColour (juce::ListBox::backgroundColourId, colours::background);
    boite.setColour (juce::ListBox::outlineColourId, colours::line);
    boite.setOutlineThickness (1);
    boite.setTooltip (fr ("Un clic : charger le preset (le panneau reste ouvert pour comparer). Échap : fermer."));
    addAndMakeVisible (boite);
    ok.setTooltip (fr ("Ferme l'explorateur de presets."));
    ok.onClick = [this] {
        if (fermer)
            fermer();
    };
    addAndMakeVisible (ok);
    setWantsKeyboardFocus (true);
}

void PanneauPresets::ouvrir()
{
    ctx.m.relirePresets(); // a l'ouverture : le dossier relu (presets ajoutes a la main)
    tous = ctx.m.listePresets();
    const int i = ctx.m.indexPreset();
    if (i >= 0 && i < (int) tous.size())
        categorie = std::max (0, ModeleSnare::categoriesPresets().indexOf (tous[(size_t) i].categorie));
    choisirCategorie (categorie);
}

void PanneauPresets::majListe()
{
    tous = ctx.m.listePresets();
    choisirCategorie (categorie);
}

void PanneauPresets::choisirCategorie (int c)
{
    categorie = std::clamp (c, 0, 4);
    for (int i = 0; i < 5; ++i)
        categories[i].setToggleState (i == categorie, juce::dontSendNotification);
    lignes.clear();
    courant = ctx.m.indexPreset();
    const auto cat = ModeleSnare::categoriesPresets()[categorie];
    for (size_t i = 0; i < tous.size(); ++i)
        if (tous[i].categorie == cat)
            lignes.push_back ((int) i);
    boite.updateContent();
    boite.deselectAllRows();
    for (size_t r = 0; r < lignes.size(); ++r)
        if (lignes[r] == courant)
            boite.selectRow ((int) r, false, true);
    repaint();
}

void PanneauPresets::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds(), "Presets");
    g.setColour (colours::line);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), metrics::corner, 1.0f);
    if (lignes.empty())
    {
        g.setColour (colours::dim);
        g.setFont (body (12.0f));
        g.drawText (categorie == 4 ? fr ("Aucun preset ici : Preset > Enregistrer sous…") : fr ("Aucun preset dans cette catégorie"),
                    boite.getBounds().reduced (8), juce::Justification::centred, true);
    }
}

void PanneauPresets::resized()
{
    auto r = getLocalBounds().reduced (metrics::gap);
    ok.setBounds (r.getRight() - 80, r.getY() - 4, 80, metrics::row);
    r.removeFromTop (18 + 8);
    auto gauche = r.removeFromLeft (120);
    for (auto& b : categories)
    {
        b.setBounds (gauche.removeFromTop (metrics::row));
        gauche.removeFromTop (6);
    }
    r.removeFromLeft (metrics::gap);
    boite.setBounds (r);
}

bool PanneauPresets::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey && fermer)
    {
        fermer();
        return true;
    }
    return false;
}

void PanneauPresets::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= (int) lignes.size())
        return;
    const auto& p = tous[(size_t) lignes[(size_t) row]];
    if (selected)
    {
        g.setColour (colours::line);
        g.fillRect (0, 0, w, h);
    }
    g.setColour (lignes[(size_t) row] == courant ? colours::accent : colours::text);
    g.setFont (body (13.0f));
    g.drawText (p.nom, juce::Rectangle<int> (10, 0, w - 90, h), juce::Justification::centredLeft, true);
    g.setColour (colours::dim);
    g.setFont (caps (9.0f));
    g.drawText (p.usine >= 0 ? fr ("USINE") : fr ("À VOUS"), juce::Rectangle<int> (w - 80, 0, 72, h), juce::Justification::centredRight);
}

void PanneauPresets::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (row < 0 || row >= (int) lignes.size())
        return;
    ctx.m.chargerPreset (lignes[(size_t) row]);
    boite.repaint();
}
} // namespace snare::vue
