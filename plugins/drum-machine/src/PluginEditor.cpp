#include "PluginEditor.h"

using namespace ddm;
using ddm::ui::fr;

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processor (p), c (p), pageKit (c), pageSon (c), pageMix (c), pageBiblio (c)
{
    c.m = processor.modele();
    processor.ouvrirAffichage();
    processor.dossiers->ouvrir(); // le de et les fleches s'en servent des le premier clic
    c.allerSon = [this] (int i) { c.choisir (i); montrer (son); };
    c.choisirSonPour = [this] (int i) { c.choisir (i); montrer (bibliotheque); pageBiblio.montrerSons (i); };
    c.sonsProches = [this] (int i) { c.choisir (i); montrer (bibliotheque); pageBiblio.montrerProches (i); };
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
    bVarier.setTooltip (fr ("Varier : tire une autre version de tout le kit, sauf les pistes au cadenas (C). Aussi sur chaque piste et chaque groupe."));
    bVarier.onClick = [this] {
        const int n = processor.varierKit();
        c.dire (n == 0 ? fr ("Toutes les pistes sont au cadenas : le dé ne change rien.") : fr ("Kit varié, ") + juce::String (n) + fr (n > 1 ? " pistes. Ctrl + Z revient." : " piste. Ctrl + Z revient."));
    };
    ecart.setTooltip (fr ("Écart du dé : à gauche de petites retouches, à droite d'autres sons. Double-clic : 40 %."));
    lienEcart = std::make_unique<ddm::ui::AttacheSlider> (processor.apvts, "varier_ecart", ecart);
    bAnnuler.setTooltip ("Annuler (Ctrl + Z)");
    bAnnuler.onClick = [this] { revenir (false); };
    bRetablir.setTooltip (fr ("Rétablir (Ctrl + Maj + Z)"));
    bRetablir.onClick = [this] { revenir (true); };
    bAide.setTooltip ("Aide (touche ?)");
    bAide.onClick = [this] { montrerAide(); };
    for (auto* b : std::initializer_list<juce::Component*> { &bVarier, &ecart, &bAnnuler, &bRetablir, &bAide })
        contenu.addAndMakeVisible (*b);
    bTaille.setTooltip (fr ("Taille de la fenêtre, notes de commande"));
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
    nomKit.setBounds (x + 14, 53, 200, 28);
    bBiblio.setBounds (nomKit.getRight() + 6, 53, 30, 28);
    bTaille.setBounds (largeurBase - 46, 53, 30, 28);
    bVarier.setBounds (bBiblio.getRight() + 18, 53, 100, 28);
    ecart.setBounds (bVarier.getRight() + 6, 53, 110, 28);
    bAide.setBounds (largeurBase - 82, 53, 30, 28);
    bRetablir.setBounds (largeurBase - 118, 53, 30, 28);
    bAnnuler.setBounds (largeurBase - 154, 53, 30, 28);
    voyant.setBounds (largeurBase - 206, 57, 40, 20);
    for (auto* q : pages)
        q->setBounds (16, 90, largeurBase - 32, 680);

    look.curseursPoint = true; // la serie du live
    setWantsKeyboardFocus (true);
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
    pageSon.lacherPads();
    processor.finirGestes(); // l'hote peut fermer la fenetre pendant un glisser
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
    juce::PopupMenu canaux;
    const int canal = processor.canalCommandes.load();
    canaux.addItem (1000, "Aucune", true, canal == 0);
    for (int i = 1; i <= 16; ++i)
        canaux.addItem (1000 + i, "Canal " + juce::String (i), true, canal == i);
    m.addSeparator();
    m.addSectionHeader ("Notes de commande");
    m.addSubMenu (canal == 0 ? juce::String ("Aucune") : "Canal " + juce::String (canal), canaux);
    m.setLookAndFeel (&look);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (bTaille), [garde = juce::Component::SafePointer<PluginEditor> (this)] (int r) {
        if (garde != nullptr && r >= 1000)
            garde->processor.canalCommandes = r - 1000;
        else if (garde != nullptr && r > 0)
            garde->setSize (largeurBase * r / 100, hauteurBase * r / 100);
    });
}

void PluginEditor::revenir (bool enAvant)
{
    const bool fait = enAvant ? processor.retablir() : processor.annuler();
    c.dire (fr (fait ? (enAvant ? "Rétabli." : "Annulé.") : (enAvant ? "Rien à rétablir." : "Rien à annuler.")));
}

bool PluginEditor::keyPressed (const juce::KeyPress& k)
{
    if (onglet == bibliotheque && pageBiblio.touche (k))
        return true;
    int numero = 0;
    using R = droz::ui::Raccourci;
    const auto r = droz::ui::lireTouche (k, numero);
    if (r == R::annuler || r == R::retablir)
        revenir (r == R::retablir);
    else if (r == R::aide)
        montrerAide();
    else if (r == R::outil && numero < nbOnglets) // pas d'outils ici : les chiffres ouvrent les pages
        montrer (numero);
    else
        return false;
    return true;
}

void PluginEditor::montrerAide()
{
    const auto t = fr ("Clic sur l'onde d'une piste : l'écouter. Double-clic : sa page Son. Clic droit : son menu.\n\n"
                       "Varier (le dé) tire autre chose : tout le kit en haut, un groupe sur son bandeau, un son sur sa tuile. Le curseur bleu règle l'écart. C ferme le cadenas d'une piste : le dé n'y touche plus.\n\n"
                       "Bibliothèque > Sons > Carte : promène-toi d'un son à l'autre pendant que le motif tourne. Molette : zoom. Glisser le vide : se déplacer. Proches : ceux qui ressemblent au son de la piste.\n\n"
                       "Derniers sons (sous la carte) : tout ce que tu as essayé, en temporaire. Flèches gauche et droite : le son d'avant, d'après. E : l'épingler. F, ou l'étoile : favori, gardé pour de bon.\n\n"
                       "Glisser un son sur une piste du bas le pose dessus. Sur la page Kit, glisser le nom d'une piste l'échange avec une autre.\n\n"
                       "Macros : la page Son montre les douze de chaque son et deux pads XY. Sur la page Kit, un clic sur le nom d'une macro la remplace par une autre.\n\n"
                       "Ajouter un dossier (même page) : tes samples prennent place sur la carte. Clic sur un dossier : le montrer ou le cacher. Ctrl + clic : lui seul.\n\n"
                       "Son > Présnare, Prékick ou Préperc : ce qui monte juste avant le coup.\n\n"
                       "Touches : 1 à 4 pages, Ctrl + Z annuler, Ctrl + Maj + Z rétablir, ? aide.\n\n"
                       )
                   + (processor.canalCommandes.load() == 0 ? fr ("Notes de commande : éteintes. L'engrenage leur donne un canal :") : fr ("Notes de commande (canal ") + juce::String (processor.canalCommandes.load()) + fr (", réglable avec l'engrenage) :"))
                   + fr (" 52 varier le kit, 55 kick et snare, 56 hats et cymbales, 57 percussions, 62 annuler.");
    juce::AttributedString as;
    as.append (t, droz::ui::body (13.0f));
    juce::TextLayout tl;
    tl.createLayout (as, 400.0f);
    auto texte = std::make_unique<juce::Label> (juce::String(), t);
    texte->setFont (droz::ui::body (13.0f));
    texte->setColour (juce::Label::textColourId, droz::ui::colours::text);
    texte->setJustificationType (juce::Justification::topLeft);
    texte->setSize (424, (int) tl.getHeight() + 24);
    juce::CallOutBox::launchAsynchronously (std::move (texte), getLocalArea (&bAide, bAide.getLocalBounds()), this);
}

void PluginEditor::battre()
{
    bAnnuler.setEnabled (processor.peutAnnuler());
    bRetablir.setEnabled (processor.peutRetablir());
    if (const auto r = processor.revision.load(); r != revisionVue)
    {
        revisionVue = r;
        processor.ouvrirAffichage(); // un projet d'avant la 0.5 rouvert fenetre ouverte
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
