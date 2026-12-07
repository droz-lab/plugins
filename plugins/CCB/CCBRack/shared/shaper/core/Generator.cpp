#include "Generator.h"
#include <algorithm>
#include <cmath>

namespace shaper
{

namespace
{
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    float lerp (float a, float b, float t) { return a + (b - a) * t; }
    float rnd (juce::Random& r, float lo, float hi) { return lo + r.nextFloat() * (hi - lo); }
    bool chance (juce::Random& r, float p) { return r.nextFloat() < p; }

    bool nearInt (double v) { return std::abs (v - std::round (v)) < 1.0e-6; }

    /** Poids metrique d'un pas : 1 = debut de mesure, 0.8 = temps, 0.6 = demi-temps, 0.4 = le reste. */
    float metricWeight (const Pattern& p, int i)
    {
        const double beat = i * p.stepBeats();
        if (nearInt (beat / 4.0)) return 1.0f;
        if (nearInt (beat))       return 0.8f;
        if (nearInt (beat * 2.0)) return 0.6f;
        return 0.4f;
    }

    int stepsFor (const Pattern& p, double beats)
    {
        return juce::jmax (1, (int) std::round (beats / p.stepBeats()));
    }

    /** Rythme euclidien : k coups repartis au mieux sur n pas, decale de rot. */
    std::vector<bool> euclid (int k, int n, int rot)
    {
        std::vector<bool> v ((size_t) n, false);
        k = juce::jlimit (0, n, k);
        for (int i = 0; i < n; ++i)
            v[(size_t) ((i + rot) % n)] = ((i * k) % n) < k;
        return v;
    }

    int hitsFor (int n, float density, float lo, float hi)
    {
        return juce::jlimit (1, n, (int) std::round (lerp (lo, hi, density) * (float) n));
    }

    Generator::Cell offCell (float level = 0.85f)
    {
        Generator::Cell c;
        c.on = false;
        c.level = level;
        c.shape = shapes::flat (1.0f);
        return c;
    }

    Generator::Cell cellFrom (const Step& raw)
    {
        return Generator::decompose (raw);
    }

    /** Descente exponentielle de "level" a ~2 % sur "len" pas, a partir du pas start.
        Chaque pas recoit un segment exact (la courbure reproduit l'exponentielle). */
    void decaySpan (std::vector<Generator::Cell>& cells, int start, int len, float level, int n)
    {
        len = juce::jmax (1, len);
        const float a = std::log (1.0f / 0.02f);           // ~3.9
        for (int k = 0; k < len; ++k)
        {
            const int idx = (start + k) % n;
            const float y0 = level * std::exp (-a * (float) k / (float) len);
            const float y1 = level * std::exp (-a * (float) (k + 1) / (float) len);
            Step s;
            s.points = { { 0.0f, y0, juce::jlimit (-1.0f, 1.0f, -a / ((float) len * 7.0f)) },
                         { 1.0f, k + 1 == len ? 0.0f : y1, 0.0f } };
            cells[(size_t) idx] = cellFrom (s);
        }
    }

    int pickRatchet (juce::Random& r, GridMode g)
    {
        const auto allowed = Generator::allowedRatchets (g);
        return allowed[(size_t) r.nextInt ((int) allowed.size())];
    }
}

//==============================================================================
juce::StringArray Generator::styleNames()
{
    return { "Pompe", "Gate", "Pluck", "Broken", "Stutter", "Glitch", "Euclide" };
}

juce::String Generator::styleDescription (Style s)
{
    switch (s)
    {
        case Style::pump:    return fr ("Pompe : creux sur les temps et remontée courbe, façon sidechain.");
        case Style::gate:    return fr ("Gate : découpe carrée façon trance gate, accents sur les temps.");
        case Style::pluck:   return fr ("Pluck : attaques franches et queues exponentielles jusqu'au coup suivant.");
        case Style::broken:  return fr ("Broken : rythmes syncopés façon broken beat, montées vers certains coups.");
        case Style::stutter: return fr ("Stutter : découpe régulière avec des rafales de ratchets en fin de phrase.");
        case Style::glitch:  return fr ("Glitch : petits motifs hachés répétés avec mutations, ratchets et formes courtes.");
        case Style::euclid:  return fr ("Euclide : coups répartis au mieux (rythmes euclidiens), une seule forme.");
    }
    return {};
}

std::vector<int> Generator::allowedRatchets (GridMode g)
{
    // Binaire : x3 donnerait des triolets. Triolet et pointe : x2 et x3 restent dans la famille.
    if (g == GridMode::binary) return { 2, 4 };
    return { 2, 3 };
}

Generator::Cell Generator::decompose (const Step& st)
{
    Cell c;
    c.on = st.isOn();
    c.level = st.peak();
    c.ratchet = st.ratchet;
    c.shape = st;
    c.shape.locked = false;
    c.shape.ratchet = 1;
    if (c.on) c.shape.setPeak (1.0f);
    else      c.shape = shapes::flat (1.0f), c.level = 0.85f;
    return c;
}

Step Generator::compose (const Cell& c)
{
    Step s = c.on ? c.shape : shapes::off();
    if (c.on) s.setPeak (juce::jlimit (0.02f, 1.0f, c.level));
    s.ratchet = juce::jlimit (1, 4, c.ratchet);
    s.locked = false;
    s.sanitise();
    return s;
}

//==============================================================================
std::vector<Generator::Cell> Generator::propose (const Pattern& p, Style style, float density, juce::Random& r)
{
    const int n = p.numSteps;
    density = juce::jlimit (0.0f, 1.0f, density);
    std::vector<Cell> cells ((size_t) n, offCell());

    auto accentLevel = [&] (int i)
    {
        const float w = metricWeight (p, i);
        return w >= 0.99f ? 1.0f : w >= 0.79f ? rnd (r, 0.85f, 0.95f) : rnd (r, 0.6f, 0.85f);
    };

    switch (style)
    {
        case Style::pump:
        {
            const double periodBeats = density < 0.25f ? 2.0 : density < 0.7f ? 1.0 : 0.5;
            const int period = juce::jmin (n, stepsFor (p, periodBeats));
            const float dip = chance (r, 0.6f) ? 0.0f : rnd (r, 0.05f, 0.25f);
            const float recover = rnd (r, 0.45f, 0.9f);
            for (int start = 0; start < n; start += period)
                for (int k = 0; k < period && start + k < n; ++k)
                    cells[(size_t) (start + k)] = cellFrom (shapes::pumpSlice ((float) k / (float) period,
                                                                               (float) (k + 1) / (float) period, dip, recover));
            // Fin de phrase : petite double pompe a forte densite
            if (density > 0.8f && period >= 2 && n >= 2 * period && chance (r, 0.5f))
                for (int k = n - period; k < n; ++k)
                    cells[(size_t) k].ratchet = 2;
            break;
        }

        case Style::gate:
        {
            const int k = hitsFor (n, density, 0.3f, 0.9f);
            const int rot = chance (r, 0.7f) ? 0 : r.nextInt (n);
            const auto hits = euclid (k, n, rot);
            const float len = std::array<float, 3> { 0.5f, 0.7f, 0.9f }[(size_t) r.nextInt (3)];
            for (int i = 0; i < n; ++i)
            {
                Cell c;
                c.on = hits[(size_t) i];
                c.level = accentLevel (i);
                c.shape = shapes::gate (chance (r, 0.2f) ? rnd (r, 0.3f, 1.0f) : len);
                if (c.on && metricWeight (p, i) <= 0.6f && chance (r, 0.12f * density))
                    c.ratchet = pickRatchet (r, p.grid);
                cells[(size_t) i] = c;
            }
            break;
        }

        case Style::pluck:
        {
            const int k = hitsFor (n, density, 0.15f, 0.6f);
            auto hits = euclid (k, n, chance (r, 0.6f) ? 0 : r.nextInt (n));
            hits[0] = true;
            const int maxLen = juce::jmax (1, stepsFor (p, lerp (2.0f, 0.5f, density)));
            for (int i = 0; i < n; ++i)
            {
                if (! hits[(size_t) i]) continue;
                int gap = 1;
                while (gap < n && ! hits[(size_t) ((i + gap) % n)]) ++gap;
                decaySpan (cells, i, juce::jmin (gap, maxLen), accentLevel (i), n);
            }
            break;
        }

        case Style::broken:
        {
            const int k = hitsFor (n, density, 0.25f, 0.55f);
            std::vector<bool> hits ((size_t) n, false);
            hits[0] = true;
            int placed = 1, guard = 0;
            while (placed < k && guard++ < 1000)
            {
                const int i = r.nextInt (n);
                if (hits[(size_t) i]) continue;
                // Favorise les contretemps, evite les longues suites de coups
                const float w = 1.25f - metricWeight (p, i);
                int run = 0;
                for (int d = -3; d <= 3; ++d) if (d != 0 && hits[(size_t) ((i + d + n) % n)]) ++run;
                if (run >= 3 || r.nextFloat() > w * w) continue;
                hits[(size_t) i] = true;
                ++placed;
            }
            for (int i = 0; i < n; ++i)
            {
                if (! hits[(size_t) i]) continue;
                const float lvl = i == 0 ? 1.0f : rnd (r, 0.55f, 1.0f);
                const int choice = r.nextInt (3);
                if (choice == 0)
                {
                    int gap = 1;
                    while (gap < n && ! hits[(size_t) ((i + gap) % n)]) ++gap;
                    decaySpan (cells, i, juce::jmin (gap, 2), lvl, n);
                }
                else
                {
                    Cell c;
                    c.level = lvl;
                    c.shape = shapes::gate (choice == 1 ? 0.5f : 0.3f);
                    if (chance (r, 0.12f)) c.ratchet = pickRatchet (r, p.grid);
                    cells[(size_t) i] = c;
                }
            }
            // Montee vers certains coups
            for (int i = 0; i < n; ++i)
            {
                const int next = (i + 1) % n;
                if (! hits[(size_t) i] && hits[(size_t) next] && ! cells[(size_t) i].on && chance (r, 0.3f))
                {
                    Cell c;
                    c.level = rnd (r, 0.4f, 0.8f);
                    c.shape = shapes::rise (0.5f);
                    cells[(size_t) i] = c;
                }
            }
            break;
        }

        case Style::stutter:
        {
            const int k = hitsFor (n, density, 0.5f, 0.9f);
            const auto hits = euclid (k, n, 0);
            for (int i = 0; i < n; ++i)
            {
                Cell c;
                c.on = hits[(size_t) i];
                c.level = accentLevel (i);
                c.shape = shapes::gate (0.65f);
                cells[(size_t) i] = c;
            }
            const auto allowed = allowedRatchets (p.grid);
            const int bursts = 1 + (int) std::round (density * 2.0f);
            const int beat = juce::jmax (1, stepsFor (p, 1.0));
            for (int b = 0; b < bursts; ++b)
            {
                const int len = juce::jmin (n, juce::jmax (1, chance (r, 0.5f) ? beat : beat / 2));
                // Fin de phrase de preference (derniere mesure / dernier temps)
                const int slots = juce::jmax (1, n / len);
                const int slot = b == 0 ? slots - 1 : juce::jmax (0, slots - 1 - r.nextInt (juce::jmax (1, slots / 2 + 1)));
                const int start = slot * len;
                for (int j = 0; j < len && start + j < n; ++j)
                {
                    Cell c;
                    c.level = 1.0f - 0.08f * (float) j;
                    c.shape = shapes::gate (0.75f);
                    c.ratchet = allowed[(size_t) juce::jmin ((int) allowed.size() - 1, j * (int) allowed.size() / juce::jmax (1, len - 1))];
                    cells[(size_t) (start + j)] = c;
                }
                if (start > 0 && chance (r, 0.5f))
                    cells[(size_t) (start - 1)].on = false;
            }
            break;
        }

        case Style::glitch:
        {
            // Petit motif repete avec mutations : hache mais musical
            const int motif = juce::jlimit (1, n, stepsFor (p, chance (r, 0.5f) ? 1.0 : 2.0));
            std::vector<Cell> m ((size_t) motif);
            auto randomCell = [&] (int i)
            {
                Cell c;
                c.on = i == 0 || chance (r, lerp (0.35f, 0.85f, density));
                c.level = rnd (r, 0.45f, 1.0f);
                switch (r.nextInt (4))
                {
                    case 0:  c.shape = shapes::gate (rnd (r, 0.12f, 0.4f)); break;
                    case 1:  c.shape = shapes::triangle (rnd (r, 0.1f, 0.9f)); break;
                    case 2:  c.shape = shapes::decay (-0.85f); break;
                    default: c.shape = shapes::rise (0.6f); break;
                }
                if (chance (r, 0.3f)) c.ratchet = pickRatchet (r, p.grid);
                return c;
            };
            for (int i = 0; i < motif; ++i) m[(size_t) i] = randomCell (i);
            for (int i = 0; i < n; ++i)
                cells[(size_t) i] = (i >= motif && chance (r, 0.25f)) ? randomCell (i) : m[(size_t) (i % motif)];
            break;
        }

        case Style::euclid:
        {
            const int k = hitsFor (n, density, 0.2f, 0.75f);
            const auto hits = euclid (k, n, r.nextInt (n));
            Step shape;
            switch (r.nextInt (4))
            {
                case 0:  shape = shapes::gate (0.5f); break;
                case 1:  shape = shapes::gate (0.25f); break;
                case 2:  shape = shapes::decay (-0.6f); break;
                default: shape = shapes::triangle (0.3f); break;
            }
            bool first = true;
            for (int i = 0; i < n; ++i)
            {
                Cell c;
                c.on = hits[(size_t) i];
                c.level = c.on && first ? 1.0f : 0.8f;
                if (c.on) first = false;
                c.shape = shape;
                cells[(size_t) i] = c;
            }
            break;
        }
    }

    // Les pas eteints gardent une forme candidate (utile quand le rythme est verrouille)
    for (auto& c : cells)
    {
        if (! c.on && c.level < 0.05f) c.level = 0.85f;
        if (c.shape.peak() < 0.001f) c.shape = shapes::flat (1.0f);
        if (c.ratchet > 1)
        {
            const auto allowed = allowedRatchets (p.grid);
            if (std::find (allowed.begin(), allowed.end(), c.ratchet) == allowed.end())
                c.ratchet = allowed.front();
        }
    }
    return cells;
}

//==============================================================================
Pattern Generator::generate (const Pattern& current, const Settings& s, juce::Random& r)
{
    Pattern out = current;
    const int n = current.numSteps;
    const auto prop = propose (current, s.style, s.density, r);
    const float chaos = juce::jlimit (0.0f, 1.0f, s.chaos);

    auto apply = [&] (int i)
    {
        const auto& old = current.steps[(size_t) i];
        const auto cur = decompose (old);
        const auto& pr = prop[(size_t) i];
        Cell c;
        c.on      = s.lockRhythm ? cur.on : pr.on;
        c.level   = (s.lockLevel && cur.on) ? cur.level : pr.level;
        c.shape   = (s.lockShape && cur.on) ? cur.shape : pr.shape;
        c.ratchet = s.lockRatchet ? cur.ratchet : pr.ratchet;
        auto st = compose (c);
        st.locked = false;
        out.steps[(size_t) i] = st;
    };

    std::vector<int> candidates;
    for (int i = 0; i < n; ++i)
        if (! current.steps[(size_t) i].locked)
            candidates.push_back (i);
    if (candidates.empty())
        return out;

    bool changed = false;
    for (int i : candidates)
    {
        if (chaos >= 0.999f || r.nextFloat() < chaos)
        {
            apply (i);
            changed = changed || out.steps[(size_t) i] != current.steps[(size_t) i];
        }
    }

    // Chaos faible : au moins une petite variation
    if (! changed && chaos > 0.0f)
        for (int tries = 0; tries < 8 && ! changed; ++tries)
        {
            const int i = candidates[(size_t) r.nextInt ((int) candidates.size())];
            apply (i);
            changed = out.steps[(size_t) i] != current.steps[(size_t) i];
        }

    out.name = styleNames()[(int) s.style];
    return out;
}

} // namespace shaper
