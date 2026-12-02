#include "compost/modele.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <set>

namespace compost
{
namespace
{
// Les nombres de sons des accords comptes (un comptage de degres : faux, et le message dans "erreur").
bool sonsComptes (const Systeme& s, const std::vector<const Comptage*>& comptages, std::set<int>& sons, std::string* erreur)
{
    for (const auto* c : comptages)
    {
        if (c == nullptr || ! c->enAccords)
        {
            if (erreur != nullptr)
                *erreur = "un modele se construit sur des comptages d'accords, pas de degres";
            return false;
        }
        for (const auto& a : c->accords)
            if (accordValide (s, a))
                sons.insert (s.qualites[static_cast<size_t> (a.qualite)].sons);
    }
    return true;
}
}

Modele Modele::depuis (const Systeme& s, const std::vector<const Comptage*>& comptages, std::string* erreur)
{
    std::set<int> sons;
    if (! sonsComptes (s, comptages, sons, erreur))
    {
        Modele m;
        m.periode = s.periode;
        return m;
    }
    return construire (s, comptages, sons);
}

Modele Modele::melange (const Systeme& s, const std::vector<std::pair<std::vector<const Comptage*>, double>>& parts, std::string* erreur)
{
    Modele m;
    m.periode = s.periode;
    double somme = 0.0;
    std::vector<size_t> gardees;
    std::set<int> sons;
    for (size_t i = 0; i < parts.size(); ++i)
    {
        const double w = parts[i].second;
        if (! std::isfinite (w) || w < 0.0)
        {
            if (erreur != nullptr)
                *erreur = "poids de style negatif ou non fini";
            return m;
        }
        if (! sonsComptes (s, parts[i].first, sons, erreur))
            return m;
        if (w > 0.0)
        {
            gardees.push_back (i);
            somme += w;
        }
    }
    if (gardees.empty())
    {
        if (erreur != nullptr)
            *erreur = "tous les poids de style sont nuls";
        return m;
    }
    if (gardees.size() == 1)
        return depuis (s, parts[gardees.front()].first, erreur);
    // L'alphabet commun : les qualites des parts gardees seulement (une part de poids nul ne change rien).
    sons.clear();
    for (size_t i : gardees)
        sonsComptes (s, parts[i].first, sons, nullptr);
    for (size_t i : gardees)
    {
        auto part = construire (s, parts[i].first, sons);
        m.qualites = part.qualites;
        m.ordreMax = std::max (m.ordreMax, part.ordreMax);
        m.parts.emplace_back (std::move (part), parts[i].second / somme);
    }
    return m;
}

Modele Modele::construire (const Systeme& s, const std::vector<const Comptage*>& comptages, const std::set<int>& sons)
{
    Modele m;
    m.periode = s.periode;
    // L'alphabet : toute classe de fondamentale, avec toute qualite du systeme dont le nombre de
    // sons se rencontre dans les comptages. Sans comptage : toutes les qualites.
    for (size_t q = 0; q < s.qualites.size(); ++q)
        if (sons.empty() || sons.count (s.qualites[q].sons) > 0)
            m.qualites.push_back (static_cast<int> (q));

    std::map<std::vector<int>, std::map<int, std::int64_t>> cumul;
    for (const auto* c : comptages)
    {
        std::vector<int> rangs;
        for (const auto& a : c->accords)
            rangs.push_back (m.symbole (s, a));
        for (const auto& lignes : c->suites)
            for (const auto& l : lignes)
            {
                std::vector<int> suite;
                bool connue = ! l.suite.empty();
                for (int r : l.suite)
                {
                    const int symbole = r >= 0 && static_cast<size_t> (r) < rangs.size() ? rangs[static_cast<size_t> (r)] : -1;
                    connue = connue && symbole >= 0;
                    suite.push_back (symbole);
                }
                if (! connue)
                    continue;
                const int dernier = suite.back();
                suite.pop_back();
                cumul[suite][dernier] += l.occurrences;
                m.ordreMax = std::max (m.ordreMax, static_cast<int> (suite.size()));
            }
    }
    for (const auto& [contexte, suivants] : cumul)
        m.suites[contexte].assign (suivants.begin(), suivants.end());
    return m;
}

int Modele::symbole (const Systeme& s, const Accord& accord) const
{
    if (! accordValide (s, accord) || periode != s.periode)
        return -1;
    Accord fondamental = accord;
    fondamental.renversement = 0;
    const auto classes = classesAccord (s, fondamental);
    if (classes.empty())
        return -1;

    // La qualite elle-meme, sinon celle de l'alphabet qui a le plus de ses premiers sons.
    const auto& voulue = s.qualites[static_cast<size_t> (accord.qualite)];
    int rang = -1, meilleur = 0;
    for (size_t k = 0; k < qualites.size(); ++k)
    {
        const auto& q = s.qualites[static_cast<size_t> (qualites[k])];
        const bool prefixe = q.sons <= voulue.sons
                             && std::equal (q.pas.begin(), q.pas.end(), voulue.pas.begin());
        if (prefixe && q.sons > meilleur)
        {
            meilleur = q.sons;
            rang = static_cast<int> (k);
        }
    }
    if (rang < 0)
        return -1;
    return classes.front() * static_cast<int> (qualites.size()) + rang;
}

bool Modele::vide() const
{
    if (parts.empty())
        return suites.empty();
    for (const auto& [part, poids] : parts)
        if (! part.vide())
            return false;
    return true;
}

std::int64_t Modele::compte (std::span<const int> suite) const
{
    if (! parts.empty())
    {
        std::int64_t somme = 0;
        for (const auto& [part, poids] : parts)
            somme += part.compte (suite);
        return somme;
    }
    if (suite.empty())
        return 0;
    const std::vector<int> contexte (suite.begin(), suite.end() - 1);
    const auto it = suites.find (contexte);
    if (it == suites.end())
        return 0;
    for (const auto& [symbole, n] : it->second)
        if (symbole == suite.back())
            return n;
    return 0;
}

int Modele::distribution (std::span<const int> contexte, std::vector<double>& p) const
{
    const int n = taille();
    if (! parts.empty())
    {
        // Le melange : la moyenne pesee des distributions des styles, dans l'ordre des parts (rendu deterministe).
        p.assign (static_cast<size_t> (n), 0.0);
        std::vector<double> q;
        int plusLongMelange = -1;
        for (const auto& [part, poids] : parts)
        {
            plusLongMelange = std::max (plusLongMelange, part.distribution (contexte, q));
            for (size_t i = 0; i < p.size() && i < q.size(); ++i)
                p[i] += poids * q[i];
        }
        return plusLongMelange;
    }
    p.assign (static_cast<size_t> (n), n > 0 ? 1.0 / static_cast<double> (n) : 0.0);
    int plusLong = -1;
    const int k = std::min (ordreMax, static_cast<int> (contexte.size()));
    for (int longueur = 0; longueur <= k; ++longueur)
    {
        const std::vector<int> c (contexte.end() - longueur, contexte.end());
        const auto it = suites.find (c);
        if (it == suites.end() || it->second.empty())
            continue;
        std::int64_t occurrences = 0;
        for (const auto& suivant : it->second)
            occurrences += suivant.second;
        const double t = static_cast<double> (it->second.size());
        const double total = static_cast<double> (occurrences) + t;
        for (auto& valeur : p)
            valeur = t * valeur / total;
        for (const auto& [symbole, compteSymbole] : it->second)
            p[static_cast<size_t> (symbole)] += static_cast<double> (compteSymbole) / total;
        plusLong = longueur;
    }
    return plusLong;
}
}
