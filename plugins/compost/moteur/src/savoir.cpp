#include "compost/savoir.h"
#include "compost/motifs.h"
#include "compost/accordage.h"
#include "compost/calcul.h"
#include "compost/accords.h"
#include "compost/version.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>

#include "choc/text/choc_JSON.h"

namespace compost
{
namespace
{
using Vue = choc::value::ValueView;

struct Lecteur
{
    std::vector<std::string>& erreurs;
    std::string fichier;

    void erreur (const std::string& champ, const std::string& message) const
    {
        erreurs.push_back (fichier + " : champ \"" + champ + "\" : " + message);
    }

    // Un champ que le format ne connait pas est une erreur : une faute de frappe ne passe pas en silence.
    void champsConnus (const Vue& objet, const std::string& ou, const std::vector<const char*>& connus) const
    {
        for (uint32_t i = 0; i < objet.size(); ++i)
        {
            const std::string nom = objet.getObjectMemberAt (i).name;
            bool connu = false;
            for (auto* c : connus)
                connu = connu || nom == c;
            if (! connu)
                erreur (ou + nom, "champ inconnu");
        }
    }

    // Rend le texte du champ. Absent, vide ou d'un autre type : erreur si obligatoire.
    std::string texte (const Vue& objet, const std::string& ou, const char* nom, bool obligatoire) const
    {
        if (! objet.hasObjectMember (nom))
        {
            if (obligatoire)
                erreur (ou + nom, "manquant");
            return {};
        }
        const auto v = objet[nom];
        if (! v.isString())
        {
            erreur (ou + nom, "doit etre un texte");
            return {};
        }
        std::string t (v.getString());
        if (t.empty() && obligatoire)
            erreur (ou + nom, "vide");
        return t;
    }

    bool format (const Vue& racine) const
    {
        if (! racine.hasObjectMember ("format") || ! racine["format"].isInt())
        {
            erreur ("format", "manquant, ou pas un nombre entier");
            return false;
        }
        const auto f = racine["format"].getWithDefault<int64_t> (-1);
        if (f != formatBase)
        {
            erreur ("format", "vaut " + std::to_string (f) + ", ce moteur lit le format " + std::to_string (formatBase));
            return false;
        }
        return true;
    }

    // Nombre entier dans [mini, maxi]. Rend faux et signale si absent ou hors bornes.
    bool entier (const Vue& objet, const std::string& ou, const char* nom, int mini, int maxi, int& valeur) const
    {
        if (! objet.hasObjectMember (nom) || ! objet[nom].isInt())
        {
            erreur (ou + nom, "manquant, ou pas un nombre entier");
            return false;
        }
        const auto v = objet[nom].getWithDefault<int64_t> (0);
        if (v < mini || v > maxi)
        {
            erreur (ou + nom, "vaut " + std::to_string (v) + ", attendu de " + std::to_string (mini) + " a "
                              + std::to_string (maxi));
            return false;
        }
        valeur = static_cast<int> (v);
        return true;
    }

    // Nombre (entier ou a virgule) strictement au-dessus de "plancher".
    bool nombre (const Vue& objet, const std::string& ou, const char* nom, double plancher, double& valeur) const
    {
        if (! objet.hasObjectMember (nom) || ! (objet[nom].isInt() || objet[nom].isFloat()))
        {
            erreur (ou + nom, "manquant, ou pas un nombre");
            return false;
        }
        const auto v = objet[nom].getWithDefault<double> (0.0);
        if (! std::isfinite (v) || v <= plancher)
        {
            erreur (ou + nom, "doit depasser " + std::to_string (plancher));
            return false;
        }
        valeur = v;
        return true;
    }

    // Liste de textes non vides. Rend faux et signale si ce n'en est pas une.
    bool textes (const Vue& objet, const std::string& ou, const char* nom, bool obligatoire,
                 std::vector<std::string>& valeurs) const
    {
        if (! objet.hasObjectMember (nom))
        {
            if (obligatoire)
                erreur (ou + nom, "manquant");
            return ! obligatoire;
        }
        const auto v = objet[nom];
        bool ok = v.isArray();
        for (uint32_t i = 0; ok && i < v.size(); ++i)
            ok = v[i].isString();
        if (! ok)
        {
            erreur (ou + nom, "doit etre une liste de textes");
            return false;
        }
        for (uint32_t i = 0; i < v.size(); ++i)
            valeurs.emplace_back (v[i].getString());
        return true;
    }

    bool entiers (const Vue& objet, const std::string& ou, const char* nom, std::vector<int>& valeurs) const
    {
        bool ok = objet.hasObjectMember (nom) && objet[nom].isArray();
        for (uint32_t i = 0; ok && i < objet[nom].size(); ++i)
            ok = objet[nom][i].isInt();
        if (! ok)
        {
            erreur (ou + nom, "manquant, ou pas une liste de nombres entiers");
            return false;
        }
        for (uint32_t i = 0; i < objet[nom].size(); ++i)
        {
            const auto v = objet[nom][i].getWithDefault<int64_t> (0);
            if (v < -1000000 || v > 1000000)
            {
                erreur (ou + nom, "vaut " + std::to_string (v) + " : hors bornes");
                valeurs.clear();
                return false;
            }
            valeurs.push_back (static_cast<int> (v));
        }
        return true;
    }
};

// Lit un fichier de la base par son nom relatif ("modes/fx.json") : sur disque ou en memoire, le reste du
// chargement est le meme.
using LireFichier = std::function<bool (const std::string& nom, std::string& contenu)>;

bool lireDisque (const std::filesystem::path& chemin, std::string& contenu)
{
    // Un dossier s'ouvre sous Linux et se lit vide : introuvable, comme en memoire.
    std::error_code e;
    if (! std::filesystem::is_regular_file (chemin, e))
        return false;
    std::ifstream flux (chemin, std::ios::binary);
    if (! flux)
        return false;
    std::ostringstream tampon;
    tampon << flux.rdbuf();
    contenu = tampon.str();
    return true;
}

// Lit et analyse un fichier JSON dont la racine doit etre un objet.
bool ouvrir (const LireFichier& lire, const std::string& nom, const Lecteur& l, choc::value::Value& racine)
{
    std::string contenu;
    if (! lire (nom, contenu))
    {
        l.erreurs.push_back (l.fichier + " : fichier introuvable ou illisible");
        return false;
    }
    // L'analyseur descend d'un cran par crochet ou accolade : un fichier trop imbrique ferait deborder la pile.
    int profondeur = 0, pire = 0;
    bool dansTexte = false;
    for (size_t i = 0; i < contenu.size(); ++i)
    {
        const char c = contenu[i];
        if (dansTexte)
        {
            if (c == '\\')       ++i;
            else if (c == '"')   dansTexte = false;
        }
        else if (c == '"')               dansTexte = true;
        else if (c == '[' || c == '{')   pire = std::max (pire, ++profondeur);
        else if (c == ']' || c == '}')   --profondeur;
    }
    if (pire > 32)
    {
        l.erreurs.push_back (l.fichier + " : JSON illisible : plus de 32 niveaux d'imbrication");
        return false;
    }
    try
    {
        racine = choc::json::parse (contenu);
    }
    catch (const choc::json::ParseError& e)
    {
        l.erreurs.push_back (l.fichier + " : JSON illisible, ligne " + std::to_string (e.lineAndColumn.line)
                             + " : " + e.what());
        return false;
    }
    catch (const std::exception& e)
    {
        l.erreurs.push_back (l.fichier + " : JSON illisible : " + e.what());
        return false;
    }
    if (! racine.isObject())
    {
        l.erreurs.push_back (l.fichier + " : la racine doit etre un objet");
        return false;
    }
    return true;
}

bool idValide (const std::string& id)
{
    if (id.empty() || id.front() == '-' || id.back() == '-')
        return false;
    char avant = 0;
    for (char c : id)
    {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
        if (! ok || (c == '-' && avant == '-'))
            return false;
        avant = c;
    }
    return true;
}

bool estListe (const Vue& v) { return v.isArray(); }

// Lit une regle, ou la notice d'un systeme ou d'une famille de modes : memes champs obligatoires,
// plus les champs propres a l'objet ("autres"), que l'appelant lit ensuite.
bool lireRegle (const Vue& r, const std::string& ou, const Lecteur& l, std::vector<Regle>& regles,
                const std::vector<const char*>& autres = {})
{
    if (! r.isObject())
    {
        l.erreur (ou, "doit etre un objet");
        return false;
    }
    std::vector<const char*> connus { "id", "titre", "niveau", "famille", "source", "signe", "profils", "test" };
    connus.insert (connus.end(), autres.begin(), autres.end());
    l.champsConnus (r, ou + ".", connus);

    Regle regle;
    regle.fichier = l.fichier;
    regle.id = l.texte (r, ou + ".", "id", true);
    if (! regle.id.empty() && ! idValide (regle.id))
        l.erreur (ou + ".id", "\"" + regle.id + "\" : minuscules sans accent, chiffres et tirets simples seulement");

    regle.titre = l.texte (r, ou + ".", "titre", true);
    regle.test = l.texte (r, ou + ".", "test", true);
    regle.signe = l.texte (r, ou + ".", "signe", false);

    const auto niveau = l.texte (r, ou + ".", "niveau", true);
    if (niveau == "P")       regle.niveau = Niveau::prouve;
    else if (niveau == "C")  regle.niveau = Niveau::convention;
    else if (niveau == "I")  regle.niveau = Niveau::imaginaire;
    else if (! niveau.empty())
        l.erreur (ou + ".niveau", "\"" + niveau + "\" : attendu P, C ou I");

    const auto famille = l.texte (r, ou + ".", "famille", false);
    if (famille == "perceptive")        regle.famille = Famille::perceptive;
    else if (famille == "stylistique")  regle.famille = Famille::stylistique;
    else if (! famille.empty())
        l.erreur (ou + ".famille", "\"" + famille + "\" : attendu perceptive ou stylistique, ou pas de champ");

    if (! r.hasObjectMember ("source") || ! r["source"].isObject())
        l.erreur (ou + ".source", "manquant, ou pas un objet");
    else
    {
        const auto s = r["source"];
        l.champsConnus (s, ou + ".source.", { "ref", "url", "licence" });
        regle.source.ref = l.texte (s, ou + ".source.", "ref", true);
        regle.source.url = l.texte (s, ou + ".source.", "url", false);
        regle.source.licence = l.texte (s, ou + ".source.", "licence", true);
    }

    if (r.hasObjectMember ("profils"))
    {
        const auto p = r["profils"];
        if (! estListe (p))
            l.erreur (ou + ".profils", "doit etre une liste de textes");
        else
            for (uint32_t i = 0; i < p.size(); ++i)
            {
                if (p[i].isString() && ! p[i].getString().empty())
                    regle.profils.emplace_back (p[i].getString());
                else
                    l.erreur (ou + ".profils", "doit etre une liste de textes non vides");
            }
    }

    // Regles du palier 1 sur les regles.
    if (regle.source.ref == "choix Fx" && ! niveau.empty() && regle.niveau != Niveau::imaginaire)
        l.erreur (ou + ".niveau", "une regle sans source (\"choix Fx\") porte le niveau I");
    if (niveau == "I" && regle.signe.empty())
        l.erreur (ou + ".signe", "obligatoire au niveau I : qui porte ce choix");
    if (regle.famille == Famille::stylistique && regle.profils.empty())
        l.erreur (ou + ".profils", "obligatoire pour une regle stylistique : elle n'est active que dans ses profils");

    regles.push_back (std::move (regle));
    return true;
}

std::vector<std::string> mots (const std::string& texte)
{
    std::vector<std::string> r;
    std::istringstream flux (texte);
    for (std::string m; flux >> m;)
        r.push_back (m);
    return r;
}

std::string ecrireDegres (const Systeme& s, const std::vector<Degre>& degres)
{
    std::string t;
    for (const auto& d : degres)
        t += (t.empty() ? "" : " ") + s.ecrireDegre (d);
    return t;
}

// Lit "1 2 b3 4" : des degres relatifs separes par des espaces.
bool lireDegres (const Systeme& s, const Vue& objet, const std::string& ou, const char* nom, bool obligatoire,
                 const Lecteur& l, std::vector<Degre>& degres)
{
    const auto texte = l.texte (objet, ou, nom, obligatoire);
    for (const auto& m : mots (texte))
    {
        const auto d = s.lireDegre (m);
        if (! d || d->nominal >= s.nominaux())
        {
            l.erreur (ou + nom, "\"" + m + "\" : attendu un degre comme 1, b3 ou #4, de 1 a " + std::to_string (s.nominaux()));
            return false;
        }
        degres.push_back (*d);
    }
    return ! texte.empty();
}

// Un chemin montant : la tonique en tete, des pas strictement croissants dans la periode, des noms qui ne reculent pas.
bool montant (const Systeme& s, const std::vector<Degre>& degres)
{
    if (degres.empty() || degres.front() != Degre {})
        return false;
    for (size_t i = 1; i < degres.size(); ++i)
        if (s.pasRelatif (degres[i]) <= s.pasRelatif (degres[i - 1]) || degres[i].nominal < degres[i - 1].nominal)
            return false;
    return s.pasRelatif (degres.back()) < s.periode;
}

std::optional<Gamme> gammeDe (const Systeme& s, const std::vector<Degre>& degres)
{
    std::vector<int> classes;
    for (const auto& d : degres)
        classes.push_back (s.pasRelatif (d));
    return Gamme::depuisClasses (s.periode, classes);
}

// Tout ce que le systeme sait ecrire doit se relire a l'identique : sinon une marque, une figure,
// un alias ou un nom de note rend la lecture ambigue.
bool seRelit (const Systeme& s, std::string& exemple)
{
    for (const auto& langue : s.noms)
        for (int k = 0; k < s.nominaux(); ++k)
            for (int alt : { -1, 0, 1 })
            {
                exemple = s.nomNote ({ k, alt }, langue.first);
                if (s.lireNote (exemple) != Degre { k, alt })
                    return false;
            }
    for (int q = 0; q < static_cast<int> (s.qualites.size()); ++q)
        for (int r = 0; r < s.qualites[static_cast<size_t> (q)].sons; ++r)
            for (int k = 0; k < s.nominaux(); ++k)
                for (int alt : { -1, 0, 1 })
                    for (bool applique : { false, true })
                    {
                        Accord a { { k, alt }, q, r, std::nullopt };
                        if (applique)
                            a.sur = Cible { { (k + 1) % s.nominaux(), -alt }, alt == 0 };
                        exemple = ecrireAccordReference (s, a);
                        const auto relu = lireAccordReference (s, exemple);
                        if (! relu || *relu.valeur != a)
                            return false;
                        // Chiffrage classique, dans la gamme des notes naturelles.
                        std::vector<Degre> naturelle;
                        for (int n = 0; n < s.nominaux(); ++n)
                            naturelle.push_back ({ n, 0 });
                        exemple = ecrireAccord (s, naturelle, a);
                        const auto classique = lireAccord (s, naturelle, exemple);
                        if (! classique || *classique.valeur != a)
                            return false;
                    }
    return true;
}

// Etape BH (regle accordage-micro) : les accordages d'un systeme. Chacun : "id", "titre", "degres" (l'orthographe par
// defaut, une classe chacun, toutes les classes, le 1 en tete), puis soit "rapports" ("6/5", un par degre, croissants,
// le premier "1/1", tous sous le rapport de la periode), soit "division" (pas egaux par periode), "naturels" (pas des
// noms sans alteration, le premier a 0, croissants) et "alteration" (pas d'un diese).
bool lireAccordages (const Vue& v, const std::string& p, const Lecteur& l, Systeme& s)
{
    if (! v.isArray())
    {
        l.erreur (p, "attendu une liste d'accordages");
        return false;
    }
    const double periodeCents = 1200.0 * logarithme2 (s.rapport);
    for (uint32_t i = 0; i < v.size(); ++i)
    {
        const auto o = v[i];
        const std::string pa = p + "[" + std::to_string (i) + "].";
        if (! o.isObject())
        {
            l.erreur (p + "[" + std::to_string (i) + "]", "doit etre un objet");
            return false;
        }
        l.champsConnus (o, pa, { "id", "titre", "degres", "rapports", "division", "naturels", "alteration" });
        Accordage a;
        a.id = l.texte (o, pa, "id", true);
        a.titre = l.texte (o, pa, "titre", true);
        if (a.id.empty() || a.titre.empty())
            return false;
        if (a.id == "tempere" || accordageDe (s, a.id) != nullptr)
        {
            l.erreur (pa + "id", "\"" + a.id + "\" : deja pris (\"tempere\" est reserve)");
            return false;
        }
        if (! lireDegres (s, o, pa, "degres", true, l, a.degres))
            return false;
        std::set<int> classes;
        for (const auto& d : a.degres)
            classes.insert (s.classeRelative (d));
        if (static_cast<int> (a.degres.size()) != s.periode || static_cast<int> (classes.size()) != s.periode || a.degres.front() != Degre {})
        {
            l.erreur (pa + "degres", "attendu un degre par classe du systeme (" + std::to_string (s.periode) + "), chaque classe une fois, le 1 en tete");
            return false;
        }
        const bool parRapports = o.hasObjectMember ("rapports");
        const bool parDivision = o.hasObjectMember ("division");
        if (parRapports == parDivision)
        {
            l.erreur (pa + "rapports", "rapports ou division : l'un ou l'autre");
            return false;
        }
        if (parRapports)
        {
            std::vector<std::string> rapports;
            if (! l.textes (o, pa, "rapports", true, rapports))
                return false;
            bool bons = rapports.size() == a.degres.size();
            for (size_t k = 0; bons && k < rapports.size(); ++k)
            {
                const auto barre = rapports[k].find ('/');
                long long n = 0, d = 0;
                bons = barre != std::string::npos && barre > 0 && barre + 1 < rapports[k].size()
                       && rapports[k].find_first_not_of ("0123456789/") == std::string::npos;
                if (bons)
                {
                    n = std::stoll (rapports[k].substr (0, barre));
                    d = std::stoll (rapports[k].substr (barre + 1));
                    bons = n > 0 && d > 0 && n < 1000000 && d < 1000000;
                }
                if (bons)
                {
                    const double c = periodeCents * logarithme2 (static_cast<double> (n) / static_cast<double> (d)) / logarithme2 (s.rapport);
                    bons = c >= 0.0 && c < periodeCents && (k == 0 ? c == 0.0 : c > a.cents.back());
                    a.cents.push_back (c);
                }
            }
            if (! bons)
            {
                l.erreur (pa + "rapports", "attendu un rapport \"n/d\" par degre, le premier 1/1, croissants, sous la periode");
                return false;
            }
        }
        else
        {
            if (! l.entier (o, pa, "division", 1, periodeMax, a.division) || ! l.entier (o, pa, "alteration", 1, periodeMax, a.alteration)
                || ! l.entiers (o, pa, "naturels", a.naturels))
                return false;
            bool bons = static_cast<int> (a.naturels.size()) == s.nominaux() && a.naturels.front() == 0;
            for (size_t k = 1; bons && k < a.naturels.size(); ++k)
                bons = a.naturels[k] > a.naturels[k - 1];
            bons = bons && a.naturels.back() < a.division;
            if (! bons)
            {
                l.erreur (pa + "naturels", "attendu un pas par nom sans alteration, le premier 0, croissants, sous la division");
                return false;
            }
        }
        s.accordages.push_back (std::move (a));
    }
    return true;
}

void lireSysteme (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    if (! lireRegle (o, ou, l, base.regles, { "periode", "rapport", "reference", "naturels", "noms", "accords", "accordages" }))
        return;
    const std::string p = ou + ".";
    Systeme s;
    s.id = base.regles.back().id;

    bool ok = l.entier (o, p, "periode", 2, periodeMax, s.periode);
    ok = l.nombre (o, p, "rapport", 1.0, s.rapport) && ok;

    if (! o.hasObjectMember ("reference") || ! o["reference"].isObject())
    {
        l.erreur (p + "reference", "manquant, ou pas un objet");
        ok = false;
    }
    else
    {
        l.champsConnus (o["reference"], p + "reference.", { "pas", "hz" });
        ok = l.entier (o["reference"], p + "reference.", "pas", -100000, 100000, s.pasReference) && ok;
        ok = l.nombre (o["reference"], p + "reference.", "hz", 0.0, s.hzReference) && ok;
    }

    if (! l.entiers (o, p, "naturels", s.naturels) || ! ok)
        return;
    bool croissants = ! s.naturels.empty() && s.naturels.front() >= 0 && s.naturels.back() < s.periode;
    for (size_t i = 1; i < s.naturels.size(); ++i)
        croissants = croissants && s.naturels[i] > s.naturels[i - 1];
    if (! croissants)
    {
        l.erreur (p + "naturels", "attendu des pas strictement croissants, de 0 a periode - 1");
        return;
    }

    if (! o.hasObjectMember ("noms") || ! o["noms"].isObject() || o["noms"].size() == 0)
    {
        l.erreur (p + "noms", "manquant : un objet langue -> liste des noms de notes");
        return;
    }
    for (uint32_t i = 0; i < o["noms"].size(); ++i)
    {
        const std::string langue = o["noms"].getObjectMemberAt (i).name;
        std::vector<std::string> liste;
        bool bons = l.textes (o["noms"], p + "noms.", langue.c_str(), true, liste) && liste.size() == s.naturels.size();
        for (const auto& n : liste)
            bons = bons && ! n.empty();
        if (! bons)
        {
            l.erreur (p + "noms." + langue, "attendu " + std::to_string (s.naturels.size()) + " noms non vides");
            return;
        }
        s.noms.emplace_back (langue, std::move (liste));
    }

    if (! o.hasObjectMember ("accords") || ! o["accords"].isObject())
    {
        l.erreur (p + "accords", "manquant, ou pas un objet");
        return;
    }
    const auto a = o["accords"];
    const std::string pa = p + "accords.";
    l.champsConnus (a, pa, { "saut", "figures", "alias", "qualites" });
    if (! l.entier (a, pa, "saut", 1, s.nominaux(), s.saut))
        return;

    bool listes = a.hasObjectMember ("figures") && a["figures"].isArray();
    for (uint32_t i = 0; listes && i < a["figures"].size(); ++i)
    {
        std::vector<std::string> f;
        const auto v = a["figures"][i];
        listes = v.isArray() && v.size() > 0;
        for (uint32_t k = 0; listes && k < v.size(); ++k)
        {
            listes = v[k].isString();
            if (listes)
                f.emplace_back (v[k].getString());
        }
        listes = listes && s.figuresPour (static_cast<int> (f.size())) == nullptr;
        s.figures.push_back (std::move (f));
    }
    if (! listes)
    {
        l.erreur (pa + "figures", "attendu une liste de listes de textes, une seule par nombre de sons");
        return;
    }

    if (a.hasObjectMember ("alias"))
    {
        bool paires = a["alias"].isArray();
        for (uint32_t i = 0; paires && i < a["alias"].size(); ++i)
        {
            const auto v = a["alias"][i];
            paires = v.isArray() && v.size() == 2 && v[0].isString() && v[1].isString() && ! v[0].getString().empty();
            if (paires)
                s.alias.emplace_back (v[0].getString(), v[1].getString());
        }
        if (! paires)
        {
            l.erreur (pa + "alias", "attendu une liste de paires [\"ecrit\", \"compris\"]");
            return;
        }
    }

    if (! a.hasObjectMember ("qualites") || ! a["qualites"].isArray() || a["qualites"].size() == 0)
    {
        l.erreur (pa + "qualites", "manquant, ou pas une liste");
        return;
    }
    std::set<std::string> ecritures;
    std::set<std::vector<int>> formes;
    for (uint32_t i = 0; i < a["qualites"].size(); ++i)
    {
        const auto v = a["qualites"][i];
        const std::string pq = pa + "qualites[" + std::to_string (i) + "]";
        if (! v.isObject())
        {
            l.erreur (pq, "doit etre un objet");
            return;
        }
        l.champsConnus (v, pq + ".", { "sons", "casse", "marque", "suffixe", "pas", "degres", "fixe", "classique", "retard" });
        Qualite q;
        const auto casse = l.texte (v, pq + ".", "casse", true);
        q.marque = l.texte (v, pq + ".", "marque", false);
        q.suffixe = l.texte (v, pq + ".", "suffixe", false);
        q.classique = l.texte (v, pq + ".", "classique", false);
        q.retard = l.texte (v, pq + ".", "retard", false);
        if (casse != "majuscule" && casse != "minuscule")
        {
            l.erreur (pq + ".casse", "attendu majuscule ou minuscule");
            return;
        }
        q.majuscule = casse == "majuscule";
        if (v.hasObjectMember ("fixe"))
        {
            if (! v["fixe"].isBool())
            {
                l.erreur (pq + ".fixe", "attendu true ou false");
                return;
            }
            q.fixe = v["fixe"].getBool();
        }
        if (! l.entier (v, pq + ".", "sons", 2, s.nominaux(), q.sons))
            return;
        if (v.hasObjectMember ("degres"))
        {
            // Une qualite "propre" dit ses sons un a un, en degres au-dessus de la fondamentale : "4 5" pour sus4.
            if (v.hasObjectMember ("pas"))
            {
                l.erreur (pq + ".degres", "pas ou degres : l'un ou l'autre, pas les deux");
                return;
            }
            std::vector<Degre> degres;
            if (! lireDegres (s, v, pq + ".", "degres", true, l, degres))
                return;
            for (const auto& d : degres)
            {
                q.pas.push_back (s.pasRelatif (d));
                q.noms.push_back (d.nominal);
            }
            bool bons = static_cast<int> (degres.size()) == q.sons - 1 && q.pas.front() > 0 && q.pas.back() < s.periode && q.noms.front() > 0;
            for (size_t k = 1; k < q.pas.size(); ++k)
                bons = bons && q.pas[k] > q.pas[k - 1] && q.noms[k] > q.noms[k - 1];
            if (! bons)
            {
                l.erreur (pq + ".degres", "attendu sons - 1 degres au-dessus de la fondamentale, du plus bas au plus haut, sans le 1 "
                                              "(\"4 5\" pour un accord de quarte et quinte)");
                return;
            }
            q.propre = true;
        }
        else
        {
            if (! l.entiers (v, pq + ".", "pas", q.pas))
                return;
            bool bons = static_cast<int> (q.pas.size()) == q.sons - 1 && q.pas.front() > 0 && q.pas.back() < s.periode;
            for (size_t k = 1; k < q.pas.size(); ++k)
                bons = bons && q.pas[k] > q.pas[k - 1];
            if (! bons)
            {
                l.erreur (pq + ".pas", "attendu sons - 1 pas strictement croissants, entre 1 et periode - 1");
                return;
            }
            // Empilement du systeme : un son tous les "saut" noms.
            for (size_t k = 0; k < q.pas.size(); ++k)
                q.noms.push_back (s.saut * static_cast<int> (k + 1));
        }
        const auto* figures = s.figuresPour (q.sons);
        if (figures == nullptr)
        {
            l.erreur (pq + ".sons", "aucune liste de figures pour " + std::to_string (q.sons) + " sons");
            return;
        }
        // Deux qualites ne doivent ni s'ecrire pareil ni sonner pareil : la lecture et l'ecriture seraient ambigues.
        for (const auto& f : *figures)
            if (! ecritures.insert (casse + " " + q.marque + f + q.suffixe).second)
            {
                l.erreur (pq + ".marque", "\"" + q.marque + f + q.suffixe + "\" s'ecrit deja ainsi dans cette casse");
                return;
            }
        // L'ecriture classique et le retard sont reserves aux qualites qui disent leurs sons un a un,
        // et ne doivent se confondre avec aucune autre ecriture de la meme casse.
        for (const auto* autre : { &q.classique, &q.retard })
        {
            if (autre->empty())
                continue;
            if (! v.hasObjectMember ("degres"))
            {
                l.erreur (pq + (autre == &q.classique ? ".classique" : ".retard"), "reserve a une qualite ecrite par ses \"degres\"");
                return;
            }
            if (! ecritures.insert (casse + " " + *autre).second)
            {
                l.erreur (pq + (autre == &q.classique ? ".classique" : ".retard"), "\"" + *autre + "\" s'ecrit deja ainsi dans cette casse");
                return;
            }
        }
        if (! formes.insert (q.pas).second)
        {
            l.erreur (pq + ".pas", "une autre qualite a deja ces pas");
            return;
        }
        s.qualites.push_back (std::move (q));
    }
    std::string exemple;
    if (! seRelit (s, exemple))
    {
        l.erreur (p + "accords", "\"" + exemple + "\" ne se relit pas a l'identique : un nom de note, une marque, une figure ou "
                                     "un alias rend la lecture ambigue");
        return;
    }
    if (o.hasObjectMember ("accordages") && ! lireAccordages (o["accordages"], p + "accordages", l, s))
        return;
    base.systemes.push_back (std::move (s));
}

void lireFamille (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    if (! lireRegle (o, ou, l, base.regles, { "systeme", "degres", "modes" }))
        return;
    const std::string p = ou + ".";
    const std::string famille = base.regles.back().id;
    const auto idSysteme = l.texte (o, p, "systeme", true);
    const auto* s = base.systeme (idSysteme);
    if (s == nullptr)
    {
        if (! idSysteme.empty())
            l.erreur (p + "systeme", "\"" + idSysteme + "\" : systeme inconnu (il doit etre lu avant, dans \"systemes\")");
        return;
    }

    std::vector<Degre> parent;
    if (! lireDegres (*s, o, p, "degres", true, l, parent))
        return;
    if (! montant (*s, parent))
    {
        l.erreur (p + "degres", "attendu un chemin montant qui part de 1 et reste dans la periode");
        return;
    }
    if (! o.hasObjectMember ("modes") || ! o["modes"].isArray() || o["modes"].size() == 0)
    {
        l.erreur (p + "modes", "manquant, ou pas une liste");
        return;
    }

    const int cardinal = static_cast<int> (parent.size());
    for (uint32_t i = 0; i < o["modes"].size(); ++i)
    {
        const auto v = o["modes"][i];
        const std::string pm = p + "modes[" + std::to_string (i) + "]";
        if (! v.isObject())
        {
            l.erreur (pm, "doit etre un objet");
            continue;
        }
        l.champsConnus (v, pm + ".", { "id", "nom", "alias", "rotation", "degres", "descendants", "poids" });
        Mode m;
        m.famille = famille;
        m.systeme = s->id;
        m.id = l.texte (v, pm + ".", "id", true);
        m.nom = l.texte (v, pm + ".", "nom", true);
        l.textes (v, pm + ".", "alias", false, m.alias);
        for (const auto& nom : m.alias)
            if (! idValide (nom))
                l.erreur (pm + ".alias", "\"" + nom + "\" : minuscules sans accent, chiffres et tirets simples seulement");
        if (! m.id.empty() && ! idValide (m.id))
            l.erreur (pm + ".id", "\"" + m.id + "\" : minuscules sans accent, chiffres et tirets simples seulement");
        if (! l.entier (v, pm + ".", "rotation", 0, cardinal - 1, m.rotation)
            || ! lireDegres (*s, v, pm + ".", "degres", true, l, m.degres))
            continue;

        // Le mode est la rotation annoncee de sa famille : memes hauteurs et meme orthographe.
        std::vector<Degre> attendu;
        for (int k = 0; k < cardinal; ++k)
            attendu.push_back (s->ecart (parent[static_cast<size_t> ((k + m.rotation) % cardinal)],
                                         parent[static_cast<size_t> (m.rotation)]));
        const auto gamme = gammeDe (*s, attendu);
        if (! montant (*s, attendu) || ! gamme)
        {
            l.erreur (pm + ".rotation", "la rotation " + std::to_string (m.rotation) + " ne s'ecrit pas comme un chemin montant "
                                            "depuis 1 (elle donnerait \"" + ecrireDegres (*s, attendu) + "\")");
            continue;
        }
        if (m.degres != attendu)
        {
            l.erreur (pm + ".degres", "\"" + ecrireDegres (*s, m.degres) + "\" n'est pas la rotation " + std::to_string (m.rotation)
                                          + " de la famille : attendu \"" + ecrireDegres (*s, attendu) + "\"");
            continue;
        }
        m.gamme = *gamme;

        if (v.hasObjectMember ("descendants") && lireDegres (*s, v, pm + ".", "descendants", true, l, m.descendants))
            for (const auto& d : m.descendants)
                if (! m.gamme.contient (s->pasRelatif (d)))
                {
                    l.erreur (pm + ".descendants", "\"" + s->ecrireDegre (d) + "\" n'est pas un son du mode");
                    break;
                }
        if (v.hasObjectMember ("poids"))
        {
            const auto poids = v["poids"];
            const auto lirePoids = [&] (const char* nom, std::vector<double>& cible) {
                bool bons = poids.isObject() && poids.hasObjectMember (nom) && poids[nom].isArray()
                            && static_cast<int> (poids[nom].size()) == cardinal;
                for (uint32_t k = 0; bons && k < poids[nom].size(); ++k)
                {
                    bons = poids[nom][k].isInt() || poids[nom][k].isFloat();
                    if (bons)
                        cible.push_back (poids[nom][k].getWithDefault<double> (0.0));
                }
                if (! bons)
                    l.erreur (pm + ".poids." + nom, "attendu un nombre par degre du mode");
            };
            if (poids.isObject())
                l.champsConnus (poids, pm + ".poids.", { "melodie", "harmonie" });
            lirePoids ("melodie", m.poidsMelodie);
            lirePoids ("harmonie", m.poidsHarmonie);
        }
        base.modes.push_back (std::move (m));
    }
}

// ---------------------------------------------------------------------------------------------
// Tables de comptage (FORMAT.md, "Tables").

constexpr int longueurMaxSuites = 8;
constexpr std::int64_t compteMax = 1000000000000LL; // au-dela, ce n'est plus un comptage

bool dateValide (const std::string& t) // "2026-12-01"
{
    if (t.size() != 10)
        return false;
    for (size_t i = 0; i < t.size(); ++i)
        if (i == 4 || i == 7 ? t[i] != '-' : (t[i] < '0' || t[i] > '9'))
            return false;
    const int mois = (t[5] - '0') * 10 + (t[6] - '0');
    const int jour = (t[8] - '0') * 10 + (t[9] - '0');
    return mois >= 1 && mois <= 12 && jour >= 1 && jour <= 31;
}

bool empreinteValide (const std::string& t) // sha256 : 64 chiffres hexadecimaux en minuscules
{
    if (t.size() != 64)
        return false;
    for (char c : t)
        if (! ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            return false;
    return true;
}

bool lireCorpus (const Vue& o, const std::string& ou, const Lecteur& l, Corpus& corpus)
{
    if (! o.hasObjectMember ("corpus") || ! o["corpus"].isObject())
    {
        l.erreur (ou + "corpus", "manquant, ou pas un objet : une table dit d'ou elle vient");
        return false;
    }
    const auto c = o["corpus"];
    const std::string p = ou + "corpus.";
    l.champsConnus (c, p, { "nom", "version", "recupere", "analyses", "morceaux", "script", "archives" });
    corpus.nom = l.texte (c, p, "nom", true);
    corpus.version = l.texte (c, p, "version", true);
    corpus.recupere = l.texte (c, p, "recupere", true);
    corpus.script = l.texte (c, p, "script", true);
    bool ok = ! corpus.nom.empty() && ! corpus.version.empty() && ! corpus.recupere.empty() && ! corpus.script.empty();
    if (! corpus.recupere.empty() && ! dateValide (corpus.recupere))
    {
        l.erreur (p + "recupere", "\"" + corpus.recupere + "\" : attendu une date comme 2026-12-01");
        ok = false;
    }
    ok = l.entier (c, p, "analyses", 1, 100000000, corpus.analyses) && ok;
    ok = l.entier (c, p, "morceaux", 1, 100000000, corpus.morceaux) && ok;
    if (ok && corpus.morceaux > corpus.analyses)
    {
        l.erreur (p + "morceaux", "plus de morceaux que d'analyses");
        ok = false;
    }
    if (! c.hasObjectMember ("archives") || ! c["archives"].isArray() || c["archives"].size() == 0)
    {
        l.erreur (p + "archives", "manquant : la liste des fichiers comptes, avec leur adresse et leur empreinte");
        return false;
    }
    for (uint32_t i = 0; i < c["archives"].size(); ++i)
    {
        const auto a = c["archives"][i];
        const std::string pa = p + "archives[" + std::to_string (i) + "]";
        if (! a.isObject())
        {
            l.erreur (pa, "doit etre un objet");
            ok = false;
            continue;
        }
        l.champsConnus (a, pa + ".", { "url", "sha256" });
        Archive archive { l.texte (a, pa + ".", "url", true), l.texte (a, pa + ".", "sha256", true) };
        if (archive.url.rfind ("https://", 0) != 0 && archive.url.rfind ("http://", 0) != 0)
        {
            if (! archive.url.empty())
                l.erreur (pa + ".url", "attendu une adresse http ou https");
            ok = false;
        }
        if (! empreinteValide (archive.sha256))
        {
            if (! archive.sha256.empty())
                l.erreur (pa + ".sha256", "attendu 64 chiffres hexadecimaux en minuscules");
            ok = false;
        }
        corpus.archives.push_back (std::move (archive));
    }
    return ok;
}

std::string ecrireSuite (const Comptage& c, const std::vector<int>& suite)
{
    std::string t;
    for (int k : suite)
        t += (t.empty() ? "" : " ") + c.ecrits[static_cast<size_t> (k)];
    return t;
}

// Lit les symboles d'un comptage : des degres, ou des accords en ecriture de reference.
// Chacun doit se relire a l'identique, et deux symboles ne peuvent pas designer la meme chose.
bool lireSymboles (const Vue& v, const std::string& ou, const Lecteur& l, const Systeme& s, Comptage& c)
{
    if (! l.textes (v, ou, "symboles", true, c.ecrits))
        return false;
    if (c.ecrits.empty())
    {
        l.erreur (ou + "symboles", "liste vide");
        return false;
    }
    std::set<std::pair<int, int>> vus; // classe de la fondamentale, rang de la qualite (-1 pour un degre)
    for (size_t i = 0; i < c.ecrits.size(); ++i)
    {
        const auto& ecrit = c.ecrits[i];
        const std::string ps = ou + "symboles[" + std::to_string (i) + "]";
        std::pair<int, int> cle;
        if (c.enAccords)
        {
            const auto lu = lireAccordReference (s, ecrit);
            if (! lu)
            {
                l.erreur (ps, "\"" + ecrit + "\" : " + lu.erreur);
                return false;
            }
            const auto& a = *lu.valeur;
            if (a.sur || a.renversement != 0 || ecrireAccordReference (s, a) != ecrit || s.reduire (a.fondamentale) != a.fondamentale)
            {
                l.erreur (ps, "\"" + ecrit + "\" : attendu un accord a l'etat fondamental en ecriture de reference, "
                              "sans accord applique");
                return false;
            }
            c.accords.push_back (a);
            cle = { s.classeRelative (a.fondamentale), a.qualite };
        }
        else
        {
            const auto d = s.lireDegre (ecrit);
            if (! d || d->nominal >= s.nominaux() || s.ecrireDegre (*d) != ecrit)
            {
                l.erreur (ps, "\"" + ecrit + "\" : attendu un degre comme 1, b3 ou #4, de 1 a " + std::to_string (s.nominaux()));
                return false;
            }
            c.degres.push_back (*d);
            cle = { s.classeRelative (*d), -1 };
        }
        if (! vus.insert (cle).second)
        {
            l.erreur (ps, "\"" + ecrit + "\" designe la meme chose qu'un symbole deja lu");
            return false;
        }
    }
    return true;
}

void lireComptage (const Vue& v, const std::string& ou, const Lecteur& l, const Systeme& s, const Corpus& corpus, Table& table)
{
    if (! v.isObject())
    {
        l.erreur (ou, "doit etre un objet");
        return;
    }
    const std::string p = ou + ".";
    l.champsConnus (v, p, { "nom", "genre", "symboles", "passages", "hors", "suites" });
    Comptage c;
    c.nom = l.texte (v, p, "nom", true);
    if (! c.nom.empty() && ! idValide (c.nom))
        l.erreur (p + "nom", "\"" + c.nom + "\" : minuscules sans accent, chiffres et tirets simples seulement");
    if (table.comptage (c.nom) != nullptr)
        l.erreur (p + "nom", "\"" + c.nom + "\" existe deja dans cette table");
    const auto genre = l.texte (v, p, "genre", true);
    if (genre != "degres" && genre != "accords")
    {
        if (! genre.empty())
            l.erreur (p + "genre", "\"" + genre + "\" : attendu degres ou accords");
        return;
    }
    c.enAccords = genre == "accords";
    if (! lireSymboles (v, p, l, s, c))
        return;
    const int symboles = static_cast<int> (c.ecrits.size());

    if (! v.hasObjectMember ("passages") || ! v["passages"].isInt())
    {
        l.erreur (p + "passages", "manquant, ou pas un nombre entier");
        return;
    }
    c.passages = v["passages"].getWithDefault<int64_t> (0);

    if (v.hasObjectMember ("hors"))
    {
        const auto h = v["hors"];
        bool ok = h.isArray();
        std::set<std::string> raisons;
        for (uint32_t i = 0; ok && i < h.size(); ++i)
        {
            ok = h[i].isArray() && h[i].size() == 2 && h[i][0].isString() && h[i][1].isInt();
            if (! ok)
                break;
            const std::string raison (h[i][0].getString());
            const auto nombre = h[i][1].getWithDefault<int64_t> (0);
            ok = ! raison.empty() && nombre >= 1 && nombre <= compteMax && raisons.insert (raison).second;
            c.hors.emplace_back (raison, nombre);
        }
        if (! ok)
        {
            l.erreur (p + "hors", "attendu une liste de paires [\"raison\", nombre], chaque raison une seule fois");
            return;
        }
    }

    if (! v.hasObjectMember ("suites") || ! v["suites"].isArray() || v["suites"].size() == 0
        || v["suites"].size() > static_cast<uint32_t> (longueurMaxSuites))
    {
        l.erreur (p + "suites", "attendu de 1 a " + std::to_string (longueurMaxSuites)
                                    + " listes : les suites de un symbole, puis de deux, puis de trois...");
        return;
    }
    const auto suites = v["suites"];
    for (uint32_t n = 0; n < suites.size(); ++n)
    {
        const int longueur = static_cast<int> (n) + 1;
        const std::string pn = p + "suites[" + std::to_string (n) + "]";
        if (! suites[n].isArray())
        {
            l.erreur (pn, "doit etre une liste de lignes");
            return;
        }
        std::vector<Ligne> lignes;
        lignes.reserve (suites[n].size());
        for (uint32_t i = 0; i < suites[n].size(); ++i)
        {
            const auto ligne = suites[n][i];
            const std::string pl = pn + "[" + std::to_string (i) + "]";
            bool forme = ligne.isArray() && static_cast<int> (ligne.size()) == longueur + 2;
            for (uint32_t k = 0; forme && k < ligne.size(); ++k)
                forme = ligne[k].isInt();
            if (! forme)
            {
                l.erreur (pl, "attendu " + std::to_string (longueur) + " symbole(s), puis occurrences et analyses, en nombres entiers");
                return;
            }
            Ligne lue;
            for (int k = 0; k < longueur; ++k)
            {
                const auto rang = ligne[static_cast<uint32_t> (k)].getWithDefault<int64_t> (-1);
                if (rang < 0 || rang >= symboles)
                {
                    l.erreur (pl, "symbole " + std::to_string (rang) + " : le comptage en a " + std::to_string (symboles)
                                      + ", numerotes depuis 0");
                    return;
                }
                if (! lue.suite.empty() && lue.suite.back() == static_cast<int> (rang))
                {
                    l.erreur (pl, "deux fois de suite le meme symbole : deux accords identiques qui se suivent n'en font qu'un");
                    return;
                }
                lue.suite.push_back (static_cast<int> (rang));
            }
            lue.occurrences = ligne[static_cast<uint32_t> (longueur)].getWithDefault<int64_t> (0);
            const auto analyses = ligne[static_cast<uint32_t> (longueur + 1)].getWithDefault<int64_t> (0);
            if (lue.occurrences < 1 || lue.occurrences > compteMax)
            {
                l.erreur (pl, "occurrences : attendu de 1 a " + std::to_string (compteMax));
                return;
            }
            if (analyses < 1 || analyses > lue.occurrences || analyses > corpus.analyses)
            {
                l.erreur (pl, "analyses : attendu de 1 au nombre d'occurrences, sans depasser les "
                                  + std::to_string (corpus.analyses) + " analyses du corpus");
                return;
            }
            lue.analyses = static_cast<int> (analyses);
            if (! lignes.empty() && ! (lignes.back().suite < lue.suite))
            {
                l.erreur (pl, "\"" + ecrireSuite (c, lue.suite) + "\" : lignes non triees, ou suite en double");
                return;
            }
            lignes.push_back (std::move (lue));
        }
        c.suites.push_back (std::move (lignes));
    }

    // Chaque symbole sert au moins une fois.
    if (static_cast<int> (c.suites[0].size()) != symboles)
    {
        l.erreur (p + "suites[0]", "attendu une ligne par symbole : un symbole qui n'est jamais compte n'a rien a faire ici");
        return;
    }

    // Les longueurs se tiennent entre elles. Une suite de n accords contient deux suites de n - 1 :
    // elle ne peut etre ni plus frequente qu'elles, ni presente dans plus d'analyses. Et une suite
    // n'a qu'un accord suivant a la fois : ses prolongements ne peuvent pas la depasser.
    for (size_t n = 1; n < c.suites.size(); ++n)
    {
        const std::string pn = p + "suites[" + std::to_string (n) + "]";
        std::map<std::vector<int>, std::int64_t> parDebut, parFin;
        for (const auto& ligne : c.suites[n])
        {
            const std::vector<int> debut (ligne.suite.begin(), ligne.suite.end() - 1);
            const std::vector<int> fin (ligne.suite.begin() + 1, ligne.suite.end());
            for (const auto* partie : { &debut, &fin })
            {
                const auto* courte = c.trouver (*partie);
                if (courte == nullptr || courte->analyses < ligne.analyses)
                {
                    l.erreur (pn, "\"" + ecrireSuite (c, ligne.suite) + "\" : la suite \"" + ecrireSuite (c, *partie)
                                      + "\" qu'elle contient " + (courte == nullptr ? "n'est pas comptee" : "est dans moins d'analyses qu'elle"));
                    return;
                }
            }
            parDebut[debut] += ligne.occurrences;
            parFin[fin] += ligne.occurrences;
        }
        for (const auto* sommes : { &parDebut, &parFin })
            for (const auto& [courte, somme] : *sommes)
                if (somme > c.occurrences (courte))
                {
                    l.erreur (pn, "\"" + ecrireSuite (c, courte) + "\" est comptee " + std::to_string (c.occurrences (courte))
                                      + " fois, ses prolongements " + std::to_string (somme) + " fois");
                    return;
                }
    }

    // Un passage de k accords donne k suites de un, k - 1 suites de deux, k - 2 suites de trois...
    // Le total d'une longueur moins celui de la suivante = le nombre de passages assez longs pour
    // la suivante : il part du nombre de passages et ne peut que baisser.
    if (c.longueur() == 1)
    {
        if (c.passages < 1 || c.passages > c.total (1))
        {
            l.erreur (p + "passages", "vaut " + std::to_string (c.passages) + " : attendu de 1 au total des suites de un");
            return;
        }
    }
    else
    {
        if (c.passages != c.total (1) - c.total (2))
        {
            l.erreur (p + "passages", "vaut " + std::to_string (c.passages) + " : le total des suites de un moins celui des "
                                          "suites de deux donne " + std::to_string (c.total (1) - c.total (2)));
            return;
        }
        auto avant = c.passages;
        for (int n = 2; n < c.longueur(); ++n)
        {
            const auto assezLongs = c.total (n) - c.total (n + 1);
            if (assezLongs < 0 || assezLongs > avant)
            {
                l.erreur (p + "suites[" + std::to_string (n) + "]", "les totaux ne se tiennent pas d'une longueur a l'autre");
                return;
            }
            avant = assezLongs;
        }
    }
    table.comptages.push_back (std::move (c));
}

void lireTable (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    const auto erreursAvant = base.erreurs.size();
    if (! lireRegle (o, ou, l, base.regles, { "systeme", "corpus", "comptages" }))
        return;
    const std::string p = ou + ".";
    Table table;
    table.id = base.regles.back().id;
    table.fichier = l.fichier;
    table.systeme = l.texte (o, p, "systeme", true);
    const auto* s = base.systeme (table.systeme);
    if (s == nullptr)
    {
        if (! table.systeme.empty())
            l.erreur (p + "systeme", "\"" + table.systeme + "\" : systeme inconnu (il doit etre lu avant, dans \"systemes\")");
        return;
    }
    if (! lireCorpus (o, p, l, table.corpus))
        return;
    if (! o.hasObjectMember ("comptages") || ! o["comptages"].isArray() || o["comptages"].size() == 0)
    {
        l.erreur (p + "comptages", "manquant, ou pas une liste");
        return;
    }
    for (uint32_t i = 0; i < o["comptages"].size(); ++i)
        lireComptage (o["comptages"][i], p + "comptages[" + std::to_string (i) + "]", l, *s, table.corpus, table);
    if (base.erreurs.size() == erreursAvant)
        base.tables.push_back (std::move (table));
}

// ---------------------------------------------------------------------------------------------
// Fonctions et profils de style (FORMAT.md, "Fonctions" et "Profils").

// Lit "1 3 5" comme des noms de degres : rangs depuis 0, tries, sans double. L'alteration est refusee.
bool lireNoms (const Systeme& s, const Vue& objet, const std::string& ou, const char* nom, const Lecteur& l,
               std::vector<int>& noms)
{
    std::vector<Degre> degres;
    if (! lireDegres (s, objet, ou, nom, true, l, degres))
        return false;
    for (const auto& d : degres)
    {
        if (d.alteration != 0 || d.nominal < 0 || d.nominal >= s.nominaux())
        {
            l.erreur (ou + nom, "\"" + s.ecrireDegre (d) + "\" : attendu un nom de degre sans alteration, de 1 a "
                                    + std::to_string (s.nominaux()));
            return false;
        }
        noms.push_back (d.nominal);
    }
    std::sort (noms.begin(), noms.end());
    if (std::adjacent_find (noms.begin(), noms.end()) != noms.end())
    {
        l.erreur (ou + nom, "un degre est ecrit deux fois");
        return false;
    }
    return true;
}

void lireFonction (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    const auto erreursAvant = base.erreurs.size();
    if (! lireRegle (o, ou, l, base.regles, { "systeme", "etiquettes", "exceptions" }))
        return;
    const std::string p = ou + ".";
    Fonction f;
    f.id = base.regles.back().id;
    f.systeme = l.texte (o, p, "systeme", true);
    const auto* s = base.systeme (f.systeme);
    if (s == nullptr)
    {
        if (! f.systeme.empty())
            l.erreur (p + "systeme", "\"" + f.systeme + "\" : systeme inconnu (il doit etre lu avant, dans \"systemes\")");
        return;
    }
    if (! o.hasObjectMember ("etiquettes") || ! o["etiquettes"].isArray() || o["etiquettes"].size() == 0)
    {
        l.erreur (p + "etiquettes", "manquant, ou pas une liste");
        return;
    }
    std::set<std::string> ids;
    for (uint32_t i = 0; i < o["etiquettes"].size(); ++i)
    {
        const auto v = o["etiquettes"][i];
        const std::string pe = p + "etiquettes[" + std::to_string (i) + "]";
        if (! v.isObject())
        {
            l.erreur (pe, "doit etre un objet");
            continue;
        }
        l.champsConnus (v, pe + ".", { "id", "nom", "degres", "declencheurs" });
        Etiquette e;
        e.id = l.texte (v, pe + ".", "id", true);
        e.nom = l.texte (v, pe + ".", "nom", true);
        if (! e.id.empty() && ! ids.insert (e.id).second)
            l.erreur (pe + ".id", "\"" + e.id + "\" existe deja dans cette fonction");
        if (! lireNoms (*s, v, pe + ".", "degres", l, e.degres) || ! lireNoms (*s, v, pe + ".", "declencheurs", l, e.declencheurs))
            continue;
        if (e.degres.empty())
            l.erreur (pe + ".degres", "vide");
        if (! std::includes (e.degres.begin(), e.degres.end(), e.declencheurs.begin(), e.declencheurs.end()))
            l.erreur (pe + ".declencheurs", "un declencheur n'est pas dans les degres de l'etiquette");
        f.etiquettes.push_back (std::move (e));
    }
    if (o.hasObjectMember ("exceptions"))
    {
        const auto x = o["exceptions"];
        if (! x.isArray())
            l.erreur (p + "exceptions", "doit etre une liste");
        else
            for (uint32_t i = 0; i < x.size(); ++i)
            {
                const std::string px = p + "exceptions[" + std::to_string (i) + "]";
                if (! x[i].isObject())
                {
                    l.erreur (px, "doit etre un objet");
                    continue;
                }
                l.champsConnus (x[i], px + ".", { "degres", "etiquette" });
                Exception e;
                e.etiquette = l.texte (x[i], px + ".", "etiquette", true);
                if (lireNoms (*s, x[i], px + ".", "degres", l, e.degres) && e.degres.empty())
                    l.erreur (px + ".degres", "vide");
                f.exceptions.push_back (std::move (e));
            }
    }
    if (base.erreurs.size() == erreursAvant)
        base.fonctions.push_back (std::move (f));
}

void lireProfil (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    const auto erreursAvant = base.erreurs.size();
    if (! lireRegle (o, ou, l, base.regles, { "systeme", "tables", "fonction", "style", "repetition", "acceleration" }))
        return;
    const std::string p = ou + ".";
    Profil profil;
    profil.id = base.regles.back().id;
    profil.systeme = l.texte (o, p, "systeme", true);
    if (! profil.systeme.empty() && base.systeme (profil.systeme) == nullptr)
        l.erreur (p + "systeme", "\"" + profil.systeme + "\" : systeme inconnu (il doit etre lu avant, dans \"systemes\")");
    l.textes (o, p, "tables", true, profil.tables);
    std::set<std::string> vues;
    for (const auto& id : profil.tables)
    {
        const auto* t = base.table (id);
        if (t == nullptr)
            l.erreur (p + "tables", "\"" + id + "\" : table inconnue (elle doit etre lue avant, dans \"tables\")");
        else if (t->systeme != profil.systeme)
            l.erreur (p + "tables", "\"" + id + "\" : la table n'est pas dans le systeme du profil");
        if (! vues.insert (id).second)
            l.erreur (p + "tables", "\"" + id + "\" est citee deux fois : ses comptes seraient doubles");
    }
    profil.style = l.texte (o, p, "style", false);
    if (! profil.style.empty() && profil.tables.empty())
        l.erreur (p + "style", "\"" + profil.style + "\" : un style repose sur au moins une table");
    for (const auto& autre : base.profils)
        if (! profil.style.empty() && autre.style == profil.style)
            l.erreur (p + "style", "\"" + profil.style + "\" : nom de style deja pris par le profil \"" + autre.id + "\"");
    // Rythme harmonique mesure (etape AD) : facultatifs, de 0 a 0,9 et de 0 a 1.
    const auto taux = [&] (const char* nom, double maxi, double& valeur) {
        if (! o.hasObjectMember (nom))
            return;
        const auto v = o[nom];
        const double x = v.isInt() || v.isFloat() ? v.getWithDefault<double> (-1.0) : -1.0;
        if (! std::isfinite (x) || x < 0.0 || x > maxi)
            l.erreur (p + nom, "attendu un nombre de 0 a " + std::to_string (maxi));
        else
            valeur = x;
    };
    taux ("repetition", 0.9, profil.repetition);
    taux ("acceleration", 1.0, profil.acceleration);
    if (profil.repetition > 0.0 && profil.tables.empty())
        l.erreur (p + "repetition", "une repetition mesuree repose sur au moins une table");
    profil.fonction = l.texte (o, p, "fonction", false);
    if (! profil.fonction.empty())
    {
        const auto* f = base.fonction (profil.fonction);
        if (f == nullptr)
            l.erreur (p + "fonction", "\"" + profil.fonction + "\" : fonction inconnue (elle doit etre lue avant, dans \"fonctions\")");
        else if (f->systeme != profil.systeme)
            l.erreur (p + "fonction", "\"" + profil.fonction + "\" : la fonction n'est pas dans le systeme du profil");
    }
    if (base.erreurs.size() == erreursAvant)
        base.profils.push_back (std::move (profil));
}
// Profils d'ecriture (FORMAT.md, "Profils d'ecriture").
void lireEcriture (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    const auto erreursAvant = base.erreurs.size();
    if (! lireRegle (o, ou, l, base.regles, { "systeme", "voix", "tessitures" }))
        return;
    const std::string p = ou + ".";
    ProfilEcriture e;
    e.id = base.regles.back().id;
    e.systeme = l.texte (o, p, "systeme", true);
    const auto* s = base.systeme (e.systeme);
    if (s == nullptr)
    {
        if (! e.systeme.empty())
            l.erreur (p + "systeme", "\"" + e.systeme + "\" : systeme inconnu (il doit etre lu avant, dans \"systemes\")");
        return;
    }
    if (o.hasObjectMember ("voix"))
        l.entier (o, p, "voix", 2, 16, e.voix);
    if (! o.hasObjectMember ("tessitures") || ! o["tessitures"].isArray() || o["tessitures"].size() == 0)
    {
        l.erreur (p + "tessitures", "manquant, ou pas une liste");
        return;
    }
    const auto ts = o["tessitures"];
    for (uint32_t i = 0; i < ts.size(); ++i)
    {
        const std::string pt = p + "tessitures[" + std::to_string (i) + "]";
        const auto v = ts[i];
        if (! v.isArray() || v.size() != 2 || ! v[0].isString() || ! v[1].isString())
        {
            l.erreur (pt, "attendu deux notes avec leur octave, la plus grave d'abord : [\"fa2\", \"sol5\"]");
            continue;
        }
        const auto bas = lireHauteur (*s, v[0].getString());
        const auto haut = lireHauteur (*s, v[1].getString());
        if (! bas || ! haut)
        {
            l.erreur (pt, "une note ne se lit pas (nom, alterations, puis octave : \"fa2\", \"sib-1\")");
            continue;
        }
        if (*haut <= *bas)
        {
            l.erreur (pt, "la seconde note doit etre plus aigue que la premiere");
            continue;
        }
        e.tessitures.push_back ({ *bas, *haut });
    }
    if (e.voix > 0 && e.tessitures.size() != 1 && static_cast<int> (e.tessitures.size()) != e.voix)
        l.erreur (p + "tessitures", "une seule tessiture, ou une par voix (" + std::to_string (e.voix) + ")");
    if (e.voix == 0 && e.tessitures.size() != 1)
        l.erreur (p + "tessitures", "sans nombre de voix impose, une seule tessiture, commune a toutes les voix");
    if (base.erreurs.size() == erreursAvant)
        base.ecritures.push_back (std::move (e));
}

// Motifs de jeu d'accords (FORMAT.md, "Motifs").
void lireMotif (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    const auto erreursAvant = base.erreurs.size();
    if (! lireRegle (o, ou, l, base.regles, { "mesure", "pas", "mesures", "duree", "swing", "gate", "groupe", "voix" }))
        return;
    const std::string p = ou + ".";
    Motif m;
    m.id = base.regles.back().id;
    const auto mesure = l.texte (o, p, "mesure", true);
    if (mesure == "2/4" || mesure == "3/4" || mesure == "4/4" || mesure == "2/2" || mesure == "6/8" || mesure == "12/8")
    {
        const auto barre = mesure.find ('/');
        m.temps = std::stoi (mesure.substr (0, barre));
        m.unite = std::stoi (mesure.substr (barre + 1));
    }
    else if (! mesure.empty())
        l.erreur (p + "mesure", "\"" + mesure + "\" : attendu 2/4, 3/4, 4/4, 2/2, 6/8 ou 12/8");
    l.entier (o, p, "pas", 1, 64, m.pas);
    if (o.hasObjectMember ("mesures"))
        l.entier (o, p, "mesures", 1, 4, m.mesures);
    if (o.hasObjectMember ("duree"))
    {
        const auto d = l.texte (o, p, "duree", true);
        if (d == "accord")
            m.dureeAccord = true;
        else if (! d.empty())
            l.erreur (p + "duree", "\"" + d + "\" : attendu \"accord\", ou pas de champ (la grille dure ses mesures)");
    }
    if (o.hasObjectMember ("swing"))
        l.entier (o, p, "swing", 50, 75, m.swing);
    if (o.hasObjectMember ("gate"))
        l.entier (o, p, "gate", 5, 100, m.gate);
    if (o.hasObjectMember ("groupe"))
    {
        // Un groupe est une notice de la base (regle "groupe-motif-...", lue avant les motifs) : son titre est
        // l'intitule du menu, l'ordre des groupes est celui de la base.
        m.groupe = l.texte (o, p, "groupe", true);
        const auto* g = m.groupe.empty() ? nullptr : base.trouver (m.groupe);
        if (! m.groupe.empty() && (g == nullptr || m.groupe.rfind ("groupe-motif-", 0) != 0))
            l.erreur (p + "groupe", "\"" + m.groupe + "\" : attendu l'identifiant d'une regle \"groupe-motif-...\" de la base");
    }
    if (m.swing != 50 && m.pas % 2 != 0)
        l.erreur (p + "swing", "le swing retarde le second pas de chaque paire : il faut un nombre de pas pair");
    if (! o.hasObjectMember ("voix") || ! o["voix"].isObject() || o["voix"].size() == 0)
        l.erreur (p + "voix", "manquant, ou pas un objet de lignes (\"A\", \"B\", \"H\", \"1\" a \"8\")");
    else
    {
        const auto v = o["voix"];
        bool frappe = false;
        for (uint32_t i = 0; i < v.size(); ++i)
        {
            const auto membre = v.getObjectMemberAt (i);
            const std::string voix (membre.name);
            const std::string pv = p + "voix." + voix;
            const bool connue = voix == "A" || voix == "B" || voix == "H" || (voix.size() == 1 && voix[0] >= '1' && voix[0] <= '8');
            if (! connue)
            {
                l.erreur (pv, "ligne inconnue : attendu A, B, H ou 1 a 8");
                continue;
            }
            if (! membre.value.isString())
            {
                l.erreur (pv, "doit etre un texte (la grille)");
                continue;
            }
            std::string grille;
            bool ok = true;
            for (char c : std::string (membre.value.getString()))
            {
                if (c == ' ')
                    continue;
                ok = ok && (c == 'X' || c == 'x' || c == 'g' || c == '-' || c == '.');
                grille += c;
            }
            if (! ok)
            {
                l.erreur (pv, "symbole inconnu : attendu X, x, g, - ou . (espaces permis)");
                continue;
            }
            if (static_cast<int> (grille.size()) != m.pas)
            {
                l.erreur (pv, std::to_string (grille.size()) + " pas, attendu " + std::to_string (m.pas));
                continue;
            }
            if (! grille.empty() && grille.front() == '-')
            {
                l.erreur (pv, "une grille ne commence pas par une tenue : rien n'est tenu avant le premier pas");
                continue;
            }
            for (char c : grille)
                frappe = frappe || c == 'X' || c == 'x' || c == 'g';
            m.lignes.push_back ({ voix, grille });
        }
        int frappes = 0;
        for (const auto& ligne : m.lignes)
            for (char c : ligne.grille)
                frappes += c == 'X' || c == 'x' || c == 'g' ? 1 : 0;
        if (frappes > 64)
            l.erreur (p + "voix", std::to_string (frappes) + " attaques : 64 au plus (taille de la table du plugin)");
        if (! frappe && m.lignes.size() == v.size())
            l.erreur (p + "voix", "aucune attaque : le motif ne jouerait rien");
    }
    if (base.erreurs.size() == erreursAvant)
        base.motifs.push_back (std::move (m));
}


// Un patron ou un remplissage de batterie (FORMAT.md, "Batterie" ; regle batterie-lecture).
void lirePatron (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    const auto erreursAvant = base.erreurs.size();
    if (! lireRegle (o, ou, l, base.regles, { "type", "style", "pas", "mesures", "basse_kick", "remplissage", "debut", "garde", "lignes", "mesure" }))
        return;
    const std::string p = ou + ".";
    PatronBatterie b;
    b.id = base.regles.back().id;
    if (o.hasObjectMember ("mesure")) // etape AL (regle batterie-mesures)
    {
        const auto m = l.texte (o, p, "mesure", true);
        if (m == "4/4" || m == "3/4" || m == "5/4" || m == "6/8" || m == "7/8" || m == "12/8")
        {
            const auto barre = m.find ('/');
            b.mesureNum = std::stoi (m.substr (0, barre));
            b.mesureDen = std::stoi (m.substr (barre + 1));
        }
        else
            l.erreur (p + "mesure", "\"" + m + "\" : attendu 4/4 (defaut), 3/4, 5/4, 6/8, 7/8 ou 12/8");
    }
    if (o.hasObjectMember ("type"))
    {
        const auto t = l.texte (o, p, "type", true);
        if (t == "remplissage")
            b.remplissage = true;
        else if (t != "patron")
            l.erreur (p + "type", "\"" + t + "\" : attendu \"patron\" (defaut) ou \"remplissage\"");
    }
    l.entier (o, p, "pas", 1, 48, b.pas);
    if (b.mesureNum == 4 && b.mesureDen == 4 && b.pas != 12 && b.pas != 16)
        l.erreur (p + "pas", "attendu 16 (doubles croches) ou 12 (triolets de croches)");
    if (b.remplissage)
    {
        if (o.hasObjectMember ("debut"))
            l.entier (o, p, "debut", 1, b.pas, b.debut);
        l.textes (o, p, "garde", false, b.garde);
    }
    else
    {
        b.style = l.texte (o, p, "style", true);
        if (o.hasObjectMember ("mesures"))
            l.entier (o, p, "mesures", 1, 2, b.mesures);
        b.basseKick = l.texte (o, p, "basse_kick", true);
        if (b.basseKick != "suit" && b.basseKick != "evite" && b.basseKick != "libre")
            l.erreur (p + "basse_kick", "\"" + b.basseKick + "\" : attendu \"suit\", \"evite\" ou \"libre\"");
        if (o.hasObjectMember ("remplissage"))
        {
            b.remplissageId = l.texte (o, p, "remplissage", true);
            const auto* r = base.patron (b.remplissageId);
            if (r == nullptr || ! r->remplissage)
                l.erreur (p + "remplissage", "\"" + b.remplissageId + "\" : attendu un remplissage deja lu (plus haut dans la liste)");
            else if (r->pas != b.pas)
                l.erreur (p + "remplissage", "\"" + b.remplissageId + "\" : pas de " + std::to_string (r->pas) + " pas par mesure");
            else if (r->mesureNum != b.mesureNum || r->mesureDen != b.mesureDen)
                l.erreur (p + "remplissage", "\"" + b.remplissageId + "\" : pas dans la mesure du patron");
        }
    }
    static const char* const instruments[] = { "kick", "snare", "clap", "rim", "charley-ferme", "charley-pied", "charley-ouvert",
                                               "ride", "crash", "tom-aigu", "tom-grave" };
    const auto connu = [] (const std::string& i) {
        for (auto* x : instruments)
            if (i == x)
                return true;
        return false;
    };
    for (const auto& g : b.garde)
        if (! connu (g))
            l.erreur (p + "garde", "\"" + g + "\" : instrument inconnu");
    if (! o.hasObjectMember ("lignes") || ! o["lignes"].isObject() || o["lignes"].size() == 0)
        l.erreur (p + "lignes", "manquant, ou pas un objet de lignes (\"kick\", \"snare\"...)");
    else
    {
        const auto v = o["lignes"];
        int frappes = 0;
        for (uint32_t i = 0; i < v.size(); ++i)
        {
            const auto membre = v.getObjectMemberAt (i);
            const std::string ins (membre.name);
            const std::string pl = p + "lignes." + ins;
            if (! connu (ins))
            {
                l.erreur (pl, "instrument inconnu : attendu kick, snare, clap, rim, charley-ferme, charley-pied, charley-ouvert, ride, crash, tom-aigu ou tom-grave");
                continue;
            }
            if (! membre.value.isString())
            {
                l.erreur (pl, "doit etre un texte (la grille)");
                continue;
            }
            std::string grille;
            bool ok = true;
            for (char c : std::string (membre.value.getString()))
            {
                if (c == ' ')
                    continue;
                ok = ok && (c == 'X' || c == 'x' || c == 'g' || c == '.');
                grille += c;
                frappes += c == 'X' || c == 'x' || c == 'g' ? 1 : 0;
            }
            if (! ok)
                l.erreur (pl, "symbole inconnu : attendu X, x, g ou . (espaces permis)");
            else if (static_cast<int> (grille.size()) != b.pas * b.mesures)
                l.erreur (pl, std::to_string (grille.size()) + " pas, attendu " + std::to_string (b.pas * b.mesures));
            else
                b.lignes.push_back ({ ins, grille });
        }
        if (frappes == 0)
            l.erreur (p + "lignes", "aucune attaque : le patron ne jouerait rien");
    }
    if (base.erreurs.size() == erreursAvant)
        base.patrons.push_back (std::move (b));
}

// Une phrase ecrite (FORMAT.md, "Phrases" ; regle phrase-lecture).
void lirePhrase (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    const auto erreursAvant = base.erreurs.size();
    if (! lireRegle (o, ou, l, base.regles, { "numero", "nom", "role", "genres", "pas", "notes" }))
        return;
    const std::string p = ou + ".";
    PhraseEcrite f;
    f.id = base.regles.back().id;
    l.entier (o, p, "numero", 1, 999, f.numero);
    if (base.phraseDeNumero (f.numero) != nullptr)
        l.erreur (p + "numero", std::to_string (f.numero) + " existe deja (un numero ne se reutilise jamais)");
    f.nom = l.texte (o, p, "nom", true);
    f.role = l.texte (o, p, "role", true);
    if (f.role != "basse" && f.role != "arpege" && f.role != "melodie" && f.role != "contrechant")
        l.erreur (p + "role", "\"" + f.role + "\" : attendu basse, arpege, melodie ou contrechant");
    l.textes (o, p, "genres", true, f.genres);
    if (o.hasObjectMember ("pas"))
        l.entier (o, p, "pas", 12, 24, f.pas);
    if (f.pas != 12 && f.pas != 16 && f.pas != 24)
        l.erreur (p + "pas", "attendu 16, 12 (triolets de croches) ou 24 (triolets de doubles)");
    std::vector<std::string> mesures;
    l.textes (o, p, "notes", true, mesures);
    f.mesures = static_cast<int> (mesures.size());
    if (f.mesures != 1 && f.mesures != 2 && f.mesures != 4)
        l.erreur (p + "notes", "attendu 1, 2 ou 4 mesures");
    const double pas = 4.0 / std::max (1, f.pas);
    bool sonne = false; // la tenue "-" prolonge une note, pas un silence
    for (size_t m = 0; m < mesures.size(); ++m)
    {
        const std::string pn = p + "notes[" + std::to_string (m) + "]";
        int rang = 0;
        for (size_t i = 0; i < mesures[m].size();)
        {
            const char c = mesures[m][i++];
            if (c == ' ' || c == '|')
                continue;
            if (c == '.')
                sonne = false;
            else if (c == '-' && sonne)
                f.notes.back().duree += pas;
            else if (c >= '1' && c <= '7')
            {
                NotePhrase n;
                n.debut = 4.0 * static_cast<double> (m) + rang * pas;
                n.duree = pas;
                n.degre = c - '1';
                for (; i < mesures[m].size() && mesures[m][i] != ' '; ++i)
                {
                    const char s = mesures[m][i];
                    if (s == '\'')     ++n.octave;
                    else if (s == ',') --n.octave;
                    else if (s == '!') n.force = forceAccent;
                    else if (s == '?') n.force = forceDouce;
                    else if (s == '~') n.glisse = true;
                    else
                    {
                        l.erreur (pn, std::string ("signe inconnu : \"") + s + "\"");
                        return;
                    }
                }
                f.notes.push_back (n);
                sonne = true;
            }
            else
            {
                l.erreur (pn, std::string (c == '-' ? "une tenue apres un silence" : "symbole inconnu") + " au pas " + std::to_string (rang + 1));
                return;
            }
            ++rang;
        }
        if (rang != f.pas)
            l.erreur (pn, std::to_string (rang) + " pas, attendu " + std::to_string (f.pas));
    }
    if (f.notes.empty())
        l.erreur (p + "notes", "aucune note");
    if (base.erreurs.size() == erreursAvant)
        base.phrases.push_back (std::move (f));
}

// Une forme de morceau (FORMAT.md, "Formes" ; regles forme-parties et forme-classement).
void lireForme (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    const auto erreursAvant = base.erreurs.size();
    if (! lireRegle (o, ou, l, base.regles, { "numero", "nom", "parties", "styles" }))
        return;
    const std::string p = ou + ".";
    Forme f;
    f.id = base.regles.back().id;
    const bool numeroLu = l.entier (o, p, "numero", 0, 999, f.numero);
    for (const auto& autre : base.formes)
        if (numeroLu && autre.numero == f.numero)
            l.erreur (p + "numero", std::to_string (f.numero) + " : deja pris par \"" + autre.id + "\" (un numero ne sert qu'une fois)");
    f.nom = l.texte (o, p, "nom", true);
    l.textes (o, p, "parties", true, f.parties);
    l.textes (o, p, "styles", false, f.styles);
    std::vector<std::string> distinctes;
    for (const auto& partie : f.parties)
    {
        bool connue = false;
        for (const auto& [id, nom] : partiesConnues())
            connue = connue || id == partie;
        if (! connue)
        {
            std::string liste;
            for (const auto& [id, nom] : partiesConnues())
                liste += (liste.empty() ? "" : ", ") + id;
            l.erreur (p + "parties", "\"" + partie + "\" : partie inconnue ; attendu " + liste);
        }
        if (std::find (distinctes.begin(), distinctes.end(), partie) == distinctes.end())
            distinctes.push_back (partie);
    }
    if (f.parties.empty() && o.hasObjectMember ("parties"))
        l.erreur (p + "parties", "vide : une forme a au moins une partie");
    if (distinctes.size() > 8)
        l.erreur (p + "parties", std::to_string (distinctes.size()) + " parties distinctes, 8 au plus (une par emplacement)");
    if (std::find (f.parties.begin(), f.parties.end(), "boucle") != f.parties.end() && f.parties.size() != 1)
        l.erreur (p + "parties", "\"boucle\" est une forme a elle seule : rien d'autre avec elle");
    if (numeroLu && (f.numero == 0) != (f.parties == std::vector<std::string> { "boucle" }))
        l.erreur (p + "numero", "0 est la forme \"boucle\", et elle seule (un Set 0.1.x s'ouvre ainsi)");
    for (const auto& st : f.styles)
    {
        const auto* pr = base.profil (st);
        if (pr == nullptr || pr->style.empty())
            l.erreur (p + "styles", "\"" + st + "\" : pas un profil de style pesable de la base");
    }
    if (base.erreurs.size() == erreursAvant)
        base.formes.push_back (std::move (f));
}

}


const Regle* Base::trouver (const std::string& id) const
{
    for (const auto& r : regles)
        if (r.id == id)
            return &r;
    return nullptr;
}

const Systeme* Base::systeme (const std::string& id) const
{
    for (const auto& s : systemes)
        if (s.id == id)
            return &s;
    return nullptr;
}

const Mode* Base::mode (const std::string& nom) const
{
    for (const auto& m : modes)
    {
        if (m.id == nom)
            return &m;
        for (const auto& a : m.alias)
            if (a == nom)
                return &m;
    }
    return nullptr;
}

const Table* Base::table (const std::string& id) const
{
    for (const auto& t : tables)
        if (t.id == id)
            return &t;
    return nullptr;
}

const Fonction* Base::fonction (const std::string& id) const
{
    for (const auto& f : fonctions)
        if (f.id == id)
            return &f;
    return nullptr;
}

const ProfilEcriture* Base::ecriture (const std::string& id) const
{
    for (const auto& e : ecritures)
        if (e.id == id)
            return &e;
    return nullptr;
}

const Motif* Base::motif (const std::string& id) const
{
    for (const auto& m : motifs)
        if (m.id == id)
            return &m;
    return nullptr;
}

const Forme* Base::forme (const std::string& id) const
{
    for (const auto& f : formes)
        if (f.id == id)
            return &f;
    return nullptr;
}

const std::vector<std::pair<std::string, std::string>>& partiesConnues()
{
    static const std::vector<std::pair<std::string, std::string>> parties {
        { "boucle", "Boucle" }, { "intro", "Intro" }, { "couplet", "Couplet" }, { "pre-refrain", "Pre-refrain" },
        { "refrain", "Refrain" }, { "post-refrain", "Post-refrain" }, { "pont", "Pont" }, { "outro", "Outro" },
        { "a", "A" }, { "b", "B" }, { "c", "C" }, { "grille", "Grille" }, { "montee", "Montee" }, { "drop", "Drop" },
        { "break", "Break" }, { "theme", "Theme" }, { "solo", "Solo" }, { "coda", "Coda" }
    };
    return parties;
}

const PatronBatterie* Base::patron (const std::string& id) const
{
    for (const auto& b : patrons)
        if (b.id == id)
            return &b;
    return nullptr;
}

const PhraseEcrite* Base::phrase (const std::string& id) const
{
    for (const auto& f : phrases)
        if (f.id == id)
            return &f;
    return nullptr;
}

const PhraseEcrite* Base::phraseDeNumero (int numero) const
{
    for (const auto& f : phrases)
        if (f.numero == numero)
            return &f;
    return nullptr;
}

const Profil* Base::profil (const std::string& id) const
{
    for (const auto& p : profils)
        if (p.id == id)
            return &p;
    return nullptr;
}

std::vector<std::string> etiquettesDe (const Fonction& f, const std::vector<Degre>& sons)
{
    std::vector<int> noms;
    for (const auto& d : sons)
        noms.push_back (d.nominal);
    std::sort (noms.begin(), noms.end());
    noms.erase (std::unique (noms.begin(), noms.end()), noms.end());
    if (noms.empty())
        return {};
    for (const auto& x : f.exceptions)
        if (x.degres == noms)
            return { x.etiquette };

    std::vector<std::string> gagnantes;
    int meilleur = -1;
    for (const auto& e : f.etiquettes)
    {
        if (! std::includes (e.degres.begin(), e.degres.end(), noms.begin(), noms.end()))
            continue;
        int declencheurs = 0;
        for (int n : noms)
            declencheurs += std::binary_search (e.declencheurs.begin(), e.declencheurs.end(), n) ? 1 : 0;
        if (declencheurs > meilleur)
        {
            meilleur = declencheurs;
            gagnantes.clear();
        }
        if (declencheurs == meilleur)
            gagnantes.push_back (e.id);
    }
    return gagnantes;
}

const char* lettre (Niveau niveau)
{
    switch (niveau)
    {
        case Niveau::prouve:      return "P";
        case Niveau::convention:  return "C";
        case Niveau::imaginaire:  return "I";
    }
    return "?";
}

namespace
{
using LireUn = void (*) (const Vue&, const std::string&, const Lecteur&, Base&);

void lireUneRegle (const Vue& v, const std::string& ou, const Lecteur& l, Base& base) { lireRegle (v, ou, l, base.regles); }

// Une section du manifeste : une liste de fichiers, lus dans l'ordre ecrit. Chaque fichier porte
// son format et une liste d'objets sous "cle".
void lireSection (const LireFichier& lire, const Vue& racine, const Lecteur& manifeste, Base& base,
                  const char* section, const char* cle, bool obligatoire, LireUn lireUn)
{
    if (! racine.hasObjectMember (section))
    {
        if (obligatoire)
            manifeste.erreur (section, "manquant, ou pas une liste de fichiers");
        return;
    }
    std::vector<std::string> fichiers;
    if (! estListe (racine[section]))
        manifeste.erreur (section, "manquant, ou pas une liste de fichiers");
    else
        for (uint32_t i = 0; i < racine[section].size(); ++i)
        {
            const auto f = racine[section][i];
            if (f.isString() && ! f.getString().empty())
                fichiers.emplace_back (f.getString());
            else
                manifeste.erreur (section, "doit etre une liste de noms de fichiers");
        }

    for (const auto& nom : fichiers)
    {
        Lecteur l { base.erreurs, nom };
        choc::value::Value contenu;
        // Le nom reste dans la base : ni chemin absolu, ni "..".
        const std::filesystem::path relatif (nom);
        if (relatif.is_absolute() || relatif.has_root_path() || nom.find ("..") != std::string::npos)
        {
            manifeste.erreur (section, "\"" + nom + "\" : chemin relatif a la base, sans \"..\"");
            continue;
        }
        if (! ouvrir (lire, nom, l, contenu))
            continue;
        l.champsConnus (contenu, "", { "format", cle });
        if (! l.format (contenu))
            continue;
        if (! contenu.hasObjectMember (cle) || ! estListe (contenu[cle]))
        {
            l.erreur (cle, "manquant, ou pas une liste");
            continue;
        }
        for (uint32_t i = 0; i < contenu[cle].size(); ++i)
            lireUn (contenu[cle][i], std::string (cle) + "[" + std::to_string (i) + "]", l, base);
    }
}

void charger (const LireFichier& lire, Base& base)
{
    Lecteur manifeste { base.erreurs, "base.json" };
    choc::value::Value racine;

    if (! ouvrir (lire, "base.json", manifeste, racine))
        return;
    manifeste.champsConnus (racine, "", { "format", "systemes", "modes", "regles", "tables", "fonctions", "profils", "ecritures", "motifs", "batterie", "phrases", "formes" });
    if (! manifeste.format (racine))
        return;

    // L'ordre compte : un mode nomme son systeme, qui doit deja etre lu.
    lireSection (lire, racine, manifeste, base, "systemes", "systemes", false, lireSysteme);
    lireSection (lire, racine, manifeste, base, "modes", "familles", false, lireFamille);
    lireSection (lire, racine, manifeste, base, "regles", "regles", true, lireUneRegle);
    lireSection (lire, racine, manifeste, base, "tables", "tables", false, lireTable); // une table nomme son systeme
    lireSection (lire, racine, manifeste, base, "fonctions", "fonctions", false, lireFonction);
    lireSection (lire, racine, manifeste, base, "profils", "profils", false, lireProfil); // nomme tables et fonction
    lireSection (lire, racine, manifeste, base, "ecritures", "ecritures", false, lireEcriture);
    lireSection (lire, racine, manifeste, base, "motifs", "motifs", false, lireMotif);
    lireSection (lire, racine, manifeste, base, "batterie", "patrons", false, lirePatron);
    lireSection (lire, racine, manifeste, base, "phrases", "phrases", false, lirePhrase);
    lireSection (lire, racine, manifeste, base, "formes", "formes", false, lireForme); // nomme des profils
    if (! base.formes.empty() && std::none_of (base.formes.begin(), base.formes.end(), [] (const Forme& f) { return f.numero == 0; }))
        manifeste.erreur ("formes", "aucune forme de numero 0 (la boucle, forme par defaut)");

    // Une regle stylistique n'est active que dans ses profils d'ecriture : des que le manifeste en declare,
    // ceux qu'elle nomme doivent exister.
    if (racine.hasObjectMember ("ecritures"))
        for (const auto& r : base.regles)
            if (r.famille == Famille::stylistique)
                for (const auto& p : r.profils)
                    if (base.ecriture (p) == nullptr)
                        base.erreurs.push_back (r.fichier + " : regle \"" + r.id + "\" : champ \"profils\" : \"" + p
                                                + "\" : profil d'ecriture inconnu (section \"ecritures\" du manifeste)");

    std::set<std::string> vus;
    for (const auto& r : base.regles)
        if (! r.id.empty() && ! vus.insert (r.id).second)
            base.erreurs.push_back (r.fichier + " : champ \"id\" : \"" + r.id + "\" existe deja dans la base");

    // Les modes ont leurs propres noms (identifiants et alias), uniques entre eux.
    std::set<std::string> noms;
    for (const auto& m : base.modes)
    {
        auto tous = m.alias;
        tous.push_back (m.id);
        for (const auto& n : tous)
            if (! n.empty() && ! noms.insert (n).second)
                base.erreurs.push_back ("mode \"" + m.id + "\" : le nom \"" + n + "\" existe deja parmi les modes");
    }
}

Base chargerAvec (const LireFichier& lire, std::vector<std::string> erreurs)
{
    Base base;
    base.erreurs = std::move (erreurs);
    try
    {
        if (base.erreurs.empty())
            charger (lire, base);
    }
    catch (const std::exception& e)
    {
        base.erreurs.push_back (std::string ("base illisible : ") + e.what());
    }
    if (! base.erreurs.empty())
    {
        base.regles.clear();
        base.systemes.clear();
        base.modes.clear();
        base.tables.clear();
        base.fonctions.clear();
        base.profils.clear();
        base.ecritures.clear();
        base.motifs.clear();
        base.patrons.clear();
        base.phrases.clear();
        base.formes.clear();
    }
    return base;
}

// Nom d'un fichier de la base tel qu'on le compare en memoire : "modes/./fx.json" et "modes/fx.json" sont le meme.
std::string nomNormal (const std::string& nom)
{
    return std::filesystem::path (nom).lexically_normal().generic_string();
}
}

Base chargerBase (const std::filesystem::path& dossier)
{
    try
    {
        return chargerAvec ([&dossier] (const std::string& nom, std::string& contenu)
                            { return lireDisque (dossier / std::filesystem::path (nom), contenu); }, {});
    }
    catch (const std::exception& e)
    {
        Base base;
        base.erreurs.push_back (std::string ("base illisible : ") + e.what());
        return base;
    }
}

Base chargerBase (const std::vector<FichierBase>& fichiers)
{
    try
    {
        std::map<std::string, std::string_view> parNom;
        std::vector<std::string> erreurs;
        for (const auto& f : fichiers)
            if (! parNom.emplace (nomNormal (f.nom), f.contenu).second)
                erreurs.push_back (f.nom + " : fichier en double dans la base en memoire");
        return chargerAvec ([&parNom] (const std::string& nom, std::string& contenu)
                            {
                                const auto i = parNom.find (nomNormal (nom));
                                if (i == parNom.end())
                                    return false;
                                contenu.assign (i->second.data(), i->second.size());
                                return true;
                            }, std::move (erreurs));
    }
    catch (const std::exception& e)
    {
        Base base;
        base.erreurs.push_back (std::string ("base illisible : ") + e.what());
        return base;
    }
}
}
