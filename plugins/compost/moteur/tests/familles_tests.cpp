// Tests des familles de fonctions (etape I ; cadrage du catalogue, section 4) : chaque regle famille-... avec des
// exemples positifs et negatifs, plusieurs familles sur une progression, boucle et suite jouee une fois, filtre.
#include "essais.h"

#include "compost/familles.h"
#include "compost/progression.h"

#include <algorithm>
#include <string>
#include <vector>

namespace
{
using namespace compost;

struct Cas
{
    const char* mode;
    std::vector<const char*> accords; // ecriture de reference (sans mode) : "bVII", "V7", "iiø7", "V7/ii"
    bool boucle = true;
};

// Les familles d'une suite ; -1 en bit 31 si un accord est illisible (le test echoue alors sur son nom).
std::uint32_t masque (const Base& base, const Cas& c)
{
    const auto* mode = base.mode (c.mode);
    const auto* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (s == nullptr)
        return 1u << 31;
    std::vector<Accord> accords;
    for (const char* a : c.accords)
    {
        const auto lu = lireAccordReference (*s, a);
        if (! lu)
            return 1u << 31;
        accords.push_back (*lu.valeur);
    }
    return famillesDe (*s, mode->degres, accords, c.boucle);
}

std::string texte (const Cas& c)
{
    std::string t = std::string (c.mode) + " :";
    for (const char* a : c.accords)
        t += std::string (" ") + a;
    return t + (c.boucle ? " (boucle)" : " (une fois)");
}

bool porte (std::uint32_t m, const char* id)
{
    const int k = familleDe (id);
    return k >= 0 && (m & (1u << 31)) == 0 && (m & (1u << k)) != 0;
}

void oui (const Base& base, const char* id, const Cas& c)
{
    verifier (porte (masque (base, c), id), std::string ("familles : ") + id + " attendue pour " + texte (c) + " (lu : "
                                                + nomsFamilles (masque (base, c)) + ")");
}

void non (const Base& base, const char* id, const Cas& c)
{
    const auto m = masque (base, c);
    verifier ((m & (1u << 31)) == 0 && ! porte (m, id), std::string ("familles : ") + id + " refusee pour " + texte (c)
                                                            + " (lu : " + nomsFamilles (m) + ")");
}

// Chaque famille du code est une regle de la base, au test "familles", et l'inverse.
void reglesDeLaBase (const Base& base)
{
    for (const auto& f : familles())
    {
        const auto* r = base.trouver (f.id);
        verifier (r != nullptr && r->test == "familles" && ! r->source.ref.empty(),
                  std::string ("familles : regle ") + f.id + " dans la base, test familles, source");
    }
    for (const auto& r : base.regles)
        if (r.id.rfind ("famille-", 0) == 0 && r.id != "famille-lecture" && r.id != "famille-filtre")
            verifier (familleDe (r.id) >= 0, "familles : la regle " + r.id + " est reconnue par le moteur");
    verifier (nbFamilles <= 31, "familles : tiennent dans un masque de 32 bits");
}

void exemples (const Base& base)
{
    // Cadence andalouse : i bVII bVI V (Wikipedia, Andalusian cadence), et ses negatifs.
    oui (base, "famille-andalouse", { "eolien", { "i", "bVII", "bVI", "V" } });
    oui (base, "famille-andalouse", { "eolien", { "i", "bvii", "bVI", "V7" } });            // Am Gm F E7
    oui (base, "famille-andalouse", { "eolien", { "i", "bVII", "bVI", "V" }, false });
    non (base, "famille-andalouse", { "eolien", { "i", "bVII", "bVI", "v" } });              // v mineur : pas de sensible
    non (base, "famille-andalouse", { "eolien", { "i", "bVI", "bVII", "V" } });              // pas une descente
    non (base, "famille-andalouse", { "eolien", { "bVII", "bVI", "V", "i" }, false });       // une fois, coupee
    // Lue depuis le majeur relatif (etape K) : vi V IV III, le III majeur.
    oui (base, "famille-andalouse", { "ionien", { "vi", "V", "IV", "III" } });              // Am G F E en do majeur
    oui (base, "famille-andalouse", { "ionien", { "vi", "V", "IV", "III7" }, false });
    non (base, "famille-andalouse", { "ionien", { "vi", "V", "IV", "iii" } });               // iii mineur : pas de dominante du vi
    non (base, "famille-andalouse", { "ionien", { "vi", "IV", "V", "III" } });               // pas une descente
    non (base, "famille-andalouse", { "eolien", { "vi", "V", "IV", "III" } });               // pas en mode mineur

    // Axe : I V vi IV et rotations ; mineur i bVI bIII bVII.
    oui (base, "famille-axe", { "ionien", { "I", "V", "vi", "IV" } });
    oui (base, "famille-axe", { "ionien", { "vi", "IV", "I", "V" }, false });               // rotation, jouee une fois
    oui (base, "famille-axe", { "ionien", { "I", "V", "vi", "IV" }, false });
    oui (base, "famille-axe", { "eolien", { "i", "bVI", "bIII", "bVII" } });
    non (base, "famille-axe", { "ionien", { "I", "vi", "IV", "V" } });                       // annees 50
    non (base, "famille-axe", { "ionien", { "I", "V", "VI", "IV" } });                       // VI majeur
    oui (base, "famille-axe", { "ionien", { "IV", "I", "V", "vi" }, false });               // rotation listee par Wikipedia

    // Annees 50 : I vi IV V, iv possible, rotations.
    oui (base, "famille-annees-50", { "ionien", { "I", "vi", "IV", "V" } });
    oui (base, "famille-annees-50", { "ionien", { "I", "vi", "iv", "V" } });
    oui (base, "famille-annees-50", { "ionien", { "vi", "IV", "V", "I" }, false });
    non (base, "famille-annees-50", { "ionien", { "I", "vi", "ii", "V" } });                 // c'est l'anatole
    non (base, "famille-annees-50", { "ionien", { "I", "IV", "vi", "V" } });

    // Anatole : I vi ii V, I VI7 II7 V7, iii vi ii V, mineur i bVI ii° V7.
    oui (base, "famille-anatole", { "ionien", { "I", "vi", "ii", "V" } });
    oui (base, "famille-anatole", { "ionien", { "I", "VI7", "II7", "V7" } });
    oui (base, "famille-anatole", { "ionien", { "iii", "vi", "ii", "V" } });
    oui (base, "famille-anatole", { "eolien", { "i", "bVI", "ii°", "V7" } });
    non (base, "famille-anatole", { "ionien", { "I", "vi", "IV", "V" } });
    non (base, "famille-anatole", { "ionien", { "I", "vi", "ii", "v" } });

    // ii V I.
    oui (base, "famille-ii-v-i", { "ionien", { "ii7", "V7", "IM7" }, false });
    oui (base, "famille-ii-v-i", { "eolien", { "iiø7", "V7", "i" }, false });
    oui (base, "famille-ii-v-i", { "ionien", { "I", "ii", "V" } });                          // en boucle, V revient sur I
    non (base, "famille-ii-v-i", { "ionien", { "I", "ii", "V" }, false });                   // une fois : finit sur V
    non (base, "famille-ii-v-i", { "ionien", { "IV", "V", "I" }, false });

    // Double plagale : bVII IV I.
    oui (base, "famille-double-plagale", { "mixolydien", { "bVII", "IV", "I" }, false });
    oui (base, "famille-double-plagale", { "mixolydien", { "I", "bVII", "IV" } });
    non (base, "famille-double-plagale", { "mixolydien", { "I", "IV", "bVII" }, false });
    non (base, "famille-double-plagale", { "eolien", { "bVII", "iv", "i" }, false });        // iv mineur

    // Cadence eolienne : bVI bVII i, ou I.
    oui (base, "famille-eolienne", { "eolien", { "bVI", "bVII", "i" }, false });
    oui (base, "famille-eolienne", { "ionien", { "I", "bVI", "bVII" } });                    // Mario, en boucle
    non (base, "famille-eolienne", { "eolien", { "bVII", "bVI", "i" }, false });
    non (base, "famille-eolienne", { "eolien", { "bVI", "bVII", "bIII" }, false });

    // Navette : deux accords en alternance, ou i bVII bVI bVII.
    oui (base, "famille-navette", { "mixolydien", { "I", "bVII" } });
    oui (base, "famille-navette", { "dorien", { "i", "IV", "i", "IV" } });
    oui (base, "famille-navette", { "eolien", { "i", "bVII", "bVI", "bVII" } });
    oui (base, "famille-navette", { "ionien", { "I", "IV", "I" }, false });
    non (base, "famille-navette", { "ionien", { "I", "IV", "V" } });
    non (base, "famille-navette", { "ionien", { "I", "V" }, false });                        // un seul enchainement
    non (base, "famille-navette", { "ionien", { "I", "I6", "IV" }, false });                 // un renversement n'alterne pas

    // Marche : un modele de deux accords, trois enonces transposes.
    oui (base, "famille-marche", { "ionien", { "I", "IV", "vii°", "iii", "vi", "ii", "V", "I" }, false }); // quintes
    oui (base, "famille-marche", { "ionien", { "I", "V", "vi", "iii", "IV", "I", "IV", "V" } });           // Pachelbel
    non (base, "famille-marche", { "ionien", { "I", "IV", "V", "I" }, false });
    non (base, "famille-marche", { "ionien", { "I", "V", "vi", "IV", "I", "V" }, false });

    // Cadence parfaite : V, V7 ou vii° vers I ou i.
    oui (base, "famille-cadence-parfaite", { "ionien", { "IV", "V", "I" }, false });
    oui (base, "famille-cadence-parfaite", { "eolien", { "i", "iv", "V7" } });               // en boucle V7 -> i
    oui (base, "famille-cadence-parfaite", { "ionien", { "ii", "vii°", "I" }, false });
    non (base, "famille-cadence-parfaite", { "eolien", { "i", "iv", "v" } });                // v mineur
    non (base, "famille-cadence-parfaite", { "ionien", { "I", "IV", "V" }, false });

    // Cadence plagale : IV ou iv vers I.
    oui (base, "famille-cadence-plagale", { "ionien", { "V", "IV", "I" }, false });
    oui (base, "famille-cadence-plagale", { "ionien", { "IV", "iv", "I" }, false });
    oui (base, "famille-cadence-plagale", { "ionien", { "I", "IV" } });
    non (base, "famille-cadence-plagale", { "ionien", { "I", "IV" }, false });
    non (base, "famille-cadence-plagale", { "ionien", { "ii", "I" }, false });

    // Cadence rompue : V vers vi, VI ou bVI.
    oui (base, "famille-cadence-rompue", { "ionien", { "I", "V", "vi" }, false });
    oui (base, "famille-cadence-rompue", { "eolien", { "i", "V7", "bVI" }, false });
    oui (base, "famille-cadence-rompue", { "ionien", { "I", "V", "bVI" }, false });
    non (base, "famille-cadence-rompue", { "ionien", { "I", "V", "I" }, false });
    non (base, "famille-cadence-rompue", { "eolien", { "i", "v", "bVI" }, false });

    // Demi-cadence : finit sur V.
    oui (base, "famille-demi-cadence", { "ionien", { "I", "IV", "V" }, false });
    oui (base, "famille-demi-cadence", { "eolien", { "i", "iv", "V" } });
    non (base, "famille-demi-cadence", { "ionien", { "I", "V", "I" }, false });
    non (base, "famille-demi-cadence", { "eolien", { "i", "iv", "v" }, false });
    // Demi-cadence phrygienne (etape K) : iv (ou iv6) vers V en mineur, la suite finit sur ce V.
    oui (base, "famille-cadence-phrygienne", { "eolien", { "i", "iv", "V" } });
    oui (base, "famille-cadence-phrygienne", { "eolien", { "i", "iv6", "V" }, false });
    oui (base, "famille-cadence-phrygienne", { "eolien", { "i", "v", "iv6", "V" }, false }); // v iv6 V (Wikipedia)
    non (base, "famille-cadence-phrygienne", { "eolien", { "i", "iv64", "V" }, false });     // quarte et sixte
    non (base, "famille-cadence-phrygienne", { "eolien", { "iv", "V", "i" }, false });       // ne finit pas sur V
    non (base, "famille-cadence-phrygienne", { "ionien", { "I", "IV", "V" }, false });       // en majeur, IV majeur
    non (base, "famille-cadence-phrygienne", { "ionien", { "I", "iv", "V" }, false });       // iv emprunte, mode majeur
    oui (base, "famille-cadence-phrygienne", { "mineur-harmonique", { "i", "iv", "V" }, false });
    oui (base, "famille-cadence-phrygienne", { "fx-mineur-plus", { "i", "iv", "V" }, false });
    oui (base, "famille-cadence-phrygienne", { "eolien", { "i", "iv64", "iv", "V" }, false }); // iv juste avant V
    non (base, "famille-cadence-phrygienne", { "eolien", { "i", "iv", "iv64", "V" }, false }); // iv64 juste avant V
    oui (base, "famille-cadence-phrygienne", { "eolien", { "i", "iv", "V", "V7" }, false });   // V puis V7 : meme arrivee
    non (base, "famille-cadence-phrygienne", { "eolien", { "i", "iv", "v" }, false });       // v mineur
    non (base, "famille-demi-cadence", { "ionien", { "I", "IV", "V", "I" } });              // la boucle finit sur I
    oui (base, "famille-demi-cadence", { "ionien", { "V", "I", "IV", "V" }, false });

    // Cycle des quintes : trois fondamentales en quintes descendantes.
    oui (base, "famille-quintes", { "ionien", { "vi", "ii", "V", "I" }, false });
    oui (base, "famille-quintes", { "ionien", { "I", "vi", "ii", "V" } });                   // ii V I en boucle
    oui (base, "famille-quintes", { "ionien", { "III7", "VI7", "II7", "V7" }, false });      // ragtime
    non (base, "famille-quintes", { "ionien", { "I", "IV", "V" }, false }); // en boucle, V I IV descend par quintes
    non (base, "famille-quintes", { "ionien", { "ii", "V", "vi" }, false });

    // Dominante secondaire : V/x ecrit, ou majeur hors du mode qui va une quinte plus bas sur un degre du mode.
    oui (base, "famille-dominante-secondaire", { "ionien", { "I", "V7/ii", "ii", "V" } });
    oui (base, "famille-dominante-secondaire", { "ionien", { "I", "II", "V", "I" }, false }); // V/V
    oui (base, "famille-dominante-secondaire", { "ionien", { "I", "III", "vi" }, false });    // V/vi
    oui (base, "famille-dominante-secondaire", { "ionien", { "I", "#iv°", "V" }, false });    // vii°/V
    oui (base, "famille-dominante-secondaire", { "eolien", { "i", "II", "V", "i" }, false });  // V/V vers le V du mineur
    oui (base, "famille-dominante-secondaire", { "mixolydien", { "I", "II", "V", "I" }, false });
    non (base, "famille-dominante-secondaire", { "ionien", { "I", "IV", "V", "I" }, false });
    non (base, "famille-dominante-secondaire", { "ionien", { "I", "IV/IV", "I" }, false });   // applique, pas une dominante
    non (base, "famille-dominante-secondaire", { "ionien", { "I", "ii/V", "V", "I" }, false });
    non (base, "famille-dominante-secondaire", { "eolien", { "i", "iv", "V", "i" }, false }); // V du mineur vers la tonique
    non (base, "famille-dominante-secondaire", { "ionien", { "I", "bVII", "IV" }, false });  // bVII -> IV : emprunt, pas V/IV

    // Emprunt : accord hors du mode pris au mode parallele.
    oui (base, "famille-emprunt", { "ionien", { "I", "bVI", "bVII", "I" }, false });
    oui (base, "famille-emprunt", { "ionien", { "I", "iv", "I" }, false });
    oui (base, "famille-emprunt", { "eolien", { "i", "iv", "I" }, false });                  // tierce picarde
    non (base, "famille-emprunt", { "ionien", { "I", "IV", "V" } });
    non (base, "famille-emprunt", { "eolien", { "i", "iv", "V7" } });                        // V du mineur
    non (base, "famille-emprunt", { "ionien", { "I", "V7/ii", "ii" } });                     // V/x
    non (base, "famille-emprunt", { "ionien", { "I", "bII", "I" }, false });                 // napolitaine : pas du mineur naturel

    // Sans dominante : une tonique, ni V ni vii°.
    oui (base, "famille-sans-dominante", { "eolien", { "i", "bVI", "bIII", "bVII" } });
    oui (base, "famille-sans-dominante", { "mixolydien", { "I", "bVII", "IV" } });
    oui (base, "famille-sans-dominante", { "eolien", { "i", "iv", "v" } });
    non (base, "famille-sans-dominante", { "ionien", { "I", "V", "vi", "IV" } });
    non (base, "famille-sans-dominante", { "ionien", { "ii", "IV", "vi" } });                // pas de tonique
}

void cadre (const Base& base)
{
    // Plusieurs familles sur une progression.
    const auto m = masque (base, { "ionien", { "I", "V", "vi", "IV" } });
    verifier (porte (m, "famille-axe") && porte (m, "famille-cadence-rompue") && porte (m, "famille-cadence-plagale"),
              "familles : I V vi IV porte axe, rompue et plagale (" + nomsFamilles (m) + ")");
    // Un seul accord distinct, ou cases tenues fondues : aucune famille, ou la meme qu'un accord de moins.
    verifier (masque (base, { "ionien", { "I", "I", "I", "I" } }) == 0, "familles : un seul accord, aucune famille");
    verifier (masque (base, { "ionien", { "I", "V", "V", "vi", "IV" } }) == masque (base, { "ionien", { "I", "V", "vi", "IV" } }),
              "familles : une case tenue ne change rien");
    verifier (masque (base, { "ionien", { "I", "V", "vi", "IV", "I" } }) == masque (base, { "ionien", { "I", "V", "vi", "IV" } }),
              "familles : en boucle, un dernier egal au premier se fond avec lui");
    // V7/IV n'est pas une tonique (il est applique) : pas de cadence parfaite vers lui.
    verifier (! porte (masque (base, { "ionien", { "V", "V7/IV", "IV" }, false }), "famille-cadence-parfaite"),
              "familles : un accord applique n'est pas une tonique");
    // Renversement : meme fondamentale, meme famille.
    verifier (porte (masque (base, { "ionien", { "IV", "V6", "I" }, false }), "famille-cadence-parfaite"),
              "familles : V renverse reste V");
    // Filtre.
    const std::vector<std::uint32_t> masques { 1u << 3, 0, (1u << 3) | 1u, 1u };
    verifier (filtrerFamille (masques, 3) == std::vector<int> { 0, 2 }, "familles : filtre sur une famille");
    verifier (filtrerFamille (masques, -1).size() == 4 && filtrerFamille (masques, nbFamilles).size() == 4,
              "familles : filtre hors des bornes = toutes");
    verifier (nomsFamilles ((1u << familleDe ("famille-axe")) | (1u << familleDe ("famille-andalouse"))) == "andalouse, axe",
              "familles : noms dans l'ordre d'affichage");

    // Le catalogue : la liste des 186 progressions de 4 cases en triades (ionien) porte des familles, l'axe y est, et
    // le filtre garde exactement les lignes qui la portent. Meme demande, memes familles.
    Demande d;
    d.profil = "rock-pop-folk";
    d.mode = "ionien";
    d.cases = { "?", "?", "?", "?" };
    const auto cat = catalogue (base, d, 500);
    verifier (static_cast<bool> (cat) && cat.progressions.size() == 186, "familles : catalogue de reference");
    if (! cat)
        return;
    const auto* mode = base.mode (d.mode);
    const auto* s = base.systeme (mode->systeme);
    std::vector<std::uint32_t> ms;
    int axes = 0;
    bool axeVu = false;
    for (const auto& e : cat.progressions)
    {
        ms.push_back (famillesDe (*s, mode->degres, e.accords, d.boucle));
        if ((ms.back() & (1u << familleDe ("famille-axe"))) != 0)
            ++axes;
        axeVu = axeVu || e.cases == std::vector<std::string> { "I", "V", "vi", "IV" };
    }
    verifier (axeVu && axes >= 1, "familles : l'axe est dans le catalogue et reconnu");
    verifier (static_cast<int> (filtrerFamille (ms, familleDe ("famille-axe")).size()) == axes, "familles : filtre du catalogue");
    std::vector<std::uint32_t> encore;
    for (const auto& e : cat.progressions)
        encore.push_back (famillesDe (*s, mode->degres, e.accords, d.boucle));
    verifier (encore == ms, "familles : meme progression, memes familles");
    verifier (std::count (ms.begin(), ms.end(), 0u) < static_cast<long> (ms.size()), "familles : le catalogue n'est pas vide de familles");
}
} // namespace

void essaisFamilles (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    verifier (base.valide(), "familles : la base se charge");
    if (! base.valide())
        return;
    reglesDeLaBase (base);
    exemples (base);
    cadre (base);
}
