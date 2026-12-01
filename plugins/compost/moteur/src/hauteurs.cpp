#include "compost/hauteurs.h"

#include <cmath>

namespace compost
{
namespace
{
int modulo (int a, int n) { return ((a % n) + n) % n; }
int quotient (int a, int n) { return (a - modulo (a, n)) / n; }

char minuscule (char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char> (c - 'A' + 'a') : c; }

bool memeTexte (std::string_view a, std::string_view b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (minuscule (a[i]) != minuscule (b[i]))
            return false;
    return true;
}

// Lit une suite de 'b' ou de '#' (pas de melange). Rend le nombre d'alterations.
std::optional<int> lireAlterations (std::string_view t)
{
    int n = 0;
    for (char c : t)
    {
        if (c == 'b' && n <= 0)       --n;
        else if (c == '#' && n >= 0)  ++n;
        else                          return std::nullopt;
    }
    return n;
}
}

std::string alterations (int nombre)
{
    return std::string (static_cast<size_t> (nombre < 0 ? -nombre : nombre), nombre < 0 ? 'b' : '#');
}

std::string chiffreRomain (int rang, bool majuscule)
{
    static const std::pair<int, const char*> table[] = { { 1000, "M" }, { 900, "CM" }, { 500, "D" }, { 400, "CD" },
                                                         { 100, "C" },  { 90, "XC" },  { 50, "L" },  { 40, "XL" },
                                                         { 10, "X" },   { 9, "IX" },   { 5, "V" },   { 4, "IV" },
                                                         { 1, "I" } };
    std::string r;
    for (const auto& [valeur, signe] : table)
        while (rang >= valeur)
        {
            r += signe;
            rang -= valeur;
        }
    if (! majuscule)
        for (auto& c : r)
            c = minuscule (c);
    return r;
}

int Systeme::classe (int pas) const { return periode < 1 ? 0 : modulo (pas, periode); }

double Systeme::frequence (int pas) const
{
    return hzReference * std::pow (rapport, static_cast<double> (pas - pasReference) / static_cast<double> (periode));
}

int Systeme::pasNaturel (int nominal) const
{
    const int n = nominaux();
    return naturels[static_cast<size_t> (modulo (nominal, n))] + periode * quotient (nominal, n);
}

int Systeme::pasNote (Degre d) const { return pasNaturel (d.nominal) + d.alteration; }
int Systeme::pasRelatif (Degre d) const { return pasNote (d) - naturels.front(); }

Degre Systeme::reduire (Degre d) const { return { modulo (d.nominal, nominaux()), d.alteration }; }

Degre Systeme::relatif (int nominal, int pas) const
{
    return { nominal, pas - (pasNaturel (nominal) - naturels.front()) };
}

Degre Systeme::monter (Degre degre, Degre intervalle) const
{
    return relatif (degre.nominal + intervalle.nominal, pasRelatif (degre) + pasRelatif (intervalle));
}

Degre Systeme::ecart (Degre haut, Degre bas) const
{
    // On remonte "haut" d'autant de periodes qu'il faut pour qu'il soit au-dessus de "bas", nom et pas ensemble.
    const int rang = modulo (haut.nominal - bas.nominal, nominaux());
    const int tours = quotient (haut.nominal - bas.nominal, nominaux());
    const int pas = pasRelatif (haut) - pasRelatif (bas) - tours * periode;
    return relatif (rang, pas);
}

Degre Systeme::note (Degre tonique, Degre degre) const
{
    const int nominal = tonique.nominal + degre.nominal;
    return reduire ({ nominal, pasNote (tonique) + pasRelatif (degre) - pasNaturel (nominal) });
}

std::string Systeme::ecrireDegre (Degre d) const { return alterations (d.alteration) + std::to_string (d.nominal + 1); }

std::optional<Degre> Systeme::lireDegre (std::string_view t) const
{
    size_t i = 0;
    while (i < t.size() && (t[i] == 'b' || t[i] == '#'))
        ++i;
    const auto alt = lireAlterations (t.substr (0, i));
    if (! alt || i == t.size() || t.size() - i > 3)
        return std::nullopt;
    int rang = 0;
    for (; i < t.size(); ++i)
    {
        if (t[i] < '0' || t[i] > '9')
            return std::nullopt;
        rang = rang * 10 + (t[i] - '0');
    }
    if (rang < 1)
        return std::nullopt;
    return Degre { rang - 1, *alt };
}

std::string Systeme::nomNote (Degre n, std::string_view langue) const
{
    const auto r = reduire (n);
    if (noms.empty() || naturels.empty())
        return {};
    // Langue inconnue : la premiere du systeme.
    const auto* liste = &noms.front().second;
    for (const auto& [code, l] : noms)
        if (code == langue)
            liste = &l;
    return (*liste)[static_cast<size_t> (r.nominal)] + alterations (r.alteration);
}

std::optional<Degre> Systeme::lireNote (std::string_view t) const
{
    // Le nom le plus long gagne : "do" avant "D".
    std::optional<Degre> trouve;
    size_t longueur = 0;
    for (const auto& langue : noms)
        for (size_t k = 0; k < langue.second.size(); ++k)
        {
            const auto& nom = langue.second[k];
            if (nom.size() > longueur && nom.size() <= t.size() && memeTexte (t.substr (0, nom.size()), nom))
                if (const auto alt = lireAlterations (t.substr (nom.size())))
                {
                    trouve = Degre { static_cast<int> (k), *alt };
                    longueur = nom.size();
                }
        }
    return trouve;
}

std::optional<int> lireHauteur (const Systeme& s, std::string_view t)
{
    // L'octave : des chiffres a la fin, eventuellement precedes d'un signe moins.
    size_t fin = t.size();
    while (fin > 0 && t[fin - 1] >= '0' && t[fin - 1] <= '9')
        --fin;
    if (fin == t.size() || t.size() - fin > 3)
        return std::nullopt;
    bool negatif = false;
    if (fin > 0 && t[fin - 1] == '-')
    {
        negatif = true;
        --fin;
    }
    int octave = 0;
    for (size_t k = fin + (negatif ? 1 : 0); k < t.size(); ++k)
        octave = octave * 10 + (t[k] - '0');
    if (negatif)
        octave = -octave;
    const auto nom = t.substr (0, fin);
    const auto note = s.lireNote (nom);
    if (! note || nom.empty() || s.periode <= 0)
        return std::nullopt;
    return s.pasNote (*note) + s.periode * (octave + 1);
}

std::string ecrireHauteur (const Systeme& s, int h)
{
    if (s.periode <= 0 || s.naturels.empty())
        return {};
    const int c = s.classe (h);
    const int octave = (h - c) / s.periode - 1;
    // Le nom naturel s'il existe, sinon le naturel d'en dessous avec des dieses.
    int nominal = 0;
    for (int k = 0; k < s.nominaux(); ++k)
        if (s.naturels[static_cast<size_t> (k)] <= c)
            nominal = k;
    const Degre note { nominal, c - s.naturels[static_cast<size_t> (nominal)] };
    return s.nomNote (note) + std::to_string (octave);
}

const std::vector<std::string>* Systeme::figuresPour (int sons) const
{
    for (const auto& f : figures)
        if (static_cast<int> (f.size()) == sons)
            return &f;
    return nullptr;
}
}
