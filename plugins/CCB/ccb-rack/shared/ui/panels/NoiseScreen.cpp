#include "NoiseScreen.h"

namespace ccb
{

namespace
{
    using Noise = NoiseProcessor;
    using IDs = Noise::IDs;
    namespace col = colours;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    juce::StringArray typeNames (juce::AudioProcessorValueTreeState& st, int slot)
    {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (Noise::slotIDs (slot).type)))
            return c->choices;
        return {};
    }
}

//==============================================================================
/** Petit interrupteur marche / arret d'un slot (en haut a droite de la carte). */
struct SlotSwitch : public juce::Component, public juce::SettableTooltipClient
{
    SlotSwitch (juce::AudioProcessorValueTreeState& st, const char* paramID, juce::Colour a)
        : state (st), id (paramID), accent (a)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    bool isOn() const { return state.getRawParameterValue (id)->load() > 0.5f; }

    void paint (juce::Graphics& g) override
    {
        const bool on = isOn();
        auto r = getLocalBounds().toFloat();
        auto pill = r.removeFromRight (36.0f).withSizeKeepingCentre (36.0f, 18.0f);
        g.setFont (CCBLookAndFeel::monoFont (11.0f));
        g.setColour (on ? accent : col::dim);
        g.drawText (on ? "ON" : "OFF", r.withTrimmedRight (6.0f), juce::Justification::centredRight);

        const float rad = pill.getHeight() * 0.5f;
        g.setColour (on ? accent.withAlpha (hovered ? 0.4f : 0.28f) : juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (pill, rad);
        g.setColour (on ? accent : (hovered ? col::text.withAlpha (0.6f) : col::panelEdge.brighter (0.4f)));
        g.drawRoundedRectangle (pill.reduced (0.5f), rad, 1.2f);
        const auto knob = juce::Rectangle<float> (pill.getHeight() - 6.0f, pill.getHeight() - 6.0f)
                              .withCentre ({ on ? pill.getRight() - rad : pill.getX() + rad, pill.getCentreY() });
        g.setColour (on ? accent : col::dim);
        g.fillEllipse (knob);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! getLocalBounds().contains (e.getPosition())) return;
        auto* p = state.getParameter (id);
        p->beginChangeGesture();
        p->setValueNotifyingHost (isOn() ? 0.0f : 1.0f);
        p->endChangeGesture();
        if (auto* parent = getParentComponent()) parent->repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override {}

    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { hovered = false; repaint(); }

    juce::AudioProcessorValueTreeState& state;
    const char* id;
    juce::Colour accent;
    bool hovered = false;
};

/** Petit bouton "REGLAGES" (en bas a droite de la carte) : ouvre le panneau detaille. */
struct SettingsTab : public juce::Component, public juce::SettableTooltipClient
{
    explicit SettingsTab (juce::Colour a) : accent (a) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        const bool hot = open || hovered;
        g.setColour (accent.withAlpha (open ? 0.25f : (hovered ? 0.14f : 0.06f)));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (hot ? accent : accent.withAlpha (0.55f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        g.setFont (CCBLookAndFeel::monoFont (11.0f));
        g.setColour (hot ? col::text : col::text.withAlpha (0.75f));
        g.drawText (open ? fr ("RÉGLAGES ◂") : fr ("RÉGLAGES ▸"), r, juce::Justification::centred);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (getLocalBounds().contains (e.getPosition()) && onClick) onClick();
    }
    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { hovered = false; repaint(); }

    juce::Colour accent;
    bool open = false, hovered = false;
    std::function<void()> onClick;
};

//==============================================================================
/** Carte d'un slot. */
struct NoiseScreen::Card : public juce::Component, public juce::SettableTooltipClient
{
    Card (NoiseScreen& o, int s, juce::Colour a)
        : owner (o), slot (s), accent (a),
          icon ({ [this] { return (int) owner.state.getRawParameterValue (ids().type)->load(); },
                  [this] { return owner.noise.getSlotActivity (slot); },
                  [this] { return isOn() && owner.state.getRawParameterValue (IDs::bypass)->load() < 0.5f
                                  && ! owner.noise.isMutedByTransport(); } }, a),
          level (o.state, Noise::slotIDs (s).level, {}, a),
          power (o.state, Noise::slotIDs (s).on, a),
          settings (a)
    {
        icon.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (icon);
        power.setTooltip (fr ("Marche / arrêt du slot ") + (s == 0 ? "A" : "B") + ".");
        addAndMakeVisible (power);
        settings.setTooltip (fr ("Ouvre les réglages détaillés du slot : Texture, Age, HP, LP, Width, Env Follow."));
        settings.onClick = [this] { owner.showDetails (owner.openDetails == slot ? -1 : slot); };
        addAndMakeVisible (settings);
        level.fontHeight = 24.0f;
        level.setTooltip (fr ("Niveau du slot : cliquer pour le taper, glisser pour le régler."));
        addAndMakeVisible (level);
        names = typeNames (o.state, s);
        setTooltip (fr ("Slot ") + (s == 0 ? "A" : "B")
                    + fr (" : glisser verticalement = niveau, flèches / molette / clic sur l'icône = type. "
                          "Interrupteur en haut = marche / arrêt, bouton RÉGLAGES = réglages détaillés."));
        setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    }

    const Noise::SlotIDs& ids() const { return Noise::slotIDs (slot); }
    bool isOn() const { return owner.state.getRawParameterValue (ids().on)->load() > 0.5f; }
    juce::RangedAudioParameter* p (const char* id) const { return owner.state.getParameter (id); }

    juce::Rectangle<float> iconArea() const   { return getLocalBounds().toFloat().reduced (12.0f).withTrimmedTop (24.0f).removeFromLeft (84.0f).withHeight (84.0f); }
    juce::Rectangle<float> leftArrow() const  { return { 96.0f, 34.0f, 22.0f, 26.0f }; }
    juce::Rectangle<float> rightArrow() const { return { (float) getWidth() - 34.0f, 34.0f, 22.0f, 26.0f }; }

    void resized() override
    {
        icon.setBounds (iconArea().toNearestInt());
        power.setBounds (getWidth() - 12 - 70, 4, 70, 20);
        settings.setBounds (getWidth() - 12 - 100, getHeight() - 8 - 22, 100, 22);
        level.setBounds (getLocalBounds().withTrimmedLeft (96).withTrimmedTop (66).withHeight (40).reduced (6, 0));
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const bool on = isOn(), open = owner.openDetails == slot;
        g.setColour (col::panel.withAlpha (on ? 0.9f : 0.75f));
        g.fillRoundedRectangle (r, 6.0f);
        juce::Path frame;
        frame.addRoundedRectangle (r.reduced (0.5f), 6.0f);
        CCBLookAndFeel::strokeGlow (g, frame, on ? accent.withAlpha (open ? 1.0f : 0.7f) : col::panelEdge, open ? 1.6f : 1.0f,
                                    on ? (open || hovered ? 0.9f : 0.3f) : 0.0f);

        g.setFont (CCBLookAndFeel::titleFont (13.0f));
        g.setColour (on ? accent : col::dim);
        g.drawText (juce::String ("SLOT ") + (slot == 0 ? "A" : "B"), r.reduced (12.0f, 6.0f).removeFromTop (16.0f),
                    juce::Justification::centredLeft);

        // Type, entre deux fleches
        const int t = juce::jlimit (0, juce::jmax (0, names.size() - 1), (int) owner.state.getRawParameterValue (ids().type)->load());
        auto name = juce::Rectangle<float> (leftArrow().getRight(), 34.0f, rightArrow().getX() - leftArrow().getRight(), 26.0f);
        g.setFont (CCBLookAndFeel::titleFont (16.0f));
        g.setColour (on ? col::text : col::dim);
        g.drawText (names[t].toUpperCase(), name, juce::Justification::centred);
        for (auto a : { leftArrow(), rightArrow() })
        {
            juce::Path tri;
            const bool left = a.getX() < name.getX();
            tri.addTriangle (left ? a.getRight() - 6.0f : a.getX() + 6.0f, a.getY() + 6.0f,
                             left ? a.getRight() - 6.0f : a.getX() + 6.0f, a.getBottom() - 6.0f,
                             left ? a.getX() + 6.0f : a.getRight() - 6.0f, a.getCentreY());
            g.setColour (on ? accent.withAlpha (0.8f) : col::dim);
            g.fillPath (tri);
        }
    }

    void stepType (int delta)
    {
        auto* tp = p (ids().type);
        const int n = juce::jmax (1, names.size());
        const int cur = (int) owner.state.getRawParameterValue (ids().type)->load();
        const int next = ((cur + delta) % n + n) % n;
        tp->beginChangeGesture();
        tp->setValueNotifyingHost (tp->convertTo0to1 ((float) next));
        tp->endChangeGesture();
        repaint();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragged = false;
        if (e.mods.isPopupMenu()) return;
        accum = p (ids().level)->getValue();
        lastY = e.position.y;
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || e.getDistanceFromDragStart() < 3) return;
        auto* lp = p (ids().level);
        if (! dragged) { dragged = true; lp->beginChangeGesture(); }
        const float sens = e.mods.isShiftDown() ? 1250.0f : 250.0f;
        accum = juce::jlimit (0.0f, 1.0f, accum - (e.position.y - lastY) / sens);
        lastY = e.position.y;
        lp->setValueNotifyingHost (accum);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return;
        if (dragged) { p (ids().level)->endChangeGesture(); dragged = false; return; }
        if (e.getNumberOfClicks() > 1) return;
        if (leftArrow().contains (e.position))       stepType (-1);
        else if (rightArrow().contains (e.position)) stepType (+1);
        else if (iconArea().contains (e.position))   stepType (+1);
        else                                         owner.showDetails (owner.openDetails == slot ? -1 : slot);
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (iconArea().contains (e.position) || leftArrow().contains (e.position) || rightArrow().contains (e.position)) return;
        auto* lp = p (ids().level);
        lp->beginChangeGesture();
        lp->setValueNotifyingHost (lp->getDefaultValue());
        lp->endChangeGesture();
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        if (w.deltaY > 0.0f) stepType (-1); else if (w.deltaY < 0.0f) stepType (+1);
    }

    void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { hovered = false; repaint(); }

    NoiseScreen& owner;
    int slot;
    juce::Colour accent;
    CCBNoiseIcon icon;
    CCBValueReadout level;
    SlotSwitch power;
    SettingsTab settings;
    juce::StringArray names;
    float accum = 0.0f, lastY = 0.0f;
    bool dragged = false, hovered = false;
};

//==============================================================================
/** Petit panneau flottant des reglages detailles d'un slot. */
struct NoiseScreen::Details : public juce::Component
{
    Details (NoiseScreen& o, int s, juce::Colour a)
        : owner (o), slot (s), accent (a),
          texture (o.state, Noise::slotIDs (s).texture, "Texture",
                   fr ("Caractère propre au type : densité des crackles (Vinyl), brillance (Hiss), "
                       "buzz (Hum), bande (Radio), finesse (Digital), brillance (White/Pink/Brown)."), a),
          age   (o.state, Noise::slotIDs (s).age,   "Age",   fr ("Usure / saleté : disque plus abîmé, bande plus fatiguée, secteur plus sale, "
                                                                 "radio plus instable, glitches plus fréquents."), a),
          hp    (o.state, Noise::slotIDs (s).hp,    "HP",    fr ("Passe-haut du bruit (20 Hz à 2 kHz) : retire le grave."), a),
          lp    (o.state, Noise::slotIDs (s).lp,    "LP",    fr ("Passe-bas du bruit (1 à 20 kHz) : adoucit les aigus."), a),
          width (o.state, Noise::slotIDs (s).width, "Width", fr ("Largeur stéréo : 0 % = mono, 100 % = gauche et droite indépendants."), a),
          envFollow (o.state, Noise::slotIDs (s).envFollow, "ENV FOLLOW",
                     fr ("Le slot suit l'enveloppe (niveau et Env > Tone). Coupé : le slot reste constant."), a)
    {
        for (auto* c : std::initializer_list<juce::Component*> { &texture, &age, &hp, &lp, &width, &envFollow, &close })
            addAndMakeVisible (c);
        close.setTooltip (fr ("Fermer"));
        close.onClick = [this] { owner.showDetails (-1); };
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r.translated (3.0f, 4.0f), 6.0f);
        g.setColour (col::background.withAlpha (0.97f));
        g.fillRoundedRectangle (r, 6.0f);
        CCBLookAndFeel::drawPanel (g, r, fr ("Slot ") + (slot == 0 ? "A" : "B") + fr (" : réglages"), accent);
    }

    void resized() override
    {
        close.setBounds (getWidth() - 36, 6, 26, 20);
        auto a = getLocalBounds().withTrimmedTop (36).reduced (10, 4);
        auto r1 = a.removeFromTop (92);
        const int w = r1.getWidth() / 3;
        texture.setBounds (r1.removeFromLeft (w).reduced (4, 0));
        age.setBounds (r1.removeFromLeft (w).reduced (4, 0));
        width.setBounds (r1.reduced (4, 0));
        a.removeFromTop (6);
        auto r2 = a.removeFromTop (92);
        hp.setBounds (r2.removeFromLeft (w).reduced (4, 0));
        lp.setBounds (r2.removeFromLeft (w).reduced (4, 0));
        envFollow.setBounds (r2.withSizeKeepingCentre (r2.getWidth() - 4, 30));
    }

    void mouseDown (const juce::MouseEvent&) override {}   // ne laisse pas passer les clics

    NoiseScreen& owner;
    int slot;
    juce::Colour accent;
    CCBKnob texture, age, hp, lp, width;
    CCBToggle envFollow;
    juce::TextButton close { "X" };
};

//==============================================================================
NoiseScreen::NoiseScreen (juce::AudioProcessorValueTreeState& s, const NoiseProcessor& n, juce::Colour a)
    : CCBScreen (a, 30), state (s), noise (n),
      scope ({ [&n] { return n.getInputEnvelopeDb(); },
               [&n] { return n.getNoiseLevelDb(); },
               [&s] { return s.getRawParameterValue (IDs::bypass)->load() < 0.5f; },
               [&s, &n]
               {
                   if (s.getRawParameterValue (IDs::bypass)->load() > 0.5f) return juce::String ("BYPASS");
                   if (n.isMutedByTransport()) return fr ("TRANSPORT À L'ARRÊT : BRUIT COUPÉ");
                   if (s.getRawParameterValue (IDs::noiseOnly)->load() > 0.5f) return juce::String ("NOISE ONLY");
                   return juce::String();
               } },
             s, IDs::threshold, col::cyan, a)
{
    scope.setTooltip (fr ("Cyan : enveloppe du signal d'entrée. Vert : niveau du bruit résultant. "
                          "Ligne rose : seuil, à déplacer à la souris (double-clic = défaut)."));
    addAndMakeVisible (scope);
    for (int i = 0; i < 2; ++i)
    {
        cards[i] = std::make_unique<Card> (*this, i, a);
        addAndMakeVisible (*cards[i]);
        details[i] = std::make_unique<Details> (*this, i, a);
        addChildComponent (*details[i]);
    }
}

NoiseScreen::~NoiseScreen() = default;

void NoiseScreen::resized()
{
    auto r = getLocalBounds();
    auto left = r.removeFromLeft (300).reduced (8);
    const int h = (left.getHeight() - 8) / 2;
    cards[0]->setBounds (left.removeFromTop (h));
    left.removeFromTop (8);
    cards[1]->setBounds (left.removeFromTop (h));
    scope.setBounds (r.reduced (0, 0));
    for (int i = 0; i < 2; ++i)
    {
        const auto c = cards[i]->getBounds();
        const int dh = 270;
        details[i]->setBounds (c.getRight() + 8, juce::jlimit (8, getHeight() - dh - 8, c.getCentreY() - dh / 2), 300, dh);
    }
}

void NoiseScreen::showDetails (int slot)
{
    openDetails = slot;
    for (int i = 0; i < 2; ++i)
    {
        details[i]->setVisible (i == slot);
        if (i == slot) details[i]->toFront (false);
        cards[i]->settings.open = i == slot;
        cards[i]->repaint();
    }
}

void NoiseScreen::advance (float)
{
    for (auto& c : cards) c->repaint();
}

void NoiseScreen::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r, metrics::corner);
}

} // namespace ccb
