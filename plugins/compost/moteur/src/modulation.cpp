#include "compost/modulation.h"

#include "compost/accords.h"

#include <array>

namespace compost
{
namespace
{
constexpr std::array<const char*, nbTonsVoisins> nomsTons { "principal", "dominante", "sous-dominante", "relatif",
                                                            "relatif-dominante", "relatif-sous-dominante", "homonyme",
                                                            "demi-ton", "ton" };
constexpr std::array<const char*, 3> nomsPassages { "directe", "pivot", "dominante" };

int classe12 (int c) { return ((c % 12) + 12) % 12; }

// Rang (depuis 0) du degre du mode qui tombe sur cette classe, -1 s'il n'y en a aucun.
int rangDansMode (const Systeme& s, const Mode& m, int classe)
{
    for (size_t k = 0; k < m.degres.size(); ++k)
        if (s.classeRelative (m.degres[k]) == classe12 (classe))
            return static_cast<int> (k);
    return -1;
}

struct Tons
{
    const Systeme* s = nullptr;
    const Mode* section = nullptr;
    const Mode* principal = nullptr;
    int decalage = 0; // tonique du ton principal, en demi-tons au-dessus de celle de la section
    explicit operator bool() const { return s != nullptr; }
};

Tons tons (const Base& base, const Tonalite& section, const Tonalite& principal)
{
    Tons t;
    const auto* ms = base.mode (section.mode);
    const auto* mp = base.mode (principal.mode);
    const auto* s = ms != nullptr ? base.systeme (ms->systeme) : nullptr;
    if (ms == nullptr || mp == nullptr || s == nullptr || s->periode != 12 || mp->systeme != ms->systeme
        || ms->degres.size() < 7 || mp->degres.size() < 7)
        return t;
    t.s = s;
    t.section = ms;
    t.principal = mp;
    t.decalage = classe12 (principal.classe - section.classe);
    return t;
}

// Un chiffrage lu dans le mode de la section et dont la fondamentale tombe sur cette classe (relative a la section) ;
// vide s'il ne se lit pas ou tombe ailleurs.
std::string verifie (const Tons& t, const std::string& texte, int fondamentale)
{
    const auto lu = lireAccord (*t.s, t.section->degres, texte);
    if (! lu)
        return {};
    const auto cl = classesAccord (*t.s, *lu.valeur);
    if (cl.empty() || lu.valeur->renversement != 0 || classe12 (cl.front()) != classe12 (fondamentale))
        return {};
    return texte;
}

// Le chiffre romain d'un degre (classe relative a la section), alteration comprise ("IV", "bVII", "#iv").
std::string romain (const Tons& t, int classe, bool majuscule)
{
    if (const int k = rangDansMode (*t.s, *t.section, classe); k >= 0)
        return chiffreRomain (k + 1, majuscule);
    for (const int alt : { -1, 1 })
        if (const int k = rangDansMode (*t.s, *t.section, classe - alt); k >= 0)
            return std::string (alt < 0 ? "b" : "#") + chiffreRomain (k + 1, majuscule);
    return {};
}

// La dominante d'un degre (classe relative a la section), en accord applique : "V7/IV", "V/i".
std::string dominanteDe (const Tons& t, int classe, bool majeur, int sons)
{
    const auto cible = romain (t, classe, majeur);
    if (cible.empty())
        return {};
    return verifie (t, std::string (sons >= 4 ? "V7/" : "V/") + cible, classe + 7);
}
}

const char* nomTonVoisin (TonVoisin v) { return nomsTons[static_cast<size_t> (v)]; }
std::optional<TonVoisin> lireTonVoisin (std::string_view t)
{
    for (size_t k = 0; k < nomsTons.size(); ++k)
        if (t == nomsTons[k])
            return static_cast<TonVoisin> (k);
    return std::nullopt;
}
const char* nomPassage (Passage p) { return nomsPassages[static_cast<size_t> (p)]; }
std::optional<Passage> lirePassage (std::string_view t)
{
    for (size_t k = 0; k < nomsPassages.size(); ++k)
        if (t == nomsPassages[k])
            return static_cast<Passage> (k);
    return std::nullopt;
}

bool modeMajeur (const Systeme& s, const Mode& m)
{
    return m.degres.size() >= 3 && s.classeRelative (m.degres[2]) == 4;
}

std::optional<Tonalite> tonDe (const Base& base, const Tonalite& principal, TonVoisin v)
{
    const auto* m = base.mode (principal.mode);
    const auto* s = m != nullptr ? base.systeme (m->systeme) : nullptr;
    if (m == nullptr || s == nullptr || s->periode != 12)
        return std::nullopt;
    const bool majeur = modeMajeur (*s, *m);
    const auto ton = [&] (int pas, const std::string& mode) { return Tonalite { classe12 (principal.classe + pas), mode }; };
    const std::string relatifMode = majeur ? "eolien" : "ionien";
    const int relatifPas = majeur ? 9 : 3;
    switch (v)
    {
        case TonVoisin::principal: return ton (0, m->id);
        case TonVoisin::dominante: return ton (7, m->id);
        case TonVoisin::sousDominante: return ton (5, m->id);
        case TonVoisin::relatif: return ton (relatifPas, relatifMode);
        case TonVoisin::relatifDominante: return ton (7 + relatifPas, relatifMode);
        case TonVoisin::relatifSousDominante: return ton (5 + relatifPas, relatifMode);
        case TonVoisin::homonyme: return ton (0, relatifMode);
        case TonVoisin::demiTon: return ton (1, m->id);
        case TonVoisin::ton: return ton (2, m->id);
    }
    return std::nullopt;
}

std::string pivotEntre (const Base& base, const Tonalite& section, const Tonalite& principal, bool retour)
{
    const auto t = tons (base, section, principal);
    if (! t)
        return {};
    std::string meilleur;
    double score = -1.0;
    for (const auto& a : accordsDuMode (*t.s, t.section->degres, 3))
    {
        const auto cl = classesAccord (*t.s, a);
        if (cl.empty())
            continue;
        bool commun = true;
        for (const int c : cl)
            commun = commun && t.principal->gamme.contient (classe12 (c - t.decalage));
        const int ds = rangDansMode (*t.s, *t.section, cl.front());
        const int dp = rangDansMode (*t.s, *t.principal, cl.front() - t.decalage);
        if (! commun || ds < 0 || dp < 0)
            continue;
        // Jamais la dominante (V, vii) de l'un ou de l'autre ton ; ni la tonique du ton ou l'on arrive.
        const int arrivee = retour ? dp : ds, depart = retour ? ds : dp;
        if (ds == 4 || ds == 6 || dp == 4 || dp == 6 || arrivee == 0)
            continue;
        double sc = 0.0;
        if (arrivee == 1 || arrivee == 3)
            sc += 2.0; // sous-dominante dans le ton ou l'on arrive
        else if (arrivee == 5)
            sc += 1.0; // vi : sous-dominante faible
        if (depart == 1 || depart == 3)
            sc += 1.0; // sous-dominante dans les deux : le meilleur pivot
        else if (depart == 0)
            sc += 0.5; // l'ancienne tonique devient sous-dominante : le second
        if (sc > score) // a egalite, le degre le plus bas du ton d'arrivee (ordre d'accordsDuMode)
        {
            score = sc;
            meilleur = ecrireAccord (*t.s, t.section->degres, a);
        }
    }
    return meilleur;
}

std::vector<std::string> casesDePassage (const Base& base, const Tonalite& section, const Tonalite& principal, Passage passage,
                                         bool retour, int n, int sons)
{
    std::vector<std::string> cases (static_cast<size_t> (std::max (0, n)));
    const auto t = tons (base, section, principal);
    if (! t || n < 2 || section == principal)
        return cases;
    const bool majeurSection = modeMajeur (*t.s, *t.section);
    const bool majeurPrincipal = modeMajeur (*t.s, *t.principal);
    const auto tonique = verifie (t, chiffreRomain (1, majeurSection), 0);
    const auto dominante = dominanteDe (t, 0, majeurSection, sons);
    const auto retourV = dominanteDe (t, t.decalage, majeurPrincipal, sons);
    int debut = 0; // premiere case libre apres l'entree
    std::string pivot = passage == Passage::pivot ? pivotEntre (base, section, principal, false) : std::string();
    if (passage == Passage::pivot && pivot.empty())
        passage = Passage::dominante; // aucun accord commun (homonyme, demi-ton) : la dominante du nouveau ton
    if (passage == Passage::pivot && n >= 4)
    {
        cases[0] = pivot;
        cases[1] = dominante;
        cases[2] = tonique;
        debut = 3;
    }
    else if (passage != Passage::directe)
    {
        cases[0] = dominante;
        cases[1] = tonique;
        debut = 2;
    }
    if (retour && n - 1 >= std::max (debut, 2) && ! retourV.empty())
    {
        cases[static_cast<size_t> (n - 1)] = retourV;
        if (passage == Passage::pivot && n - 2 >= debut + 1)
            if (const auto p = pivotEntre (base, section, principal, true); ! p.empty())
                cases[static_cast<size_t> (n - 2)] = p;
    }
    return cases;
}
}
