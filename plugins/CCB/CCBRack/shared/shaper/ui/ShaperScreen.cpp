#include "ShaperScreen.h"
#include "ShaperHost.h"
#include "core/FactoryBank.h"

namespace shaper
{

namespace
{
    namespace col = ccb::colours;
    using L = ccb::CCBLookAndFeel;

    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    constexpr int barH = 28, pad = 8, gap = 6;
}

//==============================================================================
IconButton::IconButton (Icon i, const juce::String& tip) : juce::Button ({}), icon (i)
{
    setTooltip (tip);
    setColour (juce::TextButton::buttonOnColourId, col::magenta);
}

void IconButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    getLookAndFeel().drawButtonBackground (g, *this, {}, over, down);
    const auto r = getLocalBounds().toFloat().reduced (getHeight() * 0.27f);
    const auto c = ! isEnabled() ? col::dim.withAlpha (0.35f) : (over ? col::text : col::dim.brighter (0.4f));
    juce::Path p;
    const float cx = r.getCentreX(), cy = r.getCentreY(), w = r.getWidth(), h = r.getHeight();

    auto arrowHead = [&p] (float x, float y, float dx, float dy, float s)
    {
        // pointe dans la direction (dx, dy)
        const float px = -dy, py = dx;
        p.addTriangle (x + dx * s, y + dy * s, x + px * s * 0.8f, y + py * s * 0.8f, x - px * s * 0.8f, y - py * s * 0.8f);
    };

    switch (icon)
    {
        case Icon::shiftLeft:
        case Icon::shiftRight:
        {
            const float dir = icon == Icon::shiftLeft ? -1.0f : 1.0f;
            p.addRectangle (dir < 0 ? r.getRight() - 2.0f : r.getX(), r.getY(), 2.0f, h);
            p.addRectangle (cx - w * 0.3f, cy - 1.0f, w * 0.6f, 2.0f);
            arrowHead (cx + dir * w * 0.25f, cy, dir, 0.0f, w * 0.28f);
            break;
        }
        case Icon::invert:
            p.addRectangle (cx - 1.0f, r.getY() + h * 0.2f, 2.0f, h * 0.6f);
            arrowHead (cx, r.getY() + h * 0.2f, 0.0f, -1.0f, h * 0.24f);
            arrowHead (cx, r.getBottom() - h * 0.2f, 0.0f, 1.0f, h * 0.24f);
            break;
        case Icon::mirror:
            p.addRectangle (r.getX() + w * 0.2f, cy - 1.0f, w * 0.6f, 2.0f);
            arrowHead (r.getX() + w * 0.2f, cy, -1.0f, 0.0f, w * 0.24f);
            arrowHead (r.getRight() - w * 0.2f, cy, 1.0f, 0.0f, w * 0.24f);
            break;
        case Icon::duplicate:
        {
            juce::Path a, b;
            g.setColour (c);
            g.drawRect (juce::Rectangle<float> (r.getX(), r.getY() + h * 0.15f, w * 0.45f, h * 0.7f), 1.5f);
            g.fillRect (juce::Rectangle<float> (cx + w * 0.05f, r.getY() + h * 0.15f, w * 0.45f, h * 0.7f));
            return;
        }
        case Icon::undo:
        case Icon::redo:
        {
            const float dir = icon == Icon::undo ? -1.0f : 1.0f;
            juce::Path arc;
            arc.addCentredArc (cx, cy + h * 0.1f, w * 0.38f, h * 0.34f, 0.0f,
                               dir < 0 ? juce::MathConstants<float>::halfPi : -juce::MathConstants<float>::halfPi,
                               dir < 0 ? -juce::MathConstants<float>::halfPi * 0.9f : juce::MathConstants<float>::halfPi * 0.9f, true);
            g.setColour (c);
            g.strokePath (arc, juce::PathStrokeType (1.8f));
            const auto start = arc.getPointAlongPath (arc.getLength() - 0.01f);
            arrowHead (start.x, start.y, 0.0f, 1.0f, w * 0.26f);
            break;
        }
    }
    g.setColour (c);
    g.fillPath (p);
}

//==============================================================================
StepsBox::StepsBox()
{
    setTooltip (fr ("Nombre de pas (1 à 32). Flèches, molette ou glisser vertical.\n"
                    "Les pas au-delà sont gardés : réduire puis augmenter les retrouve."));
    setRepaintsOnMouseActivity (true);
}

void StepsBox::change (int v)
{
    v = juce::jlimit (1, maxSteps, v);
    if (v == value) return;
    value = v;
    repaint();
    if (onChange) onChange (v);
}

void StepsBox::paint (juce::Graphics& g)
{
    const auto box = getLocalBounds().toFloat().reduced (1.0f);
    const bool over = isMouseOver (true);
    g.setColour (col::panel.brighter (over ? 0.12f : 0.0f));
    g.fillRoundedRectangle (box, ccb::metrics::corner);
    g.setColour (over ? accent.withAlpha (0.7f) : col::line);
    g.drawRoundedRectangle (box, ccb::metrics::corner, 1.0f);

    const float aw = box.getHeight() * 0.8f;
    auto arrow = [&] (juce::Rectangle<float> r, bool left)
    {
        const auto c = r.getCentre();
        const float s = r.getHeight() * 0.18f;
        juce::Path t;
        if (left) t.addTriangle (c.x + s * 0.6f, c.y - s, c.x + s * 0.6f, c.y + s, c.x - s * 0.8f, c.y);
        else      t.addTriangle (c.x - s * 0.6f, c.y - s, c.x - s * 0.6f, c.y + s, c.x + s * 0.8f, c.y);
        g.setColour (over ? col::text : col::dim);
        g.fillPath (t);
    };
    arrow (box.withWidth (aw), true);
    arrow (box.withTrimmedLeft (box.getWidth() - aw), false);

    auto mid = box.reduced (aw, 0.0f);
    g.setFont (L::titleFont (11.0f));
    g.setColour (col::dim);
    g.drawText ("PAS", mid.removeFromLeft (28.0f), juce::Justification::centredRight);
    g.setFont (L::titleFont (15.0f));
    g.setColour (accent);
    g.drawText (juce::String (value), mid, juce::Justification::centred);
}

void StepsBox::mouseDown (const juce::MouseEvent& e)
{
    const float aw = (float) getHeight() * 0.8f;
    dragging = false;
    dragStartValue = value;
    if (e.position.x < aw)                         change (value - 1);
    else if (e.position.x > (float) getWidth() - aw) change (value + 1);
    else                                           dragging = true;
}

void StepsBox::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging)
        change (dragStartValue - e.getDistanceFromDragStartY() / 8);
}

void StepsBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) > 0.0f)
        change (value + (w.deltaY > 0.0f ? 1 : -1));
}

//==============================================================================
ShaperScreen::ShaperScreen (ShaperHost& p, juce::AudioProcessorValueTreeState& state)
    : ccb::CCBScreen (hostAccent (p), 30),
      grid (p),
      proc (p),
      shiftL (IconButton::Icon::shiftLeft,  fr ("Décaler d'un pas à gauche (flèche gauche). Agit sur la sélection, sinon sur tout le pattern.")),
      shiftR (IconButton::Icon::shiftRight, fr ("Décaler d'un pas à droite (flèche droite). Agit sur la sélection, sinon sur tout le pattern.")),
      invert (IconButton::Icon::invert,     fr ("Inverser haut / bas : les pleins deviennent des creux. Sélection ou tout le pattern.")),
      mirror (IconButton::Icon::mirror,     fr ("Symétriser gauche / droite : le pattern joue à l'envers. Sélection ou tout le pattern.")),
      dup (IconButton::Icon::duplicate,     fr ("Dupliquer la première moitié sur la seconde (Ctrl+D).")),
      undo (IconButton::Icon::undo,         fr ("Annuler (Ctrl+Z) : revient au pattern d'avant (génération ou édition).")),
      redo (IconButton::Icon::redo,         fr ("Rétablir (Ctrl+Maj+Z ou Ctrl+Y).")),
      style (state, p.getIDs().style, {}, fr ("Style du générateur. Flèches pour changer, clic sur le nom pour la liste."), hostAccent (p)),
      lockRhythm (state, p.getIDs().lockRhythm, "RYTHME",
                  fr ("Garde le rythme (quels pas jouent) : le générateur ne change que le reste."), col::cyan),
      lockLevel (state, p.getIDs().lockLevel, "NIVEAUX", fr ("Garde le niveau de chaque pas."), col::cyan),
      lockShape (state, p.getIDs().lockShape, "FORMES", fr ("Garde la forme de chaque pas (gate, decay, rampe...)."), col::cyan),
      lockRatchet (state, p.getIDs().lockRatchet, "RATCHETS", fr ("Garde les ratchets de chaque pas."), col::cyan)
{
    addAndMakeVisible (grid);
    for (auto* c : std::initializer_list<juce::Component*> { &steps, &rate, &faster, &slower, &gridMode, &snap, &presets, &shiftL, &shiftR,
                                                             &invert, &mirror, &dup, &undo, &redo, &style,
                                                             &lockRhythm, &lockLevel, &lockShape, &lockRatchet })
        addAndMakeVisible (c);

    for (auto* b : { &rate, &faster, &slower, &gridMode, &snap, &presets })
        b->setColour (juce::TextButton::buttonOnColourId, hostAccent (p));
    rate.setTooltip (fr ("Résolution d'un pas."));
    faster.setButtonText (juce::String::fromUTF8 ("×2"));
    slower.setButtonText (juce::String::fromUTF8 ("÷2"));
    faster.setTooltip (fr ("×2 : le motif est lu deux fois plus vite (résolution divisée par deux, ex. 1/16 -> 1/32). Rien ne change dans le dessin."));
    slower.setTooltip (fr ("÷2 : le motif est lu deux fois moins vite (ex. 1/16 -> 1/8). Rien ne change dans le dessin."));
    faster.onClick = [this] { changeSpeed (-1); };
    slower.onClick = [this] { changeSpeed (1); };
    gridMode.setTooltip (fr ("Grille binaire, triolet ou pointée (aussi au clic droit dans la grille). "
                             "En binaire, le générateur ne fait jamais de triolets."));
    snap.setTooltip (fr ("Snap : les points s'accrochent à la grille (quarts de pas, niveaux par 5 %). "
                         "Désactiver pour placer les points librement."));
    presets.setTooltip (fr ("Banque de patterns fournie : charge un pattern dans la zone d'édition (annulable)."));

    steps.accent = hostAccent (p);
    for (auto* b : { &shiftL, &shiftR, &invert, &mirror, &dup, &undo, &redo })
        b->setColour (juce::TextButton::buttonOnColourId, hostAccent (p));
    steps.onChange = [this] (int v) { grid.setNumSteps (v); refresh(); };
    rate.onClick = [this] { showRateMenu(); };
    gridMode.onClick = [this] { showGridMenu(); };
    presets.onClick = [this] { showPresetMenu(); };
    snap.setClickingTogglesState (true);
    snap.onClick = [this] { proc.snap = snap.getToggleState(); };

    shiftL.onClick = [this] { grid.shiftSteps (-1); };
    shiftR.onClick = [this] { grid.shiftSteps (1); };
    invert.onClick = [this] { grid.invertSteps(); };
    mirror.onClick = [this] { grid.mirrorSteps(); };
    dup.onClick = [this] { grid.duplicateFirstHalf(); };
    undo.onClick = [this] { proc.getStore().undo(); grid.clearSelection(); refresh(); };
    redo.onClick = [this] { proc.getStore().redo(); grid.clearSelection(); refresh(); };
    grid.onEdited = [this] { refresh(); };

    refresh();
}

void ShaperScreen::refresh()
{
    const auto& p = proc.getStore().editPattern();
    steps.setValue (p.numSteps);
    faster.setEnabled (p.rate != Rate::r1_32);
    slower.setEnabled (p.rate != Rate::r1_1);
    rate.setButtonText (rateName (p.rate));
    gridMode.setButtonText (gridName (p.grid));
    gridMode.setToggleState (p.grid != GridMode::binary, juce::dontSendNotification);
    snap.setToggleState (proc.snap, juce::dontSendNotification);
    undo.setEnabled (proc.getStore().canUndo());
    redo.setEnabled (proc.getStore().canRedo());
    if (p.name != presetName)
    {
        presetName = p.name;
        repaint (presetNameArea);
    }
    lastVersion = proc.getStore().getVersion();
    grid.repaint();
}

void ShaperScreen::advance (float)
{
    if (lastVersion != proc.getStore().getVersion())
        refresh();
    if (snap.getToggleState() != proc.snap)
        snap.setToggleState (proc.snap, juce::dontSendNotification);
    grid.repaint();
}

void ShaperScreen::resized()
{
    auto r = getLocalBounds().reduced (pad);

    // Barre de grille
    auto top = r.removeFromTop (barH);
    steps.setBounds (top.removeFromLeft (112));   top.removeFromLeft (gap);
    rate.setBounds (top.removeFromLeft (62));     top.removeFromLeft (4);
    faster.setBounds (top.removeFromLeft (34));   top.removeFromLeft (4);
    slower.setBounds (top.removeFromLeft (34));   top.removeFromLeft (gap);
    gridMode.setBounds (top.removeFromLeft (92)); top.removeFromLeft (gap);
    snap.setBounds (top.removeFromLeft (62));     top.removeFromLeft (gap * 3);
    for (auto* b : std::initializer_list<juce::Component*> { &shiftL, &shiftR, &invert, &mirror, &dup })
    {
        b->setBounds (top.removeFromLeft (barH + 4));
        top.removeFromLeft (4);
    }
    presets.setBounds (top.removeFromRight (100));
    top.removeFromRight (gap);
    presetNameArea = top.withTrimmedLeft (gap * 2);

    r.removeFromTop (gap);

    // Barre du generateur
    auto bottom = r.removeFromBottom (barH + 2);
    style.setBounds (bottom.removeFromLeft (178)); bottom.removeFromLeft (gap);
    genArea = bottom.removeFromLeft (120);         bottom.removeFromLeft (gap);
    undo.setBounds (bottom.removeFromLeft (barH + 6)); bottom.removeFromLeft (4);
    redo.setBounds (bottom.removeFromLeft (barH + 6));
    auto locks = bottom.removeFromRight (4 * 92 + 3 * 4);
    for (auto* t : { &lockRhythm, &lockLevel, &lockShape, &lockRatchet })
    {
        t->setBounds (locks.removeFromLeft (92));
        locks.removeFromLeft (4);
    }
    lockLabelArea = bottom.withTrimmedRight (8);

    r.removeFromBottom (gap);
    grid.setBounds (r);
}

void ShaperScreen::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setColour (col::panel.darker (0.25f));
    g.fillRoundedRectangle (area, ccb::metrics::corner);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (area.reduced (0.5f), ccb::metrics::corner, 1.0f);

    g.setFont (L::monoFont (13.0f));
    g.setColour (col::dim);
    if (presetName.isNotEmpty())
        g.drawText (juce::String::fromUTF8 ("« ") + presetName + juce::String::fromUTF8 (" »"),
                    presetNameArea, juce::Justification::centredRight);
    g.setFont (L::titleFont (11.5f));
    g.drawText ("VERROUS", lockLabelArea, juce::Justification::centredRight);
}

//==============================================================================
void ShaperScreen::showRateMenu()
{
    const auto& p = proc.getStore().editPattern();
    juce::PopupMenu m;
    for (int i = 0; i < numRates; ++i)
        m.addItem (i + 1, rateName ((Rate) i), true, (int) p.rate == i);
    juce::Component::SafePointer<ShaperScreen> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&rate),
                     [safe] (int r) { if (safe != nullptr && r > 0) { safe->grid.setRate ((Rate) (r - 1)); safe->refresh(); } });
}

void ShaperScreen::showGridMenu()
{
    const auto& p = proc.getStore().editPattern();
    juce::PopupMenu m;
    for (int i = 0; i < 3; ++i)
        m.addItem (i + 1, gridName ((GridMode) i), true, (int) p.grid == i);
    juce::Component::SafePointer<ShaperScreen> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gridMode),
                     [safe] (int r) { if (safe != nullptr && r > 0) { safe->grid.setGridMode ((GridMode) (r - 1)); safe->refresh(); } });
}

void ShaperScreen::showPresetMenu()
{
    const auto& bank = FactoryBank::entries();
    juce::PopupMenu m;
    juce::StringArray cats;
    for (const auto& e : bank) cats.addIfNotAlreadyThere (e.category);
    for (const auto& c : cats)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) bank.size(); ++i)
            if (bank[(size_t) i].category == c)
                sub.addItem (i + 1, bank[(size_t) i].name);
        m.addSubMenu (c, sub);
    }
    juce::Component::SafePointer<ShaperScreen> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presets),
                     [safe] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        auto& self = *safe;
        self.proc.getStore().set (editIndex, FactoryBank::entries()[(size_t) r - 1].pattern);
        self.grid.clearSelection();
        self.refresh();
    });
}

} // namespace shaper

namespace shaper
{
void ShaperScreen::changeSpeed (int direction)
{
    const int r = (int) proc.getStore().editPattern().rate + direction;
    if (r < 0 || r >= numRates) return;
    grid.setRate ((Rate) r);
    refresh();
}
} // namespace shaper
