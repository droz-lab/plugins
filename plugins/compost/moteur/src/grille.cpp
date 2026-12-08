#include "compost/grille.h"

#include <algorithm>

namespace compost
{
namespace
{
constexpr int mesuresMaxGrille = 256;
constexpr int accordsMaxMesure = 16;

struct Jeton
{
    std::string texte;
    int position = 0; // caractere, depuis 1
};

// Un chiffrage lu dans une ecriture, rendu en chiffrage classique ecrit par le moteur. Vide : illisible (raison dite).
std::string classiqueDans (const Systeme& s, const std::vector<Degre>& mode, const std::string& texte, Notation n,
                           std::string& raison)
{
    if (n == Notation::classique)
    {
        const auto lu = lireAccords (s, mode, texte);
        if (! lu)
        {
            raison = lu.erreur;
            return {};
        }
        const auto& a = *lu.valeur;
        std::string ecrit = a.size() == 1 ? ecrireAccord (s, mode, a[0]) : a.size() == 2 ? ecrireRetard (s, mode, a[0], a[1]) : std::string();
        if (ecrit.empty())
            raison = "ce chiffrage ne s'ecrit pas dans ce mode";
        return ecrit;
    }
    const auto lu = lireAccordReference (s, texte);
    if (! lu)
    {
        raison = lu.erreur;
        return {};
    }
    auto ecrit = ecrireAccord (s, mode, *lu.valeur);
    if (ecrit.empty())
        raison = "cet accord n'a pas de chiffrage classique dans ce mode";
    return ecrit;
}

// La mesure ne contient qu'un accord qui la tient toute (un accord puis des tenues, ou des tenues seules).
bool unSeulAccord (const std::vector<std::string>& mesure)
{
    for (size_t i = 1; i < mesure.size(); ++i)
        if (mesure[i] != ".")
            return false;
    return ! mesure.empty();
}

GrilleLue echec (int position, int mesure, const std::string& texte, const std::string& attendu, const std::string& raison = {})
{
    GrilleLue g;
    g.position = position;
    g.mesure = mesure;
    g.attendu = attendu;
    g.erreur = "caractere " + std::to_string (position) + (mesure > 0 ? " (mesure " + std::to_string (mesure) + ")" : std::string())
               + (texte.empty() ? std::string() : " : \"" + texte + "\"") + " : attendu " + attendu
               + (raison.empty() ? std::string() : " (" + raison + ")");
    return g;
}
}

GrilleLue lireGrille (const Systeme& s, const std::vector<Degre>& mode, std::string_view texte, Notation notation)
{
    // Decoupe : mesures (barres et retours a la ligne), jetons (espaces). Positions en caracteres UTF-8, depuis 1.
    std::vector<std::vector<Jeton>> brutes (1);
    bool barre = false;
    int caractere = 0;
    Jeton courant;
    const auto finir = [&] {
        if (! courant.texte.empty())
            brutes.back().push_back (courant);
        courant = {};
    };
    for (size_t i = 0; i < texte.size(); ++i)
    {
        const auto c = static_cast<unsigned char> (texte[i]);
        if ((c & 0xC0u) != 0x80u)
            ++caractere;
        if (c == '|' || c == '\n' || c == '\r')
        {
            finir();
            barre = true;
            brutes.emplace_back();
        }
        else if (c == ' ' || c == '\t')
            finir();
        else
        {
            if (courant.texte.empty())
                courant.position = caractere;
            courant.texte.push_back (static_cast<char> (c));
        }
    }
    finir();
    // Sans aucune barre : un accord par mesure.
    if (! barre && ! brutes.empty())
    {
        std::vector<std::vector<Jeton>> une;
        for (const auto& j : brutes.front())
            une.push_back ({ j });
        brutes = std::move (une);
    }
    brutes.erase (std::remove_if (brutes.begin(), brutes.end(), [] (const auto& m) { return m.empty(); }), brutes.end());
    if (brutes.empty())
        return echec (1, 0, {}, "au moins un accord");
    if (static_cast<int> (brutes.size()) > mesuresMaxGrille)
        return echec (brutes[static_cast<size_t> (mesuresMaxGrille)].front().position, mesuresMaxGrille + 1, {},
                      "au plus " + std::to_string (mesuresMaxGrille) + " mesures");

    const auto autre = notation == Notation::classique ? Notation::moderne : Notation::classique;
    Grille g;
    for (size_t k = 0; k < brutes.size(); ++k)
    {
        const int numero = static_cast<int> (k) + 1;
        const auto& m = brutes[k];
        if (static_cast<int> (m.size()) > accordsMaxMesure)
            return echec (m[static_cast<size_t> (accordsMaxMesure)].position, numero, {},
                          "au plus " + std::to_string (accordsMaxMesure) + " accords par mesure");
        std::vector<std::string> mesure;
        for (const auto& j : m)
        {
            if (j.texte == "%")
            {
                if (m.size() != 1)
                    return echec (j.position, numero, j.texte, "\"%\" seul dans sa mesure (il repete la mesure d'avant)");
                if (g.mesures.empty())
                    return echec (j.position, numero, j.texte, "une mesure avant \"%\"");
                const auto& avant = g.mesures.back();
                mesure = unSeulAccord (avant) ? std::vector<std::string> { "." } : avant;
                continue;
            }
            if (j.texte == ".")
            {
                if (g.mesures.empty() && mesure.empty())
                    return echec (j.position, numero, j.texte, "un accord avant \".\" (il tient l'accord d'avant)");
                mesure.push_back (".");
                continue;
            }
            if (j.texte == "?")
            {
                mesure.push_back ("?");
                continue;
            }
            std::string raison, raison2;
            auto classique = classiqueDans (s, mode, j.texte, notation, raison);
            if (classique.empty())
                classique = classiqueDans (s, mode, j.texte, autre, raison2);
            if (classique.empty())
                return echec (j.position, numero, j.texte,
                              "un accord en degres (i, V7, iv6, V/V, bVII), \".\", \"%\" ou \"?\"", raison);
            mesure.push_back (classique);
        }
        g.mesures.push_back (std::move (mesure));
    }
    GrilleLue lu;
    lu.valeur = std::move (g);
    return lu;
}

std::string ecrireGrille (const Systeme& s, const std::vector<Degre>& mode, const Grille& g, Notation notation)
{
    std::string texte;
    for (size_t k = 0; k < g.mesures.size(); ++k)
    {
        const auto& m = g.mesures[k];
        if (k > 0)
            texte += " | ";
        // "%" : une mesure tenue apres une mesure d'un seul accord, ou la meme mesure de plusieurs accords.
        if (k > 0 && ((m.size() == 1 && m[0] == "." && unSeulAccord (g.mesures[k - 1])) || (m == g.mesures[k - 1] && ! unSeulAccord (m))))
        {
            texte += "%";
            continue;
        }
        for (size_t i = 0; i < m.size(); ++i)
        {
            if (i > 0)
                texte += " ";
            std::string jeton = m[i];
            if (notation == Notation::moderne && jeton != "." && jeton != "?")
                if (const auto lu = lireAccords (s, mode, jeton); lu && lu.valeur->size() == 1)
                    if (auto ref = ecrireAccordReference (s, lu.valeur->front()); ! ref.empty())
                        jeton = ref;
            texte += jeton;
        }
    }
    // Une seule mesure de plusieurs accords : une barre, sinon la relecture y verrait une mesure par accord.
    if (g.mesures.size() == 1 && g.mesures[0].size() > 1)
        texte += " |";
    return texte;
}

Lu<std::vector<AccordGrille>> accordsDeGrille (const Grille& g, int pasParMesure)
{
    Lu<std::vector<AccordGrille>> lu;
    if (pasParMesure < 1)
    {
        lu.erreur = "pas par mesure : au moins 1";
        return lu;
    }
    std::vector<AccordGrille> a;
    for (size_t k = 0; k < g.mesures.size(); ++k)
    {
        const auto& m = g.mesures[k];
        const int n = static_cast<int> (m.size());
        if (n == 0 || pasParMesure % n != 0)
        {
            const bool demi = pasParMesure == 2;
            lu.erreur = "mesure " + std::to_string (k + 1) + " : " + std::to_string (n) + " accords ; une mesure se coupe en "
                        + (pasParMesure == 1 ? std::string ("un accord")
                                             : std::to_string (pasParMesure) + " au plus" + (demi ? " (la case la plus courte dure une demi-mesure)" : ""));
            return lu;
        }
        const int pas = pasParMesure / n;
        for (const auto& j : m)
        {
            if (j == ".")
            {
                if (a.empty())
                {
                    lu.erreur = "mesure " + std::to_string (k + 1) + " : \".\" sans accord avant";
                    return lu;
                }
                a.back().pas += pas;
            }
            else
                a.push_back ({ j, pas });
        }
    }
    lu.valeur = std::move (a);
    return lu;
}

Grille grilleDAccords (const std::vector<AccordGrille>& accords, int pasParMesure)
{
    Grille g;
    if (pasParMesure < 1 || accords.empty())
        return g;
    // La ligne des pas : l'accord qui y commence, ou "." (tenu).
    std::vector<std::string> pas;
    for (const auto& a : accords)
        for (int i = 0; i < std::max (1, a.pas); ++i)
            pas.push_back (i == 0 ? a.chiffrage : std::string ("."));
    while (pas.size() % static_cast<size_t> (pasParMesure) != 0)
        pas.push_back (".");
    for (size_t debut = 0; debut < pas.size(); debut += static_cast<size_t> (pasParMesure))
    {
        // Le moins de jetons : n diviseur de pasParMesure tel que tout accord tombe sur un multiple de pasParMesure / n.
        for (int n = 1; n <= pasParMesure; ++n)
        {
            if (pasParMesure % n != 0)
                continue;
            const int pasJeton = pasParMesure / n;
            bool tient = true;
            for (int i = 0; i < pasParMesure && tient; ++i)
                if (i % pasJeton != 0 && pas[debut + static_cast<size_t> (i)] != ".")
                    tient = false;
            if (! tient)
                continue;
            std::vector<std::string> m;
            for (int j = 0; j < n; ++j)
                m.push_back (pas[debut + static_cast<size_t> (j * pasJeton)]);
            g.mesures.push_back (std::move (m));
            break;
        }
    }
    return g;
}

Lu<std::vector<std::string>> progressionDeGrille (const Grille& g, int accordsParMesure)
{
    Lu<std::vector<std::string>> lu;
    const auto a = accordsDeGrille (g, accordsParMesure);
    if (! a)
    {
        lu.erreur = a.erreur;
        return lu;
    }
    std::vector<std::string> p;
    for (const auto& x : *a.valeur)
        for (int i = 0; i < x.pas; ++i)
            p.push_back (x.chiffrage);
    lu.valeur = std::move (p);
    return lu;
}

Grille grilleDeProgression (const std::vector<std::string>& progression, int accordsParMesure)
{
    std::vector<AccordGrille> a;
    for (const auto& c : progression)
        a.push_back ({ c, 1 });
    return grilleDAccords (a, accordsParMesure);
}
}
