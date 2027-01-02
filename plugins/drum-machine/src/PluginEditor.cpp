#include "PluginEditor.h"

#include <typeinfo>

using namespace ddm;
using ddm::ui::fr;

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processor (p), c (p), pageKit (c), pageSon (c), pageMix (c), pageBiblio (c), bandePas (c), pageLive (c), cartes (c), ecranSnare (c)
{
    processor.accorder(); // la grille connait les pistes du kit des la premiere image
    c.m = processor.modele();
    processor.ouvrirAffichage();
    processor.dossiers->ouvrir(); // le de et les fleches s'en servent des le premier clic
    c.allerSon = [this] (int i) { c.choisir (i); montrer (son); };
    c.choisirSonPour = [this] (int i) { c.choisir (i); montrer (bibliotheque); pageBiblio.montrerSons (i); };
    c.sonsProches = [this] (int i) { c.choisir (i); montrer (bibliotheque); pageBiblio.montrerProches (i); };
    c.choisirSonGroupe = [this] (int g) {
        const auto dedans = [this, g] (int i) { return c.m.r.pistes[(size_t) i].active != 0 && c.m.r.pistes[(size_t) i].groupe == g; };
        for (int i : c.ordre())
            if (! dedans (c.piste) && dedans (i))
                c.choisir (i);
        montrer (bibliotheque);
        pageBiblio.montrerSons (c.piste, true);
    };
    c.ouvrirCartes = [this] (bool kits) { cartes.ouvrir (kits); };
    c.selectionChange = [this] {
        for (auto* q : pages)
            q->rafraichir();
        seqVue.laGrille().pisteChoisie = pistes.pisteChoisie = c.piste;
        contenu.repaint (zChoisie);
    };
    c.dire = [this] (const juce::String& t) {
        message = t;
        tempsMessage = 180;
        seqVue.dire (t);
        direPied();
    };

    addAndMakeVisible (contenu);
    contenu.setSize (largeurBase, hauteurBase);
    contenu.addAndMakeVisible (seqVue);
    seqVue.setBounds (0, 0, largeurBase, hauteurBase);
    seqVue.changerTaille = [this] (int pourCent) { setSize (largeurBase * pourCent / 100, hauteurBase * pourCent / 100); };
    seqVue.lesMemoires().avecSons = false; // ici, une memoire rappelle le pattern seul
    seqVue.lesMemoires().kitDe = [this] (int i) { return processor.memoireAvecSons (i); };
    seqVue.laGrille().surPiste = [this] (int i) { c.choisir (i); };
    seqVue.laGrille().surDupliquer = [this] (int de, int vers) { dupliquerPiste (de, vers); };

    // La meme colonne de pistes que la grille, au meme endroit : ici elle parle des sons
    contenu.addChildComponent (colonne);
    colonne.addAndMakeVisible (pistes);
    pistes.surPiste = [this] (int i) { c.choisir (i); };
    pistes.pourLesSons = std::make_unique<Grille::PourLesSons>();
    pistes.sousNom = seqVue.laGrille().sousNom = [this] (int i) { return i < nbPistes ? c.m.nom (i) : juce::String(); };
    pistes.pourLesSons->cadenas = [this] (int i) { return i < nbPistes && c.m.extra[(size_t) i].cadenas; };
    pistes.pourLesSons->basculerCadenas = [this] (int i) { processor.cadenas (i, ! processor.modele().extra[(size_t) i].cadenas); };
    pistes.pourLesSons->tirer = [this] (int i) { c.choisir (i); c.varier (i); };
    pistes.pourLesSons->choisir = [this] (int i) { c.choisirSonPour (i); };
    pistes.pourLesSons->menu = [this] (int i) { c.choisir (i); ddm::ui::menuPiste (c, i, &colonne, pistes.engrenage (i)); };

    static constexpr const char* noms[] = { "Kit", "Son", "Mix", "Bibliothèque" };
    static constexpr const char* aides[] = { "Les seize pistes et les effets du kit (touche 1)", "Tout le détail du son de la piste choisie (touche 2)", "Niveaux, envois et sorties (touche 3)", "Choisir un kit ou un son (touche 4)" };
    for (int i = 0; i < nbOnglets; ++i)
    {
        auto& b = onglets[(size_t) i];
        b.setButtonText (fr (noms[i]));
        b.setTooltip (fr (aides[i]));
        b.setClickingTogglesState (true);
        b.setRadioGroupId (31);
        b.onClick = [this, i] { montrer (i); };
        contenu.addChildComponent (b);
    }
    nomKit.cadre = nomSon.cadre = true;
    nomKit.setTooltip (fr ("Le kit. Flèches : kit suivant ou précédent. Clic : bibliothèque."));
    nomKit.onPas = [this] (int s) { voisin (s); };
    nomKit.onNom = [this] { montrer (bibliotheque); };
    bBiblio.setTooltip (fr ("Choisir dans la bibliothèque"));
    bBiblio.onClick = [this] { montrer (bibliotheque); };
    bVarier.setTooltip (fr ("Varier : tire une autre version de tout le kit, sauf les pistes au cadenas. Aussi sur chaque piste et chaque groupe."));
    bVarier.onClick = [this] {
        const int n = processor.varierKit();
        c.dire (n == 0 ? fr ("Toutes les pistes sont au cadenas : le dé ne change rien.") : fr ("Kit varié, ") + juce::String (n) + fr (n > 1 ? " pistes. Ctrl + Z revient." : " piste. Ctrl + Z revient."));
    };
    ecart.setTooltip (fr ("Écart du dé : à gauche de petites retouches, à droite d'autres sons. Double-clic : 40 %."));
    lienEcart = std::make_unique<ddm::ui::AttacheSlider> (processor.apvts, "varier_ecart", ecart);
    volume.setTooltip (fr ("Volume de la Drum Machine. Double-clic : 0 dB."));
    lienVolume = std::make_unique<ddm::ui::AttacheSlider> (processor.apvts, "volume", volume);
    nomSon.setTooltip (fr ("Le son de la piste choisie. Flèches : son suivant ou précédent. Clic : bibliothèque."));
    nomSon.onPas = [this] (int s) { processor.sonVoisin (c.piste, s); processor.ecouter (c.piste); };
    nomSon.onNom = [this] { c.choisirSonPour (c.piste); };
    bSonBiblio.setTooltip (fr ("Choisir un son pour cette piste"));
    bSonBiblio.onClick = [this] { c.choisirSonPour (c.piste); };
    bSonVarier.setTooltip (fr ("Varier le son de cette piste"));
    bSonVarier.onClick = [this] { c.varier (c.piste); };
    bEcouter.setButtonText (fr ("Écouter"));
    bEcouter.setTooltip (fr ("Joue un coup de la piste choisie"));
    bEcouter.onClick = [this] { processor.ecouter (c.piste); };
    bAnnuler.setTooltip ("Annuler (Ctrl + Z)");
    bAnnuler.onClick = [this] { revenir (false); };
    bRetablir.setTooltip (fr ("Rétablir (Ctrl + Maj + Z)"));
    bRetablir.onClick = [this] { revenir (true); };
    bAide.setTooltip ("Aide (touche ?)");
    bAide.onClick = [this] { montrerAide(); };
    bTaille.setTooltip (fr ("Taille de la fenêtre, notes de commande"));
    bTaille.onClick = [this] { menuReglages(); };
    for (auto* b : surSynthese())
        contenu.addChildComponent (*b);
    for (auto* q : pages)
        boite.addChildComponent (*q);

    // Les pages des sons sont dessinees a 1068 x 680
    int x = 314;
    for (auto& b : onglets)
    {
        const int l = 30 + juce::GlyphArrangement::getStringWidthInt (droz::ui::caps (10.0f), droz::ui::upper (b.getButtonText()));
        b.setBounds (x, 53, l, 26);
        x += l + 6;
    }
    bTaille.setBounds (largeurBase - 46, 53, 30, 26);
    bAide.setBounds (largeurBase - 82, 53, 30, 26);
    bRetablir.setBounds (largeurBase - 118, 53, 30, 26);
    bAnnuler.setBounds (largeurBase - 154, 53, 30, 26);
    constexpr float echelle = (float) (largeurBase - 16 - 314) / 1068.0f;
    boite.setSize (1068, 680);
    boite.setTransform (juce::AffineTransform::scale (echelle).translated (314.0f, 88.0f));
    for (auto* q : pages)
        q->setBounds (0, 0, 1068, 680);
    bandePas.setBounds (314, 816, largeurBase - 16 - 314, 102);
    contenu.addChildComponent (pageLive);
    pageLive.setBounds (16, 54, largeurBase - 32, 864);

    contenu.addChildComponent (cartes);
    cartes.setBounds (12, 50, largeurBase - 24, 874);
    contenu.addChildComponent (ecranSnare);
    ecranSnare.setBounds (0, droz::ui::metrics::header, largeurBase, hauteurBase - droz::ui::metrics::header - 30);
    c.ouvrirSnareYoy = [this] { ecranSnare.ouvrir (c.piste); };
    seqVue.ouvrirPatterns = [this] (uint32_t roles) { cartes.ouvrir (false, roles); };
    auto& carte = seqVue.laCarte();
    carte.nom = [this] { return cartes.nomEnCours(); };
    carte.aime = [this] { return cartes.aimeEnCours(); };
    carte.aimer = [this] { cartes.aimerEnCours(); };
    carte.voisin = [this] (int sens) { cartes.voisin (sens); };
    carte.ouvrir = [this] { cartes.ouvrir (false); };

    // L'en-tete, au-dessus de tout
    contenu.addAndMakeVisible (entete);
    entete.setBounds (0, 0, largeurBase, droz::ui::metrics::header);
    static constexpr const char* nomsPages[] = { "Séquences", "Synthèse", "Live" };
    static constexpr const char* aidesPages[] = { "Ce que joue la batterie (F1)", "Comment elle sonne (F2)", "Raccourcis et macros pour jouer (F3)" };
    static constexpr const char* moteurs[] = { "seq_actif", "son_actif", nullptr };
    static constexpr const char* aidesMoteurs[] = { "Allumer ou éteindre le séquenceur. Éteint, la Drum Machine attend des notes : clip, pads ou Drum Sequencer séparé.",
                                                    "Allumer ou éteindre les sons. Éteints, le séquenceur continue et peut piloter un autre instrument en MIDI (menu Export).", "" };
    x = 118;
    for (int i = 0; i < nbPages; ++i)
    {
        auto& b = bPages[(size_t) i];
        b.setButtonText (fr (nomsPages[i]));
        b.aide = fr (aidesPages[i]);
        b.aideMoteur = fr (aidesMoteurs[i]);
        b.moteur = moteurs[i] != nullptr ? processor.apvts.getParameter (moteurs[i]) : nullptr;
        b.setClickingTogglesState (true);
        b.setRadioGroupId (32);
        b.onClick = [this, i] { ouvrir (i); };
        b.setBounds (x, 8, 146, 28);
        x = b.getRight() + 4;
        entete.addAndMakeVisible (b);
    }
    bExport.setTooltip (fr ("Exporter : MIDI ou audio"));
    bExport.onClick = [this] { ouvrirExport (! panneauExport.isVisible()); };
    bBuild.setTooltip (fr ("Build est allumé : les autres pistes attendent leur étape. Un clic rend les séquences complètes."));
    bBuild.onClick = [this] { if (processor.buildActif()) processor.basculerBuild(); };
    bBuild.setBounds (582, 8, 250, 28);
    bSuspendus.setTooltip (fr ("Des effets du séquenceur sont suspendus (au-dessus de la grille de Séquences). Un clic les rend."));
    bSuspendus.onClick = [this] { processor.seq->suspendus = 0u; };
    bSuspendus.setBounds (838, 8, 190, 28);
    for (auto* b : { &bBuild, &bSuspendus })
    {
        b->setColour (juce::TextButton::buttonColourId, droz::ui::colours::text.withAlpha (0.16f));
        b->setColour (juce::TextButton::textColourOffId, droz::ui::colours::text);
        entete.addChildComponent (*b);
    }
    contenu.addAndMakeVisible (charge);
    charge.setBounds (largeurBase - droz::ui::metrics::margin - 76, hauteurBase - droz::ui::metrics::footer + 1, 76, droz::ui::metrics::footer - 1);
    charge.setTooltip (fr ("La part d'un cœur du processeur que le plugin prend en ce moment. Vers 70 %, le son risque de craquer."));
    contenu.addChildComponent (voile);
    voile.setBounds (0, droz::ui::metrics::header, largeurBase, hauteurBase - droz::ui::metrics::header);
    voile.touche = [this] { ouvrirExport (false); };
    contenu.addChildComponent (panneauExport);
    panneauExport.fermer = [this] { ouvrirExport (false); };
    panneauExport.avecAudio ({ [this] (int n, bool parGroupe) { exporterAudio (n, parGroupe); }, [this] { return processor.exporteur().occupe(); }, [this] { return processor.sortieMidi.load(); },
                               [this] {
                                   const bool oui = ! processor.sortieMidi.load();
                                   processor.sortieMidi = oui;
                                   processor.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
                                   c.dire (fr (oui ? "Les notes du séquenceur sortent aussi en MIDI." : "Sortie MIDI éteinte."));
                               } });
    bExport.setBounds (largeurBase - 236, 8, 96, 28);
    voyant.setBounds (largeurBase - 122, 12, 40, 20);
    for (auto* b : std::initializer_list<juce::Component*> { &bExport, &voyant })
        entete.addAndMakeVisible (*b);

    processor.exporteur().fini = [this] (const juce::Array<juce::File>& f) {
        if (panneauExport.isVisible())
            panneauExport.rafraichir(); // un autre export peut partir
        c.dire (f.isEmpty() ? fr ("Export impossible : le fichier n'a pas pu être écrit.")
                            : f.size() == 1 ? fr ("Exporté : ") + f[0].getFullPathName() : juce::String (f.size()) + fr (" fichiers exportés dans ") + f[0].getParentDirectory().getFullPathName());
    };

    look.curseursPoint = true; // la serie du live
    look.potardsCorps = true; // 02/01/2027, Zomban : « comme dans ccb rack »
    setWantsKeyboardFocus (true);
    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);
    onglets[0].setToggleState (true, juce::dontSendNotification);
    placer();
    c.selectionChange();
    const int voulue = processor.pageVue.load();
    ouvrir (voulue >= 0 ? voulue : processor.seqActif() ? (int) sequences : (int) synthese);
    battre();

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (730, 475, 2920, 1900);
    setSize (width, height);
    ready = true;
    carteGraphique = fichierDessin().loadFileAsString().startsWith ("carte");
    contenu.addMouseListener (&temoin, true);
    startTimerHz (30);
}

void PluginEditor::Temoin::noter (const char* quoi, const juce::MouseEvent& m)
{
    if (m.eventComponent == nullptr)
        return;
    juce::String t (quoi);
    t << ", page " << e.page << ", onglet " << e.onglet << " : ";
    int n = 0;
    for (auto* q = m.eventComponent; q != nullptr && q != &e && n < 4; q = q->getParentComponent(), ++n)
        t << typeid (*q).name() << " " << q->getName() << " < ";
    e.guet->noter (t + m.getEventRelativeTo (&e.contenu).getPosition().toString());
}

PluginEditor::~PluginEditor()
{
    guet->fenetre (this, nullptr);
    contenu.removeMouseListener (&temoin);
    processor.exporteur().fini = nullptr; // l'export en cours continue sans la fenetre
    stopTimer();
    ecranSnare.fermer(); // avant de rendre l'habillage
    pageSon.lacherPads();
    pageLive.lacher();
    processor.finirGestes(); // l'hote peut fermer la fenetre pendant un glisser
    setLookAndFeel (nullptr);
}

std::vector<juce::Component*> PluginEditor::surSynthese()
{
    return { &nomKit, &bBiblio, &bVarier, &ecart, &volume, &nomSon, &bSonBiblio, &bSonVarier, &bEcouter, &bAnnuler, &bRetablir, &bAide, &bTaille, &boite, &bandePas };
}

void PluginEditor::ouvrir (int laquelle)
{
    laquelle = juce::jlimit (0, (int) nbPages - 1, laquelle);
    cartes.fermer();
    ecranSnare.fermer();
    ouvrirExport (false);
    if (laquelle == page)
        return;
    if (page == live)
        pageLive.lacher();
    if (page == synthese)
        pageSon.lacherPads();
    page = laquelle;
    processor.pageVue = page;
    bPages[(size_t) page].setToggleState (true, juce::dontSendNotification);
    accorderBulles();
    seqVue.setVisible (page == sequences);
    colonne.setVisible (page == synthese);
    for (auto* b : surSynthese())
        b->setVisible (page == synthese);
    for (auto& b : onglets)
        b.setVisible (page == synthese);
    pageLive.setVisible (page == live);
    if (page == synthese)
        montrer (onglet);
    if (page == live)
        pageLive.rafraichir();
    contenu.repaint();
    if (page != sequences && isShowing())
        grabKeyboardFocus();
}

void PluginEditor::accorderBulles()
{
    const bool voulues = page != sequences || cartes.isVisible();
    if (voulues == (tooltips != nullptr))
        return;
    tooltips = nullptr;
    if (voulues)
    {
        tooltips = std::make_unique<juce::TooltipWindow> (&contenu);
        tooltips->setLookAndFeel (&look);
    }
}

void PluginEditor::placer()
{
    const auto g = seqVue.laGrille().getBounds();
    if (g == colonne.getBounds().withWidth (g.getWidth()) && ! zKit.isEmpty())
        return;
    colonne.setBounds (g.withWidth (Grille::largeurNoms));
    pistes.setBounds (0, 0, g.getWidth(), g.getHeight());
    // La piste choisie se montre au-dessus des pistes, ou dessous si la grille laisse la place la
    const int haut = juce::jmax (60, g.getY() - 8 - 52);
    const bool dessus = haut >= 128 + 8 + 76;
    zKit = { 16, 52, Grille::largeurNoms, dessus ? 128 : haut };
    auto k = zKit.reduced (12, 10);
    k.removeFromTop (16);
    auto l = k.removeFromTop (28);
    bVarier.setBounds (l.removeFromRight (30));
    l.removeFromRight (4);
    bBiblio.setBounds (l.removeFromRight (30));
    nomKit.setBounds (l.withTrimmedRight (6));
    k.removeFromTop (6);
    for (auto* s : { &ecart, &volume })
        s->setBounds (k.getHeight() >= 24 ? k.removeFromTop (28).withTrimmedLeft (84) : juce::Rectangle<int>());
    zChoisie = dessus ? juce::Rectangle<int> (16, zKit.getBottom() + 8, Grille::largeurNoms, haut - 128 - 8) : juce::Rectangle<int> (16, g.getBottom() + 8, Grille::largeurNoms, juce::jmax (0, 918 - g.getBottom() - 8));
    const bool place = zChoisie.getHeight() >= 76;
    if (! place)
        zChoisie = {};
    auto b = zChoisie.reduced (12, 10);
    b.removeFromTop (18);
    l = b.removeFromBottom (28);
    bSonVarier.setBounds (l.removeFromRight (place ? 30 : 0));
    l.removeFromRight (4);
    bSonBiblio.setBounds (l.removeFromRight (place ? 30 : 0));
    nomSon.setBounds (place ? l.withTrimmedRight (6) : juce::Rectangle<int>());
    bEcouter.setBounds (place ? juce::Rectangle<int> (zChoisie.getRight() - 12 - 84, zChoisie.getY() + 8, 84, 22) : juce::Rectangle<int>());
    contenu.repaint();
}

void PluginEditor::montrer (int o)
{
    onglet = juce::jlimit (0, (int) nbOnglets - 1, o);
    onglets[(size_t) onglet].setToggleState (true, juce::dontSendNotification);
    pages[(size_t) onglet]->rafraichir();
    for (int i = 0; i < nbOnglets; ++i)
        pages[(size_t) i]->setVisible (i == onglet);
    ouvrir (synthese);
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

juce::File PluginEditor::fichierDessin() { return ddm::Dossiers::dossierDonnees().getChildFile ("dessin.txt"); }

void PluginEditor::accorderDessin()
{
   #if JUCE_WINDOWS
    // 0 : le processeur dessine, 1 : Direct2D. Les fenetres de ce plugin seulement : JUCE est propre a chaque VST.
    for (int i = 0; i < juce::ComponentPeer::getNumPeers(); ++i)
        if (auto* f = juce::ComponentPeer::getPeer (i); f != nullptr && f->getCurrentRenderingEngine() != (carteGraphique ? 1 : 0))
            f->setCurrentRenderingEngine (carteGraphique ? 1 : 0);
   #endif
}

void PluginEditor::menuReglages()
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
   #if JUCE_WINDOWS
    m.addSeparator();
    m.addSectionHeader ("Affichage");
    m.addItem (2000, "Dessiner avec la carte graphique", true, carteGraphique);
    m.addItem (2001, fr ("Montrer le journal de la fenêtre"), ddm::Guet::fichier().existsAsFile());
   #endif
    m.setLookAndFeel (&look);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (bTaille), [garde = juce::Component::SafePointer<PluginEditor> (this)] (int r) {
        if (garde != nullptr && r == 2000)
        {
            garde->carteGraphique = ! garde->carteGraphique;
            fichierDessin().getParentDirectory().createDirectory();
            fichierDessin().replaceWithText (garde->carteGraphique ? "carte graphique" : "processeur");
        }
        else if (garde != nullptr && r == 2001)
            ddm::Guet::fichier().revealToUser();
        else if (garde != nullptr && r >= 1000)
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

void PluginEditor::dupliquerPiste (int de, int vers)
{
    if (vers < 0)
        return c.dire (fr ("C'est la dernière piste : rien dessous à remplacer."));
    const auto avant = processor.modele();
    if (! processor.seq->dupliquerPiste (de, vers))
        return c.dire (fr ("La piste du dessous est au cadenas : rien n'a changé."));
    c.dire (avant.nom (de) + fr (" recopiée à la place de ") + avant.nom (vers) + fr (". Ctrl + Z sur la page Séquences la rend."));
    c.choisir (vers);
}

void PluginEditor::ouvrirExport (bool oui)
{
    voile.setVisible (oui);
    panneauExport.setVisible (oui);
    if (! oui)
        return;
    panneauExport.rafraichir();
    panneauExport.setTopLeftPosition ((largeurBase - panneauExport.getWidth()) / 2, 72);
    voile.toFront (false);
    panneauExport.toFront (false);
}

void PluginEditor::Charge::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    g.setColour (part >= 70 ? droz::ui::colours::accent : droz::ui::colours::text);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (juce::String (part) + " %", r.removeFromRight (42), juce::Justification::centredRight, false);
    g.setColour (droz::ui::colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("CPU", r, juce::Justification::centredRight, false);
}

void PluginEditor::exporterAudio (int mesures, bool parGroupe)
{
    const auto nom = juce::File::createLegalFileName ("Droz " + c.m.nomKit + " " + juce::String (mesures) + " mesures.wav");
    chooser = std::make_unique<juce::FileChooser> ("Exporter en audio", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile (nom), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [garde = juce::Component::SafePointer<PluginEditor> (this), mesures, parGroupe] (const juce::FileChooser& fc) {
                              if (garde == nullptr || fc.getResult() == juce::File())
                                  return;
                              const bool parti = garde->processor.exporteur().lancer (garde->processor, fc.getResult(), mesures, parGroupe);
                              garde->panneauExport.rafraichir();
                              if (parti)
                                  garde->c.dire (fr ("Export en cours : la musique continue…"));
                          });
}

bool PluginEditor::keyPressed (const juce::KeyPress& k)
{
    for (int i = 0; i < nbPages; ++i)
        if (k.isKeyCode (juce::KeyPress::F1Key + i))
        {
            ouvrir (i);
            return true;
        }
    if (ecranSnare.isVisible())
        return ecranSnare.keyPressed (k);
    if (cartes.isVisible())
        return cartes.keyPressed (k);
    if (page == sequences) // elle a deja pris les siennes
        return false;
    if (page == synthese && onglet == bibliotheque && pageBiblio.touche (k))
        return true;
    if (const auto m = k.getModifiers(); page == synthese && (m.isCommandDown() || m.isCtrlDown()) && (k.getKeyCode() == 'D' || k.getKeyCode() == 'd'))
    {
        dupliquerPiste (c.piste, pistes.pisteDuDessous (c.piste));
        return true;
    }
    int numero = 0;
    using R = droz::ui::Raccourci;
    const auto r = droz::ui::lireTouche (k, numero);
    if (r == R::annuler || r == R::retablir)
        revenir (r == R::retablir);
    else if (r == R::aide)
        montrerAide();
    else if (r == R::outil && numero < nbOnglets && page == synthese) // pas d'outils ici : les chiffres ouvrent les onglets
        montrer (numero);
    else
        return false;
    return true;
}

void PluginEditor::montrerAide()
{
    const auto t = fr ("Trois pages : Séquences (F1) pour ce que joue la batterie, Synthèse (F2) pour ses sons, Live (F3) pour jouer. La piste choisie est la même partout. Le bouton rond d'un onglet éteint son moteur : le séquenceur, ou les sons.\n\n"
                       "En bas de la page Synthèse, les pas de la piste choisie : clic pour poser ou enlever, glisser en hauteur pour la vélocité.\n\n"
                       "Clic sur l'onde d'une piste : l'écouter. Double-clic : sa page Son. Clic droit : son menu.\n\n"
                       "Varier (le dé) tire autre chose : tout le kit en haut, un groupe sur son bandeau, un son sur sa tuile. Le curseur bleu règle l'écart. Le cadenas d'une piste la protège : le dé n'y touche plus.\n\n"
                       "Bibliothèque > Sons > Carte : promène-toi d'un son à l'autre pendant que le motif tourne. Molette : zoom. Glisser le vide : se déplacer. Proches : ceux qui ressemblent au son de la piste.\n\n"
                       "Derniers sons (sous la carte) : tout ce que tu as essayé, en temporaire. Flèches gauche et droite : le son d'avant, d'après. E : l'épingler. F, ou l'étoile : favori, gardé pour de bon.\n\n"
                       "Glisser un son sur une piste du bas le pose dessus. Sur la page Kit, glisser le nom d'une piste l'échange avec une autre.\n\n"
                       "Son : la page Son montre les douze réglages de chaque son et deux pads XY. Sur la page Kit, un clic sur le nom d'un réglage le remplace par un autre.\n\nMacros : elles sont toutes sur la page Live. Celles marquées d'une double flèche sont le même bouton que sur Séquences ou Synthèse. Un point cyan sur ces pages montre où une macro pousse un réglage.\n\n"
                       "Ajouter un dossier (même page) : tes samples prennent place sur la carte. Clic sur un dossier : le montrer ou le cacher. Ctrl + clic : lui seul.\n\n"
                       "Son > Présnare, Prékick ou Préperc : ce qui monte juste avant le coup.\n\n"
                       "Ctrl + D recopie la piste choisie (pas et son) sur celle du dessous. Ce que tu dessines dans la grille s'affiche et joue toujours tel quel, quelles que soient les macros et les variations. Varier repart de là.\n\n"
                       "Touches : F1 à F3 pages, 1 à 4 onglets, Ctrl + Z annuler, Ctrl + Maj + Z rétablir, ? aide.\n\n"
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
    accorderDessin();
    guet->fenetre (this, getWindowHandle());
    if (const auto r = processor.revision.load(); r != revisionVue)
    {
        revisionVue = r;
        processor.ouvrirAffichage(); // un projet d'avant la 0.5 rouvert fenetre ouverte
        c.m = processor.modele();
        nomKit.setTexte (c.m.nomKit);
        if (c.laPiste().active == 0)
            if (const auto o = c.ordre(); ! o.empty())
                c.choisir (o.front());
        pages[(size_t) onglet]->rafraichir();
        if (page == live)
            pageLive.rafraichir();
        contenu.repaint();
    }
    voyant.setRelie (processor.cosmogonyVivant.load());
    {
        const uint32_t sans = processor.seq->suspendus.load();
        const bool build = processor.buildActif() && (sans & SeqProcessor::eBuild) == 0;
        if (const auto t = build ? processor.seq->texteBuild() : juce::String(); build != bBuild.isVisible() || (build && t != bBuild.getButtonText()))
        {
            bBuild.setButtonText (t);
            bBuild.setVisible (build);
        }
        bSuspendus.setButtonText (fr (sans == SeqProcessor::telQuel ? "Tel quel" : "Effets suspendus"));
        bSuspendus.setVisible (sans != 0);
    }
    if (++toursCharge % 8 == 0) // quatre fois par seconde : lisible
    {
        const auto maintenant = juce::Time::getMillisecondCounter();
        if (const auto b = processor.nbBlocs.load(); std::exchange (blocsVus, b) != b)
            dateBlocs = maintenant;
        const int part = maintenant - dateBlocs < 600 ? juce::roundToInt (processor.charge.load() * 100.0f) : 0;
        if (std::exchange (charge.part, part) != part)
            charge.repaint();
    }
    if (page == synthese)
    {
        placer();
        bAnnuler.setEnabled (processor.peutAnnuler());
        bRetablir.setEnabled (processor.peutRetablir());
        nomSon.setTexte (c.m.nom (c.piste));
        pages[(size_t) onglet]->tic();
        bandePas.setAlpha (processor.seqActif() ? 1.0f : 0.4f);
        bandePas.tic();
        if (const auto e = c.empreinte (c.piste); e != empreinteChoisie && ! zChoisie.isEmpty())
        {
            empreinteChoisie = e;
            std::vector<float> g, d;
            c.rendreCoup (c.piste, g, d, 0.5f);
            ondeChoisie = ddm::ui::reduire (g, d, Grille::largeurNoms - 24);
            contenu.repaint (zChoisie);
        }
    }
    else if (page == live)
        pageLive.tic();
    accorderBulles();
    if (cartes.isVisible())
        cartes.tic();
    ecranSnare.tic();
    const bool ds = processor.sequenceurVivant.load(), ici = processor.seqActif(), sons = bPages[synthese].allume();
    if (ds != dsVu || ici != seqVu || sons != sonVu || (tempsMessage > 0 && --tempsMessage == 0))
    {
        dsVu = ds;
        if (ici != seqVu || sons != sonVu)
            entete.repaint();
        seqVu = ici;
        sonVu = sons;
        if (tempsMessage == 0)
            message = {};
        direPied();
    }
}

void PluginEditor::OngletPage::paintButton (juce::Graphics& g, bool survol, bool appui)
{
    auto& lf = getLookAndFeel();
    lf.drawButtonBackground (g, *this, findColour (getToggleState() ? buttonOnColourId : buttonColourId), survol, appui);
    auto r = getLocalBounds();
    const auto c = findColour (getToggleState() ? textColourOnId : textColourOffId);
    if (moteur != nullptr)
    {
        // un interrupteur : cercle ouvert en haut, et son trait
        const auto m = r.removeFromRight (zone).toFloat().getCentre();
        const bool oui = allume();
        juce::Path p;
        p.addCentredArc (m.x - 2.0f, m.y + 0.5f, 5.2f, 5.2f, 0.0f, 0.75f, juce::MathConstants<float>::twoPi - 0.75f, true);
        p.startNewSubPath (m.x - 2.0f, m.y - 6.5f);
        p.lineTo (m.x - 2.0f, m.y - 0.5f);
        g.setColour (surMoteur() ? (getToggleState() ? c : droz::ui::colours::text) : oui ? (getToggleState() ? c : droz::ui::colours::accent) : c.withMultipliedAlpha (0.45f));
        g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        r.removeFromLeft (8);
    }
    g.setColour (c.withMultipliedAlpha (allume() ? 1.0f : 0.4f)); // eteint : grise, pas barre
    g.setFont (lf.getTextButtonFont (*this, getHeight()));
    g.drawText (droz::ui::upper (getButtonText()), r, juce::Justification::centred, false);
}

void PluginEditor::OngletPage::mouseUp (const juce::MouseEvent& e)
{
    // l'interrupteur ne change pas de page
    if (moteur != nullptr && e.getMouseDownX() >= getWidth() - zone && e.x >= getWidth() - zone && getLocalBounds().contains (e.getPosition()))
    {
        moteur->beginChangeGesture();
        moteur->setValueNotifyingHost (allume() ? 0.0f : 1.0f);
        moteur->endChangeGesture();
        setState (buttonNormal);
        repaint();
        return;
    }
    juce::TextButton::mouseUp (e);
}

void PluginEditor::direPied() { contenu.repaint (0, hauteurBase - 24, largeurBase, 24); }

void PluginEditor::Entete::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);
    droz::ui::drawHeader (g, getLocalBounds(), "Drum Machine", JucePlugin_VersionString);
}

void PluginEditor::peindre (juce::Graphics& g)
{
    namespace couleurs = droz::ui::colours;
    g.fillAll (couleurs::background);
    if (page == sequences)
        return;
    juce::String etat = message;
    if (etat.isEmpty())
        etat = juce::String (c.m.nbActives()) + " pistes sur 16" + (seqVu ? fr (" · jouées par le séquenceur") : dsVu ? fr (" · séquenceur éteint, jouées par un autre Drum Sequencer") : fr (" · séquenceur éteint, en attente de notes : pads, clip ou Drum Sequencer"))
               + (sonVu ? juce::String() : fr (" · sons éteints"));
    droz::ui::drawFooter (g, { 0, 0, largeurBase, hauteurBase }, etat);
    if (page != synthese)
        return;
    droz::ui::drawPanel (g, zKit);
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (colonne.getBounds().toFloat(), droz::ui::metrics::corner);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("KIT", zKit.getX() + 12, zKit.getY() + 6, 100, 18, juce::Justification::centredLeft);
    g.setFont (droz::ui::body (12.0f));
    for (auto [s, nom] : { std::pair { &ecart, "Écart du dé" }, { &volume, "Volume" } })
        if (! s->getBounds().isEmpty())
            g.drawText (fr (nom), zKit.getX() + 12, s->getY(), 80, s->getHeight(), juce::Justification::centredLeft);
    if (zChoisie.isEmpty())
        return;
    droz::ui::drawPanel (g, zChoisie);
    g.setColour (couleurs::text);
    g.setFont (droz::ui::body (14.0f));
    g.drawText (fr (droz::kit::info (c.laPiste().son).nom), zChoisie.getX() + 12, zChoisie.getY() + 8, 170, 22, juce::Justification::centredLeft, true);
    if (const auto z = zChoisie.reduced (12, 0).withTop (zChoisie.getY() + 34).withBottom (nomSon.getY() - 6); z.getHeight() > 16)
        ddm::ui::dessinerOnde (g, z.toFloat(), ondeChoisie, ddm::ui::couleurGroupe (c.m.r, c.laPiste().groupe));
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
