#include "FillEtat.h"

#include <algorithm>
#include <cmath>

namespace pf
{
namespace
{
float fini (const juce::var& v, float defaut, float mini, float maxi)
{
    const float x = static_cast<float> (static_cast<double> (v));
    return std::isfinite (x) ? std::clamp (x, mini, maxi) : defaut;
}

juce::String liste (const float* x, int n)
{
    juce::StringArray a;
    for (int i = 0; i < n; ++i)
        a.add (juce::String (static_cast<double> (x[i]), 6));
    return a.joinIntoString (",");
}

void lireListe (const juce::var& v, float* x, int n, float mini, float maxi)
{
    const auto a = juce::StringArray::fromTokens (v.toString(), ",", "");
    for (int i = 0; i < n && i < a.size(); ++i)
        x[i] = fini (a[i].getFloatValue(), 0.0f, mini, maxi);
}
} // namespace

juce::ValueTree fillEnArbre (const Fill& f)
{
    juce::ValueTree v ("FILL");
    v.setProperty ("seed", static_cast<juce::int64> (f.seed), nullptr);
    v.setProperty ("mutation", static_cast<juce::int64> (f.mutation), nullptr);
    v.setProperty ("tics", f.tics, nullptr);
    v.setProperty ("case", f.caseTics, nullptr);
    v.setProperty ("swing", f.uniteSwing, nullptr);
    juce::StringArray acc;
    for (int i = 0; i < f.nbAccents; ++i)
        acc.add (juce::String (static_cast<double> (f.accents[i]), 9));
    v.setProperty ("accents", acc.joinIntoString (","), nullptr);
    v.setProperty ("pitchs", liste (f.pitchs, f.nbAccents), nullptr);
    v.setProperty ("serres", liste (f.serres, f.nbAccents), nullptr);
    v.setProperty ("haas", liste (f.haass, f.nbAccents), nullptr);
    for (int i = 0; i < f.nbCoups; ++i)
    {
        const auto& c = f.coups[i];
        juce::ValueTree t ("COUP");
        t.setProperty ("tic", c.tic, nullptr);
        t.setProperty ("duree", c.duree, nullptr);
        t.setProperty ("son", c.son, nullptr);
        t.setProperty ("ratchet", c.ratchet, nullptr);
        t.setProperty ("fantome", c.fantome, nullptr);
        t.setProperty ("vel", c.velocite, nullptr);
        t.setProperty ("pitch", c.pitch, nullptr);
        t.setProperty ("cb", c.coupeBas, nullptr);
        t.setProperty ("ch", c.coupeHaut, nullptr);
        t.setProperty ("env_a", c.envA, nullptr);
        t.setProperty ("env_d", c.envD, nullptr);
        t.setProperty ("env_r", c.envR, nullptr);
        t.setProperty ("vol", c.volumeDb, nullptr);
        t.setProperty ("pitch_r", liste (c.pitchRatchet, 4), nullptr);
        t.setProperty ("serre_r", liste (c.serreRatchet, 4), nullptr);
        t.setProperty ("haas_r", liste (c.haasRatchet, 4), nullptr);
        t.setProperty ("accent_r", liste (c.accentRatchet, 4), nullptr);
        t.setProperty ("env_s", c.envS, nullptr);
        t.setProperty ("haas", c.haas, nullptr);
        v.appendChild (t, nullptr);
    }
    return v;
}

bool fillDepuis (const juce::ValueTree& v, Fill& f, int nbSons)
{
    if (! v.hasType ("FILL"))
        return false;
    Fill n;
    n.seed = static_cast<std::uint32_t> (static_cast<juce::int64> (v.getProperty ("seed", 1)));
    n.mutation = static_cast<std::uint32_t> (static_cast<juce::int64> (v.getProperty ("mutation", 0)));
    n.tics = std::clamp (static_cast<int> (v.getProperty ("tics", 96)), 6, maxTics);
    n.caseTics = std::clamp (static_cast<int> (v.getProperty ("case", 6)), 1, n.tics);
    n.uniteSwing = std::clamp (static_cast<int> (v.getProperty ("swing", 6)), 0, 24);
    const auto acc = juce::StringArray::fromTokens (v.getProperty ("accents").toString(), ",", "");
    n.nbAccents = 0;
    for (const auto& a : acc)
        if (a.isNotEmpty() && n.nbAccents < maxAccents)
            n.accents[n.nbAccents++] = fini (a.getFloatValue(), 1.0f, 0.0f, 1.0f);
    lireListe (v.getProperty ("pitchs"), n.pitchs, n.nbAccents, -12.0f, 12.0f);
    lireListe (v.getProperty ("serres"), n.serres, n.nbAccents, -1.0f, 1.0f);
    lireListe (v.getProperty ("haas"), n.haass, n.nbAccents, -bornes::haasMax, bornes::haasMax);
    for (const auto& t : v)
    {
        if (! t.hasType ("COUP") || n.nbCoups >= maxCoups)
            continue;
        Coup c;
        c.tic = static_cast<std::int16_t> (std::clamp (static_cast<int> (t.getProperty ("tic", 0)), 0, n.tics - 1));
        c.duree = static_cast<std::int16_t> (std::clamp (static_cast<int> (t.getProperty ("duree", 6)), 1, ticsParNoire * 2));
        const int son = static_cast<int> (t.getProperty ("son", 0));
        if (son < 0 || son >= nbSons)
            continue;
        c.son = static_cast<std::uint8_t> (son);
        c.ratchet = static_cast<std::uint8_t> (std::clamp (static_cast<int> (t.getProperty ("ratchet", 1)), 1, 4));
        c.fantome = static_cast<std::uint8_t> (static_cast<int> (t.getProperty ("fantome", 0)) != 0);
        c.velocite = fini (t.getProperty ("vel", 0.8f), 0.8f, 0.0f, 1.0f);
        c.pitch = fini (t.getProperty ("pitch", 0.0f), 0.0f, -12.0f, 12.0f);
        if (t.hasProperty ("cb") || ! t.hasProperty ("coupure"))
        {
            c.coupeBas = fini (t.getProperty ("cb", 20.0f), 20.0f, 20.0f, 20000.0f);
            c.coupeHaut = fini (t.getProperty ("ch", 20000.0f), 20000.0f, 20.0f, 20000.0f);
        }
        else
        {
            // Ancien format : filtre a mode.
            const float fc = fini (t.getProperty ("coupure", 20000.0f), 20000.0f, 20.0f, 20000.0f);
            const int mode = std::clamp (static_cast<int> (t.getProperty ("filtre", 0)), 0, 2);
            c.coupeBas = mode == 1 ? fc : (mode == 2 ? std::max (20.0f, fc * 0.5f) : 20.0f);
            c.coupeHaut = mode == 0 ? fc : (mode == 2 ? std::min (20000.0f, fc * 2.0f) : 20000.0f);
        }
        c.envA = fini (t.getProperty ("env_a", 0.0f), 0.0f, 0.0f, 200.0f);
        c.envD = fini (t.getProperty ("env_d", 4000.0f), 4000.0f, 5.0f, 4000.0f);
        c.envR = fini (t.getProperty ("env_r", 60.0f), 60.0f, 2.0f, 2000.0f);
        c.volumeDb = fini (t.getProperty ("vol", 0.0f), 0.0f, -48.0f, 12.0f);
        lireListe (t.getProperty ("pitch_r"), c.pitchRatchet, 4, -12.0f, 12.0f);
        lireListe (t.getProperty ("serre_r"), c.serreRatchet, 4, -1.0f, 1.0f);
        lireListe (t.getProperty ("haas_r"), c.haasRatchet, 4, -bornes::haasMax, bornes::haasMax);
        lireListe (t.getProperty ("accent_r"), c.accentRatchet, 4, -1.0f, 1.0f); // absent : -1, suit le pas
        c.envS = fini (t.getProperty ("env_s", 1.0f), 1.0f, 0.0f, 1.0f);
        c.haas = fini (t.getProperty ("haas", 0.0f), 0.0f, -bornes::haasMax, bornes::haasMax);
        n.coups[n.nbCoups++] = c;
    }
    f = n;
    return true;
}
} // namespace pf
