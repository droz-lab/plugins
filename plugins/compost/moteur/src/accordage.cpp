#include "compost/accordage.h"

#include "compost/calcul.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>

namespace compost
{
namespace
{
int modulo (int a, int b) { return ((a % b) + b) % b; }
int quotient (int a, int b) { return (a - modulo (a, b)) / b; }

// Cents d'un pas du tempere du systeme (100 en 12-tet).
double centsParPas (const Systeme& s) { return 1200.0 * logarithme2 (s.rapport) / static_cast<double> (s.periode); }
}

const Accordage* accordageDe (const Systeme& s, const std::string& id)
{
    for (const auto& a : s.accordages)
        if (a.id == id)
            return &a;
    return nullptr;
}

double centsDegre (const Systeme& s, const Accordage& a, Degre d)
{
    const double periodeCents = 1200.0 * logarithme2 (s.rapport);
    const int n = s.nominaux();
    if (n <= 0 || s.periode <= 0)
        return 0.0;
    const int octave = quotient (d.nominal, n);
    const int nom = modulo (d.nominal, n);
    if (a.division > 0 && static_cast<int> (a.naturels.size()) == n)
    {
        const int pas = a.naturels[static_cast<size_t> (nom)] - a.naturels.front() + a.alteration * d.alteration;
        return periodeCents * (octave + static_cast<double> (pas) / a.division);
    }
    // Par rapports : le degre ecrit tel quel s'il est dans la liste, sinon celui de la liste qui a sa classe.
    const Degre reduit { nom, d.alteration };
    for (size_t i = 0; i < a.degres.size() && i < a.cents.size(); ++i)
        if (a.degres[i] == reduit)
            return a.cents[i] + periodeCents * octave;
    const int classe = s.classeRelative (reduit);
    for (size_t i = 0; i < a.degres.size() && i < a.cents.size(); ++i)
        if (s.classeRelative (a.degres[i]) == classe)
        {
            // Meme classe, autre periode possible (si# : une classe 0 au-dessus du 7) : on garde la periode du degre ecrit.
            const int tours = quotient (s.pasRelatif (reduit), s.periode) - quotient (s.pasRelatif (a.degres[i]), s.periode);
            return a.cents[i] + periodeCents * (octave + tours);
        }
    return centsParPas (s) * s.pasRelatif (d);
}

double ecartDegre (const Systeme& s, const Accordage& a, Degre d)
{
    return centsDegre (s, a, d) - centsParPas (s) * s.pasRelatif (d);
}

std::vector<double> ecartsDuTon (const Systeme& s, const Accordage& a, const Mode* mode, Degre tonique)
{
    if (s.periode <= 0)
        return {};
    std::vector<double> ecarts (static_cast<size_t> (s.periode), 0.0);
    const int t = s.classeNote (tonique);
    for (int c = 0; c < s.periode; ++c)
    {
        const int r = modulo (c - t, s.periode);
        const Degre* choisi = nullptr;
        if (mode != nullptr)
            for (const auto& d : mode->degres)
                if (s.classeRelative (d) == r)
                {
                    choisi = &d;
                    break;
                }
        if (choisi == nullptr)
            for (const auto& d : a.degres)
                if (s.classeRelative (d) == r)
                {
                    choisi = &d;
                    break;
                }
        ecarts[static_cast<size_t> (c)] = choisi != nullptr ? ecartDegre (s, a, *choisi) : 0.0;
    }
    return ecarts;
}

std::vector<std::vector<std::uint8_t>> messagesMts (const std::vector<double>& ecarts)
{
    if (ecarts.empty())
        return {};
    for (const double e : ecarts)
        if (! std::isfinite (e) || std::abs (e) > 1200.0)
            return {};
    const int periode = static_cast<int> (ecarts.size());
    std::vector<std::vector<std::uint8_t>> messages;
    for (int debut = 0; debut < 128; debut += 64)
    {
        std::vector<std::uint8_t> m { 0xF0, 0x7F, 0x7F, 0x08, 0x02, 0x00, 64 };
        for (int k = debut; k < debut + 64; ++k)
        {
            double p = k + ecarts[static_cast<size_t> (k % periode)] / 100.0;
            p = std::clamp (p, 0.0, 127.0 + 16382.0 / 16384.0); // 7F 7F 7F veut dire "ne pas changer"
            int xx = static_cast<int> (std::floor (p));
            int f = static_cast<int> (std::lround ((p - xx) * 16384.0));
            if (f >= 16384)
            {
                ++xx;
                f = 0;
            }
            m.push_back (static_cast<std::uint8_t> (k));
            m.push_back (static_cast<std::uint8_t> (xx));
            m.push_back (static_cast<std::uint8_t> (f >> 7));
            m.push_back (static_cast<std::uint8_t> (f & 0x7F));
        }
        m.push_back (0xF7);
        messages.push_back (std::move (m));
    }
    return messages;
}

bool lireMts (const std::vector<std::vector<std::uint8_t>>& messages, double (&ecartTouche)[128])
{
    for (auto& e : ecartTouche)
        e = 0.0;
    for (const auto& m : messages)
    {
        if (m.size() < 8 || m[0] != 0xF0 || m[1] != 0x7F || m[3] != 0x08 || m[4] != 0x02 || m.back() != 0xF7)
            return false;
        const int n = m[6];
        if (m.size() != static_cast<size_t> (8 + 4 * n))
            return false;
        for (int i = 0; i < n; ++i)
        {
            const size_t o = static_cast<size_t> (7 + 4 * i);
            const int k = m[o], xx = m[o + 1], yy = m[o + 2], zz = m[o + 3];
            if (k > 127 || xx > 127 || yy > 127 || zz > 127)
                return false;
            if (xx == 127 && yy == 127 && zz == 127)
                continue;
            ecartTouche[k] = 100.0 * (xx + ((yy << 7) | zz) / 16384.0 - k);
        }
    }
    return true;
}
}
