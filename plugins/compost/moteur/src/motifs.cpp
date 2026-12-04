#include "compost/motifs.h"

#include <algorithm>
#include <map>

namespace compost
{
namespace
{
constexpr double epsilon = 1.0e-9;

std::uint32_t masqueDe (const std::string& voix)
{
    if (voix == "A")
        return voixToutes;
    if (voix == "B")
        return 1u;
    if (voix == "H")
        return voixToutes & ~1u;
    if (voix.size() == 1 && voix[0] >= '1' && voix[0] <= '8')
        return 1u << static_cast<unsigned> (voix[0] - '1');
    return 0u;
}
}

MotifCompile compiler (const Motif& m)
{
    MotifCompile c;
    const int pas = std::max (1, m.pas);
    // Date du debut du pas i (0 a pas), en fraction du motif : le second pas de chaque paire est retarde par le swing.
    const auto date = [&] (int i)
    {
        if (i >= pas)
            return 1.0;
        const int paire = i / 2;
        const double dans = i % 2 == 0 ? 0.0 : 2.0 * m.swing / 100.0;
        return (2.0 * paire + dans) / pas;
    };
    for (const auto& ligne : m.lignes)
    {
        const auto masque = masqueDe (ligne.voix);
        const auto& g = ligne.grille;
        const int n = static_cast<int> (g.size());
        for (int i = 0; i < n && i < pas; ++i)
        {
            const char s = g[static_cast<size_t> (i)];
            if (s != 'X' && s != 'x' && s != 'g')
                continue;
            int longueur = 1;
            while (i + longueur < n && g[static_cast<size_t> (i + longueur)] == '-')
                ++longueur;
            Frappe f;
            f.debut = date (i);
            const double dernier = date (i + longueur - 1), apres = date (i + longueur);
            f.fin = dernier + (apres - dernier) * m.gate / 100.0;
            if (s == 'g')
                f.fin = std::min (f.fin, f.debut + (date (i + 1) - f.debut) * 0.3);
            f.voix = masque;
            f.force = s == 'X' ? forceAccent : (s == 'g' ? forceFantome : forceAttaque);
            c.frappes.push_back (f);
        }
    }
    std::stable_sort (c.frappes.begin(), c.frappes.end(), [] (const Frappe& a, const Frappe& b) { return a.debut < b.debut; });
    c.noires = m.dureeAccord ? 0.0 : m.mesures * m.temps * 4.0 / m.unite;
    c.basseTenue = true;
    for (const auto& f : c.frappes)
        c.basseTenue = c.basseTenue && (f.voix & 1u) == 0;
    return c;
}

double attaquesParMesure (const Motif& m)
{
    std::vector<int> pas;
    for (const auto& ligne : m.lignes)
        for (size_t i = 0; i < ligne.grille.size(); ++i)
            if (const char s = ligne.grille[i]; s == 'X' || s == 'x' || s == 'g')
                pas.push_back (static_cast<int> (i));
    std::sort (pas.begin(), pas.end());
    pas.erase (std::unique (pas.begin(), pas.end()), pas.end());
    if (m.dureeAccord)
        return static_cast<double> (pas.size());
    const double noires = std::max (1, m.mesures) * m.temps * 4.0 / std::max (1, m.unite);
    return static_cast<double> (pas.size()) * 4.0 / noires;
}

bool plaque (const MotifCompile& c)
{
    return c.noires == 0.0 && c.frappes.size() == 1 && c.frappes[0].debut == 0.0 && c.frappes[0].fin == 1.0
           && c.frappes[0].voix == voixToutes;
}

std::vector<NoteRythmee> rythmer (const MotifCompile& c, const std::vector<std::vector<int>>& hauteurs, double noiresParCase,
                                  bool tenir, std::uint32_t jouees)
{
    if (! (noiresParCase > epsilon))
        return {};
    std::vector<AccordRythme> accords;
    accords.reserve (hauteurs.size());
    for (size_t k = 0; k < hauteurs.size(); ++k)
        accords.push_back ({ &c, hauteurs[k], static_cast<double> (k) * noiresParCase, noiresParCase });
    return rythmerAccords (accords, tenir, jouees);
}

std::vector<NoteRythmee> rythmerAccords (const std::vector<AccordRythme>& accords, bool tenir, std::uint32_t jouees)
{
    std::vector<NoteRythmee> notes;
    struct Brute
    {
        NoteRythmee note;
        bool entiere = false; // dure toute sa case
    };
    std::vector<Brute> brutes;
    for (const auto& a : accords)
    {
        if (a.motif == nullptr || ! (a.duree > epsilon))
            continue;
        const auto& c = *a.motif;
        const double debutCase = a.debut, finCase = debutCase + a.duree;
        const auto& h = a.hauteurs;
        const int nv = static_cast<int> (std::min<size_t> (h.size(), 32));
        const auto poser = [&] (double debut, double fin, std::uint32_t masque, int force)
        {
            for (int v = 0; v < nv; ++v)
                if ((masque & jouees & (1u << static_cast<unsigned> (v))) != 0)
                    brutes.push_back ({ { debut, fin, v, h[static_cast<size_t> (v)], force },
                                        debut <= debutCase + epsilon && fin >= finCase - epsilon });
        };
        if (c.basseTenue)
            poser (debutCase, finCase, 1u, forceAttaque);
        const double l = c.noires >= 1.0e-3 ? c.noires : a.duree;
        if (c.frappes.empty() || ! (l > epsilon))
            continue;
        for (int rep = 0; debutCase + rep * l < finCase - epsilon; ++rep)
            for (const auto& f : c.frappes)
            {
                const double d = debutCase + rep * l + f.debut * l;
                if (d >= finCase - epsilon)
                    break; // triees par debut
                poser (d, std::min (debutCase + rep * l + f.fin * l, finCase), f.voix, f.force);
            }
    }
    std::stable_sort (brutes.begin(), brutes.end(), [] (const Brute& a, const Brute& b)
                      { return a.note.debut < b.note.debut - epsilon || (a.note.debut <= b.note.debut + epsilon && a.note.voix < b.note.voix); });

    // Une hauteur, une note a la fois. "sonne" : la derniere note posee de chaque hauteur (indice dans "notes").
    std::map<int, size_t> sonne;
    std::map<int, double> vue; // date du dernier evenement (attaque ou prolongation) de chaque hauteur
    std::vector<bool> entieres;
    for (const auto& b : brutes)
    {
        const auto& n = b.note;
        const auto it = sonne.find (n.hauteur);
        if (it != sonne.end())
        {
            auto& avant = notes[it->second];
            if (std::abs (vue[n.hauteur] - n.debut) <= epsilon)
            {
                // Meme hauteur, meme date (unisson de deux voix, ou deux lignes) : une note, la plus longue et la plus forte.
                avant.fin = std::max (avant.fin, n.fin);
                avant.force = std::max (avant.force, n.force);
                continue;
            }
            if (tenir && b.entiere && entieres[it->second] && std::abs (avant.fin - n.debut) <= epsilon)
            {
                avant.fin = n.fin; // note commune tenue d'un accord plaque au suivant
                vue[n.hauteur] = n.debut;
                continue;
            }
            if (avant.fin > n.debut + epsilon)
                avant.fin = n.debut; // rejouee alors qu'elle sonne : la precedente s'arrete
        }
        sonne[n.hauteur] = notes.size();
        vue[n.hauteur] = n.debut;
        notes.push_back (n);
        entieres.push_back (b.entiere);
    }
    return notes;
}
}
