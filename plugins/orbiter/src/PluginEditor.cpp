#include "PluginEditor.h"

namespace
{
namespace c = droz::ui::colours;
namespace m = droz::ui::metrics;

juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

/** Nom de note (do re mi) d'une hauteur MIDI, pour les reperes du rouleau. */
juce::String nomNote (int h)
{
    return fr (gen::nomTonique (((h % 12) + 12) % 12)) + juce::String (h / 12 - 1);
}
} // namespace

//==============================================================================
void VuePartie::draw (juce::Graphics& g, juce::Rectangle<float> zone, double)
{
    processor.lireVue (*vue);
    const auto& v = *vue;
    const auto& h = v.harmonie;
    const auto& t = v.table;
    const double cycle = juce::jmax (1.0, t.cycle);

    auto z = zone.reduced (8.0f);
    auto bandeGrille = z.removeFromTop (22.0f);
    z.removeFromTop (4.0f);
    auto bandeNoms = z.removeFromLeft (34.0f);
    auto x = [&] (double noires) { return z.getX() + (float) (noires / cycle) * z.getWidth(); };

    // La grille : une case par accord, son chiffrage
    g.setFont (droz::ui::body (12.0f));
    for (int i = 0; i < h.nbCases; ++i)
    {
        const auto& ca = h.cases[(size_t) i];
        const float x0 = x (ca.debut), x1 = x (ca.debut + ca.duree);
        juce::Rectangle<float> r (x0, bandeGrille.getY(), x1 - x0, bandeGrille.getHeight());
        const bool joue = v.lecture && v.position >= ca.debut && v.position < ca.debut + ca.duree;
        g.setColour (c::line);
        g.drawRoundedRectangle (r.reduced (1.0f), m::corner, 1.0f);
        g.setColour (joue ? c::accent : c::text);
        g.drawText (fr (gen::chiffrage (h, ca.accord).c_str()), r, juce::Justification::centred, false);
        g.setColour (c::line);
        g.drawVerticalLine ((int) x0, z.getY(), z.getBottom());
    }

    // Les mesures (pointilles fins)
    g.setColour (c::line.withAlpha (0.5f));
    for (double b = 4.0; b < cycle; b += 4.0)
        g.drawVerticalLine ((int) x (b), z.getY(), z.getBottom());

    if (t.nb <= 0)
    {
        g.setColour (c::dim);
        g.drawText (fr ("La partie s'écrit…"), z, juce::Justification::centred);
        return;
    }

    // Registre occupe
    int bas = 127, haut = 0;
    for (int i = 0; i < t.nb; ++i)
    {
        bas = juce::jmin (bas, (int) t.notes[(size_t) i].hauteur);
        haut = juce::jmax (haut, (int) t.notes[(size_t) i].hauteur);
    }
    bas -= 2;
    haut += 2;
    const float hauteurLigne = z.getHeight() / (float) (haut - bas + 1);
    auto y = [&] (int note) { return z.getBottom() - (float) (note - bas + 1) * hauteurLigne; };

    // Reperes des do
    g.setFont (droz::ui::body (10.0f));
    for (int n = bas; n <= haut; ++n)
        if (n % 12 == h.tonique % 12)
        {
            g.setColour (c::line.withAlpha (0.6f));
            g.drawHorizontalLine ((int) (y (n) + hauteurLigne), z.getX(), z.getRight());
            g.setColour (c::dim);
            g.drawText (nomNote (n), bandeNoms.withY (y (n)).withHeight (hauteurLigne).toNearestInt(), juce::Justification::centredLeft, false);
        }

    // Les notes : blanches, orange quand elles sonnent
    for (int i = 0; i < t.nb; ++i)
    {
        const auto& n = t.notes[(size_t) i];
        const float x0 = x (n.debut), x1 = juce::jmax (x0 + 2.0f, x (n.fin));
        const bool sonne = v.lecture && v.position >= n.debut && v.position < n.fin;
        g.setColour ((sonne ? c::accent : c::text).withAlpha (0.35f + 0.65f * (float) n.force / 127.0f));
        g.fillRoundedRectangle (x0, y (n.hauteur) + 1.0f, x1 - x0 - 1.0f, juce::jmax (2.0f, hauteurLigne - 2.0f), 1.5f);
    }

    // Tete de lecture
    if (v.lecture)
    {
        g.setColour (c::accent);
        g.fillRect (x (std::fmod (v.position, cycle)) - 1.0f, zone.getY(), 2.0f, zone.getHeight());
    }
    if (v.gele)
    {
        g.setColour (c::accent);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText ("FREEZE", zone.reduced (10.0f).removeFromBottom (14.0f), juce::Justification::centredRight);
    }
}

//==============================================================================
void LigneCourbe::Apercu::draw (juce::Graphics& g, juce::Rectangle<float> zone, double)
{
    const auto n = "c" + juce::String (index + 1) + "_";
    const int f = (int) processor.apvts.getRawParameterValue (n + "famille")->load();
    const int m = juce::jlimit (1, 8, (int) processor.apvts.getRawParameterValue (n + "forme")->load());
    if (f * 16 + m != cle)
    {
        droz::courbes::generer (f, droz::courbes::membre (f, m - 1), courbe);
        cle = f * 16 + m;
    }
    auto z = zone.reduced (4.0f, 3.0f);
    juce::Path p;
    for (int i = 0; i <= 80; ++i)
    {
        const float x = (float) i / 80.0f;
        const float y = z.getBottom() - courbe.valeur (juce::jmin (x, 0.9999f)) * z.getHeight();
        if (i == 0)
            p.startNewSubPath (z.getX(), y);
        else
            p.lineTo (z.getX() + x * z.getWidth(), y);
    }
    const bool actif = processor.valeurCourbe (index) >= 0;
    g.setColour (actif ? droz::ui::colours::track (index) : droz::ui::colours::line);
    g.strokePath (p, juce::PathStrokeType (droz::ui::metrics::stroke));
    if (actif)
    {
        const float x = z.getX() + processor.phaseCourbe (index) * z.getWidth();
        g.setColour (droz::ui::colours::accent);
        g.fillRect (x - 1.0f, zone.getY(), 2.0f, zone.getHeight());
    }
}

LigneCourbe::LigneCourbe (PluginProcessor& p, int i) : processor (p), index (i), apercu (p, i)
{
    auto& s = processor.apvts;
    const auto n = "c" + juce::String (index + 1) + "_";
    addAndMakeVisible (apercu);
    for (int f = 0; f < droz::courbes::nombreFamilles; ++f)
        famille.addItem (juce::String::fromUTF8 (droz::courbes::nomFamille (f)), f + 1);
    for (int m = 1; m <= droz::courbes::membresParFamille; ++m)
        forme.addItem ("Forme " + juce::String (m), m);
    mesures.addItemList ({ "1 mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures" }, 1);
    famille.setTooltip (juce::String::fromUTF8 ("La famille de formes (moteur de Biocycles)."));
    forme.setTooltip (juce::String::fromUTF8 ("Une des 8 formes choisies de la famille."));
    mesures.setTooltip (juce::String::fromUTF8 ("La longueur d'un tour de courbe, calée sur la mesure."));
    cc.setTooltip (juce::String::fromUTF8 ("Le numéro de CC envoyé (74 = filtre sur la plupart des synthés)."));
    base.setTooltip (juce::String::fromUTF8 ("La valeur autour de laquelle la courbe bouge. Double-clic : 64."));
    dose.setTooltip (juce::String::fromUTF8 ("Combien la courbe bouge : 0 = éteinte. C'est la macro. Double-clic : 0."));
    for (auto* c : std::initializer_list<juce::Component*> { &famille, &forme, &mesures, &cc, &base, &dose })
        addAndMakeVisible (c);
    aFamille = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, n + "famille", famille);
    aMesures = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, n + "mesures", mesures);
    aCc = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, n + "cc", cc);
    aBase = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, n + "base", base);
    aDose = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, n + "dose", dose);
    // forme : parametre entier 1-8 relie a la liste a la main (memes valeurs)
    auto* pf = s.getParameter (n + "forme");
    forme.setSelectedId ((int) pf->convertFrom0to1 (pf->getValue()), juce::dontSendNotification);
    forme.onChange = [pf, this] { pf->setValueNotifyingHost (pf->convertTo0to1 ((float) forme.getSelectedId())); };
    cc.textFromValueFunction = [] (double v) { return "CC " + juce::String ((int) v); };
    cc.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789").getDoubleValue(); };
    base.textFromValueFunction = [] (double v) { return "base " + juce::String ((int) v); };
    base.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789").getDoubleValue(); };
    dose.textFromValueFunction = [] (double v) { return "dose " + juce::String ((int) v) + " %"; };
    dose.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789").getDoubleValue(); };
    for (auto* sl : { &cc, &base, &dose })
    {
        sl->setTextBoxStyle (sl == &cc ? juce::Slider::TextBoxLeft : juce::Slider::TextBoxRight, false, sl == &dose ? 92 : 70, droz::ui::metrics::row);
        sl->updateText();
    }
}

void LigneCourbe::paint (juce::Graphics& g)
{
    g.setColour (droz::ui::colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (juce::String (index + 1), getLocalBounds().removeFromLeft (20), juce::Justification::centred);
}

void LigneCourbe::resized()
{
    auto r = getLocalBounds();
    r.removeFromLeft (24);
    apercu.setBounds (r.removeFromLeft (juce::jmin (150, r.getWidth() / 6)));
    r.removeFromLeft (8);
    const int h = droz::ui::metrics::row;
    auto ligne = r.withSizeKeepingCentre (r.getWidth(), h);
    const int w = ligne.getWidth();
    famille.setBounds (ligne.removeFromLeft (w * 18 / 100));
    ligne.removeFromLeft (6);
    forme.setBounds (ligne.removeFromLeft (w * 12 / 100));
    ligne.removeFromLeft (6);
    mesures.setBounds (ligne.removeFromLeft (w * 13 / 100));
    ligne.removeFromLeft (6);
    cc.setBounds (ligne.removeFromLeft (w * 17 / 100));
    ligne.removeFromLeft (6);
    base.setBounds (ligne.removeFromLeft (ligne.getWidth() / 2));
    ligne.removeFromLeft (6);
    dose.setBounds (ligne);
}

//==============================================================================
juce::Component* PluginEditor::ajouterMenu (juce::ComboBox& b, const juce::String& aide)
{
    b.setTooltip (aide);
    addAndMakeVisible (b);
    return &b;
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    auto& s = processor.apvts;
    addAndMakeVisible (visuel);
    addAndMakeVisible (voyant);

    for (auto* o : { &ongletJeu, &ongletCourbes, &ongletMemoires, &ongletSortie })
    {
        o->setClickingTogglesState (false);
        addAndMakeVisible (*o);
    }
    ongletJeu.setTooltip (fr ("Le jeu : rôle, idée, vie, énergie, gestes."));
    ongletSortie.setTooltip (fr ("La sortie : canaux MIDI, bus suivi, freeze, écoute."));
    ongletMemoires.setTooltip (fr ("Les mémoires : 16 cases par Galaxie, rappelées par Cosmogony ou au clic, avec leur Program Change."));
    ongletJeu.onClick = [this] { montrerPage (0); };
    ongletCourbes.setTooltip (fr ("Les courbes CC : 4 macros, jusqu'à 8, avec les formes de Biocycles."));
    ongletCourbes.onClick = [this] { montrerPage (3); };
    for (int c = 0; c < PluginProcessor::nbCourbes; ++c)
    {
        lignes.push_back (std::make_unique<LigneCourbe> (processor, c));
        addChildComponent (*lignes.back());
    }
    plusCourbe.setTooltip (fr ("Ajoute une courbe (jusqu'à 8)."));
    moinsCourbe.setTooltip (fr ("Retire la dernière courbe (4 au moins)."));
    plusCourbe.onClick = [this] { processor.courbesVisibles = juce::jmin (PluginProcessor::nbCourbes, processor.courbesVisibles.load() + 1); montrerPage (3); };
    moinsCourbe.onClick = [this] { processor.courbesVisibles = juce::jmax (4, processor.courbesVisibles.load() - 1); montrerPage (3); };
    addChildComponent (plusCourbe);
    addChildComponent (moinsCourbe);

    static const char* nomsDes[5] = { "Rythme", "Hauteurs", "Timbre", "Vie", "Tout" };
    for (int d = 0; d < 5; ++d)
    {
        auto& b = des[(size_t) d];
        b.setButtonText (fr (nomsDes[d]));
        b.setTooltip (fr ("Dé : clic = petite dose (on bouge autour), Maj-clic = grande dose (on tire dans toute la plage). Notes 56 à 60. Revenir annule les hauteurs."));
        b.onClick = [this, d]
        {
            const bool grand = juce::ModifierKeys::getCurrentModifiers().isShiftDown() || d == 4;
            processor.lancerDe ((PluginProcessor::Groupe) d, grand);
        };
        addAndMakeVisible (b);
    }
    ongletMemoires.onClick = [this] { montrerPage (2); };
    ongletSortie.onClick = [this] { montrerPage (1); };

    // Memoires
    for (int gx = 0; gx < PluginProcessor::nbGalaxies; ++gx)
        galaxie.addItem ("Galaxy " + juce::String (gx + 1), gx + 1);
    galaxie.setTooltip (fr ("La Galaxie dont on voit les 16 cases. Cosmogony la choisit quand il arme un snapshot."));
    galaxie.onChange = [this] { processor.galaxie = galaxie.getSelectedItemIndex(); majCases(); };
    addAndMakeVisible (galaxie);
    for (int c = 0; c < PluginProcessor::nbCasesMemoire; ++c)
    {
        auto& b = cases[(size_t) c];
        b.setTooltip (fr ("Clic : choisir cette case et la rappeler si elle est pleine (à la quantif). Cosmogony la rappelle au snapshot de la même case."));
        b.onClick = [this, c]
        {
            processor.caseChoisie = c;
            processor.rappeler (processor.galaxie.load() * PluginProcessor::nbCasesMemoire + c);
            majCases();
        };
        addAndMakeVisible (b);
    }
    garderIci.setTooltip (fr ("Range le jeu actuel (rôle, idée, vie, Program Change) dans la case choisie (note 53)."));
    garderIci.onClick = [this] { processor.demander (PluginProcessor::Geste::garder); };
    effacer.setTooltip (fr ("Vide la case choisie."));
    effacer.onClick = [this]
    {
        processor.effacer (processor.galaxie.load() * PluginProcessor::nbCasesMemoire + processor.caseChoisie.load());
        majCases();
    };
    addAndMakeVisible (garderIci);
    addAndMakeVisible (effacer);
    pc.setTooltip (fr ("Envoie Bank MSB, Bank LSB puis le Program Change quand ils changent ou qu'une mémoire bascule. Analog Lab V les suit (pas Analog Lab Play)."));
    sel.setTooltip (fr ("Envoie un CC pour un sélecteur d'instruments de Bitwig : la solution pour Vital, qui ignore les Program Change."));
    addAndMakeVisible (pc);
    addAndMakeVisible (sel);
    for (auto* k : { &pcMsb, &pcLsb, &pcProg, &selCc, &selVal })
        addAndMakeVisible (*k);
    aPc = std::make_unique<Bouton> (s, "pc", pc);
    aSel = std::make_unique<Bouton> (s, "sel", sel);
    aPcMsb = std::make_unique<Slider> (s, "pc_msb", pcMsb.slider);
    aPcLsb = std::make_unique<Slider> (s, "pc_lsb", pcLsb.slider);
    aPcProg = std::make_unique<Slider> (s, "pc_prog", pcProg.slider);
    aSelCc = std::make_unique<Slider> (s, "sel_cc", selCc.slider);
    aSelVal = std::make_unique<Slider> (s, "sel_val", selVal.slider);

    // Menus remplis depuis les parametres (memes libelles)
    auto remplir = [&] (juce::ComboBox& b, const char* id)
    {
        if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
            b.addItemList (choix->choices, 1);
    };
    remplir (role, "role");
    remplir (moteur, "moteur");
    remplir (style, "style");
    remplir (energieSource, "energie_source");
    remplir (quantif, "quantif");
    remplir (kick, "kick");
    ajouterMenu (kick, fr ("Sub et basse face au kick du Drum Sequencer : Ignore, Suit (joue avec les frappes) ou Évite (laisse la place)."));
    aKick = std::make_unique<Combo> (s, "kick", kick);
    ajouterMenu (role, fr ("Le rôle joué : sub, basse, drone, pad, accords, arpège, lead ou contrechant."));
    ajouterMenu (jeu, fr ("La façon de jouer le rôle (les jeux de Compost)."));
    ajouterMenu (moteur, fr ("Compost : écrit d'après la grille. Markov : réécrit les intervalles de l'idée (rôles à une voix)."));
    ajouterMenu (style, fr ("Le style d'écriture. Suit Cosmogony : prend le style choisi là-bas."));
    ajouterMenu (energieSource, fr ("D'où vient l'énergie : le bus de Cosmogony, l'énergie générale, ou la valeur fixe."));
    ajouterMenu (quantif, fr ("Quand un changement d'idée prend effet : au temps, à la mesure, ou en fin de grille."));
    aRole = std::make_unique<Combo> (s, "role", role);
    aMoteur = std::make_unique<Combo> (s, "moteur", moteur);
    aStyle = std::make_unique<Combo> (s, "style", style);
    aEnergieSource = std::make_unique<Combo> (s, "energie_source", energieSource);
    aQuantif = std::make_unique<Combo> (s, "quantif", quantif);

    // Jeu : sa liste depend du role, le parametre est l'index
    jeu.onChange = [this]
    {
        if (auto* pj = processor.apvts.getParameter ("jeu"))
        {
            const int i = jeu.getSelectedItemIndex();
            if (i >= 0)
                pj->setValueNotifyingHost (pj->convertTo0to1 ((float) i));
        }
    };

    for (auto* k : { &vie, &octave, &energieFixe, &canal, &canalCmd, &bus, &freezeMesures })
        addAndMakeVisible (*k);
    aVie = std::make_unique<Slider> (s, "vie", vie.slider);
    aOctave = std::make_unique<Slider> (s, "octave", octave.slider);
    aEnergieFixe = std::make_unique<Slider> (s, "energie_fixe", energieFixe.slider);
    aCanal = std::make_unique<Slider> (s, "canal", canal.slider);
    aCanalCmd = std::make_unique<Slider> (s, "canal_cmd", canalCmd.slider);
    aBus = std::make_unique<Slider> (s, "bus", bus.slider);
    aFreezeMesures = std::make_unique<Slider> (s, "freeze_mesures", freezeMesures.slider);

    regenerer.setTooltip (fr ("Nouvelle idée (note 48). Revenir la défait."));
    muter.setTooltip (fr ("Fait évoluer l'idée sans la jeter (note 49)."));
    revenir.setTooltip (fr ("Revient à l'idée d'avant (note 50), jusqu'à 10 pas."));
    garder.setTooltip (fr ("Garde l'idée dans la mémoire armée (note 53)."));
    freeze.setTooltip (fr ("Fige la partie et la boucle (note 51). La grille continue derrière."));
    regenerer.onClick = [this] { processor.demander (PluginProcessor::Geste::regenerer); };
    muter.onClick = [this] { processor.demander (PluginProcessor::Geste::muter); };
    revenir.onClick = [this] { processor.demander (PluginProcessor::Geste::revenir); };
    garder.onClick = [this] { processor.demander (PluginProcessor::Geste::garder); };
    freeze.setClickingTogglesState (true);
    for (auto* b : { &regenerer, &muter, &revenir, &garder, &freeze })
        addAndMakeVisible (*b);
    aFreeze = std::make_unique<Bouton> (s, "freeze", freeze);

    ecoute.setTooltip (fr ("Une petite voix d'esquisse dans le plugin, pour entendre la partie sans synthé."));
    addAndMakeVisible (ecoute);
    aEcoute = std::make_unique<Bouton> (s, "ecoute", ecoute);

    remplirJeux();
    montrerPage (processor.pageAffichee.load());

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (docs/PIEGES.md).
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (640, 448, 2000, 1400);
    setSize (width, height);
    ready = true;
    timerCallback();
    startTimerHz (10);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PluginEditor::remplirJeux()
{
    const int r = (int) processor.apvts.getRawParameterValue ("role")->load();
    const int j = (int) processor.apvts.getRawParameterValue ("jeu")->load();
    if (r != roleAffiche)
    {
        roleAffiche = r;
        jeu.clear (juce::dontSendNotification);
        int id = 1;
        for (auto* nom : gen::jeux ((gen::Role) r))
            jeu.addItem (fr (nom), id++);
    }
    const int i = juce::jlimit (0, juce::jmax (0, jeu.getNumItems() - 1), j);
    if (jeu.getSelectedItemIndex() != i)
        jeu.setSelectedItemIndex (i, juce::dontSendNotification);
}

void PluginEditor::majCases()
{
    const int gx = processor.galaxie.load();
    if (galaxie.getSelectedItemIndex() != gx)
        galaxie.setSelectedItemIndex (gx, juce::dontSendNotification);
    const int choisie = processor.caseChoisie.load(), jouee = processor.caseJouee.load();
    for (int c = 0; c < PluginProcessor::nbCasesMemoire; ++c)
    {
        const int idx = gx * PluginProcessor::nbCasesMemoire + c;
        auto& b = cases[(size_t) c];
        const bool pleine = processor.estPleine (idx);
        auto texte = juce::String (c + 1);
        if (c == choisie)
            texte = "[ " + texte + " ]";
        if (b.getButtonText() != texte)
            b.setButtonText (texte);
        b.setToggleState (idx == jouee, juce::dontSendNotification);
        b.setAlpha (pleine || c == choisie ? 1.0f : 0.45f);
    }
}

void PluginEditor::montrerPage (int p)
{
    page = p;
    processor.pageAffichee = p;
    ongletJeu.setToggleState (page == 0, juce::dontSendNotification);
    ongletSortie.setToggleState (page == 1, juce::dontSendNotification);
    ongletMemoires.setToggleState (page == 2, juce::dontSendNotification);
    ongletCourbes.setToggleState (page == 3, juce::dontSendNotification);
    visuel.setVisible (page != 3);
    for (int c = 0; c < (int) lignes.size(); ++c)
        lignes[(size_t) c]->setVisible (page == 3 && c < processor.courbesVisibles.load());
    plusCourbe.setVisible (page == 3);
    moinsCourbe.setVisible (page == 3);
    for (auto& b : des)
        b.setVisible (page == 0);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &galaxie, &garderIci, &effacer, &pc, &sel, &pcMsb, &pcLsb, &pcProg, &selCc, &selVal })
        c->setVisible (page == 2);
    for (auto& b : cases)
        b.setVisible (page == 2);
    resized();
    for (juce::Component* c : std::initializer_list<juce::Component*> { &role, &jeu, &moteur, &style, &energieSource, &quantif, &kick,
                                                                         &vie, &octave, &energieFixe, &regenerer, &muter, &revenir, &garder, &freeze })
        c->setVisible (page == 0);
    for (juce::Component* c : std::initializer_list<juce::Component*> { &canal, &canalCmd, &bus, &freezeMesures, &ecoute })
        c->setVisible (page == 1);
    repaint();
}

void PluginEditor::timerCallback()
{
    remplirJeux();
    majCases();
    PluginProcessor::Vue v;
    processor.lireVue (v);
    const auto& h = v.harmonie;
    voyant.setRelie (v.relie, fr (gen::nomTonique (h.tonique)) + " " + fr (droz::boson::gammes()[(size_t) juce::jlimit (0, (int) droz::boson::gammes().size() - 1, h.rangGamme)].nom));
    juce::String texte = (v.relie ? fr ("Suit Cosmogony") : fr ("Seul (grille de secours)"))
                         + fr ("  ·  énergie ") + juce::String (v.palier + 1) + "/5";
    {
        static const char* noms[] = { "", "ambient", "dub techno", "tech", "dubstep", "IDM", "folktronica" };
        if (v.style > 0 && v.style < 7)
            texte += fr ("  ·  style ") + noms[v.style];
    }
    if (v.arcMesures > 0.0f)
        texte += fr ("  ·  arc ") + juce::String (juce::roundToInt (v.arcPhase * 100.0f)) + " % de " + juce::String (juce::roundToInt (v.arcMesures)) + " mesures";
    if (v.message.isNotEmpty())
        texte += "  ·  " + v.message;
    if (texte != pied)
    {
        pied = texte;
        repaint (getLocalBounds().removeFromBottom (m::footer));
    }
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (c::background);
    auto name = fr (JucePlugin_Name);
    if (name.startsWithIgnoreCase ("droz "))
        name = name.substring (5);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), name, JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, pied);

    // Cadres de la page
    area.removeFromBottom (m::footer);
    if (page == 3)
    {
        auto z = area.reduced (m::margin);
        z.removeFromTop (m::row + m::gap);
        droz::ui::drawPanel (g, z, fr ("Courbes CC (dose = macro)"));
        return;
    }
    auto bas = area.reduced (m::margin).removeFromBottom (m::knobHeight + 2 * m::gap + 18 + m::row + m::gap);
    if (page == 0)
    {
        auto gauche = bas.removeFromLeft (bas.getWidth() * 3 / 5);
        bas.removeFromLeft (m::gap);
        droz::ui::drawPanel (g, gauche, fr ("Idée"));
        droz::ui::drawPanel (g, bas, fr ("Vie et énergie"));
    }
    else if (page == 2)
    {
        auto gauche = bas.removeFromLeft (bas.getWidth() / 2);
        bas.removeFromLeft (m::gap);
        droz::ui::drawPanel (g, gauche, fr ("Mémoires"));
        droz::ui::drawPanel (g, bas, fr ("Preset du synthé"));
    }
    else
    {
        droz::ui::drawPanel (g, bas, fr ("Sortie MIDI"));
    }
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }

    auto area = getLocalBounds();
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area = area.reduced (m::margin);

    // Onglets + voyant
    auto haut = area.removeFromTop (m::row);
    voyant.setBounds (haut.removeFromRight (60));
    ongletJeu.setBounds (haut.removeFromLeft (110));
    haut.removeFromLeft (4);
    ongletCourbes.setBounds (haut.removeFromLeft (110));
    haut.removeFromLeft (4);
    ongletMemoires.setBounds (haut.removeFromLeft (110));
    haut.removeFromLeft (4);
    ongletSortie.setBounds (haut.removeFromLeft (110));
    area.removeFromTop (m::gap);

    if (page == 3)
    {
        auto z = area.reduced (m::gap);
        z.removeFromTop (18);
        auto boutons = z.removeFromBottom (m::row);
        moinsCourbe.setBounds (boutons.removeFromRight (110));
        boutons.removeFromRight (6);
        plusCourbe.setBounds (boutons.removeFromRight (110));
        z.removeFromBottom (m::gap);
        const int hl = juce::jmin (64, z.getHeight() / PluginProcessor::nbCourbes);
        for (int c = 0; c < (int) lignes.size(); ++c)
            lignes[(size_t) c]->setBounds (z.removeFromTop (hl).reduced (0, 3));
        return;
    }
    auto bas = area.removeFromBottom (m::knobHeight + 2 * m::gap + 18 + m::row + m::gap);
    area.removeFromBottom (m::gap);
    visuel.setBounds (area);

    if (page == 0)
    {
        auto gauche = bas.removeFromLeft (bas.getWidth() * 3 / 5).reduced (m::gap);
        bas.removeFromLeft (m::gap);
        auto droite = bas.reduced (m::gap);
        gauche.removeFromTop (18);
        droite.removeFromTop (18);

        // Idee : 4 menus en 2 rangees, puis les gestes
        auto r1 = gauche.removeFromTop (m::row);
        const int w = (r1.getWidth() - m::gap) / 2;
        role.setBounds (r1.removeFromLeft (w));
        r1.removeFromLeft (m::gap);
        jeu.setBounds (r1);
        gauche.removeFromTop (8);
        auto r2 = gauche.removeFromTop (m::row);
        moteur.setBounds (r2.removeFromLeft (w));
        r2.removeFromLeft (m::gap);
        style.setBounds (r2);
        gauche.removeFromTop (8);
        auto r3 = gauche.removeFromTop (m::row);
        quantif.setBounds (r3.removeFromLeft (juce::jmin (w, 150)));
        r3.removeFromLeft (m::gap);
        const int wd = (r3.getWidth() - 4 * 4) / 5;
        for (auto& b : des)
        {
            b.setBounds (r3.removeFromLeft (wd));
            r3.removeFromLeft (4);
        }
        auto gestes = gauche.removeFromBottom (m::row);
        const int wb = (gestes.getWidth() - 4 * 6) / 5;
        for (auto* b : { &regenerer, &muter, &revenir, &garder, &freeze })
        {
            b->setBounds (gestes.removeFromLeft (wb));
            gestes.removeFromLeft (6);
        }

        // Vie et energie : 3 potards + la source
        auto knobs = droite.removeFromTop (m::knobHeight);
        for (auto* k : { &vie, &octave, &energieFixe })
        {
            k->setBounds (knobs.removeFromLeft (m::knobWidth));
            knobs.removeFromLeft (m::gap);
        }
        droite.removeFromTop (8);
        auto rs = droite.removeFromTop (m::row);
        energieSource.setBounds (rs.removeFromLeft (juce::jmin (200, rs.getWidth() / 2 - 4)));
        rs.removeFromLeft (8);
        kick.setBounds (rs.withWidth (juce::jmin (200, rs.getWidth())));
    }
    else if (page == 2)
    {
        auto gauche = bas.removeFromLeft (bas.getWidth() / 2).reduced (m::gap);
        bas.removeFromLeft (m::gap);
        auto droite = bas.reduced (m::gap);
        gauche.removeFromTop (18);
        droite.removeFromTop (18);
        auto r1 = gauche.removeFromTop (m::row);
        galaxie.setBounds (r1.removeFromLeft (160));
        r1.removeFromLeft (m::gap);
        effacer.setBounds (r1.removeFromRight (100));
        r1.removeFromRight (6);
        garderIci.setBounds (r1.removeFromRight (120));
        gauche.removeFromTop (m::gap);
        const int hc = juce::jmin (m::row + 8, (gauche.getHeight() - 6) / 2);
        for (int rangee = 0; rangee < 2; ++rangee)
        {
            auto r = gauche.removeFromTop (hc);
            const int wc = (r.getWidth() - 7 * 6) / 8;
            for (int c = 0; c < 8; ++c)
            {
                cases[(size_t) (rangee * 8 + c)].setBounds (r.removeFromLeft (wc));
                r.removeFromLeft (6);
            }
            gauche.removeFromTop (6);
        }
        auto t = droite.removeFromTop (m::row);
        pc.setBounds (t.removeFromLeft (t.getWidth() * 3 / 5));
        sel.setBounds (t);
        droite.removeFromTop (4);
        auto knobs = droite.removeFromTop (m::knobHeight);
        const int wk = juce::jmin (m::knobWidth, (knobs.getWidth() - 4 * 6) / 5);
        for (auto* k : { &pcMsb, &pcLsb, &pcProg, &selCc, &selVal })
        {
            k->setBounds (knobs.removeFromLeft (wk));
            knobs.removeFromLeft (6);
        }
    }
    else
    {
        auto z = bas.reduced (m::gap);
        z.removeFromTop (18);
        auto knobs = z.removeFromTop (m::knobHeight);
        for (auto* k : { &canal, &canalCmd, &bus, &freezeMesures })
        {
            k->setBounds (knobs.removeFromLeft (m::knobWidth));
            knobs.removeFromLeft (m::gap);
        }
        ecoute.setBounds (knobs.removeFromLeft (120).withSizeKeepingCentre (120, m::row));
    }
}
