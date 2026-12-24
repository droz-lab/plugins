#include "PluginEditor.h"

namespace
{
namespace col = droz::ui::colours;
juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }
const char* nomsNotes[] = { "do", "do#", "ré", "mib", "mi", "fa", "fa#", "sol", "lab", "la", "sib", "si" };

juce::String nomNote (int n)
{
    return fr (nomsNotes[n % 12]) + juce::String (n / 12 - 1);
}
} // namespace

void VueOreille::draw (juce::Graphics& g, juce::Rectangle<float> area, double t)
{
    const auto m = processor.mesuresVues();
    if (m.attaques != dernierCompte)
    {
        attaques[(size_t) tete] = t;
        tete = (tete + 1) % (int) attaques.size();
        dernierCompte = m.attaques;
    }
    auto r = area.reduced (12.0f);
    // --- Bande des attaques (bas) : 4 secondes qui defilent vers la gauche
    auto bande = r.removeFromBottom (34.0f);
    g.setColour (col::line);
    g.drawHorizontalLine ((int) bande.getCentreY(), bande.getX(), bande.getRight());
    for (double ta : attaques)
    {
        const double age = t - ta;
        if (ta <= 0.0 || age < 0.0 || age > 4.0)
            continue;
        const float x = bande.getRight() - (float) (age / 4.0) * bande.getWidth();
        g.setColour (age < 0.15 ? col::accent : col::text.withAlpha (0.8f));
        g.drawLine (x, bande.getY() + 4.0f, x, bande.getBottom() - 4.0f, 2.0f);
    }
    g.setFont (droz::ui::caps (8.5f));
    g.setColour (col::dim);
    g.drawText (droz::ui::upper (fr ("Attaques · ")) + juce::String (m.attaquesParTemps, 1) + fr (" / temps"),
                bande.withHeight (12.0f).translated (0.0f, -12.0f), juce::Justification::centredLeft);
    r.removeFromBottom (14.0f);

    // --- Niveau (gauche)
    auto niveau = r.removeFromLeft (18.0f);
    g.setColour (col::line);
    g.fillRoundedRectangle (niveau, 2.0f);
    const float h = niveau.getHeight() * m.energie;
    g.setColour (m.silence ? col::dim : col::accent);
    g.fillRoundedRectangle (niveau.withTop (niveau.getBottom() - h), 2.0f);
    r.removeFromLeft (14.0f);

    // --- Note (gauche) : la note tenue et sa justesse
    auto zNote = r.removeFromLeft (120.0f);
    g.setFont (droz::ui::caps (9.0f));
    g.setColour (col::dim);
    g.drawText (droz::ui::upper (fr ("Note")), zNote.removeFromTop (14.0f), juce::Justification::centredLeft);
    g.setFont (droz::ui::caps (30.0f));
    g.setColour (m.note != droz::boson::ecoute::pasDeNote ? col::text : col::line);
    g.drawText (m.note != droz::boson::ecoute::pasDeNote ? nomNote (m.note) : juce::String ("-"), zNote.removeFromTop (44.0f),
                juce::Justification::centredLeft);
    g.setFont (droz::ui::body (12.0f));
    g.setColour (col::dim);
    if (m.note != droz::boson::ecoute::pasDeNote)
        g.drawText ((m.justesse >= 0 ? "+" : "") + juce::String (juce::roundToInt (m.justesse)) + " cents", zNote.removeFromTop (18.0f),
                    juce::Justification::centredLeft);
    else
        zNote.removeFromTop (18.0f);
    g.drawText (fr ("brillance ") + juce::String (juce::roundToInt (m.brillance)) + " Hz", zNote.removeFromTop (18.0f), juce::Justification::centredLeft);
    g.drawText (fr ("jeu : ") + fr (droz::boson::ecoute::nomJeu (m.jeu == droz::boson::ecoute::Jeu::autoDetecte ? m.jeuDeduit : m.jeu)).toLowerCase(),
                zNote.removeFromTop (18.0f), juce::Justification::centredLeft);
    r.removeFromLeft (8.0f);

    // --- Placement (droite) : en avance / en retard sur la double-croche
    auto zPl = r.removeFromRight (90.0f);
    g.setFont (droz::ui::caps (9.0f));
    g.setColour (col::dim);
    g.drawText (droz::ui::upper (fr ("Placement")), zPl.removeFromTop (14.0f), juce::Justification::centred);
    auto zoneJauge = zPl.removeFromTop (zPl.getHeight() - 20.0f);
    auto jauge = zoneJauge.withSizeKeepingCentre (10.0f, juce::jmax (20.0f, zoneJauge.getHeight() - 16.0f));
    g.setColour (col::line);
    g.fillRoundedRectangle (jauge, 2.0f);
    g.setColour (col::dim);
    g.drawHorizontalLine ((int) jauge.getCentreY(), jauge.getX() - 6.0f, jauge.getRight() + 6.0f);
    const float y = jauge.getCentreY() + juce::jlimit (-0.5f, 0.5f, m.placement) * jauge.getHeight();
    g.setColour (col::accent);
    g.fillEllipse (jauge.getCentreX() - 6.0f, y - 6.0f, 12.0f, 12.0f);
    g.setFont (droz::ui::body (11.0f));
    g.setColour (col::dim);
    g.drawText ((m.placementMs >= 0 ? "+" : "") + juce::String (juce::roundToInt (m.placementMs)) + " ms", zPl, juce::Justification::centred);
    r.removeFromRight (8.0f);

    // --- Chroma (milieu) : 12 notes, cumul de ~8 s
    g.setFont (droz::ui::caps (9.0f));
    g.setColour (col::dim);
    const auto ton = droz::boson::ecoute::tonaliteDe (m.chroma);
    g.drawText (droz::ui::upper (fr ("Couleur harmonique")) + (m.certitudeChroma > 0.3f
                    ? fr (" · ") + fr (nomsNotes[ton.tonique]) + (ton.mineur ? fr (" mineur") : fr (" majeur")) : juce::String()),
                r.removeFromTop (14.0f), juce::Justification::centredLeft);
    auto barres = r.reduced (0.0f, 6.0f);
    const float w = barres.getWidth() / 12.0f;
    for (int c = 0; c < 12; ++c)
    {
        auto b = juce::Rectangle<float> (barres.getX() + c * w + 2.0f, barres.getY(), w - 4.0f, barres.getHeight() - 16.0f);
        g.setColour (col::line);
        g.fillRoundedRectangle (b, 2.0f);
        const float v = m.chroma[(size_t) c] * juce::jlimit (0.2f, 1.0f, m.certitudeChroma + 0.2f);
        g.setColour (m.chroma[(size_t) c] > 0.8f ? col::accent : col::text.withAlpha (0.75f));
        g.fillRoundedRectangle (b.withTop (b.getBottom() - b.getHeight() * v), 2.0f);
        g.setColour (col::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (fr (nomsNotes[c]), juce::Rectangle<float> (b.getX() - 4.0f, b.getBottom() + 2.0f, b.getWidth() + 8.0f, 14.0f),
                    juce::Justification::centred);
    }
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      seuilA (p.apvts, "seuil", seuil.slider),
      ecouteA (p.apvts, "ecoute", ecoute),
      jeuA ((jeu.addItemList (p.apvts.getParameter ("jeu")->getAllValueStrings(), 1), p.apvts), "jeu", jeu)
{
    seuil.slider.setDoubleClickReturnValue (true, -50.0);
    ecoute.setTooltip (fr ("Allumé : Oreille dit à Cosmogony ce qu'elle entend (et apparaît dans ses pistes du live). "
                           "Éteint : elle se tait. Le son n'est jamais touché."));
    jeu.setTooltip (fr ("Ce que le musicien joue surtout : Mélodique (voix, violon : la note compte), Harmonique (clavier, guitare "
                        "en accords : la couleur compte), Percussif (handpan, batterie : les attaques comptent). Auto : Oreille le déduit."));
    voyant.setRelie (false);
    aide.setTooltip (fr ("Aide : à quoi sert Oreille, et comment l'installer (touche ?)."));
    aide.onClick = [this] { ouvrirAide(); };
    engrenage.setTooltip (fr ("Réglages : taille de la fenêtre."));
    engrenage.onClick = [this] { menuReglages(); };
    info.setTooltip (fr ("Ce qu'Oreille entend. À gauche : le niveau, la note et sa justesse. Au milieu : la couleur harmonique des "
                         "8 dernières secondes. À droite : le placement, en avance (vers le haut) ou en retard. En bas : les attaques."));
    setWantsKeyboardFocus (true);
    look.curseursPoint = true;
    for (auto* c : { (juce::Component*) &vue, (juce::Component*) &voyant, (juce::Component*) &aide, (juce::Component*) &engrenage, (juce::Component*) &info, (juce::Component*) &seuil, (juce::Component*) &ecoute,
                     (juce::Component*) &jeu })
        addAndMakeVisible (c);

    setLookAndFeel (&look);

    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (420, 300, 1600, 1200);
    setSize (width, height);
    ready = true;
    timerCallback();
    startTimerHz (4);
}

PluginEditor::~PluginEditor()
{
    setLookAndFeel (nullptr);
}

void PluginEditor::ouvrirAide()
{
    if (bulleAide != nullptr)
        return;
    auto texte = std::make_unique<juce::Label> (juce::String(), fr (
        "OREILLE écoute un musicien et le raconte à Cosmogony. Le son passe tel quel.\n\n"
        "1. Pose une Oreille sur la piste de chaque musicien.\n"
        "2. Il ne joue pas : monte Seuil jusqu'à ce que le niveau reste gris.\n"
        "3. Il joue : la note, les attaques et la couleur s'allument.\n"
        "4. « Écouter pour Cosmogony » allumé : il apparaît dans ses pistes du live, sous le nom de la piste.\n\n"
        "JEU : laisse Auto, ou dis ce qui compte (la note, les accords, les attaques)."));
    texte->setFont (droz::ui::body (13.0f));
    texte->setColour (juce::Label::textColourId, droz::ui::colours::text);
    texte->setJustificationType (juce::Justification::topLeft);
    texte->setSize (380, 210);
    bulleAide = texte.get();
    juce::CallOutBox::launchAsynchronously (std::move (texte), aide.getBounds(), this);
}

void PluginEditor::menuReglages()
{
    juce::PopupMenu m, taille;
    juce::Component::SafePointer<PluginEditor> moi (this);
    for (const int p : { 75, 100, 125, 150, 200 })
        taille.addItem (juce::String (p) + " %", true, std::abs (getWidth() - 560 * p / 100) < 4, [moi, p]
                        { if (moi != nullptr) moi->setSize (560 * p / 100, juce::jmax (300, 380 * p / 100)); });
    m.addSubMenu (fr ("Taille de la fenêtre"), taille);
    m.setLookAndFeel (&look);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&engrenage));
}

bool PluginEditor::keyPressed (const juce::KeyPress& k)
{
    int numero = 0;
    if (droz::ui::lireTouche (k, numero) != droz::ui::Raccourci::aide)
        return false;
    ouvrirAide();
    return true;
}

void PluginEditor::timerCallback()
{
    const bool relie = processor.cosmogonyVivant.load();
    const auto nom = processor.nomPisteVu();
    voyant.setRelie (relie, nom.isNotEmpty() ? fr ("piste ") + nom : juce::String());
    const auto nouveau = (relie ? fr ("Relié à Cosmogony") : fr ("Pas de Cosmogony : Oreille écoute seule"))
                         + (nom.isNotEmpty() ? fr (" · piste ") + nom : juce::String()) + fr (" · le son passe tel quel");
    if (nouveau != pied)
    {
        pied = nouveau;
        repaint();
    }
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), "Oreille", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, pied);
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
    engrenage.setBounds (getWidth() - 88, 10, 26, 24);
    aide.setBounds (getWidth() - 118, 10, 26, 24);
    voyant.setBounds (getWidth() - 164, 12, 36, 20);
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area.reduce (m::margin, m::margin / 2);
    auto bas = area.removeFromBottom (m::knobHeight);
    area.removeFromBottom (m::gap);
    vue.setBounds (area);
    info.setBounds (area.getRight() - 24, area.getY() + 8, 16, 16);
    seuil.setBounds (bas.removeFromLeft (m::knobWidth));
    bas.removeFromLeft (m::gap * 2);
    auto col = bas.withSizeKeepingCentre (bas.getWidth(), m::row * 2 + m::gap);
    ecoute.setBounds (col.removeFromTop (m::row).withWidth (260));
    col.removeFromTop (m::gap);
    jeu.setBounds (col.removeFromTop (m::row).withWidth (220));
}
