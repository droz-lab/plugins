#include "compost/savoir.h"
#include "compost/version.h"

#include <fstream>
#include <initializer_list>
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
    void champsConnus (const Vue& objet, const std::string& ou, std::initializer_list<const char*> connus) const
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

void lireRegle (const Vue& r, const std::string& ou, const Lecteur& l, std::vector<Regle>& regles)
{
    if (! r.isObject())
    {
        l.erreur (ou, "doit etre un objet");
        return;
    }
    l.champsConnus (r, ou + ".", { "id", "titre", "niveau", "famille", "source", "signe", "profils", "test" });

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
}
}

const Regle* Base::trouver (const std::string& id) const
{
    for (const auto& r : regles)
        if (r.id == id)
            return &r;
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
void charger (const std::filesystem::path& dossier, Base& base)
{
    Lecteur manifeste { base.erreurs, "base.json" };
    choc::value::Value racine;

    if (! ouvrir (dossier / "base.json", manifeste, racine))
        return;
    manifeste.champsConnus (racine, "", { "format", "regles" });
    if (! manifeste.format (racine))
        return;

    std::vector<std::string> fichiers;
    if (! racine.hasObjectMember ("regles") || ! estListe (racine["regles"]))
        manifeste.erreur ("regles", "manquant, ou pas une liste de fichiers");
    else
        for (uint32_t i = 0; i < racine["regles"].size(); ++i)
        {
            const auto f = racine["regles"][i];
            if (f.isString() && ! f.getString().empty())
                fichiers.emplace_back (f.getString());
            else
                manifeste.erreur ("regles", "doit etre une liste de noms de fichiers");
        }

    for (const auto& nom : fichiers)
    {
        Lecteur l { base.erreurs, nom };
        choc::value::Value contenu;
        // Le nom reste dans la base : ni chemin absolu, ni "..".
        const std::filesystem::path relatif (nom);
        if (relatif.is_absolute() || nom.find ("..") != std::string::npos)
        {
            manifeste.erreur ("regles", "\"" + nom + "\" : chemin relatif a la base, sans \"..\"");
            continue;
        }
        if (! ouvrir (dossier / relatif, l, contenu))
            continue;
        l.champsConnus (contenu, "", { "format", "regles" });
        if (! l.format (contenu))
            continue;
        if (! contenu.hasObjectMember ("regles") || ! estListe (contenu["regles"]))
        {
            l.erreur ("regles", "manquant, ou pas une liste");
            continue;
        }
        for (uint32_t i = 0; i < contenu["regles"].size(); ++i)
            lireRegle (contenu["regles"][i], "regles[" + std::to_string (i) + "]", l, base.regles);
    }

    std::set<std::string> vus;
    for (const auto& r : base.regles)
        if (! r.id.empty() && ! vus.insert (r.id).second)
            base.erreurs.push_back (r.fichier + " : champ \"id\" : \"" + r.id + "\" existe deja dans la base");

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
        base.regles.clear();
    return base;
}
}
