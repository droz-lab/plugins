// Lecture d'une recette et composition (paliers/PALIER-1.md, "La recette" ; regles recette-format et recette-cycle).
#include "compost/recette.h"

#include <choc/text/choc_JSON.h>

#include <cmath>
#include <cstdlib>

namespace compost
{
namespace
{
using Vue = choc::value::ValueView;

// Plus grand entier qu'un nombre JSON garde exactement partout (2^53 - 1) : la graine passe sans perte
// par Python, JavaScript ou un serveur MCP.
constexpr std::int64_t grainemax = (std::int64_t (1) << 53) - 1;

struct Lecture
{
    std::string erreur; // la premiere erreur seulement : elle nomme le champ

    bool echoue() const { return ! erreur.empty(); }
    void signaler (const std::string& champ, const std::string& message)
    {
        if (erreur.empty())
            erreur = "champ \"" + champ + "\" : " + message;
    }

    void champsConnus (const Vue& objet, const std::string& ou, std::initializer_list<const char*> connus)
    {
        for (uint32_t i = 0; i < objet.size(); ++i)
        {
            const std::string nom = objet.getObjectMemberAt (i).name;
            bool connu = false;
            for (auto* c : connus)
                connu = connu || nom == c;
            if (! connu)
                signaler (ou + nom, "champ inconnu");
        }
    }

    bool objet (const Vue& parent, const std::string& ou, const char* nom, Vue& sortie)
    {
        if (! parent.hasObjectMember (nom))
            return false;
        sortie = parent[nom];
        if (! sortie.isObject())
        {
            signaler (ou + nom, "doit etre un objet");
            return false;
        }
        return true;
    }

    void texte (const Vue& o, const std::string& ou, const char* nom, bool obligatoire, std::string& v)
    {
        if (! o.hasObjectMember (nom))
        {
            if (obligatoire)
                signaler (ou + nom, "manquant");
            return;
        }
        if (! o[nom].isString() || o[nom].getString().empty())
        {
            signaler (ou + nom, "doit etre un texte non vide");
            return;
        }
        v = std::string (o[nom].getString());
    }

    void entier (const Vue& o, const std::string& ou, const char* nom, bool obligatoire, std::int64_t mini,
                 std::int64_t maxi, std::int64_t& v)
    {
        if (! o.hasObjectMember (nom))
        {
            if (obligatoire)
                signaler (ou + nom, "manquant");
            return;
        }
        if (! o[nom].isInt())
        {
            signaler (ou + nom, "doit etre un nombre entier");
            return;
        }
        const auto x = o[nom].getWithDefault<std::int64_t> (0);
        if (x < mini || x > maxi)
        {
            signaler (ou + nom, "vaut " + std::to_string (x) + ", attendu de " + std::to_string (mini) + " a "
                                    + std::to_string (maxi));
            return;
        }
        v = x;
    }

    void entier (const Vue& o, const std::string& ou, const char* nom, bool obligatoire, int mini, int maxi, int& v)
    {
        std::int64_t x = v;
        entier (o, ou, nom, obligatoire, std::int64_t (mini), std::int64_t (maxi), x);
        v = static_cast<int> (x);
    }

    void booleen (const Vue& o, const std::string& ou, const char* nom, bool& v)
    {
        if (! o.hasObjectMember (nom))
            return;
        if (! o[nom].isBool())
        {
            signaler (ou + nom, "doit etre true ou false");
            return;
        }
        v = o[nom].getBool();
    }

    void surprise (const Vue& o, const std::string& ou, double& v)
    {
        if (! o.hasObjectMember ("surprise"))
            return;
        const auto s = o["surprise"];
        if (! (s.isInt() || s.isFloat()))
        {
            signaler (ou + "surprise", "doit etre un nombre de 0 a 1");
            return;
        }
        const double x = s.getWithDefault<double> (-1.0);
        if (! std::isfinite (x) || x < 0.0 || x > 1.0)
        {
            signaler (ou + "surprise", "doit etre un nombre de 0 a 1");
            return;
        }
        v = x;
    }

    void textes (const Vue& o, const std::string& ou, const char* nom, std::vector<std::string>& v)
    {
        if (! o.hasObjectMember (nom))
            return;
        const auto l = o[nom];
        bool ok = l.isArray();
        for (uint32_t i = 0; ok && i < l.size(); ++i)
            ok = l[i].isString() && ! l[i].getString().empty();
        if (! ok)
        {
            signaler (ou + nom, "doit etre une liste de textes non vides");
            return;
        }
        for (uint32_t i = 0; i < l.size(); ++i)
            v.emplace_back (l[i].getString());
    }
};

// Le generateur et la conduite des voix nomment les champs de leur demande : on les traduit en champs de la
// recette (regle recette-format). "noms" : (champ de la demande, champ de la recette).
std::string traduire (const std::string& erreur, const std::vector<std::pair<std::string, std::string>>& noms)
{
    const std::string debut = "champ \"";
    if (erreur.rfind (debut, 0) != 0)
        return erreur;
    for (const auto& [demande, recette] : noms)
    {
        const size_t fin = debut.size() + demande.size();
        if (erreur.compare (debut.size(), demande.size(), demande) == 0 && fin < erreur.size()
            && (erreur[fin] == '"' || erreur[fin] == '['))
            return debut + recette + erreur.substr (fin);
    }
    return erreur;
}

// Le moteur borne une section, et la piece entiere, a 256 accords (progression.h, voix.h).
constexpr int accordsMax = 256;

// Une recette peut etre ecrite par n'importe qui : on borne la taille avant toute analyse.
constexpr size_t tailleMax = 1 << 20;
constexpr int sectionsMax = 64;
constexpr int mesuresMax = 256;
}

Lu<Recette> lireRecette (const Base& base, std::string_view json)
{
    Lu<Recette> r;
    if (! base.valide())
    {
        r.erreur = "base de connaissances invalide";
        return r;
    }
    // Marque d'ordre des octets UTF-8, que des editeurs de Windows ecrivent en tete : sautee.
    if (json.size() >= 3 && json.substr (0, 3) == "\xEF\xBB\xBF")
        json.remove_prefix (3);
    if (json.size() > tailleMax)
    {
        r.erreur = "recette trop longue (plus de " + std::to_string (tailleMax) + " octets)";
        return r;
    }
    // L'analyseur descend d'un cran par crochet ou accolade : on borne la profondeur avant de l'appeler.
    int profondeur = 0, pire = 0;
    bool dansTexte = false;
    for (size_t i = 0; i < json.size(); ++i)
    {
        const char c = json[i];
        if (dansTexte)
        {
            if (c == '\\')       ++i;
            else if (c == '"')   dansTexte = false;
        }
        else if (c == '"')               dansTexte = true;
        else if (c == '[' || c == '{')   pire = std::max (pire, ++profondeur);
        else if (c == ']' || c == '}')   --profondeur;
    }
    if (pire > 8)
    {
        r.erreur = "recette illisible : plus de 8 niveaux d'imbrication";
        return r;
    }
    choc::value::Value racine;
    try
    {
        racine = choc::json::parse (json);
    }
    catch (const choc::json::ParseError& e)
    {
        r.erreur = "recette illisible, ligne " + std::to_string (e.lineAndColumn.line) + " : " + e.what();
        return r;
    }
    catch (const std::exception& e)
    {
        r.erreur = std::string ("recette illisible : ") + e.what();
        return r;
    }
    if (! racine.isObject())
    {
        r.erreur = "recette illisible : la racine doit etre un objet";
        return r;
    }

    Lecture l;
    Recette rec;
    const Vue o = racine;
    l.champsConnus (o, "", { "recette", "titre", "tonique", "mode", "style", "styles", "tempo", "graine", "mesure", "harmonie",
                             "sections", "voix", "export" });
    int format = 0;
    l.entier (o, "", "recette", true, 1, 1, format);
    l.texte (o, "", "titre", false, rec.titre);
    l.texte (o, "", "tonique", true, rec.tonique);
    l.texte (o, "", "mode", true, rec.mode);
    l.texte (o, "", "style", true, rec.style);
    if (o.hasObjectMember ("styles"))
    {
        const auto st = o["styles"];
        if (! st.isObject() || st.size() == 0)
            l.signaler ("styles", "attendu un objet non vide : { \"identifiant de profil\": poids }");
        else
        {
            double somme = 0.0;
            for (uint32_t i = 0; i < st.size(); ++i)
            {
                const auto membre = st.getObjectMemberAt (i);
                const std::string id (membre.name);
                if (! membre.value.isInt() && ! membre.value.isFloat())
                {
                    l.signaler ("styles." + id, "attendu un nombre de 0 a 1");
                    continue;
                }
                const double w = membre.value.getWithDefault<double> (-1.0);
                if (! (w >= 0.0 && w <= 1.0))
                    l.signaler ("styles." + id, "attendu un nombre de 0 a 1");
                somme += w;
                rec.styles.emplace_back (id, w);
            }
            if (! l.echoue() && ! (somme > 0.0))
                l.signaler ("styles", "tous les poids sont nuls");
        }
    }
    l.entier (o, "", "tempo", true, 20, 400, rec.tempo);
    std::int64_t graine = 0;
    l.entier (o, "", "graine", true, std::int64_t (0), grainemax, graine);
    rec.graine = static_cast<std::uint64_t> (graine);

    if (o.hasObjectMember ("mesure"))
    {
        const std::string m = o["mesure"].isString() ? std::string (o["mesure"].getString()) : std::string();
        if (m == "2/4" || m == "3/4" || m == "4/4")
            rec.temps = m[0] - '0';
        else
            l.signaler ("mesure", "attendu \"2/4\", \"3/4\" ou \"4/4\"");
    }

    Vue h;
    if (l.objet (o, "", "harmonie", h))
    {
        l.champsConnus (h, "harmonie.", { "sons", "accords_par_mesure", "depart_tonique", "boucle", "motif" });
        l.entier (h, "harmonie.", "sons", false, 3, 4, rec.sons);
        l.entier (h, "harmonie.", "accords_par_mesure", false, 1, 2, rec.accordsParMesure);
        l.booleen (h, "harmonie.", "depart_tonique", rec.departTonique);
        l.booleen (h, "harmonie.", "boucle", rec.boucle);
        l.texte (h, "harmonie.", "motif", false, rec.motif);
    }
    if (! l.echoue() && rec.accordsParMesure == 2 && rec.temps % 2 != 0)
        l.signaler ("harmonie.accords_par_mesure", "2 accords par mesure demandent une mesure a 2 ou 4 temps");

    // Ce que la base doit connaitre.
    const Mode* mode = nullptr;
    const Systeme* systeme = nullptr;
    if (! l.echoue())
    {
        mode = base.mode (rec.mode);
        if (mode == nullptr)
            l.signaler ("mode", "\"" + rec.mode + "\" n'est pas un mode de la base");
        else
            systeme = base.systeme (mode->systeme);
        if (! rec.motif.empty() && base.motif (rec.motif) == nullptr)
            l.signaler ("harmonie.motif", "\"" + rec.motif + "\" n'est pas un motif de la base (savoir/motifs/)");
        for (const auto& [id, poids] : rec.styles)
        {
            const Profil* st = base.profil (id);
            if (st == nullptr)
                l.signaler ("styles." + id, "\"" + id + "\" n'est pas un profil de style de la base");
            else if (st->style.empty())
                l.signaler ("styles." + id, "\"" + id + "\" n'est pas un style pesable (profil sans champ \"style\")");
            else if (mode != nullptr && st->systeme != mode->systeme)
                l.signaler ("styles." + id, "le profil et le mode n'ont pas le meme systeme de hauteurs");
        }
        const Profil* profil = base.profil (rec.style);
        if (profil == nullptr)
            l.signaler ("style", "\"" + rec.style + "\" n'est pas un profil de style de la base");
        else if (mode != nullptr && profil->systeme != mode->systeme)
            l.signaler ("style", "le profil et le mode n'ont pas le meme systeme de hauteurs");
        const auto ton = systeme != nullptr ? systeme->lireNote (rec.tonique) : std::nullopt;
        if (systeme != nullptr && ! ton)
            l.signaler ("tonique", "\"" + rec.tonique + "\" n'est pas un nom de note");
        // Partition : au-dela de sept dieses ou bemols, l'armature est theorique et illisible (regle export-armature).
        Armature arm;
        if (ton && mode != nullptr && armature (*systeme, *mode, *ton, arm) && std::abs (arm.quintes) > 7)
        {
            // L'ecriture qui garde l'armature la plus simple (regle tonique-ecriture).
            std::string proposition;
            Armature a;
            if (const auto autre = toniqueSimple (*systeme, *mode, systeme->classeNote (*ton));
                autre && armature (*systeme, *mode, *autre, a) && std::abs (a.quintes) <= 7)
                proposition = systeme->nomNote (*autre);
            l.signaler ("tonique", "\"" + rec.tonique + "\" " + mode->id + " demande une armature de " + std::to_string (std::abs (arm.quintes))
                                       + (arm.quintes > 0 ? " dieses" : " bemols") + ", au-dela des sept d'une partition lisible"
                                       + (proposition.empty() ? std::string() : " : ecrire \"" + proposition + "\""));
        }
    }

    if (! o.hasObjectMember ("sections") || ! o["sections"].isArray() || o["sections"].size() == 0)
        l.signaler ("sections", "doit etre une liste non vide");
    else if (o["sections"].size() > sectionsMax)
        l.signaler ("sections", "plus de " + std::to_string (sectionsMax) + " sections");
    else
    {
        const auto ss = o["sections"];
        int total = 0;
        for (uint32_t i = 0; i < ss.size() && ! l.echoue(); ++i)
        {
            const std::string ou = "sections[" + std::to_string (i) + "].";
            if (! ss[i].isObject())
            {
                l.signaler ("sections[" + std::to_string (i) + "]", "doit etre un objet");
                break;
            }
            const Vue s = ss[i];
            SectionRecette sec;
            l.champsConnus (s, ou, { "nom", "mesures", "progression", "accords", "surprise", "emprunts" });
            sec.nom = std::string (1, static_cast<char> ('A' + static_cast<int> (i % 26)));
            l.texte (s, ou, "nom", false, sec.nom);
            l.entier (s, ou, "mesures", true, 1, mesuresMax, sec.mesures);
            l.entier (s, ou, "accords", false, 1, accordsMax, sec.accords);
            l.surprise (s, ou, sec.surprise);
            l.textes (s, ou, "emprunts", sec.emprunts);
            if (s.hasObjectMember ("progression"))
            {
                const auto p = s["progression"];
                if (p.isString() && p.getString() == "auto")
                    ;
                else if (p.isArray() && p.size() > 0)
                {
                    l.textes (s, ou, "progression", sec.progression);
                    if (s.hasObjectMember ("accords"))
                        l.signaler (ou + "accords", "seulement avec \"progression\": \"auto\" (une liste donne deja sa longueur)");
                }
                else
                    l.signaler (ou + "progression", "attendu \"auto\" ou une liste de chiffrages");
            }
            if (l.echoue())
                break;
            const int cases = sec.mesures * rec.accordsParMesure;
            total += cases;
            if (cases > accordsMax)
                l.signaler (ou + "mesures", std::to_string (cases) + " accords (mesures x accords par mesure) : " + std::to_string (accordsMax) + " au plus par section");
            else if (total > accordsMax)
                l.signaler ("sections", "plus de " + std::to_string (accordsMax) + " accords dans la piece");
            if (l.echoue())
                break;
            const int cycle = ! sec.progression.empty() ? static_cast<int> (sec.progression.size())
                                                         : (sec.accords > 0 ? sec.accords : cases);
            if (cases % cycle != 0)
                l.signaler (ou + (sec.progression.empty() ? "accords" : "progression"),
                            "le cycle de " + std::to_string (cycle) + " accords ne remplit pas les " + std::to_string (cases)
                                + " cases de la section (" + std::to_string (sec.mesures) + " mesures x "
                                + std::to_string (rec.accordsParMesure) + ") : il doit en etre un diviseur");
            rec.sections.push_back (std::move (sec));
        }
    }

    Vue v;
    if (! l.echoue() && l.objet (o, "", "voix", v))
    {
        l.champsConnus (v, "voix.", { "nombre", "tessitures", "texture", "ecriture", "eteintes" });
        if (v.hasObjectMember ("nombre"))
        {
            if (v["nombre"].isString() && v["nombre"].getString() == "auto")
                rec.voix = 0;
            else
                l.entier (v, "voix.", "nombre", false, 2, 16, rec.voix);
        }
        l.texte (v, "voix.", "ecriture", false, rec.ecriture.id);
        if (! l.echoue() && base.ecriture (rec.ecriture.id) == nullptr)
            l.signaler ("voix.ecriture", "\"" + rec.ecriture.id + "\" n'est pas un profil d'ecriture de la base");
        if (v.hasObjectMember ("texture"))
        {
            const std::string t = v["texture"].isString() ? std::string (v["texture"].getString()) : std::string();
            if (t == "independantes")
                rec.ecriture.texture = Texture::independantes;
            else if (t == "fusion")
                rec.ecriture.texture = Texture::fusion;
            else
                l.signaler ("voix.texture", "attendu \"independantes\" ou \"fusion\"");
        }
        l.textes (v, "voix.", "eteintes", rec.ecriture.eteintes);
        for (const auto& e : rec.ecriture.eteintes)
        {
            const Regle* re = base.trouver (e);
            if (! l.echoue() && (re == nullptr || re->famille != Famille::perceptive))
                l.signaler ("voix.eteintes", "\"" + e + "\" n'est pas une regle perceptive de la base");
        }
        if (v.hasObjectMember ("tessitures"))
        {
            const auto t = v["tessitures"];
            if (t.isString() && t.getString() == "defaut")
                ;
            else if (t.isArray() && t.size() > 0 && t.size() <= 16 && systeme != nullptr)
            {
                for (uint32_t i = 0; i < t.size() && ! l.echoue(); ++i)
                {
                    const std::string ou = "voix.tessitures[" + std::to_string (i) + "]";
                    const bool paire = t[i].isArray() && t[i].size() == 2 && t[i][0].isString() && t[i][1].isString();
                    const auto bas = paire ? lireHauteur (*systeme, t[i][0].getString()) : std::nullopt;
                    const auto haut = paire ? lireHauteur (*systeme, t[i][1].getString()) : std::nullopt;
                    if (! bas || ! haut || *bas > *haut || *bas < 0 || *haut > 127)
                        l.signaler (ou, "attendu [\"grave\", \"aigu\"], deux hauteurs croissantes de do-1 a sol9 (\"fa2\", \"sol5\")");
                    else
                        rec.tessitures.push_back ({ *bas, *haut });
                }
            }
            else
                l.signaler ("voix.tessitures", "attendu \"defaut\" ou une liste de 1 a 16 paires de hauteurs");
        }
    }

    Vue e;
    if (! l.echoue() && l.objet (o, "", "export", e))
    {
        l.champsConnus (e, "export.", { "pistes", "velocite" });
        if (e.hasObjectMember ("pistes"))
        {
            const std::string p = e["pistes"].isString() ? std::string (e["pistes"].getString()) : std::string();
            if (p == "une")
                rec.pistes = Pistes::une;
            else if (p == "voix")
                rec.pistes = Pistes::voix;
            else
                l.signaler ("export.pistes", "attendu \"une\" ou \"voix\"");
        }
        l.entier (e, "export.", "velocite", false, 1, 127, rec.velocite);
    }

    if (l.echoue())
    {
        r.erreur = l.erreur;
        return r;
    }
    r.valeur = std::move (rec);
    return r;
}

Demande demandeDe (const Recette& rec, size_t i)
{
    const auto& s = rec.sections[i];
    const int cases = s.mesures * rec.accordsParMesure;
    Demande d;
    d.profil = rec.style;
    d.styles = rec.styles;
    d.mode = rec.mode;
    d.sons = rec.sons;
    d.cases = s.progression.empty() ? std::vector<std::string> (static_cast<size_t> (s.accords > 0 ? s.accords : cases), "?")
                                    : s.progression;
    d.emprunts = s.emprunts;
    d.departTonique = rec.departTonique;
    d.boucle = rec.boucle;
    d.surprise = s.surprise;
    d.graine = rec.graine;
    d.section = static_cast<std::uint32_t> (i);
    return d;
}

Composition composer (const Base& base, const Recette& rec)
{
    Composition c;
    c.recette = rec;
    for (size_t i = 0; i < rec.sections.size(); ++i)
    {
        const auto& s = rec.sections[i];
        const int cases = s.mesures * rec.accordsParMesure;
        const Demande d = demandeDe (rec, i);
        const int cycle = static_cast<int> (d.cases.size());
        if (cycle <= 0 || cases % cycle != 0)
        {
            c.erreur = "champ \"sections[" + std::to_string (i) + "]\" : le cycle ne remplit pas la section";
            return c;
        }
        auto p = progression (base, d);
        if (! p)
        {
            const std::string sec = "sections[" + std::to_string (i) + "].";
            p.erreur = traduire (p.erreur, { { "cases", sec + (s.progression.empty() ? "accords" : "progression") },
                                             { "emprunts", sec + "emprunts" }, { "surprise", sec + "surprise" },
                                             { "profil", "style" }, { "sons", "harmonie.sons" }, { "boucle", "harmonie.boucle" },
                                             { "departTonique", "harmonie.depart_tonique" } });
            c.erreur = "section \"" + s.nom + "\" (sections[" + std::to_string (i) + "]) : " + p.erreur;
            return c;
        }
        for (int fois = 0; fois < cases / cycle; ++fois)
            for (const auto& pas : p.pas)
            {
                c.accords.push_back (pas.accord);
                c.chiffrages.push_back (pas.chiffrage);
                c.sectionDe.push_back (static_cast<int> (i));
            }
        c.progressions.push_back (std::move (p));
    }

    DemandeVoix dv;
    dv.mode = rec.mode;
    dv.tonique = rec.tonique;
    dv.accords = c.accords;
    dv.voix = rec.voix;
    dv.tessitures = rec.tessitures;
    dv.ecriture = rec.ecriture;
    dv.boucle = rec.boucle;
    c.realisation = realiser (base, dv);
    if (! c.realisation)
    {
        c.erreur = traduire (c.realisation.erreur, { { "boucle", "harmonie.boucle" }, { "voix", "voix.nombre" },
                                                     { "tessitures", "voix.tessitures" }, { "accords", "sections" },
                                                     { "ecriture", "voix.ecriture" }, { "eteintes", "voix.eteintes" } });
        return c;
    }
    return c;
}
}
