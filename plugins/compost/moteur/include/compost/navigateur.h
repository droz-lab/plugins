#pragma once

#include "compost/progression.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// Navigateur de progressions unifie (paliers/PALIER-4.md 4.4, retours 4 et 5 de Fx sur la 0.1.5 ; regles navigateur-...).
// Une seule liste remplace "Commune -> Rare", "Nouvelle", "Style", "Un peu de" et le tableau des progressions. Le moteur
// ne calcule rien de neuf : c'est le catalogue (catalogue-k-meilleures), le rang (catalogue-rang), les scores de style
// (style-score) et les familles (famille-...) reunis ligne par ligne, plus un identifiant stable de chaque progression.
namespace compost
{
// Identifiant stable d'une progression (regle navigateur-identifiant) : "p1:" puis ses accords en ecriture de reference,
// separes par un espace ("p1:I V vi IV"). Vide si un accord ne s'ecrit pas dans le systeme.
std::string identifiantProgression (const Systeme&, const std::vector<Accord>&);
// Le meme, depuis des chiffrages classiques lus dans un mode (les cases "x0" a "x7" d'un etat du plugin).
std::string identifiantDesCases (const Base&, const std::string& mode, const std::vector<std::string>& cases);
// Relit un identifiant en accords ; erreur qui nomme l'accord illisible.
Lu<std::vector<Accord>> lireIdentifiant (const Systeme&, const std::string& identifiant);

// Les poids de style d'apres les etiquettes de filtre (regle navigateur-poids) : (profil, poids de 0 a 1). Les poids
// non nuls passent tels quels ; aucun : tous les styles pesables de la base, a parts egales. Pour Demande::styles.
std::vector<std::pair<std::string, double>> stylesDesEtiquettes (const Base&,
                                                                 const std::vector<std::pair<std::string, double>>& poids);

struct EtiquetteStyle
{
    std::string profil; // "style-jazz"
    std::string nom;    // "Jazz"
    double score = 0.0; // regle style-score : 1 = aussi courante qu'en moyenne
};

inline constexpr int etiquettesMax = 3; // SUPPOSE (regle navigateur-etiquettes)

struct LigneNavigateur
{
    EntreeCatalogue entree;
    std::string identifiant;
    double debut = 0.0, fin = 0.0;         // son segment dans la masse du style (regle catalogue-rang)
    std::uint32_t familles = 0;            // masque des familles de fonctions (compost/familles.h)
    std::vector<EtiquetteStyle> etiquettes; // styles ou elle atteint le seuil du filtre, du plus haut score au plus bas
    std::vector<double> scores;            // score dans chaque style de Navigateur::profils
};

struct Navigateur
{
    std::vector<LigneNavigateur> lignes; // l'ordre du catalogue, de la plus commune a la plus rare
    std::vector<std::string> profils;    // styles notes, dans l'ordre de la base
    std::vector<std::string> noms;
    double masse = 0.0, permises = 0.0;
    bool complet = false;
    std::vector<std::string> remarques;
    std::string erreur;

    explicit operator bool() const { return erreur.empty(); }
    Catalogue catalogue() const; // la liste telle que catalogue() l'a rendue (pour choisirAuRang, tirerQueue)
};

Navigateur navigateur (const Base&, const Demande&, int k = catalogueDefaut);

// Retrouver une progression d'apres son identifiant (regle navigateur-retrouver).
struct Retrouvee
{
    int indice = -1;          // rang dans la liste ; -1 : pas dans la liste
    double position = 0.0;    // milieu de son segment : choisirAuRang sans tirage y rend la meme progression
    bool atteignable = false; // faux si son segment est trop court pour etre vise (part sous la precision des doubles)
};
// Avec le systeme : l'identifiant est relu puis reecrit avant la comparaison, si bien qu'un alias ("viio" pour "vii°")
// retrouve la meme progression.
Retrouvee retrouver (const Navigateur&, const std::string& identifiant);
Retrouvee retrouver (const Navigateur&, const Systeme&, const std::string& identifiant);

// 🎲 : une progression tiree pres de la position (regle catalogue-rang, avec tirage ; graine et section de la demande).
struct Tirage
{
    ChoixRang choix;
    std::string identifiant;
};
Tirage tirerPres (const Base&, const Demande&, const Navigateur&, double position);
}
