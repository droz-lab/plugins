#include "GranularParams.h"

namespace ccb::granular
{

namespace
{
    constexpr int bits (std::initializer_list<int> intervals)
    {
        int m = 0;
        for (int i : intervals)
            m |= 1 << i;
        return m;
    }

    juce::String pct (float v) { return juce::String (juce::roundToInt (v)) + " %"; }

    juce::String msText (float ms)
    {
        return ms < 1000.0f ? juce::String (juce::roundToInt (ms)) + " ms"
                            : juce::String (ms / 1000.0f, 2) + " s";
    }

    juce::NormalisableRange<float> skewed (float lo, float hi, float centre, float step = 0.0f)
    {
        juce::NormalisableRange<float> r (lo, hi, step);
        r.setSkewForCentre (centre);
        return r;
    }

    using Float = juce::AudioParameterFloat;
    using Bool = juce::AudioParameterBool;
    using Choice = juce::AudioParameterChoice;
    using Int = juce::AudioParameterInt;
    using FloatAttr = juce::AudioParameterFloatAttributes;
}

const std::array<ScaleDef, 17>& scales()
{
    static const std::array<ScaleDef, 17> list { {
        { "Chromatique",        0xfff },
        { "Majeure",            bits ({ 0, 2, 4, 5, 7, 9, 11 }) },
        { "Mineure",            bits ({ 0, 2, 3, 5, 7, 8, 10 }) },
        { "Dorien",             bits ({ 0, 2, 3, 5, 7, 9, 10 }) },
        { "Phrygien",           bits ({ 0, 1, 3, 5, 7, 8, 10 }) },
        { "Lydien",             bits ({ 0, 2, 4, 6, 7, 9, 11 }) },
        { "Mixolydien",         bits ({ 0, 2, 4, 5, 7, 9, 10 }) },
        { "Mineure harmonique", bits ({ 0, 2, 3, 5, 7, 8, 11 }) },
        { "Penta majeure",      bits ({ 0, 2, 4, 7, 9 }) },
        { "Penta mineure",      bits ({ 0, 3, 5, 7, 10 }) },
        { "Blues",              bits ({ 0, 3, 5, 6, 7, 10 }) },
        { "Par tons",           bits ({ 0, 2, 4, 6, 8, 10 }) },
        { "Accord majeur",      bits ({ 0, 4, 7 }) },
        { "Accord mineur",      bits ({ 0, 3, 7 }) },
        { "Quintes",            bits ({ 0, 7 }) },
        { "Octaves",            bits ({ 0 }) },
        { "Perso",              0 },
    } };
    return list;
}

const std::array<Division, 10>& divisions()
{
    static const std::array<Division, 10> d { {
        { "1/64", 1.0 / 16.0 }, { "1/32", 1.0 / 8.0 }, { "1/16 T", 1.0 / 6.0 }, { "1/16", 0.25 }, { "1/8 T", 1.0 / 3.0 },
        { "1/8", 0.5 }, { "1/4 T", 2.0 / 3.0 }, { "1/4", 1.0 }, { "1/2", 2.0 }, { "1 mes", 4.0 } } };
    return d;
}

const std::array<Division, 8>& gridDivisions()
{
    static const std::array<Division, 8> d { {
        { "1 mes", 4.0 }, { "1/2", 2.0 }, { "1/4", 1.0 }, { "1/8", 0.5 }, { "1/16", 0.25 }, { "1/32", 0.125 },
        { "1/8 T", 1.0 / 3.0 }, { "1/16 T", 1.0 / 6.0 } } };
    return d;
}

juce::StringArray scaleNames()
{
    juce::StringArray s;
    for (auto& d : scales())
        s.add (juce::CharPointer_UTF8 (d.name));
    return s;
}

juce::StringArray noteNames()
{
    return { "Do", "Do#", juce::CharPointer_UTF8 ("R\xc3\xa9"), juce::CharPointer_UTF8 ("R\xc3\xa9#"),
             "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
}

int effectiveScaleMask (int scaleType, int persoMask) noexcept
{
    const auto& list = scales();
    scaleType = juce::jlimit (0, (int) list.size() - 1, scaleType);
    const int m = scaleType == (int) list.size() - 1 ? persoMask : list[(size_t) scaleType].mask;
    return (m & 0xfff) | 1;   // la tonique est toujours la
}

float quantizeToScale (float midiNote, int root, int mask) noexcept
{
    mask = (mask & 0xfff) | 1;
    const int centre = (int) std::floor (midiNote + 0.5f);
    float best = (float) centre;
    float bestDist = 1.0e9f;
    for (int d = -12; d <= 12; ++d)
    {
        const int n = centre + d;
        const int degree = ((n - root) % 12 + 12) % 12;
        if ((mask >> degree) & 1)
        {
            const float dist = std::abs ((float) n - midiNote);
            if (dist < bestDist) { bestDist = dist; best = (float) n; }
        }
    }
    return best;
}

void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    // --- Jeu ------------------------------------------------------------------
    layout.add (std::make_unique<Choice> (juce::ParameterID { ids::playMode, 1 }, "Play Mode",
                                          juce::StringArray { "Poly", "Mono", "Legato" }, 0));
    layout.add (std::make_unique<Int> (juce::ParameterID { ids::voices, 1 }, "Voices", 1, maxVoices, 8));
    layout.add (std::make_unique<Float> (juce::ParameterID { ids::glide, 1 }, "Glide", skewed (0.0f, 2000.0f, 150.0f), 0.0f,
                                         FloatAttr().withStringFromValueFunction ([] (float v, int) { return msText (v); })));
    layout.add (std::make_unique<Float> (juce::ParameterID { ids::master, 1 }, "Master",
                                         juce::NormalisableRange<float> (-60.0f, 6.0f, 0.1f), 0.0f,
                                         FloatAttr().withLabel ("dB")));

    // --- Enveloppe ------------------------------------------------------------
    const auto timeAttr = FloatAttr().withStringFromValueFunction ([] (float v, int) { return msText (v); });
    layout.add (std::make_unique<Float> (juce::ParameterID { ids::envAttack, 1 }, "Attack", skewed (0.0f, 8000.0f, 500.0f), 0.0f, timeAttr));
    layout.add (std::make_unique<Float> (juce::ParameterID { ids::envHold, 1 }, "Hold", skewed (0.0f, 8000.0f, 500.0f), 0.0f, timeAttr));
    layout.add (std::make_unique<Float> (juce::ParameterID { ids::envDecay, 1 }, "Decay", skewed (1.0f, 8000.0f, 600.0f), 450.0f, timeAttr));
    layout.add (std::make_unique<Float> (juce::ParameterID { ids::envSustain, 1 }, "Sustain",
                                         juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
                                         FloatAttr().withStringFromValueFunction ([] (float v, int) { return pct (v); })));
    layout.add (std::make_unique<Float> (juce::ParameterID { ids::envRelease, 1 }, "Release", skewed (1.0f, 8000.0f, 800.0f), 1200.0f, timeAttr));
    const auto curveAttr = FloatAttr().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2); });
    layout.add (std::make_unique<Float> (juce::ParameterID { ids::envCurveA, 1 }, "Attack Curve", juce::NormalisableRange<float> (-1.0f, 1.0f), -0.3f, curveAttr));
    layout.add (std::make_unique<Float> (juce::ParameterID { ids::envCurveD, 1 }, "Decay Curve", juce::NormalisableRange<float> (-1.0f, 1.0f), 0.5f, curveAttr));
    layout.add (std::make_unique<Float> (juce::ParameterID { ids::envCurveR, 1 }, "Release Curve", juce::NormalisableRange<float> (-1.0f, 1.0f), 0.5f, curveAttr));

    // --- Gamme ----------------------------------------------------------------
    layout.add (std::make_unique<Choice> (juce::ParameterID { ids::scaleRoot, 1 }, "Scale Root", noteNames(), 0));
    layout.add (std::make_unique<Choice> (juce::ParameterID { ids::scaleType, 1 }, "Scale", scaleNames(), 0));
    layout.add (std::make_unique<Int> (juce::ParameterID { ids::scaleMask, 1 }, "Scale Notes", 1, 0xfff, 0xfff,
                                       juce::AudioParameterIntAttributes().withAutomatable (false)));

    // --- Lanes ----------------------------------------------------------------
    for (int i = 0; i < numLanes; ++i)
    {
        const auto id = [i] (const char* s) { return juce::ParameterID { ids::lane (i, s), 1 }; };
        const auto nm = [i] (const char* s) { return "L" + juce::String (i + 1) + " " + s; };
        const auto pctAttr = FloatAttr().withStringFromValueFunction ([] (float v, int) { return pct (v); });

        layout.add (std::make_unique<Int> (id (ids::tuneSt), nm ("Tune"), -24, 24, 0,
                                           juce::AudioParameterIntAttributes().withLabel ("st")));
        layout.add (std::make_unique<Int> (id (ids::tuneCt), nm ("Fine"), -100, 100, 0,
                                           juce::AudioParameterIntAttributes().withLabel ("ct")));
        layout.add (std::make_unique<Bool> (id (ids::key), nm ("Key"), true));
        layout.add (std::make_unique<Float> (id (ids::volume), nm ("Volume"),
                                             juce::NormalisableRange<float> (-60.0f, 6.0f, 0.1f, 2.5f), -3.0f,
                                             FloatAttr().withStringFromValueFunction ([] (float v, int)
                                                 { return v <= -59.9f ? juce::String (juce::CharPointer_UTF8 ("-\xe2\x88\x9e dB"))
                                                                      : juce::String (v, 1) + " dB"; })));
        layout.add (std::make_unique<Float> (id (ids::pan), nm ("Pan"), juce::NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
                                             FloatAttr().withStringFromValueFunction ([] (float v, int)
                                                 { const int p = juce::roundToInt (v * 100.0f);
                                                   return p == 0 ? juce::String ("C") : (p < 0 ? "L" + juce::String (-p) : "R" + juce::String (p)); })));
        layout.add (std::make_unique<Bool> (id (ids::mute), nm ("Mute"), false));
        layout.add (std::make_unique<Bool> (id (ids::solo), nm ("Solo"), false));

        layout.add (std::make_unique<Float> (id (ids::position), nm ("Position"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 25.0f, pctAttr));
        layout.add (std::make_unique<Float> (id (ids::scan), nm ("Scan"), juce::NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
                                             FloatAttr().withStringFromValueFunction ([] (float v, int)
                                                 { const float s = scanSpeed (v);
                                                   if (std::abs (s) < 1.0e-6f) return juce::String (juce::CharPointer_UTF8 ("Arr\xc3\xaat"));
                                                   return (s < 0 ? "-x" : "+x") + juce::String (std::abs (s), 2); })));
        layout.add (std::make_unique<Float> (id (ids::spray), nm ("Spray"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pctAttr));
        layout.add (std::make_unique<Float> (id (ids::size), nm ("Size"), skewed (1.0f, 2000.0f, 120.0f), 120.0f,
                                             FloatAttr().withStringFromValueFunction ([] (float v, int) { return msText (v); })));
        layout.add (std::make_unique<Float> (id (ids::density), nm ("Density"), skewed (0.5f, 200.0f, 15.0f), 15.0f,
                                             FloatAttr().withStringFromValueFunction ([] (float v, int)
                                                 { return juce::String (v, v < 10.0f ? 1 : 0) + "/s"; })));
        layout.add (std::make_unique<Bool> (id (ids::cloud), nm ("Cloud"), true));
        layout.add (std::make_unique<Choice> (id (ids::window), nm ("Window"),
                                              juce::StringArray { "Hann", "Gauss", "Triangle",
                                                                  juce::CharPointer_UTF8 ("Trap\xc3\xa8ze"), "Percu" }, 0));
        layout.add (std::make_unique<Float> (id (ids::shape), nm ("Shape"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pctAttr));
        layout.add (std::make_unique<Int> (id (ids::pitch), nm ("Pitch"), -24, 24, 0,
                                           juce::AudioParameterIntAttributes().withLabel ("st")));
        layout.add (std::make_unique<Float> (id (ids::random), nm ("Random"), skewed (0.0f, 1200.0f, 150.0f, 1.0f), 0.0f,
                                             FloatAttr().withStringFromValueFunction ([] (float v, int)
                                                 { return juce::String (juce::CharPointer_UTF8 ("\xc2\xb1 ")) + juce::String (juce::roundToInt (v)) + " ct"; })));
        layout.add (std::make_unique<Bool> (id (ids::quant), nm ("Quantize"), false));
        layout.add (std::make_unique<Float> (id (ids::octave), nm ("Octave"), juce::NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
                                             FloatAttr().withStringFromValueFunction ([] (float v, int)
                                                 { const float p = octaveProbability (v);
                                                   if (p <= 0.0f) return juce::String (juce::CharPointer_UTF8 ("\xe2\x80\x94"));
                                                   return (v < 0 ? "-8ve " : "+8ve ") + juce::String (juce::roundToInt (p * 100.0f)) + " %"; })));
        layout.add (std::make_unique<Float> (id (ids::reverse), nm ("Reverse"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pctAttr));
        layout.add (std::make_unique<Float> (id (ids::spread), nm ("Spread"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f, pctAttr));
        layout.add (std::make_unique<Bool> (id (ids::freeze), nm ("Freeze"), false));

        // --- v2 ---
        juce::StringArray divNames;
        for (auto& d : divisions()) divNames.add (d.name);
        layout.add (std::make_unique<Bool> (id (ids::sync), nm ("Sync"), false));
        layout.add (std::make_unique<Choice> (id (ids::sizeDiv), nm ("Size Sync"), divNames, 3));
        layout.add (std::make_unique<Choice> (id (ids::densDiv), nm ("Density Sync"), divNames, 3));
        layout.add (std::make_unique<Float> (id (ids::zoneStart), nm ("Zone Start"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 0.0f, pctAttr));
        layout.add (std::make_unique<Float> (id (ids::zoneEnd), nm ("Zone End"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 100.0f, pctAttr));
        layout.add (std::make_unique<Float> (id (ids::colorDose), nm ("Colour Dose"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pctAttr));
        layout.add (std::make_unique<Float> (id (ids::colorInt), nm ("Colour Intensity"),
                                             juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pctAttr));
        layout.add (std::make_unique<Bool> (id (ids::colorTape), nm ("Colour Tape"), true));
        layout.add (std::make_unique<Bool> (id (ids::colorCrush), nm ("Colour Crush"), false));
        layout.add (std::make_unique<Bool> (id (ids::colorDrive), nm ("Colour Drive"), false));
        layout.add (std::make_unique<Bool> (id (ids::colorFilter), nm ("Colour Filter"), true));

        // --- v3 ---
        juce::StringArray gridNames;
        for (auto& d : gridDivisions()) gridNames.add (d.name);
        layout.add (std::make_unique<Bool> (id (ids::warp), nm ("Warp"), false));
        layout.add (std::make_unique<Choice> (id (ids::warpMode), nm ("Warp Mode"),
                                              juce::StringArray { "Beats", "Tones", "Texture", "Complex" }, 2));
        layout.add (std::make_unique<Float> (id (ids::bpm), nm ("Sample BPM"), juce::NormalisableRange<float> (40.0f, 300.0f, 0.01f), 120.0f,
                                             FloatAttr().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " BPM"; })));
        layout.add (std::make_unique<Choice> (id (ids::grid), nm ("Grid"), gridNames, 4,
                                              juce::AudioParameterChoiceAttributes().withAutomatable (false)));

        // --- Retours du premier essai ---
        const auto hzAttr = FloatAttr().withStringFromValueFunction ([] (float v, int)
            { return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz"; });
        layout.add (std::make_unique<Float> (id (ids::lowCut), nm ("Low Cut"), skewed (20.0f, 20000.0f, 640.0f), 20.0f, hzAttr));
        layout.add (std::make_unique<Float> (id (ids::highCut), nm ("High Cut"), skewed (20.0f, 20000.0f, 640.0f), 20000.0f, hzAttr));
        layout.add (std::make_unique<Bool> (id (ids::fold), nm ("Folded"), false,
                                            juce::AudioParameterBoolAttributes().withAutomatable (false)));
        layout.add (std::make_unique<Float> (id (ids::tonal), nm ("Tonal"), juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
                                             FloatAttr().withStringFromValueFunction ([] (float v, int)
                                                 { const int p = juce::roundToInt (v);
                                                   if (p == 0) return juce::String ("Original");
                                                   return p > 0 ? "Tonal " + juce::String (p) + " %" : "Attaques " + juce::String (-p) + " %"; })));
        layout.add (std::make_unique<Float> (id (ids::trim), nm ("Trim"), juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f,
                                             FloatAttr().withStringFromValueFunction ([] (float v, int)
                                                 { return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB"; })));
    }
}

} // namespace ccb::granular
