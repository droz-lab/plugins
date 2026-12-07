// Tests de CCB Shaper (sans interface) : courbes, moteur audio et synchro,
// swing, generateur (grille, verrous, chaos, densite), historique, etat.
#include "PluginProcessor.h"
#include "core/FactoryBank.h"
#include <cstdio>

using namespace shaper;

namespace
{
int failures = 0, checks = 0;

void check (bool ok, const juce::String& what)
{
    ++checks;
    if (! ok) { ++failures; std::printf ("[ECHEC] %s\n", what.toRawUTF8()); }
    else       std::printf ("[OK ] %s\n", what.toRawUTF8());
}

/** Fait tourner le moteur a une position donnee et renvoie le gain moyen d'un bloc. */
float gainAt (ShaperEngine& e, const ShaperEngine::Settings& s, double ppq, int n = 64)
{
    juce::AudioBuffer<float> b (2, n);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, 1.0f);
    ShaperEngine::Transport t;
    t.playing = true; t.ppq = ppq; t.bpm = 120.0;
    e.process (b, s, t);
    return b.getSample (0, n - 1);
}

int countOn (const Pattern& p)
{
    int k = 0;
    for (int i = 0; i < p.numSteps; ++i) k += p.steps[(size_t) i].isOn() ? 1 : 0;
    return k;
}

void testCurves()
{
    bool ok = true;
    for (float c : { -1.0f, -0.5f, 0.0f, 0.3f, 1.0f })
    {
        ok = ok && std::abs (applyCurve (0.0f, c)) < 1e-5f && std::abs (applyCurve (1.0f, c) - 1.0f) < 1e-5f;
        float prev = -1.0f;
        for (int i = 0; i <= 100; ++i) { const float v = applyCurve (i / 100.0f, c); ok = ok && v >= prev - 1e-6f; prev = v; }
    }
    check (ok, "courbes : bornes 0 / 1 et monotones");

    auto g = shapes::gate (0.5f);
    check (g.evaluateBase (0.25f) > 0.99f && g.evaluateBase (0.75f) < 0.01f, "gate : plein puis coupe");
    g.ratchet = 2;
    check (g.evaluate (0.3f) < 0.01f && g.evaluate (0.55f) > 0.99f, "ratchet x2 : la forme se repete");
    auto d = shapes::decay();
    check (d.evaluateBase (0.1f) < 0.75f && d.evaluateBase (0.1f) > d.evaluateBase (0.5f), "decay : chute rapide au debut");
}

void testSerialisation()
{
    bool ok = true;
    for (const auto& e : FactoryBank::entries())
    {
        auto back = Pattern::fromTree (e.pattern.toTree());
        // Les points passent par du texte a 4 decimales : on compare les valeurs
        for (int s = 0; s < e.pattern.numSteps; ++s)
            for (float x = 0.0f; x <= 1.0f; x += 0.05f)
                ok = ok && std::abs (back.steps[(size_t) s].evaluate (x) - e.pattern.steps[(size_t) s].evaluate (x)) < 1e-3f;
        ok = ok && back.numSteps == e.pattern.numSteps && back.rate == e.pattern.rate && back.grid == e.pattern.grid;
    }
    check (ok, "banque : " + juce::String ((int) FactoryBank::entries().size()) + " presets relus a l'identique");
}

void testEngine()
{
    ShaperEngine e;
    e.prepare (48000.0, 512);
    std::array<Pattern, numBanks> pats;
    for (auto& p : pats) for (auto& s : p.steps) s = shapes::flat (1.0f);
    // 16 x 1/16 : pas 0 silencieux, pas 1 plein
    pats[0].steps[0] = shapes::off();
    e.publish (pats);

    ShaperEngine::Settings s;
    s.smoothMs = 0.05f;
    gainAt (e, s, 0.0);
    check (gainAt (e, s, 0.1) < 0.001f, "Mix 100 % : silence total dans un creux");
    check (std::abs (gainAt (e, s, 0.3) - 1.0f) < 0.001f, "pas plein : gain 1");

    s.mix = 0.5f;
    for (int i = 0; i < 40; ++i) gainAt (e, s, 0.05);   // le reglage glisse en 30 ms
    check (std::abs (gainAt (e, s, 0.1) - 0.5f) < 0.01f, "Mix 50 % : le creux descend a 0.5");

    s.mix = 1.0f; s.outputDb = 12.0f;
    for (int i = 0; i < 40; ++i) gainAt (e, s, 0.3);
    check (std::abs (gainAt (e, s, 0.3) - juce::Decibels::decibelsToGain (12.0f)) < 0.01f, "Trim +12 dB : le volume remonte");
    s.outputDb = 0.0f;

    s.mix = 0.0f;
    for (int i = 0; i < 40; ++i) gainAt (e, s, 0.1);
    check (std::abs (gainAt (e, s, 0.1) - 1.0f) < 0.01f, "Mix 0 % : son d'origine");

    s.mix = 1.0f; s.bypass = true;
    for (int i = 0; i < 40; ++i) gainAt (e, s, 0.1);
    check (std::abs (gainAt (e, s, 0.1) - 1.0f) < 0.01f, "Bypass : son d'origine");

    // Synchro : la position vient de l'hote (une mesure plus loin = meme valeur)
    s.bypass = false;
    for (int i = 0; i < 80; ++i) gainAt (e, s, 4.1);
    check (gainAt (e, s, 4.1) < 0.001f && gainAt (e, s, 8.3) > 0.99f, "synchro sur la position de l'hote (ppq)");

    // Slot 2 automatise
    pats[1].steps[1] = shapes::off();
    e.publish (pats);
    s.slot = 1;
    for (int i = 0; i < 40; ++i) gainAt (e, s, 0.3);
    check (gainAt (e, s, 0.3) < 0.001f && gainAt (e, s, 0.1) > 0.99f, "changement de slot (parametre Pattern)");

    // Smooth : pas de saut brutal avec 10 ms
    s.slot = 0; s.smoothMs = 10.0f;
    for (int i = 0; i < 40; ++i) gainAt (e, s, 0.3);
    const float g = gainAt (e, s, 0.0, 48);   // 1 ms apres l'entree dans le creux
    check (g > 0.8f, "Smooth 10 ms : le creux arrive en douceur (" + juce::String (g, 3) + " apres 1 ms)");
}

void testSwing()
{
    CompiledSlot cs;
    Pattern p;
    cs.compile (p);
    int st; float loc;
    ShaperEngine::locate (0.25 * 1.2, cs, 0.0f, st, loc);
    check (st == 1 && std::abs (loc - 0.2f) < 1e-4f, "sans swing : position exacte");
    ShaperEngine::locate (0.25 * 1.4, cs, 1.0f, st, loc);
    check (st == 0, "swing 100 % : le 1er pas de la paire dure 1.5 pas");
    ShaperEngine::locate (0.25 * 1.6, cs, 1.0f, st, loc);
    check (st == 1 && std::abs (loc - 0.2f) < 1e-3f, "swing 100 % : le 2e pas commence a 1.5");
    // Triolet : 16 pas de 1/16T = 2.67 noires
    p.grid = GridMode::triplet;
    cs.compile (p);
    ShaperEngine::locate (1.0, cs, 0.0f, st, loc);
    check (st == 6, "grille triolet : 6 pas par noire");
}

void testGenerator()
{
    juce::Random r (1234);
    Pattern base;
    bool rangesOk = true, noTripletRatchet = true;
    for (int st = 0; st < Generator::numStyles; ++st)
        for (float d : { 0.0f, 0.5f, 1.0f })
            for (int n : { 1, 5, 12, 16, 32 })
                for (auto gm : { GridMode::binary, GridMode::triplet })
                {
                    Pattern p = base;
                    p.numSteps = n; p.grid = gm;
                    Generator::Settings s; s.style = (Generator::Style) st; s.density = d;
                    auto out = Generator::generate (p, s, r);
                    for (int i = 0; i < maxSteps; ++i)
                    {
                        const auto& step = out.steps[(size_t) i];
                        for (const auto& pt : step.points)
                            rangesOk = rangesOk && pt.x >= 0 && pt.x <= 1 && pt.y >= 0 && pt.y <= 1 && std::isfinite (pt.curve);
                        rangesOk = rangesOk && step.points.size() >= 2 && juce::exactlyEqual (step.points.front().x, 0.0f) && juce::exactlyEqual (step.points.back().x, 1.0f);
                        if (gm == GridMode::binary && i < n) noTripletRatchet = noTripletRatchet && step.ratchet != 3;
                    }
                    rangesOk = rangesOk && out.numSteps == n && out.grid == gm;
                }
    check (rangesOk, "generateur : 8 styles x densites x grilles, points valides, grille gardee");
    check (noTripletRatchet, "generateur : jamais de ratchet x3 (triolet) en grille binaire");

    // Densite : plus de coups
    int lo = 0, hi = 0;
    for (int k = 0; k < 20; ++k)
    {
        Generator::Settings s; s.style = Generator::Style::gate;
        s.density = 0.0f; lo += countOn (Generator::generate (base, s, r));
        s.density = 1.0f; hi += countOn (Generator::generate (base, s, r));
    }
    check (hi > lo, "Density : plus de coups a 100 % (" + juce::String (hi) + ") qu'a 0 % (" + juce::String (lo) + ")");

    // Verrous de pas
    Pattern locked = base;
    locked.steps[3] = shapes::triangle (0.2f, 0.33f);
    locked.steps[3].locked = true;
    bool lockOk = true;
    for (int k = 0; k < 30; ++k)
    {
        Generator::Settings s; s.style = (Generator::Style) (k % Generator::numStyles);
        lockOk = lockOk && Generator::generate (locked, s, r).steps[3] == locked.steps[3];
    }
    check (lockOk, "pas verrouille : jamais touche");

    // Verrou de rythme
    Generator::Settings s; s.style = Generator::Style::euclid; s.density = 0.4f;
    auto ref = Generator::generate (base, s, r);
    s.lockRhythm = true; s.style = Generator::Style::glitch; s.density = 1.0f;
    bool rhythmOk = true;
    for (int k = 0; k < 20; ++k)
    {
        auto out = Generator::generate (ref, s, r);
        for (int i = 0; i < out.numSteps; ++i)
            rhythmOk = rhythmOk && out.steps[(size_t) i].isOn() == ref.steps[(size_t) i].isOn();
    }
    check (rhythmOk, "verrou Rythme : les pas qui jouent restent les memes");

    // Verrou de niveaux et de ratchets
    s = {}; s.style = Generator::Style::gate; s.lockLevel = true; s.lockRatchet = true; s.lockRhythm = true;
    bool lvlOk = true;
    for (int k = 0; k < 20; ++k)
    {
        auto out = Generator::generate (ref, s, r);
        for (int i = 0; i < out.numSteps; ++i)
            if (ref.steps[(size_t) i].isOn())
                lvlOk = lvlOk && std::abs (out.steps[(size_t) i].peak() - ref.steps[(size_t) i].peak()) < 1e-4f
                              && out.steps[(size_t) i].ratchet == ref.steps[(size_t) i].ratchet;
    }
    check (lvlOk, "verrous Niveaux + Ratchets : gardes");

    // Chaos faible : legere variation
    s = {}; s.style = Generator::Style::glitch; s.chaos = 0.1f;
    int changed = 0, total = 0;
    for (int k = 0; k < 30; ++k)
    {
        auto out = Generator::generate (ref, s, r);
        for (int i = 0; i < out.numSteps; ++i) { changed += out.steps[(size_t) i] != ref.steps[(size_t) i] ? 1 : 0; ++total; }
    }
    check (changed > 0 && changed < total / 4, "Chaos 10 % : legere variation (" + juce::String (changed) + " pas changes sur " + juce::String (total) + ")");
}

void testStore()
{
    PatternStore st;
    check (! st.isFilled (1) && st.isFilled (editIndex), "au depart : zone d'edition pleine, slots vides");
    const auto before = st.editPattern();
    st.beginEdit();
    st.edit().steps[0] = shapes::off();
    st.commit();
    st.edit().steps[1] = shapes::off();   // meme geste (glisser)
    st.commit();
    check (st.canUndo(), "historique");
    st.undo();
    check (st.editPattern() == before && ! st.canUndo(), "un geste = une seule entree d'annulation");
    st.redo();
    check (! st.editPattern().steps[0].isOn() && ! st.editPattern().steps[1].isOn(), "retablir");

    // STORE / rappel / vider
    const auto edited = st.editPattern();
    st.storeTo (3);
    check (st.isFilled (3) && st.get (3) == edited, "STORE : la zone d'edition est rangee dans le slot 3");
    st.set (editIndex, FactoryBank::empty());
    st.storeTo (3);
    check (st.get (3) == FactoryBank::empty(), "STORE sur un slot plein : ecrase");
    st.undo();
    check (st.get (3) == edited, "annuler un STORE : l'ancien contenu revient");
    st.recall (3);
    check (st.editPattern() == edited, "clic sur un slot : rechargement dans la zone d'edition");
    st.recall (5);
    check (st.editPattern() == edited, "slot vide : rien n'est recharge");
    st.clear (3);
    check (! st.isFilled (3), "vider un slot");
    st.undo();
    check (st.isFilled (3), "annuler vider");
}

void testProcessorState()
{
    juce::ScopedJuceInitialiser_GUI init;
    CCBShaperProcessor a;
    a.prepareToPlay (48000.0, 256);
    a.getState().getParameter (CCBShaperProcessor::IDs::mix)->setValueNotifyingHost (0.42f);
    a.generate();
    a.getStore().beginEdit();
    a.getStore().edit().steps[7].ratchet = 4;
    a.getStore().edit().steps[7].locked = true;
    a.getStore().commit();
    a.getStore().storeTo (5);
    a.setActiveSlot (5);
    a.snap = false;
    juce::MemoryBlock mb;
    a.getStateInformation (mb);

    CCBShaperProcessor b;
    b.setStateInformation (mb.getData(), (int) mb.getSize());
    bool same = true;
    for (int i = 0; i < numBanks; ++i)
        for (int s = 0; s < maxSteps; ++s)
            for (float x = 0.0f; x <= 1.0f; x += 0.1f)
                same = same && std::abs (a.getStore().get (i).steps[(size_t) s].evaluate (x) - b.getStore().get (i).steps[(size_t) s].evaluate (x)) < 1e-3f;
    check (same, "etat : zone d'edition et 8 slots reviennent");
    check (b.getActiveSlot() == 5 && b.getStore().isFilled (5) && ! b.getStore().isFilled (4) && b.getStore().get (5).steps[7].ratchet == 4 && b.getStore().get (5).steps[7].locked,
           "etat : pattern entendu, slots pleins / vides, ratchet et verrou");
    check (std::abs (b.getState().getParameter (CCBShaperProcessor::IDs::mix)->getValue() - 0.42f) < 1e-3f && ! b.snap,
           "etat : parametres et snap");

    // Etat illisible : pas de plantage
    const char junk[] = "pas un etat";
    b.setStateInformation (junk, (int) sizeof (junk));
    check (true, "etat illisible ignore");

    // Bloc audio avec un hote sans position
    juce::AudioBuffer<float> buf (2, 256);
    buf.clear();
    juce::MidiBuffer midi;
    b.prepareToPlay (44100.0, 256);
    b.processBlock (buf, midi);
    check (true, "bloc audio sans tete de lecture");
}
}

int main()
{
    testCurves();
    testSerialisation();
    testEngine();
    testSwing();
    testGenerator();
    testStore();
    testProcessorState();
    std::printf ("\n%d verifications, %d echec(s)\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
