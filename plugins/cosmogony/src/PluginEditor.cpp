#include "PluginEditor.h"

namespace colours = droz::ui::colours;
namespace metrics = droz::ui::metrics;

namespace
{
juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

constexpr int W = PluginProcessor::baseWidth, H = PluginProcessor::baseHeight;
const juce::Rectangle<int> zoneTonalite { 16, 92, 604, 116 };
const juce::Rectangle<int> zoneDrop { 16, 218, 604, 112 };
const juce::Rectangle<int> zoneEnergie { 16, 340, 604, 326 };
const juce::Rectangle<int> zoneSnapshots { 636, 92, 348, 300 };
const juce::Rectangle<int> zonePartie { 636, 402, 348, 264 };

/** Couleurs du Drum Sequencer (memes valeurs, meme usage). */
namespace pal
{
const juce::Colour bouton { 0xff2c3137 }, boutonOn { 0xff4a525b }, boutonOnLine { 0xffc9ced3 }, survol { 0xff5a626b };
const juce::Colour orange { 0xffffa43a }, marche { 0xff2b3036 }, padPlein { 0xff30353b }, bleu { 0xff3fc1d9 };
const juce::Colour bus[droz::boson::nbBus] = {
    juce::Colour (0xfff2262e), juce::Colour (0xffff7a1a), juce::Colour (0xfff2c94c), juce::Colour (0xffb08560),
    juce::Colour (0xff62b57a), juce::Colour (0xff4fa3d9), juce::Colour (0xff8c93e0), juce::Colour (0xffb48cf2),
};
juce::Colour melange (juce::Colour c, float part, juce::Colour fond) { return fond.interpolatedWith (c, part); }
} // namespace pal

const char* nomsBus[] = { "Kick / Snare", "Basse", "Hats", "Percs", "Drones / Pads", "Accords", "Leads", "FX" };
const char* typesPartie[] = { "Libre", "Intro", "Couplet", "Montée", "Drop", "Respiration", "Pont", "Outro" };

void cadre (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& titre)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r.toFloat(), metrics::corner);
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (droz::ui::upper (titre), r.reduced (12, 8).removeFromTop (14), juce::Justification::centredLeft, false);
}

void legende (juce::Graphics& g, const juce::String& t, int x, int y, int w = 80)
{
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (droz::ui::upper (t), x, y, w, metrics::row, juce::Justification::centredLeft);
}

void regler (PluginProcessor& p, const char* id, float valeurReelle)
{
    if (auto* prm = p.apvts.getParameter (id))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (prm->convertTo0to1 (valeurReelle));
        prm->endChangeGesture();
    }
}

juce::String nomDe (const char* n, size_t taille) { return juce::String::fromUTF8 (n, (int) strnlen (n, taille)); }
} // namespace

//==============================================================================
namespace cosmoui
{
void Bouton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState(), actif = isEnabled();
    g.setColour (on ? fondOn : (down ? pal::boutonOn.withAlpha (0.5f) : colours::panel.darker (0.25f)));
    g.fillRoundedRectangle (r, metrics::corner);
    g.setColour (on ? bordOn : (over && actif ? pal::survol.brighter (0.3f) : bordOff));
    g.drawRoundedRectangle (r, metrics::corner, on ? 1.2f : 1.0f);
    g.setFont (droz::ui::caps (9.5f));
    g.setColour (! actif ? colours::line : (on ? texteOn : (over ? colours::text : texteOff)));
    g.drawText (droz::ui::upper (getButtonText()), getLocalBounds(), juce::Justification::centred, false);
}

void Curseur::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (8.0f, 0.0f);
    const float cy = r.getCentreY();
    const float p = r.getX() + r.getWidth() * static_cast<float> (valueToProportionOfLength (getValue()));
    const float a = isEnabled() ? 1.0f : 0.35f;
    g.setColour (juce::Colour (0xff3a4047).withMultipliedAlpha (a));
    g.fillRoundedRectangle (r.getX(), cy - 2.0f, r.getWidth(), 4.0f, 2.0f);
    g.setColour (couleur.withMultipliedAlpha (a));
    g.fillRoundedRectangle (r.getX(), cy - 2.0f, p - r.getX(), 4.0f, 2.0f);
    g.setColour (couleur.withAlpha (0.25f * a));
    g.fillEllipse (p - 8.0f, cy - 8.0f, 16.0f, 16.0f);
    g.setColour (couleur.withMultipliedAlpha (a));
    g.fillEllipse (p - 6.0f, cy - 6.0f, 12.0f, 12.0f);
}

void PointInfo::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (isMouseOver() ? colours::text : colours::dim);
    g.drawEllipse (r, 1.2f);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("i", r, juce::Justification::centred, false);
}

void PointInfo::mouseUp (const juce::MouseEvent&)
{
    auto* texte = new juce::Label ({}, getTooltip());
    texte->setFont (droz::ui::body (13.0f));
    texte->setColour (juce::Label::textColourId, colours::text);
    texte->setJustificationType (juce::Justification::topLeft);
    juce::AttributedString as;
    as.append (getTooltip(), droz::ui::body (13.0f));
    juce::TextLayout tl;
    tl.createLayout (as, 320.0f);
    texte->setSize (340, (int) tl.getHeight() + 16);
    auto* haut = getTopLevelComponent();
    juce::CallOutBox::launchAsynchronously (std::unique_ptr<juce::Component> (texte), haut->getLocalArea (this, getLocalBounds()), haut);
}

int Cases::valeur() const
{
    return juce::roundToInt (processor.apvts.getRawParameterValue (parametre)->load());
}

juce::Rectangle<float> Cases::caseN (int i) const
{
    const int n = libelles.size();
    const float l = ((float) getWidth() - 4.0f * (float) (n - 1)) / (float) n;
    return { (float) i * (l + 4.0f), 0.0f, l, (float) getHeight() };
}

void Cases::paint (juce::Graphics& g)
{
    const int val = valeur() - base;
    for (int i = 0; i < libelles.size(); ++i)
    {
        const auto c = caseN (i);
        const bool cible = i == val, sous = enEscalier && i < val;
        g.setColour (cible ? couleur : (sous ? pal::melange (couleur, 0.35f, pal::marche) : pal::marche));
        g.fillRoundedRectangle (c, 2.0f);
        g.setColour (cible ? juce::Colour (0xff111111) : (sous ? colours::text.withAlpha (0.75f) : colours::text.withAlpha (0.6f)));
        g.setFont (droz::ui::caps (9.5f));
        g.drawText (droz::ui::upper (libelles[i]), c, juce::Justification::centred, false);
    }
}

void Cases::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < libelles.size(); ++i)
        if (caseN (i).expanded (2.0f, 0.0f).contains (e.position) && i + base != valeur())
        {
            regler (processor, parametre, (float) (i + base));
            repaint();
        }
}

juce::Rectangle<float> PadsSnapshots::pad (int i) const
{
    const float l = ((float) getWidth() - 3.0f * 6.0f) / 4.0f, h = ((float) getHeight() - 3.0f * 6.0f) / 4.0f;
    return { (float) (i % 4) * (l + 6.0f), (float) (i / 4) * (h + 6.0f), l, h };
}

void PadsSnapshots::paint (juce::Graphics& g)
{
    const auto snaps = processor.snapshots();
    const int courant = processor.snapshotCourant.load(), arme = processor.snapshotArme.load();
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
    {
        const auto c = pad (i);
        const auto& s = snaps[(size_t) i];
        g.setColour (s.plein ? pal::padPlein : pal::marche);
        g.fillRoundedRectangle (c, 3.0f);
        g.setColour (s.plein ? pal::orange : colours::line);
        g.fillRoundedRectangle (c.withWidth (4.0f), 2.0f);
        if (i == courant)
        {
            g.setColour (colours::accent);
            g.drawRoundedRectangle (c.reduced (1.0f), 3.0f, 2.0f);
        }
        else if (i == arme)
        {
            g.setColour ((juce::Time::getMillisecondCounter() / 250) % 2 == 0 ? colours::accent : colours::dim);
            g.drawRoundedRectangle (c.reduced (1.0f), 3.0f, 2.0f);
        }
        const auto txt = c.withTrimmedLeft (10.0f).reduced (0.0f, 5.0f);
        g.setColour (colours::text);
        g.setFont (droz::ui::caps (10.5f));
        g.drawText (juce::String (i + 1), txt.withHeight (14.0f), juce::Justification::centredLeft);
        juce::String sous = fr ("vide");
        if (s.plein)
        {
            sous = juce::String (juce::roundToInt (s.energie * 100.0f)) + " %";
            if (s.avecTonalite) sous << fr (" · T");
            if (s.avecPartie) sous << fr (" · P");
            if (s.fondu > 0) sous << fr (" · ") << (int) s.fondu << " m";
        }
        g.setColour (s.plein ? colours::text.withAlpha (0.85f) : colours::dim);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (sous, txt.withTop (txt.getBottom() - 14.0f).withTrimmedRight (4.0f), juce::Justification::centredLeft, true);
    }
}

void PadsSnapshots::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < cosmo::nbSnapshots; ++i)
        if (pad (i).contains (e.position) && clic)
            clic (i, e.mods.isShiftDown());
}

void Cadenas::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto r = getLocalBounds().toFloat();
    const bool ferme = getToggleState();
    g.setColour (ferme ? pal::boutonOn : juce::Colours::transparentBlack);
    g.fillRoundedRectangle (r.reduced (0.5f), 3.0f);
    g.setColour (ferme ? pal::boutonOnLine : (over ? pal::survol : pal::bouton));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
    // Cadenas du Drum Sequencer (16 x 16) : anse ouverte et penchee quand le bus est libre.
    const auto z = r.reduced (3.0f);
    const float k = juce::jmin (z.getWidth(), z.getHeight()) / 16.0f;
    const auto t = juce::AffineTransform::scale (k).translated (z.getCentreX() - 8.0f * k, z.getCentreY() - 8.0f * k);
    juce::Path anse;
    anse.startNewSubPath (5.0f, 7.0f);
    anse.lineTo (5.0f, 5.0f);
    anse.addCentredArc (8.0f, 5.0f, 3.0f, 3.0f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi);
    anse.lineTo (11.0f, 7.0f);
    if (! ferme)
        anse.applyTransform (juce::AffineTransform::rotation (juce::degreesToRadians (18.0f), 11.0f, 7.0f).translated (3.0f, -1.0f));
    const auto col = ferme ? juce::Colours::white : colours::dim;
    g.setColour (col);
    g.strokePath (anse, juce::PathStrokeType (1.6f), t);
    juce::Path corps;
    corps.addRoundedRectangle (3.2f, 7.0f, 9.6f, 7.0f, 1.4f);
    g.fillPath (corps, t);
}

PanneauJournal::PanneauJournal (PluginProcessor& p) : processor (p)
{
    copier.setButtonText ("Copier");
    copier.setTooltip (fr ("Copie tout le journal (une ligne par événement), pour le coller dans tes notes ou refaire le morceau."));
    copier.onClick = [this] { juce::SystemClipboard::copyTextToClipboard (liste.getText()); };
    vider.setButtonText ("Vider");
    vider.setTooltip (fr ("Efface le journal (par exemple avant le live). Ce qui tombe ensuite s'y écrit de nouveau."));
    vider.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::viderJournal }); };
    fermerB.setButtonText ("Fermer");
    fermerB.onClick = [this] { if (fermer) fermer(); };
    liste.setMultiLine (true);
    liste.setReadOnly (true);
    liste.setScrollbarsShown (true);
    liste.setFont (droz::ui::body (13.0f));
    for (auto* c : { (juce::Component*) &copier, (juce::Component*) &vider, (juce::Component*) &fermerB, (juce::Component*) &liste })
        addAndMakeVisible (c);
}

void PanneauJournal::rafraichir()
{
    juce::StringArray lignes;
    for (const auto& e : processor.journal())
        lignes.add (PluginProcessor::texteEntree (e));
    liste.setText (lignes.isEmpty() ? fr ("Rien encore : les parties, drops, snapshots et changements de tonalité s'écrivent ici quand ils tombent.")
                                    : lignes.joinIntoString ("\n"), false);
    liste.moveCaretToEnd();
}

void PanneauJournal::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 5.0f);
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (pal::boutonOnLine);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
    g.setFont (droz::ui::caps (10.0f));
    g.setColour (colours::text);
    g.drawText ("JOURNAL DU LIVE", 14, 10, 300, 20, juce::Justification::centredLeft);
}

void PanneauJournal::resized()
{
    fermerB.setBounds (getWidth() - 14 - 80, 8, 80, metrics::row);
    vider.setBounds (fermerB.getX() - 8 - 80, 8, 80, metrics::row);
    copier.setBounds (vider.getX() - 8 - 80, 8, 80, metrics::row);
    liste.setBounds (getLocalBounds().reduced (14).withTrimmedTop (30));
}
} // namespace cosmoui

//==============================================================================
Contenu::Contenu (PluginProcessor& p)
    : processor (p),
      quantif (p, "quantification", { fr ("Immédiat"), "Temps", "Mesure", "Fin de grille", "Cycle" }, 0, false),
      tonique (p, "tonique", { "Do", fr ("Do♯"), fr ("Ré"), fr ("Mi♭"), "Mi", "Fa", fr ("Fa♯"), "Sol", fr ("La♭"), "La", fr ("Si♭"), "Si" }, 0, false),
      intensite (p, "intensite", { "1", "2", "3", "4", "5" }, 1, true),
      pads (p),
      panneauJournal (p)
{
    setSize (W, H);
    auto& apvts = processor.apvts;
    const auto ajouter = [this] (juce::Component& c) { addAndMakeVisible (c); };

    quantif.setTooltip (fr ("Quand un ordre armé tombe (tonalité, partie, snapshot) : tout de suite, au temps, à la mesure, en fin de grille ou de cycle (8 mesures)."));
    ajouter (quantif);
    launchpadB.setButtonText ("Launchpad Mini");
    launchpadB.setClickingTogglesState (true);
    launchpadB.setToggleState (processor.launchpad.load(), juce::dontSendNotification);
    launchpadB.setTooltip (fr ("Optionnel. Allumé : les notes reçues sont celles d'un Launchpad Mini (page master) et ses voyants s'allument. "
                               "Éteint : note 36 drop, 37 annuler, 48 à 63 snapshots. Sans Launchpad, tout marche à la souris et par TouchOSC."));
    launchpadB.onClick = [this] { processor.launchpad = launchpadB.getToggleState(); };
    ajouter (launchpadB);
    journalB.setButtonText ("Journal");
    journalB.setTooltip (fr ("Tout ce qui est tombé pendant le live, mesure par mesure : à copier pour refaire le morceau."));
    journalB.onClick = [this] { panneauJournal.rafraichir(); panneauJournal.setVisible (! panneauJournal.isVisible()); panneauJournal.toFront (false); };
    ajouter (journalB);

    // Tonalite
    tonique.setTooltip (fr ("La tonique de tout le live. Le changement tombe à la quantification choisie en haut."));
    ajouter (tonique);
    mode.addItemList ({ "Majeur", "Mineur", "Dorien", "Phrygien", "Lydien", "Mixolydien", "Locrien", "Mineur harmonique" }, 1);
    mode.setTooltip (fr ("La couleur de la gamme suivie par les générateurs."));
    modeA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "mode", mode);
    ajouter (mode);
    for (int t = -12; t <= 12; ++t)
        transposition.addItem ((t > 0 ? "+" : "") + juce::String (t) + " dt", t + 13);
    transposition.setTooltip (fr ("Tout le live monte ou descend, en demi-tons, à la quantification."));
    transpoA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "transposition", transposition);
    ajouter (transposition);

    // Drop
    dropB.setButtonText ("Drop");
    dropB.texteOff = dropB.bordOff = colours::accent;
    dropB.setTooltip (fr ("Lance un drop : la montée part à la prochaine mesure, puis la respiration et l'impact. Note MIDI 36."));
    dropB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::drop }); };
    ajouter (dropB);
    annulerB.setButtonText ("Annuler");
    annulerB.setTooltip (fr ("Annule le drop avant l'impact. Note MIDI 37."));
    annulerB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::annulerDrop }); };
    ajouter (annulerB);
    for (int m = 1; m <= 32; ++m)
        montee.addItem (fr ("montée ") + juce::String (m) + " mes.", m);
    montee.setTooltip (fr ("Longueur de la montée avant l'impact."));
    monteeA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "montee", montee);
    ajouter (montee);
    respiration.addItemList ({ "resp. aucune", "resp. croche", "resp. 1 temps", "resp. 2 temps", "resp. 1 mesure" }, 1);
    respiration.setTooltip (fr ("Le vide juste avant l'impact."));
    respirationA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "respiration", respiration);
    ajouter (respiration);
    intensite.setTooltip (fr ("Force du drop : 1 très léger, 3 naturel, 5 abusé. Se change en live."));
    ajouter (intensite);

    // Energie
    energie.setRange (0.0, 100.0, 0.1);
    energie.setDoubleClickReturnValue (true, 50.0);
    energie.setTooltip (fr ("Énergie générale : tous les générateurs qui écoutent deviennent plus denses, plus ouverts. Double-clic : 50 %."));
    energieA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "energie", energie);
    ajouter (energie);
    recB.setButtonText ("Rec geste");
    recB.setTooltip (fr ("Enregistre un geste sur l'énergie : appuie, bouge le curseur Énergie, il boucle. L'enregistrement part à la prochaine mesure. "
                         "Rappuyer pendant l'enregistrement = boucler tout de suite."));
    recB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::recGeste }); };
    ajouter (recB);
    effacerB.setButtonText ("Effacer");
    effacerB.setTooltip (fr ("Efface le geste : l'énergie revient au curseur."));
    effacerB.onClick = [this] { processor.envoyer ({ PluginProcessor::Ordre::effacerGeste }); };
    ajouter (effacerB);
    longueurGeste.addItemList ({ "boucle 1 mes.", "boucle 2 mes.", "boucle 4 mes.", "boucle 8 mes.", "boucle 16 mes." }, 1);
    longueurGeste.setSelectedId (2, juce::dontSendNotification);
    longueurGeste.setTooltip (fr ("Longueur de la boucle du prochain geste. 2 mesures par défaut."));
    longueurGeste.onChange = [this]
    {
        static const int8_t l[] = { 1, 2, 4, 8, 16 };
        processor.envoyer ({ PluginProcessor::Ordre::longueurGeste, l[juce::jlimit (0, 4, longueurGeste.getSelectedItemIndex())] });
    };
    ajouter (longueurGeste);
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        auto& v = verrous[(size_t) b];
        v.setTooltip (fr ("Verrou du bus ") + juce::String (b + 1) + " (" + fr (nomsBus[b])
                      + fr (") : fermé, ce bus garde l'énergie de son curseur et ne suit plus l'énergie générale ni les drops."));
        v.setToggleState (processor.busVerrou[(size_t) b].load(), juce::dontSendNotification);
        v.onClick = [this, b] { envoyerBus (b, verrous[(size_t) b].getToggleState(), (float) curseursBus[(size_t) b].getValue() * 0.01f); };
        ajouter (v);
        auto& s = curseursBus[(size_t) b];
        s.couleur = pal::bus[b];
        s.setRange (0.0, 100.0, 1.0);
        s.setDoubleClickReturnValue (true, 50.0);
        s.setValue (processor.busValeur[(size_t) b].load() * 100.0, juce::dontSendNotification);
        s.setTooltip (fr ("Énergie du bus ") + juce::String (b + 1) + fr (". Le bouger verrouille le bus. Double-clic : 50 %."));
        s.onValueChange = [this, b] { envoyerBus (b, true, (float) curseursBus[(size_t) b].getValue() * 0.01f); };
        ajouter (s);
    }

    // Snapshots
    pads.setTooltip (fr ("16 snapshots. Clic : rappel à la quantification (ou à l'impact pendant un drop). Case vide ou Maj+clic : garder l'état actuel. "
                         "Notes MIDI 48 à 63. T = change la tonalité, P = change la partie."));
    pads.clic = [this] (int i, bool garder) { clicSnapshot (i, garder); };
    ajouter (pads);
    fondu.addItemList ({ "Bascule nette", "Glisse 1 mesure", "Glisse 2 mesures", "Glisse 4 mesures", "Glisse 8 mesures" }, 1);
    fondu.setSelectedId (1, juce::dontSendNotification);
    fondu.setTooltip (fr ("Comment les prochains snapshots gardés arrivent : d'un coup, ou en glissant sur quelques mesures."));
    ajouter (fondu);
    avecTonalite.setButtonText (fr ("Avec tonalité"));
    avecTonalite.setClickingTogglesState (true);
    avecTonalite.setTooltip (fr ("Les snapshots gardés à partir de maintenant changent aussi la tonalité quand on les rappelle."));
    ajouter (avecTonalite);
    avecPartie.setButtonText ("Avec partie");
    avecPartie.setClickingTogglesState (true);
    avecPartie.setTooltip (fr ("Les snapshots gardés à partir de maintenant changent aussi la partie (type et nom) quand on les rappelle."));
    ajouter (avecPartie);

    // Partie
    for (int i = 0; i < 8; ++i)
        typePartie.addItem (fr (typesPartie[i]), i + 1);
    typePartie.setSelectedId (1, juce::dontSendNotification);
    typePartie.setTooltip (fr ("Le type de la prochaine partie : les générateurs pourront s'en servir (une intro plus nue, un pont qui respire...)."));
    ajouter (typePartie);
    nomPartie.setFont (droz::ui::body (13.0f));
    nomPartie.setIndents (8, 5);
    nomPartie.setTextToShowWhenEmpty (fr ("nom de la partie"), colours::dim);
    nomPartie.setInputRestrictions (droz::boson::tailleNom - 1);
    nomPartie.setTooltip (fr ("Un nom libre (« Nuit », « retour du violon »...), gardé dans le journal."));
    ajouter (nomPartie);
    lancerPartie.setButtonText ("Lancer la partie");
    lancerPartie.setTooltip (fr ("La nouvelle partie tombe à la quantification, ou sur l'impact si un drop est en cours. OSC : /cosmo/partie i (0-7)."));
    lancerPartie.onClick = [this]
    {
        processor.poserNomPartie (nomPartie.getText());
        processor.envoyer ({ PluginProcessor::Ordre::armerPartie, (int8_t) juce::jmax (0, typePartie.getSelectedItemIndex()) });
    };
    ajouter (lancerPartie);
    renommerB.setButtonText ("Renommer");
    renommerB.setTooltip (fr ("Donne ce nom à la partie en cours, tout de suite. OSC : /cosmo/partie/nom s."));
    renommerB.onClick = [this]
    {
        processor.poserNomPartie (nomPartie.getText());
        processor.envoyer ({ PluginProcessor::Ordre::renommerPartie });
    };
    ajouter (renommerB);

    static const char* aides[] = {
        "Tonalité de tout le live : tonique, mode, transposition. Un changement est armé, puis tombe à la quantification choisie en haut. "
        "Les générateurs Droz qui écoutent Cosmogony la suivent.",
        "Drop : montée (1 à 32 mesures), respiration (le vide juste avant), impact sur la mesure (Nova). Le Drum Sequencer et Biocycles suivent. "
        "Un snapshot ou une partie armés pendant le drop tombent sur l'impact.",
        "Énergie générale et énergie par bus. Un bus verrouillé (cadenas fermé) garde son curseur et ne suit plus l'énergie générale ni les drops. "
        "Rec geste : bouge l'énergie, elle boucle (2 mesures par défaut), ta main reprend la priorité quand tu touches le curseur.",
        "Snapshots (Constellations) : une photo de l'énergie, des verrous, et en option de la tonalité et de la partie. "
        "Clic = rappel à la quantification ; case vide ou Maj+clic = garder. TouchOSC : /cosmo/snapshot i et /cosmo/garder i.",
        "Partie : un type et un nom, armés puis lancés à la quantification. Tout ce qui tombe (parties, drops, snapshots, tonalité) s'écrit "
        "dans le journal, pour rejouer une impro en morceau.",
        "Quantification : le moment où un ordre armé tombe. Commandes à distance : TouchOSC (port 9100, retours sur 9101), notes MIDI, "
        "ou Launchpad Mini (optionnel).",
    };
    for (size_t i = 0; i < infos.size(); ++i)
    {
        infos[i].setTooltip (fr (aides[i]));
        ajouter (infos[i]);
    }

    panneauJournal.fermer = [this] { panneauJournal.setVisible (false); };
    addChildComponent (panneauJournal);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);
    timerCallback();
    startTimerHz (15);
}

Contenu::~Contenu()
{
    setLookAndFeel (nullptr);
}

void Contenu::envoyerBus (int b, bool verrou, float valeur)
{
    processor.envoyer ({ PluginProcessor::Ordre::verrouBus, (int8_t) b, (int8_t) (verrou ? 1 : 0), 0, valeur });
}

void Contenu::clicSnapshot (int i, bool garder)
{
    const bool pleine = (processor.snapshotsPleins.load() >> i) & 1u;
    if (! pleine || garder)
    {
        static const uint8_t mesures[] = { 0, 1, 2, 4, 8 };
        const int8_t options = (int8_t) ((avecTonalite.getToggleState() ? 1 : 0) | (avecPartie.getToggleState() ? 2 : 0));
        processor.envoyer ({ PluginProcessor::Ordre::sauverSnapshot, (int8_t) i, options, mesures[juce::jlimit (0, 4, fondu.getSelectedItemIndex())] });
    }
    else
        processor.envoyer ({ PluginProcessor::Ordre::armerSnapshot, (int8_t) i });
}

void Contenu::timerCallback()
{
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        const bool v = processor.busVerrou[(size_t) b].load();
        verrous[(size_t) b].setToggleState (v, juce::dontSendNotification);
        auto& s = curseursBus[(size_t) b];
        // Bus libre : il montre l'energie generale qu'il suit ; verrouille : son propre curseur.
        if (! s.isMouseButtonDown())
            s.setValue ((v ? processor.busValeur[(size_t) b].load() : processor.energieEntendue.load()) * 100.0, juce::dontSendNotification);
        s.setAlpha (v ? 1.0f : 0.5f);
    }
    const bool clignote = (juce::Time::getMillisecondCounter() / 250) % 2 == 0;
    const int pg = processor.phaseGeste.load(); // 0 vide, 1 attente, 2 enregistre, 3 boucle
    recB.setToggleState (pg == 3 || ((pg == 1 || pg == 2) && clignote), juce::dontSendNotification);
    recB.setButtonText (pg == 2 ? "Rec " + juce::String (juce::roundToInt (processor.progressionGeste.load() * 100.0f)) + " %"
                                : (pg == 3 ? fr ("Geste en boucle") : juce::String ("Rec geste")));
    const int phase = processor.phaseDrop.load();
    dropB.setToggleState (phase != 0, juce::dontSendNotification);
    dropB.fondOn = phase == 3 ? colours::accent : pal::boutonOn;
    pads.repaint();
    if (const auto v = processor.versionJournalVue.load(); v != versionJournalVue)
    {
        versionJournalVue = v;
        dernieres.clear();
        const auto j = processor.journal();
        for (int i = juce::jmax (0, (int) j.size() - 5); i < (int) j.size(); ++i)
            dernieres.add (PluginProcessor::texteEntree (j[(size_t) i]));
        if (panneauJournal.isVisible())
            panneauJournal.rafraichir();
    }

    static const char* notes[] = { "Do", "Do♯", "Ré", "Mi♭", "Mi", "Fa", "Fa♯", "Sol", "La♭", "La", "Si♭", "Si" };
    static const char* modes[] = { "majeur", "mineur", "dorien", "phrygien", "lydien", "mixolydien", "locrien", "mineur harmonique" };
    juce::String s = fr (notes[juce::jlimit (0, 11, processor.toniqueEntendue.load())]) + " " + modes[juce::jlimit (0, 7, processor.modeEntendu.load())];
    if (const int t = processor.transpoEntendue.load(); t != 0)
        s << (t > 0 ? " +" : " ") << t;
    s << fr ("  ·  énergie ") << juce::roundToInt (processor.energieEntendue.load() * 100.0f) << " %";
    s << "  ·  Boson : " << (! processor.actif.load() ? fr ("attend que l'hôte lance l'audio")
                             : processor.meneur.load() ? fr ("publie") : fr ("un autre Cosmogony mène"))
      << (processor.bosonPartage() ? "" : fr (" (local)"));
    if (const int port = processor.portOsc(); port > 0)
        s << "  ·  OSC " << port << " (" << (int) processor.messagesOsc() << ")";
    etat = s;
    repaint(); // tonalite armee, phase du drop, partie : petits textes dessines
}

void Contenu::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), "Cosmogony", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, etat);
    legende (g, "Quantification", 16, 56, 120);

    // Tonalite
    cadre (g, zoneTonalite, fr ("Tonalité"));
    legende (g, "Mode", zoneTonalite.getX() + 12, zoneTonalite.getY() + 76, 50);
    legende (g, "Transpo.", zoneTonalite.getX() + 284, zoneTonalite.getY() + 76, 70);
    if (processor.tonaliteEnAttente.load())
    {
        g.setColour (colours::accent);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (fr ("changement armé"), zoneTonalite.getX() + 470, zoneTonalite.getY() + 76, 124, metrics::row, juce::Justification::centredLeft);
    }

    // Drop
    cadre (g, zoneDrop, "Drop");
    legende (g, fr ("Intensité"), zoneDrop.getX() + 12, zoneDrop.getY() + 78, 80);
    {
        static const char* phases[] = { "", "Montée…", "Respiration…", "Nova : impact" };
        const int phase = processor.phaseDrop.load();
        g.setColour (phase == 3 ? colours::accent : colours::text);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (phase > 0 && phase < 4 ? droz::ui::upper (fr (phases[phase])) : juce::String(),
                    zoneDrop.getX() + 312, zoneDrop.getY() + 78, 280, metrics::row, juce::Justification::centredLeft);
    }

    // Energie
    cadre (g, zoneEnergie, fr ("Énergie"));
    g.setColour (colours::text);
    g.setFont (droz::ui::caps (11.0f));
    g.drawText (juce::String (juce::roundToInt (processor.energieEntendue.load() * 100.0f)) + " %",
                zoneEnergie.getX() + 520, zoneEnergie.getY() + 36, 72, 24, juce::Justification::centredRight);
    legende (g, "Bus", zoneEnergie.getX() + 12, zoneEnergie.getY() + 104, 60);
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        const int y = zoneEnergie.getY() + 128 + b * 24;
        g.setColour (pal::bus[b]);
        g.fillRoundedRectangle ((float) zoneEnergie.getX() + 12.0f, (float) y + 3.0f, 4.0f, 16.0f, 2.0f);
        g.setColour (colours::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (fr (nomsBus[b]), zoneEnergie.getX() + 24, y, 110, 22, juce::Justification::centredLeft);
        const bool v = processor.busVerrou[(size_t) b].load();
        g.setColour (v ? colours::text : colours::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (v ? juce::String (juce::roundToInt (processor.busValeur[(size_t) b].load() * 100.0f)) + " %" : fr ("suit"),
                    zoneEnergie.getX() + 532, y, 60, 22, juce::Justification::centredRight);
    }

    // Snapshots
    cadre (g, zoneSnapshots, "Snapshots");

    // Partie
    cadre (g, zonePartie, "Partie");
    {
        const auto vp = processor.vuePartie();
        const int x = zonePartie.getX() + 12, y = zonePartie.getY() + 100;
        legende (g, "En cours", x, y, 80);
        g.setColour (colours::text);
        g.setFont (droz::ui::body (16.0f));
        juce::String cours = fr (typesPartie[juce::jlimit (0, 7, (int) vp.courante.type)]);
        if (vp.courante.nom[0] != 0)
            cours << fr (" · ") << nomDe (vp.courante.nom, sizeof (vp.courante.nom));
        g.drawText (cours, x + 80, y, 244, metrics::row, juce::Justification::centredLeft, true);
        if (vp.enAttente)
        {
            const bool clignote = (juce::Time::getMillisecondCounter() / 250) % 2 == 0;
            g.setColour (clignote ? colours::accent : colours::dim);
            g.setFont (droz::ui::body (12.0f));
            juce::String a = fr ("armée : ") + fr (typesPartie[juce::jlimit (0, 7, (int) vp.armee.type)]);
            if (vp.armee.nom[0] != 0)
                a << fr (" · ") << nomDe (vp.armee.nom, sizeof (vp.armee.nom));
            g.drawText (a, x + 80, y + 22, 244, 18, juce::Justification::centredLeft, true);
        }
        legende (g, "Journal", x, y + 48, 80);
        g.setFont (droz::ui::body (12.0f));
        g.setColour (colours::text.withAlpha (0.8f));
        if (dernieres.isEmpty())
        {
            g.setColour (colours::dim);
            g.drawText (fr ("rien encore"), x, y + 72, 320, 18, juce::Justification::centredLeft);
        }
        for (int i = 0; i < dernieres.size(); ++i)
            g.drawText (dernieres[i], x, y + 72 + i * 18, 324, 18, juce::Justification::centredLeft, true);
    }
}

void Contenu::resized()
{
    const int r = metrics::row;
    quantif.setBounds (130, 54, 440, 28);
    launchpadB.setBounds (636, 56, 170, r);
    journalB.setBounds (814, 56, 170, r);

    const auto zt = zoneTonalite;
    tonique.setBounds (zt.getX() + 12, zt.getY() + 34, zt.getWidth() - 24, 30);
    mode.setBounds (zt.getX() + 62, zt.getY() + 76, 200, r);
    transposition.setBounds (zt.getX() + 356, zt.getY() + 76, 100, r);

    const auto zd = zoneDrop;
    dropB.setBounds (zd.getX() + 12, zd.getY() + 32, 180, 34);
    annulerB.setBounds (zd.getX() + 200, zd.getY() + 32, 100, 34);
    montee.setBounds (zd.getX() + 312, zd.getY() + 37, 136, r);
    respiration.setBounds (zd.getX() + 456, zd.getY() + 37, 136, r);
    intensite.setBounds (zd.getX() + 92, zd.getY() + 78, 200, r);

    const auto ze = zoneEnergie;
    energie.setBounds (ze.getX() + 4, ze.getY() + 34, 520, 28);
    recB.setBounds (ze.getX() + 12, ze.getY() + 70, 140, r);
    effacerB.setBounds (ze.getX() + 160, ze.getY() + 70, 100, r);
    longueurGeste.setBounds (ze.getX() + 268, ze.getY() + 70, 140, r);
    for (int b = 0; b < droz::boson::nbBus; ++b)
    {
        const int y = ze.getY() + 128 + b * 24;
        verrous[(size_t) b].setBounds (ze.getX() + 136, y, 22, 22);
        curseursBus[(size_t) b].setBounds (ze.getX() + 164, y, 370, 22);
    }

    const auto zs = zoneSnapshots;
    pads.setBounds (zs.getX() + 12, zs.getY() + 32, zs.getWidth() - 24, 196);
    fondu.setBounds (zs.getX() + 12, zs.getY() + 236, zs.getWidth() - 24, r);
    avecTonalite.setBounds (zs.getX() + 12, zs.getY() + 266, 158, r);
    avecPartie.setBounds (zs.getX() + 178, zs.getY() + 266, 158, r);

    const auto zp = zonePartie;
    typePartie.setBounds (zp.getX() + 12, zp.getY() + 32, 120, r);
    nomPartie.setBounds (zp.getX() + 140, zp.getY() + 32, zp.getWidth() - 152, r);
    lancerPartie.setBounds (zp.getX() + 12, zp.getY() + 64, 158, r);
    renommerB.setBounds (zp.getX() + 178, zp.getY() + 64, 158, r);

    const juce::Rectangle<int> zones[] = { zoneTonalite, zoneDrop, zoneEnergie, zoneSnapshots, zonePartie };
    for (size_t i = 0; i < 5; ++i)
        infos[i].setBounds (zones[i].getRight() - 30, zones[i].getY() + 6, 20, 20);
    infos[5].setBounds (578, 58, 20, 20);

    panneauJournal.setBounds (200, 120, 600, 460);
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (&p), processor (p), contenu (p)
{
    addAndMakeVisible (contenu);
    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (W / 2, H / 2, W * 2, H * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (static_cast<double> (W) / H);
    setSize (width, height > 0 ? height : width * H / W);
    ready = true;
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    // Le contenu est dessine a sa taille de base et mis a l'echelle d'un bloc (ratio garde).
    const float s = juce::jmin (getWidth() / static_cast<float> (W), getHeight() / static_cast<float> (H));
    contenu.setTransform (juce::AffineTransform::scale (s));
}
