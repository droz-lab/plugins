#include "PluginEditor.h"
#include "PagesB.h"

// Interface de Droz Vox : une rangee de tuiles (un module chacune, logo, interrupteur), puis la page du module choisi,
// reprise du prototype HTML (carnet/yoy/drozvox-prototype) : les reglages se font surtout dans les graphes.
// Habillage droz::ui seulement.

namespace vue
{
constexpr int nbPages = 8;
const char* idsOn[nbPages] = { "tune_on", "eq_on", "ds_on", "cp_on", "mb_on", "db_on", "harm_on", "rv_on" };
const char* nomsPages[nbPages] = { "Tune", "EQ", "De-esser", "Comp", "Multibande", "Doubleur", "Harmonies", "Réverbe" };
const char* aidesPages[nbPages] = {
    "Tune : correction de la justesse, et source des harmonies. Clic : ouvrir la page.",
    "EQ dynamique, 8 bandes (façon Pro-Q). Clic : ouvrir la page.",
    "De-esser spectral : adoucit les S. Clic : ouvrir la page.",
    "Comp : trois étages en série (Opto, VCA, FET, Clipper). Clic : ouvrir la page.",
    "Multibande : 3 bandes, vers le bas et vers le haut, réglées dans le graphe. Éteint par défaut. Clic : ouvrir la page.",
    "Doubleur : deux copies désaccordées, ouvertes en stéréo. Éteint par défaut. Clic : ouvrir la page.",
    "Harmonies : 4 voix (A à D) placées dans la stéréo. Clic : ouvrir la page.",
    "Réverbe hall (CCB) et ses envois. Clic : ouvrir la page.",
};

//==============================================================================
// Logos des modules (traits fins, dessines dans un carre de 24 x 24 mis a l'echelle)
void teteLogo (juce::Graphics& g, juce::Point<float> c, float s, juce::Colour col, float alpha = 1.0f)
{
    juce::Path p;
    p.addEllipse (c.x - 0.22f * s, c.y - 0.62f * s, 0.44f * s, 0.44f * s);
    p.startNewSubPath (c.x - 0.42f * s, c.y + 0.32f * s);
    p.quadraticTo (c.x - 0.42f * s, c.y - 0.08f * s, c.x, c.y - 0.08f * s);
    p.quadraticTo (c.x + 0.42f * s, c.y - 0.08f * s, c.x + 0.42f * s, c.y + 0.32f * s);
    g.setColour (col.withMultipliedAlpha (alpha));
    g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}


void dessinerLogo (juce::Graphics& g, int page, juce::Rectangle<float> r, juce::Colour col)
{
    const float s = std::min (r.getWidth(), r.getHeight()) / 24.0f;
    const auto o = r.getCentre() - juce::Point<float> (12.0f * s, 12.0f * s);
    auto P = [&] (float x, float y) { return juce::Point<float> (o.x + x * s, o.y + y * s); };
    const juce::PathStrokeType trait (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path p;
    g.setColour (col);
    switch (page)
    {
        case 0: // note de musique
        {
            p.addEllipse (P (4, 15).x, P (4, 15).y, 7 * s, 5 * s);
            p.startNewSubPath (P (11, 17.5f));
            p.lineTo (P (11, 3));
            p.quadraticTo (P (15, 7), P (19, 7.5f));
            g.strokePath (p, trait);
            break;
        }
        case 1: // cloche d'EQ
        {
            p.startNewSubPath (P (2, 17));
            p.lineTo (P (6, 17));
            p.cubicTo (P (10, 17), P (10, 5), P (12, 5));
            p.cubicTo (P (14, 5), P (14, 17), P (18, 17));
            p.lineTo (P (22, 17));
            g.strokePath (p, trait);
            g.setColour (col.withMultipliedAlpha (0.4f));
            g.drawLine (P (2, 20).x, P (2, 20).y, P (22, 20).x, P (22, 20).y, 1.0f);
            break;
        }
        case 2: // une bouche
        {
            p.startNewSubPath (P (3, 12));
            p.cubicTo (P (6, 6), P (10, 8), P (12, 9));
            p.cubicTo (P (14, 8), P (18, 6), P (21, 12));
            p.cubicTo (P (17, 18), P (7, 18), P (3, 12));
            p.closeSubPath();
            p.startNewSubPath (P (3, 12));
            p.quadraticTo (P (12, 14), P (21, 12));
            g.strokePath (p, trait);
            break;
        }
        case 3: // courbe de compresseur : seuil, ratio
        {
            p.startNewSubPath (P (3, 21));
            p.lineTo (P (12, 12));
            p.lineTo (P (21, 8));
            g.strokePath (p, trait);
            g.setColour (col.withMultipliedAlpha (0.4f));
            g.drawLine (P (3, 21).x, P (3, 21).y, P (21, 3).x, P (21, 3).y, 1.0f);
            g.drawLine (P (12, 3).x, P (12, 3).y, P (12, 21).x, P (12, 21).y, 1.0f);
            break;
        }
        case 4: // trois bandes
        {
            for (int b = 0; b < 3; ++b)
            {
                const float x0 = 2.5f + b * 6.8f, h = b == 1 ? 13.0f : (b == 0 ? 9.0f : 6.0f);
                p.addRoundedRectangle (P (x0, 20 - h).x, P (x0, 20 - h).y, 5.5f * s, h * s, 1.0f * s);
            }
            g.strokePath (p, trait);
            break;
        }
        case 5: // une tete qui se dedouble a gauche et a droite
        {
            teteLogo (g, P (5.5f, 14), 8 * s, col, 0.45f);
            teteLogo (g, P (18.5f, 14), 8 * s, col, 0.45f);
            teteLogo (g, P (12, 15), 10 * s, col);
            break;
        }
        case 6: // des tetes de toutes les couleurs
        {
            teteLogo (g, P (5, 13), 8 * s, colours::track (1));
            teteLogo (g, P (19, 13), 8 * s, colours::track (2));
            teteLogo (g, P (8.5f, 17), 8 * s, colours::track (3));
            teteLogo (g, P (15.5f, 17), 8 * s, colours::track (4));
            teteLogo (g, P (12, 15), 9 * s, col);
            break;
        }
        default: // reverbe : ondes qui s'eloignent
        {
            for (int k = 0; k < 4; ++k)
            {
                const float rr = 3.0f + 4.5f * k;
                juce::Path a;
                a.addCentredArc (P (4, 12).x, P (4, 12).y, rr * s, rr * s, 0.0f, 0.55f, 2.6f, true);
                g.setColour (col.withMultipliedAlpha (1.0f - 0.2f * k));
                g.strokePath (a, trait);
            }
            break;
        }
    }
}
//==============================================================================
class Editeur;

class Tuile : public juce::Component, public juce::SettableTooltipClient
{
public:
    Tuile (Editeur& e, int i, Apvts& a);
    void paint (juce::Graphics& g) override;
    void resized() override { marche.setBounds (getWidth() - 22, 6, 16, 16); }
    void mouseUp (const juce::MouseEvent& ev) override;
    bool choisie = false;

private:
    Editeur& ed;
    int index;
    Apvts& apvts;
    juce::ToggleButton marche;
    Apvts::ButtonAttachment att;
};

class Editeur : public juce::Component, private juce::Timer
{
public:
    explicit Editeur (PluginProcessor& p) : proc (p), a (p.apvts)
    {
        for (int i = 0; i < nbPages; ++i)
        {
            tuiles[(size_t) i] = std::make_unique<Tuile> (*this, i, a);
            addAndMakeVisible (*tuiles[(size_t) i]);
        }
        pages[0] = std::make_unique<PageTune> (p);
        pages[1] = std::make_unique<PageEq> (p);
        pages[2] = std::make_unique<PageDeEsser> (p);
        pages[3] = std::make_unique<PageComp> (p);
        pages[4] = std::make_unique<PageMulti> (p);
        pages[5] = std::make_unique<PageDoubleur> (p);
        pages[6] = std::make_unique<PageHarmonies> (p);
        pages[7] = std::make_unique<PageReverbe> (p);
        for (auto& pg : pages)
            addChildComponent (*pg);
        sortie.lier (a, "sortie");
        addAndMakeVisible (sortie.knob);
        montrer (juce::jlimit (0, nbPages - 1, proc.page.load()));
        startTimerHz (15);
    }

    void montrer (int pg)
    {
        courante = pg;
        proc.page = pg;
        for (int i = 0; i < nbPages; ++i)
        {
            tuiles[(size_t) i]->choisie = i == pg;
            tuiles[(size_t) i]->repaint();
            pages[(size_t) i]->setVisible (i == pg);
        }
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (m::margin, 0);
        r.removeFromTop (m::gap);
        auto ligne = r.removeFromTop (64);
        sortie.knob.setBounds (ligne.removeFromRight (84).withY (ligne.getY() - 4).withHeight (64 + m::gap));
        ligne.removeFromRight (m::gap);
        const int lt = (ligne.getWidth() - (nbPages - 1) * 8) / nbPages;
        for (int i = 0; i < nbPages; ++i)
        {
            tuiles[(size_t) i]->setBounds (ligne.removeFromLeft (lt));
            ligne.removeFromLeft (8);
        }
        r.removeFromTop (m::gap);
        r.removeFromBottom (m::gap);
        for (auto& pg : pages)
            pg->setBounds (r);
    }

    juce::String pied() const
    {
        const double lat = proc.getLatencySamples() / std::max (1.0, proc.frequence.load()) * 1000.0;
        const float lim = proc.mesLimiteur.load();
        return "Latence "_u + juce::String (juce::roundToInt (lat)) + " ms (compensée par le DAW)"
               + (lim > 0.5f ? "   ·   limiteur -"_u + juce::String (lim, 1) + " dB" : juce::String())
               + "   ·   double-clic = valeur par défaut, Maj = réglage fin"_u;
    }

private:
    void timerCallback() override
    {
        for (auto& t : tuiles)
            t->repaint();
        if (auto* parent = getParentComponent())
            parent->repaint (parent->getLocalBounds().removeFromBottom (m::footer));
    }

    PluginProcessor& proc;
    Apvts& a;
    int courante = 0;
    std::array<std::unique_ptr<Tuile>, nbPages> tuiles;
    std::array<std::unique_ptr<Page>, nbPages> pages;
    Potard sortie { "Sortie", "Niveau final de Droz Vox (lead, harmonies et réverbe), avant le limiteur de sécurité."_u, " dB" };
};

Tuile::Tuile (Editeur& e, int i, Apvts& a) : ed (e), index (i), apvts (a), att (a, idsOn[i], marche)
{
    marche.setTooltip ("Allume ou éteint le module "_u + u8 (nomsPages[i]) + ".");
    setTooltip (u8 (aidesPages[i]));
    addAndMakeVisible (marche);
}

void Tuile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = valeur (apvts, idsOn[index]) > 0.5f;
    g.setColour (choisie ? colours::line : colours::panel);
    g.fillRoundedRectangle (r, m::corner);
    g.setColour (choisie ? colours::accent : colours::line);
    g.drawRoundedRectangle (r, m::corner, 1.0f);
    auto zl = getLocalBounds().toFloat().reduced (8, 6);
    auto nom = zl.removeFromBottom (14);
    dessinerLogo (g, index, zl.withSizeKeepingCentre (30, 30), on ? colours::accent : colours::dim);
    g.setColour (choisie ? colours::text : colours::dim);
    g.setFont (caps (8.5f));
    g.drawText (upper (u8 (nomsPages[index])), nom, juce::Justification::centred, true);
}

void Tuile::mouseUp (const juce::MouseEvent& ev)
{
    if (getLocalBounds().contains (ev.getPosition()))
        ed.montrer (index);
}
} // namespace vue

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (&p), processor (p)
{
    corps = std::make_unique<vue::Editeur> (p);
    addAndMakeVisible (*corps);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (voir docs/PIEGES.md).
    const int width = juce::jlimit (1060, 2200, processor.editorWidth.load()), height = juce::jlimit (760, 1500, processor.editorHeight.load());
    setResizable (true, true);
    setResizeLimits (1060, 760, 2200, 1500);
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
    auto area = droz::ui::drawHeader (g, getLocalBounds(), "Vox", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, corps != nullptr ? corps->pied() : juce::String());
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    auto r = getLocalBounds();
    r.removeFromTop (droz::ui::metrics::header);
    r.removeFromBottom (droz::ui::metrics::footer);
    if (corps != nullptr)
        corps->setBounds (r);
}
