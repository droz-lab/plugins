#include "CCBModuleLayout.h"
#include "CCBSections.h"

namespace ccb
{

namespace
{
    constexpr int W = CCBModuleLayout::baseWidth, H = CCBModuleLayout::baseHeight;

    // Gabarit (coordonnees de base) : le meme pour toute la suite CCB.
    constexpr int margin = 16;
    constexpr int screenTop = 54;
    constexpr int knobTop = 446, knobHeight = 128;
    constexpr int readoutHeight = 44;                  // bande des valeurs neon (si presente)
    constexpr int drawerButtonW = 48, headerY = 12, headerH = 34;

    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
}

CCBModuleLayout::CCBModuleLayout (const Info& i, const Context& c, const juce::String& amountTooltip,
                                  const juce::String& rndTooltip)
    : drawer (c.state, i.accent, c.outputID, c.bypassID, c.rndAmountID, amountTooltip, rndTooltip),
      info (i), context (c), drawerButton (i.accent)
{
    setSize (W, H);
    addAndMakeVisible (knobRow);
    addAndMakeVisible (drawerButton);
    addAndMakeVisible (screenRnd);

    addAndMakeVisible (drawerHolder);
    drawerHolder.setInterceptsMouseClicks (false, true);
    drawerHolder.addChildComponent (drawer);

    drawerButton.setTooltip (fr ("Plus de réglages (tiroir) : Output, Bypass, RND et Amount, et les réglages secondaires."));
    drawerButton.onClick = [this]
    {
        drawerGoal = drawerButton.getToggleState();
        if (context.drawerOpen != nullptr) *context.drawerOpen = drawerGoal;
        screenRnd.setVisible (! drawerGoal);
        if (drawerGoal) drawer.setVisible (true);
    };

    screenRnd.setColour (juce::TextButton::buttonOnColourId, colours::magenta);
    screenRnd.setTooltip (rndTooltip + fr (" (Amount dans le tiroir)"));
    screenRnd.onClick = [this] { randomize(); };
    drawer.rnd.onClick = [this] { randomize(); };

    drawerGoal = context.drawerOpen != nullptr && context.drawerOpen->load();
    drawerPos = drawerGoal ? 1.0f : 0.0f;
    drawerButton.setToggleState (drawerGoal, juce::dontSendNotification);
    screenRnd.setVisible (! drawerGoal);
}

CCBModuleLayout::~CCBModuleLayout() = default;

void CCBModuleLayout::setScreen (juce::Component& s)
{
    screen = &s;
    addAndMakeVisible (s);
    drawerHolder.toFront (false);
    screenRnd.toFront (false);
}

void CCBModuleLayout::setModeIcons (juce::Component& icons, int width)
{
    modeIcons = &icons;
    modeIconsWidth = width;
    addAndMakeVisible (icons);
}

void CCBModuleLayout::setControlArea (juce::Component& area, int height)
{
    controlArea = &area;
    controlHeight = juce::jlimit (knobHeight, H - screenTop - 120, height);
    knobRow.setVisible (false);
    addAndMakeVisible (area);
    drawerHolder.toFront (false);
    screenRnd.toFront (false);
}

void CCBModuleLayout::setDrawerEnabled (bool enabled)
{
    drawerEnabled = enabled;
    drawerButton.setVisible (enabled);
    drawerHolder.setVisible (enabled);
    screenRnd.setVisible (enabled && ! drawerGoal);
    if (! enabled)
    {
        drawerGoal = false;
        drawerPos = 0.0f;
        if (context.drawerOpen != nullptr) *context.drawerOpen = false;
        drawerButton.setToggleState (false, juce::dontSendNotification);
    }
    resized();
}

void CCBModuleLayout::addHeaderItem (juce::Component& item, int width)
{
    headerItems.push_back ({ &item, width });
    addAndMakeVisible (item);
}

void CCBModuleLayout::addReadout (CCBValueReadout& r, int width)
{
    readouts.push_back ({ &r, width });
    r.fontHeight = r.caption.isNotEmpty() ? 28.0f : 34.0f;
    addAndMakeVisible (r);
}

void CCBModuleLayout::finishLayout()
{
    drawerHolder.toFront (false);
    screenRnd.toFront (false);
    resized();
    knobRow.resized();      // les cases ont ete ajoutees apres la premiere mise en page
    drawer.resized();
}

//==============================================================================
int CCBModuleLayout::controlTop() const
{
    return controlArea != nullptr ? knobTop + knobHeight - controlHeight : knobTop;
}

juce::Rectangle<int> CCBModuleLayout::screenArea() const
{
    const int bottom = controlTop() - 8 - (readouts.empty() ? 0 : readoutHeight + 4);
    return { margin, screenTop, W - 2 * margin, bottom - screenTop };
}

juce::Rectangle<int> CCBModuleLayout::drawerArea() const
{
    // Le tiroir couvre l'ecran et la bande des valeurs : toute la hauteur disponible
    return { margin, screenTop, W - 2 * margin, controlTop() - 8 - screenTop };
}

juce::Rectangle<float> CCBModuleLayout::titleNameArea() const
{
    const auto font = CCBLookAndFeel::titleFont (30.0f);
    const float w = (float) juce::GlyphArrangement::getStringWidthInt (font, "// " + info.name) + 4.0f;
    return { 88.0f, 8.0f, w, 40.0f };
}

void CCBModuleLayout::computeHeaderTexts()
{
    const auto name = titleNameArea();
    const auto mono = CCBLookAndFeel::monoFont (14.0f);
    const float subW = (float) juce::GlyphArrangement::getStringWidthInt (mono, info.subtitle) + 4.0f;
    const float verW = (float) juce::GlyphArrangement::getStringWidthInt (mono, "v" + info.version) + 4.0f;
    subtitleArea = { name.getRight() + 12.0f, 16.0f, subW, 28.0f };
    versionArea  = { subtitleArea.getRight() + 16.0f, 16.0f, verW, 28.0f };

    // Ce qui est occupe a droite (icones, elements, bouton du tiroir)
    float rightStart = (float) (drawerEnabled ? W - margin - drawerButtonW : W - margin);
    if (modeIcons != nullptr)       rightStart = (float) modeIcons->getX();
    for (const auto& [c, w] : headerItems)
        rightStart = juce::jmin (rightStart, (float) c->getX());

    showVersion  = versionArea.getRight() + 12.0f <= rightStart;
    showSubtitle = subtitleArea.getRight() + 12.0f <= rightStart;
}

void CCBModuleLayout::resized()
{
    // En-tete : bouton du tiroir a droite, puis icones, puis elements supplementaires
    int x = W - margin - drawerButtonW;
    drawerButton.setBounds (x, headerY, drawerButtonW, headerH);
    x -= 16;
    if (! drawerEnabled)
        x = W - margin;
    if (modeIcons != nullptr)
    {
        x -= modeIconsWidth;
        modeIcons->setBounds (x, headerY, modeIconsWidth, headerH);
        x -= 10;
    }
    for (const auto& [c, w] : headerItems)
    {
        x -= w;
        c->setBounds (x, headerY, w, headerH);
        x -= 10;
    }
    computeHeaderTexts();

    const auto sa = screenArea();
    if (screen != nullptr)
        screen->setBounds (sa);
    screenRnd.setBounds (sa.getRight() - 66, sa.getY() + 10, 56, 24);

    // Valeurs neon : centrees sur la largeur, sous l'ecran
    if (! readouts.empty())
    {
        int total = 0;
        for (const auto& [r, w] : readouts) total += w;
        const int gap = 24;
        total += gap * ((int) readouts.size() - 1);
        int rx = (W - total) / 2;
        for (const auto& [r, w] : readouts)
        {
            r->setBounds (rx, sa.getBottom() + 4, w, readoutHeight);
            rx += w + gap;
        }
    }

    knobRow.setBounds (margin, knobTop, W - 2 * margin, knobHeight);
    if (controlArea != nullptr)
        controlArea->setBounds (margin, controlTop(), W - 2 * margin, controlHeight);

    drawerHolder.setBounds (drawerArea());
    layoutDrawer();
}

void CCBModuleLayout::layoutDrawer()
{
    const int dw = drawer.preferredWidth;
    const int x = drawerHolder.getWidth() - juce::roundToInt ((float) dw * drawerPos);
    drawer.setBounds (x, 0, dw, drawerHolder.getHeight());
    drawer.setVisible (drawerPos > 0.001f);
}

//==============================================================================
void CCBModuleLayout::paintTitle (juce::Graphics& g, juce::Rectangle<float> ccbArea, juce::Rectangle<float> nameArea)
{
    g.setFont (CCBLookAndFeel::titleFont (30.0f));
    g.setColour (info.accent);
    g.drawText ("CCB", ccbArea, juce::Justification::centredLeft);
    g.setColour (colours::text);
    g.drawText ("// " + info.name, nameArea, juce::Justification::centredLeft);
}

void CCBModuleLayout::paint (juce::Graphics& g)
{
    using L = CCBLookAndFeel;
    L::drawBackground (g, getLocalBounds().toFloat());

    paintTitle (g, { 20.0f, 8.0f, 80.0f, 40.0f }, titleNameArea());
    g.setColour (colours::dim);
    g.setFont (L::monoFont (14.0f));
    if (showSubtitle) g.drawText (info.subtitle, subtitleArea, juce::Justification::centredLeft);
    if (showVersion)  g.drawText ("v" + info.version, versionArea, juce::Justification::centredLeft);

    g.setColour (colours::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (footer, juce::Rectangle<float> (20.0f, (float) H - 22.0f, (float) W - 40.0f, 20.0f),
                juce::Justification::centredLeft);
}

void CCBModuleLayout::addRndLink (juce::Component& rndButton, juce::Component& amountSlider)
{
    rndLinks.push_back ({ &rndButton, &amountSlider });
}

void CCBModuleLayout::drawRndLink (juce::Graphics& g, juce::Rectangle<int> rndBox, juce::Rectangle<int> amountBox, juce::Colour c)
{
    CCBDrawer::drawRndLink (g, rndBox, amountBox, c);
}

void CCBModuleLayout::paintOverChildren (juce::Graphics& g)
{
    for (const auto& [r, a] : rndLinks)
        if (r != nullptr && a != nullptr && r->isVisible() && a->isVisible())
            drawRndLink (g, getLocalArea (r->getParentComponent(), r->getBounds()),
                         getLocalArea (a->getParentComponent(), a->getBounds()), colours::magenta);
}

//==============================================================================
juce::String CCBModuleLayout::footerHints() const
{
    return fr ("double-clic = défaut  //  Maj + glisser = réglage fin  //  clic sur une valeur = la taper");
}

void CCBModuleLayout::tick()
{
    // Tiroir anime (meme vitesse que celui de CCB Delay)
    if (context.drawerOpen != nullptr && context.drawerOpen->load() != drawerGoal)
    {
        drawerGoal = drawerEnabled && context.drawerOpen->load();
        drawerButton.setToggleState (drawerGoal, juce::dontSendNotification);
        screenRnd.setVisible (drawerEnabled && ! drawerGoal);
    }
    const float goal = drawerGoal ? 1.0f : 0.0f;
    if (std::abs (drawerPos - goal) > 0.001f)
    {
        drawerPos += (goal - drawerPos) * 0.44f;
        if (std::abs (drawerPos - goal) < 0.01f) drawerPos = goal;
        layoutDrawer();
    }

    // Pied de page
    juce::String f = fr ("latence ") + juce::String (context.latency ? context.latency() : 0) + fr (" éch.");
    const double sr = context.hostRate ? context.hostRate() : 0.0;
    if (sr > 0.0)
        f << "  //  " << juce::String (sr / 1000.0, 1) << " kHz";
    const auto hints = footerHints();
    if (hints.isNotEmpty())
        f << "  //  " << hints;
    if (f != footer)
    {
        footer = f;
        repaint (0, H - 26, W, 26);
    }
}

void CCBModuleLayout::randomize()
{
    auto* p = context.state.getRawParameterValue (context.rndAmountID);
    const float a = p != nullptr ? p->load() * 0.01f : 0.5f;
    randomizer.randomize (context.state, a, rng);
}

void CCBModuleLayout::setDrawerOpenImmediately (bool open)
{
    open = open && drawerEnabled;
    drawerGoal = open;
    if (context.drawerOpen != nullptr) *context.drawerOpen = open;
    drawerButton.setToggleState (open, juce::dontSendNotification);
    screenRnd.setVisible (drawerEnabled && ! open);
    drawerPos = open ? 1.0f : 0.0f;
    layoutDrawer();
}

void CCBModuleLayout::advanceScreen (float seconds)
{
    if (auto* s = dynamic_cast<CCBScreen*> (screen))
        s->advance (seconds);
}

juce::StringArray CCBModuleLayout::findLayoutProblems() const
{
    juce::StringArray problems;
    struct Item { juce::String name; juce::Rectangle<int> r; };
    std::vector<Item> items;

    auto add = [&items] (const juce::String& n, juce::Rectangle<int> r) { if (! r.isEmpty()) items.push_back ({ n, r }); };
    add ("titre", titleNameArea().getSmallestIntegerContainer().withLeft (20));
    if (showSubtitle) add ("sous-titre", subtitleArea.getSmallestIntegerContainer());
    if (showVersion)  add ("version", versionArea.getSmallestIntegerContainer());
    if (drawerEnabled) add ("bouton tiroir", drawerButton.getBounds());
    if (modeIcons != nullptr) add ("icones de mode", modeIcons->getBounds());
    for (const auto& [c, w] : headerItems) add ("element d'en-tete " + c->getName(), c->getBounds());
    if (screen != nullptr) add ("ecran", screen->getBounds());
    for (const auto& [r, w] : readouts) add ("valeur " + r->getText(), r->getBounds());
    if (controlArea != nullptr) add ("zone de reglages", controlArea->getBounds());
    else                        add ("rangee de potards", knobRow.getBounds());
    add ("pied de page", { 20, H - 22, W - 40, 20 });

    for (size_t i = 0; i < items.size(); ++i)
    {
        if (! getLocalBounds().contains (items[i].r))
            problems.add (items[i].name + " depasse de la fenetre");
        for (size_t j = i + 1; j < items.size(); ++j)
            if (items[i].r.intersects (items[j].r))
                problems.add (items[i].name + " chevauche " + items[j].name);
    }

    if (auto* sections = dynamic_cast<const CCBSections*> (controlArea))
        problems.addArray (sections->findProblems());

    // Cases de la rangee de potards
    for (int i = 0; i < knobRow.getNumCells(); ++i)
        for (int j = i + 1; j < knobRow.getNumCells(); ++j)
            if (knobRow.getCellBounds (i).intersects (knobRow.getCellBounds (j)))
                problems.add ("potards " + juce::String (i) + " et " + juce::String (j) + " se chevauchent");

    // Le tiroir doit tout contenir
    if (drawerEnabled && drawer.requiredHeight() > drawerArea().getHeight())
        problems.add ("tiroir trop haut : " + juce::String (drawer.requiredHeight()) + " px pour "
                      + juce::String (drawerArea().getHeight()));
    if (drawerEnabled && drawer.preferredWidth > drawerArea().getWidth())
        problems.add ("tiroir trop large");
    return problems;
}

//==============================================================================
CCBModuleEditor::CCBModuleEditor (juce::AudioProcessor& p, std::unique_ptr<CCBModuleLayout> pan,
                                  std::atomic<int>& w, std::atomic<int>& h)
    : AudioProcessorEditor (p), panel (std::move (pan)), uiWidth (w), uiHeight (h)
{
    constexpr float BW = (float) CCBModuleLayout::baseWidth, BH = (float) CCBModuleLayout::baseHeight;
    // Lire la taille memorisee AVANT de poser les limites (qui redimensionnent)
    const int savedW = uiWidth.load(), savedH = uiHeight.load();

    setLookAndFeel (&lnf);
    panel->setLookAndFeel (&lnf);
    addAndMakeVisible (*panel);
    panel->setBounds (0, 0, (int) BW, (int) BH);

    setResizable (true, true);
    setResizeLimits ((int) (BW * 0.6f), (int) (BH * 0.6f), (int) (BW * 2.5f), (int) (BH * 2.5f));
    getConstrainer()->setFixedAspectRatio (BW / BH);
    ready = true;
    setSize (savedW, savedH);

    panel->tick();
    startTimerHz (30);
}

CCBModuleEditor::~CCBModuleEditor()
{
    stopTimer();
    panel->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void CCBModuleEditor::resized()
{
    const float scale = (float) getWidth() / (float) CCBModuleLayout::baseWidth;
    panel->setTransform (juce::AffineTransform::scale (scale));
    if (! ready)
        return;
    uiWidth  = getWidth();
    uiHeight = getHeight();
}

void CCBModuleEditor::timerCallback()
{
    panel->tick();
}

void CCBModuleEditor::step (float seconds)
{
    panel->tick();
    panel->advanceScreen (seconds);
}

} // namespace ccb
