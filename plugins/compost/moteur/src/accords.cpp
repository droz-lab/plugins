#include "compost/accords.h"

#include <algorithm>

namespace compost
{
namespace
{
bool commence (std::string_view t, std::string_view debut) { return t.substr (0, debut.size()) == debut; }

// Lit des alterations puis un chiffre romain au debut de t. Rend le nombre de caracteres lus, 0 si rien.
size_t lireRomain (const Systeme& s, std::string_view t, Degre& degre, bool& majuscule)
{
    size_t i = 0;
    int alt = 0;
    while (i < t.size() && (t[i] == 'b' || t[i] == '#'))
    {
        if ((t[i] == 'b' && alt > 0) || (t[i] == '#' && alt < 0))
            return 0;
        alt += t[i] == 'b' ? -1 : 1;
        ++i;
    }
    // Le chiffre le plus long gagne : "VII" avant "V".
    size_t meilleur = 0;
    for (int rang = 1; rang <= s.nominaux(); ++rang)
        for (bool maj : { true, false })
        {
            const auto r = chiffreRomain (rang, maj);
            if (r.size() > meilleur && commence (t.substr (i), r))
            {
                meilleur = r.size();
                degre = { rang - 1, alt };
                majuscule = maj;
            }
        }
    return meilleur == 0 ? 0 : i + meilleur;
}

Degre fondamentaleReelle (const Systeme& s, const Accord& a)
{
    return a.sur ? s.monter (a.sur->degre, a.fondamentale) : a.fondamentale;
}
}

Lu<Accord> lireAccord (const Systeme& s, std::string_view texte)
{
    const auto echec = [&] (const std::string& pourquoi) {
        return Lu<Accord> { std::nullopt, "\"" + std::string (texte) + "\" : " + pourquoi };
    };

    Accord a;
    bool majuscule = true;
    const size_t lus = lireRomain (s, texte, a.fondamentale, majuscule);
    if (lus == 0)
        return echec ("attendu des alterations (b ou #) puis un chiffre romain de I a "
                      + chiffreRomain (s.nominaux(), true) + ", tout en majuscules ou tout en minuscules");

    std::string suite (texte.substr (lus));
    for (const auto& [ecrit, compris] : s.alias)
        if (commence (suite, ecrit))
        {
            suite = compris + suite.substr (ecrit.size());
            break;
        }

    if (const auto barre = suite.find ('/'); barre != std::string::npos)
    {
        Cible c;
        const std::string_view cible = std::string_view (suite).substr (barre + 1);
        if (cible.empty() || lireRomain (s, cible, c.degre, c.majuscule) != cible.size())
            return echec ("apres la barre, attendu un degre seul (\"V7/ii\", \"V/bVII\")");
        a.sur = c;
        suite.erase (barre);
    }

    for (size_t q = 0; q < s.qualites.size(); ++q)
    {
        const auto& qualite = s.qualites[q];
        const auto* figures = s.figuresPour (qualite.sons);
        if (qualite.majuscule != majuscule || figures == nullptr)
            continue;
        for (size_t r = 0; r < figures->size(); ++r)
            if (suite == qualite.marque + (*figures)[r])
            {
                a.qualite = static_cast<int> (q);
                a.renversement = static_cast<int> (r);
                return { a, {} };
            }
    }
    return echec ("\"" + suite + "\" n'est pas une qualite connue pour un chiffre en "
                  + (majuscule ? "majuscules" : "minuscules"));
}

bool accordValide (const Systeme& s, const Accord& a)
{
    if (s.periode < 1 || s.naturels.empty() || a.qualite < 0 || a.qualite >= static_cast<int> (s.qualites.size()))
        return false;
    const auto& q = s.qualites[static_cast<size_t> (a.qualite)];
    return a.renversement >= 0 && a.renversement < q.sons && s.figuresPour (q.sons) != nullptr
           && static_cast<int> (q.pas.size()) == q.sons - 1;
}

std::string ecrireAccord (const Systeme& s, const Accord& a)
{
    if (! accordValide (s, a))
        return {};
    const auto& q = s.qualites[static_cast<size_t> (a.qualite)];
    const auto* figures = s.figuresPour (q.sons);
    std::string t = alterations (a.fondamentale.alteration) + chiffreRomain (a.fondamentale.nominal + 1, q.majuscule)
                    + q.marque + (*figures)[static_cast<size_t> (a.renversement)];
    if (a.sur)
        t += "/" + alterations (a.sur->degre.alteration) + chiffreRomain (a.sur->degre.nominal + 1, a.sur->majuscule);
    return t;
}

std::vector<Degre> degresAccord (const Systeme& s, const Accord& a)
{
    if (! accordValide (s, a))
        return {};
    const auto& q = s.qualites[static_cast<size_t> (a.qualite)];
    const auto f = fondamentaleReelle (s, a);
    std::vector<Degre> sons { s.reduire (f) };
    for (size_t k = 0; k < q.pas.size(); ++k)
        sons.push_back (s.reduire (s.relatif (f.nominal + s.saut * static_cast<int> (k + 1), s.pasRelatif (f) + q.pas[k])));
    std::rotate (sons.begin(), sons.begin() + a.renversement, sons.end());
    return sons;
}

std::vector<int> classesAccord (const Systeme& s, const Accord& a)
{
    std::vector<int> r;
    for (const auto& d : degresAccord (s, a))
        r.push_back (s.classeRelative (d));
    return r;
}

std::vector<Degre> notesAccord (const Systeme& s, Degre tonique, const Accord& a)
{
    std::vector<Degre> r;
    for (const auto& d : degresAccord (s, a))
        r.push_back (s.note (tonique, d));
    return r;
}

bool accordDansGamme (const Systeme& s, const Gamme& g, const Accord& a)
{
    for (int c : classesAccord (s, a))
        if (! g.contient (c))
            return false;
    return true;
}

std::vector<Accord> accordsDuMode (const Systeme& s, const std::vector<Degre>& mode, int sons, std::vector<std::string>* refus)
{
    std::vector<Accord> accords;
    const int n = s.nominaux();
    const auto dire = [&] (const std::string& m) {
        if (refus != nullptr)
            refus->push_back (m);
    };

    if (sons < 2 || n < 1)
    {
        dire ("un accord a au moins deux sons");
        return accords;
    }

    for (const auto& racine : mode)
    {
        // Pour chaque son au-dessus de la fondamentale : les degres du mode qui portent le bon nom.
        std::vector<std::vector<int>> choix; // pas au-dessus de la fondamentale
        bool complet = true;
        for (int k = 1; k < sons && complet; ++k)
        {
            std::vector<int> candidats;
            const int nom = ((racine.nominal + s.saut * k) % n + n) % n;
            for (const auto& d : mode)
                if (s.reduire (d).nominal == nom)
                    candidats.push_back (s.classe (s.pasRelatif (d) - s.pasRelatif (racine)));
            if (candidats.empty())
            {
                dire ("degre " + s.ecrireDegre (racine) + " : le mode n'a pas de degre " + std::to_string (nom + 1)
                      + ", pas d'accord de " + std::to_string (sons) + " sons");
                complet = false;
            }
            choix.push_back (std::move (candidats));
        }
        if (! complet)
            continue;

        // Toutes les combinaisons, dans l'ordre des degres du mode.
        std::vector<size_t> rang (choix.size(), 0);
        for (;;)
        {
            std::vector<int> pas;
            for (size_t k = 0; k < choix.size(); ++k)
                pas.push_back (choix[k][rang[k]]);

            bool connu = false;
            for (size_t q = 0; q < s.qualites.size() && ! connu; ++q)
                if (s.qualites[q].sons == sons && s.qualites[q].pas == pas)
                {
                    accords.push_back ({ s.reduire (racine), static_cast<int> (q), 0, std::nullopt });
                    connu = true;
                }
            if (! connu)
            {
                std::string liste;
                for (int p : pas)
                    liste += (liste.empty() ? "" : ", ") + std::to_string (p);
                dire ("degre " + s.ecrireDegre (racine) + " : pas de qualite connue pour les pas " + liste);
            }

            size_t k = choix.size();
            while (k > 0 && ++rang[k - 1] == choix[k - 1].size())
                rang[--k] = 0;
            if (k == 0)
                break;
        }
    }
    return accords;
}
}
