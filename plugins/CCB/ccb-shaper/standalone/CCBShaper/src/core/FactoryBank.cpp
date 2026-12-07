#include "FactoryBank.h"
#include <cmath>

namespace shaper
{

namespace
{
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    Pattern base (int steps, Rate rate, GridMode grid = GridMode::binary)
    {
        Pattern p;
        p.numSteps = steps;
        p.rate = rate;
        p.grid = grid;
        for (auto& s : p.steps) s = shapes::flat (1.0f);
        return p;
    }

    /** Motif texte : 'X' plein, 'x' accent faible, '.' coupe, '>' decay, '<' montee,
        '^' triangle, '2' / '3' / '4' : ratchet (gate court). */
    Pattern fromText (const char* text, Rate rate, GridMode grid, float gateLen = 0.7f)
    {
        const juce::String t (text);
        Pattern p = base (t.length(), rate, grid);
        for (int i = 0; i < t.length() && i < maxSteps; ++i)
        {
            auto& s = p.steps[(size_t) i];
            switch (t[i])
            {
                case 'X': s = shapes::gate (gateLen, 1.0f); break;
                case 'x': s = shapes::gate (gateLen, 0.7f); break;
                case '.': s = shapes::off(); break;
                case '>': s = shapes::decay (-0.6f, 1.0f); break;
                case '<': s = shapes::rise (0.5f, 0.8f); break;
                case '^': s = shapes::triangle (0.35f, 0.9f); break;
                case '2': s = shapes::gate (0.6f, 0.9f); s.ratchet = 2; break;
                case '3': s = shapes::gate (0.6f, 0.9f); s.ratchet = 3; break;
                case '4': s = shapes::gate (0.6f, 0.9f); s.ratchet = 4; break;
                case '-': s = shapes::flat (1.0f); break;
                default: break;
            }
        }
        return p;
    }

    /** Pompe : un creux par periode (en pas), remontee exponentielle. */
    Pattern pump (int steps, Rate rate, int period, float dip, float recover)
    {
        Pattern p = base (steps, rate);
        for (int i = 0; i < steps; ++i)
        {
            const int k = i % period;
            p.steps[(size_t) i] = shapes::pumpSlice ((float) k / (float) period, (float) (k + 1) / (float) period, dip, recover);
        }
        return p;
    }

    /** Coups qui decroissent jusqu'au coup suivant ('X' fort, 'x' faible). */
    Pattern plucks (const char* hits, Rate rate, GridMode grid, float maxLenSteps)
    {
        const juce::String t (hits);
        const int n = t.length();
        Pattern p = base (n, rate, grid);
        for (auto& s : p.steps) s = shapes::off();
        const float a = std::log (50.0f);
        for (int i = 0; i < n; ++i)
        {
            if (t[i] != 'X' && t[i] != 'x') continue;
            const float lvl = t[i] == 'X' ? 1.0f : 0.7f;
            int gap = 1;
            while (gap < n && t[(i + gap) % n] != 'X' && t[(i + gap) % n] != 'x') ++gap;
            const int len = juce::jmax (1, juce::jmin (gap, (int) maxLenSteps));
            for (int k = 0; k < len; ++k)
            {
                auto& s = p.steps[(size_t) ((i + k) % n)];
                const float y0 = lvl * std::exp (-a * (float) k / (float) len);
                const float y1 = k + 1 == len ? 0.0f : lvl * std::exp (-a * (float) (k + 1) / (float) len);
                s.points = { { 0.0f, y0, juce::jlimit (-1.0f, 1.0f, -a / ((float) len * 7.0f)) }, { 1.0f, y1, 0.0f } };
            }
        }
        return p;
    }

    Pattern named (Pattern p, const juce::String& n) { p.name = n; return p; }
}

const std::vector<FactoryBank::Entry>& FactoryBank::entries()
{
    static const std::vector<Entry> bank = []
    {
        std::vector<Entry> b;
        auto add = [&b] (const juce::String& cat, const juce::String& name, Pattern p)
        {
            p.name = name;
            b.push_back ({ cat, name, p });
        };
        const auto T = GridMode::triplet, B = GridMode::binary, D = GridMode::dotted;

        // --- Pompe (sidechain) ---------------------------------------------------
        add ("Pompe", fr ("Pompe 1/4"),          pump (16, Rate::r1_16, 4, 0.0f, 0.75f));
        add ("Pompe", fr ("Pompe 1/4 douce"),    pump (16, Rate::r1_16, 4, 0.35f, 0.6f));
        add ("Pompe", fr ("Pompe 1/2 lente"),    pump (16, Rate::r1_16, 8, 0.0f, 0.8f));
        add ("Pompe", fr ("Pompe 1/8 nerveuse"), pump (16, Rate::r1_16, 2, 0.1f, 0.85f));

        // --- Gate ------------------------------------------------------------------
        add ("Gate", fr ("Trance gate classique"), fromText ("X.XX.X.XX.XX.X.X", Rate::r1_16, B));
        add ("Gate", fr ("Gate croches"),          fromText ("X.x.X.x.X.x.X.x.", Rate::r1_16, B, 0.9f));
        add ("Gate", fr ("Gate 3-3-2"),            fromText ("X..X..X.X..X..X.", Rate::r1_16, B, 0.8f));
        add ("Gate", fr ("Gate triolet"),          fromText ("X.xX.xX.xXxx", Rate::r1_8, T));
        add ("Gate", fr ("Gate pointé"),           fromText ("XxXxXxXx", Rate::r1_16, D, 0.6f));

        // --- Pluck / chill ---------------------------------------------------------
        add ("Pluck", fr ("Pluck 3-3-2"),          plucks ("X..x..X.X..x..x.", Rate::r1_16, B, 3));
        add ("Pluck", fr ("Pluck croches"),        plucks ("X.x.X.x.X.x.X.x.", Rate::r1_16, B, 2));
        add ("Pluck", fr ("Chill haché"),          plucks ("X..x.x..X..x..x.", Rate::r1_16, B, 2));
        add ("Pluck", fr ("Pluck triolet"),        plucks ("X.xX.xX.xX.x", Rate::r1_8, T, 2));

        // --- Broken / stutter / glitch ---------------------------------------------
        add ("Broken",  fr ("Broken 1"),           fromText ("X.>.<X.x.X>..<X.", Rate::r1_16, B, 0.5f));
        add ("Broken",  fr ("Broken 2"),           fromText ("X..x.>X..<X.x.2.", Rate::r1_16, B, 0.45f));
        add ("Stutter", fr ("Stutter fin de mesure"), fromText ("X.x.X.x.X.x.2244", Rate::r1_16, B, 0.65f));
        add ("Stutter", fr ("Stutter triolet"),    fromText ("X.xX.xX.x233", Rate::r1_8, T, 0.65f));
        add ("Glitch",  fr ("Glitch 1"),           fromText ("X^.2x>.^X.4<x^.2", Rate::r1_16, B, 0.3f));

        // --- Formes --------------------------------------------------------------
        add ("Formes", fr ("Tremolo 1/16"),        fromText ("^^^^^^^^^^^^^^^^", Rate::r1_16, B));
        add ("Formes", fr ("Rampes 1/4"),          fromText ("<<<<", Rate::r1_4, B));
        add ("Formes", fr ("Decays 1/4"),          fromText (">>>>", Rate::r1_4, B));

        // --- Neutre ----------------------------------------------------------------
        add ("Neutre", fr ("Vide (100 %)"),        base (16, Rate::r1_16, B));
        return b;
    }();
    return bank;
}

Pattern FactoryBank::defaultEdit()
{
    return entries().front().pattern;
}

Pattern FactoryBank::empty()
{
    return named (base (16, Rate::r1_16, GridMode::binary), {});
}

} // namespace shaper
