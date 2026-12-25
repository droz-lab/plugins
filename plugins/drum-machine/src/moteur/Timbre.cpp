#include "Timbre.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace ddm::timbre
{
namespace
{
struct Ligne { const char* id; int x, y; const char* e; };
constexpr Ligne lignes[] = {
#include "CarteSons.inc"
    { nullptr, 0, 0, nullptr }
};
constexpr float plancherDb = 48.0f;
constexpr char premier = '0'; // 64 caracteres lisibles : '0' a 'o'
} // namespace

Empreinte mesurer (const Piste& p, const Macros& m, const Piste* mere, const Macros* mMere, Son2 sample)
{
    std::vector<float> g, d;
    usine::rendreCoup (p, m, mere, mMere, 48000.0, g, d, 0.65f, -1, 0.8f, sample);
    return mesurerSon (g.data(), d.data(), (int) g.size());
}

Empreinte mesurerSon (const float* g, const float* d, int nb) noexcept
{
    constexpr double sr = 48000.0;
    constexpr double bords[nbInstants + 1] = { 0.0, 0.005, 0.015, 0.04, 0.08, 0.16, 0.3, 0.48, secondes };
    std::array<float, taille> db {};
    float plus = -200.0f;
    const int n = std::min (nb, (int) (bords[nbInstants] * sr));
    for (int b = 0; b < nbBandes; ++b)
    {
        Svf f1, f2;
        f1.regle ((float) sr, 40.0f * std::pow (2.0f, (float) b * 0.55f), 1.9f);
        f2 = f1;
        std::array<double, nbInstants> e {};
        int k = 0;
        for (int i = 0; i < n; ++i)
        {
            f1.traite ((g[i] + d[i]) * 0.5f);
            f2.traite (f1.bande);
            while (k < nbInstants - 1 && i >= (int) (bords[k + 1] * sr))
                ++k;
            e[(size_t) k] += (double) (f2.bande * f2.bande);
        }
        for (int t = 0; t < nbInstants; ++t)
        {
            const auto v = (float) (10.0 * std::log10 (1.0e-12 + e[(size_t) t] / ((bords[t + 1] - bords[t]) * sr)));
            db[(size_t) (b * nbInstants + t)] = v;
            plus = std::max (plus, v);
        }
    }
    Empreinte r {};
    for (size_t i = 0; i < r.size(); ++i)
        r[i] = (uint8_t) std::lround (63.0f * std::clamp ((db[i] - plus + plancherDb) / plancherDb, 0.0f, 1.0f));
    return r;
}

float distance (const Empreinte& a, const Empreinte& b) noexcept
{
    float s = 0.0f;
    for (size_t i = 0; i < a.size(); ++i)
    {
        const auto e = (float) a[i] - (float) b[i];
        s += e * e;
    }
    return std::sqrt (s / (float) taille) * plancherDb / 63.0f;
}

const std::vector<Place>& carte()
{
    static const std::vector<Place> c = [] {
        std::vector<Place> v;
        for (const auto& s : usine::sons())
            for (const auto* l = lignes; l->id != nullptr; ++l)
                if (std::strcmp (l->id, s.id) == 0 && std::strlen (l->e) == (size_t) taille)
                {
                    Place p { &s, (float) l->x * 0.001f, (float) l->y * 0.001f, {} };
                    for (size_t i = 0; i < p.e.size(); ++i)
                        p.e[i] = (uint8_t) (l->e[i] - premier);
                    v.push_back (p);
                    break;
                }
        return v;
    }();
    return c;
}

const Place* trouver (const char* id) noexcept
{
    for (const auto& p : carte())
        if (std::strcmp (p.son->id, id) == 0)
            return &p;
    return nullptr;
}

Empreinte mesurerUsine (const usine::Son& s)
{
    Piste p, mere;
    p.son = usine::roleSon (nbPistes - 1, &s);
    const auto m = usine::poserSon (p, s, false);
    const auto mm = usine::poserSon (mere, *usine::trouverSon (s.machine == Machine::snareFantome ? "s-boombap" : "k-deep"), false);
    return mesurer (p, m, &mere, &mm);
}
} // namespace ddm::timbre
