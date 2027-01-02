// Tests du moteur de Compost. Usage : compost_moteur_tests <dossier des exemples> <dossier savoir>
#include "essais.h"

#include "compost/version.h"

#include <iostream>

namespace
{
int echecs = 0;
}

void verifier (bool condition, const std::string& quoi)
{
    if (! condition)
    {
        ++echecs;
        std::cout << "ECHEC : " << quoi << "\n";
    }
}

bool testConnu (const std::string& nom)
{
    for (const char* connu : { "hauteurs", "gammes", "modes", "accords", "tables", "tables_declercq_temperley_2011",
                               "hasard", "calcul", "modele", "fonctions", "profils", "progression",
                               "voix", "critique", "oracle_voix",
                               "suggestions", "recette", "export_midi", "export_musicxml", "reference", "tonique",
                               "outil_mcp", "motifs", "catalogue", "styles", "familles", "lignes", "melodie", "elastiques", "batterie", "navigateur", "formes", "tension", "ornements", "ternaire", "groove", "modulation", "messages", "nappe", "contrechant", "grille", "retouche", "accordage", "fx", "phrases" }) // outil_mcp : outils/mcp/essais.py, test ctest compost_mcp
        if (nom == connu)
            return true;
    return false;
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::cout << "usage : compost_moteur_tests <dossier des exemples> <dossier savoir>\n";
        return 2;
    }
    essaisSavoir (argv[1], argv[2]);
    essaisTheorie (argv[1], argv[2]);
    essaisOracle (argv[1], argv[2]);
    essaisTables (argv[1], argv[2]);
    essaisHasard (argv[1], argv[2]);
    essaisProgression (argv[1], argv[2]);
    essaisVoix (argv[1], argv[2]);
    essaisRecette (argv[1], argv[2]);
    essaisSuggestions (argv[1], argv[2]);
    essaisCatalogue (argv[1], argv[2]);
    essaisMotifs (argv[1], argv[2]);
    essaisStyles (argv[1], argv[2]);
    essaisFamilles (argv[1], argv[2]);
    essaisLignes (argv[1], argv[2]);
    essaisMelodie (argv[1], argv[2]);
    essaisElastiques (argv[1], argv[2]);
    essaisBatterie (argv[1], argv[2]);
    essaisNavigateur (argv[1], argv[2]);
    essaisTension (argv[1], argv[2]);
    essaisOrnements (argv[1], argv[2]);
    essaisTernaire (argv[1], argv[2]);
    essaisGroove (argv[1], argv[2]);
    essaisModulation (argv[1], argv[2]);
    essaisCritique (argv[1], argv[2]);
    essaisMessages (argv[1], argv[2]);
    essaisBend (argv[1], argv[2]);
    essaisNappe (argv[1], argv[2]);
    essaisContrechant (argv[1], argv[2]);
    essaisGrille (argv[1], argv[2]);
    essaisRetouche (argv[1], argv[2]);
    essaisAccordage (argv[1], argv[2]);
    essaisFx (argv[1], argv[2]);
    essaisPhrases (argv[1], argv[2]);

    std::cout << "moteur " << compost::versionMoteur << ", format de base " << compost::formatBase << " : "
              << (echecs == 0 ? "tout passe" : std::to_string (echecs) + " echec(s)") << "\n";
    return echecs == 0 ? 0 : 1;
}
