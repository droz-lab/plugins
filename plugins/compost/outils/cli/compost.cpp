// Ligne de commande de Compost (paliers/PALIER-1.md, etape 6).
// Usage : compost <recette.json> [--sortie <dossier>] [--savoir <dossier>]
// Ecrit <nom>.mid, <nom>.musicxml et <nom>.rapport.txt, ou <nom> est le nom de la recette sans extension.
// Recette illisible ou composition impossible : message qui nomme le champ, aucun fichier ecrit, code 1.
#include "compost/recette.h"
#include "compost/version.h"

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
}

int main (int argc, char** argv)
{
    std::filesystem::path recette, sortie = ".", savoir = COMPOST_SAVOIR_DEFAUT;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if ((a == "--sortie" || a == "--savoir") && i + 1 < argc && argv[i + 1][0] != '-' && argv[i + 1][0] != 0)
            (a == "--sortie" ? sortie : savoir) = argv[++i];
        else if (a == "--version")
        {
            std::cout << "compost, moteur " << compost::versionMoteur << ", format de base " << compost::formatBase << "\n";
            return 0;
        }
        else if (recette.empty() && ! a.empty() && a[0] != '-')
            recette = a;
        else
        {
            std::cerr << "argument inconnu : " << a << "\n";
            recette.clear();
            break;
        }
    }
    if (recette.empty())
    {
        std::cerr << "usage : compost <recette.json> [--sortie <dossier>] [--savoir <dossier>]\n";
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
