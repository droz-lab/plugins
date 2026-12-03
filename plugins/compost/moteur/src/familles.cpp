#include "compost/familles.h"

#include <algorithm>
#include <functional>
#include <optional>
#include <set>

// Familles de fonctions : chaque regle est decrite et sourcee dans savoir/regles/familles-fonctions.json (meme identifiant).
// Les exemples positifs et negatifs de chacune sont dans tests/familles_tests.cpp.
namespace compost
{
const std::array<FamilleFonctions, nbFamilles>& familles()
{
    static const std::array<FamilleFonctions, nbFamilles> liste { {
        { "famille-andalouse", "Cadence andalouse", "andalouse" },
        { "famille-axe", "Axe I V vi IV", "axe" },
        { "famille-annees-50", "Années 50 (doo-wop)", "années 50" },
        { "famille-anatole", "Anatole", "anatole" },
        { "famille-ii-v-i", "ii V I", "ii-V-I" },
        { "famille-double-plagale", "Double plagale", "double plagale" },
        { "famille-eolienne", "Cadence éolienne", "éolienne" },
        { "famille-navette", "Navette", "navette" },
        { "famille-marche", "Marche harmonique", "marche" },
        { "famille-cadence-parfaite", "Cadence parfaite (authentique)", "parfaite" },
        { "famille-cadence-plagale", "Cadence plagale", "plagale" },
        { "famille-cadence-rompue", "Cadence rompue", "rompue" },
        { "famille-demi-cadence", "Demi-cadence", "demi-cadence" },
        { "famille-cadence-phrygienne", "Cadence phrygienne", "phrygienne" },
        { "famille-quintes", "Cycle des quintes", "quintes" },
        { "famille-dominante-secondaire", "Dominante secondaire", "V/x" },
        { "famille-emprunt", "Emprunt (mélange modal)", "emprunt" },
        { "famille-sans-dominante", "Sans dominante (modal)", "sans V" },
    } };
    return liste;
}

int familleDe (std::string_view id)
{
    for (int k = 0; k < nbFamilles; ++k)
        if (id == familles()[static_cast<size_t> (k)].id)
            return k;
    return -1;
}

namespace
{
// Un accord lu pour les familles.
struct AccordLu
{
    Accord accord;
    int racine = 0;      // classe de hauteur de la fondamentale, 0 = tonique
    int nom = 0;         // nom de degre de la fondamentale, 0 = premier degre
    bool majeur = false; // tierce majeure, pas de tierce mineure
    bool mineur = false; // tierce mineure et quinte juste
    bool diminue = false; // tierce mineure et quinte diminuee
    bool applique = false;          // ecrit "x/y" (un accord applique a un autre degre)
    bool dominanteAppliquee = false; // ecrit "V/x", "V7/x" ou "vii°/x" : une dominante de sa cible
    std::vector<int> sons;           // classes de hauteur triees : deux renversements d'un accord sont le meme accord
    bool horsMode = false; // un son hors du mode
    bool dansParallele = false; // tous ses sons dans le mode parallele (majeur <-> mineur naturel)
};

int modulo (int a, int b)
{
    return b > 0 ? ((a % b) + b) % b : 0;
}

// Les familles d'une suite d'accords lus, reduite (voisins egaux fondus).
class Lecture
{
public:
    Lecture (const Systeme& sys, std::vector<AccordLu> accords, bool enBoucle, AccordLu derniereCase,
             std::optional<AccordLu> caseAvantFin, bool mineur)
        : s (sys), c (std::move (accords)), boucle (enBoucle), fin (std::move (derniereCase)),
          avantFin (std::move (caseAvantFin)), modeMineur (mineur) {}

    int deg (int numero, int alteration = 0) const { return s.classeRelative (Degre { numero - 1, alteration }); }
    int ecart (const AccordLu& de, const AccordLu& vers) const { return modulo (vers.racine - de.racine, s.periode); }
    int pasNoms (const AccordLu& de, const AccordLu& vers) const { return modulo (vers.nom - de.nom, s.nominaux()); }

    bool tonique (const AccordLu& x) const { return x.racine == 0 && (x.majeur || x.mineur) && ! x.applique; }
    bool dominante (const AccordLu& x) const { return x.racine == deg (5) && x.majeur; } // V, avec ou sans septieme
    bool sensible (const AccordLu& x) const { return x.racine == deg (7) && x.diminue; }  // vii° (et ses septiemes)
    bool fonctionDominante (const AccordLu& x) const { return dominante (x) || sensible (x); }

    int taille() const { return static_cast<int> (c.size()); }
    const AccordLu& at (int i) const { return c[static_cast<size_t> (modulo (i, taille()))]; }

    // Une fenetre de "n" accords voisins qui verifie "pred" (pred recoit le rang du premier). En boucle, les fenetres
    // passent du dernier accord au premier ; sinon, elles restent dans la suite.
    bool fenetre (int n, const std::function<bool (int)>& pred) const
    {
        const int m = taille();
        if (n > m)
            return false;
        const int debuts = boucle ? m : m - n + 1;
        for (int i = 0; i < debuts; ++i)
            if (pred (i))
                return true;
        return false;
    }

    // Un enchainement (accord, suivant) qui verifie "pred" ; en boucle, le dernier enchaine sur le premier.
    bool enchainement (const std::function<bool (const AccordLu&, const AccordLu&)>& pred) const
    {
        return fenetre (2, [&] (int i) { return pred (at (i), at (i + 1)); });
    }

    // Un motif de 4 accords (fondamentale et qualite), lu dans l'ordre ou depuis n'importe lequel de ses accords
    // (rotation : meme suite, autre depart).
    struct Case
    {
        int racine;
        int qualite; // 0 : majeur ; 1 : mineur ; 2 : majeur ou mineur
    };
    bool motifTournant (const std::array<Case, 4>& motif) const
    {
        const auto vaut = [&] (const AccordLu& x, const Case& k)
        {
            return x.racine == k.racine && (k.qualite == 0 ? x.majeur : k.qualite == 1 ? x.mineur : (x.majeur || x.mineur));
        };
        for (int r = 0; r < 4; ++r)
            if (fenetre (4, [&] (int i)
                         {
                             for (int j = 0; j < 4; ++j)
                                 if (! vaut (at (i + j), motif[static_cast<size_t> ((r + j) % 4)]))
                                     return false;
                             return true;
                         }))
                return true;
        return false;
    }

    std::uint32_t familles() const
    {
        std::set<std::vector<int>> distincts;
        for (const auto& x : c)
            distincts.insert (x.sons); // un renversement reste le meme accord
        if (distincts.size() < 2)
            return 0;
        const int m = taille();
        std::uint32_t r = 0;
        const auto poser = [&] (const char* id, bool oui)
        {
            if (const int k = familleDe (id); oui && k >= 0)
                r |= 1u << k;
        };
        const auto majeurOuMineur = [] (const AccordLu& x) { return x.majeur || x.mineur; };

        // i bVII bVI V (Wikipedia, Andalusian cadence).
        poser ("famille-andalouse", fenetre (4, [&] (int i)
                                             {
                                                 return at (i).racine == 0 && at (i).mineur && at (i + 1).racine == deg (7, -1)
                                                        && at (i + 2).racine == deg (6, -1) && at (i + 2).majeur && dominante (at (i + 3));
                                             })
                                             // Lue depuis le majeur relatif : vi V IV III, le III majeur (dominante du vi)
                                             // (ancienne version de Wikipedia, Andalusian cadence : "vi - V - IV - III with
                                             // respect to a major key"), dans un mode a tierce majeure. Etape K.
                                             || (! modeMineur && fenetre (4, [&] (int i)
                                                         {
                                                             return at (i).racine == deg (6) && at (i).mineur && at (i + 1).racine == deg (5)
                                                                    && at (i + 1).majeur && at (i + 2).racine == deg (4) && at (i + 2).majeur
                                                                    && at (i + 3).racine == deg (3) && at (i + 3).majeur;
                                                         })));
        // I V vi IV et ses rotations ; en mineur i bVI bIII bVII (Wikipedia, I-V-vi-IV ; Open Music Theory, singer/songwriter).
        poser ("famille-axe", motifTournant ({ { { 0, 0 }, { deg (5), 0 }, { deg (6), 1 }, { deg (4), 0 } } })
                                  || motifTournant ({ { { 0, 1 }, { deg (6, -1), 0 }, { deg (3, -1), 0 }, { deg (7, -1), 0 } } }));
        // I vi IV V et ses rotations, IV ou iv (Wikipedia, '50s progression).
        poser ("famille-annees-50", motifTournant ({ { { 0, 0 }, { deg (6), 1 }, { deg (4), 2 }, { deg (5), 0 } } }));
        // I vi ii V : I (ou iii), un accord sur le VIe degre (vi, VI7, ou bVI en mineur), un accord sur le IIe, V
        // (Wikipedia FR, Cellule-anatole ; Wikipedia, Turnaround).
        poser ("famille-anatole", fenetre (4, [&] (int i)
                                           {
                                               const auto& a = at (i);
                                               return (tonique (a) || (a.racine == deg (3) && majeurOuMineur (a)))
                                                      && (at (i + 1).racine == deg (6) || at (i + 1).racine == deg (6, -1))
                                                      && at (i + 2).racine == deg (2) && dominante (at (i + 3));
                                           }));
        // ii (ou ii°, iiø) V I (Wikipedia, ii-V-I ; Open Music Theory, ii-V-I).
        poser ("famille-ii-v-i", fenetre (3, [&] (int i)
                                          {
                                              return at (i).racine == deg (2) && (at (i).mineur || at (i).diminue)
                                                     && dominante (at (i + 1)) && tonique (at (i + 2));
                                          }));
        // bVII IV I (Open Music Theory, blues-based et modal schemas).
        poser ("famille-double-plagale", fenetre (3, [&] (int i)
                                                  {
                                                      return at (i).racine == deg (7, -1) && at (i).majeur && at (i + 1).racine == deg (4)
                                                             && at (i + 1).majeur && tonique (at (i + 2));
                                                  }));
        // bVI bVII i, ou I (tierce picarde) (Open Music Theory, modal schemas ; Wikipedia, Backdoor progression).
        poser ("famille-eolienne", fenetre (3, [&] (int i)
                                            {
                                                return at (i).racine == deg (6, -1) && at (i).majeur && at (i + 1).racine == deg (7, -1)
                                                       && at (i + 1).majeur && tonique (at (i + 2));
                                            }));
        // Deux accords en alternance (boucle de deux, ou suite de trois accords au moins sur deux accords), ou la navette
        // eolienne i bVII bVI bVII (Open Music Theory, modal schemas et intro to pop schemas).
        poser ("famille-navette", (distincts.size() == 2 && (boucle || m >= 3))
                                      || fenetre (4, [&] (int i)
                                                  {
                                                      return at (i).racine == 0 && at (i).mineur && at (i + 1).racine == deg (7, -1)
                                                             && at (i + 2).racine == deg (6, -1) && at (i + 3).racine == deg (7, -1);
                                                  }));
        // Un modele de deux accords enonce trois fois, transpose a chaque fois du meme nombre de degres (Open Music Theory,
        // diatonic sequences ; Wikipedia, Sequence). Trois enonces : SUPPOSE (deux enonces confondraient I IV V I).
        poser ("famille-marche", fenetre (6, [&] (int i)
                                          {
                                              const int modele = pasNoms (at (i), at (i + 1));
                                              const int t = pasNoms (at (i), at (i + 2));
                                              return t != 0 && pasNoms (at (i + 2), at (i + 3)) == modele && pasNoms (at (i + 4), at (i + 5)) == modele
                                                     && pasNoms (at (i + 2), at (i + 4)) == t;
                                          }));
        // V ou vii° vers I ou i (Wikipedia, Cadence).
        poser ("famille-cadence-parfaite", enchainement ([&] (const AccordLu& a, const AccordLu& b) { return fonctionDominante (a) && tonique (b); }));
        // IV ou iv vers I ou i (Wikipedia, Cadence et Plagal cadence).
        poser ("famille-cadence-plagale", enchainement ([&] (const AccordLu& a, const AccordLu& b)
                                                        { return a.racine == deg (4) && majeurOuMineur (a) && tonique (b); }));
        // V vers vi, VI ou bVI (Wikipedia, Cadence : "V7-vi (or V7-bVI) in major or V7-VI in minor").
        poser ("famille-cadence-rompue", enchainement ([&] (const AccordLu& a, const AccordLu& b)
                                                       {
                                                           return dominante (a) && (b.racine == deg (6) || b.racine == deg (6, -1)) && majeurOuMineur (b);
                                                       }));
        // Finit sur V (Wikipedia, Cadence : "any cadence ending on V").
        // La derniere case de la suite, avant la fusion d'une boucle qui finit sur son premier accord.
        poser ("famille-demi-cadence", dominante (fin));
        // Demi-cadence phrygienne : iv (ou iv6) vers V en mineur, la suite finit sur ce V (Wikipedia, Cadence : "a half
        // cadence iv6-V in minor"). Le renversement n'est verifie que s'il est ecrit : les progressions du catalogue sont
        // a l'etat fondamental, la basse se choisit a la conduite des voix ; un iv ecrit en quarte et sixte ne compte pas.
        poser ("famille-cadence-phrygienne", modeMineur && dominante (fin) && avantFin.has_value()
                                                 && avantFin->racine == deg (4) && avantFin->mineur && avantFin->accord.renversement < 2);
        // Trois fondamentales au moins enchainees par quinte descendante (quarte ascendante) (Wikipedia, Circle progression).
        poser ("famille-quintes", fenetre (3, [&] (int i)
                                           {
                                               return ecart (at (i), at (i + 1)) == deg (4) && ecart (at (i + 1), at (i + 2)) == deg (4);
                                           }));
        // V/x ecrit, ou un accord majeur hors du mode qui va une quinte plus bas sur un degre du mode autre que la tonique,
        // ou un accord diminue hors du mode qui monte d'un demi-ton vers un tel degre (Wikipedia, Secondary chord ; Open
        // Music Theory, tonicization).
        const int demiTon = deg (2, -1);
        poser ("famille-dominante-secondaire",
               std::any_of (c.begin(), c.end(), [] (const AccordLu& x) { return x.dominanteAppliquee; })
                   || enchainement ([&] (const AccordLu& a, const AccordLu& b)
                                    {
                                        // L'arrivee : un accord du mode, ou le V majeur (V/V en mineur naturel, en mixolydien).
                                        if (! a.horsMode || (b.horsMode && ! dominante (b)) || b.racine == 0 || ! majeurOuMineur (b))
                                            return false;
                                        return (a.majeur && ecart (a, b) == deg (4)) || (a.diminue && ecart (a, b) == demiTon);
                                    }));
        // Un accord hors du mode, pris au mode parallele (majeur <-> mineur naturel), qui n'est ni un V/x ni la dominante
        // (le V majeur du mineur) (Open Music Theory, modal mixture ; Wikipedia, Borrowed chord).
        poser ("famille-emprunt", std::any_of (c.begin(), c.end(), [&] (const AccordLu& x)
                                               { return x.horsMode && x.dansParallele && ! x.applique && ! fonctionDominante (x); }));
        // Ni V majeur ni vii°, et une tonique (Biamonte 2010 ; Temperley 2011 ; Open Music Theory, modal schemas).
        poser ("famille-sans-dominante", std::any_of (c.begin(), c.end(), [&] (const AccordLu& x) { return tonique (x); })
                                             && std::none_of (c.begin(), c.end(), [&] (const AccordLu& x) { return fonctionDominante (x); }));
        return r;
    }

private:
    const Systeme& s;
    std::vector<AccordLu> c;
    bool boucle;
    AccordLu fin; // la derniere case lue (la demi-cadence regarde sur quoi la suite finit)
    std::optional<AccordLu> avantFin; // l'accord lu juste avant la derniere case (un autre accord), s'il y en a un
    bool modeMineur; // le mode a une tierce mineure
};
} // namespace

std::uint32_t famillesDe (const Systeme& s, const std::vector<Degre>& mode, const std::vector<Accord>& accords, bool boucle)
{
    if (s.periode <= 0 || s.nominaux() < 7)
        return 0; // les regles parlent de sept degres
    std::set<int> classesMode;
    for (const auto& d : mode)
        classesMode.insert (s.classeRelative (d));
    // Le mode parallele : mineur naturel si le mode a une tierce majeure, majeur sinon.
    const bool modeMajeur = classesMode.count (s.classeRelative (Degre { 2, 0 })) > 0;
    std::set<int> parallele;
    for (int n = 0; n < 7; ++n)
    {
        const bool baisse = modeMajeur && (n == 2 || n == 5 || n == 6);
        parallele.insert (s.classeRelative (Degre { n, baisse ? -1 : 0 }));
    }
    const auto intervalle = [&] (int nominal, int alteration) { return s.classeRelative (Degre { nominal, alteration }); };
    const int tierceM = intervalle (2, 0), tiercem = intervalle (2, -1), quinte = intervalle (4, 0), quinteDim = intervalle (4, -1);

    std::vector<AccordLu> lus;
    AccordLu fin;
    std::vector<AccordLu> derniereDuBloc; // pour chaque accord lu sauf le dernier : sa derniere case
    for (const auto& a : accords)
    {
        if (! accordValide (s, a))
            continue;
        const auto sons = degresAccord (s, a);
        const int n = static_cast<int> (sons.size());
        if (n < 2)
            continue;
        const auto& racine = sons[static_cast<size_t> (modulo (n - a.renversement, n))];
        AccordLu x;
        x.accord = a;
        x.racine = s.classeRelative (racine);
        x.nom = modulo (racine.nominal, s.nominaux());
        std::set<int> iv;
        x.dansParallele = true;
        for (const auto& d : sons)
        {
            const int k = s.classeRelative (d);
            iv.insert (modulo (k - x.racine, s.periode));
            x.horsMode = x.horsMode || classesMode.count (k) == 0;
            x.dansParallele = x.dansParallele && parallele.count (k) > 0;
        }
        x.majeur = iv.count (tierceM) > 0 && iv.count (tiercem) == 0;
        x.mineur = iv.count (tiercem) > 0 && iv.count (quinte) > 0 && iv.count (tierceM) == 0;
        x.diminue = iv.count (tiercem) > 0 && iv.count (quinteDim) > 0 && iv.count (quinte) == 0;
        x.applique = a.sur.has_value();
        if (x.applique)
        {
            // La fondamentale ecrite est relative a la cible : V (tierce majeure) ou vii° de sa cible.
            const int relative = s.classeRelative (a.fondamentale);
            x.dominanteAppliquee = (relative == s.classeRelative (Degre { 4, 0 }) && x.majeur)
                                   || (relative == s.classeRelative (Degre { 6, 0 }) && x.diminue);
        }
        for (const auto& d : sons)
            x.sons.push_back (s.classeRelative (d));
        std::sort (x.sons.begin(), x.sons.end());
        // Une case tenue (meme accord, ou le meme renverse) ne fait pas un nouvel accord.
        if (lus.empty() || lus.back().sons != x.sons)
        {
            if (! lus.empty())
                derniereDuBloc.push_back (fin); // la derniere case du bloc qu'on quitte (son renversement compte)
            lus.push_back (x);
        }
        fin = x;
    }
    if (boucle)
        while (lus.size() > 1 && lus.back().sons == lus.front().sons)
            lus.pop_back();
    if (lus.size() < 2)
        return 0;
    const bool modeMineur = classesMode.count (tiercem) > 0 && ! modeMajeur;
    // L'accord d'avant la derniere case, pour la cadence phrygienne : la derniere case du dernier bloc dont la
    // fondamentale n'est pas celle de la fin (iv V V7 : V et V7 sont la meme arrivee).
    std::optional<AccordLu> avantFin;
    for (auto k = derniereDuBloc.rbegin(); k != derniereDuBloc.rend(); ++k)
        if (k->racine != fin.racine)
        {
            avantFin = *k;
            break;
        }
    return Lecture (s, std::move (lus), boucle, fin, avantFin, modeMineur).familles();
}

std::vector<int> filtrerFamille (const std::vector<std::uint32_t>& masques, int famille)
{
    std::vector<int> r;
    for (size_t i = 0; i < masques.size(); ++i)
        if (famille < 0 || famille >= nbFamilles || (masques[i] & (1u << famille)) != 0)
            r.push_back (static_cast<int> (i));
    return r;
}

std::string nomsFamilles (std::uint32_t masque)
{
    std::string t;
    for (int k = 0; k < nbFamilles; ++k)
        if ((masque & (1u << k)) != 0)
            t += (t.empty() ? "" : ", ") + std::string (familles()[static_cast<size_t> (k)].court);
    return t;
}
}
