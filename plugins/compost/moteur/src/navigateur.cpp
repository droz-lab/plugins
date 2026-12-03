#include "compost/navigateur.h"

#include "compost/familles.h"

#include <algorithm>

namespace compost
{
namespace
{
const char* const prefixe = "p1:";
}

std::string identifiantProgression (const Systeme& s, const std::vector<Accord>& accords)
{
    std::string id = prefixe;
    for (size_t i = 0; i < accords.size(); ++i)
    {
        const auto texte = ecrireAccordReference (s, accords[i]);
        if (texte.empty() || texte.find (' ') != std::string::npos)
            return {};
        id += (i == 0 ? "" : " ") + texte;
    }
    return accords.empty() ? std::string() : id;
}

std::string identifiantDesCases (const Base& base, const std::string& mode, const std::vector<std::string>& cases)
{
    const auto* m = base.mode (mode);
    const auto* s = m != nullptr ? base.systeme (m->systeme) : nullptr;
    if (s == nullptr)
        return {};
    std::vector<Accord> accords;
    for (const auto& c : cases)
    {
        const auto lu = lireAccord (*s, m->degres, c);
        if (! lu)
            return {};
        accords.push_back (*lu.valeur);
    }
    return identifiantProgression (*s, accords);
}

Lu<std::vector<Accord>> lireIdentifiant (const Systeme& s, const std::string& identifiant)
{
    Lu<std::vector<Accord>> r;
    if (identifiant.rfind (prefixe, 0) != 0)
    {
        r.erreur = "\"" + identifiant + "\" : un identifiant de progression commence par \"" + prefixe + "\"";
        return r;
    }
    std::vector<Accord> accords;
    size_t debut = 3;
    while (debut <= identifiant.size())
    {
        auto fin = identifiant.find (' ', debut);
        if (fin == std::string::npos)
            fin = identifiant.size();
        const auto mot = identifiant.substr (debut, fin - debut);
        const auto lu = lireAccordReference (s, mot);
        if (! lu)
        {
            r.erreur = "accord " + std::to_string (accords.size() + 1) + " \"" + mot + "\" : " + lu.erreur;
            return r;
        }
        accords.push_back (*lu.valeur);
        debut = fin + 1;
    }
    r.valeur = std::move (accords);
    return r;
}

std::vector<std::pair<std::string, double>> stylesDesEtiquettes (const Base& base,
                                                                 const std::vector<std::pair<std::string, double>>& poids)
{
    std::vector<std::pair<std::string, double>> r;
    for (const auto& [id, w] : poids)
        if (w > 0.0)
            r.emplace_back (id, w);
    if (r.empty())
        for (const auto& p : base.profils)
            if (! p.style.empty())
                r.emplace_back (p.id, 1.0);
    return r;
}

Catalogue Navigateur::catalogue() const
{
    Catalogue c;
    c.masse = masse;
    c.permises = permises;
    c.remarques = remarques;
    c.erreur = erreur;
    for (const auto& l : lignes)
        c.progressions.push_back (l.entree);
    return c;
}

Navigateur navigateur (const Base& base, const Demande& d, int k)
{
    Navigateur n;
    const auto cat = compost::catalogue (base, d, k);
    if (! cat)
    {
        n.erreur = cat.erreur;
        return n;
    }
    const auto* mode = base.mode (d.mode);
    const auto* sys = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (sys == nullptr)
    {
        n.erreur = "mode inconnu : " + d.mode;
        return n;
    }
    std::vector<std::vector<Accord>> accords;
    for (const auto& e : cat.progressions)
        accords.push_back (e.accords);
    const auto sc = scoresStyle (base, d, accords);
    if (! sc)
    {
        n.erreur = sc.erreur;
        return n;
    }
    n.profils = sc.profils;
    n.noms = sc.noms;
    n.masse = cat.masse;
    n.permises = cat.permises;
    n.complet = cat.complet();
    n.remarques = cat.remarques;
    double cumul = 0.0; // meme somme, dans le meme ordre, que choisirAuRang
    for (size_t i = 0; i < cat.progressions.size(); ++i)
    {
        LigneNavigateur l;
        l.entree = cat.progressions[i];
        l.identifiant = identifiantProgression (*sys, l.entree.accords);
        l.debut = cumul;
        cumul += l.entree.part;
        l.fin = cumul;
        l.familles = famillesDe (*sys, mode->degres, l.entree.accords, d.boucle);
        l.scores = sc.scores[i];
        std::vector<size_t> ordre (sc.profils.size());
        for (size_t s = 0; s < ordre.size(); ++s)
            ordre[s] = s;
        std::stable_sort (ordre.begin(), ordre.end(), [&] (size_t a, size_t b) { return l.scores[a] > l.scores[b]; });
        for (size_t s : ordre)
            if (l.scores[s] >= seuilFiltreStyle && static_cast<int> (l.etiquettes.size()) < etiquettesMax)
                l.etiquettes.push_back ({ sc.profils[s], sc.noms[s], l.scores[s] });
        n.lignes.push_back (std::move (l));
    }
    return n;
}

Retrouvee retrouver (const Navigateur& n, const std::string& identifiant)
{
    Retrouvee r;
    if (identifiant.empty())
        return r;
    for (size_t i = 0; i < n.lignes.size(); ++i)
        if (n.lignes[i].identifiant == identifiant)
        {
            const auto& l = n.lignes[i];
            r.indice = static_cast<int> (i);
            r.position = l.debut + (l.fin - l.debut) / 2.0;
            r.atteignable = r.position >= l.debut && r.position < l.fin;
            if (! r.atteignable)
                r.position = l.debut;
            return r;
        }
    return r;
}

Retrouvee retrouver (const Navigateur& n, const Systeme& s, const std::string& identifiant)
{
    const auto lu = lireIdentifiant (s, identifiant);
    const auto propre = lu ? identifiantProgression (s, *lu.valeur) : std::string();
    return retrouver (n, propre.empty() ? identifiant : propre);
}

Tirage tirerPres (const Base& base, const Demande& d, const Navigateur& n, double position)
{
    Tirage t;
    t.choix = choisirAuRang (base, d, n.catalogue(), position, true);
    if (t.choix)
    {
        const auto* mode = base.mode (d.mode);
        const auto* sys = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
        if (sys != nullptr)
            t.identifiant = identifiantProgression (*sys, t.choix.progression.accords);
    }
    return t;
}
}
