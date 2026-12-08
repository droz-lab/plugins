// Ligne de commande de Compost (paliers/PALIER-1.md, etapes 6 et 7).
// Usage : compost <recette.json> [--sortie <dossier>] [--savoir <dossier>]
// Ecrit <nom>.mid, <nom>.musicxml et <nom>.rapport.txt, ou <nom> est le nom de la recette sans extension.
// Recette illisible ou composition impossible : message qui nomme le champ, aucun fichier ecrit, code 1.
//
//        compost regle <identifiant> [--savoir <dossier>]
// Notice d'une regle de la base (ou d'un systeme, d'une famille de modes, d'une table, d'un profil) :
// identifiant, titre, niveau, famille, source, signature, profils, test, fichier. Inconnue : les identifiants
// voisins, code 1.
//        compost regles [<debut>] [--savoir <dossier>]
// Les identifiants de la base, un par ligne, dans l'ordre du manifeste ; avec <debut>, ceux qui commencent ainsi.
//        compost catalogue <recette.json> [--k <nombre>] [--section <rang>] [--filtre <profil>] [--famille <famille>] [--savoir <dossier>]
// Le catalogue d'une section de la recette (regle catalogue-k-meilleures) : les K progressions les plus probables
// (500 par defaut), du rang 1 au rang K, avec leur part du style et leur contenu d'information, le nombre de
// progressions permises et la masse couverte ; puis un tirage dans la queue avec la graine de la recette (regle
// catalogue-queue). La section 0 par defaut. N'ecrit aucun fichier. Chaque ligne finit par les deux styles ou la
// progression est la plus courante, avec leur score (regle style-score). --filtre <profil> : seulement les lignes dont
// le score dans ce style atteint 1 (regle style-filtre), le rang reste celui de la liste entiere. Puis, entre crochets,
// les familles de fonctions de la progression (regles famille-...). --famille <famille> (identifiant, avec ou sans
// "famille-") : seulement les lignes qui la portent (regle famille-filtre) ; les deux filtres s'ajoutent.
//        compost navigateur <recette.json> [--k <nombre>] [--section <rang>] [--rang <0 a 1>] [--id "<identifiant>"]
//                  [--etiquettes <profil,profil...|tous>] [--savoir <dossier>]
// Le navigateur de progressions unifie (regles navigateur-...) : la liste du catalogue, une ligne par progression avec
// son identifiant stable, son segment dans la masse du style, ses etiquettes de style et ses familles. --rang : la
// progression a cette position et un tirage pres d'elle (bouton 🎲, graine de la recette). --id : son rang et sa position.
// --etiquettes : les styles de la recette remplaces par ces etiquettes allumees, a parts egales ("tous" : aucune
// allumee, tous les styles ; regle navigateur-poids).
//        compost formes [<profil>...] [--savoir <dossier>]
// Les formes du morceau, de la plus courante a la plus rare (regle forme-classement), ou d'abord celles des styles
// nommes (forme-filtre-style) : numero, nom, parties, emplacements, niveau et source.
//        compost <recette.json> --grille "<grille>" [--section <rang>] [--sortie <dossier>] [--savoir <dossier>]
// Etape BB (regle grille-texte) : la section (0 par defaut) prend cette grille texte comme cycle ("i VI | III VII",
// savoir/FORMAT.md "La grille texte"), ses mesures deviennent celles de la grille ; puis comme sans --grille.
//        compost grille <recette.json> [--moderne] [--savoir <dossier>]
// La grille de chaque section, telle que la piece la joue (accords tires compris) : "A : i | VI | III | VII". Relue
// par --grille ou le champ "grille" d'une section, elle redonne les memes accords. --moderne : chiffrage moderne.
//        compost <recette.json> --retouche <clip.mid> [--role <role>] [--sortie <dossier>] [--savoir <dossier>]
// Etape BE (regles retouche-*) : un clip retouche dans Live est relu ; ses notes vont a leur role (nom de piste, canal
// de la table des sorties, sinon --role, "melodie" par defaut) : un role ligne joue les notes du clip, les accords sont
// reconnus case par case et leurs notes imposees ; la piece se recompose autour. Ce qui a ete fait s'ecrit sur la sortie.
//        compost <recette.json> --accordage <id> [--sortie <dossier>] [--savoir <dossier>]
// Etape BH (regle accordage-micro) : comme "export.accordage" de la recette ("tempere", "19-tet", "31-tet", "juste") ;
// le fichier MIDI accorde chaque touche par des messages MTS en tete.
// Le serveur MCP (outils/mcp/) appelle ces commandes.
#include "compost/accordage.h"
#include "compost/critique.h"
#include "compost/familles.h"
#include "compost/formes.h"
#include "compost/grille.h"
#include "compost/retouche.h"
#include "compost/navigateur.h"
#include "compost/recette.h"
#include "compost/version.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

#ifndef COMPOST_SAVOIR_DEFAUT
#define COMPOST_SAVOIR_DEFAUT "savoir"
#endif

namespace
{
bool ecrire (const std::filesystem::path& chemin, const std::string& contenu)
{
    std::ofstream f (chemin, std::ios::binary);
    f.write (contenu.data(), static_cast<std::streamsize> (contenu.size()));
    return static_cast<bool> (f);
}

const char* nomNiveau (compost::Niveau n)
{
    switch (n)
    {
        case compost::Niveau::prouve: return "prouve (mesure ou mathematique)";
        case compost::Niveau::convention: return "convention d'une tradition nommee";
        case compost::Niveau::imaginaire: return "imaginaire personnel (signe, remplacable)";
    }
    return "?";
}

const char* nomFamille (compost::Famille f)
{
    switch (f)
    {
        case compost::Famille::perceptive: return "perceptive (active par defaut, debrayable)";
        case compost::Famille::stylistique: return "stylistique (active dans ses profils seulement)";
        case compost::Famille::aucune: break;
    }
    return "";
}

int notice (const compost::Base& base, const std::string& id)
{
    if (const auto* r = base.trouver (id))
    {
        std::cout << "identifiant : " << r->id << "\n"
                  << "titre : " << r->titre << "\n"
                  << "niveau : " << compost::lettre (r->niveau) << ", " << nomNiveau (r->niveau) << "\n";
        if (r->famille != compost::Famille::aucune)
            std::cout << "famille : " << nomFamille (r->famille) << "\n";
        std::cout << "source : " << r->source.ref << "\n";
        if (! r->source.url.empty())
            std::cout << "adresse : " << r->source.url << "\n";
        std::cout << "licence : " << r->source.licence << "\n";
        if (! r->signe.empty())
            std::cout << "signe : " << r->signe << "\n";
        if (! r->profils.empty())
        {
            std::cout << "profils :";
            for (const auto& p : r->profils)
                std::cout << " " << p;
            std::cout << "\n";
        }
        std::cout << "test : " << r->test << "\n"
                  << "fichier : savoir/" << r->fichier << "\n";
        return 0;
    }
    // Voisins : meme debut (jusqu'au premier tiret), ou identifiant qui contient le texte demande.
    const auto tiret = id.find ('-');
    const auto debut = id.substr (0, tiret == std::string::npos ? id.size() : tiret + 1);
    std::vector<std::string> voisins;
    for (const auto& r : base.regles)
        if ((! id.empty() && r.id.find (id) != std::string::npos) || (! debut.empty() && r.id.rfind (debut, 0) == 0))
            voisins.push_back (r.id);
    std::cerr << "regle inconnue : \"" << id << "\"\n";
    if (! voisins.empty())
    {
        std::cerr << "identifiants voisins :";
        for (const auto& v : voisins)
            std::cerr << " " << v;
        std::cerr << "\n";
    }
    else
        std::cerr << "liste complete : compost regles (serveur MCP : expliquer_regle sans identifiant)\n";
    return 1;
}

std::string nombre (const char* format, double x)
{
    char tampon[64];
    std::snprintf (tampon, sizeof tampon, format, x);
    return tampon;
}

std::string suite (const std::vector<std::string>& cases)
{
    std::string t;
    for (const auto& c : cases)
        t += (t.empty() ? "" : " ") + c;
    return t;
}

int afficherCatalogue (const compost::Base& base, const compost::Recette& rec, size_t section, int k, const std::string& filtre,
                       const std::string& filtreFamille)
{
    const auto d = compost::demandeDe (rec, section);
    const auto cat = compost::catalogue (base, d, k);
    const std::string ou = "section \"" + rec.sections[section].nom + "\" (sections[" + std::to_string (section) + "])";
    if (! cat)
    {
        std::cerr << ou << " : " << cat.erreur << "\n";
        return 1;
    }
    int famille = -1;
    if (! filtreFamille.empty())
    {
        famille = compost::familleDe (filtreFamille);
        if (famille < 0)
            famille = compost::familleDe ("famille-" + filtreFamille);
        if (famille < 0)
        {
            std::cerr << "--famille " << filtreFamille << " : pas une famille de fonctions ; familles :";
            for (const auto& f : compost::familles())
                std::cerr << " " << f.id;
            std::cerr << "\n";
            return 1;
        }
    }
    std::cout << "Compost, moteur " << compost::versionMoteur << ", format de base " << compost::formatBase << "\n"
              << "Catalogue : " << ou << " ; " << rec.tonique << " " << rec.mode << ", style " << rec.style << ", "
              << d.cases.size() << " cases, " << (d.sons == 3 ? "triades" : "triades et quatre sons") << ", "
              << (d.boucle ? "en boucle" : "jouee une fois") << "\n"
              << "progressions permises : "
              << (cat.permises < 9.0e15 ? nombre ("%.0f", cat.permises) : "environ " + nombre ("%.3e", cat.permises)) << " ; listees : " << cat.progressions.size()
              << (cat.complet() ? " (toutes)" : "") << " ; masse couverte : " << nombre ("%.2f", 100.0 * cat.masse) << " %\n"
              << "rang       part    bits  progression  (styles ou elle est la plus courante, score)  [familles de fonctions]\n";
    std::vector<std::vector<compost::Accord>> accords;
    for (const auto& e : cat.progressions)
        accords.push_back (e.accords);
    const auto sc = compost::scoresStyle (base, d, accords);
    if (! sc)
    {
        std::cerr << ou << " : " << sc.erreur << "\n";
        return 1;
    }
    int style = -1;
    if (! filtre.empty())
    {
        for (size_t s = 0; s < sc.profils.size(); ++s)
            if (sc.profils[s] == filtre)
                style = static_cast<int> (s);
        if (style < 0)
        {
            std::cerr << "--filtre " << filtre << " : pas un style de la base (profils qui ont un champ \"style\")\n";
            return 1;
        }
        std::cout << "filtre : " << sc.noms[static_cast<size_t> (style)] << ", score d'au moins "
                  << nombre ("%.2f", compost::seuilFiltreStyle) << "\n";
    }
    // Familles de fonctions (regles famille-...) : lues dans le mode de la demande.
    const auto* mode = base.mode (d.mode);
    const auto* sys = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    std::vector<std::uint32_t> familles;
    for (const auto& e : cat.progressions)
        familles.push_back (sys != nullptr ? compost::famillesDe (*sys, mode->degres, e.accords, d.boucle) : 0u);
    if (famille >= 0)
        std::cout << "filtre : famille " << compost::familles()[static_cast<size_t> (famille)].nom << "\n";
    const auto parFamille = compost::filtrerFamille (familles, famille);
    for (int i : compost::filtrerStyle (sc, style))
    {
        if (! std::binary_search (parFamille.begin(), parFamille.end(), i))
            continue;
        const auto& e = cat.progressions[static_cast<size_t> (i)];
        std::string styles;
        std::vector<size_t> ordre (sc.noms.size());
        for (size_t s = 0; s < ordre.size(); ++s)
            ordre[s] = s;
        const auto& v = sc.scores[static_cast<size_t> (i)];
        std::stable_sort (ordre.begin(), ordre.end(), [&] (size_t a, size_t b) { return v[a] > v[b]; });
        for (size_t s = 0; s < std::min<size_t> (2, ordre.size()); ++s)
            styles += (s == 0 ? "" : ", ") + sc.noms[ordre[s]] + " " + nombre ("%.2f", v[ordre[s]]);
        std::cout << nombre ("%4.0f", static_cast<double> (i + 1)) << "  " << nombre ("%8.4f", 100.0 * e.part) << " %  "
                  << nombre ("%6.2f", e.information) << "  " << suite (e.cases) << "  (" << styles << ")"
                  << (familles[static_cast<size_t> (i)] != 0 ? "  [" + compost::nomsFamilles (familles[static_cast<size_t> (i)]) + "]" : std::string())
                  << "\n";
    }
    const auto q = compost::tirerQueue (base, d, cat);
    std::cout << "queue (graine " << rec.graine << ", " << compost::essaisQueue << " essais au plus) : ";
    if (! q)
        std::cout << q.erreur << "\n";
    else if (cat.complet())
        std::cout << "vide, la liste est complete\n";
    else if (! q.queue)
        std::cout << "rien hors de la liste en " << q.essais << " essais, la derniere de la liste : " << suite (q.progression.cases) << "\n";
    else
        std::cout << suite (q.progression.cases) << "  " << nombre ("%.6f", 100.0 * q.progression.part) << " %  "
                  << nombre ("%.2f", q.progression.information) << " bits, " << q.essais << " essai(s)\n";
    for (const auto& r : cat.remarques)
        std::cout << "remarque : " << r << "\n";
    return 0;
}

int afficherNavigateur (const compost::Base& base, const compost::Recette& rec, size_t section, int k, double rang,
                        const std::string& idDonne, const std::string* etiquettes)
{
    auto d = compost::demandeDe (rec, section);
    if (etiquettes != nullptr)
    {
        // Les etiquettes de filtre allumees (regle navigateur-poids) : "tous" ou une liste de profils separes par des virgules.
        std::vector<std::pair<std::string, double>> poids;
        std::stringstream liste (*etiquettes == "tous" ? std::string() : *etiquettes);
        std::string p;
        while (std::getline (liste, p, ','))
        {
            const auto* pr = base.profil (p);
            if (pr == nullptr || pr->style.empty())
            {
                std::cerr << "--etiquettes : \"" << p << "\" n'est pas un profil de style pesable ; styles :";
                for (const auto& x : base.profils)
                    if (! x.style.empty())
                        std::cerr << " " << x.id;
                std::cerr << "\n";
                return 1;
            }
            if (std::none_of (poids.begin(), poids.end(), [&] (const auto& x) { return x.first == p; }))
                poids.emplace_back (p, 1.0); // une etiquette allumee deux fois ne pese pas double
        }
        d.styles = compost::stylesDesEtiquettes (base, poids);
    }
    const auto n = compost::navigateur (base, d, k);
    const std::string ou = "section \"" + rec.sections[section].nom + "\" (sections[" + std::to_string (section) + "])";
    if (! n)
    {
        std::cerr << ou << " : " << n.erreur << "\n";
        return 1;
    }
    std::cout << "Compost, moteur " << compost::versionMoteur << ", format de base " << compost::formatBase << "\n"
              << "Navigateur : " << ou << " ; " << rec.tonique << " " << rec.mode << ", " << d.cases.size() << " cases, "
              << (d.sons == 3 ? "triades" : "triades et quatre sons") << "\nstyles :";
    for (const auto& [p, w] : d.styles)
        std::cout << " " << p << " " << nombre ("%.2f", w);
    if (d.styles.empty())
        std::cout << " " << d.profil;
    std::cout << "\nprogressions permises : "
              << (n.permises < 9.0e15 ? nombre ("%.0f", n.permises) : "environ " + nombre ("%.3e", n.permises)) << " ; listees : "
              << n.lignes.size() << (n.complet ? " (toutes)" : "") << " ; masse couverte : " << nombre ("%.2f", 100.0 * n.masse) << " %\n"
              << "rang       part   segment (%)       progression  identifiant  (etiquettes)  [familles]\n";
    for (size_t i = 0; i < n.lignes.size(); ++i)
    {
        const auto& l = n.lignes[i];
        std::string et;
        for (const auto& e : l.etiquettes)
            et += (et.empty() ? "" : ", ") + e.nom + " " + nombre ("%.2f", e.score);
        std::cout << nombre ("%4.0f", static_cast<double> (i + 1)) << "  " << nombre ("%8.4f", 100.0 * l.entree.part) << " %  "
                  << nombre ("%7.3f", 100.0 * l.debut) << "-" << nombre ("%7.3f", 100.0 * l.fin) << "  " << suite (l.entree.cases)
                  << "  " << l.identifiant << "  (" << et << ")"
                  << (l.familles != 0 ? "  [" + compost::nomsFamilles (l.familles) + "]" : std::string()) << "\n";
    }
    if (! idDonne.empty())
    {
        const auto* m = base.mode (d.mode);
        const auto& sys = *base.systeme (m->systeme);
        const auto r = compost::retrouver (n, sys, idDonne);
        const auto lu = compost::lireIdentifiant (sys, idDonne);
        const auto propre = lu ? compost::identifiantProgression (sys, *lu.valeur) : std::string(); // alias reecrits
        const auto& id = propre.empty() ? idDonne : propre;
        if (r.indice < 0)
            std::cout << "identifiant " << id << " : pas dans la liste\n";
        else
            std::cout << "identifiant " << id << " : rang " << r.indice + 1 << ", position " << nombre ("%.6f", r.position)
                      << (r.atteignable ? "" : " (segment trop court pour etre vise)") << "\n";
    }
    if (rang >= 0.0)
    {
        const auto ici = compost::choisirAuRang (base, d, n.catalogue(), rang, false);
        const auto t = compost::tirerPres (base, d, n, rang);
        if (! ici || ! t.choix)
        {
            std::cerr << ou << " : " << (ici ? t.choix.erreur : ici.erreur) << "\n";
            return 1;
        }
        const auto rangDe = [] (int i) { return i < 0 ? std::string ("queue") : "rang " + std::to_string (i + 1); };
        std::cout << "position " << nombre ("%.4f", rang) << " : " << suite (ici.progression.cases) << " (" << rangDe (ici.indice) << ")\n"
                  << "de (graine " << rec.graine << ", position tiree " << nombre ("%.4f", t.choix.position) << ") : "
                  << suite (t.choix.progression.cases) << " (" << rangDe (t.choix.indice) << ")  " << t.identifiant << "\n";
    }
    for (const auto& r : n.remarques)
        std::cout << "remarque : " << r << "\n";
    return 0;
}

int afficherFormes (const compost::Base& base, const std::vector<std::string>& profils)
{
    std::vector<std::pair<std::string, double>> poids;
    for (const auto& p : profils)
    {
        const auto* pr = base.profil (p);
        if (pr == nullptr || pr->style.empty())
        {
            std::cerr << p << " : pas un profil de style pesable ; styles :";
            for (const auto& x : base.profils)
                if (! x.style.empty())
                    std::cerr << " " << x.id;
            std::cerr << "\n";
            return 1;
        }
        poids.emplace_back (p, 1.0);
    }
    std::cout << "Compost, moteur " << compost::versionMoteur << ", format de base " << compost::formatBase << "\n"
              << "Formes du morceau, de la plus courante a la plus rare" << (poids.empty() ? "" : ", d'abord celles des styles nommes") << "\n";
    for (const auto* f : compost::formesClassees (base, poids))
    {
        const auto plan = compost::planForme (*f);
        std::string parties, emplacements, styles;
        for (const auto& p : f->parties)
            parties += (parties.empty() ? "" : ", ") + compost::nomPartie (p);
        for (const auto& e : plan.emplacements)
            emplacements += (emplacements.empty() ? "" : ", ") + e;
        for (const auto& st : f->styles)
        {
            const auto* pr = base.profil (st);
            styles += (styles.empty() ? "" : ", ") + (pr != nullptr ? pr->style : st);
        }
        const auto* r = base.trouver (f->id);
        std::cout << "\n" << f->numero << ". " << f->nom << " (" << f->id << ", niveau " << (r != nullptr ? compost::lettre (r->niveau) : "?") << ")\n"
                  << "   parties : " << parties << "\n   emplacements : " << emplacements << "\n   styles : "
                  << (styles.empty() ? "tous" : styles) << "\n";
        if (r != nullptr)
            std::cout << "   " << r->titre << "\n   source : " << r->source.ref << (r->source.url.empty() ? "" : " <" + r->source.url + ">") << "\n";
    }
    return 0;
}

// Etape AJ (regles critique-piece, critique-reparation, mcp-critiquer) : la critique d'une piece entiere et ses
// reparations, en JSON sur la sortie standard (l'outil MCP critiquer_composition la lit). Cases et voix a partir de 1.
std::string chaineJson (const std::string& texte)
{
    std::string s = "\"";
    for (const unsigned char ch : texte)
    {
        if (ch == '"' || ch == '\\')
            s += static_cast<char> ('\\'), s += static_cast<char> (ch);
        else if (ch == '\n')
            s += "\\n";
        else if (ch < 0x20)
        {
            char tampon[8];
            std::snprintf (tampon, sizeof (tampon), "\\u%04x", static_cast<unsigned> (ch));
            s += tampon;
        }
        else
            s += static_cast<char> (ch);
    }
    return s + "\"";
}

int afficherCritique (const compost::Base& base, const compost::Composition& c)
{
    const auto remarques = compost::critiquerPiece (base, c);
    const auto bilan = compost::bilanDe (remarques);
    int conseillee = -1;
    const auto reparations = compost::reparer (base, c, conseillee);
    const auto bilanJson = [] (const compost::Bilan& b) {
        return "{ \"erreurs\": " + std::to_string (b.erreurs) + ", \"avertissements\": " + std::to_string (b.avertissements) + " }";
    };
    std::string o = "{\n  \"moteur\": " + chaineJson (compost::versionMoteur) + ",\n  \"accords\": [";
    for (size_t i = 0; i < c.chiffrages.size(); ++i)
        o += (i > 0 ? ", " : "") + chaineJson (c.chiffrages[i]);
    o += "],\n  \"bilan\": " + bilanJson (bilan) + ",\n  \"remarques\": [";
    for (size_t i = 0; i < remarques.size(); ++i)
    {
        const auto& r = remarques[i];
        const auto n = compost::noticeDe (base, r.regle);
        o += std::string (i > 0 ? "," : "") + "\n    { \"role\": " + chaineJson (r.role) + ", \"case\": " + std::to_string (r.case_ + 1)
             + ", \"accord\": " + chaineJson (r.case_ >= 0 && r.case_ < static_cast<int> (c.chiffrages.size()) ? c.chiffrages[static_cast<size_t> (r.case_)] : "")
             + ", \"date\": " + (r.date >= 0.0 ? nombre ("%.3f", r.date) : std::string ("null"))
             + ", \"voix\": " + (r.voix >= 0 ? std::to_string (r.voix + 1) : std::string ("null"))
             + ", \"gravite\": " + chaineJson (r.gravite == compost::Gravite::erreur ? "erreur" : "avertissement")
             + ", \"regle\": " + chaineJson (r.regle) + ", \"texte\": " + chaineJson (r.texte)
             + ", \"niveau\": " + chaineJson (n.niveau) + ", \"lettre\": " + chaineJson (n.lettre)
             + ", \"titre\": " + chaineJson (n.titre) + ", \"source\": " + chaineJson (n.source) + " }";
    }
    o += remarques.empty() ? "],\n" : "\n  ],\n";
    o += "  \"reparations\": [";
    for (size_t i = 0; i < reparations.size(); ++i)
    {
        const auto& r = reparations[i];
        o += std::string (i > 0 ? "," : "") + "\n    { \"id\": " + chaineJson (r.id) + ", \"texte\": " + chaineJson (r.texte)
             + ", \"conseillee\": " + (static_cast<int> (i) == conseillee ? "true" : "false")
             + ", \"avant\": " + bilanJson (r.avant) + ", \"apres\": " + bilanJson (r.apres) + ", \"changements\": {";
        for (size_t k = 0; k < r.changements.size(); ++k)
            o += std::string (k > 0 ? ", " : " ") + chaineJson (r.changements[k].first) + ": " + r.changements[k].second
                 + (k + 1 == r.changements.size() ? " " : "");
        o += "} }";
    }
    o += "\n  ]\n}\n";
    std::cout << o;
    return 0;
}

// Un entier positif ecrit en chiffres seulement ; -1 sinon.
int entier (const std::string& texte)
{
    if (texte.empty() || texte.size() > 6 || texte.find_first_not_of ("0123456789") != std::string::npos)
        return -1;
    return std::stoi (texte);
}
}

int main (int argc, char** argv)
{
    std::filesystem::path recette, sortie = ".", savoir = COMPOST_SAVOIR_DEFAUT;
    // La commande est le premier argument qui n'est ni une option ni sa valeur : `compost --savoir X regle id` marche.
    std::string commande;           // "", "regle", "regles" ou "catalogue"
    int k = compost::catalogueDefaut, section = 0;
    std::string filtre, filtreFamille, identifiant;
    double rang = -1.0;
    std::string etiquettes;
    bool etiquettesDonnees = false;
    bool optionsCatalogue = false, sortieDonnee = false, optionsNavigateur = false; // --k et --section : catalogue seulement ; --sortie : jamais avec lui
    std::vector<std::string> mots;  // arguments de la commande
    std::string grille;             // etape BB : --grille
    bool grilleDonnee = false, moderne = false, sectionDonnee = false;
    std::filesystem::path clipRetouche; // etape BE : --retouche
    std::string roleRetouche = "melodie";
    bool roleDonne = false;
    std::string accordage;          // etape BH : --accordage
    bool accordageDonne = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        const bool valeur = i + 1 < argc && argv[i + 1][0] != '-' && argv[i + 1][0] != 0;
        if (a == "--savoir" && valeur)
            savoir = argv[++i];
        else if (a == "--sortie" && valeur && commande.empty())
        {
            sortie = argv[++i];
            sortieDonnee = true;
        }
        else if ((a == "--k" || a == "--section") && valeur)
        {
            const int v = entier (argv[++i]);
            if (v < 0)
            {
                std::cerr << a << " : un nombre entier positif\n";
                return 2;
            }
            (a == "--k" ? k : section) = v;
            if (a == "--section")
                sectionDonnee = true;
            if (a == "--k")
                optionsCatalogue = true;
        }
        else if (a == "--retouche" && valeur)
            clipRetouche = argv[++i];
        else if (a == "--role" && valeur)
        {
            roleRetouche = argv[++i];
            roleDonne = true;
        }
        else if (a == "--grille" && i + 1 < argc)
        {
            grille = argv[++i];
            grilleDonnee = true;
        }
        else if (a == "--moderne")
            moderne = true;
        else if (a == "--accordage" && valeur)
        {
            accordage = argv[++i];
            accordageDonne = true;
        }
        else if (a == "--filtre" && valeur)
        {
            filtre = argv[++i];
            optionsCatalogue = true;
        }
        else if (a == "--rang" && valeur)
        {
            char* fin = nullptr;
            rang = std::strtod (argv[++i], &fin);
            if (fin == nullptr || *fin != 0 || ! (rang >= 0.0 && rang <= 1.0))
            {
                std::cerr << "--rang : un nombre de 0 a 1 (point decimal)\n";
                return 2;
            }
            optionsNavigateur = true;
        }
        else if (a == "--etiquettes" && valeur)
        {
            etiquettes = argv[++i];
            etiquettesDonnees = true;
            optionsNavigateur = true;
        }
        else if (a == "--id" && i + 1 < argc && argv[i + 1][0] != 0 && std::string (argv[i + 1]).rfind ("--", 0) != 0)
        {
            identifiant = argv[++i];
            optionsNavigateur = true;
        }
        else if (a == "--famille" && valeur)
        {
            filtreFamille = argv[++i];
            optionsCatalogue = true;
        }
        else if (a == "--version" && commande.empty())
        {
            std::cout << "compost, moteur " << compost::versionMoteur << ", format de base " << compost::formatBase << "\n";
            return 0;
        }
        else if (a.empty())
        {
            std::cerr << (commande == "regle" ? "identifiant vide" : "argument vide") << "\n";
            return 2;
        }
        else if (commande.empty() && recette.empty() && (a == "regle" || a == "regles" || a == "catalogue" || a == "navigateur" || a == "formes" || a == "critique" || a == "grille"))
            commande = a;
        else if (! commande.empty() && (mots.empty() || commande == "formes") && a[0] != '-')
            mots.push_back (a);
        else if (commande.empty() && recette.empty() && a[0] != '-')
            recette = a;
        else
        {
            std::cerr << "argument inconnu : " << a << "\n";
            return 2;
        }
    }
    if (commande == "regle" && mots.empty())
    {
        std::cerr << "usage : compost regle <identifiant> [--savoir <dossier>]\n";
        return 2;
    }
    const bool listeur = commande == "catalogue" || commande == "navigateur";
    if (sectionDonnee && ! listeur && ! grilleDonnee)
        optionsCatalogue = true;
    if ((! clipRetouche.empty() || roleDonne) && (! commande.empty() || clipRetouche.empty() || ! compost::roleRetouchable (roleRetouche)))
    {
        std::cerr << "--retouche <clip.mid> [--role basse|accords|arpege|melodie|nappe|contrechant|batterie] : seulement avec compost <recette.json>\n";
        return 2;
    }
    if (accordageDonne && ! commande.empty())
    {
        std::cerr << "--accordage : seulement avec compost <recette.json>\n";
        return 2;
    }
    if ((grilleDonnee && ! commande.empty()) || (moderne && commande != "grille"))
    {
        std::cerr << (grilleDonnee && ! commande.empty() ? "--grille : seulement avec compost <recette.json>"
                                                         : "--moderne : seulement avec compost grille") << "\n";
        return 2;
    }
    if ((optionsCatalogue && ! listeur) || (sortieDonnee && listeur) || (optionsNavigateur && commande != "navigateur")
        || (commande == "navigateur" && (! filtre.empty() || ! filtreFamille.empty())))
    {
        std::cerr << (sortieDonnee && listeur ? "--sortie : compost " + commande + " n'ecrit aucun fichier"
                      : optionsNavigateur && commande != "navigateur" ? std::string ("--rang, --id et --etiquettes ne servent qu'a compost navigateur")
                      : commande == "navigateur" ? std::string ("--filtre et --famille ne servent qu'a compost catalogue")
                                                 : std::string ("--k, --section, --filtre et --famille ne servent qu'a compost catalogue (et --k, --section a compost navigateur)"))
                  << "\n";
        return 2;
    }
    if (commande == "navigateur" && mots.empty())
    {
        std::cerr << "usage : compost navigateur <recette.json> [--k <nombre>] [--section <rang>] [--rang <0 a 1>] [--id \"<identifiant>\"] [--etiquettes <profils|tous>] [--savoir <dossier>]\n";
        return 2;
    }
    if (commande == "navigateur")
        recette = mots[0];
    if (commande == "catalogue" && mots.empty())
    {
        std::cerr << "usage : compost catalogue <recette.json> [--k <nombre>] [--section <rang>] [--filtre <profil>] [--famille <famille>] [--savoir <dossier>]\n";
        return 2;
    }
    if (commande == "catalogue")
        recette = mots[0];
    if (commande == "critique" && mots.empty())
    {
        std::cerr << "usage : compost critique <recette.json> [--savoir <dossier>]\n";
        return 2;
    }
    if (commande == "critique")
        recette = mots[0];
    if (commande == "grille" && mots.empty())
    {
        std::cerr << "usage : compost grille <recette.json> [--moderne] [--savoir <dossier>]\n";
        return 2;
    }
    if (commande == "grille")
        recette = mots[0];
    if (commande.empty() && recette.empty())
    {
        std::cerr << "usage : compost <recette.json> [--sortie <dossier>] [--savoir <dossier>]\n"
                     "        compost regle <identifiant> [--savoir <dossier>]\n"
                     "        compost regles [<debut>] [--savoir <dossier>]\n"
                     "        compost catalogue <recette.json> [--k <nombre>] [--section <rang>] [--filtre <profil>] [--famille <famille>] [--savoir <dossier>]\n"
                     "        compost navigateur <recette.json> [--k <nombre>] [--section <rang>] [--rang <0 a 1>] [--id \"<identifiant>\"] [--etiquettes <profils|tous>] [--savoir <dossier>]\n"
                     "        compost formes [<profil>...] [--savoir <dossier>]\n"
                     "        compost critique <recette.json> [--savoir <dossier>]\n"
                     "        compost <recette.json> --grille \"<grille>\" [--section <rang>] [--sortie <dossier>] [--savoir <dossier>]\n"
                     "        compost grille <recette.json> [--moderne] [--savoir <dossier>]\n"
                     "        compost <recette.json> --retouche <clip.mid> [--role <role>] [--sortie <dossier>] [--savoir <dossier>]\n";
        return 2;
    }

    const auto base = compost::chargerBase (savoir);
    if (! base.valide())
    {
        std::cerr << "base de connaissances illisible (" << savoir.string() << ") :\n";
        for (const auto& e : base.erreurs)
            std::cerr << "  " << e << "\n";
        return 1;
    }
    if (commande == "regle")
        return notice (base, mots[0]);
    if (commande == "regles")
    {
        for (const auto& r : base.regles)
            if (mots.empty() || r.id.rfind (mots[0], 0) == 0)
                std::cout << r.id << "\n";
        return 0;
    }
    if (commande == "formes")
        return afficherFormes (base, mots);
    std::ifstream f (recette, std::ios::binary);
    if (! f)
    {
        std::cerr << recette.string() << " : fichier introuvable ou illisible\n";
        return 1;
    }
    std::ostringstream tampon;
    tampon << f.rdbuf();
    auto lu = compost::lireRecette (base, tampon.str());
    if (! lu)
    {
        std::cerr << recette.string() << " : " << lu.erreur << "\n";
        return 1;
    }
    if (accordageDonne)
    {
        // Etape BH : meme controle que le champ de la recette.
        const auto* m = base.mode (lu.valeur->mode);
        const auto* sy = m != nullptr ? base.systeme (m->systeme) : nullptr;
        if (accordage == "tempere")
            accordage.clear();
        if (! accordage.empty() && (sy == nullptr || compost::accordageDe (*sy, accordage) == nullptr))
        {
            std::cerr << "--accordage " << accordage << " : attendu tempere";
            if (sy != nullptr)
                for (const auto& x : sy->accordages)
                    std::cerr << ", " << x.id;
            std::cerr << "\n";
            return 2;
        }
        lu.valeur->accordage = accordage;
    }
    if (grilleDonnee)
        if (const auto e = compost::poserGrille (base, *lu.valeur, static_cast<size_t> (section), grille); ! e.empty())
        {
            std::cerr << recette.string() << " : " << e << "\n";
            return 1;
        }
    if (commande == "catalogue" || commande == "navigateur")
    {
        if (static_cast<size_t> (section) >= lu.valeur->sections.size())
        {
            std::cerr << recette.string() << " : --section " << section << " : la recette a " << lu.valeur->sections.size() << " section(s)\n";
            return 1;
        }
        if (commande == "navigateur")
            return afficherNavigateur (base, *lu.valeur, static_cast<size_t> (section), k, rang, identifiant,
                                       etiquettesDonnees ? &etiquettes : nullptr);
        return afficherCatalogue (base, *lu.valeur, static_cast<size_t> (section), k, filtre, filtreFamille);
    }
    auto c = compost::composer (base, *lu.valeur);
    if (! c)
    {
        std::cerr << recette.string() << " : " << c.erreur << "\n";
        return 1;
    }
    if (! clipRetouche.empty()) // etape BE : les roles du clip, les lignes d'abord, les accords ensuite (sur la piece d'avant)
    {
        std::ifstream fc (clipRetouche, std::ios::binary);
        const std::vector<std::uint8_t> octets ((std::istreambuf_iterator<char> (fc)), std::istreambuf_iterator<char>());
        const auto clip = compost::lireClip (octets);
        if (! fc || ! clip)
        {
            std::cerr << clipRetouche.string() << " : " << (clip ? std::string ("fichier introuvable ou illisible") : clip.erreur) << "\n";
            return 1;
        }
        const auto roles = compost::separerRoles (clip, roleRetouche);
        std::vector<compost::NoteClip> basse;
        for (const auto& r : roles)
            if (r.role == "basse")
                basse = r.notes;
        auto r = *lu.valeur;
        // Les lignes d'abord (un clip plus court que la piece y boucle, comme le cycle du plugin) ; les accords ensuite,
        // sur la piece recomposee avec elles (une basse posee par le clip change les voix des accords).
        auto ordre = roles;
        std::stable_partition (ordre.begin(), ordre.end(), [] (const compost::NotesDuRole& x) { return x.role != "accords"; });
        bool lignes = false;
        for (const auto& x : ordre)
        {
            if (x.role == "accords" && lignes)
            {
                c = compost::composer (base, r);
                lignes = false;
                if (! c)
                {
                    std::cerr << clipRetouche.string() << " : la piece retouchee ne se compose pas : " << c.erreur << "\n";
                    return 1;
                }
            }
            const auto fait = x.role == "accords" ? compost::retoucherAccords (base, r, c, x.notes, basse)
                                                  : compost::retoucherLigne (base, r, x.role, x.notes, clip.longueur);
            lignes = lignes || x.role != "accords";
            if (! fait.erreur.empty())
            {
                std::cerr << clipRetouche.string() << " : " << fait.erreur << "\n";
                return 1;
            }
            for (const auto& t : fait.remarques)
                std::cout << x.role << " : " << t << "\n";
        }
        c = compost::composer (base, r);
        if (! c)
        {
            std::cerr << clipRetouche.string() << " : la piece retouchee ne se compose pas : " << c.erreur << "\n";
            return 1;
        }
    }
    if (commande == "critique")
        return afficherCritique (base, c);
    if (commande == "grille")
    {
        const auto g = compost::grillesDe (base, c, moderne);
        for (size_t i = 0; i < g.size(); ++i)
            std::cout << c.recette.sections[i].nom << " : " << g[i] << "\n";
        return 0;
    }
    const auto midi = compost::exporterMidi (base, c);
    const auto xml = compost::exporterMusicXml (base, c);
    if (midi.empty() || xml.empty())
    {
        std::cerr << recette.string() << " : export impossible (systeme de hauteurs sans partition, ou hauteur hors de 0 a 127)\n";
        return 1;
    }
    // Chaque fichier s'ecrit d'abord sous un nom provisoire ; rien n'est renomme tant que les trois ne sont pas ecrits.
    const auto nom = recette.stem().string();
    std::error_code ec;
    std::filesystem::create_directories (sortie, ec);
    const std::vector<std::pair<std::string, std::string>> fichiers {
        { nom + ".mid", std::string (midi.begin(), midi.end()) },
        { nom + ".musicxml", xml },
        { nom + ".rapport.txt", compost::rapport (base, c) }
    };
    bool ok = true;
    for (const auto& [fichier, contenu] : fichiers)
        ok = ok && ecrire (sortie / (fichier + ".provisoire"), contenu);
    for (const auto& [fichier, contenu] : fichiers)
    {
        if (ok)
        {
            std::filesystem::rename (sortie / (fichier + ".provisoire"), sortie / fichier, ec);
            ok = ! ec;
        }
        std::filesystem::remove (sortie / (fichier + ".provisoire"), ec);
    }
    if (! ok)
    {
        std::cerr << sortie.string() << " : ecriture impossible\n";
        return 1;
    }
    std::cout << compost::rapport (base, c);
    return 0;
}
