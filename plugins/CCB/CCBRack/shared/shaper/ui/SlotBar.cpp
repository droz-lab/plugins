#include "SlotBar.h"
#include "ShaperHost.h"
#include "GridView.h"
#include "ui/CCBLookAndFeel.h"

namespace shaper
{

namespace
{
    namespace col = ccb::colours;
    using L = ccb::CCBLookAndFeel;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
}

SlotBar::SlotBar (ShaperHost& p) : proc (p)
{
    setName ("slots");
    store.setClickingTogglesState (true);
    store.setColour (juce::TextButton::buttonOnColourId, col::amber);
    store.setTooltip (fr ("STORE puis un numéro : range le pattern de la zone d'édition dans ce slot "
                          "(écrase ce qu'il y avait, annulable avec Ctrl+Z)."));
    store.onClick = [this] { storeArmed = store.getToggleState(); for (auto* t : thumbs) t->repaint(); };
    addAndMakeVisible (store);

    editButton.setButtonText (fr ("ÉDIT"));
    editButton.setColour (juce::TextButton::buttonOnColourId, hostAccent (proc));
    editButton.setTooltip (fr ("Entendre la zone d'édition (le paramètre « Pattern » passe sur Édition)."));
    editButton.onClick = [this] { proc.setActiveSlot (editIndex); update(); };
    addAndMakeVisible (editButton);

    for (int i = 1; i <= numSlots; ++i)
    {
        auto* t = thumbs.add (new Thumb (*this, i));
        t->setTooltip (fr ("Pattern ") + juce::String (i)
                       + fr (". Clic : le recharger dans la zone d'édition. STORE puis clic : y ranger la zone d'édition. "
                             "Le paramètre automatisable « Pattern » choisit ce qu'on entend dans le morceau. Clic droit : vider."));
        addAndMakeVisible (t);
    }
    update();
}

void SlotBar::slotClicked (int slot)
{
    auto& st = proc.getStore();
    if (storeArmed)
    {
        st.storeTo (slot);
        storeArmed = false;
        store.setToggleState (false, juce::dontSendNotification);
    }
    else if (st.isFilled (slot))
    {
        st.recall (slot);
        proc.setActiveSlot (editIndex);
    }
    update();
    for (auto* t : thumbs) t->repaint();
}

void SlotBar::update()
{
    const int a = proc.getActiveSlot();
    const int v = proc.getStore().getVersion();
    const float ph = proc.getEngine().playhead.load();
    if (a != shownActive)
        editButton.setToggleState (a == editIndex, juce::dontSendNotification);
    if (a != shownActive || v != shownVersion)
        for (auto* t : thumbs) t->repaint();
    else if (a != editIndex && std::abs (ph - shownPlayhead) > 1.0e-4f)
        thumbs[a - 1]->repaint();
    shownActive = a;
    shownVersion = v;
    shownPlayhead = ph;
}

void SlotBar::resized()
{
    auto r = getLocalBounds();
    store.setBounds (r.removeFromLeft (64));
    r.removeFromLeft (6);
    editButton.setBounds (r.removeFromLeft (52));
    r.removeFromLeft (10);
    const int w = r.getWidth() / numSlots;
    for (auto* t : thumbs)
        t->setBounds (r.removeFromLeft (w).reduced (2, 0));
}

void SlotBar::showMenu (int slot)
{
    auto& st = proc.getStore();
    juce::PopupMenu m;
    m.addSectionHeader ("PATTERN " + juce::String (slot));
    m.addItem (1, fr ("Recharger dans la zone d'édition"), st.isFilled (slot));
    m.addItem (2, fr ("Ranger la zone d'édition ici"));
    m.addItem (3, fr ("Vider"), st.isFilled (slot));
    juce::Component::SafePointer<SlotBar> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (thumbs[slot - 1]), [safe, slot] (int r)
    {
        if (safe == nullptr) return;
        auto& s = safe->proc.getStore();
        if (r == 1) { s.recall (slot); safe->proc.setActiveSlot (editIndex); }
        if (r == 2) s.storeTo (slot);
        if (r == 3) s.clear (slot);
        safe->update();
    });
}

//==============================================================================
void SlotBar::Thumb::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) owner.showMenu (index);
    else                      owner.slotClicked (index);
}

void SlotBar::Thumb::paint (juce::Graphics& g)
{
    auto& proc = owner.proc;
    const bool filled = proc.getStore().isFilled (index);
    const bool heard = proc.getActiveSlot() == index;
    const bool over = isMouseOver();
    const auto box = getLocalBounds().toFloat().reduced (0.5f);

    g.setColour (col::panel.brighter (over ? 0.12f : 0.0f));
    g.fillRoundedRectangle (box, ccb::metrics::corner);

    // Miniature de la courbe rangee
    auto area = box.reduced (3.0f, 4.0f);
    if (filled)
    {
        const auto& p = proc.getStore().get (index);
        juce::Path c;
        const int n = juce::jmax (8, (int) area.getWidth() * 2);
        for (int k = 0; k <= n; ++k)
        {
            const double ph = juce::jmin (0.999999, (double) k / n);
            const float x = area.getX() + (float) ph * area.getWidth();
            const float y = area.getBottom() - p.evaluate (ph) * area.getHeight();
            if (k == 0) c.startNewSubPath (x, y); else c.lineTo (x, y);
        }
        juce::Path fill (c);
        fill.lineTo (area.getRight(), area.getBottom());
        fill.lineTo (area.getX(), area.getBottom());
        fill.closeSubPath();
        const auto cc = heard ? hostAccent (proc) : hostAccent (proc).withAlpha (0.55f);
        g.setColour (cc.withAlpha (0.18f));
        g.fillPath (fill);
        g.setColour (cc);
        g.strokePath (c, juce::PathStrokeType (1.2f));

        const float ph = proc.getEngine().playhead.load();
        if (heard && ph >= 0.0f)
        {
            g.setColour (col::cyan.withAlpha (0.8f));
            const float x = area.getX() + ph * area.getWidth();
            g.drawVerticalLine ((int) x, area.getY(), area.getBottom());
        }
    }

    // Numero
    g.setFont (L::titleFont (11.5f));
    g.setColour (filled ? col::text.withAlpha (0.85f) : col::dim);
    g.drawText (juce::String (index), box.reduced (4.0f, 1.0f), juce::Justification::topLeft);

    // Cadre : slot entendu (neon), STORE arme (ambre), sinon discret
    juce::Path frame;
    frame.addRoundedRectangle (box, ccb::metrics::corner);
    if (owner.storeArmed)
        L::strokeGlow (g, frame, col::amber.withAlpha (over ? 1.0f : 0.6f), 1.2f, over ? 1.0f : 0.4f);
    else if (heard)
        L::strokeGlow (g, frame, hostAccent (proc), 1.2f, 1.0f);
    else
    {
        g.setColour (over ? hostAccent (proc).withAlpha (0.6f) : col::line);
        g.strokePath (frame, juce::PathStrokeType (1.0f));
    }
}

} // namespace shaper
