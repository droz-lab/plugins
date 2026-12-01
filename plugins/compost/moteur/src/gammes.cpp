#include "compost/gammes.h"

#include <bit>

namespace compost
{
namespace
{
Masque plein (int periode) { return periode >= 64 ? ~Masque { 0 } : ((Masque { 1 } << periode) - 1); }

Masque tourner (Masque m, int pas, int periode)
{
    if (periode < 1)
        return m;
    pas = ((pas % periode) + periode) % periode;
    if (pas == 0)
        return m;
    return ((m >> pas) | (m << (periode - pas))) & plein (periode);
}

Masque retourner (Masque m, int periode)
{
    Masque r = 0;
    for (int k = 0; k < periode; ++k)
        if ((m >> k) & 1u)
            r |= Masque { 1 } << ((periode - k) % periode);
    return r;
}
}

std::optional<Gamme> Gamme::depuisClasses (int periode, const std::vector<int>& classes)
{
    if (periode < 1 || periode > periodeMax)
        return std::nullopt;
    Gamme g { periode, 0 };
    for (int c : classes)
    {
        if (c < 0 || c >= periode)
            return std::nullopt;
        g.masque |= Masque { 1 } << c;
    }
    if ((g.masque & 1u) == 0)
        return std::nullopt;
    return g;
}

// Une gamme sans periode (valeur par defaut) est vide : aucun calcul ne divise par zero.
int Gamme::cardinal() const { return periode < 1 ? 0 : std::popcount (masque & plein (periode)); }

bool Gamme::contient (int classe) const
{
    if (periode < 1)
        return false;
    classe = ((classe % periode) + periode) % periode;
    return ((masque >> classe) & 1u) != 0;
}

std::vector<int> Gamme::classes() const
{
    std::vector<int> r;
    for (int k = 0; k < periode; ++k)
        if ((masque >> k) & 1u)
            r.push_back (k);
    return r;
}

Gamme Gamme::transposee (int pas) const { return { periode, tourner (masque, pas, periode) }; }

Gamme Gamme::mode (int degre) const
{
    const auto c = classes();
    const int n = static_cast<int> (c.size());
    if (n == 0)
        return *this;
    return transposee (c[static_cast<size_t> (((degre % n) + n) % n)]);
}

Gamme Gamme::miroir() const { return { periode, retourner (masque, periode) }; }

int Gamme::brillance() const
{
    int somme = 0;
    for (int c : classes())
        somme += c;
    return somme;
}

int Gamme::symetrie() const
{
    int n = 0;
    for (int t = 0; t < periode; ++t)
        if (tourner (masque, t, periode) == masque)
            ++n;
    return n;
}

int Gamme::transpositions() const { return periode < 1 ? 0 : periode / symetrie(); }
int Gamme::modesDistincts() const { return periode < 1 ? 0 : cardinal() / symetrie(); }

int Gamme::axes() const
{
    // Une reflexion envoie la classe x sur a - x. Elle garde la gamme si le miroir, tourne de a, redonne le masque.
    const auto m = retourner (masque, periode);
    int n = 0;
    for (int a = 0; a < periode; ++a)
        if (tourner (m, periode - a, periode) == masque)
            ++n;
    return n;
}

bool Gamme::palindrome() const { return retourner (masque, periode) == masque; }

std::vector<int> Gamme::vecteurIntervalles() const
{
    std::vector<int> v;
    for (int i = 1; i <= periode / 2; ++i)
    {
        int paires = std::popcount (masque & tourner (masque, i, periode));
        if (2 * i == periode)
            paires /= 2; // l'intervalle est son propre renversement : chaque paire a ete vue deux fois
        v.push_back (paires);
    }
    return v;
}
}
