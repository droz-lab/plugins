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
        t.setProperty ("filtre", c.filtreMode, nullptr);
        t.setProperty ("pitch", c.pitch, nullptr);
        t.setProperty ("coupure", c.coupure, nullptr);
        t.setProperty ("reso", c.reso, nullptr);
        t.setProperty ("ts_a", c.tsA, nullptr);
        t.setProperty ("ts_m", c.tsM, nullptr);
        t.setProperty ("env_a", c.envA, nullptr);
        t.setProperty ("env_d", c.envD, nullptr);
        t.setProperty ("env_r", c.envR, nullptr);
        t.setProperty ("penv", c.pitchEnv, nullptr);
        t.setProperty ("penv_d", c.pitchEnvDuree, nullptr);
        t.setProperty ("vol", c.volumeDb, nullptr);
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
        c.filtreMode = static_cast<std::uint8_t> (std::clamp (static_cast<int> (t.getProperty ("filtre", 0)), 0, 2));
        c.pitch = fini (t.getProperty ("pitch", 0.0f), 0.0f, -12.0f, 12.0f);
        c.coupure = fini (t.getProperty ("coupure", 20000.0f), 20000.0f, 20.0f, 20000.0f);
        c.reso = fini (t.getProperty ("reso", 0.7f), 0.7f, 0.5f, 10.0f);
        c.tsA = fini (t.getProperty ("ts_a", 0.0f), 0.0f, -1.0f, 1.0f);
        c.tsM = fini (t.getProperty ("ts_m", 0.0f), 0.0f, -1.0f, 1.0f);
        c.envA = fini (t.getProperty ("env_a", 0.0f), 0.0f, 0.0f, 200.0f);
        c.envD = fini (t.getProperty ("env_d", 4000.0f), 4000.0f, 5.0f, 4000.0f);
        c.envR = fini (t.getProperty ("env_r", 60.0f), 60.0f, 2.0f, 2000.0f);
        c.pitchEnv = fini (t.getProperty ("penv", 0.0f), 0.0f, -24.0f, 24.0f);
        c.pitchEnvDuree = fini (t.getProperty ("penv_d", 80.0f), 80.0f, 5.0f, 1000.0f);
        c.volumeDb = fini (t.getProperty ("vol", 0.0f), 0.0f, -48.0f, 12.0f);
        n.coups[n.nbCoups++] = c;
    }
    f = n;
    return true;
}
} // namespace pf
