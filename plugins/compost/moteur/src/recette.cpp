// Lecture d'une recette et composition (paliers/PALIER-1.md, "La recette" ; regles recette-format et recette-cycle).
#include "compost/recette.h"
#include "compost/accordage.h"
#include "compost/grille.h"

#include "compost/batterie.h"
#include "compost/tension.h"

#include <choc/text/choc_JSON.h>

#include <algorithm>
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

    // Nombre de "mini" a "maxi" ; avec "style" permis, le texte "style" donne -1 (la valeur du style).
    void taux (const Vue& o, const std::string& ou, const char* nom, double mini, double maxi, bool style, double& v)
    {
        if (! o.hasObjectMember (nom))
            return;
        const auto s = o[nom];
        const std::string attendu = (style ? "\"style\" ou " : "") + std::string ("un nombre de ") + nombreTexte (mini) + " a " + nombreTexte (maxi);
        if (style && s.isString() && std::string (s.getString()) == "style")
        {
            v = -1.0;
            return;
        }
        const double x = s.isInt() || s.isFloat() ? s.getWithDefault<double> (mini - 1.0) : mini - 1.0;
        if (! std::isfinite (x) || x < mini || x > maxi)
        {
            signaler (ou + nom, "attendu " + attendu);
            return;
        }
        v = x;
    }

    static std::string nombreTexte (double x)
    {
        std::string t = std::to_string (x);
        while (t.size() > 1 && t.back() == '0')
            t.pop_back();
        if (! t.empty() && t.back() == '.')
            t.pop_back();
        return t;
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

// Un choix parmi des noms stables : rend le rang, -1 (et l'erreur) si le texte n'en est pas un.
int choix (Lecture& l, const Vue& o, const std::string& ou, const char* nom, std::initializer_list<const char*> noms)
{
    if (! o.hasObjectMember (nom))
        return -1;
    const std::string t = o[nom].isString() ? std::string (o[nom].getString()) : std::string();
    int i = 0;
    for (auto* n : noms)
    {
        if (t == n)
            return i;
        ++i;
    }
    std::string attendu;
    for (auto* n : noms)
        attendu += std::string (attendu.empty() ? "" : ", ") + "\"" + n + "\"";
    l.signaler (ou + nom, "attendu " + attendu);
    return -1;
}

// "ecrite" : une phrase de la base (regle phrase-lecture) a la place du jeu calcule du role.
void lirePhraseEcrite (Lecture& l, const Vue& o, const Base& base, const std::string& role, std::string& ecrite)
{
    if (l.echoue() || ! o.hasObjectMember ("ecrite"))
        return;
    ecrite = o["ecrite"].isString() ? std::string (o["ecrite"].getString()) : std::string();
    if (const auto* f = base.phrase (ecrite); f == nullptr || f->role != role)
        l.signaler ("roles." + role + ".ecrite", "attendu une phrase de la base ecrite pour ce role");
}

// Section "roles" (paliers/PALIER-3.md, 4.2 ; savoir/FORMAT.md, "La recette").
void lireRoles (Lecture& l, const Vue& ro, const Base& base, const Systeme* systeme, Roles& roles, int mesNum, int mesDen)
{
    l.champsConnus (ro, "roles.", { "basse", "arpege", "melodie", "batterie", "nappe", "contrechant", "fx" });
    Vue b;
    if (! l.echoue() && l.objet (ro, "roles.", "basse", b))
    {
        roles.basse = true;
        auto& rb = roles.reglagesBasse;
        lirePhraseEcrite (l, b, base, "basse", rb.ecrite);
        l.champsConnus (b, "roles.basse.", { "jeu", "approche", "registre", "ecrite" });
        if (const int j = choix (l, b, "roles.basse.", "jeu", { "motif", "tenue", "pulsee", "fondamentale-quinte", "octaves", "marchante", "croches", "contretemps", "pedale",
                                                                         "fondamentale-quinte-octave", "arpege-1-3-5", "poussee", "reggae", "tumbao", "funk", "shuffle",
                                                                         // Etape AG : les jeux ajoutes (meme ordre que compost::JeuBasse).
                                                                         "roulante", "psytrance", "pointee", "galop", "slap", "dub", "drum-and-bass",
                                                                         "hip-hop", "bossa", "afrobeat", "deux-doubles" }); j >= 0)
        {
            rb.jeu = static_cast<JeuBasse> (j);
            rb.jeuDonne = true;
        }
        if (const int a = choix (l, b, "roles.basse.", "approche", { "aucune", "diatonique", "quinte", "chromatique", "corpus" }); a >= 0)
        {
            rb.approche = static_cast<Approche> (a);
            rb.approcheDonnee = true;
        }
        if (b.hasObjectMember ("registre") && systeme != nullptr)
        {
            const auto t = b["registre"];
            const bool paire = t.isArray() && t.size() == 2 && t[0].isString() && t[1].isString();
            const auto bas = paire ? lireHauteur (*systeme, t[0].getString()) : std::nullopt;
            const auto haut = paire ? lireHauteur (*systeme, t[1].getString()) : std::nullopt;
            if (! bas || ! haut || *bas < 0 || *haut > 127 || *haut - *bas < systeme->periode - 1)
                l.signaler ("roles.basse.registre", "attendu [\"grave\", \"aigu\"], au moins une octave entre do-1 et sol9 (\"mi1\", \"sol3\")");
            else
                rb.registre = { *bas, *haut };
        }
    }
    Vue a;
    if (! l.echoue() && l.objet (ro, "roles.", "arpege", a))
    {
        roles.arpege = true;
        auto& ra = roles.reglagesArpege;
        lirePhraseEcrite (l, a, base, "arpege", ra.ecrite);
        l.champsConnus (a, "roles.arpege.", { "ordre", "vitesse", "octaves", "gate", "redemarrage", "voix", "ecrite" });
        if (const int o = choix (l, a, "roles.arpege.", "ordre", { "montant", "descendant", "montant-descendant", "montant-descendant-repete",
                                                                  "convergent", "divergent", "pivot-grave", "pivot-aigu", "alberti", "melange" }); o >= 0)
            ra.ordre = static_cast<OrdreArpege> (o);
        if (a.hasObjectMember ("vitesse"))
        {
            // "1/4", "1/8", "1/16", "1/32", suivis de "t" (triolet) ou "." (pointe).
            const std::string v = a["vitesse"].isString() ? std::string (a["vitesse"].getString()) : std::string();
            std::string motifVitesse = v;
            double facteur = 1.0;
            if (! motifVitesse.empty() && motifVitesse.back() == 't')       { facteur = 2.0 / 3.0; motifVitesse.pop_back(); }
            else if (! motifVitesse.empty() && motifVitesse.back() == '.')  { facteur = 1.5; motifVitesse.pop_back(); }
            int den = motifVitesse == "1/4" ? 4 : motifVitesse == "1/8" ? 8 : motifVitesse == "1/16" ? 16 : motifVitesse == "1/32" ? 32 : 0;
            if (den == 32 && facteur > 1.0)
                den = 0; // 1/32 pointee : 4,5 divisions de partition par pas, pas ecrivable sur la grille de l'export
            if (den == 0)
                l.signaler ("roles.arpege.vitesse", "attendu \"1/4\", \"1/8\", \"1/16\" ou \"1/32\", suivi ou non de \"t\" (triolet) ou \".\" (pointe, sauf 1/32)");
            else
            {
                ra.pas = 4.0 / den * facteur;
                ra.vitesse = v;
            }
        }
        l.entier (a, "roles.arpege.", "octaves", false, 1, 4, ra.octaves);
        if (a.hasObjectMember ("gate"))
        {
            const auto g = a["gate"];
            const double x = (g.isInt() || g.isFloat()) ? g.getWithDefault<double> (-1.0) : -1.0;
            if (! std::isfinite (x) || x < 0.05 || x > 2.0)
                l.signaler ("roles.arpege.gate", "attendu un nombre de 0,05 a 2 (part du pas ; plus de 1 : legato)");
            else
                ra.gate = x;
        }
        if (const int rd = choix (l, a, "roles.arpege.", "redemarrage", { "accord", "mesure", "continu", "proche" }); rd >= 0)
            ra.redemarrage = static_cast<Redemarrage> (rd);
        if (const int vx = choix (l, a, "roles.arpege.", "voix", { "toutes", "haut" }); vx >= 0)
            ra.voix = vx;
    }
    Vue me;
    if (! l.echoue() && l.objet (ro, "roles.", "melodie", me))
    {
        roles.melodie = true;
        auto& rm = roles.reglagesMelodie;
        lirePhraseEcrite (l, me, base, "melodie", rm.ecrite);
        l.champsConnus (me, "roles.melodie.", { "densite", "ambitus", "phrase", "registre", "ornements", "forme", "passage",
                                                       "silences", "liees", "glide", "accents", "bend", "ecrite" });
        // Etape ZM : "rondes" au bout de la liste (meme rang que compost::DensiteMelodie).
        if (const int d = choix (l, me, "roles.melodie.", "densite", { "blanches", "noires", "croches", "rondes" }); d >= 0)
            rm.densite = static_cast<DensiteMelodie> (d);
        l.entier (me, "roles.melodie.", "ambitus", false, 11, 24, rm.ambitus);
        l.entier (me, "roles.melodie.", "phrase", false, 1, 16, rm.phrase);
        if (me.hasObjectMember ("registre") && systeme != nullptr)
        {
            const auto t = me["registre"];
            const bool paire = t.isArray() && t.size() == 2 && t[0].isString() && t[1].isString();
            const auto bas = paire ? lireHauteur (*systeme, t[0].getString()) : std::nullopt;
            const auto haut = paire ? lireHauteur (*systeme, t[1].getString()) : std::nullopt;
            if (! bas || ! haut || *bas < 0 || *haut > 127 || *haut - *bas < 11)
                l.signaler ("roles.melodie.registre", "attendu [\"grave\", \"aigu\"], au moins une octave moins un demi-ton entre do-1 et sol9 (\"do4\", \"sol5\")");
            else
                rm.registre = { *bas, *haut };
        }
        if (! l.echoue() && rm.registre.haut - rm.registre.bas < rm.ambitus)
            l.signaler ("roles.melodie.ambitus", "plus large que le registre (" + std::to_string (rm.registre.haut - rm.registre.bas) + " demi-tons)");
        if (me.hasObjectMember ("ornements"))
        {
            const auto g = me["ornements"];
            const double v = (g.isInt() || g.isFloat()) ? g.getWithDefault<double> (-1.0) : -1.0;
            if (! std::isfinite (v) || v < 0.0 || v > 1.0)
                l.signaler ("roles.melodie.ornements", "attendu un nombre de 0 a 1 (chance d'une appoggiature ou d'un retard sur un temps fort)");
            else
                rm.ornements = v;
        }
        // Etape ZM (regles melodie-forme, melodie-passage, melodie-silences, melodie-liees, melodie-glide).
        if (const int f = choix (l, me, "roles.melodie.", "forme", { "egale", "ab", "aaba", "abac", "periode", "sentence", "melangee" }); f >= 0)
            rm.forme = static_cast<FormePhrase> (f);
        for (const auto& [nom, cible] : { std::pair<const char*, double*> { "passage", &rm.passage }, { "silences", &rm.silences } })
            if (me.hasObjectMember (nom))
            {
                const auto g = me[nom];
                const double v = (g.isInt() || g.isFloat()) ? g.getWithDefault<double> (-1.0) : -1.0;
                if (! std::isfinite (v) || v < 0.0 || v > 1.0)
                    l.signaler (std::string ("roles.melodie.") + nom, "attendu un nombre de 0 a 1 (une chance)");
                else
                    *cible = v;
            }
        l.booleen (me, "roles.melodie.", "liees", rm.liees);
        l.booleen (me, "roles.melodie.", "glide", rm.glide);
        // Etape AH (regles accents-grille-commune, melodie-caisse-claire).
        if (const int a = choix (l, me, "roles.melodie.", "accents", { "libre", "batterie", "accords" }); a >= 0)
            rm.accents = static_cast<AccentsMelodie> (a);
        // Etape AM (regle melodie-bend) : "bend": { "etendue": demi-tons (1 a 96), "duree": noires (1/32 a 1) }.
        Vue be;
        if (! l.echoue() && l.objet (me, "roles.melodie.", "bend", be))
        {
            rm.bend.actif = true;
            l.champsConnus (be, "roles.melodie.bend.", { "etendue", "duree" });
            l.entier (be, "roles.melodie.bend.", "etendue", false, 1, 96, rm.bend.etendue);
            if (be.hasObjectMember ("duree"))
            {
                const auto g = be["duree"];
                const double v = (g.isInt() || g.isFloat()) ? g.getWithDefault<double> (-1.0) : -1.0;
                if (! std::isfinite (v) || v < 1.0 / 32.0 - 1.0e-9 || v > 1.0)
                    l.signaler ("roles.melodie.bend.duree", "attendu un nombre de noires de 1/32 a 1 (0,25 : une double croche)");
                else
                    rm.bend.duree = v;
            }
        }
    }
    Vue ba;
    if (! l.echoue() && l.objet (ro, "roles.", "batterie", ba))
    {
        // Batterie (paliers/PALIER-4.md 7 ; regles batterie-*) : un patron, ou un style et une densite (1 = le plus simple).
        roles.batterie = true;
        auto& rt = roles.reglagesBatterie;
        l.champsConnus (ba, "roles.batterie.", { "patron", "style", "densite", "basse_kick", "remplissage", "vitesse",
                                                 "swing", "fantomes", "ouverture" });
        const bool parPatron = ba.hasObjectMember ("patron"), parStyle = ba.hasObjectMember ("style");
        if (parPatron == parStyle)
            l.signaler ("roles.batterie", "attendu \"style\" (avec ou sans \"densite\") ou \"patron\", l'un des deux");
        else if (parPatron)
        {
            rt.patron = ba["patron"].isString() ? std::string (ba["patron"].getString()) : std::string();
            const auto* p = base.patron (rt.patron);
            if (p == nullptr || p->remplissage)
                l.signaler ("roles.batterie.patron", "\"" + rt.patron + "\" : patron inconnu (compost regles batterie)");
            if (ba.hasObjectMember ("densite"))
                l.signaler ("roles.batterie.densite", "sert avec \"style\", pas avec \"patron\"");
        }
        else
        {
            const std::string st = ba["style"].isString() ? std::string (ba["style"].getString()) : std::string();
            // Etape AL : les patrons du style dans la mesure de la recette d'abord ; aucun : tous (la lecture prend
            // l'equivalent dans la mesure, regle batterie-mesures).
            auto liste = patronsDuStyle (base, st, mesNum, mesDen);
            if (liste.empty())
                liste = patronsDuStyle (base, st);
            int densite = 1;
            if (liste.empty())
            {
                std::string connus;
                for (const auto& x : stylesBatterie (base))
                    connus += std::string (connus.empty() ? "" : ", ") + x;
                l.signaler ("roles.batterie.style", "\"" + st + "\" : attendu " + connus);
            }
            else
            {
                l.entier (ba, "roles.batterie.", "densite", false, 1, static_cast<int> (liste.size()), densite);
                rt.patron = liste[static_cast<size_t> (densite - 1)]->id;
            }
        }
        if (const int k = choix (l, ba, "roles.batterie.", "basse_kick", { "suit", "evite", "libre" }); k >= 0)
        {
            rt.basseKick = static_cast<BasseKick> (k);
            rt.basseKickDonne = true;
        }
        if (const int f = choix (l, ba, "roles.batterie.", "remplissage", { "aucun", "4", "8", "section" }); f >= 0)
            rt.remplissage = static_cast<Remplissage> (f);
        if (const int v = choix (l, ba, "roles.batterie.", "vitesse", { "/4", "/2", "x1", "x2", "x4" }); v >= 0)
            rt.vitesse = std::ldexp (1.0, v - 2); // 1/4, 1/2, 1, 2, 4
        // Etape AG (regles rythme-ternaire, batterie-fantomes, batterie-ouverture) : 0 a 1.
        l.taux (ba, "roles.batterie.", "swing", 0.0, 1.0, false, rt.swing);
        l.taux (ba, "roles.batterie.", "fantomes", 0.0, 1.0, false, rt.fantomes);
        l.taux (ba, "roles.batterie.", "ouverture", 0.0, 1.0, false, rt.ouverture);
    }
    // Etape AN (regles nappe-*) : la nappe.
    Vue na;
    if (! l.echoue() && l.objet (ro, "roles.", "nappe", na))
    {
        roles.nappe = true;
        auto& rn = roles.reglagesNappe;
        l.champsConnus (na, "roles.nappe.", { "voix", "ouverture", "motif", "place" });
        l.entier (na, "roles.nappe.", "voix", false, voixNappeMin, voixNappeMax, rn.voix);
        if (const int o = choix (l, na, "roles.nappe.", "ouverture", { "serree", "ouverte", "large" }); o >= 0)
            rn.ouverture = static_cast<OuvertureNappe> (o);
        if (const int m = choix (l, na, "roles.nappe.", "motif", { "tenue", "accord", "mesure" }); m >= 0)
            rn.motif = static_cast<MotifNappe> (m);
        if (const int p = choix (l, na, "roles.nappe.", "place", { "autour", "dessus" }); p >= 0)
            rn.place = static_cast<PlaceNappe> (p);
    }
    // Etape AO (regles contrechant-*) : le contrechant.
    Vue co;
    if (! l.echoue() && l.objet (ro, "roles.", "contrechant", co))
    {
        roles.contrechant = true;
        auto& rc = roles.reglagesContrechant;
        lirePhraseEcrite (l, co, base, "contrechant", rc.ecrite);
        l.champsConnus (co, "roles.contrechant.", { "jeu", "place", "contraire", "ecrite" });
        if (const int j = choix (l, co, "roles.contrechant.", "jeu", { "longues", "complementaire", "reponse" }); j >= 0)
            rc.jeu = static_cast<JeuContrechant> (j);
        if (const int p = choix (l, co, "roles.contrechant.", "place", { "dessous", "dessus" }); p >= 0)
            rc.place = static_cast<PlaceContrechant> (p);
        l.taux (co, "roles.contrechant.", "contraire", 0.0, 1.0, false, rc.contraire);
    }
    // Etape CF (regles fx-*) : la voix FX / Transitions.
    Vue fx;
    if (! l.echoue() && l.objet (ro, "roles.", "fx", fx))
    {
        roles.fx = true;
        auto& rf = roles.reglagesFx;
        l.champsConnus (fx, "roles.fx.", { "jeu", "montee", "cc", "echo", "coupure", "descente", "balayage" });
        if (const int j = choix (l, fx, "roles.fx.", "jeu", { "discret", "transitions", "plein" }); j >= 0)
            rf.jeu = static_cast<JeuFx> (j);
        l.entier (fx, "roles.fx.", "montee", false, 1, 8, rf.montee);
        if (! l.echoue() && rf.montee != 1 && rf.montee != 2 && rf.montee != 4 && rf.montee != 8)
            l.signaler ("roles.fx.montee", "attendu 1, 2, 4 ou 8 (mesures)");
        l.entier (fx, "roles.fx.", "cc", false, 0, 119, rf.numero);
        if (! l.echoue() && rf.numero != 0 && ! numeroPermis (rf.numero))
            l.signaler ("roles.fx.cc", "attendu 0 (aucun) ou un numero de CC de 1 a 119 hors de 32 a 63");
        // Etape DB (regles fx-echo, fx-coupure, fx-descente, fx-balayage) : quatre options, absentes = coupees.
        l.booleen (fx, "roles.fx.", "echo", rf.echo);
        l.booleen (fx, "roles.fx.", "coupure", rf.coupure);
        l.booleen (fx, "roles.fx.", "descente", rf.descente);
        l.booleen (fx, "roles.fx.", "balayage", rf.balayage);
    }
    if (! l.echoue() && roles.aucun())
        l.signaler ("roles", "attendu au moins un role : \"basse\", \"arpege\", \"melodie\", \"batterie\", \"nappe\", \"contrechant\" ou \"fx\"");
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
                             "sections", "voix", "export", "roles", "tension", "ternaire", "groove", "messages",
                             "retouches" });
    l.booleen (o, "", "tension", rec.tension); // etape AE
    l.booleen (o, "", "ternaire", rec.ternaire); // etape AG (regle rythme-ternaire)
    if (o.hasObjectMember ("groove")) // etape AH (regle groove-gabarits)
    {
        const std::string g = o["groove"].isString() ? std::string (o["groove"].getString()) : std::string();
        if (! lireGroove (g, rec.groove))
        {
            std::string attendu;
            for (int i = 0; i < nbGrooves; ++i)
                attendu += std::string (attendu.empty() ? "" : ", ") + "\"" + nomGroove (static_cast<Groove> (i)) + "\"";
            l.signaler ("groove", "attendu " + attendu);
        }
    }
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
        else if (m == "5/4" || m == "6/8" || m == "7/8" || m == "12/8") // etape AL (regle batterie-mesures)
        {
            const auto barre = m.find ('/');
            rec.mesureNum = std::stoi (m.substr (0, barre));
            rec.mesureDen = std::stoi (m.substr (barre + 1));
            rec.temps = tempsDeGrille (rec.mesureNum, rec.mesureDen);
        }
        else
            l.signaler ("mesure", "attendu \"2/4\", \"3/4\", \"4/4\", \"5/4\", \"6/8\", \"7/8\" ou \"12/8\"");
    }

    Vue h;
    if (l.objet (o, "", "harmonie", h))
    {
        l.champsConnus (h, "harmonie.", { "sons", "accords_par_mesure", "depart_tonique", "boucle", "motif", "cadence", "phrase",
                                          "repetition", "acceleration", "ornements", "accents" });
        l.entier (h, "harmonie.", "sons", false, 3, 4, rec.sons);
        l.entier (h, "harmonie.", "accords_par_mesure", false, 1, 2, rec.accordsParMesure);
        l.booleen (h, "harmonie.", "depart_tonique", rec.departTonique);
        l.booleen (h, "harmonie.", "boucle", rec.boucle);
        l.texte (h, "harmonie.", "motif", false, rec.motif);
        // Etape AD (regles progression-cadence et progression-repetition).
        l.taux (h, "harmonie.", "cadence", 0.0, 2.0, false, rec.cadence);
        l.entier (h, "harmonie.", "phrase", false, 0, 256, rec.phrase);
        l.taux (h, "harmonie.", "repetition", 0.0, 0.9, true, rec.repetition);
        l.taux (h, "harmonie.", "acceleration", 0.0, 1.0, true, rec.acceleration);
        // Etape AH (regle accents-grille-commune) : "accents": "motif" (defaut) ou "batterie".
        if (const int a = choix (l, h, "harmonie.", "accents", { "motif", "batterie" }); a >= 0)
            rec.accentsAccords = a == 1;
        // Etape AF (regle accords-ornements) : "ornements": { "type": ..., "quantite": 0 a 1 }. Absent : aucun.
        Vue orn;
        if (! l.echoue() && l.objet (h, "harmonie.", "ornements", orn))
        {
            l.champsConnus (orn, "harmonie.ornements.", { "type", "quantite" });
            if (const int t = choix (l, orn, "harmonie.ornements.", "type", { "appoggiature", "ajoutee", "anticipation", "melange" }); t >= 0)
                rec.ornements.type = static_cast<TypeOrnement> (t);
            l.taux (orn, "harmonie.ornements.", "quantite", 0.0, 1.0, false, rec.ornements.quantite);
        }
    }
    // Etape AL : le ternaire et les grooves se posent sur des noires ; en 6/8, 12/8 et 7/8 la grille n'en est pas.
    if (! l.echoue() && std::abs (facteurMesure (rec) - 1.0) > 1.0e-9 && (rec.ternaire || rec.groove != Groove::aucun))
        l.signaler ("mesure", "\"ternaire\" et \"groove\" : en mesure a la noire seulement (2/4 a 5/4), le 6/8 et le 12/8 sont deja ternaires");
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
            l.champsConnus (s, ou, { "nom", "mesures", "progression", "grille", "accords", "surprise", "emprunts", "partie", "energie", "modulation" });
            sec.nom = std::string (1, static_cast<char> ('A' + static_cast<int> (i % 26)));
            l.texte (s, ou, "nom", false, sec.nom);
            // Etape AE (regle forme-profil) : la partie (absente : le nom s'il en est une) et son energie.
            {
                const auto connue = [] (const std::string& id) {
                    for (const auto& [pid, nom] : partiesConnues())
                        if (pid == id)
                            return true;
                    return false;
                };
                sec.partie = connue (sec.nom) ? sec.nom : "boucle";
                if (s.hasObjectMember ("partie"))
                {
                    l.texte (s, ou, "partie", false, sec.partie);
                    if (! l.echoue() && ! connue (sec.partie))
                        l.signaler (ou + "partie", "\"" + sec.partie + "\" : partie inconnue");
                }
                l.taux (s, ou, "energie", 0.0, 1.0, false, sec.energie);
            }
            // Etape BB (regle grille-texte) : "grille", la progression ecrite en texte ("i VI | III VII"), a la place de
            // "progression". Elle donne le cycle, accords_par_mesure cases par mesure (un accord tenu y est repete), et
            // "mesures" par defaut (le nombre de mesures de la grille).
            int mesuresGrille = 0;
            if (s.hasObjectMember ("grille"))
            {
                std::string texte;
                l.texte (s, ou, "grille", true, texte);
                if (! l.echoue() && (s.hasObjectMember ("progression") || s.hasObjectMember ("accords")))
                    l.signaler (ou + "grille", "\"grille\" remplace \"progression\" et \"accords\" : un seul des deux");
                if (! l.echoue() && (systeme == nullptr || mode == nullptr))
                    l.signaler (ou + "grille", "le mode doit etre connu pour lire la grille");
                if (! l.echoue())
                {
                    const auto g = lireGrille (*systeme, mode->degres, texte);
                    if (! g)
                        l.signaler (ou + "grille", g.erreur);
                    else if (const auto p = progressionDeGrille (*g.valeur, rec.accordsParMesure); ! p)
                        l.signaler (ou + "grille", p.erreur + " (harmonie.accords_par_mesure = " + std::to_string (rec.accordsParMesure) + ")");
                    else
                    {
                        sec.progression = *p.valeur;
                        mesuresGrille = static_cast<int> (g.valeur->mesures.size());
                    }
                }
                if (l.echoue())
                    break;
            }
            l.entier (s, ou, "mesures", mesuresGrille == 0, 1, mesuresMax, sec.mesures);
            if (mesuresGrille > 0 && ! s.hasObjectMember ("mesures"))
                sec.mesures = mesuresGrille;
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
                l.signaler (ou + (mesuresGrille > 0 ? "grille" : sec.progression.empty() ? "accords" : "progression"),
                            "le cycle de " + std::to_string (cycle) + " accords ne remplit pas les " + std::to_string (cases)
                                + " cases de la section (" + std::to_string (sec.mesures) + " mesures x "
                                + std::to_string (rec.accordsParMesure) + ") : il doit en etre un diviseur");
            // Etape AI (regles modulation-*) : d'ou vient la section, comment elle y entre et en sort.
            Vue mo;
            if (l.objet (s, ou, "modulation", mo))
            {
                const std::string om = ou + "modulation.";
                l.champsConnus (mo, om, { "depuis", "passage", "retour", "garder" });
                Vue de;
                std::string tonDepuis, modeDepuis, passage = "pivot";
                if (! l.echoue() && ! l.objet (mo, om, "depuis", de))
                    l.signaler (om + "depuis", "obligatoire : { \"tonique\": ..., \"mode\": ... }, le ton principal");
                if (! l.echoue())
                {
                    l.champsConnus (de, om + "depuis.", { "tonique", "mode" });
                    l.texte (de, om + "depuis.", "tonique", true, tonDepuis);
                    modeDepuis = rec.mode;
                    l.texte (de, om + "depuis.", "mode", false, modeDepuis);
                }
                l.texte (mo, om, "passage", false, passage);
                const auto pa = lirePassage (passage);
                if (! l.echoue() && ! pa)
                    l.signaler (om + "passage", "\"" + passage + "\" : attendu \"pivot\", \"dominante\" ou \"directe\"");
                const auto* md = l.echoue() ? nullptr : base.mode (modeDepuis);
                if (! l.echoue() && md == nullptr)
                    l.signaler (om + "depuis.mode", "\"" + modeDepuis + "\" n'est pas un mode de la base");
                const auto td = systeme != nullptr && ! l.echoue() ? systeme->lireNote (tonDepuis) : std::nullopt;
                const auto ts = systeme != nullptr ? systeme->lireNote (rec.tonique) : std::nullopt;
                if (! l.echoue() && (! td || ! ts))
                    l.signaler (om + "depuis.tonique", "\"" + tonDepuis + "\" n'est pas un nom de note");
                if (! l.echoue() && (md->systeme != mode->systeme || systeme->periode != 12))
                    l.signaler (om + "depuis.mode", "la modulation demande deux modes du meme systeme a 12 pas");
                if (! l.echoue())
                {
                    sec.module = true;
                    sec.passage = *pa;
                    sec.retour = *pa != Passage::directe;
                    l.booleen (mo, om, "retour", sec.retour);
                    sec.depuis = { systeme->classeNote (*td), md->id };
                    sec.passages = casesDePassage (base, Tonalite { systeme->classeNote (*ts), mode->id }, sec.depuis, sec.passage,
                                                   sec.retour, cycle, rec.sons);
                    // "garder" : les cases (rang depuis 1) dont l'accord ecrit l'emporte sur le passage.
                    if (mo.hasObjectMember ("garder"))
                    {
                        const auto g = mo["garder"];
                        if (! g.isArray())
                            l.signaler (om + "garder", "attendu une liste de rangs de cases (depuis 1)");
                        else
                            for (uint32_t k = 0; k < g.size() && ! l.echoue(); ++k)
                            {
                                if (! g[k].isInt() || g[k].getWithDefault<std::int64_t> (0) < 1 || g[k].getWithDefault<std::int64_t> (0) > cycle)
                                    l.signaler (om + "garder", "rang de case hors du cycle (de 1 a " + std::to_string (cycle) + ")");
                                else
                                    sec.passages[static_cast<size_t> (g[k].getWithDefault<std::int64_t> (0) - 1)].clear();
                            }
                    }
                }
            }
            if (l.echoue())
                break;
            rec.sections.push_back (std::move (sec));
        }
    }

    Vue v;
    if (! l.echoue() && l.objet (o, "", "voix", v))
    {
        l.champsConnus (v, "voix.", { "nombre", "tessitures", "texture", "ecriture", "eteintes", "elastiques", "imposees" });
        // Notes imposees (regle voix-note-imposee) : [{ "accord": 3, "voix": 2, "note": "mi4" }], accord et voix a partir
        // de 1 (voix 1 = la plus grave ; sans "voix" : une voix quelconque).
        if (v.hasObjectMember ("imposees"))
        {
            const auto t = v["imposees"];
            if (! t.isArray() || t.size() > 256 || systeme == nullptr)
                l.signaler ("voix.imposees", "attendu une liste (256 au plus) de { \"accord\", \"voix\", \"note\" }");
            else
                for (uint32_t i = 0; i < t.size() && ! l.echoue(); ++i)
                {
                    const std::string ou = "voix.imposees[" + std::to_string (i) + "].";
                    if (! t[i].isObject())
                    {
                        l.signaler ("voix.imposees[" + std::to_string (i) + "]", "doit etre un objet");
                        break;
                    }
                    l.champsConnus (t[i], ou, { "accord", "voix", "note" });
                    NoteImposee ni;
                    int accord = 0, voix = 0;
                    std::string note;
                    l.entier (t[i], ou, "accord", true, 1, 256, accord);
                    l.entier (t[i], ou, "voix", false, 1, 16, voix);
                    l.texte (t[i], ou, "note", true, note);
                    if (l.echoue())
                        break;
                    const auto h = lireHauteur (*systeme, note);
                    if (! h || *h < 0 || *h > 127)
                    {
                        l.signaler (ou + "note", "attendu une hauteur de do-1 a sol9 (\"mi4\", \"fa#3\")");
                        break;
                    }
                    ni.accord = accord - 1;
                    ni.voix = voix - 1;
                    ni.hauteur = *h;
                    rec.imposees.push_back (ni);
                }
        }
        l.booleen (v, "voix.", "elastiques", rec.voixElastiques);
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
        l.champsConnus (e, "export.", { "pistes", "velocite", "sorties", "accordage" });
        // Etape BH (regle accordage-micro) : un accordage du systeme du mode ; absent ou "tempere" : comme avant, a l'octet.
        l.texte (e, "export.", "accordage", false, rec.accordage);
        if (rec.accordage == "tempere")
            rec.accordage.clear();
        if (! rec.accordage.empty() && systeme != nullptr && accordageDe (*systeme, rec.accordage) == nullptr)
        {
            std::string connus;
            for (const auto& a : systeme->accordages)
                connus += ", \"" + a.id + "\"";
            l.signaler ("export.accordage", "\"" + rec.accordage + "\" : attendu \"tempere\"" + connus);
        }
        if (e.hasObjectMember ("sorties"))
        {
            const std::string so = e["sorties"].isString() ? std::string (e["sorties"].getString()) : std::string();
            rec.sortiesDonnees = true;
            if (so == "roles")
                rec.sorties = Sorties::roles;
            else if (so == "un-canal")
                rec.sorties = Sorties::unCanal;
            else if (so == "voix-separees")
                rec.sorties = Sorties::voixSeparees;
            else
                l.signaler ("export.sorties", "attendu \"roles\", \"un-canal\" ou \"voix-separees\"");
        }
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

    Vue ro;
    if (! l.echoue() && l.objet (o, "", "roles", ro))
        lireRoles (l, ro, base, systeme, rec.roles, numerateurMesure (rec), denominateurMesure (rec));
    if (! l.echoue() && rec.sortiesDonnees && rec.roles.aucun())
        l.signaler ("export.sorties", "sert quand des roles sont poses (section \"roles\")");
    // Etape AK (regles messages-*) : "messages": { "<role>": { "courbe", "cc", "ducking" } }, roles tons seulement.
    Vue me;
    if (! l.echoue() && l.objet (o, "", "messages", me))
    {
        static constexpr const char* rolesMessages[] = { "basse", "accords", "arpege", "melodie" };
        l.champsConnus (me, "messages.", { "basse", "accords", "arpege", "melodie" });
        for (size_t i = 0; i < 4 && ! l.echoue(); ++i)
        {
            Vue un;
            const std::string ou = std::string ("messages.") + rolesMessages[i] + ".";
            if (! l.objet (me, "messages.", rolesMessages[i], un))
                continue;
            l.champsConnus (un, ou, { "courbe", "cc", "ducking" });
            auto& m = rec.messages[i];
            if (const int c = choix (l, un, ou, "courbe", { "aucune", "tension", "arche", "montee", "vague" }); c >= 0)
                m.courbe = static_cast<Courbe> (c);
            l.entier (un, ou, "cc", false, 1, 119, m.numero);
            if (! l.echoue() && ! numeroPermis (m.numero))
                l.signaler (ou + "cc", "32 a 63 sont les octets de poids faible des controleurs 0 a 31 : choisir un autre numero");
            l.taux (un, ou, "ducking", 0.0, 1.0, false, m.ducking);
            const bool rolePose = i == 1 || (i == 0 && rec.roles.basse) || (i == 2 && rec.roles.arpege) || (i == 3 && rec.roles.melodie);
            if (! l.echoue() && m.actif() && ! rolePose)
                l.signaler (std::string ("messages.") + rolesMessages[i], "le role n'est pas pose (section \"roles\")");
            if (! l.echoue() && m.ducking > 0.0 && ! rec.roles.batterie)
                l.signaler (ou + "ducking", "demande une batterie (roles.batterie) : le ducking suit sa grosse caisse");
            if (! l.echoue() && m.actif() && (rec.roles.aucun() || rec.sorties != Sorties::roles))
                l.signaler (std::string ("messages.") + rolesMessages[i], "s'ecrit sur la piste du role : section \"roles\" et export.sorties \"roles\"");
        }
    }
    // Etape BE (regle retouche-ligne) : "retouches": [{ "role", "longueur", "notes": [[debut, fin, hauteur, force], ...] }],
    // dates en noires de la grille de composition, hauteur MIDI de 0 a 127, force de 1 a 127. Le role est pose.
    if (! l.echoue() && o.hasObjectMember ("retouches"))
    {
        const auto t = o["retouches"];
        if (! t.isArray() || t.size() > 6)
            l.signaler ("retouches", "attendu une liste (6 au plus) de { \"role\", \"longueur\", \"notes\" }");
        for (uint32_t i = 0; ! l.echoue() && t.isArray() && i < t.size(); ++i)
        {
            const std::string ou = "retouches[" + std::to_string (i) + "].";
            if (! t[i].isObject())
            {
                l.signaler ("retouches[" + std::to_string (i) + "]", "doit etre un objet");
                break;
            }
            l.champsConnus (t[i], ou, { "role", "longueur", "notes" });
            Retouche x;
            l.texte (t[i], ou, "role", true, x.role);
            if (! l.echoue() && (! roleRetouchable (x.role) || x.role == "accords"))
                l.signaler (ou + "role", "attendu basse, arpege, melodie, nappe, contrechant ou batterie");
            for (const auto& autre : rec.retouches)
                if (! l.echoue() && autre.role == x.role)
                    l.signaler (ou + "role", "\"" + x.role + "\" deja retouche");
            if (! l.echoue() && t[i].hasObjectMember ("longueur"))
            {
                const auto lon = t[i]["longueur"];
                if (! lon.isInt() && ! lon.isFloat())
                    l.signaler (ou + "longueur", "attendu un nombre de noires, de 0 a 4096");
                else
                {
                    x.longueur = lon.getWithDefault<double> (-1.0);
                    if (! (x.longueur >= 0.0 && x.longueur <= 4096.0))
                        l.signaler (ou + "longueur", "attendu un nombre de noires, de 0 a 4096");
                }
            }
            const auto n = t[i]["notes"];
            if (! l.echoue() && (! t[i].hasObjectMember ("notes") || ! n.isArray() || n.size() == 0 || n.size() > 4096))
                l.signaler (ou + "notes", "attendu une liste (1 a 4096) de [debut, fin, hauteur, force]");
            for (uint32_t k = 0; ! l.echoue() && k < n.size(); ++k)
            {
                const auto en = n[k];
                const auto nombre = [&en] (uint32_t j, double& val) {
                    if (j >= en.size() || (! en[j].isInt() && ! en[j].isFloat()))
                        return false;
                    val = en[j].getWithDefault<double> (-1.0);
                    return std::isfinite (val);
                };
                double d = 0, f = 0, ht = 0, fo = 0;
                if (! en.isArray() || en.size() != 4 || ! nombre (0, d) || ! nombre (1, f) || ! nombre (2, ht) || ! nombre (3, fo)
                    || d < 0.0 || f <= d || f > 4096.0 || (x.longueur > 0.0 && d >= x.longueur) || ht < 0 || ht > 127 || ht != std::floor (ht)
                    || fo < 1 || fo > 127 || fo != std::floor (fo))
                {
                    l.signaler (ou + "notes[" + std::to_string (k) + "]",
                                "attendu [debut, fin, hauteur, force] : 0 <= debut < fin <= 4096 (debut dans la longueur), hauteur 0 a 127, force 1 a 127");
                    break;
                }
                NoteRythmee nr;
                nr.debut = d;
                nr.fin = f;
                nr.hauteur = static_cast<int> (ht);
                nr.force = static_cast<int> (fo);
                x.notes.push_back (nr);
            }
            if (l.echoue())
                break;
            if (x.role == "basse") rec.roles.basse = true;
            else if (x.role == "arpege") rec.roles.arpege = true;
            else if (x.role == "melodie") rec.roles.melodie = true;
            else if (x.role == "nappe") rec.roles.nappe = true;
            else if (x.role == "contrechant") rec.roles.contrechant = true;
            else rec.roles.batterie = true;
            rec.retouches.push_back (std::move (x));
        }
    }
    // Etape AH : les accents de la batterie demandent une batterie.
    if (! l.echoue() && rec.accentsAccords && ! rec.roles.batterie)
        l.signaler ("harmonie.accents", "\"batterie\" demande une batterie (roles.batterie)");
    if (! l.echoue() && rec.roles.melodie && rec.roles.reglagesMelodie.accents == AccentsMelodie::batterie && ! rec.roles.batterie)
        l.signaler ("roles.melodie.accents", "\"batterie\" demande une batterie (roles.batterie)");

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
    // Etape AI : les cases de passage de la modulation remplacent celles du cycle.
    if (s.module && s.passages.size() == d.cases.size())
        for (size_t k = 0; k < d.cases.size(); ++k)
            if (! s.passages[k].empty())
                d.cases[k] = s.passages[k];
    d.emprunts = s.emprunts;
    d.departTonique = rec.departTonique;
    d.cadence = rec.cadence;
    if (rec.tension) // etape AE : la cadence de la partie (ouverte, conclusive), dans les bornes de harmonie.cadence
        d.cadence = std::clamp (rec.cadence * profilPartie (s.partie).cadence, 0.0, 2.0);
    d.phrase = rec.phrase;
    d.repetition = rec.repetition;
    d.acceleration = rec.acceleration;
    d.boucle = rec.boucle;
    d.surprise = s.surprise;
    d.graine = rec.graine;
    d.section = static_cast<std::uint32_t> (i);
    return d;
}

namespace
{
// Voix elastiques (paliers/PALIER-4.md 8.1 ; regle voix-elastiques). Le nombre de voix de la conduite suit les roles
// poses, avec sa raison dans les remarques :
// - une basse posee qui ne suit pas le motif joue a part (basse libre, regle voix-basse-libre) : la realisation ne
//   garde que des voix d'accord, au moins trois (decision de Fx du 03/12, reponse 2) ;
// - une melodie posee : les voix d'accord passent sous elle, plafond = le bas de la fenetre de la melodie (ambitus au
//   milieu de son registre) ;
// - avec une basse posee (ligne ou voix grave), les voix d'accord restent au-dessus de do3 (Kovarsky 2021 : avec un
//   bassiste, la main gauche ne descend pas sous l'octave au-dessous du do central).
// Trois voix d'accord d'abord, une de plus tant qu'un accord n'y tient pas (seule la quinte, ou en basse libre la
// fondamentale, peut manquer). Nombre de voix, tessitures ou profil d'ecriture imposes : rien ne change, une remarque
// le dit. Rend vrai si la realisation est faite ici (c.realisation, reussie ou non), faux si composer doit la faire.
bool voixElastiques (const Base& base, const Recette& rec, DemandeVoix& dv, Composition& c, std::vector<std::string>& remarques)
{
    const auto& ro = rec.roles;
    const bool libre = ro.basse && ro.reglagesBasse.jeu != JeuBasse::motif;
    if (! ro.melodie && ! libre)
    {
        remarques.push_back ("voix elastiques : rien a changer (ni melodie, ni basse jouee a part)");
        return false;
    }
    const ProfilEcriture* ecr = base.ecriture (rec.ecriture.id);
    if (rec.voix != 0 || ! rec.tessitures.empty() || ecr == nullptr || ecr->voix > 0 || ecr->tessitures.empty())
    {
        remarques.push_back ("voix elastiques : nombre de voix, tessitures ou profil d'ecriture imposes, gardes tels quels");
        return false;
    }
    const Mode* mode = base.mode (rec.mode);
    const Systeme* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (s == nullptr || s->periode != 12)
    {
        remarques.push_back ("voix elastiques : systeme de plus ou moins de douze pas, voix gardees telles quelles");
        return false;
    }
    int grave = ecr->tessitures.front().bas, aigu = ecr->tessitures.front().haut;
    for (const auto& t : ecr->tessitures)
    {
        grave = std::min (grave, t.bas);
        aigu = std::max (aigu, t.haut);
    }
    constexpr int do3 = 48, do4 = 60;
    int plafond = aigu;
    std::string raison;
    if (ro.melodie)
    {
        // Le bas de la fenetre de la melodie : "ambitus" demi-tons au milieu de son registre (regle melodie-intervalles).
        const auto& rm = ro.reglagesMelodie;
        plafond = (rm.registre.bas + rm.registre.haut - rm.ambitus) / 2;
        raison = "sous la melodie (plafond " + ecrireHauteur (*s, plafond) + ", le bas de sa fenetre d'ambitus)";
        if (plafond > aigu)
        {
            plafond = aigu;
            raison = "sous la melodie autant que possible (plafond " + ecrireHauteur (*s, aigu) + ", l'aigu du profil d'ecriture)";
        }
        if (plafond < do4)
        {
            plafond = do4;
            raison = "sous la melodie autant que possible (plafond do4 : la melodie descend plus bas, le critique signale les croisements)";
        }
    }
    const bool voixDeBasse = ro.basse && ! libre;          // jeu "motif" : la voix grave realisee est la basse
    const int planche = ro.basse ? do3 : grave;            // bas des voix d'accord
    if (planche >= plafond)
    {
        remarques.push_back ("voix elastiques : pas de place sous la melodie, voix gardees telles quelles");
        return false;
    }
    dv.basseLibre = libre;
    for (int nc = 3; nc <= 6; ++nc)
    {
        dv.voix = nc + (voixDeBasse ? 1 : 0);
        dv.tessitures.clear();
        if (voixDeBasse)
            dv.tessitures.push_back ({ grave, std::max (grave + 12, plafond - 12) });
        for (int v = 0; v < nc; ++v)
            dv.tessitures.push_back ({ v == 0 && ! ro.basse ? grave : planche, plafond });
        c.realisation = realiser (base, dv);
        if (c.realisation || c.realisation.erreur.rfind ("champ \"voix\"", 0) != 0)
            break;
    }
    if (! c.realisation)
    {
        // Aucune disposition dans ces registres : la conduite d'avant, une remarque le dit.
        remarques.push_back ("voix elastiques : aucune disposition sous la melodie et au-dessus de la basse ("
                             + c.realisation.erreur + "), voix gardees telles quelles");
        dv.voix = rec.voix;
        dv.tessitures = rec.tessitures;
        dv.basseLibre = false;
        c.realisation = {};
        return false;
    }
    std::string texte = "voix elastiques : " + std::to_string (dv.voix - (voixDeBasse ? 1 : 0)) + " voix d'accord";
    if (voixDeBasse)
        texte += " au-dessus de la voix grave (basse qui suit le motif)";
    if (libre)
        texte += ", la basse jouee a part (" + std::string (nomJeu (ro.reglagesBasse.jeu)) + ") : la voix grave des accords se libere";
    if (! raison.empty())
        texte += ", " + raison;
    if (ro.basse)
        texte += ", au-dessus de do3 (place laissee a la basse)";
    remarques.push_back (texte);
    if (ro.basse && ro.reglagesBasse.registre.haut > plafond)
        remarques.push_back ("voix elastiques : le registre de la basse monte jusqu'a " + ecrireHauteur (*s, ro.reglagesBasse.registre.haut)
                             + ", au-dessus des accords : elle peut les croiser");
    c.basseLibre = libre;
    if (libre)
    {
        const auto ton = s->lireNote (rec.tonique);
        for (const auto& a : c.accords)
        {
            const auto cl = classesAccord (*s, a);
            c.basseDe.push_back (ton && ! cl.empty() ? ((cl.front() + s->classeNote (*ton)) % 12 + 12) % 12 : 0);
        }
    }
    return true;
}
}

std::string poserGrille (const Base& base, Recette& r, size_t section, std::string_view texte)
{
    if (section >= r.sections.size())
        return "section " + std::to_string (section) + " : la recette en a " + std::to_string (r.sections.size());
    const Mode* mode = base.mode (r.mode);
    const Systeme* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (systeme == nullptr)
        return "\"" + r.mode + "\" n'est pas un mode de la base";
    auto& sec = r.sections[section];
    if (sec.module)
        return "la section " + sec.nom + " module : ecrire sa grille dans la recette (\"grille\")";
    const auto g = lireGrille (*systeme, mode->degres, texte);
    if (! g)
        return "grille : " + g.erreur;
    const auto p = progressionDeGrille (*g.valeur, r.accordsParMesure);
    if (! p)
        return "grille : " + p.erreur + " (harmonie.accords_par_mesure = " + std::to_string (r.accordsParMesure) + ")";
    // La section garde ses mesures quand le cycle les remplit (il s'y repete), sinon prend celles de la grille.
    const int cases = sec.mesures * r.accordsParMesure;
    const int cycle = static_cast<int> (p.valeur->size());
    if (cycle == 0 || cases <= 0 || cases % cycle != 0)
        sec.mesures = static_cast<int> (g.valeur->mesures.size());
    int total = 0;
    for (const auto& x : r.sections)
        total += (&x == &sec ? sec.mesures : x.mesures) * r.accordsParMesure;
    if (total > accordsMax)
        return "grille : plus de " + std::to_string (accordsMax) + " accords dans la piece";
    sec.progression = *p.valeur;
    sec.accords = 0;
    return {};
}

std::vector<std::string> grillesDe (const Base& base, const Composition& c, bool moderne)
{
    std::vector<std::string> g;
    const Mode* mode = base.mode (c.recette.mode);
    const Systeme* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (! c || systeme == nullptr)
        return g;
    for (size_t s = 0; s < c.recette.sections.size(); ++s)
    {
        std::vector<std::string> accords;
        for (size_t i = 0; i < c.chiffrages.size() && i < c.sectionDe.size(); ++i)
            if (c.sectionDe[i] == static_cast<int> (s))
                accords.push_back (c.chiffrages[i]);
        g.push_back (ecrireGrille (*systeme, mode->degres, grilleDeProgression (accords, c.recette.accordsParMesure),
                                   moderne ? Notation::moderne : Notation::classique));
    }
    return g;
}

Composition composer (const Base& base, const Recette& lue)
{
    Composition c;
    c.lue = lue;
    Recette rec = lue;
    // Etape AE : une partie seule (ou des sections toutes de la meme partie) regle ses roles selon son profil (registre,
    // densite, ouverture). Plusieurs parties : les roles gardent leurs reglages (une ligne couvre toute la piece), la courbe pilote les velocites.
    const auto memePartie = [] (const Recette& r) {
        for (const auto& sec : r.sections)
            if (sec.partie != r.sections[0].partie || sec.energie != r.sections[0].energie)
                return false;
        return ! r.sections.empty();
    };
    if (rec.tension && memePartie (rec))
        reglerRoles (rec.roles, profilSelon (rec.sections[0].partie, rec.sections[0].energie));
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
                                             { "departTonique", "harmonie.depart_tonique" }, { "cadence", "harmonie.cadence" },
                                             { "phrase", "harmonie.phrase" }, { "repetition", "harmonie.repetition" },
                                             { "acceleration", "harmonie.acceleration" } });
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
    dv.imposees = rec.imposees;
    for (const auto& ni : rec.imposees)
        if (ni.accord >= static_cast<int> (c.accords.size()))
        {
            c.erreur = "champ \"voix.imposees\" : accord " + std::to_string (ni.accord + 1) + " au-dela de la piece ("
                       + std::to_string (c.accords.size()) + " accords)";
            return c;
        }
    std::vector<std::string> remarquesElastiques;
    if (! (rec.voixElastiques && voixElastiques (base, rec, dv, c, remarquesElastiques)))
        c.realisation = realiser (base, dv);
    for (auto& t : remarquesElastiques)
        c.realisation.remarques.insert (c.realisation.remarques.begin(), std::move (t));
    if (! c.realisation)
    {
        c.erreur = traduire (c.realisation.erreur, { { "boucle", "harmonie.boucle" }, { "voix", "voix.nombre" },
                                                     { "tessitures", "voix.tessitures" }, { "accords", "sections" },
                                                     { "ecriture", "voix.ecriture" }, { "eteintes", "voix.eteintes" },
                                                     { "imposees", "voix.imposees" } });
        return c;
    }
    // Les lignes des roles (paliers/PALIER-3.md, etape M) : elles ne changent rien a ce qui precede.
    // Etape BE (regle retouche-ligne) : un role retouche joue les notes du clip, telles quelles (ni composees, ni
    // eclaircies, ni nuancees) ; les roles d'apres et la critique se refont autour.
    const double longueurPiece = static_cast<double> (c.accords.size()) * rec.temps / std::max (1, rec.accordsParMesure);
    const auto retouche = [&rec] (std::string_view role) {
        return std::any_of (rec.retouches.begin(), rec.retouches.end(), [role] (const Retouche& x) { return x.role == role; });
    };
    const auto poser = [&] (std::string_view role, LigneRole& l) {
        l = {};
        appliquerRetouche (rec, role, longueurPiece, l.notes, l.raisons);
        l.remarques.push_back ("retouche : " + std::to_string (l.notes.size()) + " notes du clip, jouees telles quelles");
    };
    if (rec.roles.batterie && retouche ("batterie"))
    {
        poser ("batterie", c.batterie);
        if (rec.accentsAccords)
            c.motifAccents = motifDesAccents (c.batterie, static_cast<double> (rec.temps));
    }
    else if (rec.roles.batterie)
    {
        c.batterie = jouerBatterie (base, c, rec.roles.reglagesBatterie);
        if (! c.batterie)
        {
            c.erreur = c.batterie.erreur;
            return c;
        }
        if (rec.accentsAccords) // etape AH : sur le patron tel quel
            c.motifAccents = motifDesAccents (c.batterie, static_cast<double> (rec.temps));
    }
    if (rec.roles.basse && retouche ("basse"))
        poser ("basse", c.basse);
    else if (rec.roles.basse)
    {
        c.basse = ligneDeBasse (base, c, rec.roles.reglagesBasse);
        if (! c.basse)
        {
            c.erreur = c.basse.erreur;
            return c;
        }
        // Basse et kick (regles batterie-basse-*) : la basse posee se cale sur le kick, Suit ou Evite.
        // Une phrase ecrite laisse deja sa place au kick : elle se joue telle quelle.
        if (rec.roles.batterie && (rec.roles.reglagesBasse.ecrite.empty() || ! phraseJouable (c)))
            c.basse = basseSurKick (c, c.basse, c.batterie, basseKickDe (base, rec.roles));
    }
    if (rec.roles.arpege && retouche ("arpege"))
        poser ("arpege", c.arpege);
    else if (rec.roles.arpege)
    {
        c.arpege = arpeger (base, c, rec.roles.reglagesArpege, rec.roles.basse && ! c.basseLibre);
        if (! c.arpege)
        {
            c.erreur = c.arpege.erreur;
            return c;
        }
    }
    if (rec.roles.melodie && retouche ("melodie"))
    {
        poser ("melodie", c.melodie);
        c.avis = critiquerMelodieAccords (base, c);
    }
    else if (rec.roles.melodie)
    {
        c.melodie = composerMelodie (base, c, rec.roles.reglagesMelodie);
        if (! c.melodie)
        {
            c.erreur = c.melodie.erreur;
            return c;
        }
        // Etape AH (regles accents-grille-commune, melodie-caisse-claire) : la melodie sur les accents de la batterie ou
        // des accords ; en backbeat, elle evite la caisse claire. Libre : comme avant.
        const auto& rm = rec.roles.reglagesMelodie;
        if (rm.accents != AccentsMelodie::libre && (rm.ecrite.empty() || ! phraseJouable (c)))
        {
            const double parCase = static_cast<double> (rec.temps) / rec.accordsParMesure;
            std::vector<double> grille;
            if (rm.accents == AccentsMelodie::batterie)
                grille = accentsBatterie (c.batterie);
            else
                grille = attaquesAccords (motifDesAccords (base, c), static_cast<int> (c.accords.size()), parCase);
            const auto evitees = rec.roles.batterie && backbeat (c.batterie) ? caisseClaire (c.batterie) : std::vector<double> {};
            const int n = calerMelodie (c.melodie, grille, evitees, parCase, static_cast<double> (rm.phrase * rec.temps));
            c.melodie.remarques.push_back ("accents (" + std::string (nomAccentsMelodie (rm.accents)) + ") : " + std::to_string (n)
                                           + " attaques calees" + (evitees.empty() ? "" : ", caisse claire evitee (backbeat)"));
        }
        c.avis = critiquerMelodieAccords (base, c);
    }
    if (rec.roles.nappe && retouche ("nappe"))
        poser ("nappe", c.nappe);
    else if (rec.roles.nappe) // etape AN
    {
        c.nappe = composerNappe (base, c, rec.roles.reglagesNappe);
        if (! c.nappe)
        {
            c.erreur = c.nappe.erreur;
            return c;
        }
    }
    if (rec.roles.contrechant && retouche ("contrechant"))
        poser ("contrechant", c.contrechant);
    else if (rec.roles.contrechant) // etape AO : apres la melodie calee (il lui repond)
    {
        c.contrechant = composerContrechant (base, c, rec.roles.reglagesContrechant);
        if (! c.contrechant)
        {
            c.erreur = c.contrechant.erreur;
            return c;
        }
    }
    if (rec.roles.fx) // etape CF : sur la forme seule (ni accords ni autres roles)
    {
        auto f = composerFx (c, rec.roles.reglagesFx);
        if (! f)
        {
            c.erreur = f.ligne.erreur;
            return c;
        }
        c.fx = std::move (f.ligne);
        c.rampesFx = std::move (f.rampes);
        c.coupuresFx = std::move (f.coupures); // etape DB : appliquees aux lignes en fin de composition, aux accords a l'export
    }
    // Etape AG : les reglages de jeu de la batterie (sans courbe de tension ; avec, ils se posent dans le bloc suivant).
    if (rec.roles.batterie && ! rec.tension && ! retouche ("batterie"))
        reglerBatterie (c.batterie, rec.roles.reglagesBatterie, std::abs (facteurMesure (rec) - 1.0) < 1.0e-9 ? static_cast<double> (rec.temps) : 0.0);
    // Etape AE : la courbe de tension, lue par tous les roles (velocites ; densite de la partie pour la batterie et
    // l'arpege). Les accords la lisent a l'export (velocite de chaque case).
    if (rec.tension)
    {
        c.tension = courbeTension (base, c, {});
        const double parCase = static_cast<double> (rec.temps) / rec.accordsParMesure;
        double debut = 0.0;
        for (const auto& sec : rec.sections)
        {
            const double fin = debut + sec.mesures * rec.accordsParMesure * parCase;
            const auto profil = profilSelon (sec.partie, sec.energie);
            if (! retouche ("batterie"))
                eclaircirBatterie (c.batterie, profil.densite, debut, fin);
            if (! retouche ("arpege"))
                eclaircirArpege (c.arpege, profil.densite, debut, fin);
            debut = fin;
        }
        if (rec.roles.batterie && ! retouche ("batterie"))
            reglerBatterie (c.batterie, rec.roles.reglagesBatterie, std::abs (facteurMesure (rec) - 1.0) < 1.0e-9 ? static_cast<double> (rec.temps) : 0.0); // etape AG : apres l'eclaircie (fantomes du patron), avant la nuance
        if (! memePartie (rec))
            c.realisation.remarques.push_back ("tension : plusieurs parties, registre et densite de la melodie gardes pour toute "
                                               "la piece (une partie seule les regle selon son profil)");
        const std::pair<LigneRole*, const char*> lignes[] { { &c.basse, "basse" }, { &c.arpege, "arpege" }, { &c.melodie, "melodie" },
                                                            { &c.batterie, "batterie" }, { &c.nappe, "nappe" }, { &c.contrechant, "contrechant" } };
        for (const auto& [l, role] : lignes)
            if (! retouche (role))
                nuancerLigne (*l, c.tension, parCase);
    }
    // Etape DB (regle fx-coupure) : les roles tons se taisent pendant les coupures (la batterie et les FX jouent). Apres
    // tout le reste : rien d'autre ne lit les lignes coupees pour composer. Les accords : a l'export (ils se rythment la).
    for (auto* l : { &c.basse, &c.arpege, &c.melodie, &c.nappe, &c.contrechant })
        couperLigne (*l, c.coupuresFx);
    if (rec.sorties == Sorties::voixSeparees && ! rec.roles.aucun() && tableSorties (c).empty())
        c.erreur = "champ \"export.sorties\" : voix separees : " + std::to_string (c.realisation.voix - premiereVoixAccords (c))
                   + " voix d'accord et les roles demandent plus de 15 canaux (le 10 est la batterie) : moins de voix, ou \"roles\"";
    return c;
}

MotifCompile motifDesAccords (const Base& base, const Composition& c)
{
    const auto& r = c.recette;
    if (r.accentsAccords && r.roles.batterie && ! c.motifAccents.frappes.empty())
        return c.motifAccents; // une batterie sans accent : le motif choisi, comme le plugin
    const Motif* m = r.motif.empty() ? nullptr : base.motif (r.motif);
    return m != nullptr ? compiler (*m) : MotifCompile {};
}

int premiereVoixAccords (const Composition& c)
{
    return c.recette.roles.basse && ! c.basseLibre ? 1 : 0;
}

const char* nomSorties (Sorties s)
{
    switch (s)
    {
        case Sorties::roles: return "roles";
        case Sorties::unCanal: return "un-canal";
        case Sorties::voixSeparees: return "voix-separees";
    }
    return "";
}

std::vector<SortieMidi> tableSorties (const Composition& c)
{
    std::vector<SortieMidi> t;
    const auto& ro = c.recette.roles;
    const int voixAccords = c.realisation.voix - premiereVoixAccords (c);
    if (voixAccords <= 0)
        return t;
    switch (c.recette.sorties)
    {
        case Sorties::unCanal:
            t.push_back ({ "Compost", 0, "tout", -1 });
            if (ro.batterie) t.push_back ({ "Batterie", 9, "batterie", -1 }); // regle batterie-export : toujours le canal 10
            if (ro.fx) t.push_back ({ "FX", 7, "fx", -1 }); // etape CF : a part comme la batterie, canal 8
            return t;
        case Sorties::roles:
            if (ro.basse) t.push_back ({ "Basse", 0, "basse", -1 });
            if (c.recette.pistes == Pistes::voix) // une piste par voix d'accord, toutes au canal 2 (comme l'export)
                for (int v = 0; v < voixAccords; ++v)
                    t.push_back ({ "Voix " + std::to_string (v + 1 + premiereVoixAccords (c)), 1, "accords", v });
            else
                t.push_back ({ "Accords", 1, "accords", -1 });
            if (ro.arpege) t.push_back ({ "Arpege", 2, "arpege", -1 });
            if (ro.melodie) t.push_back ({ "Melodie", 3, "melodie", -1 });
            if (ro.nappe) t.push_back ({ "Nappe", 4, "nappe", -1 }); // etape AN : canal 5
            if (ro.contrechant) t.push_back ({ "Contrechant", 5, "contrechant", -1 }); // etape AO : canal 6
            if (ro.fx) t.push_back ({ "FX", 7, "fx", -1 }); // etape CF : canal 8
            if (ro.batterie) t.push_back ({ "Batterie", 9, "batterie", -1 });
            return t;
        case Sorties::voixSeparees:
        {
            int canal = 0;
            const auto suivant = [&]() { const int k = canal++; if (canal == 9) ++canal; return k; }; // le canal 10 est la batterie (GM)
            if (ro.basse) t.push_back ({ "Basse", suivant(), "basse", -1 });
            for (int v = 0; v < voixAccords; ++v)
                t.push_back ({ "Accords " + std::to_string (v + 1), suivant(), "accords", v });
            if (ro.arpege) t.push_back ({ "Arpege", suivant(), "arpege", -1 });
            if (ro.melodie) t.push_back ({ "Melodie", suivant(), "melodie", -1 });
            if (ro.nappe) // etape AN : une voix par canal, comme les accords
                for (int v = 0; v < ro.reglagesNappe.voix; ++v)
                    t.push_back ({ "Nappe " + std::to_string (v + 1), suivant(), "nappe", v });
            if (ro.contrechant) t.push_back ({ "Contrechant", suivant(), "contrechant", -1 }); // etape AO
            if (ro.fx) t.push_back ({ "FX", suivant(), "fx", -1 }); // etape CF
            for (const auto& x : t)
                if (x.canal > 15)
                    return {};
            if (ro.batterie) t.push_back ({ "Batterie", 9, "batterie", -1 });
            return t;
        }
    }
    return t;
}

std::vector<Proposition> proposer (const Base& base, const Composition& c)
{
    std::vector<Proposition> p;
    if (! c || ! c.recette.roles.melodie || c.avis.empty())
        return p;
    const int avant = static_cast<int> (c.avis.size());
    // 1. Les accords une octave plus bas (la melodie et la basse ne bougent pas) : on re-critique la meme piece.
    {
        Composition d = c;
        const int premiere = premiereVoixAccords (c);
        // Avec une basse posee, les accords ne descendent pas sous do3 (Kovarsky 2021, regle voix-elastiques) ; sans
        // basse, pas sous do2.
        const int plancher = c.recette.roles.basse ? 48 : 36;
        bool possible = true;
        for (auto& h : d.realisation.hauteurs)
            for (size_t v = static_cast<size_t> (premiere); v < h.size(); ++v)
            {
                h[v] -= 12;
                possible = possible && h[v] >= plancher;
            }
        if (possible)
            p.push_back ({ "accords-octave-bas", "baisser les accords d'une octave (melodie et basse inchangees)", avant,
                           static_cast<int> (critiquerMelodieAccords (base, d).size()) });
    }
    // 2. Voix elastiques : les accords passent sous la melodie (la piece est refaite, la melodie peut changer).
    if (! c.recette.voixElastiques)
    {
        Recette r = c.lue; // etape AJ : la recette lue (composer y pose les reglages de la partie une seule fois)
        r.voixElastiques = true;
        r.voix = 0;            // le nombre de voix et les tessitures de la recette laissent la place aux voix elastiques
        r.tessitures.clear();
        const auto d = composer (base, r);
        if (d && (d.realisation.voix != c.realisation.voix || d.realisation.hauteurs != c.realisation.hauteurs))
                p.push_back ({ "voix-elastiques", "voix elastiques : " + std::to_string (d.realisation.voix - premiereVoixAccords (d))
                                                      + " voix d'accord sous la melodie (la piece est refaite)",
                               avant, static_cast<int> (d.avis.size()) });
    }
    // 3. Laisser : les avis sont des avertissements, un choix d'ecriture peut les vouloir.
    p.push_back ({ "laisser", "laisser tel quel", avant, avant });
    return p;
}
}

namespace compost
{
std::vector<double> ecartsDeRecette (const Base& base, const Recette& r)
{
    if (r.accordage.empty())
        return {};
    const Mode* mode = base.mode (r.mode);
    const Systeme* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    const Accordage* a = s != nullptr ? accordageDe (*s, r.accordage) : nullptr;
    const auto tonique = s != nullptr ? s->lireNote (r.tonique) : std::nullopt;
    if (a == nullptr || ! tonique)
        return {};
    return ecartsDuTon (*s, *a, mode, *tonique);
}
}
