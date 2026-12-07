#include "GranularPanel.h"

namespace ccbgran
{

using namespace ccb;
using namespace ccb::granular;
using juce::CharPointer_UTF8;
using FIDs = ccb::FilterProcessor::IDs;

namespace
{
    FilterScreen::Source filterSource (CCBGranularProcessor& p)
    {
        auto& f = p.getFilter();
        FilterScreen::Source s;
        s.readAnalyzer = [&f] (float* d, int n) { return f.readAnalyzer (d, n); };
        s.drift = [&f] (int filter, int ch) { return f.getDriftOctaves (filter, ch); };
        s.hostRate = [&f] { return f.getHostRate(); };
        s.processingRate = [&f] { return f.getProcessingRate(); };
        s.analyzerParamID = CCBGranularProcessor::analyzerID;
        return s;
    }

    const juce::Colour V = palette::filter;
    const juce::Colour W = palette::global;
}

GranularPanel::GranularPanel (CCBGranularProcessor& p)
    : proc (p),
      presets ([&p] { return p.getPresetName(); },
               [&p] { return p.getPresetList(); },
               [&p] (const juce::File& f) { p.loadPreset (f); },
               [&p] (const juce::File& f) { return p.savePreset (f); },
               [&p] (int d) { p.stepPreset (d); },
               [&p] { return p.getPresetFile(); },
               [] { return CCBGranularProcessor::getPresetFolder(); }),
      playMode (p.getState(), ids::playMode, "Jeu", { "Poly", "Mono", "Legato" },
                CharPointer_UTF8 ("Poly : une voix par note. Mono : une seule voix. Legato : une seule voix, sans r\xc3\xa9""attaque quand les notes se chevauchent."), W),
      voices (p.getState(), ids::voices, "Voix", "Nombre de voix en Poly (glisser, molette).", W,
              [] (float v) { return juce::String (juce::roundToInt (v)); }),
      glide (p.getState(), ids::glide, "Glide", CharPointer_UTF8 ("Glissement de hauteur entre les notes (Mono et Legato)."), W, 50, 58),
      scaleRoot (p.getState(), ids::scaleRoot, "Gamme", "Tonique de la gamme (pour Q).", ccb::colours::acid),
      scaleType (p.getState(), ids::scaleType, "", CharPointer_UTF8 ("Gamme utilis\xc3\xa9""e par l'al\xc3\xa9""a quantifi\xc3\xa9 (bouton Q des lanes)."), W),
      scaleKeys (p.getState()),
      master (p.getState(), ids::master, "Master", "Volume de sortie.", W, 62, 66),
      envScreen (p.getState()),
      attack (p.getState(), ids::envAttack, "Attaque", "Temps d'attaque.", W),
      hold (p.getState(), ids::envHold, "Hold", CharPointer_UTF8 ("Temps tenu au maximum apr\xc3\xa8s l'attaque."), W),
      decay (p.getState(), ids::envDecay, "Decay", "Temps de descente vers le sustain.", W),
      sustain (p.getState(), ids::envSustain, "Sustain", CharPointer_UTF8 ("Niveau tenu tant que la touche est enfonc\xc3\xa9""e."), W),
      release (p.getState(), ids::envRelease, "Release", CharPointer_UTF8 ("Temps de chute apr\xc3\xa8s la touche."), W),
      filterMode (p.getState(), FIDs::mode, "", { "Ladder", "Diode", "Clean" },
                  CharPointer_UTF8 ("Ladder : rond et chaud. Diode : plus acide. Clean : sans saturation."), V),
      filterScreen (p.getState(), filterSource (p)),
      drive (p.getState(), FIDs::drive, "Drive", CharPointer_UTF8 ("Saturation \xc3\xa0 l'entr\xc3\xa9""e du filtre."), V),
      drift (p.getState(), FIDs::drift, "Drift", CharPointer_UTF8 ("D\xc3\xa9rive analogique lente des fr\xc3\xa9quences."), V),
      fSpread (p.getState(), FIDs::spread, "Spread", CharPointer_UTF8 ("\xc3\x89""carte les fr\xc3\xa9quences gauche / droite."), V, true),
      mix (p.getState(), FIDs::mix, "Mix", CharPointer_UTF8 ("M\xc3\xa9lange filtr\xc3\xa9 / direct."), V),
      fineButton (CharPointer_UTF8 ("+ R\xc3\xa9glages fins")),
      resComp (p.getState(), FIDs::resComp, "Res Comp", CharPointer_UTF8 ("Compense la perte de grave quand la r\xc3\xa9sonance monte."), V),
      output (p.getState(), FIDs::output, "Output", "Niveau de sortie du filtre.", V, true),
      autoGain (p.getState(), FIDs::autoGain, "Auto Gain", CharPointer_UTF8 ("Garde un niveau constant quand le Drive monte."), V),
      analyzer (p.getState(), CCBGranularProcessor::analyzerID, "Analyseur", "Spectre de la sortie en fond.", V),
      bypass (p.getState(), FIDs::bypass, "Bypass", "Contourne le filtre.", V),
      oversampling (p.getState(), FIDs::oversampling, "", { "1x", "2x", "4x" }, CharPointer_UTF8 ("Sur\xc3\xa9""chantillonnage du filtre."), V),
      mbOn (p.getState(), ccb::MultibandProcessor::IDs::on, "On", "Allume le multibande (fin de chaine).", W),
      bandMeters (p.getMultiband()),
      mbAmount (p.getState(), ccb::MultibandProcessor::IDs::amount, "Amount", "Dosage (en parallele).", W),
      mbStyle (p.getState(), ccb::MultibandProcessor::IDs::style, "Style", CharPointer_UTF8 ("De la compression multibande classique \xc3\xa0 l'\xc3\xa9""crasement fa\xc3\xa7on OTT."), W),
      mbTime (p.getState(), ccb::MultibandProcessor::IDs::time, "Time", "Vitesse (rapide a gauche, lent a droite).", W),
      mbInput (p.getState(), ccb::MultibandProcessor::IDs::input, "Input", CharPointer_UTF8 ("Niveau d'entr\xc3\xa9""e."), W, true),
      mbOutput (p.getState(), ccb::MultibandProcessor::IDs::output, "Output", "Niveau de sortie.", W, true)
{
    for (int i = 0; i < numLanes; ++i)
    {
        lanes[(size_t) i] = std::make_unique<LaneView> (p, i);
        lanes[(size_t) i]->onFoldChanged = [this] { resized(); };
        addAndMakeVisible (*lanes[(size_t) i]);
    }
    for (auto* c : std::initializer_list<juce::Component*> {
             &presets, &mbOn, &bandMeters, &mbAmount, &mbStyle, &mbTime, &mbInput, &mbOutput,
             &playMode, &voices, &glide, &scaleRoot, &scaleType, &scaleKeys, &master,
             &envScreen, &attack, &hold, &decay, &sustain, &release,
             &filterMode, &filterScreen, &drive, &drift, &fSpread, &mix, &fineButton,
             &resComp, &output, &autoGain, &analyzer, &bypass, &oversampling })
        addAndMakeVisible (c);

    fineButton.setClickingTogglesState (true);
    fineButton.setColour (juce::TextButton::buttonOnColourId, V);
    fineButton.onClick = [this]
    {
        fineButton.setButtonText (fineButton.getToggleState() ? CharPointer_UTF8 ("\xe2\x88\x92 R\xc3\xa9glages fins")
                                                              : CharPointer_UTF8 ("+ R\xc3\xa9glages fins"));
        resized();
    };
    eventBuffer.resize (1024);
    setSize (baseWidth, baseHeight);
}

void GranularPanel::tick (float seconds)
{
    auto& engine = proc.getEngine();
    const int n = engine.popGrainEvents (eventBuffer.data(), (int) eventBuffer.size());
    for (int i = 0; i < n; ++i)
    {
        const auto& e = eventBuffer[(size_t) i];
        if (e.lane >= 0 && e.lane < numLanes)
            lanes[(size_t) e.lane]->screen.addGrain (e);
    }
    for (auto& l : lanes)
        l->tick (seconds);
    filterScreen.advance (seconds);
    bandMeters.repaint();
    if (proc.getPresetName() != shownPreset)
    {
        shownPreset = proc.getPresetName();
        presets.refresh();
    }

    const int v = engine.getActiveVoices();
    if (v != shownVoices)
    {
        shownVoices = v;
        repaint (ledArea);
    }
}

void GranularPanel::paint (juce::Graphics& g)
{
    CCBLookAndFeel::drawBackground (g, getLocalBounds().toFloat());

    // Barre du haut
    auto top = getLocalBounds().removeFromTop (topH).toFloat();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff12141c), 0.0f, 0.0f, juce::Colour (0xff0e1016), 0.0f, top.getBottom(), false));
    g.fillRect (top);
    g.setColour (colours::panelEdge);
    g.fillRect (top.withTop (top.getBottom() - 1.0f));

    g.setFont (CCBLookAndFeel::titleFont (22.0f));
    g.setColour (colours::frost);
    g.drawText ("CCB", juce::Rectangle<float> (22.0f, 0.0f, 60.0f, 50.0f), juce::Justification::centredLeft);
    g.setColour (colours::dim);
    g.drawText ("GRANULAR", juce::Rectangle<float> (78.0f, 0.0f, 160.0f, 50.0f), juce::Justification::centredLeft);
    g.setColour (colours::panelEdge.withAlpha (0.6f));
    g.fillRect (juce::Rectangle<float> (16.0f, 50.0f, top.getWidth() - 32.0f, 1.0f));

    // Voix actives
    g.setFont (CCBLookAndFeel::titleFont (11.5f));
    g.drawText ("VOIX", ledArea.toFloat().removeFromTop (18.0f), juce::Justification::centredLeft);
    const int maxV = juce::jmax (1, (int) proc.getState().getRawParameterValue (ids::voices)->load());
    auto leds = ledArea.toFloat().withTrimmedTop (22.0f).withHeight (18.0f);
    const float lw = juce::jmin (8.0f, (leds.getWidth() - 2.0f * 15.0f) / 16.0f);
    for (int i = 0; i < 16; ++i)
    {
        auto r = juce::Rectangle<float> (leds.getX() + (float) i * (lw + 2.0f), leds.getY(), lw, leds.getHeight());
        const bool on = i < shownVoices;
        g.setColour (on ? colours::frost : (i < maxV ? juce::Colour (0xff1a1e29) : juce::Colour (0xff101219)));
        g.fillRoundedRectangle (r, 1.0f);
        if (on)
        {
            g.setColour (colours::frost.withAlpha (0.25f));
            g.fillRoundedRectangle (r.expanded (2.0f), 2.0f);
        }
    }

    // Colonne de droite
    const float cx = (float) (getWidth() - columnW);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0f1118), cx, (float) topH, juce::Colour (0xff0b0c11), cx, (float) getHeight(), false));
    g.fillRect (juce::Rectangle<float> (cx, (float) topH, (float) columnW, (float) (getHeight() - topH)));
    g.setColour (colours::panelEdge);
    g.fillRect (juce::Rectangle<float> (cx, (float) topH, 1.0f, (float) (getHeight() - topH)));
    g.fillRect (juce::Rectangle<float> (cx, (float) filterArea.getY() - 1.0f, (float) columnW, 1.0f));

    auto title = [&g] (juce::Rectangle<int> area, const juce::String& left, const juce::String& right, juce::Colour c)
    {
        auto r = area.removeFromTop (22).toFloat();
        g.setFont (CCBLookAndFeel::titleFont (13.0f));
        g.setColour (c);
        g.drawText (left, r, juce::Justification::centredLeft);
        g.setFont (CCBLookAndFeel::monoFont (12.5f));
        g.setColour (colours::text);
        g.drawText (right, r, juce::Justification::centredRight);
    };
    title (envArea, "ENVELOPPE", "AHDSR", colours::dim);
    title (filterArea, "FILTRE", "CCB FILTER", V);
    title (mbArea, "MULTIBANDE", "", colours::dim);
    g.setColour (colours::panelEdge);
    g.fillRect (juce::Rectangle<float> (cx, (float) mbArea.getY() - 9.0f, (float) columnW, 1.0f));
}

void GranularPanel::resized()
{
    auto area = getLocalBounds();

    // --- Barre du haut : ligne 1 (logo, presets, master, voix), ligne 2 (jeu, gamme) -----
    auto top = area.removeFromTop (topH);
    auto row1 = top.removeFromTop (50).reduced (16, 9);
    row1.removeFromLeft (196);
    presets.setBounds (row1.removeFromLeft (560));
    ledArea = row1.removeFromRight (118);
    ledArea = ledArea.withY (4).withHeight (42);
    row1.removeFromRight (24);
    master.setBounds (row1.removeFromRight (240).withSizeKeepingCentre (240, 28));

    auto row2 = top.reduced (16, 4);
    playMode.setBounds (row2.removeFromLeft (220));
    row2.removeFromLeft (20);
    voices.setBounds (row2.removeFromLeft (96).withTrimmedTop (20).withHeight (28));
    row2.removeFromLeft (20);
    glide.setBounds (row2.removeFromLeft (220).withTrimmedTop (20).withHeight (28));
    row2.removeFromLeft (30);
    scaleRoot.setBounds (row2.removeFromLeft (110));
    row2.removeFromLeft (6);
    scaleType.setBounds (row2.removeFromLeft (180).withTrimmedTop (20));
    row2.removeFromLeft (10);
    scaleKeys.setBounds (row2.removeFromLeft (168).withTrimmedTop (20));

    // --- Colonne de droite : enveloppe, filtre, multibande ----------------------------
    auto col = area.removeFromRight (columnW).reduced (18, 0);
    envArea = col.removeFromTop (262).withTrimmedTop (12);
    {
        auto e = envArea.withTrimmedTop (26);
        envScreen.setBounds (e.removeFromTop (130));
        e.removeFromTop (6);
        auto row = e.removeFromTop (90);
        const int w = row.getWidth() / 5;
        for (auto* k : { &attack, &hold, &decay, &sustain, &release })
            k->setBounds (row.removeFromLeft (w));
    }
    mbArea = col.removeFromBottom (196).withTrimmedTop (16);
    {
        auto m = mbArea;
        mbOn.setBounds (m.removeFromTop (22).removeFromRight (56));
        m.removeFromTop (6);
        bandMeters.setBounds (m.removeFromTop (48));
        m.removeFromTop (4);
        auto row = m.removeFromTop (90);
        const int w = row.getWidth() / 5;
        for (auto* k : { &mbAmount, &mbStyle, &mbTime, &mbInput, &mbOutput })
            k->setBounds (row.removeFromLeft (w));
    }
    filterArea = col.withTrimmedTop (16).withTrimmedBottom (8);
    {
        auto f = filterArea.withTrimmedTop (26);
        filterMode.setBounds (f.removeFromTop (50));
        f.removeFromTop (4);
        const bool fine = fineButton.getToggleState();
        auto bottom = f.removeFromBottom (fine ? 230 : 126);
        filterScreen.setBounds (f.withTrimmedBottom (6));
        auto row = bottom.removeFromTop (90);
        const int w = row.getWidth() / 4;
        for (auto* k : { &drive, &drift, &fSpread, &mix })
            k->setBounds (row.removeFromLeft (w));
        bottom.removeFromTop (6);
        fineButton.setBounds (bottom.removeFromTop (28).removeFromLeft (170));
        for (auto* c : std::initializer_list<juce::Component*> { &resComp, &output, &autoGain, &analyzer, &bypass, &oversampling })
            c->setVisible (fine);
        if (fine)
        {
            bottom.removeFromTop (8);
            auto r = bottom.removeFromTop (90);
            resComp.setBounds (r.removeFromLeft (76));
            output.setBounds (r.removeFromLeft (76));
            r.removeFromLeft (8);
            auto toggles = r.removeFromTop (30);
            autoGain.setBounds (toggles.removeFromLeft (r.getWidth() / 2).reduced (2, 0));
            analyzer.setBounds (toggles.reduced (2, 0));
            auto t2 = r.removeFromTop (54);
            bypass.setBounds (t2.removeFromLeft (r.getWidth() / 2).removeFromBottom (30).reduced (2, 0));
            oversampling.setBounds (t2);
        }
    }

    // --- Lanes : une lane repliee ne garde que son en-tete, les autres se partagent la place
    int open = 0;
    for (auto& l : lanes) open += l->isFolded() ? 0 : 1;
    const int foldedH = LaneView::headerH + 4;
    const int openH = open > 0 ? (area.getHeight() - (numLanes - open) * foldedH) / open : 0;
    for (int i = 0; i < numLanes; ++i)
    {
        auto& l = lanes[(size_t) i];
        const bool last = i == numLanes - 1;
        const int h = l->isFolded() ? foldedH : openH;
        l->setBounds (last && ! l->isFolded() ? area : area.removeFromTop (h));
    }
}

void GranularPanel::BandMeters::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const char* names[] = { "BAS", "MED", "HAUT" };
    const float rowH = b.getHeight() / 3.0f;
    const float labelW = 40.0f, valueW = 58.0f;
    for (int i = 0; i < 3; ++i)
    {
        auto r = juce::Rectangle<float> (b.getX(), b.getY() + rowH * (float) i, b.getWidth(), rowH).reduced (0.0f, 2.0f);
        g.setFont (CCBLookAndFeel::titleFont (11.0f));
        g.setColour (colours::dim);
        g.drawText (names[i], r.removeFromLeft (labelW), juce::Justification::centredLeft);
        const float db = mb.getBandGainDb (i);
        g.setFont (CCBLookAndFeel::monoFont (11.5f));
        g.setColour (colours::text);
        g.drawText ((db > 0.05f ? "+" : "") + juce::String (db, 1) + " dB", r.removeFromRight (valueW), juce::Justification::centredRight);
        r = r.reduced (4.0f, 2.0f);
        g.setColour (colours::panel);
        g.fillRoundedRectangle (r, 2.0f);
        const float mid = r.getCentreX();
        const float w = juce::jlimit (-1.0f, 1.0f, db / 18.0f) * r.getWidth() * 0.5f;
        g.setColour ((db >= 0.0f ? colours::acid : colours::violet).withAlpha (0.85f));
        g.fillRect (juce::Rectangle<float> (juce::jmin (mid, mid + w), r.getY(), std::abs (w), r.getHeight()));
        g.setColour (colours::line);
        g.fillRect (mid, r.getY() - 1.0f, 1.0f, r.getHeight() + 2.0f);
    }
}

juce::StringArray GranularPanel::findLayoutProblems() const
{
    juce::StringArray problems;
    std::function<void (const juce::Component&)> scan = [&] (const juce::Component& parent)
    {
        const auto kids = parent.getChildren();
        for (int i = 0; i < kids.size(); ++i)
        {
            auto* a = kids[i];
            if (! a->isVisible()) continue;
            if (a->getWidth() < 20 || a->getHeight() < 16)
                problems.add ("element trop petit " + a->getBounds().toString());
            if (! parent.getLocalBounds().contains (a->getBounds()))
                problems.add (parent.getName() + " : " + a->getName() + " deborde " + a->getBounds().toString());
            for (int j = i + 1; j < kids.size(); ++j)
            {
                auto* b = kids[j];
                // Les boutons du pied d'ecran sont poses sur l'ecran de la lane, c'est voulu
                if (dynamic_cast<const LaneScreen*> (a) != nullptr || dynamic_cast<const LaneScreen*> (b) != nullptr)
                    continue;
                if (b->isVisible() && a->getBounds().intersects (b->getBounds()))
                    problems.add ("chevauchement " + a->getBounds().toString() + " / " + b->getBounds().toString());
            }
            if (dynamic_cast<const LaneView*> (a) != nullptr)
                scan (*a);
        }
    };
    scan (*this);
    return problems;
}

} // namespace ccbgran
