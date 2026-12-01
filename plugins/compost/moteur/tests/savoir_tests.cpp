// Tests du chargement de la base de connaissances. Sans dependance : un echec s'affiche et compte.
#include "compost/savoir.h"
#include "compost/version.h"

#include <iostream>
#include <string>

namespace
{
int echecs = 0;

void verifier (bool condition, const std::string& quoi)
{
    if (! condition)
    {
        ++echecs;
        std::cout << "ECHEC : " << quoi << "\n";
    }
}

bool contient (const compost::Base& base, const std::string& a, const std::string& b)
{
    for (const auto& e : base.erreurs)
        if (e.find (a) != std::string::npos && e.find (b) != std::string::npos)
            return true;
    return false;
}

void baseValide (const std::filesystem::path& dossier)
{
    const auto base = compost::chargerBase (dossier);
    for (const auto& e : base.erreurs)
        std::cout << "  " << e << "\n";
    verifier (base.valide(), "la base d'exemple se charge sans erreur");
    verifier (base.regles.size() == 3, "trois regles lues");
    if (base.regles.size() != 3)
        return;

    // L'ordre est celui du manifeste puis du fichier : il ne depend pas du systeme de fichiers.
    verifier (base.regles[0].id == "exemple-mesure" && base.regles[1].id == "exemple-traite"
                  && base.regles[2].id == "exemple-perso", "ordre du manifeste respecte");

    const auto* r = base.trouver ("exemple-traite");
    verifier (r != nullptr, "trouver() rend la regle");
    if (r != nullptr)
    {
        verifier (r->niveau == compost::Niveau::convention && std::string (compost::lettre (r->niveau)) == "C", "niveau C");
        verifier (r->famille == compost::Famille::stylistique, "famille stylistique");
        verifier (r->profils.size() == 1 && r->profils[0] == "exemple-profil", "profil lu");
        verifier (r->source.licence == "CC BY" && r->source.url.empty(), "source lue, adresse facultative");
        verifier (r->fichier == "regles/exemples-a.json", "fichier d'origine garde");
    }
    const auto* p = base.trouver ("exemple-perso");
    verifier (p != nullptr && p->niveau == compost::Niveau::imaginaire && p->signe == "fx"
                  && p->famille == compost::Famille::aucune, "regle de niveau I signee, sans famille");
    verifier (base.trouver ("inconnue") == nullptr, "trouver() rend nul pour un identifiant absent");

    // Meme base, meme resultat.
    const auto encore = compost::chargerBase (dossier);
    bool pareil = encore.regles.size() == base.regles.size();
    for (size_t i = 0; pareil && i < base.regles.size(); ++i)
        pareil = encore.regles[i].id == base.regles[i].id && encore.regles[i].test == base.regles[i].test;
    verifier (pareil, "deux chargements donnent la meme base");
}

void baseInvalide (const std::filesystem::path& dossier)
{
    const auto base = compost::chargerBase (dossier);
    verifier (! base.valide(), "la base fautive est refusee");
    verifier (base.regles.empty(), "aucune regle rendue quand il y a une erreur");

    const char* f = "regles/fautes.json";
    verifier (contient (base, f, "regles[0].id"), "identifiant mal forme signale");
    verifier (contient (base, f, "regles[1].source"), "source manquante signalee");
    verifier (contient (base, f, "regles[2].niveau"), "niveau inconnu signale");
    verifier (contient (base, f, "regles[3].niveau"), "choix Fx hors niveau I signale");
    verifier (contient (base, f, "regles[4].signe"), "niveau I sans signature signale");
    verifier (contient (base, f, "regles[5].profils"), "regle stylistique sans profil signalee");
    verifier (contient (base, f, "regles[6].test"), "test manquant signale");
    verifier (contient (base, f, "regles[7].source.licence"), "licence manquante signalee");
    verifier (contient (base, f, "regles[8].nivau"), "champ inconnu signale par son nom");
    verifier (contient (base, f, "\"doublon\" existe deja"), "identifiant en double signale");
    verifier (contient (base, "regles/absent.json", "introuvable"), "fichier absent signale");
    verifier (contient (base, "regles/casse.json", "JSON illisible"), "JSON casse signale");
    verifier (contient (base, "regles/vieux.json", "format"), "format inconnu signale");
    verifier (base.erreurs.size() == 13, "treize erreurs, pas une de plus (" + std::to_string (base.erreurs.size()) + ")");
}

void baseReelle (const std::filesystem::path& dossier)
{
    const auto base = compost::chargerBase (dossier);
    for (const auto& e : base.erreurs)
        std::cout << "  " << e << "\n";
    verifier (base.valide(), "la base savoir/ est valide");
    std::cout << "base savoir/ : " << base.regles.size() << " regle(s)\n";
}
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::cout << "usage : compost_moteur_tests <dossier des exemples> <dossier savoir>\n";
        return 2;
    }
    const std::filesystem::path exemples (argv[1]);
    baseValide (exemples / "valide");
    baseInvalide (exemples / "invalide");
    verifier (! compost::chargerBase (exemples / "nulle-part").valide(), "dossier absent : erreur, pas de plantage");
    baseReelle (argv[2]);

    std::cout << "moteur " << compost::versionMoteur << ", format de base " << compost::formatBase << " : "
              << (echecs == 0 ? "tout passe" : std::to_string (echecs) + " echec(s)") << "\n";
    return echecs == 0 ? 0 : 1;
}
