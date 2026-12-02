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
// Le serveur MCP (outils/mcp/) appelle ces quatre commandes.
#include "compost/familles.h"
#include "compost/recette.h"
#include "compost/version.h"

#include <algorithm>
#include <cstdio>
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
    std::string filtre, filtreFamille;
    bool optionsCatalogue = false, sortieDonnee = false; // --k et --section : catalogue seulement ; --sortie : jamais avec lui
    std::vector<std::string> mots;  // arguments de la commande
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
            optionsCatalogue = true;
        }
        else if (a == "--filtre" && valeur)
        {
            filtre = argv[++i];
            optionsCatalogue = true;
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
        else if (commande.empty() && recette.empty() && (a == "regle" || a == "regles" || a == "catalogue"))
            commande = a;
        else if (! commande.empty() && mots.empty() && a[0] != '-')
            mots.push_back (a);
        else if (commande.empty() && recette.empty() && a[0] != '-')
            recette = a;
        else
        {
            std::cerr << "argument inconnu : " << a << "\n";
            recette.clear();
            commande.clear();
            mots.clear();
            break;
        }
    }
    if (commande == "regle" && mots.empty())
    {
        std::cerr << "usage : compost regle <identifiant> [--savoir <dossier>]\n";
        return 2;
    }
    if ((optionsCatalogue && commande != "catalogue") || (sortieDonnee && commande == "catalogue"))
    {
        std::cerr << (optionsCatalogue && commande != "catalogue" ? "--k, --section, --filtre et --famille ne servent qu'a compost catalogue"
                                                                    : "--sortie : compost catalogue n'ecrit aucun fichier")
                  << "\n";
        return 2;
    }
    if (commande == "catalogue" && mots.empty())
    {
        std::cerr << "usage : compost catalogue <recette.json> [--k <nombre>] [--section <rang>] [--filtre <profil>] [--famille <famille>] [--savoir <dossier>]\n";
        return 2;
    }
    if (commande == "catalogue")
        recette = mots[0];
    if (commande.empty() && recette.empty())
    {
        std::cerr << "usage : compost <recette.json> [--sortie <dossier>] [--savoir <dossier>]\n"
                     "        compost regle <identifiant> [--savoir <dossier>]\n"
                     "        compost regles [<debut>] [--savoir <dossier>]\n"
                     "        compost catalogue <recette.json> [--k <nombre>] [--section <rang>] [--filtre <profil>] [--famille <famille>] [--savoir <dossier>]\n";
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
    std::ifstream f (recette, std::ios::binary);
    if (! f)
    {
        std::cerr << recette.string() << " : fichier introuvable ou illisible\n";
        return 1;
    }
    std::ostringstream tampon;
    tampon << f.rdbuf();
    const auto lu = compost::lireRecette (base, tampon.str());
    if (! lu)
    {
        std::cerr << recette.string() << " : " << lu.erreur << "\n";
        return 1;
    }
    if (commande == "catalogue")
    {
        if (static_cast<size_t> (section) >= lu.valeur->sections.size())
        {
            std::cerr << recette.string() << " : --section " << section << " : la recette a " << lu.valeur->sections.size() << " section(s)\n";
            return 1;
        }
        return afficherCatalogue (base, *lu.valeur, static_cast<size_t> (section), k, filtre, filtreFamille);
    }
    const auto c = compost::composer (base, *lu.valeur);
    if (! c)
    {
        std::cerr << recette.string() << " : " << c.erreur << "\n";
        return 1;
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
