#include "RackView.h"
#include <map>
#include "ui/panels/FilterPanel.h"
#include "ui/panels/DistortionPanel.h"
#include "ui/panels/TapePanel.h"
#include "ui/panels/CompPanel.h"
#include "ui/panels/CrushPanel.h"
#include "ui/panels/NoisePanel.h"
#include "ui/panels/DelayPanel.h"
#include "ui/panels/ReverbPanel.h"

namespace ccb
{

namespace
{
    namespace col = colours;

    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    constexpr int W = RackView::baseWidth, H = RackView::baseHeight;
    constexpr int margin = 16, consoleTop = 72, footerH = 28;
    constexpr int consoleH = H - consoleTop - footerH - 2;
    constexpr int narrowW = 104, chipW = 26, xyW = 140, gap = 6;
    constexpr int navH = 36;
    /** La console laisse la place a la colonne de droite (toujours visible). */
    constexpr int consoleW = W - 2 * margin - xyW - gap;

    int wideWidth()
    {
        const int fixed = 3 * narrowW + 3 * chipW + 10 * gap;
        return (consoleW - fixed) / 5;
    }

    /** Potard (CCBKnob) sous un composant, en remontant les parents. */
    CCBKnob* knobFrom (juce::Component* c)
    {
        for (; c != nullptr; c = c->getParentComponent())
            if (auto* k = dynamic_cast<CCBKnob*> (c))
                return k;
        return nullptr;
    }

    void collectKnobs (juce::Component& c, std::vector<CCBKnob*>& out)
    {
        for (auto* child : c.getChildren())
        {
            if (! child->isVisible()) continue;
            if (auto* k = dynamic_cast<CCBKnob*> (child)) out.push_back (k);
            else collectKnobs (*child, out);
        }
    }
}

//==============================================================================
RackPresetBar::RackPresetBar (RackController& c) : controller (c)
{
    for (auto* b : { &prev, &next, &save })
        addAndMakeVisible (b);
    prev.setTooltip (fr ("Preset précédent"));
    next.setTooltip (fr ("Preset suivant"));
    save.setTooltip (fr ("Sauvegarder les réglages actuels comme preset (réglages, ordre de la chaîne, cadenas)."));
    prev.onClick = [this] { step (-1); };
    next.onClick = [this] { step (+1); };
    save.onClick = [this] { showSaveDialog(); };
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::Rectangle<int> RackPresetBar::nameBox() const
{
    return getLocalBounds().withTrimmedLeft (64).withTrimmedRight (70);
}

void RackPresetBar::resized()
{
    auto r = getLocalBounds();
    prev.setBounds (r.removeFromLeft (30).reduced (0, 6));
    r.removeFromLeft (4);
    next.setBounds (r.removeFromLeft (30).reduced (0, 6));
    save.setBounds (r.removeFromRight (62).reduced (0, 6));
}

void RackPresetBar::paint (juce::Graphics& g)
{
    auto box = nameBox().toFloat().reduced (4.0f, 4.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (box, 4.0f);
    g.setColour (isMouseOver() ? col::text.withAlpha (0.5f) : col::panelEdge);
    g.drawRoundedRectangle (box, 4.0f, 1.0f);
    auto t = box.reduced (10.0f, 0.0f);
    const auto cat = controller.getCurrentPresetCategory();
    if (cat.isNotEmpty())
    {
        g.setColour (col::dim);
        g.setFont (CCBLookAndFeel::monoFont (12.0f));
        g.drawText (cat.toUpperCase(), t.removeFromLeft (84.0f), juce::Justification::centredLeft);
    }
    g.setColour (col::text);
    g.setFont (CCBLookAndFeel::titleFont (16.0f));
    g.drawText (controller.getCurrentPresetName() + fr ("  ▾"), t, juce::Justification::centredLeft);
}

void RackPresetBar::mouseUp (const juce::MouseEvent& e)
{
    if (nameBox().contains (e.getPosition()))
        showMenu();
}

std::vector<RackPreset> RackPresetBar::allPresets() const
{
    std::vector<RackPreset> list;
    list.push_back (RackController::initPreset());
    for (const auto& p : RackController::factoryPresets()) list.push_back (p);
    for (const auto& p : controller.loadUserPresets()) list.push_back (p);
    return list;
}

void RackPresetBar::step (int delta)
{
    const auto list = allPresets();
    int idx = 0;
    for (int i = 0; i < (int) list.size(); ++i)
        if (list[(size_t) i].name == controller.getCurrentPresetName() && list[(size_t) i].category == controller.getCurrentPresetCategory())
            idx = i;
    idx = (idx + delta + (int) list.size()) % (int) list.size();
    controller.applyPreset (list[(size_t) idx]);
    repaint();
}

void RackPresetBar::showMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Init", true, controller.getCurrentPresetName() == "Init");
    const auto& factory = RackController::factoryPresets();
    for (const auto& cat : RackController::categories())
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) factory.size(); ++i)
            if (factory[(size_t) i].category == cat)
                sub.addItem (100 + i, factory[(size_t) i].name, true, factory[(size_t) i].name == controller.getCurrentPresetName());
        menu.addSubMenu (cat, sub);
    }
    const auto user = controller.loadUserPresets();
    juce::PopupMenu userMenu;
    for (int i = 0; i < (int) user.size(); ++i)
        userMenu.addItem (1000 + i, user[(size_t) i].category + " / " + user[(size_t) i].name);
    menu.addSubMenu ("User", userMenu, ! user.empty());
    menu.addSeparator();
    menu.addItem (2, fr ("Sauvegarder..."));
    menu.addItem (3, fr ("Ouvrir le dossier des presets"));

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, factory, user] (int r)
    {
        if (r == 1)                                     controller.applyPreset (RackController::initPreset());
        else if (r == 2)                                showSaveDialog();
        else if (r == 3)                                { RackController::userPresetFolder().createDirectory(); RackController::userPresetFolder().startAsProcess(); }
        else if (r >= 100 && r < 100 + (int) factory.size()) controller.applyPreset (factory[(size_t) (r - 100)]);
        else if (r >= 1000 && r < 1000 + (int) user.size())  controller.applyPreset (user[(size_t) (r - 1000)]);
        repaint();
    });
}

void RackPresetBar::showSaveDialog()
{
    auto* w = new juce::AlertWindow (fr ("Sauvegarder le preset"), fr ("Nom et catégorie du preset :"), juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor ("name", controller.getCurrentPresetName() == "Init" ? juce::String() : controller.getCurrentPresetName(), "Nom");
    auto cats = RackController::categories();
    cats.add ("User");
    w->addComboBox ("cat", cats, fr ("Catégorie"));
    if (auto* cb = w->getComboBoxComponent ("cat"))
        cb->setSelectedItemIndex (juce::jmax (0, cats.indexOf (controller.getCurrentPresetCategory())), juce::dontSendNotification);
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int result)
    {
        if (result == 1)
        {
            const auto name = w->getTextEditorContents ("name");
            const auto cat = w->getComboBoxComponent ("cat") != nullptr ? w->getComboBoxComponent ("cat")->getText() : juce::String ("User");
            controller.saveUserPreset (name, cat);
        }
        repaint();
    }), true);
}

//==============================================================================
RackView::RackView (RackUiContext& c)
    : ctx (c),
      presets (c.controller),
      rndAmount (c.state, RackEngine::IDs::rndAmount, "Amount",
                 fr ("Ampleur du RND global : faible = petites variations et peu d'échanges de place, 100 % = tout est retiré."),
                 col::magenta, false, CCBKnob::Style::linear),
      input  (c.state, RackEngine::IDs::input,  "Input",  fr ("Gain d'entrée du rack (pousse toute la chaîne)."), col::cyan, true),
      output (c.state, RackEngine::IDs::output, "Output", fr ("Gain de sortie du rack."), col::cyan, true),
      amount (c.state, RackEngine::IDs::amount, "Amount", fr ("Intensité de tout le rack : 0 = tous les modules neutres, 100 % = les réglages tels quels. "
                                                               "Ce n'est pas un mélange sec / traité : pas de phasing."), col::amber),
      bypass (c.state, RackEngine::IDs::bypass, "BYPASS", fr ("Contourne tout le rack, sans clic."), col::magenta),
      zeroLatency (c.state, RackEngine::IDs::zeroLatency, "ZERO LATENCY",
                   fr ("Mode zéro latence : plus aucun suréchantillonnage (Filter, Distortion, Tape, Comp). "
                       "Pratique pour jouer en direct ; un peu plus de repliement dans les aigus saturés. "
                       "Le basculement coupe le son un instant."), col::cyan),
      xyColumn (c)
{
    setSize (W, H);
    for (auto* comp : std::initializer_list<juce::Component*> { &presets, &rnd, &rndAmount, &input, &output, &amount, &bypass, &zeroLatency, &console })
        addAndMakeVisible (comp);
    addChildComponent (nav);
    addChildComponent (detailHolder);

    rnd.setColour (juce::TextButton::buttonOnColourId, col::magenta);
    rnd.setTooltip (fr ("RND global : nouveaux réglages et nouvel ordre pour les modules sans cadenas. "
                        "Ne touche jamais aux EQ, au Multiband, au pad XY ni aux ON / OFF."));
    rnd.onClick = [this]
    {
        const float a = ctx.state.getRawParameterValue (RackEngine::IDs::rndAmount)->load() * 0.01f;
        ctx.controller.randomize (a, rng);
    };

    for (int i = 0; i < numRackModules; ++i)
    {
        strips[(size_t) i] = std::make_unique<RackStrip> ((RackSlot) i, ctx);
        auto& s = *strips[(size_t) i];
        s.onOpen = [this] (RackSlot sl) { openDetail (sl); };
        s.drag = { [this] (RackSlot sl, const juce::MouseEvent& e) { startDrag (sl, e); },
                   [this] (RackSlot sl, const juce::MouseEvent& e) { moveDrag (sl, e); },
                   [this] (RackSlot sl, const juce::MouseEvent& e) { endDrag (sl, e); } };
        console.addAndMakeVisible (s);
    }
    const RackSlot utils[3] = { RackSlot::eq1, RackSlot::eq2, RackSlot::multiband };
    for (int i = 0; i < 3; ++i)
    {
        chips[(size_t) i] = std::make_unique<RackInsertChip> (utils[i], ctx);
        auto& ch = *chips[(size_t) i];
        ch.onClick = [this] (RackSlot sl) { toggleUtility (sl); };
        ch.drag = { [this] (RackSlot sl, const juce::MouseEvent& e) { startDrag (sl, e); },
                    [this] (RackSlot sl, const juce::MouseEvent& e) { moveDrag (sl, e); },
                    [this] (RackSlot sl, const juce::MouseEvent& e) { endDrag (sl, e); } };
        console.addAndMakeVisible (ch);
    }
    addAndMakeVisible (xyColumn);
    for (int i = 0; i < RackLfo::numLfos; ++i)
    {
        auto& strip = xyColumn.getLfoStrip (i);
        strip.onExpand = [this] (int l) { toggleLfoPanel (l); };
        strip.hand.onDragStart = [this] (int l, const juce::MouseEvent& e) { lfoDragStart (l, e); };
        strip.hand.onDragMove  = [this] (int l, const juce::MouseEvent& e) { lfoDragMove (l, e); };
        strip.hand.onDragEnd   = [this] (int l, const juce::MouseEvent& e) { lfoDragEnd (l, e); };
        strip.hand.onWheel     = [this] (int, float d) { lfoDragWheel (d); };
    }

    ctx.controller.onChange = [this] { triggerAsyncUpdate(); };
    resized();
    step();
    startTimerHz (30);
}

RackView::~RackView()
{
    stopTimer();
    ctx.controller.clearPreview();
    ctx.controller.onChange = nullptr;
    cancelPendingUpdate();
}

void RackView::handleAsyncUpdate()
{
    if (draggingSlot == RackSlot::count)
        layoutConsole (false);
    presets.refresh();
    for (auto& s : strips) s->repaint();
    if (detailPanel != nullptr) nav.repaint();
}

//==============================================================================
int RackView::itemWidth (RackSlot s) const
{
    if (! isModule (s)) return chipW;
    return RackStrip::isWide (s) ? wideWidth() : narrowW;
}

juce::Component* RackView::itemFor (RackSlot s) const
{
    if (isModule (s)) return strips[(size_t) s].get();
    if (s == RackSlot::eq1) return chips[0].get();
    if (s == RackSlot::eq2) return chips[1].get();
    if (s == RackSlot::multiband) return chips[2].get();
    return nullptr;
}

RackStrip* RackView::getStrip (RackSlot s) const
{
    return isModule (s) ? strips[(size_t) s].get() : nullptr;
}

int RackView::positionOf (const RackOrder& order, RackSlot s) const
{
    int x = 0;
    for (auto o : order)
    {
        if (o == s) return x;
        x += itemWidth (o) + gap;
    }
    return x;
}

void RackView::layoutOrder (const RackOrder& order, RackSlot skip, bool animate)
{
    auto& anim = juce::Desktop::getInstance().getAnimator();
    int x = 0;
    for (auto s : order)
    {
        const int w = itemWidth (s);
        if (auto* c = itemFor (s); c != nullptr && s != skip)
        {
            const juce::Rectangle<int> target (x, 0, w, consoleH);
            if (animate)
            {
                if (c->getBounds() != target)
                    anim.animateComponent (c, target, 1.0f, 140, false, 0.4, 1.0);
            }
            else
            {
                anim.cancelAnimation (c, false);
                c->setBounds (target);
            }
        }
        x += w + gap;
    }
}

void RackView::layoutConsole (bool animate)
{
    layoutOrder (ctx.controller.getOrder(), RackSlot::count, animate);
    positionPopup();
}

void RackView::resized()
{
    presets.setBounds (224, 12, 430, 44);
    rnd.setBounds (676, 20, 64, 28);
    rndAmount.setBounds (756, 10, 120, 46);
    input.setBounds (890, 8, 58, 56);
    output.setBounds (948, 8, 58, 56);
    amount.setBounds (1018, 0, 92, 68);
    bypass.setBounds (1126, 20, 110, 28);
    zeroLatency.setBounds (W - 196, H - 26, 180, 22);
    console.setBounds (margin, consoleTop, consoleW, consoleH);
    xyColumn.setBounds (W - margin - xyW, consoleTop, xyW, consoleH);
    nav.setBounds (margin, consoleTop, consoleW, navH);
    detailHolder.setBounds (margin, consoleTop + navH + 6, consoleW, consoleH - navH - 6);
    if (detailBypass != nullptr)
        detailBypass->setBounds (detailHolder.getRight() - 124, detailHolder.getY() + 6, 120, 32);
    if (detailPanel != nullptr)
    {
        const float sc = juce::jmin ((float) detailHolder.getWidth() / (float) CCBModuleLayout::baseWidth,
                                     (float) detailHolder.getHeight() / (float) CCBModuleLayout::baseHeight);
        detailPanel->setTransform (juce::AffineTransform::scale (sc));   // cale a gauche : BYPASS a droite
    }
    layoutConsole (false);
}

void RackView::paint (juce::Graphics& g)
{
    using L = CCBLookAndFeel;
    L::drawBackground (g, getLocalBounds().toFloat());
    g.setFont (L::titleFont (30.0f));
    g.setColour (col::magenta);
    g.drawText ("CCB", juce::Rectangle<float> (20.0f, 12.0f, 80.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::text);
    g.drawText ("// RACK", juce::Rectangle<float> (88.0f, 12.0f, 130.0f, 40.0f), juce::Justification::centredLeft);

    // Amount general : le reglage le plus important, mis en valeur (cadre ambre)
    {
        auto box = amount.getBounds().toFloat().expanded (4.0f, 0.0f).withTrimmedBottom (-2.0f);
        g.setColour (col::amber.withAlpha (0.07f));
        g.fillRoundedRectangle (box, 6.0f);
        juce::Path frame;
        frame.addRoundedRectangle (box.reduced (0.5f), 6.0f);
        CCBLookAndFeel::strokeGlow (g, frame, col::amber.withAlpha (0.55f), 1.0f, 0.4f);
        // Input / Output : un groupe discret
        auto io = input.getBounds().getUnion (output.getBounds()).toFloat().expanded (2.0f, 0.0f);
        g.setColour (col::panel.withAlpha (0.6f));
        g.fillRoundedRectangle (io, 6.0f);
    }
    // RND relie a son Amount : un fil magenta
    CCBDrawer::drawRndLink (g, rnd.getBounds(), rndAmount.getBounds(), col::magenta);

    // Niveaux d'entree / sortie du rack
    auto meters = juce::Rectangle<float> (1252.0f, 18.0f, 128.0f, 32.0f);
    const float lv[2] = { ctx.engine.getInputLevel(), ctx.engine.getOutputLevel() };
    const char* names[2] = { "IN", "OUT" };
    for (int i = 0; i < 2; ++i)
    {
        auto row = meters.removeFromTop (16.0f).reduced (0.0f, 3.0f);
        g.setColour (col::dim);
        g.setFont (L::monoFont (11.0f));
        g.drawText (names[i], row.removeFromLeft (28.0f), juce::Justification::centredLeft);
        g.setColour (col::line);
        g.fillRoundedRectangle (row, 2.0f);
        const float u = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (lv[i], -60.0f) + 60.0f) / 60.0f);
        g.setColour (lv[i] > 0.99f ? col::magenta : col::cyan);
        g.fillRoundedRectangle (row.withWidth (row.getWidth() * u), 2.0f);
    }

    g.setColour (col::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (footer, juce::Rectangle<float> (20.0f, (float) H - 24.0f, (float) W - 240.0f, 20.0f), juce::Justification::centredLeft);
}

//==============================================================================
// LFO : glisser la main sur un potard, apercu, molette, Maj = bipolaire
bool RackView::isKnobHidden (CCBKnob* k, juce::Rectangle<float> box) const
{
    // Un potard cache sous un panneau deplie (EQ, Multiband, LFO) ne compte pas
    for (juce::Component* over : { (juce::Component*) popup.get(), (juce::Component*) lfoPanel.get() })
        if (over != nullptr && ! over->isParentOf (k) && over->getBounds().toFloat().intersects (box))
            return true;
    return false;
}

CCBKnob* RackView::modulatableKnobAt (juce::Point<int> viewPos)
{
    auto ok = [this] (CCBKnob* k) { return k != nullptr && k->getParameter() != nullptr
                                         && ctx.engine.isModulatable (k->getParameter()->getParameterID()); };
    // 1. Ce qu'il y a sous la souris
    if (auto* k = knobFrom (getComponentAt (viewPos)); ok (k))
        return k;
    // 2. Sinon, le potard visible dont le bouton contient le point (avec un peu de marge) :
    //    rien ne doit bloquer l'apercu (un calque transparent, un libelle...)
    std::vector<CCBKnob*> knobs;
    collectKnobs (*this, knobs);
    CCBKnob* best = nullptr;
    float bestArea = 1.0e9f;
    for (auto* k : knobs)
    {
        if (! ok (k)) continue;
        const auto box = getLocalArea (&k->slider, k->slider.getLocalBounds()).toFloat();
        if (isKnobHidden (k, box) || ! box.expanded (4.0f).contains (viewPos.toFloat())) continue;
        const float area = box.getWidth() * box.getHeight();
        if (area < bestArea) { bestArea = area; best = k; }
    }
    return best;
}

void RackView::lfoDragStart (int lfo, const juce::MouseEvent& e)
{
    draggingLfo = lfo;
    hoverKnob = nullptr;
    previewIndex = -1;
    lfoDragMove (lfo, e);
}

void RackView::updatePreview()
{
    // Apercu en direct : l'affectation joue deja pendant le survol (son + point qui bouge)
    auto* k = hoverKnob.getComponent();
    if (draggingLfo >= 0 && k != nullptr)
        previewIndex = ctx.controller.setPreview (draggingLfo, k->getParameter()->getParameterID(), previewAmount, previewBipolar);
    else
    {
        ctx.controller.clearPreview();
        previewIndex = -1;
    }
}

void RackView::lfoDragMove (int lfo, const juce::MouseEvent& e)
{
    if (lfo != draggingLfo) return;
    const auto pos = e.getEventRelativeTo (this).getPosition();
    lfoDragPos = pos;
    const bool bipolar = e.mods.isShiftDown();
    auto* k = modulatableKnobAt (pos);
    const bool changed = k != hoverKnob.getComponent() || bipolar != previewBipolar;
    previewBipolar = bipolar;
    if (k != hoverKnob.getComponent())
    {
        hoverKnob = k;
        // Un potard deja module par ce LFO : l'apercu part de sa plage actuelle
        if (k != nullptr)
            for (const auto& a : ctx.controller.getAssignments())
                if (a.lfo == lfo && a.paramID == k->getParameter()->getParameterID())
                    previewAmount = a.amount;
    }
    if (changed) updatePreview();
    repaint();
}

void RackView::lfoDragWheel (float delta)
{
    if (draggingLfo < 0) return;
    previewAmount = juce::jlimit (-1.0f, 1.0f, previewAmount + delta * 0.1f);
    updatePreview();
    repaint();
}

void RackView::lfoDragEnd (int lfo, const juce::MouseEvent& e)
{
    if (lfo != draggingLfo) return;
    lfoDragMove (lfo, e);
    ctx.controller.clearPreview();
    previewIndex = -1;
    if (auto* k = hoverKnob.getComponent())
        ctx.controller.assign (lfo, k->getParameter()->getParameterID(), previewAmount, e.mods.isShiftDown());
    draggingLfo = -1;
    hoverKnob = nullptr;
    updateModRings();
    repaint();
}

void RackView::updateModRings()
{
    // Un petit anneau par affectation, au-dessus de son potard (a droite), comme sous le LFO
    for (auto& r : modRings)
        if (r->isDragging()) return;   // on ne bouge rien sous la souris
    std::vector<CCBKnob*> knobs;
    collectKnobs (*this, knobs);
    std::vector<std::pair<int, juce::Rectangle<int>>> wanted;
    std::map<CCBKnob*, int> perKnob;
    const auto& list = ctx.controller.getAssignments();
    for (int i = 0; i < (int) list.size(); ++i)
        for (auto* k : knobs)
            if (k->getParameter() != nullptr && k->getParameter()->getParameterID() == list[(size_t) i].paramID)
            {
                const auto box = getLocalArea (&k->slider, k->slider.getLocalBounds()).toFloat();
                if (isKnobHidden (k, box)) continue;
                const int n = perKnob[k]++;
                constexpr int d = 15;
                const int x = (int) box.getRight() - d + 4 - n * (d + 2);
                const int y = k->isRotary() ? (int) box.getY() - d + 5 : (int) box.getY() - d - 3;
                wanted.push_back ({ i, { x, y, d, d } });
            }
    while (modRings.size() > wanted.size()) modRings.pop_back();
    while (modRings.size() < wanted.size())
    {
        modRings.push_back (std::make_unique<RackModRing> (ctx));
        addAndMakeVisible (*modRings.back());
    }
    for (size_t i = 0; i < wanted.size(); ++i)
    {
        auto& r = *modRings[i];
        r.setAssignment (wanted[i].first);
        r.setBounds (wanted[i].second);
        r.setVisible (true);
        r.toFront (false);
        r.repaint();
    }
    if (lfoPanel != nullptr) lfoPanel->toFront (false);
}

void RackView::toggleLfoPanel (int lfo)
{
    const bool same = lfoPanel != nullptr && lfoPanel->getLfo() == lfo;
    lfoPanel = nullptr;
    for (int i = 0; i < RackLfo::numLfos; ++i) xyColumn.getLfoStrip (i).expanded = false;
    if (same) return;
    popup = nullptr;
    for (auto& ch : chips) ch->open = false;
    lfoPanel = std::make_unique<RackLfoPanel> (ctx, lfo);
    const juce::Component::SafePointer<RackView> self (this);
    lfoPanel->onClose = [self, lfo]
    {
        juce::MessageManager::callAsync ([sp = self, lfo]
        {
            if (sp != nullptr && sp->lfoPanel != nullptr && sp->lfoPanel->getLfo() == lfo) sp->toggleLfoPanel (lfo);
        });
    };
    addAndMakeVisible (*lfoPanel);
    lfoPanel->setTopLeftPosition (margin + (consoleW - lfoPanel->getWidth()) / 2, consoleTop + 40);
    xyColumn.getLfoStrip (lfo).expanded = true;
}

/** Anneau de modulation autour d'un potard : plage (de la valeur du potard a la valeur +
    plage, ou de part et d'autre en bipolaire) et point = valeur modulee du moment. */
static void drawModRing (juce::Graphics& g, juce::Rectangle<float> sliderBox, bool rotary, float base, float amount,
                         bool bipolar, float current, juce::Colour c, bool preview)
{
    const float lo = juce::jlimit (0.0f, 1.0f, bipolar ? base - std::abs (amount) : juce::jmin (base, base + amount));
    const float hi = juce::jlimit (0.0f, 1.0f, bipolar ? base + std::abs (amount) : juce::jmax (base, base + amount));
    if (rotary)
    {
        const auto ctr = sliderBox.getCentre();
        const float r = juce::jmin (sliderBox.getWidth(), sliderBox.getHeight()) * 0.5f + 3.0f;
        const float a0 = juce::degreesToRadians (225.0f), a1 = juce::degreesToRadians (495.0f);
        juce::Path arc;
        arc.addCentredArc (ctr.x, ctr.y, r, r, 0.0f, a0 + lo * (a1 - a0), a0 + hi * (a1 - a0), true);
        g.setColour (c.withAlpha (preview ? 0.25f : 0.18f));
        g.strokePath (arc, juce::PathStrokeType (preview ? 7.0f : 5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (c.withAlpha (preview ? 1.0f : 0.9f));
        g.strokePath (arc, juce::PathStrokeType (preview ? 2.6f : 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (current >= 0.0f)
        {
            const float a = a0 + current * (a1 - a0);
            const juce::Point<float> p (ctr.x + r * std::sin (a), ctr.y - r * std::cos (a));
            g.setColour (juce::Colours::white);
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (p));
        }
    }
    else
    {
        const float y = sliderBox.getBottom() + 2.0f;
        const float x0 = sliderBox.getX() + lo * sliderBox.getWidth(), x1 = sliderBox.getX() + hi * sliderBox.getWidth();
        g.setColour (c.withAlpha (0.9f));
        g.fillRoundedRectangle (x0, y, juce::jmax (2.0f, x1 - x0), 3.0f, 1.5f);
        if (current >= 0.0f)
        {
            g.setColour (juce::Colours::white);
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ sliderBox.getX() + current * sliderBox.getWidth(), y + 1.5f }));
        }
    }
}

void RackView::paintModulation (juce::Graphics& g)
{
    std::vector<CCBKnob*> knobs;
    collectKnobs (*this, knobs);
    auto* hk = hoverKnob.getComponent();
    const juce::String previewID = draggingLfo >= 0 && hk != nullptr ? hk->getParameter()->getParameterID() : juce::String();
    const auto& list = ctx.controller.getAssignments();
    for (int i = 0; i < (int) list.size(); ++i)
    {
        const auto& a = list[(size_t) i];
        if (a.lfo == draggingLfo && a.paramID == previewID) continue;   // remplace par l'apercu
        for (auto* k : knobs)
            if (k->getParameter() != nullptr && k->getParameter()->getParameterID() == a.paramID)
            {
                const auto box = getLocalArea (&k->slider, k->slider.getLocalBounds()).toFloat();
                if (isKnobHidden (k, box)) continue;
                drawModRing (g, box, k->isRotary(), k->getParameter()->getValue(), a.amount, a.bipolar,
                             ctx.engine.getModulatedValue (i), lfoColour (a.lfo), false);
            }
    }
    // Apercu pendant le glisser d'une main de LFO : plage, point qui bouge deja, texte
    if (draggingLfo >= 0)
    {
        const auto c = lfoColour (draggingLfo);
        if (hk != nullptr)
        {
            const auto box = getLocalArea (&hk->slider, hk->slider.getLocalBounds()).toFloat();
            g.setColour (c.withAlpha (0.12f));
            g.fillEllipse (box.expanded (6.0f));
            drawModRing (g, box, hk->isRotary(), hk->getParameter()->getValue(), previewAmount, previewBipolar,
                         previewIndex >= 0 ? ctx.engine.getModulatedValue (previewIndex) : -1.0f, c, true);
            const juce::String txt = "LFO " + juce::String (draggingLfo + 1) + "  " + (previewAmount >= 0.0f ? "+" : "")
                                   + juce::String (juce::roundToInt (previewAmount * 100.0f)) + " %" + (previewBipolar ? "  BIPOLAIRE" : "");
            auto label = juce::Rectangle<float> (box.getCentreX() - 75.0f, box.getY() - 30.0f, 150.0f, 20.0f);
            g.setColour (colours::background.withAlpha (0.92f));
            g.fillRoundedRectangle (label, 4.0f);
            g.setColour (c);
            g.drawRoundedRectangle (label, 4.0f, 1.0f);
            g.setFont (CCBLookAndFeel::monoFont (12.0f));
            g.drawText (txt, label, juce::Justification::centred);
        }
        // La main suit la souris
        g.setColour (c.withAlpha (0.9f));
        g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre (lfoDragPos.toFloat()));
        g.setColour (c.withAlpha (0.25f));
        g.fillEllipse (juce::Rectangle<float> (26.0f, 26.0f).withCentre (lfoDragPos.toFloat()));
    }
}

void RackView::paintOverChildren (juce::Graphics& g)
{
    paintModulation (g);
    if (insertMarkerX < 0) return;
    const auto a = rackAccent (draggingSlot);
    juce::Path line;
    line.startNewSubPath ((float) insertMarkerX, (float) consoleTop + 4.0f);
    line.lineTo ((float) insertMarkerX, (float) (consoleTop + consoleH) - 4.0f);
    CCBLookAndFeel::strokeGlow (g, line, a, 2.0f, 1.0f);
}

//==============================================================================
// Glisser-deposer
int RackView::insertionIndexFor (int x, RackSlot dragged) const
{
    int idx = 0;
    for (auto s : ctx.controller.getOrder())
    {
        if (s == dragged) continue;
        if (auto* c = itemFor (s))
            if (c->getBounds().getCentreX() < x) ++idx;
    }
    return idx;
}

void RackView::startDrag (RackSlot s, const juce::MouseEvent& e)
{
    if (isModule (s) && ctx.controller.isLocked (s))
    {
        draggingSlot = RackSlot::count;
        return;
    }
    draggingSlot = s;
    dragPreviewIndex = -1;
    if (auto* c = itemFor (s))
        dragOffsetX = e.getEventRelativeTo (c).getMouseDownX();
    if (popup != nullptr) { popup = nullptr; for (auto& ch : chips) ch->open = false; }
}

void RackView::moveDrag (RackSlot s, const juce::MouseEvent& e)
{
    if (s != draggingSlot) return;
    auto* c = itemFor (s);
    if (c == nullptr) return;
    const int x = e.getEventRelativeTo (&console).x;
    c->setTopLeftPosition (juce::jlimit (-20, console.getWidth() - c->getWidth() + 20, x - dragOffsetX), 0);

    // Apercu en direct : on choisit la place dont la position est la plus proche de la
    // tranche tenue, et les autres se rangent tout de suite comme ils le seraient
    const float centre = (float) c->getBounds().getCentreX();
    int best = dragPreviewIndex >= 0 ? dragPreviewIndex : 0;
    float bestD = 1.0e9f;
    for (int idx = 0; idx < numRackSlots; ++idx)
    {
        const auto preview = ctx.controller.previewMove (s, idx);
        const float cx = (float) positionOf (preview, s) + (float) c->getWidth() * 0.5f;
        const float d = std::abs (cx - centre);
        if (d < bestD - 0.5f) { bestD = d; best = idx; }
    }
    if (best != dragPreviewIndex)
    {
        dragPreviewIndex = best;
        layoutOrder (ctx.controller.previewMove (s, best), s, true);
    }
    c->toFront (false);
}

void RackView::endDrag (RackSlot s, const juce::MouseEvent&)
{
    if (s != draggingSlot) { layoutConsole (true); return; }
    const int idx = dragPreviewIndex;
    draggingSlot = RackSlot::count;
    dragPreviewIndex = -1;
    insertMarkerX = -1;
    if (idx >= 0)
        ctx.controller.moveSlot (s, idx);
    layoutConsole (true);
    // la tranche lachee se pose a sa place, en douceur
    if (auto* c = itemFor (s))
    {
        const int targetX = positionOf (ctx.controller.getOrder(), s);
        juce::Desktop::getInstance().getAnimator().animateComponent (c, { targetX, 0, c->getWidth(), consoleH }, 1.0f, 140, false, 0.4, 1.0);
    }
    repaint();
}

//==============================================================================
// Utilitaires deplies
void RackView::toggleUtility (RackSlot s)
{
    const bool same = popup != nullptr && popup->getSlot() == s;
    popup = nullptr;
    for (auto& ch : chips) { ch->open = false; ch->repaint(); }
    if (same) return;
    if (s == RackSlot::multiband) popup = std::make_unique<RackMultibandPanel> (ctx);
    else                          popup = std::make_unique<RackEqPanel> (s, ctx);
    // Le bouton qui appelle est dans le panneau : on le detruit apres le clic.
    // (SafePointer cree ici, hors des lambdas : MSVC refuse "this" dans une capture imbriquee.)
    const juce::Component::SafePointer<RackView> self (this);
    popup->onClose = [self, s]
    {
        juce::MessageManager::callAsync ([sp = self, s]
        {
            if (sp != nullptr && sp->popup != nullptr && sp->popup->getSlot() == s) sp->toggleUtility (s);
        });
    };
    addAndMakeVisible (*popup);
    for (auto& ch : chips) if (ch->getSlot() == s) { ch->open = true; ch->repaint(); }
    positionPopup();
}

void RackView::positionPopup()
{
    if (popup == nullptr) return;
    auto* chip = itemFor (popup->getSlot());
    const int cx = chip != nullptr ? console.getX() + chip->getBounds().getCentreX() : W / 2;
    const int x = juce::jlimit (margin, W - margin - popup->getWidth(), cx - popup->getWidth() / 2);
    popup->setTopLeftPosition (x, consoleTop + 60);
}

//==============================================================================
// Vue detaillee
std::unique_ptr<CCBModuleLayout> RackView::createPanel (RackSlot s)
{
    const auto& info = rackSlotInfo (s);
    juce::String outputID;
    switch (s)
    {
        case RackSlot::filter:     outputID = FilterProcessor::IDs::output; break;
        case RackSlot::distortion: outputID = DistortionProcessor::IDs::output; break;
        case RackSlot::tape:       outputID = TapeProcessor::IDs::output; break;
        case RackSlot::comp:       outputID = CompProcessor::IDs::output; break;
        case RackSlot::crush:      outputID = CrushProcessor::IDs::output; break;
        case RackSlot::noise:      outputID = NoiseProcessor::IDs::output; break;
        case RackSlot::delay:      outputID = DelayProcessor::IDs::output; break;
        case RackSlot::reverb:     outputID = ReverbProcessor::IDs::output; break;
        default: return nullptr;
    }
    CCBModuleLayout::Context pc { ctx.state, outputID, info.onID, RackEngine::IDs::moduleRndAmount,
                                  ctx.drawers != nullptr ? &(*ctx.drawers)[(size_t) s] : nullptr,
                                  ctx.hostRate, ctx.latency, {} };
    // Intensite reelle du module (Amount du module x Amount general) : l'ecran montre le son
    pc.intensity = [st = &ctx.state, s]
    {
        auto get = [st] (const char* id) { auto* v = st->getRawParameterValue (id); return v != nullptr ? v->load() * 0.01f : 1.0f; };
        const float g = get (RackEngine::IDs::amount);
        const char* m = RackEngine::moduleAmountID (s);
        return juce::jlimit (0.0f, 1.0f, g * (m != nullptr ? get (m) : 1.0f));
    };
    // Filter et Tape : leur Amount de rack remplace leur Mix, le meme que dans la console
    if (auto* m = RackEngine::moduleAmountID (s))
    {
        pc.mixID = m;
        pc.mixName = "Amount";
        pc.mixTooltip = fr ("Intensité du module : 0 = neutre, 100 % = les réglages tels quels. "
                            "Pas de mélange sec / traité, donc pas de phasing.");
    }
    auto& en = ctx.engine;
    auto tempo = [&en] { return en.hasHostTempo(); };
    switch (s)
    {
        case RackSlot::filter:     return std::make_unique<FilterPanel> (pc, en.filter, RackEngine::IDs::filterAnalyzer, ctx.version);
        case RackSlot::distortion: return std::make_unique<DistortionPanel> (pc, en.distortion, en.distortionTap, ctx.version);
        case RackSlot::tape:       return std::make_unique<TapePanel> (pc, en.tape, en.tapeTap, ctx.version);
        case RackSlot::comp:       return std::make_unique<CompPanel> (pc, en.comp, RackEngine::IDs::compMeterSource, ctx.version);
        case RackSlot::crush:      return std::make_unique<CrushPanel> (pc, en.crush, ctx.version);
        case RackSlot::noise:      return std::make_unique<NoisePanel> (pc, en.noise, ctx.version);
        case RackSlot::delay:      return std::make_unique<DelayPanel> (pc, en.delay, tempo, ctx.version);
        case RackSlot::reverb:     return std::make_unique<ReverbPanel> (pc, en.reverb, tempo, ctx.version);
        default: break;
    }
    return nullptr;
}

void RackView::openDetail (RackSlot s)
{
    if (! isModule (s)) return;
    popup = nullptr;
    for (auto& ch : chips) ch->open = false;
    detailBypass = nullptr;
    detailPanel = nullptr;
    detailSlot = s;
    detailPanel = createPanel (s);
    if (detailPanel == nullptr) { showOverview(); return; }
    detailHolder.addAndMakeVisible (*detailPanel);
    detailPanel->setBounds (0, 0, CCBModuleLayout::baseWidth, CCBModuleLayout::baseHeight);
    // BYPASS du module : toujours au meme endroit, en haut a droite hors du panneau,
    // de la couleur du module
    detailBypass = std::make_unique<RackBypassButton> (ctx.state, rackSlotInfo (s).onID, rackAccent (s));
    detailBypass->setTooltip (fr ("Contourne ce module, sans clic (même interrupteur que ON / OFF dans la console)."));
    addAndMakeVisible (*detailBypass);
    console.setVisible (false);
    nav.setVisible (true);
    detailHolder.setVisible (true);
    resized();
    detailPanel->tick();
    nav.repaint();
}

void RackView::showOverview()
{
    detailBypass = nullptr;
    detailPanel = nullptr;
    detailSlot = RackSlot::count;
    nav.setVisible (false);
    detailHolder.setVisible (false);
    console.setVisible (true);
    layoutConsole (false);
}

std::vector<std::pair<RackSlot, juce::Rectangle<int>>> RackView::DetailNav::buttons() const
{
    std::vector<std::pair<RackSlot, juce::Rectangle<int>>> list;
    auto r = getLocalBounds().withTrimmedLeft (backButton().getWidth() + 12);
    const int w = r.getWidth() / numRackModules;
    for (auto s : view.ctx.controller.getOrder())
        if (isModule (s))
            list.push_back ({ s, r.removeFromLeft (w).reduced (3, 4) });
    return list;
}

void RackView::DetailNav::paint (juce::Graphics& g)
{
    const auto mouse = getMouseXYRelative();
    auto back = backButton().toFloat().reduced (2.0f, 4.0f);
    g.setColour (back.contains (mouse.toFloat()) ? col::text.withAlpha (0.15f) : col::panel);
    g.fillRoundedRectangle (back, 4.0f);
    g.setColour (col::text);
    g.setFont (CCBLookAndFeel::titleFont (14.0f));
    g.drawText (fr ("◀  OVERVIEW"), back, juce::Justification::centred);

    for (const auto& [s, r] : buttons())
    {
        const bool current = s == view.detailSlot;
        const auto a = rackAccent (s);
        const bool on = view.ctx.controller.isSlotOn (s);
        auto rf = r.toFloat();
        g.setColour (current ? a.withAlpha (0.22f) : (rf.contains (mouse.toFloat()) ? col::text.withAlpha (0.08f) : col::panel.withAlpha (0.7f)));
        g.fillRoundedRectangle (rf, 4.0f);
        g.setColour (current ? a : col::panelEdge);
        g.drawRoundedRectangle (rf.reduced (0.5f), 4.0f, current ? 1.4f : 1.0f);
        g.setColour (on ? a : col::dim);
        g.setFont (CCBLookAndFeel::titleFont (12.5f));
        g.drawText (rackSlotInfo (s).name, rf, juce::Justification::centred);
    }
}

void RackView::DetailNav::mouseUp (const juce::MouseEvent& e)
{
    if (backButton().contains (e.getPosition())) { view.showOverview(); return; }
    for (const auto& [s, r] : buttons())
        if (r.contains (e.getPosition()))
        {
            view.openDetail (s);
            return;
        }
}

//==============================================================================
juce::String RackView::footerText() const
{
    // Vue detaillee : le panneau du module a deja son propre pied de page
    if (detailPanel != nullptr)
        return {};
    juce::String f = fr ("latence ") + juce::String (ctx.latency ? ctx.latency() : 0) + fr (" éch.");
    const double sr = ctx.hostRate ? ctx.hostRate() : 0.0;
    if (sr > 0.0)
        f << "  //  " << juce::String (sr / 1000.0, 1) << " kHz";
    f << fr ("  //  clic sur un nom = vue détaillée  //  glisser un nom = déplacer  //  cadenas = ignoré par le RND global");
    return f;
}

void RackView::step()
{
    handleUpdateNowIfNeeded();
    if (lfoPanel != nullptr) lfoPanel->tick();
    if (! ctx.controller.getAssignments().empty() || draggingLfo >= 0)
        repaint (console.getBounds().getUnion (detailHolder.getBounds()));
    for (auto& s : strips) s->tick();
    for (auto& c : chips) c->tick();
    xyColumn.tick();
    updateModRings();
    if (popup != nullptr) popup->tick();
    if (detailPanel != nullptr)
    {
        detailPanel->tick();
        detailPanel->advanceScreen (1.0f / 30.0f);
    }
    const auto f = footerText();
    if (f != footer) { footer = f; repaint (0, H - 28, W, 28); }
    repaint (1240, 12, 150, 44);
}

void RackView::timerCallback()
{
    if (lfoPanel != nullptr) lfoPanel->tick();
    if (! ctx.controller.getAssignments().empty() || draggingLfo >= 0)
        repaint (console.getBounds().getUnion (detailHolder.getBounds()));
    for (auto& s : strips) s->tick();
    for (auto& c : chips) c->tick();
    xyColumn.tick();
    updateModRings();
    if (popup != nullptr) popup->tick();
    if (detailPanel != nullptr) detailPanel->tick();
    const auto f = footerText();
    if (f != footer) { footer = f; repaint (0, H - 28, W, 28); }
    repaint (1240, 12, 150, 44);
}

juce::StringArray RackView::findLayoutProblems() const
{
    juce::StringArray problems;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> items;
    for (auto* c : std::initializer_list<const juce::Component*> { &presets, &rnd, &rndAmount, &input, &output, &amount, &bypass, &zeroLatency })
        items.push_back ({ c->getName().isNotEmpty() ? c->getName() : juce::String ("en-tete"), c->getBounds() });
    items.push_back ({ "titre", { 20, 12, 198, 40 } });
    items.push_back ({ "niveaux", { 1252, 18, 128, 32 } });
    items.push_back ({ "console", console.getBounds() });
    items.push_back ({ "colonne de droite", xyColumn.getBounds() });
    items.push_back ({ "pied de page", { 20, H - 24, W - 240, 20 } });
    for (size_t i = 0; i < items.size(); ++i)
    {
        if (! getLocalBounds().contains (items[i].second))
            problems.add (items[i].first + " depasse de la fenetre");
        for (size_t j = i + 1; j < items.size(); ++j)
            if (items[i].second.intersects (items[j].second))
                problems.add (items[i].first + " chevauche " + items[j].first);
    }
    // Console : elements cote a cote, sans chevauchement, dans la largeur
    std::vector<const juce::Component*> cs;
    for (auto& s : strips) cs.push_back (s.get());
    for (auto& c : chips) cs.push_back (c.get());
    for (size_t i = 0; i < cs.size(); ++i)
    {
        if (! console.getLocalBounds().contains (cs[i]->getBounds()))
            problems.add ("element de console hors cadre : " + juce::String ((int) i));
        for (size_t j = i + 1; j < cs.size(); ++j)
            if (cs[i]->getBounds().intersects (cs[j]->getBounds()))
                problems.add ("elements de console " + juce::String ((int) i) + " et " + juce::String ((int) j) + " se chevauchent");
    }
    // Contenu des tranches : rien ne deborde
    for (auto& s : strips)
        for (auto* child : s->getChildren())
            if (child->isVisible() && ! s->getLocalBounds().contains (child->getBounds()))
                problems.add (juce::String (rackSlotInfo (s->getSlot()).name) + " : un element deborde de la tranche");
    return problems;
}

} // namespace ccb
