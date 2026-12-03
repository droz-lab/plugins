// Tests du navigateur de progressions unifie et des formes du morceau (etape U, paliers/PALIER-4.md 4.4 et 6) : regles
// navigateur-identifiant, navigateur-liste, navigateur-etiquettes, navigateur-poids, navigateur-retrouver,
// forme-classement, forme-filtre-style, forme-emplacements et les notices forme-... de savoir/formes/formes.json.
#include "essais.h"

#include "compost/familles.h"
#include "compost/formes.h"
#include "compost/navigateur.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace
{
using namespace compost;

Demande demande (const char* mode, std::vector<std::string> cases, int sons, std::vector<std::pair<std::string, double>> styles)
{
    Demande d;
    d.profil = "rock-pop-folk";
    d.mode = mode;
    d.sons = sons;
    d.cases = std::move (cases);
    d.styles = std::move (styles);
    d.graine = 11;
    return d;
}

// Le navigateur est le catalogue tel quel, ligne par ligne, plus ses ajouts.
void memeListe (const Base& base, const Demande& d, int k, const std::string& quoi)
{
    const auto cat = catalogue (base, d, k);
    const auto n = navigateur (base, d, k);
    verifier (cat && n, quoi + " : catalogue et navigateur rendus (" + cat.erreur + n.erreur + ")");
    if (! cat || ! n)
        return;
    verifier (n.lignes.size() == cat.progressions.size() && n.masse == cat.masse && n.permises == cat.permises
                  && n.complet == cat.complet(),
              quoi + " : meme taille, meme masse, memes permises");
    const auto* mode = base.mode (d.mode);
    const auto* sys = base.systeme (mode->systeme);
    std::set<std::string> vus;
    double cumul = 0.0;
    const auto sc = [&] {
        std::vector<std::vector<Accord>> a;
        for (const auto& e : cat.progressions)
            a.push_back (e.accords);
        return scoresStyle (base, d, a);
    }();
    for (size_t i = 0; i < n.lignes.size() && i < cat.progressions.size(); ++i)
    {
        const auto& l = n.lignes[i];
        const auto& e = cat.progressions[i];
        const auto ou = quoi + ", ligne " + std::to_string (i + 1);
        verifier (l.entree.cases == e.cases && l.entree.part == e.part && l.entree.accords == e.accords, ou + " : meme progression, meme part");
        // Identifiant : non vide, unique, relu en memes accords, le meme depuis les chiffrages du mode.
        verifier (l.identifiant.rfind ("p1:", 0) == 0, ou + " : identifiant \"" + l.identifiant + "\"");
        verifier (vus.insert (l.identifiant).second, ou + " : identifiant unique");
        const auto relu = lireIdentifiant (*sys, l.identifiant);
        verifier (relu && *relu.valeur == e.accords, ou + " : identifiant relu en memes accords (" + relu.erreur + ")");
        verifier (identifiantDesCases (base, d.mode, e.cases) == l.identifiant, ou + " : identifiant depuis les cases du mode");
        // Segments bout a bout, dans le meme ordre que choisirAuRang.
        verifier (l.debut == cumul, ou + " : debut du segment");
        cumul += e.part;
        verifier (l.fin == cumul, ou + " : fin du segment");
        // Retrouver : le meme rang, et le rang sans tirage rend la meme progression.
        const auto r = retrouver (n, l.identifiant);
        verifier (r.indice == static_cast<int> (i), ou + " : retrouvee a son rang");
        if (r.atteignable)
        {
            const auto c = choisirAuRang (base, d, cat, r.position, false);
            verifier (c && c.indice == static_cast<int> (i), ou + " : le milieu du segment rend la meme progression");
        }
        // Familles et etiquettes.
        verifier (l.familles == famillesDe (*sys, mode->degres, e.accords, d.boucle), ou + " : familles");
        verifier (static_cast<int> (l.etiquettes.size()) <= etiquettesMax, ou + " : trois etiquettes au plus");
        for (size_t t = 0; t < l.etiquettes.size(); ++t)
        {
            verifier (l.etiquettes[t].score >= seuilFiltreStyle, ou + " : etiquette au-dessus du seuil");
            if (t > 0)
                verifier (l.etiquettes[t - 1].score >= l.etiquettes[t].score, ou + " : etiquettes du plus haut score au plus bas");
        }
        int auDessus = 0;
        for (size_t s = 0; s < sc.profils.size(); ++s)
        {
            const bool dans = std::any_of (l.etiquettes.begin(), l.etiquettes.end(),
                                           [&] (const EtiquetteStyle& x) { return x.profil == sc.profils[s]; });
            const auto filtre = filtrerStyle (sc, static_cast<int> (s));
            const bool garde = std::binary_search (filtre.begin(), filtre.end(), static_cast<int> (i));
            auDessus += garde ? 1 : 0;
            if (dans)
                verifier (garde, ou + " : etiquette " + sc.noms[s] + " aussi gardee par le filtre de style");
        }
        verifier (static_cast<int> (l.etiquettes.size()) == std::min (auDessus, etiquettesMax), ou + " : toutes les etiquettes du filtre, trois au plus");
        verifier (l.scores == sc.scores[i], ou + " : scores de style");
    }
    // Inconnue : rien.
    verifier (retrouver (n, "p1:bII bII bII").indice == -1 && retrouver (n, "").indice == -1, quoi + " : progression hors liste introuvable");
    // 🎲 : le meme tirage que le rang avec tirage.
    for (double x : { 0.0, 0.2, 0.5, 0.97 })
    {
        const auto t = tirerPres (base, d, n, x);
        const auto c = choisirAuRang (base, d, cat, x, true);
        verifier (t.choix && c && t.choix.indice == c.indice && t.choix.position == c.position
                      && t.choix.progression.cases == c.progression.cases,
                  quoi + " : 🎲 = rang avec tirage a " + std::to_string (x));
        verifier (! t.identifiant.empty() && (t.choix.indice < 0 || t.identifiant == n.lignes[static_cast<size_t> (t.choix.indice)].identifiant),
                  quoi + " : identifiant du tirage");
    }
}

void navigateurs (const Base& base)
{
    // Releve de la 0.1.5 (moteur 0.15.0, commit 2325a9f, compost catalogue sur ionien, 4 cases, triades, pop rock) : les
    // quatre premieres lignes et leurs parts ; la liste entiere a ete comparee a celle du moteur 0.18.0 sur cinq reglages.
    {
        const auto n = navigateur (base, demande ("ionien", { "?", "?", "?", "?" }, 3, { { "rock-pop-folk", 1.0 } }), 500);
        const std::vector<std::pair<std::string, double>> releve { { "p1:I IV I IV", 0.279726 }, { "p1:I IV I V", 0.113702 },
                                                                   { "p1:I V I IV", 0.113702 }, { "p1:I ii I ii", 0.072384 } };
        verifier (n && n.lignes.size() == 186, "releve 0.1.5 : 186 lignes");
        for (size_t i = 0; i < releve.size() && i < n.lignes.size(); ++i)
            verifier (n.lignes[i].identifiant == releve[i].first && std::abs (n.lignes[i].entree.part - releve[i].second) < 5e-7,
                      "releve 0.1.5, ligne " + std::to_string (i + 1) + " : " + n.lignes[i].identifiant);
    }
    // Les reglages de la 0.1.5 : pop rock seul (defaut), un style et "un peu de" un autre (35 %), quatre sons.
    memeListe (base, demande ("ionien", { "?", "?", "?", "?" }, 3, { { "rock-pop-folk", 1.0 } }), 500, "ionien 4 cases, pop rock");
    memeListe (base, demande ("ionien", { "?", "?", "?", "?" }, 3, { { "style-jazz", 1.0 }, { "style-latin", 0.35 } }), 200,
               "ionien 4 cases, jazz et un peu de latin");
    memeListe (base, demande ("eolien", { "?", "?", "?", "?", "?", "?", "?", "?" }, 4, { { "rock-pop-folk", 1.0 } }), 120,
               "eolien 8 cases, quatre sons");
    memeListe (base, demande ("dorien", { "?", "?", "?", "?" }, 3, stylesDesEtiquettes (base, {})), 150, "dorien, tous les styles");
}

void etiquettesDeFiltre (const Base& base)
{
    const auto tous = stylesDesEtiquettes (base, {});
    int pesables = 0;
    for (const auto& p : base.profils)
        pesables += p.style.empty() ? 0 : 1;
    verifier (static_cast<int> (tous.size()) == pesables && pesables >= 12, "navigateur-poids : aucune etiquette = tous les styles pesables");
    verifier (std::all_of (tous.begin(), tous.end(), [] (const auto& p) { return p.second == 1.0; }), "navigateur-poids : a parts egales");
    verifier (stylesDesEtiquettes (base, { { "style-jazz", 0.0 }, { "style-blues", 0.0 } }) == tous, "navigateur-poids : tout a zero = tous les styles");
    const auto deux = stylesDesEtiquettes (base, { { "rock-pop-folk", 0.0 }, { "style-jazz", 1.0 }, { "style-latin", 0.35 } });
    verifier (deux == std::vector<std::pair<std::string, double>> { { "style-jazz", 1.0 }, { "style-latin", 0.35 } },
              "navigateur-poids : les poids non nuls passent tels quels");
}

// Un etat 0.1.5 garde ses accords en chiffrage du mode (attributs "x0" a "x7") et son rang : la progression se
// retrouve par son identifiant, quels que soient les poids, la tonique ou la place qu'elle prend dans la nouvelle liste.
void etatAncien (const Base& base)
{
    const std::vector<std::string> x { "I", "V", "vi", "IV" };
    const auto id = identifiantDesCases (base, "ionien", x);
    verifier (id == "p1:I V vi IV", "identifiant de I V vi IV : " + id);
    const auto pop = navigateur (base, demande ("ionien", { "?", "?", "?", "?" }, 3, { { "rock-pop-folk", 1.0 } }), 500);
    const auto jazz = navigateur (base, demande ("ionien", { "?", "?", "?", "?" }, 3, { { "style-jazz", 1.0 } }), 500);
    const auto a = retrouver (pop, id), b = retrouver (jazz, id);
    verifier (a.indice >= 0 && b.indice >= 0, "etat 0.1.5 : I V vi IV retrouvee en pop rock et en jazz");
    if (a.indice >= 0 && b.indice >= 0)
        verifier (pop.lignes[static_cast<size_t> (a.indice)].entree.cases == x && jazz.lignes[static_cast<size_t> (b.indice)].entree.cases == x,
                  "etat 0.1.5 : memes cases");
    // Mode relu : en eolien, "i VI III VII" s'ecrit autrement en reference.
    const auto m = identifiantDesCases (base, "eolien", { "i", "VI", "III", "VII" });
    verifier (m == "p1:i bVI bIII bVII", "identifiant de i VI III VII en eolien : " + m);
    verifier (identifiantDesCases (base, "ionien", { "I", "Zz" }).empty(), "case illisible : pas d'identifiant");
    const auto* sys = base.systeme (base.mode ("ionien")->systeme);
    verifier (! lireIdentifiant (*sys, "I V vi IV"), "identifiant sans prefixe refuse");
    // Alias du systeme ("o" pour "°") : la meme progression (navigateur-retrouver avec le systeme).
    {
        const auto n = navigateur (base, demande ("ionien", { "?", "?", "?", "?" }, 3, { { "rock-pop-folk", 1.0 } }), 500);
        int vue = -1;
        for (size_t i = 0; i < n.lignes.size() && vue < 0; ++i)
            if (n.lignes[i].identifiant.find ("vii°") != std::string::npos)
                vue = static_cast<int> (i);
        verifier (vue >= 0, "une ligne avec vii° dans la liste pop rock");
        if (vue >= 0)
        {
            auto alias = n.lignes[static_cast<size_t> (vue)].identifiant;
            alias.replace (alias.find ("vii°"), std::string ("vii°").size(), "viio");
            verifier (retrouver (n, *sys, alias).indice == vue, "alias viio retrouve la ligne de vii° : " + alias);
        }
    }
    // Accords appliques et emprunts : identifiant relu tel quel.
    {
        auto d = demande ("ionien", { "?", "?", "?", "?" }, 4, { { "style-jazz", 1.0 } });
        d.emprunts = { "V7/ii", "V7/V", "iv" };
        const auto n = navigateur (base, d, 400);
        bool applique = false;
        for (const auto& l : n.lignes)
        {
            applique = applique || l.identifiant.find ('/') != std::string::npos;
            const auto relu = lireIdentifiant (*sys, l.identifiant);
            verifier (relu && *relu.valeur == l.entree.accords && retrouver (n, *sys, l.identifiant).indice >= 0, "emprunts : " + l.identifiant);
        }
        verifier (applique, "emprunts : au moins un accord applique dans la liste");
    }
    // Un seul accord.
    {
        const auto n = navigateur (base, demande ("ionien", { "?" }, 3, { { "rock-pop-folk", 1.0 } }), 10);
        verifier (n && ! n.lignes.empty() && n.lignes[0].identifiant == "p1:I", "un seul accord : p1:I");
    }
    verifier (! lireIdentifiant (*sys, "p1:I  V"), "identifiant avec un accord vide refuse");
}

void formes (const Base& base)
{
    verifier (base.formes.size() == 11, "formes : 11 formes (PALIER-4.md 6.2), lu " + std::to_string (base.formes.size()));
    std::set<int> numeros;
    for (size_t i = 0; i < base.formes.size(); ++i)
    {
        const auto& f = base.formes[i];
        numeros.insert (f.numero);
        const auto* r = base.trouver (f.id);
        verifier (r != nullptr && r->test == "formes" && ! r->source.ref.empty(), f.id + " : notice avec source et test");
        if (f.numero != 0)
            verifier (r != nullptr && ! r->source.url.empty(), f.id + " : source avec adresse");
        const auto p = planForme (f);
        verifier (! p.emplacements.empty() && static_cast<int> (p.emplacements.size()) <= emplacementsMax, f.id + " : 1 a 8 emplacements");
        verifier (p.suite.size() == (f.numero == 0 ? 1u : f.parties.size()), f.id + " : une entree de la suite par partie jouee");
        for (size_t k = 0; k < p.suite.size() && f.numero != 0; ++k)
            verifier (p.parties[static_cast<size_t> (p.suite[k])] == f.parties[k], f.id + " : la suite renvoie a la bonne partie");
        for (const auto& s : f.styles)
            verifier (base.profil (s) != nullptr && ! base.profil (s)->style.empty(), f.id + " : style pesable " + s);
        verifier (formeDeNumero (base, f.numero) == &f, f.id + " : retrouvee par son numero");
    }
    verifier (numeros.size() == base.formes.size() && *numeros.begin() == 0 && *numeros.rbegin() == 10, "formes : numeros uniques, 0 a 10");
    verifier (! base.formes.empty() && base.formes[0].numero == 0, "forme-classement : la boucle en tete du fichier");
    // Le pont manque plus souvent qu'il n'est la (de Clercq 2017, Hit Songs Deconstructed 2024) : sans pont d'abord.
    verifier (base.formes.size() > 2 && base.formes[1].id == "forme-couplet-refrain" && base.formes[2].id == "forme-couplet-refrain-pont",
              "forme-classement : couplet-refrain sans pont avant la forme avec pont");
    verifier (formeDeNumero (base, 99) == nullptr, "formes : numero inconnu");

    // Boucle : les 8 emplacements d'avant, nommes Partie 1 a 8.
    const auto* boucle = formeDeNumero (base, 0);
    if (boucle != nullptr)
    {
        const auto p = planForme (*boucle);
        verifier (p.emplacements.size() == 8 && p.emplacements[0] == "Partie 1" && p.emplacements[7] == "Partie 8" && p.suite == std::vector<int> { 0 },
                  "forme-emplacements : la boucle garde Partie 1 a Partie 8");
    }
    // Couplet-refrain avec pont : couplet 1 et 2 partagent leur emplacement.
    const auto* cr = base.forme ("forme-couplet-refrain-pont");
    if (cr != nullptr)
    {
        const auto p = planForme (*cr);
        verifier (p.emplacements == std::vector<std::string> { "Intro", "Couplet", "Refrain", "Pont", "Outro" }
                      && p.suite == std::vector<int> { 0, 1, 2, 1, 2, 3, 2, 4 },
                  "forme-emplacements : couplet-refrain avec pont");
    }
    else
        verifier (false, "forme-couplet-refrain-pont absente");

    // Classement : l'ordre du fichier sans etiquette ; jazz : boucle, puis AABA et theme-solos, puis le reste.
    const auto ids = [] (const std::vector<const Forme*>& v) {
        std::vector<std::string> r;
        for (auto* f : v)
            r.push_back (f->id);
        return r;
    };
    std::vector<std::string> fichier;
    for (const auto& f : base.formes)
        fichier.push_back (f.id);
    verifier (ids (formesClassees (base)) == fichier, "forme-classement : l'ordre du fichier");
    verifier (ids (formesClassees (base, { { "style-jazz", 0.0 } })) == fichier, "forme-filtre-style : poids nuls = ordre du fichier");
    const auto jazz = ids (formesClassees (base, { { "style-jazz", 1.0 } }));
    verifier (jazz.size() == fichier.size() && jazz[0] == "forme-boucle" && jazz[1] == "forme-aaba" && jazz[2] == "forme-theme-solos"
                  && jazz[3] == "forme-couplet-refrain",
              "forme-filtre-style : jazz met AABA et theme-solos en tete, apres la boucle");
    const auto electro = ids (formesClassees (base, { { "style-electro", 1.0 }, { "style-classique", 0.5 } }));
    verifier (electro.size() == fichier.size() && electro[0] == "forme-boucle" && electro[1] == "forme-electro"
                  && electro[2] == "forme-rondo" && electro[3] == "forme-couplet-refrain",
              "forme-filtre-style : electro et classique melanges");
    verifier (nomPartie ("pre-refrain") == "Pre-refrain" && nomPartie ("inconnue") == "inconnue", "nomPartie");
}

// La lecture refuse les formes fautives, en nommant le champ.
std::string lireFichier (const std::filesystem::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::ostringstream t;
    t << f.rdbuf();
    return t.str();
}

void refus (const std::filesystem::path& savoir)
{
    std::vector<std::pair<std::string, std::string>> contenus;
    for (const auto& e : std::filesystem::recursive_directory_iterator (savoir))
        if (e.is_regular_file() && e.path().extension() == ".json")
            contenus.emplace_back (std::filesystem::relative (e.path(), savoir).generic_string(), lireFichier (e.path()));
    const auto essai = [&] (const std::string& formes, const std::string& attendu) {
        std::vector<FichierBase> fichiers;
        for (const auto& [nom, contenu] : contenus)
            fichiers.push_back ({ nom, nom == "formes/formes.json" ? std::string_view (formes) : std::string_view (contenu) });
        const auto b = chargerBase (fichiers);
        bool trouve = false;
        for (const auto& e : b.erreurs)
            trouve = trouve || e.find (attendu) != std::string::npos;
        verifier (! b.valide() && trouve, "forme refusee : attendu \"" + attendu + "\"");
    };
    const std::string notice = "\"titre\": \"t\", \"niveau\": \"C\", \"source\": { \"ref\": \"r\", \"licence\": \"l\" }, \"test\": \"formes\"";
    const auto un = [&] (const std::string& reste) {
        return "{ \"format\": 1, \"formes\": [ { \"id\": \"forme-boucle\", " + notice
               + ", \"numero\": 0, \"nom\": \"Boucle\", \"parties\": [\"boucle\"] }, { \"id\": \"forme-x\", " + notice + ", " + reste + " } ] }";
    };
    essai (un ("\"numero\": 1, \"nom\": \"X\", \"parties\": [\"couplet\", \"chanson\"]"), "partie inconnue");
    essai (un ("\"numero\": 0, \"nom\": \"X\", \"parties\": [\"couplet\"]"), "deja pris");
    essai (un ("\"numero\": 1, \"nom\": \"X\", \"parties\": [\"intro\", \"couplet\", \"pre-refrain\", \"refrain\", \"post-refrain\", \"pont\", \"outro\", \"solo\", \"coda\"]"),
           "8 au plus");
    essai (un ("\"numero\": 1, \"nom\": \"X\", \"parties\": [\"boucle\", \"couplet\"]"), "a elle seule");
    essai (un ("\"numero\": 1, \"nom\": \"X\", \"parties\": [\"boucle\"]"), "et elle seule");
    essai (un ("\"numero\": -1, \"nom\": \"X\", \"parties\": [\"couplet\"]"), "attendu de 0 a 999");
    essai (un ("\"numero\": 1, \"nom\": \"X\", \"parties\": [\"couplet\"], \"styles\": [\"style-polka\"]"), "pas un profil de style pesable");
    essai (un ("\"numero\": 1, \"nom\": \"X\", \"parties\": [\"couplet\"], \"tempo\": 3"), "champ inconnu");
}
}

void essaisNavigateur (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    if (! base.valide())
        return; // essaisSavoir le signale deja
    navigateurs (base);
    etiquettesDeFiltre (base);
    etatAncien (base);
    formes (base);
    refus (savoir);
}
