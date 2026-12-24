#include "PluginEditor.h"

using namespace ddm;
using ddm::ui::fr;

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processor (p), c (p), pageKit (c), pageSon (c), pageMix (c), pageBiblio (c)
{
    c.m = processor.modele();
    c.allerSon = [this] (int i) { c.choisir (i); montrer (son); };
    c.choisirSonPour = [this] (int i) { c.choisir (i); montrer (bibliotheque); pageBiblio.montrerSons (i); };
    c.selectionChange = [this] { for (auto* q : pages) q->rafraichir(); };
    c.dire = [this] (const juce::String& t) { message = t; tempsMessage = 180; contenu.repaint (0, hauteurBase - 24, largeurBase, 24); };

    addAndMakeVisible (contenu);
    contenu.setSize (largeurBase, hauteurBase);

    static constexpr const char* noms[] = { "Kit", "Son", "Mix", "Bibliothèque" };
    static constexpr const char* aides[] = { "Les seize pistes et les macros du kit", "Tout le détail du son de la piste choisie", "Niveaux, envois et sorties", "Choisir un kit ou un son" };
    for (int i = 0; i < nbOnglets; ++i)
    {
        auto& b = onglets[(size_t) i];
        b.setButtonText (fr (noms[i]));
        b.setTooltip (fr (aides[i]));
        b.setClickingTogglesState (true);
        b.setRadioGroupId (31);
        b.onClick = [this, i] { montrer (i); };
        contenu.addAndMakeVisible (b);
    }
    nomKit.cadre = true;
    nomKit.setTooltip (fr ("Le kit. Flèches : kit suivant ou précédent. Clic : bibliothèque."));
    nomKit.onPas = [this] (int s) { voisin (s); };
    nomKit.onNom = [this] { montrer (bibliotheque); };
    bBiblio.setTooltip (fr ("Choisir dans la bibliothèque"));
    bBiblio.onClick = [this] { montrer (bibliotheque); };
    bTaille.setTooltip (fr ("Taille de la fenêtre"));
    bTaille.onClick = [this] { menuTaille(); };
    contenu.addAndMakeVisible (nomKit);
    contenu.addAndMakeVisible (bBiblio);
    contenu.addAndMakeVisible (bTaille);
    contenu.addAndMakeVisible (voyant);
    for (auto* q : pages)
        contenu.addChildComponent (*q);

    int x = 16;
    for (auto& b : onglets)
    {
        const int l = 30 + juce::GlyphArrangement::getStringWidthInt (droz::ui::caps (10.0f), droz::ui::upper (b.getButtonText()));
        b.setBounds (x, 53, l, 28);
        x += l + 6;
    }
    nomKit.setBounds (x + 26, 53, 230, 28);
    bBiblio.setBounds (nomKit.getRight() + 6, 53, 30, 28);
    bTaille.setBounds (largeurBase - 46, 53, 30, 28);
    voyant.setBounds (largeurBase - 96, 57, 40, 20);
    for (auto* q : pages)
        q->setBounds (16, 90, largeurBase - 32, 680);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);
    onglets[0].setToggleState (true, juce::dontSendNotification);
    montrer (kit);
    battre();

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (825, 600, 2200, 1600);
    setSize (width, height);
    ready = true;
    startTimerHz (30);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PluginEditor::montrer (int o)
{
    onglet = juce::jlimit (0, (int) nbOnglets - 1, o);
    onglets[(size_t) onglet].setToggleState (true, juce::dontSendNotification);
    pages[(size_t) onglet]->rafraichir();
    for (int i = 0; i < nbOnglets; ++i)
        pages[(size_t) i]->setVisible (i == onglet);
}

void PluginEditor::voisin (int sens)
{
    const auto& k = usine::kits();
    const int n = (int) k.size();
    int i = sens > 0 ? -1 : n;
    for (int j = 0; j < n; ++j)
        if (c.m.kit == k[(size_t) j].id)
            i = j;
    processor.chargerKit (k[(size_t) (((i + sens) % n + n) % n)]);
}

void PluginEditor::menuTaille()
{
    juce::PopupMenu m;
    m.addSectionHeader (fr ("Taille de la fenêtre"));
    for (int t : { 75, 100, 125, 150, 200 })
        m.addItem (t, juce::String (t) + " %", true, getWidth() == largeurBase * t / 100);
    m.setLookAndFeel (&look);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (bTaille), [garde = juce::Component::SafePointer<PluginEditor> (this)] (int r) {
        if (garde != nullptr && r > 0)
            garde->setSize (largeurBase * r / 100, hauteurBase * r / 100);
    });
}

void PluginEditor::battre()
{
    if (const auto r = processor.revision.load(); r != revisionVue)
    {
        revisionVue = r;
        c.m = processor.modele();
        nomKit.setTexte (c.m.nomKit);
        if (c.laPiste().active == 0)
            if (const auto o = c.ordre(); ! o.empty())
                c.piste = o.front();
        pages[(size_t) onglet]->rafraichir();
        contenu.repaint (0, hauteurBase - 24, largeurBase, 24);
    }
    pages[(size_t) onglet]->tic();
    voyant.setRelie (processor.cosmogonyVivant.load());
    const bool ds = processor.sequenceurVivant.load();
    if (ds != dsVu || (tempsMessage > 0 && --tempsMessage == 0))
    {
        dsVu = ds;
        if (tempsMessage == 0)
            message = {};
        contenu.repaint();
    }
}

void PluginEditor::peindre (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);
    auto area = droz::ui::drawHeader (g, { 0, 0, largeurBase, hauteurBase }, "Drum Machine", JucePlugin_VersionString);
    juce::String etat = message;
    if (etat.isEmpty())
        etat = juce::String (c.m.nbActives()) + " pistes sur 16" + (dsVu ? fr (" · jouée par le Drum Sequencer") : fr (" · en attente de notes : Drum Sequencer, pads ou clip"));
    droz::ui::drawFooter (g, area, etat);
    if (dsVu)
    {
        g.setColour (droz::ui::colours::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (fr ("jouée par Drum Sequencer"), largeurBase - 300, 53, 190, 28, juce::Justification::centredRight);
    }
}

void PluginEditor::paint (juce::Graphics& g) { g.fillAll (droz::ui::colours::background); }

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    const float s = droz::ui::scaleFor (getLocalBounds(), largeurBase, hauteurBase);
    contenu.setTransform (juce::AffineTransform::scale (s).translated (((float) getWidth() - s * (float) largeurBase) * 0.5f, ((float) getHeight() - s * (float) hauteurBase) * 0.5f));
}
