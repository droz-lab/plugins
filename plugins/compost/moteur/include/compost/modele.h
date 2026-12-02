#pragma once

#include "compost/accords.h"
#include "compost/hauteurs.h"
#include "compost/tables.h"

#include <cstdint>
#include <map>
#include <set>
#include <span>
#include <string>
#include <vector>

// Modele de style (paliers/PALIER-1.md, modules 5 et 7 ; regles modele-repli et information-contenu).
// A partir de tables de comptage, il dit la probabilite d'un accord sachant ceux qui le precedent.
// Le contenu d'information d'un accord est -log2 de cette probabilite, en bits : c'est la mesure
// de surprise retenue.
//
// Estimation : du contexte le plus long au plus court, chaque ordre donne ses comptes et laisse au
// plus court une part egale a (suites differentes vues) / (occurrences + suites differentes vues).
//   p_k (e) = (compte_k (e) + t_k * p_(k-1) (e)) / (n_k + t_k)
// n_k : nombre de fois ou le contexte de k accords est prolonge ; t_k : nombre d'accords differents
// qui le prolongent. Un contexte jamais prolonge laisse tout au plus court. Sous l'ordre zero :
// tous les symboles de l'alphabet a egalite. La somme sur l'alphabet vaut toujours 1.
namespace compost
{
class Modele
{
public:
    // Cumule des comptages d'accords lus dans le meme vocabulaire (plusieurs corpus : on additionne).
    // Sans comptage : un modele vide, ou tout accord du systeme est a egalite.
    // Un comptage de degres (pas d'accords) est refuse : le message le dit dans "erreur".
    static Modele depuis (const Systeme&, const std::vector<const Comptage*>&, std::string* erreur = nullptr);

    // Melange de styles (paliers/CADRAGE-CATALOGUE.md, section 3 ; regle style-ponderation). Chaque part : les
    // comptages d'un style et son poids. Les parts de poids nul sont ecartees ; une seule part restante donne
    // exactement le modele "depuis" de ses comptages (pop rock pese seul = les tables d'avant). Sinon chaque style
    // garde son modele, sur un alphabet commun (les qualites de toutes les parts), et la probabilite d'un accord est
    // la moyenne des probabilites des styles, pesee par les poids : p (e) = somme w_s p_s (e) / somme w_s.
    // Poids negatif, non fini, ou tous nuls : refuse, le message le dit dans "erreur".
    static Modele melange (const Systeme&, const std::vector<std::pair<std::vector<const Comptage*>, double>>& parts,
                           std::string* erreur = nullptr);

    int taille() const { return periode * static_cast<int> (qualites.size()); } // symboles de l'alphabet
    int ordre() const { return ordreMax; }                                     // plus long contexte utile
    bool vide() const;

    // Le symbole d'un accord : la classe de sa fondamentale reelle et sa qualite. Renversement et
    // orthographe ne comptent pas ; un accord applique est ramene a sa fondamentale reelle.
    // Une qualite absente de l'alphabet est ramenee a celle qui a ses premiers sons (V7 compte
    // comme V dans un vocabulaire de triades, comme dans les tables). -1 si rien ne convient.
    int symbole (const Systeme&, const Accord&) const;

    std::int64_t compte (std::span<const int> suite) const; // 0 si jamais rencontree

    // Remplit "p" : la probabilite de chaque symbole de l'alphabet apres ce contexte (les plus
    // recents a la fin ; seuls les "ordre()" derniers servent). Rend la longueur du plus long
    // contexte deja prolonge dans les tables : -1 si le modele est vide.
    int distribution (std::span<const int> contexte, std::vector<double>& p) const;

private:
    static Modele construire (const Systeme&, const std::vector<const Comptage*>&, const std::set<int>& sons);

    int periode = 0;
    int ordreMax = 0;
    std::vector<int> qualites; // rangs dans Systeme::qualites, dans l'ordre du systeme
    // contexte -> (symbole suivant, occurrences), tries par symbole.
    std::map<std::vector<int>, std::vector<std::pair<int, std::int64_t>>> suites;
    // Non vide : un melange. Chaque style, son poids divise par la somme ; memes periode et alphabet que ce modele.
    std::vector<std::pair<Modele, double>> parts;
};
}
