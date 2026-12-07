// Tests DSP des utilitaires de CCB Rack : EQ 4 bandes, Multiband, pad XY.

#include "dsp/EqProcessor.h"
#include "dsp/MultibandProcessor.h"
#include "dsp/XyProcessor.h"
#include <cmath>
#include <cstdio>

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++failures;
}

juce::AudioBuffer<float> sine (double fs, float hz, float amp, int len)
{
    juce::AudioBuffer<float> b (2, len);
    for (int i = 0; i < len; ++i)
    {
        const float v = amp * std::sin (juce::MathConstants<float>::twoPi * hz * (float) i / (float) fs);
        b.setSample (0, i, v);
        b.setSample (1, i, v);
    }
    return b;
}

double rmsDb (const juce::AudioBuffer<float>& b, int start)
{
    double acc = 0.0; int n = 0;
    for (int c = 0; c < 2; ++c)
        for (int i = start; i < b.getNumSamples(); ++i) { const double v = b.getSample (c, i); acc += v * v; ++n; }
    return 10.0 * std::log10 (std::max (acc / std::max (1, n), 1.0e-24));
}

template <typename P>
void runBlocks (P& p, juce::AudioBuffer<float>& b, int block = 256)
{
    for (int pos = 0; pos < b.getNumSamples(); pos += block)
    {
        const int len = juce::jmin (block, b.getNumSamples() - pos);
        juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, pos, len);
        p.process (view);
    }
}

/** Gain (dB) de l'EQ a une frequence, signal faible (la couleur console ne compte pas). */
double eqGainDb (const ccb::EqProcessor::Settings& s, float hz)
{
    const double fs = 48000.0;
    ccb::EqProcessor eq;
    eq.setSettings (s);
    eq.prepare (fs, 256);
    auto in = sine (fs, hz, 0.01f, (int) fs);
    auto out = in;
    runBlocks (eq, out);
    return rmsDb (out, (int) fs / 2) - rmsDb (in, (int) fs / 2);
}

bool allFinite (const juce::AudioBuffer<float>& b, float maxAbs)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > maxAbs)
                return false;
    return true;
}

void testEq()
{
    using EQ = ccb::EqProcessor;
    std::printf ("\nEQ 4 bandes\n");
    EQ::Settings flat;
    double worst = 0.0;
    for (float hz : { 40.0f, 200.0f, 1000.0f, 5000.0f, 15000.0f })
        worst = std::max (worst, std::abs (eqGainDb (flat, hz)));
    check (worst < 0.1, "a plat : ecart max " + juce::String (worst, 3) + " dB");

    EQ::Settings bell; bell.b1Hz = 1000.0f; bell.b1Db = 6.0f; bell.b1Q = 1.0f;
    const double g = eqGainDb (bell, 1000.0f);
    check (std::abs (g - 6.0) < 0.3, "cloche +6 dB a 1 kHz : " + juce::String (g, 2) + " dB");
    const double far = eqGainDb (bell, 50.0f);
    check (std::abs (far) < 0.3, "cloche : 50 Hz intact (" + juce::String (far, 2) + " dB)");

    EQ::Settings cut; cut.b2Hz = 3000.0f; cut.b2Db = -9.0f;
    const double c2 = eqGainDb (cut, 3000.0f);
    check (std::abs (c2 + 9.0) < 0.4, "cloche -9 dB a 3 kHz : " + juce::String (c2, 2) + " dB");

    EQ::Settings lc12; lc12.lcHz = 200.0f;
    EQ::Settings lc24 = lc12; lc24.lcSteep = true;
    const double a12 = eqGainDb (lc12, 50.0f), a24 = eqGainDb (lc24, 50.0f);
    check (a12 < -20.0 && a12 > -28.0, "coupe-bas 12 dB/oct, 2 octaves sous la coupure : " + juce::String (a12, 1) + " dB");
    check (a24 < -44.0 && a24 > -52.0, "coupe-bas 24 dB/oct, 2 octaves sous la coupure : " + juce::String (a24, 1) + " dB");
    EQ::Settings hc; hc.hcHz = 4000.0f; hc.hcSteep = true;
    const double h = eqGainDb (hc, 16000.0f);
    check (h < -40.0, "coupe-haut 24 dB/oct, 2 octaves au-dessus : " + juce::String (h, 1) + " dB");

    // La courbe affichee correspond au son
    EQ::Settings mix; mix.lcHz = 80.0f; mix.b1Hz = 300.0f; mix.b1Db = -4.0f; mix.b2Hz = 4000.0f; mix.b2Db = 5.0f; mix.b2Q = 1.5f;
    double maxErr = 0.0;
    for (float hz : { 60.0f, 300.0f, 1000.0f, 4000.0f, 8000.0f })
        maxErr = std::max (maxErr, std::abs (eqGainDb (mix, hz) - (double) EQ::responseDb (mix, hz)));
    check (maxErr < 0.5, "courbe affichee = reponse mesuree (ecart max " + juce::String (maxErr, 2) + " dB)");

    // Coupe : sortie = entree exacte
    EQ::Settings off = bell; off.on = false;
    ccb::EqProcessor eq; eq.setSettings (off); eq.prepare (48000.0, 256);
    auto in = sine (48000.0, 440.0f, 0.5f, 4800);
    auto out = in; runBlocks (eq, out);
    float diff = 0.0f;
    for (int i = 0; i < in.getNumSamples(); ++i) diff = std::max (diff, std::abs (out.getSample (0, i) - in.getSample (0, i)));
    check (juce::exactlyEqual (diff, 0.0f), "EQ coupe : sortie identique a l'entree");
}

void testMultiband()
{
    using MB = ccb::MultibandProcessor;
    std::printf ("\nMultiband\n");
    const double fs = 48000.0;

    // Coupe : intact
    {
        MB mb; MB::Settings s; s.on = false; mb.setSettings (s); mb.prepare (fs, 256);
        auto in = sine (fs, 440.0f, 0.5f, 4800);
        auto out = in; runBlocks (mb, out);
        float diff = 0.0f;
        for (int i = 0; i < in.getNumSamples(); ++i) diff = std::max (diff, std::abs (out.getSample (0, i) - in.getSample (0, i)));
        check (juce::exactlyEqual (diff, 0.0f), "coupe : sortie identique a l'entree");
    }

    // Amount 0 : la separation en bandes se recombine a plat
    {
        double worst = 0.0;
        for (float hz : { 50.0f, 120.0f, 600.0f, 2500.0f, 9000.0f })
        {
            MB mb; MB::Settings s; s.on = true; s.amount = 0.0f; mb.setSettings (s); mb.prepare (fs, 256);
            auto in = sine (fs, hz, 0.3f, (int) fs);
            auto out = in; runBlocks (mb, out);
            worst = std::max (worst, std::abs (rmsDb (out, (int) fs / 2) - rmsDb (in, (int) fs / 2)));
        }
        check (worst < 0.2, "Amount 0 : bandes recombinees a plat (ecart max " + juce::String (worst, 3) + " dB)");
    }

    // Plage dynamique : fort / faible a 30 dB d'ecart, ecart reduit (OTT bien plus que Classic)
    auto spread = [fs] (float style)
    {
        double lv[2];
        int k = 0;
        for (float amp : { 0.5f, 0.0158f })
        {
            MB mb; MB::Settings s; s.on = true; s.amount = 1.0f; s.style = style; mb.setSettings (s); mb.prepare (fs, 256);
            auto b = sine (fs, 1000.0f, amp, (int) fs);
            runBlocks (mb, b);
            lv[k++] = rmsDb (b, (int) fs / 2);
        }
        return lv[0] - lv[1];
    };
    const double classic = spread (0.0f), ott = spread (1.0f);
    check (classic < 28.0 && classic > 15.0, "Classic : 30 dB d'ecart -> " + juce::String (classic, 1) + " dB");
    check (ott < 12.0, "OTT : 30 dB d'ecart -> " + juce::String (ott, 1) + " dB");

    // Robustesse : signal tres fort, tous les styles
    bool ok = true;
    for (float st : { 0.0f, 0.5f, 1.0f })
        for (float t : { 0.0f, 1.0f })
        {
            MB mb; MB::Settings s; s.on = true; s.amount = 1.0f; s.style = st; s.time = t; s.inputDb = 24.0f; s.outputDb = 0.0f;
            mb.setSettings (s); mb.prepare (fs, 256);
            auto b = sine (fs, 80.0f, 1.0f, (int) fs / 2);
            runBlocks (mb, b, 97);
            ok &= allFinite (b, 24.0f);
        }
    check (ok, "entree +24 dB, tous les styles et temps : sortie finie et bornee");
}

void testXy()
{
    using XY = ccb::XyProcessor;
    std::printf ("\nPad XY\n");
    const double fs = 48000.0;

    auto w = XY::weightsFor (0.0f, 0.0f);
    check (juce::exactlyEqual (w.clean, 1.0f), "coin bas gauche = Clean");
    w = XY::weightsFor (0.0f, 1.0f);
    check (juce::exactlyEqual (w.warm, 1.0f), "coin haut gauche = Warm");
    w = XY::weightsFor (1.0f, 1.0f);
    check (juce::exactlyEqual (w.vintage, 1.0f), "coin haut droit = Vintage");
    w = XY::weightsFor (1.0f, 0.0f);
    check (juce::exactlyEqual (w.thin, 1.0f), "coin bas droit = Thin");

    {
        XY xy; xy.setPosition (0.0f, 0.0f); xy.prepare (fs, 256);
        auto in = sine (fs, 220.0f, 0.4f, (int) fs / 2);
        auto out = in; runBlocks (xy, out);
        float diff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < in.getNumSamples(); ++i) diff = std::max (diff, std::abs (out.getSample (c, i) - in.getSample (c, i)));
        check (diff < 1.0e-6f, "Clean : aucun effet (ecart " + juce::String (diff, 9) + ")");
    }

    const char* names[] = { "Warm", "Vintage", "Thin", "milieu" };
    const float pos[][2] = { { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.5f, 0.5f } };
    for (int k = 0; k < 4; ++k)
    {
        XY xy; xy.setPosition (pos[k][0], pos[k][1]); xy.prepare (fs, 256);
        auto in = sine (fs, 220.0f, 0.4f, (int) fs);
        auto out = in; runBlocks (xy, out);
        const double d = rmsDb (out, (int) fs / 2) - rmsDb (in, (int) fs / 2);
        double diff = 0.0;
        for (int i = 0; i < in.getNumSamples(); ++i) diff += std::abs (out.getSample (0, i) - in.getSample (0, i));
        check (allFinite (out, 4.0f) && std::abs (d) < 8.0 && diff > 1.0,
               juce::String (names[k]) + " : colore le son, niveau " + juce::String (d, 1) + " dB");
    }

    // Deplacement continu du point : pas d'explosion
    {
        XY xy; xy.prepare (fs, 256);
        auto b = sine (fs, 110.0f, 0.7f, (int) fs * 2);
        int blocks = 0;
        for (int pos2 = 0; pos2 < b.getNumSamples(); pos2 += 256, ++blocks)
        {
            const float t = (float) blocks * 0.02f;
            xy.setPosition (0.5f + 0.5f * std::sin (t), 0.5f + 0.5f * std::cos (t * 1.3f));
            juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, pos2, juce::jmin (256, b.getNumSamples() - pos2));
            xy.process (view);
        }
        check (allFinite (b, 4.0f), "point deplace en continu sur tout le pad : sortie finie");
    }
}
} // namespace

int runRackEngineTests();

int runRackTests()
{
    failures = 0;
    std::printf ("\nCCB Tests - Rack (EQ, Multiband, pad XY)\n");
    testEq();
    testMultiband();
    testXy();
    std::printf ("[Rack] %d echec%s\n", failures, failures > 1 ? "s" : "");
    return failures + runRackEngineTests();
}

//==============================================================================
// Moteur du rack : ordre, cadenas, RND global, presets, latence
#include "RackHost.h"

namespace
{
int rackFailures = 0;
void rcheck (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++rackFailures;
}

using ccb::RackSlot;
using ccb::RackEngine;

/** Petit synthe : accords en dents de scie avec enveloppe, pour faire vivre toutes les briques. */
juce::AudioBuffer<float> synth (double fs, double seconds)
{
    const int len = (int) (fs * seconds);
    juce::AudioBuffer<float> b (2, len);
    double ph[3] {};
    const double f[3] = { 110.0, 164.8, 220.0 };
    for (int i = 0; i < len; ++i)
    {
        const double t = (double) i / fs;
        const double env = std::exp (-std::fmod (t, 0.5) * 5.0);
        double v = 0.0;
        for (int k = 0; k < 3; ++k) { ph[k] = std::fmod (ph[k] + f[k] / fs, 1.0); v += 2.0 * ph[k] - 1.0; }
        const float s = (float) (0.15 * env * v);
        b.setSample (0, i, s); b.setSample (1, i, s);
    }
    return b;
}

void runRack (ccbtest::RackHost& h, juce::AudioBuffer<float>& b, int block = 512)
{
    for (int pos = 0; pos < b.getNumSamples(); pos += block)
    {
        juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, pos, juce::jmin (block, b.getNumSamples() - pos));
        h.engine.process (view, 120.0, ccb::NoiseProcessor::Transport::playing);
    }
}

float paramValue (ccbtest::RackHost& h, const juce::String& id)
{
    auto* p = h.state.getParameter (id);
    return p != nullptr ? p->convertFrom0to1 (p->getValue()) : -12345.0f;
}

void testOrder()
{
    std::printf ("\nChaine : ordre et cadenas\n");
    const auto def = RackEngine::defaultOrder();
    rcheck (RackEngine::isValidOrder (def), "ordre par defaut valide (11 emplacements, aucun en double)");
    rcheck (RackEngine::orderToString (def) == "filter,eq1,distortion,tape,comp,crush,eq2,noise,delay,reverb,multiband",
            "ordre par defaut : " + RackEngine::orderToString (def));
    const auto junk = RackEngine::orderFromString ("reverb,reverb,bidule,,tape");
    rcheck (RackEngine::isValidOrder (junk) && junk[0] == RackSlot::reverb && junk[1] == RackSlot::tape,
            "ordre corrompu repare : " + RackEngine::orderToString (junk));

    ccbtest::RackHost h;
    h.controller.moveSlot (RackSlot::reverb, 0);
    rcheck (h.controller.getOrder()[0] == RackSlot::reverb, "glisser-deposer : Reverb en tete");
    h.controller.setLocked (RackSlot::reverb, true);
    rcheck (! h.controller.moveSlot (RackSlot::reverb, 5) && h.controller.getOrder()[0] == RackSlot::reverb,
            "module verrouille : ne bouge pas");
    h.controller.moveSlot (RackSlot::tape, 0);
    rcheck (h.controller.getOrder()[0] == RackSlot::reverb, "un autre module ne peut pas prendre la place d'un module verrouille");
}

void testRandom()
{
    std::printf ("\nRND global\n");
    ccbtest::RackHost h;
    h.controller.setLocked (RackSlot::comp, true);
    const auto before = h.controller.getOrder();
    const float compThr = paramValue (h, "comp_threshold"), eqGain = paramValue (h, "eq1_b1Gain");
    const float mbStyle = paramValue (h, "mb_style"), xyX = paramValue (h, "xy_x");
    const float tapeDrive = paramValue (h, "tape_drive");
    bool onStable = true;
    juce::Random rng (42);
    for (int k = 0; k < 10; ++k)
    {
        h.controller.randomize (1.0f, rng);
        for (int i = 0; i < ccb::numRackModules; ++i)
            onStable &= h.controller.isSlotOn ((RackSlot) i);
    }
    const auto after = h.controller.getOrder();
    int compPosB = 0, compPosA = 0;
    bool utilsStay = true;
    for (int i = 0; i < ccb::numRackSlots; ++i)
    {
        if (before[(size_t) i] == RackSlot::comp) compPosB = i;
        if (after[(size_t) i] == RackSlot::comp) compPosA = i;
        if (! ccb::isModule (before[(size_t) i])) utilsStay &= after[(size_t) i] == before[(size_t) i];
    }
    rcheck (juce::exactlyEqual (compThr, paramValue (h, "comp_threshold")) && compPosA == compPosB,
            "module verrouille : ni ses reglages ni sa place ne changent");
    rcheck (! juce::exactlyEqual (tapeDrive, paramValue (h, "tape_drive")), "module libre : ses reglages changent");
    rcheck (after != before, "l'ordre des modules libres est melange");
    rcheck (utilsStay, "EQ et Multiband restent a leur place");
    rcheck (juce::exactlyEqual (eqGain, paramValue (h, "eq1_b1Gain")) && juce::exactlyEqual (mbStyle, paramValue (h, "mb_style"))
                && juce::exactlyEqual (xyX, paramValue (h, "xy_x")),
            "EQ, Multiband et pad XY jamais randomises");
    rcheck (onStable, "ON / OFF des modules jamais touche");
}

void testPresets()
{
    std::printf ("\nPresets\n");
    const auto& list = ccb::RackController::factoryPresets();
    rcheck (list.size() == 50, "50 presets d'usine (" + juce::String ((int) list.size()) + ")");
    bool perCat = true;
    for (const auto& c : ccb::RackController::categories())
    {
        int n = 0;
        for (const auto& p : list) n += p.category == c ? 1 : 0;
        perCat &= n == 10;
    }
    rcheck (perCat, "10 presets par categorie (Pad, Keys, Drums, Percussion, Basse)");

    ccbtest::RackHost h;
    juce::StringArray unknown, names;
    bool unique = true;
    for (const auto& p : list)
    {
        unique &= ! names.contains (p.name);
        names.add (p.name);
        for (const auto& [id, v] : p.values)
            if (h.state.getParameter (id) == nullptr) unknown.add (p.name + ":" + id);
    }
    for (const auto& [id, v] : ccb::RackController::initPreset().values)
        if (h.state.getParameter (id) == nullptr) unknown.add ("Init:" + id);
    rcheck (unique, "noms de presets uniques");
    rcheck (unknown.isEmpty(), "tous les parametres des presets existent " + unknown.joinIntoString (" "));

    // Chaque preset sonne : sortie finie, niveau raisonnable
    const double fs = 48000.0;
    const auto in = synth (fs, 2.0);
    const double inDb = rmsDb (in, (int) fs);
    juce::StringArray bad;
    double lo = 100.0, hi = -100.0;
    for (const auto& p : list)
    {
        ccbtest::RackHost r;
        r.controller.applyPreset (p);
        r.engine.prepare (fs, 512);
        auto b = in;
        runRack (r, b);
        const double d = rmsDb (b, (int) fs) - inDb;
        lo = std::min (lo, d); hi = std::max (hi, d);
        if (! allFinite (b, 8.0f) || d < -15.0 || d > 9.0)
            bad.add (p.name + " (" + juce::String (d, 1) + " dB)");
    }
    rcheck (bad.isEmpty(), "50 presets : sortie finie, niveau entre -15 et +9 dB (de " + juce::String (lo, 1) + " a "
                               + juce::String (hi, 1) + " dB) " + bad.joinIntoString (", "));

    // Sauvegarde / relecture d'un preset (format fichier)
    ccbtest::RackHost a;
    a.controller.applyPreset (list[3]);
    a.controller.setLocked (RackSlot::delay, true);
    a.controller.moveSlot (RackSlot::reverb, 1);
    const auto cap = a.controller.capturePreset ("User", "Test");
    const auto back = ccb::RackController::presetFromTree (ccb::RackController::presetToTree (cap));
    ccbtest::RackHost b2;
    b2.controller.applyPreset (back);
    bool same = b2.controller.getOrder() == a.controller.getOrder() && b2.controller.isLocked (RackSlot::delay);
    for (auto* prm : a.state.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (rp->getParameterID() != RackEngine::IDs::rndAmount && rp->getParameterID() != RackEngine::IDs::moduleRndAmount)
                same &= std::abs (rp->getValue() - b2.state.getParameter (rp->getParameterID())->getValue()) < 1.0e-4f;
    rcheck (same, "preset sauvegarde puis relu : reglages, ordre et cadenas identiques");
}

void testEngine()
{
    std::printf ("\nMoteur : latence, Mix et Bypass generaux, changement d'ordre\n");
    const double fs = 48000.0;
    const auto in = synth (fs, 1.0);

    // Bypass general : la sortie est l'entree, retardee exactement de la latence annoncee
    {
        ccbtest::RackHost h;
        h.state.getParameter (RackEngine::IDs::bypass)->setValueNotifyingHost (1.0f);
        h.engine.prepare (fs, 512);
        auto b = in;
        runRack (h, b);
        const int lat = h.engine.getLatencySamples();
        float diff = 0.0f;
        for (int i = lat + 2048; i < b.getNumSamples(); ++i)
            diff = std::max (diff, std::abs (b.getSample (0, i) - in.getSample (0, i - lat)));
        rcheck (lat > 0 && diff < 1.0e-6f, "Bypass general : entree retardee de " + juce::String (lat) + " ech. (ecart " + juce::String (diff, 9) + ")");
    }
    // Amount general a 0 : tous les modules neutres, sortie = entree retardee de la latence
    {
        ccbtest::RackHost h;
        h.controller.applyPreset (ccb::RackController::initPreset());
        h.state.getParameter (RackEngine::IDs::amount)->setValueNotifyingHost (0.0f);
        h.engine.prepare (fs, 512);
        auto b = in;
        runRack (h, b);
        const int lat = h.engine.getLatencySamples();
        float diff = 0.0f;
        for (int i = lat + 2048; i < b.getNumSamples(); ++i)
            diff = std::max (diff, std::abs (b.getSample (0, i) - in.getSample (0, i - lat)));
        rcheck (diff < 1.0e-6f, "Amount general 0 % : tout neutre, aligne sur la latence (ecart " + juce::String (diff, 9) + ")");
    }
    // Ambiance par defaut : le son change, sans exploser
    {
        ccbtest::RackHost h;
        h.controller.applyPreset (ccb::RackController::initPreset());
        h.engine.prepare (fs, 512);
        auto b = in;
        runRack (h, b);
        const double d = rmsDb (b, (int) fs / 2) - rmsDb (in, (int) fs / 2);
        double diff = 0.0;
        for (int i = 0; i < b.getNumSamples(); ++i) diff += std::abs (b.getSample (0, i) - in.getSample (0, i));
        rcheck (allFinite (b, 4.0f) && std::abs (d) < 2.0 && diff > 10.0, "Init (ambiance ~20 %) : colore, niveau " + juce::String (d, 1) + " dB");
    }
    // Changements d'ordre en cours de lecture
    {
        ccbtest::RackHost h;
        h.engine.prepare (fs, 256);
        auto b = synth (fs, 2.0);
        juce::Random rng (3);
        int k = 0;
        for (int pos = 0; pos < b.getNumSamples(); pos += 256, ++k)
        {
            if (k % 20 == 0) h.controller.randomize (0.8f, rng);
            juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, pos, juce::jmin (256, b.getNumSamples() - pos));
            h.engine.process (view, std::nullopt, ccb::NoiseProcessor::Transport::unknown);
        }
        rcheck (allFinite (b, 8.0f), "RND et changements d'ordre en lecture : sortie finie");
    }
    // Sortie : Tilt, Width, Mono Bass
    {
        auto toneAt = [fs] (float hz, float tiltDb)
        {
            ccbtest::RackHost h;
            h.state.getParameter (RackEngine::IDs::bypass)->setValueNotifyingHost (0.0f);
            for (int i = 0; i < ccb::numRackModules; ++i) h.controller.setSlotOn ((RackSlot) i, false);
            auto* t = h.state.getParameter (RackEngine::IDs::tilt);
            t->setValueNotifyingHost (t->convertTo0to1 (tiltDb));
            h.engine.prepare (fs, 512);
            auto b = sine (fs, hz, 0.1f, (int) fs);
            runRack (h, b);
            return rmsDb (b, (int) fs / 2) - rmsDb (sine (fs, hz, 0.1f, (int) fs), (int) fs / 2);
        };
        const double lo = toneAt (60.0f, 6.0f), hi = toneAt (10000.0f, 6.0f), flat = toneAt (1000.0f, 0.0f);
        rcheck (lo < -2.0 && hi > 2.0 && std::abs (flat) < 0.05,
                "Tilt +6 dB : graves " + juce::String (lo, 1) + " dB, aigus +" + juce::String (hi, 1) + " dB ; Tilt 0 : neutre");

        auto stereoRun = [fs] (float widthPct, float monoHz, float hz)
        {
            ccbtest::RackHost h;
            for (int i = 0; i < ccb::numRackModules; ++i) h.controller.setSlotOn ((RackSlot) i, false);
            auto* w = h.state.getParameter (RackEngine::IDs::width);  w->setValueNotifyingHost (w->convertTo0to1 (widthPct));
            auto* m = h.state.getParameter (RackEngine::IDs::monoBass); m->setValueNotifyingHost (m->convertTo0to1 (monoHz));
            h.engine.prepare (fs, 512);
            auto b = sine (fs, hz, 0.1f, (int) fs);
            b.applyGain (1, 0, b.getNumSamples(), -1.0f);    // tout en cote (S)
            runRack (h, b);
            double side = 0.0;
            for (int i = (int) fs / 2; i < b.getNumSamples(); ++i) side += std::abs (b.getSample (0, i) - b.getSample (1, i));
            return side / (fs / 2);
        };
        rcheck (stereoRun (0.0f, 0.0f, 1000.0f) < 1.0e-6, "Width 0 % : sortie mono");
        const double bassSide = stereoRun (100.0f, 200.0f, 50.0f), highSide = stereoRun (100.0f, 200.0f, 2000.0f), ref = stereoRun (100.0f, 0.0f, 50.0f);
        rcheck (bassSide < ref * 0.1 && highSide > ref * 0.9, "Mono Bass 200 Hz : le grave du cote disparait, les aigus restent");
    }
    // Amount par module : 0 = module neutre (en bypass)
    {
        ccb::TapeProcessor::Settings t; t.drive = 0.8f; t.wow = 0.5f;
        ccb::TapeProcessor::applyIntensity (t, 0.0f);
        ccb::CompProcessor::Settings c; c.thresholdDb = -30.0f; c.ratio = 8.0f;
        ccb::CompProcessor::applyIntensity (c, 0.5f);
        rcheck (t.bypass && juce::exactlyEqual (t.drive, 0.0f) && std::abs (c.ratio - 4.5f) < 0.01f && std::abs (c.thresholdDb + 15.0f) < 0.01f,
                "Amount d'un module : 0 = neutre, 50 % = reglages a mi-chemin");
    }
    // Pad XY coin Vintage : coloration seulement, aucun bruit dans le silence
    {
        ccbtest::RackHost h;
        for (int i = 0; i < ccb::numRackModules; ++i) h.controller.setSlotOn ((RackSlot) i, false);
        h.state.getParameter (ccb::XyProcessor::IDs::x)->setValueNotifyingHost (1.0f);
        h.state.getParameter (ccb::XyProcessor::IDs::y)->setValueNotifyingHost (1.0f);
        h.engine.prepare (fs, 512);
        juce::AudioBuffer<float> b (2, (int) fs);
        b.clear();
        runRack (h, b);
        const float floor = b.getMagnitude (0, b.getNumSamples() / 2, b.getNumSamples() / 2);
        rcheck (floor < 2.0e-4f, "pad XY Vintage dans le silence : aucun bruit ajoute (residu " + juce::String (juce::Decibels::gainToDecibels (floor, -120.0f), 1) + " dB)");
    }
    // Mode zero latence : plus aucune latence, le son reste sain
    {
        ccbtest::RackHost h;
        h.controller.applyPreset (ccb::RackController::initPreset());
        h.engine.prepare (fs, 512);
        const int before = h.engine.getLatencySamples();
        h.engine.setZeroLatency (true);
        h.engine.prepare (fs, 512);
        auto b = in;
        runRack (h, b);
        const double d = rmsDb (b, (int) fs / 2) - rmsDb (in, (int) fs / 2);
        rcheck (before > 0 && h.engine.getLatencySamples() == 0 && allFinite (b, 4.0f) && std::abs (d) < 3.0,
                "mode zero latence : " + juce::String (before) + " -> " + juce::String (h.engine.getLatencySamples())
                    + " ech., niveau " + juce::String (d, 1) + " dB");
        // Bypass general en zero latence : sortie = entree exacte
        h.state.getParameter (RackEngine::IDs::bypass)->setValueNotifyingHost (1.0f);
        h.engine.prepare (fs, 512);
        auto c2 = in;
        runRack (h, c2);
        float diff = 0.0f;
        for (int i = 4096; i < c2.getNumSamples(); ++i) diff = std::max (diff, std::abs (c2.getSample (0, i) - in.getSample (0, i)));
        rcheck (diff < 1.0e-6f, "zero latence + Bypass : sortie identique a l'entree, sans decalage");
    }
    // Blocs plus grands qu'annonce
    {
        ccbtest::RackHost h;
        h.engine.prepare (fs, 128);
        auto b = in;
        juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), 2, 0, 1000);
        h.engine.process (view, 120.0, ccb::NoiseProcessor::Transport::playing);
        rcheck (allFinite (b, 8.0f), "bloc de 1000 ech. pour 128 annonces : traite sans probleme");
    }
}
void testLfo()
{
    std::printf ("\nLFO (CCB Shaper) et affectations\n");
    const double fs = 48000.0;
    const int block = 256;
    auto runModulated = [fs, block] (ccbtest::RackHost& h, double startPpq, int blocks, std::vector<float>* shown, juce::AudioBuffer<float>* audio)
    {
        h.engine.prepare (fs, block);
        juce::AudioBuffer<float> b (2, block);
        double ppq = startPpq;
        for (int k = 0; k < blocks; ++k)
        {
            for (int i = 0; i < block; ++i)
            {
                const float v = 0.3f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) (k * block + i) / (float) fs);
                b.setSample (0, i, v); b.setSample (1, i, v);
            }
            ccb::RackEngine::HostTransport t { 120.0, ppq, ccb::NoiseProcessor::Transport::playing };
            h.engine.process (b, t);
            ppq += (double) block * 120.0 / 60.0 / fs;
            if (shown) shown->push_back (h.engine.getModulatedValue (0));
            if (audio) for (int c = 0; c < 2; ++c) audio->copyFrom (c, k * block, b, c, 0, block);
        }
    };
    auto prepareHost = [] (ccbtest::RackHost& h)
    {
        for (int i = 0; i < ccb::numRackModules; ++i) h.controller.setSlotOn ((RackSlot) i, false);
    };

    // Unipolaire / bipolaire / direction (cible : Output du rack, a 0 dB = milieu de course)
    auto range = [&] (float amount, bool bipolar)
    {
        ccbtest::RackHost h;
        prepareHost (h);
        h.controller.assign (0, RackEngine::IDs::output, amount, bipolar);
        std::vector<float> v;
        runModulated (h, 0.0, 400, &v, nullptr);
        return std::pair<float, float> { *std::min_element (v.begin(), v.end()), *std::max_element (v.begin(), v.end()) };
    };
    const auto uni = range (0.25f, false), bi = range (0.25f, true), down = range (-0.25f, false);
    rcheck (uni.first >= 0.499f && uni.second <= 0.751f && uni.second - uni.first > 0.15f,
            "unipolaire +25 % : de " + juce::String (uni.first, 2) + " a " + juce::String (uni.second, 2) + " (base 0.50)");
    rcheck (bi.first < 0.45f && bi.second > 0.55f && bi.first >= 0.249f && bi.second <= 0.751f,
            "bipolaire 25 % : de " + juce::String (bi.first, 2) + " a " + juce::String (bi.second, 2) + " (des deux cotes)");
    rcheck (down.second <= 0.501f && down.first >= 0.249f && down.second - down.first > 0.15f,
            "direction negative : de " + juce::String (down.first, 2) + " a " + juce::String (down.second, 2) + " (vers le bas)");

    // Pas d'automation ecrite : le potard de l'hote ne bouge pas
    {
        ccbtest::RackHost h;
        prepareHost (h);
        auto* p = h.state.getParameter (RackEngine::IDs::output);
        const float before = p->getValue();
        h.controller.assign (0, RackEngine::IDs::output, 0.5f, true);
        runModulated (h, 0.0, 200, nullptr, nullptr);
        rcheck (juce::exactlyEqual (before, p->getValue()), "la modulation n'ecrit rien dans le parametre de l'hote");
    }

    // Synchronise sur la position de lecture : meme position = meme valeur (une mesure plus loin)
    {
        ccbtest::RackHost a, b;
        prepareHost (a); prepareHost (b);
        a.controller.assign (0, RackEngine::IDs::output, 0.5f, false);
        b.controller.assign (0, RackEngine::IDs::output, 0.5f, false);
        std::vector<float> va, vb;
        runModulated (a, 0.0, 120, &va, nullptr);
        runModulated (b, 4.0, 120, &vb, nullptr);     // pattern d'une mesure : 4 noires plus loin
        float worst = 0.0f;
        for (size_t i = 20; i < va.size(); ++i) worst = std::max (worst, std::abs (va[i] - vb[i]));
        rcheck (worst < 0.01f, "LFO cale sur la position de lecture (ecart " + juce::String (worst, 4) + " entre deux mesures)");
    }

    // Effet audible : Output module -> le volume bouge en rythme
    {
        ccbtest::RackHost h;
        prepareHost (h);
        h.controller.assign (0, RackEngine::IDs::output, -0.5f, false);
        juce::AudioBuffer<float> audio (2, 400 * block);
        runModulated (h, 0.0, 400, nullptr, &audio);
        double lo = 1.0e9, hi = -1.0e9;
        const int win = (int) (fs * 0.03);
        for (int st = (int) fs; st + win < audio.getNumSamples(); st += win)
        {
            const double d = rmsDb (audio, st) ; juce::ignoreUnused (d);
            double acc = 0.0;
            for (int i = st; i < st + win; ++i) acc += audio.getSample (0, i) * audio.getSample (0, i);
            const double db = 10.0 * std::log10 (std::max (acc / win, 1.0e-12));
            lo = std::min (lo, db); hi = std::max (hi, db);
        }
        rcheck (hi - lo > 6.0, "LFO sur Output : le volume bouge en rythme (" + juce::String (hi - lo, 1) + " dB d'ecart)");
    }

    // Suppression, potards non modulables, sauvegarde / relecture
    {
        ccbtest::RackHost h;
        rcheck (! h.controller.assign (0, RackEngine::IDs::bypass, 0.5f, false) && ! h.controller.assign (0, "lfo1_swing", 0.5f, false),
                "Bypass et reglages des LFO ne sont pas modulables");
        h.controller.assign (0, "filt_lpFreq", -0.4f, false);
        h.controller.assign (1, "tape_drive", 0.3f, true);
        h.controller.assign (2, "rev_mix", 0.2f, false);
        h.controller.assign (0, "filt_lpFreq", -0.6f, false);    // meme LFO, meme potard : mise a jour
        rcheck (h.controller.getAssignments().size() == 3 && juce::exactlyEqual (h.controller.getAssignments()[0].amount, -0.6f),
                "un LFO vise plusieurs potards ; reaffecter le meme potard met a jour la plage");
        h.engine.lfos[1]->generate();
        const auto saved = h.controller.modulationToTree();
        ccbtest::RackHost r;
        r.controller.modulationFromTree (saved);
        bool same = r.controller.getAssignments() == h.controller.getAssignments();
        // Les points sont ecrits en texte (format du Shaper) : on compare les courbes au millieme
        for (int l = 0; l < ccb::RackLfo::numLfos; ++l)
        {
            const auto& pa = r.engine.lfos[(size_t) l]->getStore().editPattern();
            const auto& pb = h.engine.lfos[(size_t) l]->getStore().editPattern();
            same &= pa.numSteps == pb.numSteps && pa.rate == pb.rate && pa.grid == pb.grid;
            for (int k = 0; k <= 500; ++k)
                same &= std::abs (pa.evaluate (k / 500.0) - pb.evaluate (k / 500.0)) < 1.0e-3f;
        }
        rcheck (same, "affectations et patterns des LFO sauvegardes puis relus a l'identique");
        h.controller.removeAssignment (1);
        rcheck (h.controller.getAssignments().size() == 2 && h.controller.getAssignments()[1].paramID == "rev_mix",
                "suppression d'une affectation");
        // Preset utilisateur : la modulation voyage avec
        const auto preset = h.controller.capturePreset ("User", "LFO");
        ccbtest::RackHost q;
        q.controller.applyPreset (ccb::RackController::presetFromTree (ccb::RackController::presetToTree (preset)));
        rcheck (q.controller.getAssignments() == h.controller.getAssignments(), "les affectations voyagent dans les presets");
        q.controller.applyPreset (ccb::RackController::factoryPresets()[0]);
        rcheck (q.controller.getAssignments().empty(), "preset d'usine : aucun LFO affecte");
    }

    // Filter et Tape : pas de Mix dans le rack (fige a 100 %), leur Amount le remplace
    {
        auto render = [] (float filtMix, float tapeMix)
        {
            ccbtest::RackHost h;
            for (int i = 0; i < ccb::numRackModules; ++i)
                h.controller.setSlotOn ((RackSlot) i, i == (int) RackSlot::filter || i == (int) RackSlot::tape);
            auto set = [&h] (const char* id, float v) { auto* p = h.state.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };
            set ("filt_lpFreq", 600.0f);
            set ("filt_mix", filtMix);
            set ("tape_mix", tapeMix);
            h.engine.prepare (48000.0, 512);
            auto b = synth (48000.0, 1.0);
            runRack (h, b);
            return b;
        };
        const auto a = render (100.0f, 100.0f), b = render (0.0f, 10.0f);
        float diff = 0.0f;
        for (int i = 0; i < a.getNumSamples(); ++i) diff = std::max (diff, std::abs (a.getSample (0, i) - b.getSample (0, i)));
        ccbtest::RackHost h;
        rcheck (diff < 1.0e-4f && ! h.engine.isModulatable ("filt_mix") && ! h.engine.isModulatable ("tape_mix")
                && h.state.getParameter ("rack_amtDistortion") == nullptr && h.state.getParameter ("rack_amtComp") == nullptr
                && h.state.getParameter ("rack_amtCrush") == nullptr && h.state.getParameter ("rack_amtFilter") != nullptr,
                "Filter / Tape : Mix fige a 100 % (ecart " + juce::String (diff, 6) + "), Amount a la place ; Disto / Comp / Crush : leur Mix seul");
        juce::Random r (3);
        ccb::Randomizer rf, rt;
        RackEngine::addModuleRandomRanges (RackSlot::filter, rf);
        RackEngine::addModuleRandomRanges (RackSlot::tape, rt);
        bool noMix = true;
        for (const auto& x : rf.getRanges()) noMix &= x.paramID != "filt_mix";
        for (const auto& x : rt.getRanges()) noMix &= x.paramID != "tape_mix";
        rcheck (noMix, "le RND du rack ne tire pas le Mix du Filter ni de la Tape");
        bool presetsOk = true;
        for (const auto& p : ccb::RackController::factoryPresets())
            for (const auto& [id, v] : p.values)
                presetsOk &= id != "filt_mix" && id != "tape_mix" && ! id.startsWith ("rack_amtD") && ! id.startsWith ("rack_amtC");
        rcheck (presetsOk, "presets d'usine : Mix du Filter / Tape convertis en Amount, Mix des autres gardes");
    }

    // Formes de depart : LFO 1 = Pluck, LFO 2 = Euclide, LFO 3 = sinus ; trois formes differentes
    {
        ccbtest::RackHost h;
        auto curve = [&h] (int l, double ph) { return h.engine.lfos[(size_t) l]->getStore().editPattern().evaluate (ph); };
        const auto& p1 = h.engine.lfos[0]->getStore().editPattern();
        bool sine = true;
        for (int k = 0; k <= 64; ++k)
        {
            const double ph = k / 64.0;
            sine &= std::abs (curve (2, ph) - (0.5f - 0.5f * (float) std::cos (ph * juce::MathConstants<double>::twoPi))) < 0.03f;
        }
        float diff01 = 0.0f, diff12 = 0.0f;
        for (int k = 0; k <= 200; ++k)
        {
            diff01 += std::abs (curve (0, k / 200.0) - curve (1, k / 200.0));
            diff12 += std::abs (curve (1, k / 200.0) - curve (2, k / 200.0));
        }
        rcheck (p1.name.containsIgnoreCase ("Pluck") && sine && diff01 > 5.0f && diff12 > 5.0f,
                "formes de depart : LFO 1 " + p1.name + ", LFO 2 " + h.engine.lfos[1]->getStore().editPattern().name + ", LFO 3 sinus");
        rcheck (juce::roundToInt (paramValue (h, "lfo1_style")) == (int) shaper::Generator::Style::pluck
                && juce::roundToInt (paramValue (h, "lfo2_style")) == (int) shaper::Generator::Style::euclid,
                "style du generateur de depart : Pluck pour le LFO 1, Euclide pour le LFO 2");
    }

    // De : surtout des pas (Gate, Pluck, Euclide), le LFO joue la forme tiree
    {
        juce::Random r (7);
        int counts[shaper::Generator::numStyles] {};
        for (int i = 0; i < 20000; ++i) ++counts[(int) ccb::RackLfo::pickDiceStyle (r)];
        using S = shaper::Generator::Style;
        const int steps = counts[(int) S::gate] + counts[(int) S::pluck] + counts[(int) S::euclid];
        const int rare = counts[(int) S::pump] + counts[(int) S::glitch] + counts[(int) S::broken];
        rcheck (steps > 20000 * 0.6 && rare < 20000 * 0.25 && counts[(int) S::pump] > 0,
                "de pondere : Gate + Pluck + Euclide " + juce::String (100.0 * steps / 20000.0, 0) + " %, Pompe + Glitch + Broken "
                + juce::String (100.0 * rare / 20000.0, 0) + " %");
        ccbtest::RackHost h;
        h.engine.lfos[0]->setActiveSlot (3);
        bool changed = false;
        for (int i = 0; i < 4 && ! changed; ++i)
        {
            const auto before = h.engine.lfos[0]->getStore().editPattern();
            h.engine.lfos[0]->randomShape();
            changed = ! (before == h.engine.lfos[0]->getStore().editPattern());
        }
        rcheck (changed && h.engine.lfos[0]->getActiveSlot() == shaper::editIndex, "le de change la forme et le LFO la joue (zone d'edition)");
        h.engine.lfos[0]->getStore().undo();
    }

    // Apercu pendant le glisser : la modulation joue sans etre enregistree
    {
        ccbtest::RackHost h;
        prepareHost (h);
        const int idx = h.controller.setPreview (1, RackEngine::IDs::output, 0.5f, false);
        std::vector<float> v;
        runModulated (h, 0.0, 200, &v, nullptr);
        const float spread = *std::max_element (v.begin(), v.end()) - *std::min_element (v.begin(), v.end());
        rcheck (idx == 0 && h.controller.getAssignments().empty() && spread > 0.1f,
                "apercu : le potard est deja module (" + juce::String (spread, 2) + ") sans affectation enregistree");
        h.controller.clearPreview();
        std::vector<float> after;
        runModulated (h, 0.0, 20, &after, nullptr);
        auto* p = h.state.getParameter (RackEngine::IDs::output);
        rcheck (h.controller.getAssignments().empty() && juce::exactlyEqual (p->getValue(), p->getDefaultValue()),
                "apercu annule : plus de modulation, le potard n'a pas bouge");
        // Apercu d'un potard deja affecte : remplace sa plage le temps du survol, puis la rend
        h.controller.assign (1, RackEngine::IDs::output, 0.2f, false);
        h.controller.setPreview (1, RackEngine::IDs::output, -0.7f, true);
        h.controller.clearPreview();
        rcheck (h.controller.getAssignments().size() == 1 && juce::exactlyEqual (h.controller.getAssignments()[0].amount, 0.2f),
                "apercu sur un potard deja module : l'affectation d'origine est rendue");
    }
}
} // namespace

int measureMultiband()
{
    const double fs = 48000.0;
    for (float amp : { 1.0f, 0.3f })
    {
        auto in = synth (fs, 3.0);
        in.applyGain (amp);
        std::printf ("niveau d'entree %.1f dB\n", rmsDb (in, (int) fs));
        for (float st : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
        {
            ccb::MultibandProcessor mb; ccb::MultibandProcessor::Settings s; s.on = true; s.amount = 1.0f; s.style = st;
            mb.setSettings (s); mb.prepare (fs, 512);
            auto b = in; runBlocks (mb, b, 512);
            std::printf ("  style %.2f : %+.1f dB\n", st, rmsDb (b, (int) fs) - rmsDb (in, (int) fs));
        }
    }
    return 0;
}

/** Mesure du Delay dans le rack : niveau des echos (fenetre apres une note courte). */
int measureDelay()
{
    const double fs = 48000.0;
    // une note de 150 ms puis silence
    const int len = (int) (fs * 3.0);
    juce::AudioBuffer<float> in (2, len);
    in.clear();
    auto note = synth (fs, 0.15);
    for (int c = 0; c < 2; ++c) in.copyFrom (c, 0, note, c, 0, note.getNumSamples());
    const double noteDb = rmsDb (note, 0);

    struct Case { const char* name; std::vector<std::pair<const char*, float>> v; bool init; };
    const Case cases[] = {
        { "delay seul, defauts (mix 25)", {}, false },
        { "delay seul, mix 50", { { "dly_mix", 50.0f } }, false },
        { "delay seul, mix 75", { { "dly_mix", 75.0f } }, false },
        { "delay seul, mix 100", { { "dly_mix", 100.0f } }, false },
        { "rack Init (tout allume), mix 100", { { "dly_mix", 100.0f } }, true },
        { "rack Init, mix 100, duck 10", { { "dly_mix", 100.0f }, { "dly_duck", 10.0f } }, true },
        { "rack Init, mix 100, duck 50", { { "dly_mix", 100.0f }, { "dly_duck", 50.0f } }, true },
        { "rack Init, mix 100, duck 100", { { "dly_mix", 100.0f }, { "dly_duck", 100.0f } }, true },
        { "rack Init, mix 100, Mid-Side focus +70", { { "dly_mix", 100.0f }, { "dly_mode", 2.0f }, { "dly_msFocus", 70.0f } }, true },
        { "rack Init, mix 100, Mid-Side focus 0", { { "dly_mix", 100.0f }, { "dly_mode", 2.0f } }, true },
        { "rack Init, mix 100, Ping-Pong", { { "dly_mix", 100.0f }, { "dly_mode", 1.0f } }, true },
    };
    for (const auto& c : cases)
    {
        ccbtest::RackHost h;
        if (c.init) h.controller.applyPreset (ccb::RackController::initPreset());
        else for (int i = 0; i < ccb::numRackModules; ++i) h.controller.setSlotOn ((RackSlot) i, i == (int) RackSlot::delay);
        for (const auto& [id, v] : c.v) { auto* p = h.state.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); }
        h.engine.prepare (fs, 512);
        auto b = in;
        runRack (h, b);
        // echos : entre 0.3 s et 1.5 s (la note est finie)
        juce::AudioBuffer<float> tail (2, (int) (fs * 1.2));
        for (int ch = 0; ch < 2; ++ch) tail.copyFrom (ch, 0, b, ch, (int) (fs * 0.3), tail.getNumSamples());
        std::printf ("  %-42s echos %+6.1f dB (par rapport a la note), latence %d\n", c.name, rmsDb (tail, 0) - noteDb, h.engine.getLatencySamples());
    }

    // Pendant le jeu : note tenue, Mix 100 % (on n'entend que les echos), selon le Duck
    std::printf ("\n  Pendant le jeu (note tenue, Mix 100 %%) :\n");
    const auto held = synth (fs, 3.0);
    double ref = 0.0;
    for (float duck : { 0.0f, 10.0f, 25.0f, 50.0f, 100.0f })
    {
        ccbtest::RackHost h;
        for (int i = 0; i < ccb::numRackModules; ++i) h.controller.setSlotOn ((RackSlot) i, i == (int) RackSlot::delay);
        for (auto [id, v] : { std::pair<const char*, float> { "dly_mix", 100.0f }, { "dly_duck", duck } })
        { auto* p = h.state.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); }
        h.engine.prepare (fs, 512);
        auto b = held;
        runRack (h, b);
        const double lvl = rmsDb (b, (int) fs);
        if (duck < 0.5f) ref = lvl;
        std::printf ("    Duck %3.0f %% : echos %+5.1f dB par rapport a Duck 0\n", duck, lvl - ref);
    }
    return 0;
}

int runRackEngineTests()
{
    rackFailures = 0;
    std::printf ("\nCCB Tests - Rack (moteur, presets)\n");
    testOrder();
    testRandom();
    testPresets();
    testEngine();
    testLfo();
    std::printf ("[Rack moteur] %d echec%s\n", rackFailures, rackFailures > 1 ? "s" : "");
    return rackFailures;
}
