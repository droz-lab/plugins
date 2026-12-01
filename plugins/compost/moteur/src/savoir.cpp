#include "compost/savoir.h"
#include "compost/accords.h"
#include "compost/version.h"

#include <algorithm>
#include <cmath>
#include <fstream>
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

bool lire (const std::filesystem::path& chemin, std::string& contenu)
{
    std::ifstream flux (chemin, std::ios::binary);
    if (! flux)
        return false;
    std::ostringstream tampon;
    tampon << flux.rdbuf();
    contenu = tampon.str();
    return true;
}

// Lit et analyse un fichier JSON dont la racine doit etre un objet.
bool ouvrir (const std::filesystem::path& chemin, const Lecteur& l, choc::value::Value& racine)
{
    std::string contenu;
    if (! lire (chemin, contenu))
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

void lireSysteme (const Vue& o, const std::string& ou, const Lecteur& l, Base& base)
{
    if (! lireRegle (o, ou, l, base.regles, { "periode", "rapport", "reference", "naturels", "noms", "accords" }))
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
        l.champsConnus (v, pq + ".", { "sons", "casse", "marque", "pas", "fixe" });
        Qualite q;
        const auto casse = l.texte (v, pq + ".", "casse", true);
        q.marque = l.texte (v, pq + ".", "marque", false);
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
        if (! l.entier (v, pq + ".", "sons", 2, s.nominaux(), q.sons) || ! l.entiers (v, pq + ".", "pas", q.pas))
            return;
        bool bons = static_cast<int> (q.pas.size()) == q.sons - 1 && q.pas.front() > 0 && q.pas.back() < s.periode;
        for (size_t k = 1; k < q.pas.size(); ++k)
            bons = bons && q.pas[k] > q.pas[k - 1];
        if (! bons)
        {
            l.erreur (pq + ".pas", "attendu sons - 1 pas strictement croissants, entre 1 et periode - 1");
            return;
        }
        const auto* figures = s.figuresPour (q.sons);
        if (figures == nullptr)
        {
            l.erreur (pq + ".sons", "aucune liste de figures pour " + std::to_string (q.sons) + " sons");
            return;
        }
        // Deux qualites ne doivent ni s'ecrire pareil ni sonner pareil : la lecture et l'ecriture seraient ambigues.
        for (const auto& f : *figures)
            if (! ecritures.insert (casse + " " + q.marque + f).second)
            {
                l.erreur (pq + ".marque", "\"" + q.marque + f + "\" s'ecrit deja ainsi dans cette casse");
                return;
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
void lireSection (const std::filesystem::path& dossier, const Vue& racine, const Lecteur& manifeste, Base& base,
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
        if (! ouvrir (dossier / relatif, l, contenu))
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

void charger (const std::filesystem::path& dossier, Base& base)
{
    Lecteur manifeste { base.erreurs, "base.json" };
    choc::value::Value racine;

    if (! ouvrir (dossier / "base.json", manifeste, racine))
        return;
    manifeste.champsConnus (racine, "", { "format", "systemes", "modes", "regles" });
    if (! manifeste.format (racine))
        return;

    // L'ordre compte : un mode nomme son systeme, qui doit deja etre lu.
    lireSection (dossier, racine, manifeste, base, "systemes", "systemes", false, lireSysteme);
    lireSection (dossier, racine, manifeste, base, "modes", "familles", false, lireFamille);
    lireSection (dossier, racine, manifeste, base, "regles", "regles", true, lireUneRegle);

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
}

Base chargerBase (const std::filesystem::path& dossier)
{
    Base base;
    try
    {
        charger (dossier, base);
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
    }
    return base;
}
}
