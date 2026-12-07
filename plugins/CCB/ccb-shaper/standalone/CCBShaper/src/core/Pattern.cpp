#include "Pattern.h"
#include <algorithm>
#include <cmath>

namespace shaper
{

juce::String rateName (Rate r)
{
    static const char* names[] = { "1/32", "1/16", "1/8", "1/4", "1/2", "1/1" };
    return names[juce::jlimit (0, numRates - 1, (int) r)];
}

juce::String gridName (GridMode g)
{
    switch (g)
    {
        case GridMode::triplet: return "TRIOLET";
        case GridMode::dotted:  return juce::String::fromUTF8 ("POINTÉ");
        case GridMode::binary:  break;
    }
    return "BINAIRE";
}

float applyCurve (float t, float curve) noexcept
{
    t = juce::jlimit (0.0f, 1.0f, t);
    curve = juce::jlimit (-1.0f, 1.0f, curve);
    if (std::abs (curve) < 1.0e-4f)
        return t;
    // Exponentielle normalisee : symetrique pour +/- curve, douce pres de 0.
    const float k = curve * 7.0f;
    return (std::exp (k * t) - 1.0f) / (std::exp (k) - 1.0f);
}

//==============================================================================
float Step::evaluateBase (float x) const noexcept
{
    const auto n = points.size();
    if (n == 0) return 0.0f;
    if (x <= points.front().x) return points.front().y;
    if (x >= points.back().x)  return points.back().y;

    // Peu de points : recherche lineaire (le dernier point d'un x egal gagne : marches verticales)
    size_t i = 0;
    while (i + 1 < n && points[i + 1].x <= x)
        ++i;
    if (i + 1 >= n) return points.back().y;
    const auto& a = points[i];
    const auto& b = points[i + 1];
    const float w = b.x - a.x;
    if (w <= 1.0e-6f) return b.y;
    const float t = applyCurve ((x - a.x) / w, a.curve);
    return a.y + (b.y - a.y) * t;
}

float Step::evaluate (float x) const noexcept
{
    if (ratchet <= 1)
        return evaluateBase (x);
    const float u = x * (float) ratchet;
    return evaluateBase (u - std::floor (u));
}

float Step::peak() const noexcept
{
    float p = 0.0f;
    for (const auto& pt : points)
        p = std::max (p, pt.y);
    return p;
}

void Step::sanitise()
{
    for (auto& p : points)
    {
        p.x = juce::jlimit (0.0f, 1.0f, p.x);
        p.y = juce::jlimit (0.0f, 1.0f, p.y);
        p.curve = juce::jlimit (-1.0f, 1.0f, p.curve);
    }
    std::stable_sort (points.begin(), points.end(), [] (const ShapePoint& a, const ShapePoint& b) { return a.x < b.x; });
    if (points.empty())
        points = { { 0.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f } };
    if (points.front().x > 0.0f)
        points.insert (points.begin(), { 0.0f, points.front().y, 0.0f });
    if (points.back().x < 1.0f)
        points.push_back ({ 1.0f, points.back().y, 0.0f });
    if (points.size() < 2)
        points.push_back ({ 1.0f, points.front().y, 0.0f });
    if ((int) points.size() > maxPointsPerStep)
        points.resize ((size_t) maxPointsPerStep), points.back().x = 1.0f;
    ratchet = juce::jlimit (1, 4, ratchet);
}

void Step::setPeak (float newPeak)
{
    newPeak = juce::jlimit (0.0f, 1.0f, newPeak);
    const float p = peak();
    if (p <= 1.0e-4f)
    {
        for (auto& pt : points) pt.y = newPeak;
        return;
    }
    const float k = newPeak / p;
    for (auto& pt : points) pt.y = juce::jlimit (0.0f, 1.0f, pt.y * k);
}

//==============================================================================
double Pattern::stepBeats() const noexcept
{
    static const double base[] = { 0.125, 0.25, 0.5, 1.0, 2.0, 4.0 };
    double b = base[juce::jlimit (0, numRates - 1, (int) rate)];
    if (grid == GridMode::triplet) b *= 2.0 / 3.0;
    if (grid == GridMode::dotted)  b *= 1.5;
    return b;
}

float Pattern::evaluate (double phase) const noexcept
{
    phase = phase - std::floor (phase);
    const double s = phase * numSteps;
    const int i = juce::jlimit (0, numSteps - 1, (int) s);
    return steps[(size_t) i].evaluate ((float) (s - i));
}

//==============================================================================
namespace
{
    const juce::Identifier idPattern ("Pattern"), idStep ("Step"), idSteps ("steps"), idRate ("rate"),
                           idGrid ("grid"), idName ("name"), idPts ("pts"), idRatchet ("ratchet"), idLocked ("locked");

    juce::String pointsToString (const std::vector<ShapePoint>& pts)
    {
        juce::String s;
        for (const auto& p : pts)
        {
            if (s.isNotEmpty()) s << ';';
            s << juce::String (p.x, 4) << ',' << juce::String (p.y, 4) << ',' << juce::String (p.curve, 4);
        }
        return s;
    }

    std::vector<ShapePoint> pointsFromString (const juce::String& s)
    {
        std::vector<ShapePoint> pts;
        for (const auto& item : juce::StringArray::fromTokens (s, ";", ""))
        {
            auto v = juce::StringArray::fromTokens (item, ",", "");
            if (v.size() < 2) continue;
            pts.push_back ({ v[0].getFloatValue(), v[1].getFloatValue(), v.size() > 2 ? v[2].getFloatValue() : 0.0f });
        }
        return pts;
    }
}

juce::ValueTree Pattern::toTree() const
{
    juce::ValueTree t (idPattern);
    t.setProperty (idSteps, numSteps, nullptr);
    t.setProperty (idRate, (int) rate, nullptr);
    t.setProperty (idGrid, (int) grid, nullptr);
    t.setProperty (idName, name, nullptr);
    for (const auto& st : steps)
    {
        juce::ValueTree s (idStep);
        s.setProperty (idPts, pointsToString (st.points), nullptr);
        if (st.ratchet != 1) s.setProperty (idRatchet, st.ratchet, nullptr);
        if (st.locked)       s.setProperty (idLocked, true, nullptr);
        t.appendChild (s, nullptr);
    }
    return t;
}

Pattern Pattern::fromTree (const juce::ValueTree& t)
{
    Pattern p;
    if (! t.hasType (idPattern))
        return p;
    p.numSteps = juce::jlimit (1, maxSteps, (int) t.getProperty (idSteps, 16));
    p.rate = (Rate) juce::jlimit (0, numRates - 1, (int) t.getProperty (idRate, (int) Rate::r1_16));
    p.grid = (GridMode) juce::jlimit (0, 2, (int) t.getProperty (idGrid, 0));
    p.name = t.getProperty (idName).toString();
    int i = 0;
    for (const auto& s : t)
    {
        if (i >= maxSteps) break;
        if (! s.hasType (idStep)) continue;
        auto& st = p.steps[(size_t) i++];
        st.points = pointsFromString (s.getProperty (idPts).toString());
        st.ratchet = (int) s.getProperty (idRatchet, 1);
        st.locked = (bool) s.getProperty (idLocked, false);
        st.sanitise();
    }
    return p;
}

//==============================================================================
namespace shapes
{
    Step flat (float level)
    {
        Step s;
        s.points = { { 0.0f, level, 0.0f }, { 1.0f, level, 0.0f } };
        return s;
    }

    Step off() { return flat (0.0f); }

    Step gate (float length, float level)
    {
        length = juce::jlimit (0.05f, 1.0f, length);
        if (length >= 0.999f) return flat (level);
        Step s;
        s.points = { { 0.0f, level, 0.0f }, { length, level, 0.0f }, { length, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } };
        return s;
    }

    Step decay (float curve, float level, float tail)
    {
        Step s;
        s.points = { { 0.0f, level, curve }, { 1.0f, level * tail, 0.0f } };
        return s;
    }

    Step rise (float curve, float level)
    {
        Step s;
        s.points = { { 0.0f, 0.0f, curve }, { 1.0f, level, 0.0f } };
        return s;
    }

    Step triangle (float apex, float level)
    {
        apex = juce::jlimit (0.0f, 1.0f, apex);
        Step s;
        if (apex <= 0.001f)       s.points = { { 0.0f, level, 0.0f }, { 1.0f, 0.0f, 0.0f } };
        else if (apex >= 0.999f)  s.points = { { 0.0f, 0.0f, 0.0f }, { 1.0f, level, 0.0f } };
        else                      s.points = { { 0.0f, 0.0f, 0.0f }, { apex, level, 0.0f }, { 1.0f, 0.0f, 0.0f } };
        return s;
    }

    Step pump (float dip, float recover, float level)
    {
        recover = juce::jlimit (0.1f, 1.0f, recover);
        Step s;
        // Creux immediat, remontee exponentielle (rapide puis douce : courbure negative)
        if (recover >= 0.999f)
            s.points = { { 0.0f, dip * level, -0.55f }, { 1.0f, level, 0.0f } };
        else
            s.points = { { 0.0f, dip * level, -0.55f }, { recover, level, 0.0f }, { 1.0f, level, 0.0f } };
        return s;
    }

    Step pumpSlice (float t0, float t1, float dip, float recover)
    {
        recover = juce::jlimit (0.05f, 1.0f, recover);
        const float b = 4.5f / recover;
        auto f = [=] (float t)
        {
            if (t >= recover) return 1.0f;
            return dip + (1.0f - dip) * (1.0f - std::exp (-b * t)) / (1.0f - std::exp (-4.5f));
        };
        const float d = t1 - t0;
        Step s;
        s.points.clear();
        // Partie qui remonte : y = A - B exp(-b t), exacte avec une courbure -b.d/7
        if (t0 < recover)
        {
            const float tEnd = juce::jmin (t1, recover);
            const float xEnd = (tEnd - t0) / d;
            const float c = juce::jlimit (-1.0f, 1.0f, -b * (tEnd - t0) / 7.0f);
            s.points.push_back ({ 0.0f, f (t0), c });
            s.points.push_back ({ xEnd, f (tEnd), 0.0f });
            if (xEnd < 0.999f) s.points.push_back ({ 1.0f, 1.0f, 0.0f });
        }
        else
        {
            s.points = { { 0.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f } };
        }
        return s;
    }

    Step sampled (const std::function<float (float)>& f, int numPoints)
    {
        numPoints = juce::jlimit (2, maxPointsPerStep, numPoints);
        Step s;
        s.points.clear();
        for (int i = 0; i < numPoints; ++i)
        {
            const float x = (float) i / (float) (numPoints - 1);
            s.points.push_back ({ x, juce::jlimit (0.0f, 1.0f, f (x)), 0.0f });
        }
        return s;
    }
}

} // namespace shaper
