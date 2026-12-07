#include "RackStrip.h"

namespace ccb
{

namespace
{
    namespace col = colours;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    constexpr int headerH = 54;
    constexpr int wideScreenH = 230, narrowScreenH = 96;
    constexpr int selectorH = 48, knobH = 94, mixH = 104;
}

//==============================================================================
RackPowerButton::RackPowerButton (RackController& c, RackSlot s, juce::Colour a) : controller (c), slot (s), accent (a)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip (fr ("Marche / arrêt du module (fondu sans clic)."));
}

void RackPowerButton::paint (juce::Graphics& g)
{
    const bool on = controller.isSlotOn (slot);
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool vertical = r.getHeight() > r.getWidth();     // pastilles : interrupteur debout
    const float rad = (vertical ? r.getWidth() : r.getHeight()) * 0.5f;
    g.setColour (on ? accent.withAlpha (isMouseOver() ? 0.4f : 0.28f) : juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r, rad);
    g.setColour (on ? accent : (isMouseOver() ? col::text.withAlpha (0.6f) : col::panelEdge.brighter (0.4f)));
    g.drawRoundedRectangle (r, rad, 1.2f);
    const float d = 2.0f * rad - 6.0f;
    const auto knob = vertical ? juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX(), on ? r.getY() + rad : r.getBottom() - rad })
                               : juce::Rectangle<float> (d, d).withCentre ({ on ? r.getRight() - rad : r.getX() + rad, r.getCentreY() });
    g.setColour (on ? accent : col::dim);
    g.fillEllipse (knob);
}

void RackPowerButton::mouseUp (const juce::MouseEvent& e)
{
    if (! getLocalBounds().contains (e.getPosition())) return;
    controller.setSlotOn (slot, ! controller.isSlotOn (slot));
    if (auto* p = getParentComponent()) p->repaint();
}

//==============================================================================
RackBypassButton::RackBypassButton (juce::AudioProcessorValueTreeState& st, const juce::String& id, juce::Colour a)
    : juce::Button ("BYPASS"), accent (a)
{
    setClickingTogglesState (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (st, id, *this);
}

void RackBypassButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const bool bypassed = getToggleState();
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (bypassed ? accent.withAlpha (down ? 0.55f : 0.42f) : col::panel.withAlpha (over ? 1.0f : 0.85f));
    g.fillRoundedRectangle (r, 5.0f);
    juce::Path frame;
    frame.addRoundedRectangle (r, 5.0f);
    CCBLookAndFeel::strokeGlow (g, frame, accent.withAlpha (bypassed || over ? 1.0f : 0.7f), 1.2f, bypassed ? 0.9f : (over ? 0.5f : 0.2f));
    g.setColour (bypassed ? col::text : accent);
    g.setFont (CCBLookAndFeel::titleFont (15.0f));
    g.drawText ("BYPASS", r, juce::Justification::centred);
}

//==============================================================================
RackLockButton::RackLockButton (RackController& c, RackSlot s, juce::Colour a) : controller (c), slot (s), accent (a)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip (fr ("Cadenas : le RND global ne touche plus ce module (ni ses réglages, ni sa place), "
                    "et on ne peut plus le déplacer."));
}

void RackLockButton::paint (juce::Graphics& g)
{
    const bool locked = controller.isLocked (slot);
    auto r = getLocalBounds().toFloat().withSizeKeepingCentre (12.0f, 15.0f);
    const auto c = locked ? accent : (isMouseOver() ? col::text.withAlpha (0.7f) : col::dim);
    juce::Path shackle;
    const float sx = r.getX() + 2.5f, sw = r.getWidth() - 5.0f, sy = r.getY();
    shackle.startNewSubPath (sx, sy + 7.0f);
    shackle.lineTo (sx, sy + 3.5f);
    shackle.addArc (sx, sy, sw, 7.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, false);
    shackle.lineTo (sx + sw, locked ? sy + 7.0f : sy + 4.5f);
    g.setColour (c);
    g.strokePath (shackle, juce::PathStrokeType (1.6f));
    const auto body = r.withTop (r.getY() + 7.0f);
    if (locked) g.fillRoundedRectangle (body, 1.5f);
    else        g.drawRoundedRectangle (body, 1.5f, 1.4f);
}

void RackLockButton::mouseUp (const juce::MouseEvent& e)
{
    if (! getLocalBounds().contains (e.getPosition())) return;
    controller.setLocked (slot, ! controller.isLocked (slot));
    repaint();
}

//==============================================================================
bool RackStrip::isWide (RackSlot s) noexcept
{
    return s == RackSlot::filter || s == RackSlot::comp || s == RackSlot::crush || s == RackSlot::delay || s == RackSlot::reverb;
}

void RackStrip::addKnob (const juce::String& id, const juce::String& label, const juce::String& tip, bool bipolar)
{
    auto* k = knobs.add (new CCBKnob (ctx.state, id, label, tip, accent, bipolar));
    addAndMakeVisible (k);
}

RackStrip::RackStrip (RackSlot s, RackUiContext& c)
    : slot (s), ctx (c), accent (rackAccent (s)), power (c.controller, s, accent), lock (c.controller, s, accent)
{
    addAndMakeVisible (power);
    addAndMakeVisible (lock);
    auto& st = ctx.state;
    auto& en = ctx.engine;
    const auto& info = rackSlotInfo (s);

    switch (s)
    {
        case RackSlot::filter:
            screen = std::make_unique<FilterMiniScreen> (st, en.filter, ctx.hostRate);
            selector = std::make_unique<CCBChoice> (st, FilterProcessor::IDs::mode, "Mode", juce::StringArray { "LAD", "DIO", "CLN" },
                                                    fr ("Ladder (rond), Diode (acide, asymétrique), Clean (sans couleur)."), accent);
            addKnob (FilterProcessor::IDs::drive, "Drive", fr ("Saturation du filtre."));
            addKnob (FilterProcessor::IDs::drift, "Drift", fr ("Dérive analogique lente de la coupure."));
            addKnob (FilterProcessor::IDs::hpSlope, "HP Slope", fr ("Pente du passe-haut (6 à 72 dB/oct)."));
            addKnob (FilterProcessor::IDs::lpSlope, "LP Slope", fr ("Pente du passe-bas (6 à 72 dB/oct)."));
            break;
        case RackSlot::comp:
            screen = std::make_unique<CompMiniScreen> (st, en.comp);
            selector = std::make_unique<CCBChoice> (st, CompProcessor::IDs::mode, "Mode", juce::StringArray { "OPTO", "VCA", "FET" },
                                                    fr ("Opto (doux), VCA (précis), FET (rapide, agressif)."), accent);
            addKnob (CompProcessor::IDs::attack, "Attack", fr ("Vitesse d'attaque (dépend du modèle)."));
            addKnob (CompProcessor::IDs::release, "Release", fr ("Vitesse de relâchement."));
            addKnob (CompProcessor::IDs::makeup, "Makeup", fr ("Gain de rattrapage."));
            addKnob (CompProcessor::IDs::color, "Color", fr ("Saturation propre au modèle."));
            break;
        case RackSlot::crush:
            screen = std::make_unique<CrushMiniScreen> (st);
            selector = std::make_unique<CCBChoice> (st, CrushProcessor::IDs::mode, "Mode", juce::StringArray { "LIN", fr ("µ-LAW"), "SMP" },
                                                    fr ("Linear, µ-law (grain téléphonique), Sampler (vieux échantillonneur)."), accent);
            addKnob (CrushProcessor::IDs::drive, "Drive", fr ("Pousse l'entrée avant le crush."));
            addKnob (CrushProcessor::IDs::alias, "Alias", fr ("Repliement : 0 = filtré, 100 % = brut."));
            addKnob (CrushProcessor::IDs::jitter, "Jitter", fr ("Horloge instable."));
            addKnob (CrushProcessor::IDs::wander, "Wander", fr ("Bits et fréquence qui dérivent lentement."));
            break;
        case RackSlot::delay:
            screen = std::make_unique<DelayMiniScreen> (st, en.delay);
            selector = std::make_unique<CCBChoice> (st, DelayProcessor::IDs::mode, "Mode", juce::StringArray { "ST", "P-P", "M/S" },
                                                    fr ("Stéréo, Ping-Pong, Mid-Side."), accent);
            extraToggle = std::make_unique<CCBToggle> (st, DelayProcessor::IDs::sync, "SYNC", fr ("Temps calé sur le tempo d'Ableton."), accent);
            addKnob (DelayProcessor::IDs::feedback, "Feedback", fr ("Nombre de répétitions (au-delà de 100 % : l'écho s'emballe, avec saturation)."));
            addKnob (DelayProcessor::IDs::age, "Age", fr ("Usure de la bande : aigus perdus, saturation, wow."));
            addKnob (DelayProcessor::IDs::tone, "Tone", fr ("Échos plus sombres <-> plus brillants."), true);
            addKnob (DelayProcessor::IDs::width, "Width", fr ("Largeur stéréo des échos."));
            break;
        case RackSlot::reverb:
            screen = std::make_unique<ReverbMiniScreen> (st, en.reverb);
            selector = std::make_unique<CCBChoice> (st, ReverbProcessor::IDs::character, "Character", juce::StringArray { "MODERN", "VINTAGE" },
                                                    fr ("Modern (hi-fi) ou Vintage (vieux processeur 24 kHz)."), accent);
            extraToggle = std::make_unique<CCBToggle> (st, ReverbProcessor::IDs::freeze, "FREEZE", fr ("Fige la queue."), accent);
            addKnob (ReverbProcessor::IDs::predelay, "Predelay", fr ("Retard avant la queue."));
            addKnob (ReverbProcessor::IDs::damping, "Damping", fr ("Les aigus s'éteignent plus vite."));
            addKnob (ReverbProcessor::IDs::modDepth, "Mod", fr ("Mouvement de la queue."));
            addKnob (ReverbProcessor::IDs::duckAmount, "Duck", fr ("La queue s'efface pendant le jeu."));
            break;
        case RackSlot::distortion:
            screen = std::make_unique<DistortionMiniScreen> (st);
            selector = std::make_unique<CCBSelector> (st, DistortionProcessor::IDs::mode, "Mode",
                                                      fr ("Soft, Tube, Diode, Fuzz, Fold."), accent);
            addKnob (DistortionProcessor::IDs::drive, "Drive", fr ("Quantité de saturation."));
            addKnob (DistortionProcessor::IDs::character, "Character", fr ("Caractère propre au mode."));
            addKnob (DistortionProcessor::IDs::tone, "Tone", fr ("Plus sombre <-> plus brillant."), true);
            break;
        case RackSlot::tape:
            screen = std::make_unique<TapeMiniScreen> (st, en.tape, en);
            selector = std::make_unique<CCBChoice> (st, TapeProcessor::IDs::speed, "Speed", juce::StringArray { "7.5", "15", "30" },
                                                    fr ("Vitesse de bande (ips)."), accent);
            addKnob (TapeProcessor::IDs::drive, "Drive", fr ("Saturation de la bande."));
            addKnob (TapeProcessor::IDs::wow, "Wow", fr ("Ondulation lente de la hauteur."));
            addKnob (TapeProcessor::IDs::flutter, "Flutter", fr ("Tremblement rapide de la hauteur."));
            break;
        case RackSlot::noise:
            screen = std::make_unique<NoiseMiniScreen> (st, en.noise);
            selector = std::make_unique<CCBSelector> (st, NoiseProcessor::IDs::a.type, "Type", fr ("Type de bruit du slot A."), accent);
            addKnob (NoiseProcessor::IDs::a.level, "Level", fr ("Niveau du slot A."));
            addKnob (NoiseProcessor::IDs::envAmount, "Env", fr ("+100 % : le bruit suit le synthé ; -100 % : il remplit les silences."), true);
            addKnob (NoiseProcessor::IDs::release, "Release", fr ("Temps que met le bruit à s'éteindre après une note."));
            break;
        case RackSlot::eq1: case RackSlot::eq2: case RackSlot::multiband: case RackSlot::count:
            jassertfalse;
            break;
    }

    if (screen != nullptr)   addAndMakeVisible (*screen);
    if (selector != nullptr) addAndMakeVisible (*selector);
    if (extraToggle != nullptr) addAndMakeVisible (*extraToggle);
    // Un seul reglage de dosage par module, le meme dans la vue detaillee :
    //  - Filter et Tape : un Amount qui dose l'intensite des reglages (un melange sec / traite
    //    phaserait avec leurs filtres et le wow) ;
    //  - les autres : leur Mix (Noise : le bruit s'ajoute, le son d'origine garde son niveau).
    if (auto* amountID = RackEngine::moduleAmountID (s))
        mix = std::make_unique<CCBKnob> (ctx.state, amountID, "Amount",
                                         fr ("Intensité du module : 0 = neutre, 100 % = les réglages tels quels. "
                                             "Pas de mélange sec / traité, donc pas de phasing."), accent);
    else if (s == RackSlot::noise)
        mix = std::make_unique<CCBKnob> (ctx.state, info.mixID, "Mix", fr ("Quantité de bruit ajoutée. Le son d'origine garde son niveau."), accent);
    else if (info.mixID != nullptr)
        mix = std::make_unique<CCBKnob> (ctx.state, info.mixID, "Mix", fr ("Dosage entre le son d'origine et le son traité."), accent);
    if (mix != nullptr)
        addAndMakeVisible (*mix);
}

RackStrip::~RackStrip() = default;

juce::Rectangle<int> RackStrip::nameArea() const
{
    return { 0, 0, getWidth(), 26 };
}

void RackStrip::resized()
{
    auto r = getLocalBounds().reduced (6, 0);
    auto head = r.removeFromTop (headerH);
    head.removeFromTop (28);
    auto row = head.removeFromTop (20);
    power.setBounds (row.removeFromLeft (36));
    lock.setBounds (row.removeFromRight (20));
    r.removeFromTop (2);

    const bool wide = isWide (slot);
    auto scr = r.removeFromTop (wide ? wideScreenH : narrowScreenH);
    if (screen != nullptr) screen->setBounds (scr);
    if (extraToggle != nullptr)
        extraToggle->setBounds (scr.getRight() - 62, scr.getY() + 4, 58, 20);
    r.removeFromTop (6);
    if (selector != nullptr) selector->setBounds (r.removeFromTop (selectorH));
    r.removeFromTop (8);

    if (wide)
    {
        const int w = r.getWidth() / 2;
        for (int i = 0; i < knobs.size(); ++i)
        {
            if (i % 2 == 0 && i > 0) r.removeFromTop (knobH);
            knobs[i]->setBounds (r.getX() + (i % 2) * w, r.getY(), w, knobH);
        }
        r.removeFromTop (knobH);
    }
    else
    {
        for (auto* k : knobs)
            k->setBounds (r.removeFromTop (knobH).reduced (6, 0));
    }
    r.removeFromTop (8);
    if (mix != nullptr) mix->setBounds (r.removeFromTop (mixH).withSizeKeepingCentre (juce::jmin (r.getWidth(), 110), mixH));
}

void RackStrip::tick()
{
    const bool nowOn = ctx.controller.isSlotOn (slot);
    if (nowOn != on)
    {
        on = nowOn;
        for (auto* c : getChildren())
            if (c != &power && c != &lock)
                c->setAlpha (on ? 1.0f : 0.38f);
        repaint();
    }
    if (screen != nullptr) screen->refresh();
    const float l = ctx.engine.getSlotLevel (slot);
    const float shown = l > level ? l : level * 0.85f;
    if (std::abs (shown - level) > 0.002f)
    {
        level = shown;
        repaint (getLocalBounds().removeFromBottom (12));
    }
    power.repaint();
    lock.repaint();
}

void RackStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::panel.withAlpha (dragging ? 0.98f : 0.88f));
    g.fillRoundedRectangle (r, 6.0f);
    juce::Path frame;
    frame.addRoundedRectangle (r.reduced (0.5f), 6.0f);
    CCBLookAndFeel::strokeGlow (g, frame, on ? accent.withAlpha (dragging ? 1.0f : 0.45f) : col::panelEdge, 1.0f,
                                dragging ? 0.9f : (hoverName ? 0.5f : 0.0f));

    // Nom (clic = vue detaillee, glisser = deplacer) + poignee de prise
    auto name = nameArea().toFloat().reduced (8.0f, 4.0f);
    g.setColour (on ? accent : col::dim);
    g.setFont (CCBLookAndFeel::titleFont (isWide (slot) ? 15.0f : 13.0f));
    g.drawText (rackSlotInfo (slot).name, name.withTrimmedLeft (12.0f), juce::Justification::centredLeft);
    g.setColour (hoverName ? col::text : col::dim);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 2; ++j)
            g.fillEllipse (name.getX() + 1.0f + 4.0f * (float) j, name.getCentreY() - 5.0f + 4.0f * (float) i, 2.0f, 2.0f);
    g.setFont (CCBLookAndFeel::titleFont (13.0f));
    g.drawText (fr ("›"), name, juce::Justification::centredRight);

    // Niveau de sortie du module
    auto meter = r.removeFromBottom (10.0f).reduced (8.0f, 3.0f);
    g.setColour (col::line.withAlpha (0.6f));
    g.fillRoundedRectangle (meter, 1.5f);
    const float l = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (level, -60.0f) + 60.0f) / 60.0f);
    g.setColour ((level > 0.99f ? col::magenta : accent).withAlpha (on ? 0.85f : 0.3f));
    g.fillRoundedRectangle (meter.withWidth (meter.getWidth() * l), 1.5f);
}

void RackStrip::mouseMove (const juce::MouseEvent& e)
{
    const bool h = nameArea().contains (e.getPosition());
    if (h != hoverName)
    {
        hoverName = h;
        setMouseCursor (h ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
        repaint (nameArea());
    }
}

void RackStrip::mouseExit (const juce::MouseEvent&)
{
    if (hoverName) { hoverName = false; repaint (nameArea()); }
}

void RackStrip::mouseDown (const juce::MouseEvent& e)
{
    dragging = false;
    // On retient ici si le geste commence sur le nom : pendant le glisser, la tranche
    // se deplace sous la souris et la position "d'appui" recalculee sort du nom
    // (c'etait la "butee" qui bloquait les modules).
    grabbedName = nameArea().contains (e.getPosition());
}

void RackStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (! grabbedName)
        return;
    if (! dragging && e.getDistanceFromDragStart() > 5)
    {
        dragging = true;
        toFront (false);
        repaint();
        if (drag.start) drag.start (slot, e);
    }
    if (dragging && drag.move) drag.move (slot, e);
}

void RackStrip::mouseUp (const juce::MouseEvent& e)
{
    if (dragging)
    {
        dragging = false;
        grabbedName = false;
        repaint();
        if (drag.end) drag.end (slot, e);
        return;
    }
    if (grabbedName && nameArea().contains (e.getPosition()) && onOpen)
        onOpen (slot);
    grabbedName = false;
}

} // namespace ccb
