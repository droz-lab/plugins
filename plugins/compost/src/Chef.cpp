#include "Chef.h"
#include "compost/fx.h"
#include "compost/accordage.h"
#include "Savoir.h"

#include "compost/accords.h"
#include "compost/batterie.h"
#include "compost/grille.h"
#include "compost/groove.h"
#include "compost/lignes.h"
#include "compost/modulation.h"
#include "compost/motifs.h"
#include "compost/ornements.h"
#include "compost/ternaire.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <iterator>
#include <map>
#include <numeric>
#include <vector>

namespace compost_plugin
{
// Ordre de la base au 2026-12-02 (savoir/modes/). Ne jamais retirer ni reordonner : ajouter en fin de liste (l'etat
// garde le rang). Les automations de l'hote, elles, sont en valeur de 0 a 1 : un mode ajoute les decale (NOTES.md).
const char* const modesDuPlugin[] = {
    "ionien", "dorien", "phrygien", "lydien", "mixolydien", "eolien", "locrien",
    "mineur-harmonique", "locrien-becarre-6", "ionien-diese-5", "dorien-diese-4", "phrygien-dominant",
    "lydien-diese-2", "superlocrien-double-bemol-7",
    "mineur-melodique", "dorien-bemol-2", "lydien-augmente", "lydien-dominant", "mixolydien-bemol-6",
    "locrien-becarre-2", "altere",
    "pentatonique-majeure", "pentatonique-mineure", "union-pentatonique", "fx-mineur-plus"
};
const int nbModes = static_cast<int> (std::size (modesDuPlugin));

const char* const nomsDureesCase[nbDureesCase] = { "Comme la progression", "1/2 mesure", "1 mesure", "2 mesures", "4 mesures" };
int demiMesuresDe (int d) noexcept
{
    switch (d)
    {
        case 1: return 1;
        case 2: return 2;
        case 3: return 4;
        case 4: return 8;
        default: return 0;
    }
}

// Etape R (retour 3 de Fx, paliers/PALIER-4.md section 5) : chaque famille du plus sombre au plus lumineux, par l'ecart
// au majeur (somme des degres alteres par rapport au majeur, b = -1, # = +1), a egalite la tierce mineure d'abord.
// Diatoniques : Locrien, Phrygien, Eolien, Dorien, Mixolydien, Ionien, Lydien (Penn State, Bad Music Math, "The
// modes" ; Open Music Theory, en sens inverse). Affichage seulement : les valeurs du reglage ne bougent pas.
const EntreeModes ordreDesModes[] = {
    { "Modes diatoniques", nullptr },
    { nullptr, "locrien" }, { nullptr, "phrygien" }, { nullptr, "eolien" }, { nullptr, "dorien" },
    { nullptr, "mixolydien" }, { nullptr, "ionien" }, { nullptr, "lydien" },
    { "Fx", nullptr },
    { nullptr, "fx-mineur-plus" },
    { "Pentatoniques", nullptr },
    { nullptr, "pentatonique-mineure" }, { nullptr, "union-pentatonique" }, { nullptr, "pentatonique-majeure" },
    { "Mineur harmonique et ses modes", nullptr },
    { nullptr, "superlocrien-double-bemol-7" }, { nullptr, "locrien-becarre-6" }, { nullptr, "phrygien-dominant" },
    { nullptr, "mineur-harmonique" }, { nullptr, "dorien-diese-4" }, { nullptr, "ionien-diese-5" },
    { nullptr, "lydien-diese-2" },
    { "Mineur mélodique et ses modes", nullptr },
    { nullptr, "altere" }, { nullptr, "locrien-becarre-2" }, { nullptr, "dorien-bemol-2" }, { nullptr, "mixolydien-bemol-6" },
    { nullptr, "mineur-melodique" }, { nullptr, "lydien-dominant" }, { nullptr, "lydien-augmente" },
};
const int nbEntreesModes = static_cast<int> (std::size (ordreDesModes));

int rangDuMode (const std::string& id)
{
    for (int i = 0; i < nbModes; ++i)
        if (id == modesDuPlugin[i])
            return i;
    return -1;
}

const char* const stylesDuPlugin[] = { "classique-savante", "rock-pop-folk", "jazz-funk-hiphop", "electro", "perso" };
const int nbStyles = static_cast<int> (std::size (stylesDuPlugin));
const char* const stylesPeses[nbStylesPeses] = { "rock-pop-folk", "style-jazz", "style-blues", "style-latin",
                                                 "style-folk", "style-soul-funk", "style-classique",
                                                 // Etape K2 : Chordonomicon (licence non commerciale, tant que Compost est gratuit)
                                                 "style-electro", "style-hip-hop", "style-reggae", "style-metal", "style-punk" };
const char* const idsPoids[nbStylesPeses] = { "poids_pop_rock", "poids_jazz", "poids_blues", "poids_latin",
                                              "poids_folk", "poids_soul_funk", "poids_classique",
                                              "poids_electro", "poids_hip_hop", "poids_reggae", "poids_metal", "poids_punk" };

Poids poidsDuStyleAncien (int style) noexcept
{
    Poids p {};
    switch (style)
    {
        case 0: p[6] = 100; break;             // classique-savante -> Classique
        case 2: p[1] = 100; p[5] = 35; break;  // jazz-funk-hiphop -> Jazz, un peu de Soul et funk (menu "Un peu de")
        default: p[0] = 100; break;            // rock-pop-folk, electro, perso -> Pop rock
    }
    return p;
}

Poids proportions (const Poids& p) noexcept
{
    int somme = 0;
    for (int w : p)
        somme += std::max (0, w);
    Poids r {};
    for (size_t k = 0; k < r.size() && somme > 0; ++k)
        r[k] = (std::max (0, p[k]) * 10000 + somme / 2) / somme;
    return r;
}

Poids poidsEffectifs (const Poids& p) noexcept
{
    if (std::any_of (p.begin(), p.end(), [] (int w) { return w > 0; }))
        return p;
    Poids tous {};
    tous.fill (100);
    return tous;
}

juce::String accentuer (const std::string& nom)
{
    auto t = juce::String::fromUTF8 (nom.c_str());
    static const char* const paires[][2] = { { "Pre-refrain", "Pr\xc3\xa9-refrain" }, { "pre-refrain", "pr\xc3\xa9-refrain" },
                                             { "composee", "compos\xc3\xa9" "e" }, { "Montee", "Mont\xc3\xa9" "e" },
                                             { "montee", "mont\xc3\xa9" "e" }, { "Theme", "Th\xc3\xa8me" }, { "theme", "th\xc3\xa8me" } };
    for (const auto& p : paires)
        t = t.replace (p[0], juce::String::fromUTF8 (p[1]));
    return t;
}

int styleLePlusLourd (const Poids& p) noexcept
{
    int k = -1;
    for (int i = 0; i < nbStylesPeses; ++i)
        if (p[static_cast<size_t> (i)] > 0 && (k < 0 || p[static_cast<size_t> (i)] > p[static_cast<size_t> (k)]))
            k = i;
    return k;
}

// Ordre fige (rang = valeur du reglage "motif") : ajouter en fin de liste seulement.
const char* const motifsDuPlugin[] = {
    "motif-plaque", "motif-blanches", "motif-noires", "motif-croches", "motif-croches-rock", "motif-doubles",
    "motif-valse", "motif-skank-ska", "motif-skank-reggae", "motif-bubble", "motif-gallop", "motif-ghost", "motif-funk",
    "motif-clave-son-3-2", "motif-clave-son-2-3", "motif-clave-rumba-3-2", "motif-tresillo", "motif-habanera",
    "motif-pompe", "motif-charleston", "motif-bossa", "motif-stride", "motif-shuffle", "motif-arpege-montant",
    "motif-arpege-descendant", "motif-alberti",
    // Etape E (0.0.8) : ajoutes en fin de liste, l'ordre d'affichage vient des groupes de la base (ordreDesMotifs).
    "motif-folk", "motif-boom-chicka", "motif-train", "motif-house", "motif-dembow", "motif-cumbia", "motif-tumbao",
    "motif-montuno", "motif-rumba-flamenca", "motif-cloche-12-8", "motif-ternaire", "motif-valse-jazz", "motif-polka"
};
const int nbMotifs = static_cast<int> (std::size (motifsDuPlugin));

// Patrons de batterie (etape V) : ordre de savoir/batterie/patrons.json au 2026-12-03, remplissages exclus. Ordre fige
// (rang = valeur du reglage "batterie_patron") : ajouter en fin de liste seulement.
const char* const patronsDuPlugin[] = {
    "batterie-house-simple", "batterie-house", "batterie-techno-simple", "batterie-techno-roulante",
    "batterie-rock-simple", "batterie-rock", "batterie-funk", "batterie-boom-bap-simple", "batterie-boom-bap",
    "batterie-trap-simple", "batterie-trap", "batterie-dnb-simple", "batterie-dnb", "batterie-one-drop",
    "batterie-steppers-simple", "batterie-steppers", "batterie-dembow", "batterie-bossa", "batterie-shuffle", "batterie-jazz",
    // Etape AL (regle batterie-mesures) : les patrons hors 4/4.
    "batterie-valse", "batterie-rock-trois-temps", "batterie-six-huit", "batterie-six-huit-roulee", "batterie-blues-douze-huit",
    "batterie-douze-huit-triolets", "batterie-rock-cinq-temps", "batterie-cinq-temps-3-2", "batterie-sept-huit", "batterie-sept-huit-3-2-2",
    // Styles prioritaires de Fx (30/12).
    "batterie-psytrance", "batterie-disco", "batterie-synthwave", "batterie-cloud",
    // Variantes par genre (02/01/2027).
    "batterie-groovy-claque", "batterie-groovy-balancee", "batterie-groovy-tribale",
    "batterie-tekno-nue", "batterie-tekno-mentale", "batterie-tekno-tribe"
};
const int nbPatrons = static_cast<int> (std::size (patronsDuPlugin));
// Noms courts (les titres de la base sont des phrases ; deux commencent par "Rock"). Le simple d'un style d'abord, puis
// le patron de la source nommee ; hors 4/4, la mesure dans le nom.
const char* const nomsPatrons[] = {
    "House simple", "House (NI)", "Techno simple", "Techno roulante", "Rock simple", "Rock (NI)", "Funk (NI)",
    "Boom bap simple", "Hip-hop (NI)", "Trap simple", "Trap (NI)", "Drum and bass two-step", "Drum and bass (NI)",
    "Reggae one drop", "Reggae steppers simple", "Reggae steppers", "Dembow", "Bossa nova", "Blues shuffle", "Jazz swing",
    "Valse 3/4", "Rock 3/4", "Ballade 6/8", "Ballade 6/8 balancée", "Slow blues 12/8", "Triolets 12/8", "Rock 5/4",
    "Jazz 5/4 (3 + 2)", "Rock 7/8", "Rock 7/8 (3 + 2 + 2)",
    "Psytrance", "Disco", "Synthwave", "Cloud rap",
    "Groovy sans caisse", "Groovy balancée", "Groovy tribale", "Tekno nue", "Tekno mentale", "Tribe roulante"
};
static_assert (std::size (nomsPatrons) == std::size (patronsDuPlugin));
static_assert (std::size (patronsDuPlugin) > static_cast<size_t> (patronDefaut));

std::string phraseDuRole (const compost::Base& base, int numero, const char* role)
{
    const auto* p = numero > 0 ? base.phraseDeNumero (numero) : nullptr;
    return p != nullptr && p->role == role ? p->id : std::string {};
}

bool mesureAQuatreTemps (const Reglages& r) noexcept
{
    const double mesure = std::isfinite (r.mesureNoires) && r.mesureNoires > 0.0 ? r.mesureNoires : 4.0;
    return std::abs (mesure - 4.0) < 1.0e-6 && tempsGrilleHote (mesure, r.mesureNum, r.mesureDen) == 4;
}

std::vector<EntreeMotifs> ordreDesPatrons (const compost::Base& base)
{
    // Les styles dans l'ordre de leur premier patron (compost::stylesBatterie), sous leur nom ; dans un style, du plus
    // simple au plus dense (compost::patronsDuStyle, regle batterie-densite). Un patron de la base absent de la liste
    // figee n'est pas propose (il n'a pas de rang).
    std::vector<EntreeMotifs> menu;
    const auto rangDe = [] (const std::string& id)
    {
        for (int r = 0; r < nbPatrons; ++r)
            if (id == patronsDuPlugin[r])
                return r;
        return -1;
    };
    static const std::map<std::string, std::string> noms {
        { "house", "House" }, { "techno", "Techno" }, { "rock", "Rock" }, { "funk", "Funk" }, { "boom-bap", "Boom bap" },
        { "trap", "Trap" }, { "drum-and-bass", "Drum and bass" }, { "reggae", "Reggae" }, { "dembow", "Dembow" },
        { "bossa", "Bossa nova" }, { "shuffle", "Shuffle" }, { "jazz", "Jazz" },
        { "valse", "Valse" }, { "ballade", "Ballade" }, { "blues", "Blues" }, // etape AL
        { "psytrance", "Psytrance" }, { "disco", "Disco" }, { "synthwave", "Synthwave" },
        { "psy-groovy", "Psy groovy" }, { "tekno", "Tekno" }
    };
    for (const auto& style : compost::stylesBatterie (base))
    {
        std::vector<int> rangs;
        for (const auto* p : compost::patronsDuStyle (base, style))
            if (const int r = rangDe (p->id); r >= 0)
                rangs.push_back (r);
        if (rangs.empty())
            continue;
        const auto it = noms.find (style);
        menu.push_back ({ it != noms.end() ? it->second : style, -1 });
        for (const int r : rangs)
            menu.push_back ({ {}, r });
    }
    return menu;
}

std::vector<int> echelleDesPatrons (const compost::Base& base)
{
    // Dans l'ordre du menu (par style, du simple au dense), puis tries par densite : a egalite, l'ordre du menu reste.
    std::vector<std::pair<double, int>> tous;
    for (const auto& style : compost::stylesBatterie (base))
        for (const auto* p : compost::patronsDuStyle (base, style))
            for (int r = 0; r < nbPatrons; ++r)
                if (p->id == patronsDuPlugin[r])
                    tous.push_back ({ compost::attaquesParMesure (*p) / p->noiresMesure(), r }); // etape AL : par noire (toutes mesures)
    std::stable_sort (tous.begin(), tous.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<int> rangs;
    for (const auto& x : tous)
        rangs.push_back (x.second);
    return rangs;
}

// Etape YB : menu des jeux de basse par familles (rangs = valeurs de "basse_jeu", soit compost::JeuBasse sauf le 0).
std::vector<EntreeMotifs> ordreDesJeuxBasse()
{
    static const std::pair<const char*, std::vector<int>> groupes[] = {
        { "Avec les accords", { 0 } },
        { "Notes longues", { 1, 8 } },                  // tenue, pedale
        { "Pulsation", { 2, 7, 6, 4 } },                // pulsee, contretemps, croches, octaves
        { "Alternances et arpèges", { 3, 9, 10 } },     // fondamentale-quinte, 1-5-8, 1-3-5
        { "Styles", { 11, 12, 13, 14, 15 } },           // poussee, reggae, tumbao, funk, shuffle
        // Etape AG (question 7 de Fx) : les jeux ajoutes, par familles d'ecoute.
        { "Électro", { 16, 17, 26, 22, 23 } },          // roulante, psytrance, deux doubles, drum and bass, hip-hop
        { "Rock et funk", { 18, 19, 20 } },             // pointee, galop, slap
        { "Reggae, latin, afro", { 21, 24, 25 } },      // dub, bossa, afrobeat
        { "Ligne", { 5 } }                              // marchante
    };
    std::vector<EntreeMotifs> menu;
    for (const auto& [intitule, rangs] : groupes)
    {
        menu.push_back ({ intitule, -1 });
        for (int r : rangs)
            menu.push_back ({ {}, r });
    }
    return menu;
}

// Etape YB : du plus simple au plus dense (attaques par mesure de 4 temps : suivre le motif, pedale et tenue 1, tumbao 2,
// poussee 3, puis 4 : pulsee, fondamentale-quinte, 1-5-8, 1-3-5, contretemps, reggae, marchante ; funk 5 ; 8 : octaves,
// croches, shuffle) ; a egalite, les plus statiques d'abord.
std::vector<int> echelleDesJeuxBasse()
{
    // Etape AG : drum and bass 2, dub et hip-hop 3, bossa 4, pointee 5, afrobeat 6, deux doubles 8, slap 9, galop et psytrance 12,
    // roulante 16 (mesures de recettes/ecoute/mesures-ag.md).
    return { 0, 8, 1, 13, 22, 11, 21, 23, 2, 3, 9, 10, 7, 12, 5, 24, 14, 18, 25, 4, 6, 15, 26, 20, 19, 17, 16 };
}

// Vitesses d'arpege (etape N) : les noms que la recette accepte (roles.arpege.vitesse), de la plus lente a la plus
// rapide par valeur de base ; ordre fige (le rang est la valeur du reglage "arpege_vitesse"). Pas de 1/32 pointee : le
// moteur la refuse (non ecrivable sur la grille de la partition).
const char* const vitessesArpege[] = { "1/4", "1/4.", "1/4t", "1/8", "1/8.", "1/8t", "1/16", "1/16.", "1/16t", "1/32", "1/32t" };
const int nbVitessesArpege = static_cast<int> (std::size (vitessesArpege));
static_assert (std::size (vitessesArpege) > static_cast<size_t> (vitesseArpegeDefaut));

std::vector<EntreeMotifs> ordreDesMotifs (const compost::Base& base)
{
    // Les groupes dans l'ordre de la base (regles "groupe-motif-..."), l'intitule = le titre jusqu'aux deux-points ;
    // dans un groupe, du plus simple au plus dense (attaques par mesure), puis dans l'ordre fige.
    std::vector<EntreeMotifs> menu;
    std::vector<bool> places (static_cast<size_t> (nbMotifs), false);
    const auto ranger = [&] (const std::string& intitule, std::vector<int> rangs)
    {
        if (rangs.empty())
            return;
        std::stable_sort (rangs.begin(), rangs.end(), [&] (int a, int b)
                          { return compost::attaquesParMesure (*base.motif (motifsDuPlugin[a]))
                                   < compost::attaquesParMesure (*base.motif (motifsDuPlugin[b])); });
        menu.push_back ({ intitule, -1 });
        for (const int r : rangs)
        {
            menu.push_back ({ {}, r });
            places[static_cast<size_t> (r)] = true;
        }
    };
    for (const auto& regle : base.regles)
    {
        if (regle.id.rfind ("groupe-motif-", 0) != 0)
            continue;
        std::vector<int> rangs;
        for (int r = 0; r < nbMotifs; ++r)
            if (const auto* m = base.motif (motifsDuPlugin[r]); m != nullptr && m->groupe == regle.id)
                rangs.push_back (r);
        const auto deuxPoints = regle.titre.find (':');
        auto intitule = regle.titre.substr (0, deuxPoints);
        while (! intitule.empty() && intitule.back() == ' ')
            intitule.pop_back();
        ranger (intitule, std::move (rangs));
    }
    // Filet : un motif sans groupe (base abimee) reste proposable, sous "Autres".
    std::vector<int> restes;
    for (int r = 0; r < nbMotifs; ++r)
        if (! places[static_cast<size_t> (r)] && base.motif (motifsDuPlugin[r]) != nullptr)
            restes.push_back (r);
    ranger ("Autres", std::move (restes));
    return menu;
}

std::vector<int> echelleDesMotifs (const compost::Base& base)
{
    std::vector<int> rangs;
    for (const auto& entree : ordreDesMotifs (base))
        if (entree.rang >= 0)
            rangs.push_back (entree.rang);
    std::stable_sort (rangs.begin(), rangs.end(), [&] (int a, int b)
                      { return compost::attaquesParMesure (*base.motif (motifsDuPlugin[a]))
                               < compost::attaquesParMesure (*base.motif (motifsDuPlugin[b])); });
    return rangs;
}

bool ecrireMotif (const compost::Base& base, int motif, Table& t, std::string& erreur)
{
    const auto* m = motif >= 0 && motif < nbMotifs ? base.motif (motifsDuPlugin[motif]) : nullptr;
    if (m == nullptr)
    {
        erreur = "motif absent de la base";
        return false;
    }
    const auto c = compost::compiler (*m);
    if (c.frappes.empty() || c.frappes.size() > static_cast<size_t> (frappesMax))
    {
        erreur = "motif hors des bornes de la table";
        return false;
    }
    t.motif = motif;
    t.nbFrappes = static_cast<int> (c.frappes.size());
    for (int i = 0; i < frappesMax; ++i)
        t.frappes[i] = i < t.nbFrappes ? FrappeTable { c.frappes[static_cast<size_t> (i)].debut, c.frappes[static_cast<size_t> (i)].fin,
                                                       c.frappes[static_cast<size_t> (i)].voix, c.frappes[static_cast<size_t> (i)].force }
                                       : FrappeTable {};
    t.noiresMotif = c.noires;
    t.basseTenue = c.basseTenue;
    return true;
}

void completerMotif (Table& t) noexcept
{
    // Table diffusee abimee : bornes remises (aucune boucle sans fin sur le fil audio).
    if (! (t.noiresMotif >= 1.0e-3))
        t.noiresMotif = 0.0;
    t.nbFrappes = std::clamp (t.nbFrappes, 0, frappesMax);
    for (auto& f : t.frappes)
    {
        f.debut = std::isfinite (f.debut) ? std::clamp (f.debut, 0.0, 1.0) : 0.0;
        f.fin = std::isfinite (f.fin) ? std::clamp (f.fin, f.debut, 1.0) : 1.0;
    }
    // Etape Y : les motifs propres aux cases, bornes de meme ; un motif sans frappe joue le plaque.
    t.nbAutres = std::clamp (t.nbAutres, 0, accordsMax);
    for (auto& m : t.autres)
    {
        if (! (m.noiresMotif >= 1.0e-3))
            m.noiresMotif = 0.0;
        m.nbFrappes = std::clamp (m.nbFrappes, 0, frappesMax);
        for (auto& f : m.frappes)
        {
            f.debut = std::isfinite (f.debut) ? std::clamp (f.debut, 0.0, 1.0) : 0.0;
            f.fin = std::isfinite (f.fin) ? std::clamp (f.fin, f.debut, 1.0) : 1.0;
        }
        if (m.nbFrappes == 0)
        {
            m.nbFrappes = 1;
            m.frappes[0] = { 0.0, 1.0, compost::voixToutes, compost::forceAttaque };
            m.noiresMotif = 0.0;
            m.basseTenue = false;
        }
    }
    if (t.nbFrappes > 0)
        return;
    t.nbFrappes = 1;
    t.frappes[0] = { 0.0, 1.0, compost::voixToutes, compost::forceAttaque };
    t.noiresMotif = 0.0;
    t.basseTenue = false;
}

namespace
{
compost::MotifCompile compileDe (const MotifVu& m)
{
    compost::MotifCompile c;
    for (int i = 0; i < m.n; ++i)
        c.frappes.push_back ({ m.frappes[i].debut, m.frappes[i].fin, m.frappes[i].voix, m.frappes[i].force });
    c.noires = m.noires;
    c.basseTenue = m.basseTenue;
    return c;
}
} // namespace

compost::MotifCompile motifDe (const Table& table)
{
    auto t = table;
    completerMotif (t);
    compost::MotifCompile c;
    for (int i = 0; i < t.nbFrappes && i < frappesMax; ++i)
        c.frappes.push_back ({ t.frappes[i].debut, t.frappes[i].fin, t.frappes[i].voix, t.frappes[i].force });
    c.noires = t.noiresMotif;
    c.basseTenue = t.basseTenue;
    return c;
}

double noiresParCase (const Table& t, double mesureNoires) noexcept
{
    const int apm = std::clamp (t.accordsParMesure, 1, 2), mpa = std::clamp (t.mesuresParAccord, 1, 4);
    return mesureNoires * mpa / apm;
}

namespace
{
// Les accords d'un cycle de la table pour compost::rythmerAccords (etape Y), sur "cycles" tours ; "motifs" garde les
// motifs compiles qu'ils pointent. Etape AF : une voix de sansVoix recoit une hauteur hors de 0 a 127 (une par voix :
// jamais confondue avec une autre note, jamais tenue), retiree ensuite.
std::vector<compost::AccordRythme> accordsDeTable (const Table& t, double mesureNoires, int cycles, std::vector<compost::MotifCompile>& motifs,
                                                   bool masquer)
{
    const int cases = std::clamp (t.cases, 0, casesMax);
    const double l = noiresParCase (t, mesureNoires);
    motifs.clear();
    motifs.push_back (motifDe (t));
    for (int j = 0; j < t.nbAutres; ++j)
    {
        const auto& m = t.autres[j];
        motifs.push_back (compileDe ({ m.frappes, m.nbFrappes, m.noiresMotif, m.basseTenue }));
    }
    std::vector<compost::AccordRythme> accords;
    for (int k = 0; k < cycles; ++k)
        for (int c = 0; c < cases; ++c)
        {
            if (suiteDe (t, c) > 0)
                continue; // la suite d'un accord commence avant
            const int j = std::clamp (static_cast<int> (t.motifDe[c]), 0, t.nbAutres);
            const int n = std::min (longueurDe (t, c), cases - c);
            std::vector<int> h (std::begin (t.hauteurs[c]), std::end (t.hauteurs[c]));
            if (masquer)
                for (int v = 0; v < voixTable; ++v)
                    if ((t.sansVoix[c] & (1u << v)) != 0)
                        h[static_cast<size_t> (v)] = -1000 - v;
            accords.push_back ({ &motifs[static_cast<size_t> (j)], std::move (h), (static_cast<double> (k) * cases + c) * l, n * l });
        }
    return accords;
}
}

std::vector<compost::NoteRythmee> notesDuRole (const Table& table, std::uint32_t voix, bool tenir, double mesureNoires, int cycles)
{
    // Etape Y : chaque accord avec sa duree (ses cases) et son motif, lu depuis son debut. Une table d'avant (une case
    // par accord, un seul motif) donne les memes notes que compost::rythmer.
    auto t = table;
    completerMotif (t);
    std::vector<compost::MotifCompile> motifs;
    const auto accords = accordsDeTable (t, mesureNoires, cycles, motifs, true);
    auto notes = compost::rythmerAccords (accords, tenir, voix);
    // Etape DB (regle fx-coupure) : les accords se taisent pendant la mesure coupee de chaque tour, comme a la lecture.
    if (aCoupure (t) && t.cases > 0)
    {
        const double l = noiresParCase (t, mesureNoires), cycle = t.cases * l;
        for (int k = 0; k < cycles; ++k)
        {
            const double d = k * cycle + t.coupureDebut * l, f = k * cycle + t.coupureFin * l;
            for (auto& n : notes)
                if (n.debut < d - 1.0e-9 && n.fin > d)
                    n.fin = d;
            notes.erase (std::remove_if (notes.begin(), notes.end(), [d, f] (const compost::NoteRythmee& n) { return n.debut >= d - compost::margeCoupureFx && n.debut < f - 1.0e-9; }),
                         notes.end());
        }
    }
    // Etape AF : les voix laissees a la ligne des ornements se retirent, la ligne s'ajoute (aux voix du haut). Comme la
    // lecture : les frappes sans ces voix, la ligne sur le canal des accords.
    const bool orne = t.nbOrnements > 0 || std::any_of (std::begin (t.sansVoix), std::end (t.sansVoix), [] (std::uint8_t m) { return m != 0; });
    if (! orne)
        return notes;
    notes.erase (std::remove_if (notes.begin(), notes.end(), [] (const compost::NoteRythmee& n) { return n.hauteur < 0; }), notes.end());
    if ((voix & (1u << (voixTable - 1))) != 0)
    {
        for (const auto& n : notesDeLigne (t, partieOrnements, mesureNoires, cycles))
        {
            auto x = n;
            x.voix = voixTable - 1;
            notes.push_back (x);
        }
        std::stable_sort (notes.begin(), notes.end(), [] (const compost::NoteRythmee& a, const compost::NoteRythmee& b)
                          { return a.debut < b.debut - 1.0e-9 || (a.debut <= b.debut + 1.0e-9 && a.voix < b.voix); });
    }
    return notes;
}

bool ecrireOrnements (const compost::Base& base, const Reglages& r, Table& t, std::string& erreur)
{
    std::fill (std::begin (t.sansVoix), std::end (t.sansVoix), std::uint8_t { 0 });
    t.nbOrnements = 0;
    if (r.ornements <= 0 || t.cases <= 0 || r.gamme < 0 || r.gamme >= nbModes)
        return true;
    const auto* mode = base.mode (modesDuPlugin[r.gamme]);
    const auto* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (s == nullptr || s->periode != 12 || mode->gamme.periode != 12)
        return true; // pas de gamme en douze pas : pas d'ornement (comme l'orthographe)
    std::vector<int> gamme;
    for (int x : mode->gamme.classes())
        gamme.push_back (((x + r.tonique) % 12 + 12) % 12);
    auto tc = t;
    completerMotif (tc);
    const double mesure = t.mesureLignes > 0.0 ? t.mesureLignes : r.mesureNoires;
    const double l = noiresParCase (tc, mesure);
    if (! (l > 1.0e-9))
        return true;
    std::vector<compost::MotifCompile> motifs;
    const auto accords = accordsDeTable (tc, mesure, 1, motifs, false);
    const std::uint32_t haut = ((1u << voixTable) - 1u) & ~1u;
    compost::ReglagesOrnements ro;
    ro.type = static_cast<compost::TypeOrnement> (std::clamp (r.ornementType, 0, nbTypesOrnement - 1));
    ro.quantite = std::clamp (r.ornements, 0, 100) / 100.0;
    ro.graine = static_cast<std::uint64_t> (std::max (0, r.graine));
    const auto ornes = compost::orner (compost::rythmerAccords (accords, false, haut), accords, gamme, ro);
    if (ornes.ornements.empty())
        return true;
    // Les cases de chaque accord dont la voix du haut change : elle passe a la ligne.
    std::vector<int> premiereCase;
    for (int c = 0; c < tc.cases; ++c)
        if (suiteDe (tc, c) == 0)
            premiereCase.push_back (c);
    const auto accordDe = [&] (double debut)
    {
        int ia = -1;
        for (size_t i = 0; i < accords.size(); ++i)
            if (debut >= accords[i].debut - 1.0e-6)
                ia = static_cast<int> (i);
        return ia;
    };
    for (size_t i = 0; i < accords.size() && i < premiereCase.size(); ++i)
        if (ornes.dessusChange[i])
        {
            const int c0 = premiereCase[i];
            for (int c = c0; c < std::min (tc.cases, c0 + std::max (1, longueurDe (tc, c0))); ++c)
                t.sansVoix[c] = static_cast<std::uint8_t> (1u << (voixTable - 1));
        }
    int n = 0;
    for (const auto& note : ornes.notes)
    {
        const int ia = accordDe (note.debut);
        const bool dessus = note.voix == voixTable - 1 && ia >= 0 && ornes.dessusChange[static_cast<size_t> (ia)];
        if (! dessus && note.voix != ornes.voixAjoutee)
            continue;
        if (n >= notesLigneMax)
        {
            t.nbOrnements = 0;
            std::fill (std::begin (t.sansVoix), std::end (t.sansVoix), std::uint8_t { 0 });
            erreur = "ornements d'accords : plus de " + std::to_string (notesLigneMax) + " notes, refuses";
            return false;
        }
        auto& x = t.ornements[n++];
        x = {};
        x.debut = static_cast<float> (note.debut / l);
        x.fin = static_cast<float> (note.fin / l);
        x.hauteur = static_cast<std::uint8_t> (std::clamp (note.hauteur, 0, 127));
        x.force = static_cast<std::uint8_t> (std::clamp (note.force, 1, 255));
    }
    t.nbOrnements = n;
    return true;
}

std::vector<compost::NoteRythmee> notesDeLigne (const Table& t, int partie, double mesureNoires, int cycles)
{
    std::vector<compost::NoteRythmee> notes;
    int n = 0;
    const NoteLigne* ligne = ligneDe (t, partie, n);
    if (n == 0 || t.cases <= 0)
        return notes;
    // Comme la lecture : dates en cases remises sur la duree de la case de l'hote.
    const double l = noiresParCase (t, mesureNoires), cycle = t.cases * l;
    for (int k = 0; k < cycles; ++k)
        for (int i = 0; i < n; ++i)
            if (ligne[i].debut * l < cycle - 1.0e-9 && ! (partie == partieFx && relanceFxMuette (t, ligne[i].hauteur, k)))
                notes.push_back ({ k * cycle + ligne[i].debut * l, k * cycle + std::min (ligne[i].fin * l, cycle), 0, ligne[i].hauteur, ligne[i].force });
    return notes;
}

namespace
{
std::string chaineJson (const std::string& s)
{
    std::string r = "\"";
    for (const char c : s)
    {
        if (c == '"' || c == '\\')
            r += '\\';
        r += c;
    }
    return r + "\"";
}

// Centiemes ecrits sans passer par printf : le separateur decimal ne depend pas de la langue de l'hote.
std::string centiemes (int c)
{
    c = std::clamp (c, 0, 100);
    if (c == 100)
        return "1";
    return std::string ("0.") + static_cast<char> ('0' + c / 10) + static_cast<char> ('0' + c % 10);
}
} // namespace

namespace
{
// Etape AI : pour chaque gamme du plugin et chaque ton voisin, (decalage de la tonique, rang de la gamme), -1 si rien.
struct TonsDuPlugin
{
    std::array<std::array<std::pair<int, int>, nbTonalites>, 32> t {};
    TonsDuPlugin()
    {
        static_assert (32 >= 25);
        const auto& base = baseEmbarquee();
        for (auto& ligne : t)
            ligne.fill ({ 0, -1 });
        for (int g = 0; g < nbModes && g < 32; ++g)
            for (int k = tonalitePrincipale; k < nbTonalites; ++k)
            {
                const auto v = static_cast<compost::TonVoisin> (k - tonalitePrincipale);
                const auto ton = compost::tonDe (base, compost::Tonalite { 0, modesDuPlugin[g] }, v);
                if (! ton)
                    continue;
                for (int h = 0; h < nbModes; ++h)
                    if (ton->mode == modesDuPlugin[h])
                        t[static_cast<size_t> (g)][static_cast<size_t> (k)] = { ton->classe, h };
            }
    }
};
const TonsDuPlugin& tonsDuPlugin()
{
    static const TonsDuPlugin t;
    return t;
}
}

bool tonaliteDeLaPartie (int toniquePrincipale, int gammePrincipale, int tonalite, int& tonique, int& gamme) noexcept
{
    if (tonalite <= tonaliteReglee || tonalite >= nbTonalites || toniquePrincipale < 0 || toniquePrincipale > 11
        || gammePrincipale < 0 || gammePrincipale >= nbModes)
        return false;
    const auto [pas, h] = tonsDuPlugin().t[static_cast<size_t> (gammePrincipale)][static_cast<size_t> (tonalite)];
    if (h < 0)
        return false;
    tonique = (toniquePrincipale + pas) % 12;
    gamme = h;
    return true;
}

void appliquerTonalite (Reglages& r) noexcept
{
    int t = 0, g = 0;
    if (tonaliteDeLaPartie (r.toniquePrincipale, r.gammePrincipale, r.tonalite, t, g))
    {
        r.tonique = t;
        r.gamme = g;
    }
}

bool partieModule (const Reglages& r) noexcept
{
    int t = 0, g = 0;
    return r.tonalite > tonalitePrincipale && tonaliteDeLaPartie (r.toniquePrincipale, r.gammePrincipale, r.tonalite, t, g)
           && (t != r.toniquePrincipale || g != r.gammePrincipale);
}

std::string Reglages::chiffrage (int i) const
{
    if (! imposee (i))
        return {};
    const auto& c = cases[static_cast<size_t> (i)];
    return std::string (c.data(), ::strnlen (c.data(), c.size()));
}

void saisir (CaseSaisie& c, const std::string& texte) noexcept
{
    c.fill (0);
    for (const char car : texte)
        if (static_cast<unsigned char> (car) < 0x20 || car == 0x7F)
            return; // caractere de controle (etat modifie a la main) : case libre, la recette resterait illisible
    size_t n = std::min (texte.size(), c.size() - 1);
    while (n > 0 && n < texte.size() && (static_cast<unsigned char> (texte[n]) & 0xC0) == 0x80)
        --n; // pas de caractere UTF-8 coupe en deux
    std::memcpy (c.data(), texte.data(), n);
}

std::string recetteDe (const compost::Base& base, const Reglages& r, std::string& erreur)
{
    if (! base.valide())
    {
        erreur = "base de connaissances illisible";
        return {};
    }
    if (r.gamme < 0 || r.gamme >= nbModes || r.style < 0 || r.style >= nbStyles || r.tonique < 0 || r.tonique > 11
        || r.accords < 2 || r.accords > 8 || (r.sons != 3 && r.sons != 4) || (r.accordsParMesure != 1 && r.accordsParMesure != 2)
        || (r.mesuresParAccord != 1 && r.mesuresParAccord != 2 && r.mesuresParAccord != 4) || (r.mesuresParAccord > 1 && r.accordsParMesure != 1)
        || r.gateAccords < 10 || r.gateAccords > 100 || r.ornementType < 0 || r.ornementType >= nbTypesOrnement
        || r.ornements < 0 || r.ornements > 100
        || r.batterieSwing < 0 || r.batterieSwing > 100 || r.batterieFantomes < 0 || r.batterieFantomes > 100
        || r.batterieOuverture < 0 || r.batterieOuverture > 100
        || r.groove < 0 || r.groove >= nbGrooves || r.melodieAccents < 0 || r.melodieAccents >= nbAccentsMelodie
        || r.tonalite < 0 || r.tonalite >= nbTonalites || r.passage < 0 || r.passage >= nbPassages
        || std::any_of (r.parCase.duree.begin(), r.parCase.duree.end(), [] (int d) { return d < 0 || d >= nbDureesCase; })
        || std::any_of (r.parCase.motif.begin(), r.parCase.motif.end(), [] (int m) { return m < 0 || m > nbMotifs; })
        || r.motif < 0 || r.motif >= nbMotifs
        || r.graine < 0 || r.surprise < 0 || r.surprise > 100
        || std::any_of (r.poids.begin(), r.poids.end(), [] (int w) { return w < 0 || w > 100; }))
    {
        erreur = "reglage hors bornes";
        return {};
    }
    const int lourd = styleLePlusLourd (r.poids);
    if (! r.styleAncien && lourd < 0)
    {
        erreur = "tous les poids de style sont nuls : monter au moins un style";
        return {};
    }
    const auto* mode = base.mode (modesDuPlugin[r.gamme]);
    const auto* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (mode == nullptr || systeme == nullptr)
    {
        erreur = std::string ("mode absent de la base : ") + modesDuPlugin[r.gamme];
        return {};
    }
    const auto tonique = compost::toniqueSimple (*systeme, *mode, r.tonique);
    if (! tonique)
    {
        erreur = "tonique sans ecriture dans ce mode";
        return {};
    }

    // Une section : le cycle de N accords. Deux accords par mesure et N impair : le cycle se joue deux fois sur N mesures.
    const int mesures = r.accordsParMesure == 2 && r.accords % 2 == 0 ? r.accords / 2 : r.accords;
    std::string j;
    j += "{\n";
    j += "  \"recette\": 1,\n";
    j += "  \"titre\": \"Compost chef\",\n";
    j += "  \"tonique\": " + chaineJson (systeme->nomNote (*tonique)) + ",\n";
    j += "  \"mode\": " + chaineJson (modesDuPlugin[r.gamme]) + ",\n";
    // Les styles peses (etape H) ; un etat d'avant le rang se recalcule avec le profil de son reglage "style".
    if (r.styleAncien)
        j += "  \"style\": " + chaineJson (stylesDuPlugin[r.style]) + ",\n";
    else
    {
        j += "  \"style\": " + chaineJson (stylesPeses[lourd]) + ",\n";
        j += "  \"styles\": {";
        bool premier = true;
        for (int k = 0; k < nbStylesPeses; ++k)
            if (r.poids[static_cast<size_t> (k)] > 0)
            {
                j += std::string (premier ? " " : ", ") + chaineJson (stylesPeses[k]) + ": " + centiemes (r.poids[static_cast<size_t> (k)]);
                premier = false;
            }
        j += " },\n";
    }
    j += "  \"tempo\": 120,\n";
    // Etape AE : la courbe de tension et le profil de la partie (Sans, ou un etat d'avant le rang : comme avant).
    const bool tension = ! r.styleAncien && r.energie != energieSans;
    if (tension)
        j += "  \"tension\": true,\n";
    if (r.ternaire) // etape AG : la ligne de commande le pose sur son export MIDI
        j += "  \"ternaire\": true,\n";
    if (r.groove > 0) // etape AH : la ligne de commande le pose sur son export MIDI (les accents demandent des roles)
        j += std::string ("  \"groove\": \"") + compost::nomGroove (static_cast<compost::Groove> (std::clamp (r.groove, 0, nbGrooves - 1))) + "\",\n";
    j += "  \"graine\": " + std::to_string (r.graine) + ",\n";
    j += "  \"mesure\": \"4/4\",\n";
    j += "  \"harmonie\": { \"sons\": " + std::to_string (r.sons) + ", \"accords_par_mesure\": " + std::to_string (r.accordsParMesure)
         + ", \"depart_tonique\": true, \"boucle\": true"
         // Etape AD : rien = le rythme harmonique du style ; sinon un accord nouveau par case, ou des reprises en debut
         // de phrase (repetition proche de celle du pop rock, SUPPOSE pour les autres styles).
         + (r.styleAncien ? std::string (", \"cadence\": 0, \"repetition\": 0") // l'etat d'avant le rang : le calcul d'avant
            : r.rythmeHarmonique == 1 ? std::string (", \"repetition\": 0")
                                    : r.rythmeHarmonique == 2 ? std::string (", \"repetition\": 0.35, \"acceleration\": 1") : std::string())
         + (r.motif > 0 ? std::string (", \"motif\": ") + chaineJson (motifsDuPlugin[r.motif]) : std::string())
         // Etape AF : les ornements d'accords (la ligne de commande les pose sur son export ; le plugin, sur sa table).
         + (r.ornements > 0 ? std::string (", \"ornements\": { \"type\": \"")
                                  + compost::nomOrnement (static_cast<compost::TypeOrnement> (std::clamp (r.ornementType, 0, nbTypesOrnement - 1)))
                                  + "\", \"quantite\": " + centiemes (r.ornements) + " }"
                            : std::string())
         + " },\n";
    j += "  \"sections\": [\n";
    // La progression choisie (etape G) : ses accords, imposes a toutes les cases. Sinon les cases saisies (etape 4) :
    // une liste, "?" pour une case libre. Sans case imposee, "auto" : la recette d'avant.
    const bool choisie = r.choix.rempli && ! r.choix.heritage;
    bool saisie = choisie;
    for (int i = 0; i < r.accords; ++i)
        saisie = saisie || r.imposee (i);
    std::string progression;
    if (saisie)
    {
        progression = "[";
        for (int i = 0; i < r.accords; ++i)
        {
            const auto accord = choisie ? accordDuChoix (r.choix, i) : r.chiffrage (i);
            progression += (i > 0 ? ", " : "") + (accord.empty() ? std::string ("\"?\"") : chaineJson (accord));
        }
        progression += "]";
    }
    else
        progression = "\"auto\", \"accords\": " + std::to_string (r.accords);
    std::string partie;
    if (tension)
    {
        const auto& connues = compost::partiesConnues();
        partie = ", \"partie\": " + chaineJson (connues[static_cast<size_t> (std::clamp (r.partie, 0, static_cast<int> (connues.size()) - 1))].first);
        if (const double e = energieDuReglage (r.energie); e >= 0.0)
            partie += ", \"energie\": " + centiemes (static_cast<int> (std::lround (e * 100.0)));
    }
    // Etape AI : la partie vient du ton principal (un ton voisin) : pivot, dominante ou directe, retour (regles modulation-*).
    std::string modulation;
    if (partieModule (r))
        if (const auto* mp = base.mode (modesDuPlugin[r.gammePrincipale]))
            if (const auto tp = compost::toniqueSimple (*systeme, *mp, r.toniquePrincipale))
            {
                static const char* const passages[] = { "pivot", "dominante", "directe" };
                // Les cases fixees a la main gardent leur accord ; le changement de ton du pop (demi-ton, ton) ne revient pas.
                std::string garder;
                for (int i = 0; i < r.accords; ++i)
                    if (r.imposee (i))
                        garder += (garder.empty() ? "" : ", ") + std::to_string (i + 1);
                const bool pop = r.tonalite == tonalitePrincipale + static_cast<int> (compost::TonVoisin::demiTon)
                                 || r.tonalite == tonalitePrincipale + static_cast<int> (compost::TonVoisin::ton);
                modulation = ", \"modulation\": { \"depuis\": { \"tonique\": " + chaineJson (systeme->nomNote (*tp)) + ", \"mode\": "
                             + chaineJson (modesDuPlugin[r.gammePrincipale]) + " }, \"passage\": \""
                             + passages[std::clamp (r.passage, 0, nbPassages - 1)] + "\"" + (pop ? ", \"retour\": false" : "")
                             + (garder.empty() ? std::string() : ", \"garder\": [" + garder + "]") + " }";
            }
    j += "    { \"nom\": \"A\", \"mesures\": " + std::to_string (mesures) + ", \"progression\": " + progression
         + ", \"surprise\": " + centiemes (r.surprise) + partie + modulation + " }\n";
    j += "  ],\n";
    // Etape Z : les notes imposees qui valent (case qui joue encore l'accord sur lequel elles ont ete posees), a chaque
    // passage du cycle dans la section (regle voix-note-imposee).
    std::string imposees;
    {
        const int passages = std::max (1, mesures * r.accordsParMesure / std::max (1, r.accords));
        for (int fois = 0; fois < passages; ++fois)
            for (const auto& n : notesQuiValent (r))
                imposees += std::string (imposees.empty() ? "" : ", ") + "{ \"accord\": " + std::to_string (fois * r.accords + n.indice + 1)
                            + ", \"voix\": " + std::to_string (n.voix + 1) + ", \"note\": " + chaineJson (compost::ecrireHauteur (*systeme, n.hauteur)) + " }";
    }
    if (r.accordage > 0 && r.accordage < nbAccordages) // etape BH : l'accordage, que l'export MIDI pose en MTS
        j += std::string ("  \"export\": { \"accordage\": \"") + accordagesDuPlugin[r.accordage] + "\" },\n";
    j += std::string ("  \"voix\": { \"nombre\": 4, \"texture\": \"") + (r.fusion ? "fusion" : "independantes") + "\""
         + (imposees.empty() ? std::string() : ", \"imposees\": [" + imposees + "]") + " }\n";
    j += "}\n";
    erreur.clear();
    return j;
}

bool tableDe (const compost::Composition& c, Table& t, std::string& erreur)
{
    const auto n = c.accords.size();
    if (! c)
    {
        erreur = c.erreur;
        return false;
    }
    if (n == 0 || n > static_cast<size_t> (casesMax) || c.chiffrages.size() != n || c.realisation.hauteurs.size() != n
        || c.realisation.voix != voixTable)
    {
        erreur = "composition hors des bornes de la table (cases ou voix)";
        return false;
    }
    Table nouvelle;
    nouvelle.cases = static_cast<int> (n);
    nouvelle.accordsParMesure = c.recette.accordsParMesure;
    for (size_t i = 0; i < n; ++i)
    {
        const auto& h = c.realisation.hauteurs[i];
        if (h.size() != static_cast<size_t> (voixTable))
        {
            erreur = "composition : nombre de voix inattendu";
            return false;
        }
        for (int v = 0; v < voixTable; ++v)
        {
            if (h[static_cast<size_t> (v)] < 0 || h[static_cast<size_t> (v)] > 127)
            {
                erreur = "composition : hauteur hors de 0 a 127";
                return false;
            }
            nouvelle.hauteurs[i][v] = h[static_cast<size_t> (v)];
        }
        const auto& ch = c.chiffrages[i];
        if (ch.size() >= static_cast<size_t> (chiffrageMax))
        {
            erreur = "composition : chiffrage trop long pour la table";
            return false;
        }
        std::memcpy (nouvelle.chiffrages[i], ch.data(), ch.size());
    }
    nouvelle.numero = t.numero;
    t = nouvelle;
    erreur.clear();
    return true;
}

void ajouterRemarque (Table& t, int role, int kase, int voix, compost::Gravite gravite, const std::string& regle, const std::string& texte)
{
    if (gravite == compost::Gravite::licence || regle.empty() || kase < 0 || kase >= std::min (t.cases, casesMax))
        return;
    const int n = std::clamp (t.nbRemarques, 0, remarquesMax);
    for (int i = 0; i < n; ++i) // une seule remarque d'une regle par case et par role (les paralleles de deux voix...)
        if (t.remarques[i].role == role && t.remarques[i].kase == kase && regle.compare (0, regleMax - 1, t.remarques[i].regle) == 0)
        {
            t.remarques[i].erreur = t.remarques[i].erreur || gravite == compost::Gravite::erreur; // la plus grave l'emporte
            return;
        }
    if (n >= remarquesMax)
    {
        ++t.remarquesEnTrop;
        return;
    }
    auto& r = t.remarques[n];
    r = RemarqueTable {};
    r.role = static_cast<std::int8_t> (role);
    r.kase = static_cast<std::int8_t> (kase);
    r.voix = static_cast<std::int8_t> (std::clamp (voix, -1, 127));
    r.erreur = gravite == compost::Gravite::erreur;
    std::memcpy (r.regle, regle.data(), std::min (regle.size(), static_cast<size_t> (regleMax - 1)));
    // Le texte, coupe avant un caractere UTF-8 entame s'il est trop long.
    size_t l = std::min (texte.size(), static_cast<size_t> (texteRemarqueMax - 1));
    while (l > 0 && l < texte.size() && (static_cast<unsigned char> (texte[l]) & 0xC0) == 0x80)
        --l;
    std::memcpy (r.texte, texte.data(), l);
    t.nbRemarques = n + 1;
}

void ajouterRemarque (Table& t, int role, int kase, const compost::Verdict& v)
{
    ajouterRemarque (t, role, kase, v.voix, v.gravite, v.regle, v.texte);
}

void ecrireOrthographe (const compost::Base& base, const compost::Composition& c, Table& t)
{
    t.orthographiee = false;
    const auto o = compost::orthographier (base, c);
    if (! o.has_value() || static_cast<int> (o->notes.size()) != t.cases)
        return;
    for (int i = 0; i < t.cases; ++i)
    {
        const auto& notes = o->notes[static_cast<size_t> (i)];
        if (notes.size() != static_cast<size_t> (voixTable))
            return;
        for (int v = 0; v < voixTable; ++v)
        {
            const auto& n = notes[static_cast<size_t> (v)];
            if (n.lettre < 0 || n.lettre > 6 || n.alteration < -2 || n.alteration > 2 || n.octave < -1 || n.octave > 10)
                return;
            t.lettres[i][v] = static_cast<signed char> (n.lettre);
            t.alterations[i][v] = static_cast<signed char> (n.alteration);
            t.octaves[i][v] = static_cast<signed char> (n.octave);
        }
    }
    t.quintes = o->quintes;
    t.orthographiee = true;
}

namespace
{
// 0.10.0 (demande de Fx du 31/12 : montee ou balayage discret) : dans une partie qui tourne sur elle-meme, apres l'impact
// d'entree plus rien ne jouait. Toutes les "periode" mesures, un FX discret mene au tour suivant, sans impact : un bruit montant
// en Plein, un balayage (aller-retour) sinon. Le cycle est souvent plus court que la periode : la table garde la frappe une
// fois et la lecture ne la joue qu'un tour sur "relanceFxTours". Rien si la partie a deja un bruit montant ou un balayage.
void relancerFx (Table& t, compost::ResultatFx& fx, std::vector<compost::RampeFx>& rampes, int periode, compost::JeuFx jeu, double mesure, double cycle)
{
    if (! fx.ligne || ! (mesure > 1.0e-6) || ! (cycle > 1.0e-6))
        return;
    for (const auto& n : fx.ligne.notes)
        if (n.hauteur == compost::noteBruitMontant || n.hauteur == compost::noteBalayage)
            return;
    const bool plein = jeu == compost::JeuFx::plein;
    const double debut = cycle - std::min (cycle, (plein ? 0.25 : 0.5) * periode * mesure);
    t.relanceFxTours = std::max (1, static_cast<int> (std::lround (periode * mesure / cycle)));
    t.relanceFxNote = plein ? compost::noteBruitMontant : compost::noteBalayage;
    fx.ligne.notes.push_back ({ debut, cycle, 0, t.relanceFxNote, jeu == compost::JeuFx::discret ? 90 : 100 });
    if (plein)
        rampes = { { debut, cycle, 0.0, 0.6 } };
    else
        rampes = { { debut, 0.5 * (debut + cycle), 0.0, 0.6 }, { 0.5 * (debut + cycle), cycle, 0.6, 0.0 } };
}

// Copie une ligne du moteur dans un tableau de la table. Faux (avec le message) si elle n'y tient pas.
template <int N>
bool copierLigne (const compost::LigneRole& l, double noiresCase, NoteLigne (&dest)[N], int& n, const char* nom, std::string& erreur)
{
    n = 0;
    if (! l)
    {
        erreur = std::string (nom) + " : " + l.erreur;
        return false;
    }
    if (l.notes.size() > static_cast<size_t> (N))
    {
        erreur = std::string (nom) + " : " + std::to_string (l.notes.size()) + " notes par cycle, " + std::to_string (N)
                 + " au plus (vitesse plus lente ou cycle plus court)";
        return false;
    }
    auto notes = l.notes;
    std::stable_sort (notes.begin(), notes.end(), [] (const auto& a, const auto& b) { return a.debut < b.debut; });
    n = 0;
    for (const auto& x : notes)
        if (x.hauteur >= 0 && x.hauteur <= 127 && x.fin > x.debut)
            dest[n++] = { static_cast<float> (x.debut / noiresCase), static_cast<float> (x.fin / noiresCase),
                          static_cast<std::uint8_t> (x.hauteur), static_cast<std::uint8_t> (std::clamp (x.force, 1, 127)) }; // en cases
    return true;
}

// La lettre et l'alteration d'une hauteur : le nom qu'elle a dans l'accord de sa case, sinon dans la gamme (comme
// l'export MusicXML, regle export-orthographe), sinon le diese le plus simple. Faux si le systeme n'a pas sept noms en
// douze pas (pas de portee).
bool epeler (const compost::Systeme& s, const std::vector<compost::Degre>& accord, const std::vector<compost::Degre>& gamme, int hauteur,
             int& lettre, int& alteration)
{
    if (s.periode != 12 || s.naturels != std::vector<int> { 0, 2, 4, 5, 7, 9, 11 })
        return false;
    const int classe = ((hauteur % 12) + 12) % 12;
    for (const auto* sons : { &accord, &gamme })
        for (const auto& d : *sons)
            if (s.classeNote (d) == classe && d.nominal >= 0 && d.nominal < 7 && d.alteration >= -2 && d.alteration <= 2)
            {
                lettre = d.nominal;
                alteration = d.alteration;
                return true;
            }
    static constexpr int lettres[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
    lettre = lettres[classe];
    alteration = classe - s.naturels[static_cast<size_t> (lettre)];
    return true;
}
} // namespace

compost::DensiteMelodie densiteDuReglage (int rang) noexcept
{
    switch (std::clamp (rang, 0, nbDensitesMelodie - 1))
    {
        case 0: return compost::DensiteMelodie::rondes;
        case 1: return compost::DensiteMelodie::blanches;
        case 2: return compost::DensiteMelodie::noires;
        default: return compost::DensiteMelodie::croches;
    }
}

int tempsGrilleHote (double mesureNoires, int num, int den) noexcept
{
    if (const int g = compost::tempsDeGrille (num, den); g > 0 && std::abs (4.0 * num / std::max (1, den) - mesureNoires) < 1.0e-6)
        return g;
    return std::clamp (static_cast<int> (std::lround (std::isfinite (mesureNoires) ? mesureNoires : 4.0)), 1, 32);
}

bool grilleEtiree (const Table& t) noexcept
{
    const double mesure = t.mesureLignes > 0.0 ? t.mesureLignes : 4.0;
    return std::abs (static_cast<double> (tempsGrilleHote (mesure, t.mesureNum, t.mesureDen)) - mesure) > 1.0e-6;
}

int grilleMelodie (int temps, int accordsParMesure) noexcept
{
    temps = std::max (1, temps);
    if (accordsParMesure == 2)
        return temps % 4 == 0 ? 4 : 2;
    if (temps <= 4)
        return temps;
    for (const int g : { 4, 3, 2 })
        if (temps % g == 0)
            return g;
    return 4;
}

namespace
{
// Etape AE : le profil de la partie d'une composition faite avec "tension" (sa section), sinon rien.
std::optional<compost::ProfilPartie> profilDe (const compost::Composition& c)
{
    if (! c.recette.tension || c.recette.sections.empty())
        return std::nullopt;
    return compost::profilSelon (c.recette.sections[0].partie, c.recette.sections[0].energie);
}
} // namespace

int partieDeRetouche (int rang) noexcept
{
    constexpr int parties[rolesRetouche] { partieBasse, partieArpege, partieMelodie, partieNappe, partieContrechant, partieBatterie };
    return rang >= 0 && rang < rolesRetouche ? parties[rang] : -1;
}

int rangDeRetouche (int partie) noexcept
{
    for (int k = 0; k < rolesRetouche; ++k)
        if (partieDeRetouche (k) == partie)
            return k;
    return -1;
}

// Etape BE (regle retouche-ligne) : la ligne retouchee de la partie "partie", si elle vaut pour ce cycle ("cases" cases de
// la table), en noires de la grille de la ligne ("noiresCase" par case). Faux sans retouche : la ligne se compose.
static bool ligneRetouchee (const Reglages& r, int partie, int cases, double noiresCase, compost::LigneRole& l)
{
    const int k = rangDeRetouche (partie);
    if (k < 0 || cases <= 0 || ! (noiresCase > 0.0))
        return false;
    const auto& x = r.retouches.lignes[static_cast<size_t> (k)];
    const int n = std::clamp (static_cast<int> (x.n), 0, notesRetoucheMax);
    if (n == 0 || x.cases != cases)
        return false;
    l = {};
    for (int i = 0; i < n; ++i)
    {
        const auto& note = x.notes[static_cast<size_t> (i)];
        const double d = std::clamp (static_cast<double> (note.debut), 0.0, static_cast<double> (cases));
        const double f = std::clamp (static_cast<double> (note.fin), d, static_cast<double> (cases));
        if (f - d < 1.0e-6 || note.hauteur > 127)
            continue;
        l.notes.push_back ({ d * noiresCase, f * noiresCase, 0, note.hauteur, std::clamp (static_cast<int> (note.force), 1, 127) });
        l.raisons.push_back ("retouche : note du clip");
    }
    l.remarques.push_back ("retouche : " + std::to_string (l.notes.size()) + " notes du clip, jouees telles quelles");
    return true;
}

bool ecrireMelodie (const compost::Base& base, const compost::Composition& composition, const Reglages& r, const compost::LigneRole& basse,
                    double noiresCaseBasse, Table& t, std::string& erreur, const std::vector<double>& courbe,
                    const compost::LigneRole& batterie, std::string& alerteContrechant)
{
    alerteContrechant.clear();
    t.nbMelodie = 0;
    t.nbContrechant = 0;
    t.nbReperes = 0;
    erreur.clear();
    // La grille de la melodie : la mesure de l'hote arrondie a la noire, une case = une mesure, ou une demi-mesure (deux
    // accords par mesure). Le moteur ne connait que des mesures de 2, 3 ou 4 temps (au-dela, sa recherche des temps
    // faibles explose : 70 s pour 8 temps, relecture du 2026-12-03) et des changements d'accord sur un temps : une
    // mesure plus longue se compose sur le plus grand de 4, 3, 2 temps qui la divise (6/4 : 3 temps de deux noires),
    // sinon sur 4 temps etires (5/4, 7/4, comme 7/8 deja) ; deux accords par mesure demandent un nombre pair de temps
    // (3/4 : 2 temps d'une noire et demie). Les dates sont en cases : la lecture les remet sur la case de l'hote.
    // Deux mesures par accord : chaque case est doublee (deux mesures du meme accord), pour que les phrases, les temps
    // forts et les cadences se comptent en vraies mesures.
    const double mesure = std::isfinite (r.mesureNoires) && r.mesureNoires > 0.0 ? r.mesureNoires : 4.0;
    // Etape AL : la grille de l'hote (6/8 : deux noires pointees, 12/8 : quatre, 7/8 : quatre temps etires).
    const int tempsHote = tempsGrilleHote (mesure, r.mesureNum, r.mesureDen);
    const int apm = std::max (1, composition.recette.accordsParMesure);
    const int mpa = std::clamp (r.mesuresParAccord, 1, 4);
    const int temps = grilleMelodie (tempsHote, apm);
    compost::Composition c = composition;
    c.recette.temps = temps;
    if (mpa > 1) // etape Y : 4 mesures aussi, chaque case repetee mpa fois
    {
        const auto repeter = [mpa] (auto& v)
        {
            auto copie = v;
            v.clear();
            for (const auto& x : copie)
                for (int k = 0; k < mpa; ++k)
                    v.push_back (x);
        };
        repeter (c.accords);
        repeter (c.chiffrages);
        repeter (c.sectionDe);
        repeter (c.realisation.hauteurs);
        for (auto& section : c.recette.sections)
            section.mesures *= mpa;
    }
    const double noiresCase = static_cast<double> (temps * mpa) / apm; // une case de la table, en noires de "c"
    // La basse jouee : la ligne posee, remise sur cette grille (sinon la voix grave des accords).
    c.basse = {};
    if (! basse.notes.empty() && noiresCaseBasse > 0.0)
    {
        c.basse = basse;
        std::stable_sort (c.basse.notes.begin(), c.basse.notes.end(), [] (const auto& x, const auto& y) { return x.debut < y.debut; });
        for (auto& n : c.basse.notes)
        {
            n.debut = n.debut / noiresCaseBasse * noiresCase;
            n.fin = n.fin / noiresCaseBasse * noiresCase;
        }
    }
    compost::ReglagesMelodie rm;
    rm.densite = densiteDuReglage (r.melodieDensite);
    rm.ambitus = std::clamp (r.melodieAmbitus, ambitusMelodieMin, ambitusMelodieMax);
    rm.phrase = std::clamp (r.melodiePhrase, phraseMelodieMin, phraseMelodieMax);
    rm.ornements = std::clamp (r.melodieOrnements, 0, 100) / 100.0;
    rm.forme = static_cast<compost::FormePhrase> (std::clamp (r.melodieForme, 0, nbFormesPhrase - 1));
    rm.passage = std::clamp (r.melodiePassage, 0, 100) / 100.0;
    rm.silences = std::clamp (r.melodieSilences, 0, 100) / 100.0;
    rm.liees = r.melodieLiees;
    rm.glide = r.melodieGlide;
    const bool aQuatre = mesureAQuatreTemps (r) && compost::phraseJouable (c);
    rm.ecrite = aQuatre ? phraseDuRole (base, r.phraseMelodie, "melodie") : std::string {};
    const bool melodieEcrite = ! rm.ecrite.empty(); // jouee telle quelle : ni calee ni deplacee
    if (const auto profil = profilDe (composition)) // etape AE : registre et densite de la partie
    {
        rm.registre = compost::registreSelon (rm.registre, profil->registre);
        rm.elevation = std::max (0, profil->registre);
        rm.densite = compost::densiteSelon (rm.densite, profil->densite);
    }
    // Etape BE : une melodie retouchee joue les notes du clip, telles quelles (ni calee ni nuancee) ; la critique et le
    // contrechant se refont autour d'elle.
    compost::LigneRole ligne;
    const bool melodieRetouchee = ligneRetouchee (r, partieMelodie, t.cases, noiresCase, ligne);
    if (! melodieRetouchee)
        ligne = compost::composerMelodie (base, c, rm);
    // Etape AH (regles accents-grille-commune, melodie-caisse-claire) : la melodie sur les accents de la batterie ou les
    // attaques des accords (frappes de la table), en evitant la caisse claire en backbeat. Libre : comme avant.
    if (ligne && ! melodieRetouchee && ! melodieEcrite && r.melodieAccents > 0 && r.melodieAccents < nbAccentsMelodie)
    {
        // La batterie et la basse ont une case de "noiresCaseBasse" noires ; la melodie, de "noiresCase".
        const double echelle = noiresCaseBasse > 0.0 ? noiresCase / noiresCaseBasse : 1.0;
        auto remettre = [echelle] (std::vector<double> v) {
            for (auto& d : v)
                d *= echelle;
            return v;
        };
        std::vector<double> grille;
        if (r.melodieAccents == 1)
            grille = remettre (compost::accentsBatterie (batterie));
        else
        {
            // Les frappes du motif d'accords de la table : en part du motif ("noiresMotif" noires de l'hote ; 0 : la case).
            compost::MotifCompile m;
            for (int i = 0; i < std::clamp (t.nbFrappes, 0, frappesMax); ++i)
                m.frappes.push_back ({ t.frappes[i].debut, t.frappes[i].fin, t.frappes[i].voix, t.frappes[i].force });
            // Etape AL : "noiresMotif" est en noires de l'hote ; la grille de la melodie en compte tempsHote par mesure.
            m.noires = t.noiresMotif > 1.0e-3 && noiresCaseBasse > 0.0 ? t.noiresMotif * (tempsHote / mesure) * echelle : 0.0;
            grille = compost::attaquesAccords (m, static_cast<int> (c.accords.size()), noiresCase);
        }
        const auto evitees = ! batterie.notes.empty() && compost::backbeat (batterie) ? remettre (compost::caisseClaire (batterie))
                                                                                       : std::vector<double> {};
        compost::calerMelodie (ligne, grille, evitees, noiresCase, static_cast<double> (rm.phrase * temps));
    }
    // Etape AJ (regle critique-piece) : la melodie jouee, critiquee contre la basse et contre les accords. Les cases de
    // "c" sont celles de la table repetees "mpa" fois.
    if (ligne)
    {
        for (const auto& v : compost::critiquerMelodie (base, c, ligne))
            ajouterRemarque (t, partieMelodie, v.accord / mpa, v);
        c.melodie = ligne;
        for (const auto& a : compost::critiquerMelodieAccords (base, c))
            ajouterRemarque (t, partieMelodie, a.case_ / mpa, a.voix, a.gravite, a.regle, a.texte);
    }
    // Etape AO (regles contrechant-*) : le contrechant repond a la melodie jouee (sur la meme grille), critique contre
    // elle et contre la basse ; nuance par la courbe de tension comme elle.
    compost::LigneRole contrechant;
    if (ligneRetouchee (r, partieContrechant, t.cases, noiresCase, contrechant)) // etape BE : le contrechant du clip, tel quel
    {
    }
    else if (ligne)
    {
        compost::ReglagesContrechant rc;
        rc.jeu = static_cast<compost::JeuContrechant> (std::clamp (r.contrechantJeu, 0, nbJeuxContrechant - 1));
        rc.place = static_cast<compost::PlaceContrechant> (std::clamp (r.contrechantPlace, 0, nbPlacesContrechant - 1));
        rc.contraire = std::clamp (r.contrechantContraire, 0, 100) / 100.0;
        rc.ecrite = aQuatre ? phraseDuRole (base, r.phraseContrechant, "contrechant") : std::string {};
        contrechant = compost::composerContrechant (base, c, rc);
        if (contrechant)
        {
            for (const auto& v : contrechant.verdicts)
                ajouterRemarque (t, partieContrechant, v.accord / mpa, v);
            compost::nuancerLigne (contrechant, courbe, noiresCase);
        }
    }
    if (! melodieRetouchee)
        compost::nuancerLigne (ligne, courbe, noiresCase);
    if (! copierLigne (ligne, noiresCase, t.melodie, t.nbMelodie, "melodie", erreur))
        return false;
    // La melodie joue ; un contrechant refuse le dit dans l'alerte de la table (comme la nappe), sans faire echouer la melodie.
    std::string e5 = ligne && ! contrechant ? contrechant.erreur : std::string();
    if (contrechant && ! copierLigne (contrechant, noiresCase, t.contrechant, t.nbContrechant, "contrechant", e5))
        t.nbContrechant = 0;
    alerteContrechant = e5;
    // Etape AM (regle melodie-forme-lettres) : les reperes de la forme, en cases (la grille de "c").
    t.nbReperes = 0;
    for (const auto& x : compost::reperesForme (c, rm))
    {
        if (t.nbReperes >= reperesMax || ! (noiresCase > 0.0))
            break;
        auto& r = t.reperes[t.nbReperes++];
        r.debut = static_cast<float> (x.date / noiresCase);
        r.lettre = x.lettre;
        r.phrase = static_cast<std::uint8_t> (x.debutPhrase ? (x.reprise ? 2 : 1) : 0);
        r.mesures = static_cast<std::uint8_t> (std::clamp (x.mesures, 0, 255));
    }

    // Orthographe de chaque note (portee) : l'accord de sa case, puis la gamme.
    const auto* mode = base.mode (composition.recette.mode);
    const auto* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    const auto ton = systeme != nullptr ? systeme->lireNote (composition.recette.tonique) : std::nullopt;
    if (systeme == nullptr || ! ton)
        return true; // la melodie joue ; la portee ne la montre pas (lettres a -1)
    std::vector<compost::Degre> gamme;
    for (const auto& d : mode->degres)
        gamme.push_back (systeme->note (*ton, d));
    const int cases = static_cast<int> (composition.accords.size());
    const auto epelerLigne = [&] (NoteLigne* notes, int nb)
    {
        for (int i = 0; i < nb; ++i)
        {
            auto& note = notes[i];
            const int k = std::clamp (static_cast<int> (std::floor (note.debut + 1.0e-6)), 0, std::max (0, cases - 1));
            const auto accord = cases > 0 ? compost::notesAccord (*systeme, *ton, composition.accords[static_cast<size_t> (k)])
                                          : std::vector<compost::Degre> {};
            int lettre = -1, alteration = 0;
            if (epeler (*systeme, accord, gamme, note.hauteur, lettre, alteration))
            {
                note.lettre = static_cast<std::int8_t> (lettre);
                note.alteration = static_cast<std::int8_t> (alteration);
            }
        }
    };
    epelerLigne (t.melodie, t.nbMelodie);
    epelerLigne (t.contrechant, t.nbContrechant); // etape AO
    return true;
}

namespace
{
// La batterie de la table (etape V) : compost::jouerBatterie sur une composition dans la mesure de l'hote (etape AL :
// 4/4, 3/4, 5/4, 6/8, 7/8, 12/8 ; une case = une mesure, ou une demi-mesure a deux accords par mesure ; deux mesures par
// accord : chaque case doublee, comme pour la melodie, pour que les remplissages se comptent en vraies mesures). Le patron
// se lit a la duree reelle de la mesure ; les dates rendues sont en noires de la grille (tempsGrilleHote), la meme duree
// que celles de la basse : basseSurKick peut les comparer. Un patron d'une autre mesure joue son equivalent ("info" le
// dit). Faux (avec le message) si aucun patron n'est ecrit dans la mesure de l'hote ou si la ligne ne tient pas.
bool composerBatterie (const compost::Base& base, const compost::Composition& composition, const Reglages& r, compost::LigneRole& ligne,
                       std::string& erreur, std::string& info)
{
    const double mesure = std::isfinite (r.mesureNoires) && r.mesureNoires > 0.0 ? r.mesureNoires : 4.0;
    int num = r.mesureNum, den = r.mesureDen;
    if (compost::tempsDeGrille (num, den) <= 0 && std::abs (mesure - 4.0) < 1.0e-6)
        num = den = 4; // 2/2, 8/8... : quatre noires, joue comme 4/4 (comme avant l'etape AL)
    const int grille = compost::tempsDeGrille (num, den);
    if (grille <= 0 || std::abs (4.0 * num / std::max (1, den) - mesure) > 1.0e-6)
    {
        erreur = "Pas de batterie en " + std::to_string (r.mesureNum) + "/" + std::to_string (r.mesureDen)
                 + " : les patrons sont en 4/4, 3/4, 5/4, 6/8, 7/8 et 12/8.";
        return false;
    }
    compost::Composition c = composition;
    c.recette.temps = grille;
    c.recette.mesureNum = num; // etape AL : la vraie mesure (4/4 : comme avant)
    c.recette.mesureDen = den;
    if (const int mpa = std::clamp (r.mesuresParAccord, 1, 4); mpa > 1)
    {
        const auto repeter = [mpa] (auto& v)
        {
            auto copie = v;
            v.clear();
            for (const auto& x : copie)
                for (int k = 0; k < mpa; ++k)
                    v.push_back (x);
        };
        repeter (c.accords);
        repeter (c.chiffrages);
        repeter (c.sectionDe);
        repeter (c.realisation.hauteurs);
    }
    compost::ReglagesBatterie rb;
    rb.patron = patronsDuPlugin[std::clamp (r.batteriePatron, 0, nbPatrons - 1)];
    rb.remplissage = static_cast<compost::Remplissage> (std::clamp (r.batterieRemplissage, 0, nbRemplissages - 1));
    rb.vitesse = std::ldexp (1.0, std::clamp (r.batterieVitesse, 0, nbVitessesBatterie - 1) - 2); // etape YB : 1/4 a 4
    ligne = compost::jouerBatterie (base, c, rb);
    if (! ligne)
    {
        erreur = "batterie : " + ligne.erreur;
        return false;
    }
    info.clear();
    for (const auto& rq : ligne.remarques)
        if (rq.rfind ("batterie-mesures", 0) == 0)
        {
            const auto id = rq.substr (rq.rfind (' ') + 1);
            for (int i = 0; i < nbPatrons; ++i)
                if (id == patronsDuPlugin[i])
                    info = std::string ("Mesure ") + std::to_string (r.mesureNum) + "/" + std::to_string (r.mesureDen) + " : joue \""
                           + nomsPatrons[i] + "\"";
        }
    return true;
}
} // namespace

bool ecrireMelodie (const compost::Base& base, const compost::Composition& composition, const Reglages& r, const compost::LigneRole& basse,
                    double noiresCaseBasse, Table& t, std::string& erreur, const std::vector<double>& courbe,
                    const compost::LigneRole& batterie)
{
    std::string ignoree;
    return ecrireMelodie (base, composition, r, basse, noiresCaseBasse, t, erreur, courbe, batterie, ignoree);
}

bool ecrireLignes (const compost::Base& base, const compost::Composition& composition, const Reglages& r, Table& t, std::string& erreur,
                   const std::vector<double>& courbe)
{
    const auto profil = profilDe (composition); // etape AE
    erreur.clear();
    t.nbBasse = t.nbArpege = t.nbNappe = 0;
    t.basseEcrite = false;
    t.alerte[0] = 0;
    // Les lignes suivent la grille de l'hote : le moteur les calcule avec une case de "temps" noires entieres (mesure de
    // l'hote x mesures par accord, arrondie : 7/8 compte 4 noires), et la table les garde en cases (date / duree de la
    // case du moteur) : la lecture les remet sur la duree reelle de la case de l'hote, quelle que soit sa mesure.
    compost::Composition c = composition;
    const double mesure = std::isfinite (r.mesureNoires) && r.mesureNoires > 0.0 ? r.mesureNoires : 4.0;
    // Etape AL : la grille de l'hote (tempsGrilleHote : 6/8 en deux noires pointees, 12/8 en quatre, 7/8 etire).
    const int grille = tempsGrilleHote (mesure, r.mesureNum, r.mesureDen);
    c.recette.temps = std::clamp (grille * std::clamp (r.mesuresParAccord, 1, 4), 1, 32);
    const bool aQuatre = mesureAQuatreTemps (r) && compost::phraseJouable (c);
    const double noiresCase = static_cast<double> (c.recette.temps) / std::max (1, c.recette.accordsParMesure);
    t.mesureLignes = mesure;
    t.mesureNum = r.mesureNum;
    t.mesureDen = r.mesureDen;
    const bool etiree = std::abs (static_cast<double> (grille) - mesure) > 1.0e-6;
    // La batterie d'abord : la basse peut se caler sur son kick. Refusee (mesure qui n'est pas en 4/4) : elle se tait et
    // le dit, le reste joue.
    t.nbBatterie = 0;
    t.alerteBatterie[0] = 0;
    t.infoBatterie[0] = 0;
    compost::LigneRole batterie;
    std::string eb, ib;
    const bool batterieRetouchee = ligneRetouchee (r, partieBatterie, t.cases, noiresCase, batterie); // etape BE
    bool batterieOk = batterieRetouchee || composerBatterie (base, composition, r, batterie, eb, ib);
    if (batterieOk && ! ib.empty())
    {
        ib.resize (std::min (ib.size(), sizeof (t.infoBatterie) - 1));
        std::memcpy (t.infoBatterie, ib.data(), ib.size());
        t.infoBatterie[ib.size()] = 0;
    }
    if (batterieOk && profil && ! batterieRetouchee) // etape AE : la densite de la partie
        compost::eclaircirBatterie (batterie, profil->densite);
    if (batterieRetouchee) // etape BE : telle quelle, ni reglee ni nuancee
        batterieOk = copierLigne (batterie, noiresCase, t.batterie, t.nbBatterie, "batterie", eb);
    else if (batterieOk)
    {
        auto jouee = batterie; // la courbe sur une copie : basseSurKick lit les forces du patron (fantomes a 30)
        // Etape AG : force des fantomes et ouverture du charley, apres l'eclaircie et avant la courbe (comme le moteur).
        compost::ReglagesBatterie rj;
        rj.fantomes = std::clamp (r.batterieFantomes, 0, 100) / 100.0;
        rj.ouverture = std::clamp (r.batterieOuverture, 0, 100) / 100.0;
        compost::reglerBatterie (jouee, rj, etiree ? 0.0 : static_cast<double> (grille)); // etape AL : ouverture aux mesures a la noire
        compost::nuancerLigne (jouee, courbe, noiresCase);
        batterieOk = copierLigne (jouee, noiresCase, t.batterie, t.nbBatterie, "batterie", eb);
    }
    // Etape AH (regle accents-grille-commune) : les accords sur les accents de la batterie (premiere mesure du patron, une
    // frappe de toutes les voix par accent), a la place du motif choisi ; gate des accords pose comme sur le motif. Les
    // motifs propres a une case gardent la main.
    if (batterieOk && r.accordsAccents)
    {
        const auto m = compost::motifDesAccents (batterie, static_cast<double> (grille)); // etape AL : la mesure de la grille
        if (! m.frappes.empty() && m.frappes.size() <= static_cast<size_t> (frappesMax))
        {
            const double g = std::clamp (r.gateAccords, 10, 100) / 100.0;
            t.nbFrappes = static_cast<int> (m.frappes.size());
            for (int i = 0; i < frappesMax; ++i)
            {
                if (i >= t.nbFrappes)
                {
                    t.frappes[i] = FrappeTable {};
                    continue;
                }
                const auto& f = m.frappes[static_cast<size_t> (i)];
                t.frappes[i] = FrappeTable { f.debut, f.debut + (f.fin - f.debut) * g, f.voix, f.force };
            }
            t.noiresMotif = m.noires * mesure / grille; // etape AL : en noires de l'hote (la lecture des frappes l'attend)
            t.basseTenue = false;
        }
    }
    if (! batterieOk)
    {
        // Pas dans l'alerte commune : une piece en 3/4 sans pupitre Batterie n'a rien a signaler. Le pupitre Batterie le dit.
        eb.resize (std::min (eb.size(), sizeof (t.alerteBatterie) - 1));
        std::memcpy (t.alerteBatterie, eb.data(), eb.size());
        t.alerteBatterie[eb.size()] = 0;
    }
    compost::LigneRole basse; // la ligne posee (dates en noires de "c"), pour juger la melodie contre la basse jouee
    if (ligneRetouchee (r, partieBasse, t.cases, noiresCase, basse)) // etape BE : la basse du clip, telle quelle
    {
        if (std::string eB; ! copierLigne (basse, noiresCase, t.basse, t.nbBasse, "basse", eB))
        {
            erreur += (erreur.empty() ? "" : " ; ") + eB;
            basse = {};
        }
    }
    else if (const auto ecrite = aQuatre ? phraseDuRole (base, r.phraseBasse, "basse") : std::string {}; (r.basseJeu > 0 && r.basseJeu < nbJeuxBasse) || ! ecrite.empty())
    {
        compost::ReglagesBasse rb;
        rb.ecrite = ecrite;
        t.basseEcrite = ! ecrite.empty(); // son rythme est le sien : le kick ne la cale pas
        // Une meme hauteur dans tous les presets (Fx, 02/01/2027) : la fondamentale de depart entre re (38) et do diese (49), un
        // passage jusqu'a si (35). Un son de basse de Humus sonne une octave plus bas que la note, soit 37 a 69 Hz.
        rb.registre = { 35, 61 }; // une octave au-dessus du do diese tient encore
        rb.centre = 44;
        rb.jeu = static_cast<compost::JeuBasse> (r.basseJeu); // 1 a 15 : tenue a shuffle (le 0 du moteur, "motif", n'est pas propose)
        if (r.basseApproche > 0 && r.basseApproche < nbApproches)
        {
            rb.approche = static_cast<compost::Approche> (r.basseApproche - 1);
            rb.approcheDonnee = true;
        }
        basse = compost::ligneDeBasse (base, c, rb);
        // Basse et kick (etape V, regles batterie-basse-*) : en Suit ou Evite, la basse posee prend le rythme du kick du
        // patron choisi ; Libre (defaut) : elle garde son jeu, le son d'avant la batterie.
        if (basse && ! t.basseEcrite && batterieOk && r.batterieBasseKick != basseKickLibre)
        {
            c.recette.roles.reglagesBasse = rb;
            basse = compost::basseSurKick (c, basse, batterie,
                                           r.batterieBasseKick == basseKickSuit ? compost::BasseKick::suit : compost::BasseKick::evite);
        }
        for (const auto& v : basse.verdicts) // etape AJ : la basse posee contre les voix d'accord
            ajouterRemarque (t, partieBasse, v.accord, v);
        auto jouee = basse;
        compost::nuancerLigne (jouee, courbe, noiresCase); // etape AE
        if (std::string eB; ! copierLigne (jouee, noiresCase, t.basse, t.nbBasse, "basse", eB)) // refusee : vide, l'arpege suit
        {
            erreur += (erreur.empty() ? "" : " ; ") + eB;
            basse = {};
        }
    }
    compost::ReglagesArpege ra;
    ra.ordre = static_cast<compost::OrdreArpege> (std::clamp (r.arpegeOrdre, 0, nbOrdresArpege - 1));
    const std::string v = vitessesArpege[std::clamp (r.arpegeVitesse, 0, nbVitessesArpege - 1)];
    // Meme lecture que la recette (roles.arpege.vitesse) : 4 / denominateur, triolet x 2/3, pointee x 1,5.
    const char derniere = v.back();
    const int den = std::atoi (v.c_str() + 2);
    ra.pas = 4.0 / den * (derniere == 't' ? 2.0 / 3.0 : (derniere == '.' ? 1.5 : 1.0));
    ra.vitesse = v;
    ra.octaves = std::clamp (r.arpegeOctaves, 1, 4);
    ra.gate = std::clamp (r.arpegeGate, 10, 200) / 100.0;
    ra.redemarrage = static_cast<compost::Redemarrage> (std::clamp (r.arpegeRedemarrage, 0, nbRedemarrages - 1));
    ra.ecrite = aQuatre ? phraseDuRole (base, r.phraseArpege, "arpege") : std::string {};
    ra.voix = 1; // sans la voix grave : dans le plugin, la basse est toujours un role (le sien ou celui du 0.1)
    if (profil)
        ra.octaves = compost::octavesSelon (ra.octaves, profil->energie); // etape AE : l'arpege s'ouvre
    std::string e2;
    compost::LigneRole arpege;
    if (! ligneRetouchee (r, partieArpege, t.cases, noiresCase, arpege)) // etape BE : l'arpege du clip, tel quel
    {
        arpege = compost::arpeger (base, c, ra, true);
        if (arpege && profil)
            compost::eclaircirArpege (arpege, profil->densite);
        compost::nuancerLigne (arpege, courbe, noiresCase);
    }
    if (! copierLigne (arpege, noiresCase, t.arpege, t.nbArpege, "arpege", e2))
        erreur += (erreur.empty() ? "" : " ; ") + e2;
    std::string e3;
    std::string eC; // etape AO : le contrechant refuse (la melodie joue quand meme)
    if (! ecrireMelodie (base, composition, r, basse, noiresCase, t, e3, courbe, batterieOk ? batterie : compost::LigneRole {}, eC))
        erreur += (erreur.empty() ? "" : " ; ") + e3;
    if (! eC.empty())
        erreur += (erreur.empty() ? "" : " ; ") + eC;
    // Etape AN (regles nappe-*) : la nappe, au-dessus de la basse, nuancee par la courbe de tension.
    compost::ReglagesNappe rn;
    rn.voix = std::clamp (r.nappeVoix, compost::voixNappeMin, compost::voixNappeMax);
    rn.ouverture = static_cast<compost::OuvertureNappe> (std::clamp (r.nappeOuverture, 0, nbOuverturesNappe - 1));
    rn.motif = static_cast<compost::MotifNappe> (std::clamp (r.nappeMotif, 0, nbMotifsNappe - 1));
    rn.place = static_cast<compost::PlaceNappe> (std::clamp (r.nappePlace, 0, nbPlacesNappe - 1));
    rn.mesure = static_cast<double> (grille); // une mesure de la grille (une case peut en durer 2 ou 4)
    if (t.decoupee) // etape Y : un accord de plusieurs cases ne se reattaque pas a chaque case
        for (int k = 0; k < t.cases; ++k)
            rn.suite.push_back (suiteDe (t, k) > 0 ? 1 : 0);
    compost::LigneRole nappe;
    if (! ligneRetouchee (r, partieNappe, t.cases, noiresCase, nappe)) // etape BE : la nappe du clip, telle quelle
    {
        nappe = compost::composerNappe (base, c, rn);
        if (nappe)
            compost::nuancerLigne (nappe, courbe, noiresCase);
    }
    if (std::string e4; ! copierLigne (nappe, noiresCase, t.nappe, t.nbNappe, "nappe", e4))
        erreur += (erreur.empty() ? "" : " ; ") + e4;
    // Etape CF (regles fx-*) : les FX de la partie, calees sur ses voisines dans la suite de la forme. Le cycle est la
    // partie entiere (une partie joue son cycle) ; une mesure de la grille.
    t.nbFx = t.nbRampesFx = 0;
    t.partieFormeFx = r.partie;
    t.ccFx = numeroDeCourbeFx (r.fxCourbe);
    {
        const auto& connues = compost::partiesConnues();
        const auto idDe = [&connues] (int rang) -> std::string
        {
            return rang >= 0 && rang < static_cast<int> (connues.size()) ? connues[static_cast<size_t> (rang)].first : std::string();
        };
        compost::ContexteFx cx;
        cx.mesure = static_cast<double> (grille);
        compost::SectionFx s;
        s.debut = 0.0;
        s.fin = static_cast<double> (std::max (1, t.cases)) * noiresCase;
        s.partie = idDe (r.partie);
        if (s.partie.empty())
            s.partie = "boucle";
        s.energie = energieDuReglage (r.energie);
        cx.sections.push_back (s);
        cx.precedente = idDe (r.partiePrecedente);
        cx.suivante = idDe (r.partieSuivante);
        compost::ReglagesFx rf;
        rf.jeu = static_cast<compost::JeuFx> (std::clamp (r.fxJeu, 0, nbJeuxFx - 1));
        rf.montee = mesuresDeMonteeFx (r.fxMontee);
        rf.numero = t.ccFx;
        rf.echo = r.fxEcho != 0; // etape DB : les quatre options
        rf.coupure = r.fxCoupure != 0;
        rf.descente = r.fxDescente != 0;
        rf.balayage = r.fxBalayage != 0;
        auto fx = compost::composerFx (cx, rf);
        std::vector<compost::RampeFx> relance;
        t.relanceFxTours = t.relanceFxNote = 0;
        if (r.fxEnBoucle && r.fxBalayage != 0)
            relancerFx (t, fx, relance, r.fxBalayage == 2 ? 16 : 8, rf.jeu, cx.mesure, s.fin);
        if (std::string e6; ! copierLigne (fx.ligne, noiresCase, t.fx, t.nbFx, "fx", e6))
            erreur += (erreur.empty() ? "" : " ; ") + e6;
        for (const auto& x : fx.rampes)
            if (t.nbRampesFx < rampesFxMax)
                t.rampesFx[t.nbRampesFx++] = { static_cast<float> (x.debut / noiresCase), static_cast<float> (x.fin / noiresCase),
                                               static_cast<float> (x.de), static_cast<float> (x.a) };
        t.nbRampesRelance = 0;
        for (const auto& x : relance)
            if (t.nbRampesRelance < static_cast<int> (std::size (t.rampesRelance)))
                t.rampesRelance[t.nbRampesRelance++] = { static_cast<float> (x.debut / noiresCase), static_cast<float> (x.fin / noiresCase),
                                                         static_cast<float> (x.de), static_cast<float> (x.a) };
        // Etape DB (regle fx-coupure) : une partie n'a qu'une sortie, donc une coupure au plus (sa derniere mesure).
        t.coupureDebut = t.coupureFin = 0.0f;
        if (! fx.coupures.empty())
            couperTable (t, static_cast<float> (fx.coupures.front().debut / noiresCase), static_cast<float> (fx.coupures.front().fin / noiresCase));
    }
    return erreur.empty();
}

void couperTable (Table& t, float debut, float fin) noexcept
{
    t.coupureDebut = debut;
    t.coupureFin = fin;
    if (! aCoupure (t))
    {
        t.coupureDebut = t.coupureFin = 0.0f;
        return;
    }
    const auto couper = [debut, fin] (NoteLigne* notes, int& nb, int max)
    {
        const int n = std::clamp (nb, 0, max);
        int garde = 0;
        for (int i = 0; i < n; ++i)
        {
            auto x = notes[i];
            if (x.debut >= debut - 1.0e-4f && x.debut < fin - 1.0e-4f)
                continue;
            if (x.debut < debut && x.fin > debut)
                x.fin = debut;
            if (! (x.fin > x.debut))
                continue;
            notes[garde++] = x;
        }
        nb = garde;
    };
    couper (t.basse, t.nbBasse, notesLigneMax);
    couper (t.arpege, t.nbArpege, notesLigneMax);
    couper (t.melodie, t.nbMelodie, notesLigneMax);
    couper (t.nappe, t.nbNappe, notesLigneMax);
    couper (t.contrechant, t.nbContrechant, notesContrechantMax);
    couper (t.ornements, t.nbOrnements, notesLigneMax);
}



namespace
{
// Etape Y : la composition decoupee en cases d'une unite de temps.
struct Decoupe
{
    bool decoupee = false;
    compost::Composition composition;
    Reglages reglages;                  // ceux de la grille de l'unite (accordsParMesure, mesuresParAccord)
    std::vector<int> caseDe, suite, longueur; // par case de la table : case de la composition, rang dans l'accord, cases de l'accord
};

bool decouper (const compost::Composition& c, const Reglages& r, Decoupe& d, std::string& erreur)
{
    d = {};
    const int n = static_cast<int> (c.accords.size());
    const int accords = std::max (1, r.accords);
    bool memes = true;
    std::vector<int> demis (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i)
    {
        demis[static_cast<size_t> (i)] = r.demiMesuresCase (i % accords);
        memes = memes && demis[static_cast<size_t> (i)] == r.demiMesures();
    }
    if (memes || n == 0)
        return true; // le cycle d'avant l'etape Y
    if (c.chiffrages.size() != static_cast<size_t> (n) || c.realisation.hauteurs.size() != static_cast<size_t> (n)
        || c.sectionDe.size() != static_cast<size_t> (n))
    {
        erreur = "composition : cases incoherentes";
        return false;
    }
    int unite = 0;
    for (const int x : demis)
        unite = std::gcd (unite, x);
    unite = std::max (1, unite);
    int total = 0;
    for (const int x : demis)
        total += x / unite;
    const bool deuxFois = unite == 1 && total % 2 != 0; // des demi-mesures : le cycle se joue deux fois, en mesures entieres
    if (total * (deuxFois ? 2 : 1) > casesMax)
    {
        erreur = "cycle trop long pour ces durees (" + std::to_string (total * unite) + " demi-mesures en cases de "
                 + std::to_string (unite) + ") : raccourcir une case ou allonger la plus courte";
        return false;
    }
    d.decoupee = true;
    d.composition = c;
    auto& e = d.composition;
    e.accords.clear();
    e.chiffrages.clear();
    e.sectionDe.clear();
    e.realisation.hauteurs.clear();
    for (int tour = 0; tour < (deuxFois ? 2 : 1); ++tour)
        for (int i = 0; i < n; ++i)
        {
            const int l = demis[static_cast<size_t> (i)] / unite;
            for (int k = 0; k < l; ++k)
            {
                e.accords.push_back (c.accords[static_cast<size_t> (i)]);
                e.chiffrages.push_back (c.chiffrages[static_cast<size_t> (i)]);
                e.sectionDe.push_back (c.sectionDe[static_cast<size_t> (i)]);
                e.realisation.hauteurs.push_back (c.realisation.hauteurs[static_cast<size_t> (i)]);
                d.caseDe.push_back (i);
                d.suite.push_back (k);
                d.longueur.push_back (l);
            }
        }
    // Une section compte ses mesures sur la nouvelle grille.
    for (size_t s = 0; s < e.recette.sections.size(); ++s)
    {
        int demisSection = 0;
        for (int tour = 0; tour < (deuxFois ? 2 : 1); ++tour)
            for (int i = 0; i < n; ++i)
                if (static_cast<size_t> (c.sectionDe[static_cast<size_t> (i)]) == s)
                    demisSection += demis[static_cast<size_t> (i)];
        // Comme le moteur : une "mesure" de la composition = accordsParMesure cases ; au-dela d'une mesure par case, une
        // case compte pour une mesure (ecrireMelodie et la batterie la repetent mesuresParAccord fois).
        e.recette.sections[s].mesures = std::max (1, unite == 1 ? demisSection / 2 : demisSection / unite);
    }
    e.recette.accordsParMesure = unite == 1 ? 2 : 1;
    d.reglages = r;
    d.reglages.accordsParMesure = e.recette.accordsParMesure;
    d.reglages.mesuresParAccord = unite == 1 ? 1 : unite / 2;
    return true;
}

// Etape Y : les motifs propres aux cases (ParCase::motif), un par motif different de celui de la table.
bool ecrireMotifsDesCases (const compost::Base& base, const Reglages& r, Table& t, std::string& erreur)
{
    t.nbAutres = 0;
    for (int k = 0; k < t.cases; ++k)
    {
        t.motifDe[k] = 0;
        const int m = r.parCase.motif[static_cast<size_t> (caseDuCycle (t, k))] - 1;
        if (m < 0 || m == r.motif)
            continue;
        int j = 0;
        while (j < t.nbAutres && t.autres[j].motif != m)
            ++j;
        if (j == t.nbAutres)
        {
            Table essai;
            if (! ecrireMotif (base, m, essai, erreur))
                return false;
            auto& a = t.autres[t.nbAutres++];
            a.motif = m;
            a.nbFrappes = essai.nbFrappes;
            std::copy (std::begin (essai.frappes), std::end (essai.frappes), std::begin (a.frappes));
            a.noiresMotif = essai.noiresMotif;
            a.basseTenue = essai.basseTenue;
        }
        t.motifDe[k] = static_cast<std::int8_t> (j + 1);
    }
    return true;
}
} // namespace

void appliquerGate (Table& t, int gate) noexcept
{
    const double g = std::clamp (gate, 10, 100) / 100.0;
    t.gateAccords = std::clamp (gate, 10, 100);
    if (g >= 1.0)
        return; // 100 % : les frappes du motif telles quelles (le son d'avant l'etape Y)
    const auto raccourcir = [g] (FrappeTable& f) { f.fin = f.debut + (f.fin - f.debut) * g; };
    for (int i = 0; i < std::clamp (t.nbFrappes, 0, frappesMax); ++i)
        raccourcir (t.frappes[i]);
    for (int j = 0; j < std::clamp (t.nbAutres, 0, accordsMax); ++j)
        for (int i = 0; i < std::clamp (t.autres[j].nbFrappes, 0, frappesMax); ++i)
            raccourcir (t.autres[j].frappes[i]);
}

namespace
{
compost::Composition composerRecette (const compost::Base& base, const Reglages& r, std::string& erreur)
{
    const auto texte = recetteDe (base, r, erreur);
    if (texte.empty())
        return {};
    const auto lu = compost::lireRecette (base, texte);
    if (! lu)
    {
        erreur = lu.erreur;
        return {};
    }
    auto c = compost::composer (base, *lu.valeur);
    if (! c)
        erreur = c.erreur;
    return c;
}
}

std::string accordDeCase (const Reglages& r, int i)
{
    if (i < 0 || i >= r.accords || i >= accordsMax)
        return {};
    if (r.choix.rempli && ! r.choix.heritage)
        return accordDuChoix (r.choix, i);
    return r.chiffrage (i);
}

std::string cleDeNote (const Reglages& r, int i)
{
    const auto accord = accordDeCase (r, i);
    if (accord.empty())
        return {};
    // Etape AI : une partie qui module a ses cases de passage ; une note posee vaut pour ce passage-la.
    return accord + "@" + std::to_string (r.tonique) + "." + std::to_string (r.gamme)
           + (partieModule (r) ? "~" + std::to_string (r.tonalite) + "." + std::to_string (r.passage) + "." + std::to_string (r.toniquePrincipale)
                                     + "." + std::to_string (r.gammePrincipale)
                               : std::string());
}

std::vector<NoteCase> notesQuiValent (const Reglages& r)
{
    std::vector<NoteCase> v;
    for (int i = 0; i < std::min (r.accords, accordsMax); ++i)
    {
        if (! r.parCase.notesImposees (i))
            continue;
        const auto cle = cleDeNote (r, i);
        if (cle.empty() || cle != std::string (r.parCase.noteSur[static_cast<size_t> (i)].data()))
            continue;
        for (int voix = 0; voix < voixTable; ++voix)
            if (const int h = r.parCase.note[static_cast<size_t> (i)][static_cast<size_t> (voix)]; h > 0 && h < 128)
                v.push_back ({ i, voix, h });
    }
    return v;
}

bool conduitePossible (const compost::Base& base, const Reglages& r, std::string& erreur)
{
    const auto c = composerRecette (base, r, erreur);
    return static_cast<bool> (c);
}

namespace
{
constexpr double toleranceTable = 1.0e-3;

// Etape AG : une ligne de la table (dates en cases) passee au swing "sw", puis retriee par debut (tri par insertion :
// la ligne reste presque triee, aucune allocation).
void swinguerLigne (NoteLigne* notes, int n, double noiresCase, double sw) noexcept
{
    if (! (sw > 0.0) || notes == nullptr || ! (noiresCase > 1.0e-9))
        return;
    for (int i = 0; i < n; ++i)
    {
        auto& x = notes[i];
        const double d = x.debut * noiresCase, f = x.fin * noiresCase;
        // Dates en float : tolerance d'un millieme de noire (un triolet est a un douzieme de temps de la grille).
        if (! compost::surGrilleDoubles (d, toleranceTable))
            continue; // triolets, shuffle : deja ternaires (et une note deja deplacee ne bouge plus)
        const double d2 = compost::placerTernaire (d, sw);
        const double f2 = compost::finTernaire (d, f, d2, sw, toleranceTable);
        x.debut = static_cast<float> (d2 / noiresCase);
        x.fin = static_cast<float> (f2 / noiresCase);
    }
    for (int i = 1; i < n; ++i)
        for (int k = i; k > 0 && notes[k].debut < notes[k - 1].debut; --k)
            std::swap (notes[k], notes[k - 1]);
}

// Les frappes d'un motif (dates en part du motif) : seulement s'il a sa propre longueur en noires ; un motif qui dure
// l'accord (plaque) n'a qu'une frappe par accord.
void swinguerFrappes (FrappeTable* frappes, int n, double noiresMotif, double sw) noexcept
{
    if (! (sw > 0.0) || ! (noiresMotif > 1.0e-3))
        return;
    for (int i = 0; i < n; ++i)
    {
        auto& x = frappes[i];
        const double d = x.debut * noiresMotif, f = x.fin * noiresMotif;
        if (! compost::surGrilleDoubles (d, toleranceTable))
            continue;
        const double d2 = compost::placerTernaire (d, sw);
        const double f2 = compost::finTernaire (d, f, d2, sw, toleranceTable);
        x.debut = std::clamp (d2 / noiresMotif, 0.0, 1.0);
        x.fin = std::clamp (f2 / noiresMotif, x.debut, 1.0);
    }
    // La lecture suit les frappes dans l'ordre : un motif qui melangerait doubles croches et triolets reste trie.
    for (int i = 1; i < n; ++i)
        for (int k = i; k > 0 && frappes[k].debut < frappes[k - 1].debut; --k)
            std::swap (frappes[k], frappes[k - 1]);
}
} // namespace

// Etape BE : la ligne de cette partie est-elle retouchee pour ce cycle (jouee telle quelle : ni swing ni groove) ?
static bool retouchee (const Reglages& r, int partie, int cases) noexcept
{
    const int k = rangDeRetouche (partie);
    return k >= 0 && r.retouches.lignes[static_cast<size_t> (k)].n > 0 && r.retouches.lignes[static_cast<size_t> (k)].cases == cases;
}

void appliquerTernaire (Table& t, const Reglages& r) noexcept
{
    const double ternaire = r.ternaire ? 1.0 : 0.0;
    const double batterie = std::max (ternaire, std::clamp (r.batterieSwing, 0, 100) / 100.0);
    const bool basseSurKick = r.batterieBasseKick != basseKickLibre && r.basseJeu > 0 && ! t.basseEcrite && t.nbBatterie > 0;
    const double basse = basseSurKick ? batterie : ternaire;
    if (! (batterie > 0.0))
        return; // ni ternaire ni swing : la table d'avant
    if (grilleEtiree (t))
        return; // etape AL : 6/8, 12/8, 7/8, la grille n'est pas en noires (le 6/8 et le 12/8 sont deja ternaires)
    // Les lignes : la meme case que ecrireLignes (grille de l'hote x mesures par accord, par accords par mesure).
    const double mesure = t.mesureLignes > 0.0 ? t.mesureLignes : 4.0;
    const int temps = std::clamp (tempsGrilleHote (mesure, t.mesureNum, t.mesureDen) * std::clamp (t.mesuresParAccord, 1, 4), 1, 32);
    const double noiresCase = static_cast<double> (temps) / std::max (1, t.accordsParMesure);
    if (! retouchee (r, partieBatterie, t.cases)) // etape BE : jouee telle quelle
        swinguerLigne (t.batterie, std::clamp (t.nbBatterie, 0, notesBatterieMax), noiresCase, batterie);
    if (! retouchee (r, partieBasse, t.cases)) // etape BE : jouee telle quelle
        swinguerLigne (t.basse, std::clamp (t.nbBasse, 0, notesLigneMax), noiresCase, basse);
    if (! retouchee (r, partieArpege, t.cases)) // etape BE : jouee telle quelle
        swinguerLigne (t.arpege, std::clamp (t.nbArpege, 0, notesLigneMax), noiresCase, ternaire);
    if (! retouchee (r, partieMelodie, t.cases)) // etape BE : jouee telle quelle
        swinguerLigne (t.melodie, std::clamp (t.nbMelodie, 0, notesLigneMax), noiresCase, ternaire);
    swinguerLigne (t.ornements, std::clamp (t.nbOrnements, 0, notesLigneMax), noiresCase, ternaire);
    if (! retouchee (r, partieNappe, t.cases)) // etape BE : jouee telle quelle
        swinguerLigne (t.nappe, std::clamp (t.nbNappe, 0, notesLigneMax), noiresCase, ternaire); // etape AN
    if (! retouchee (r, partieContrechant, t.cases)) // etape BE : jouee telle quelle
        swinguerLigne (t.contrechant, std::clamp (t.nbContrechant, 0, notesContrechantMax), noiresCase, ternaire); // etape AO
    // Les motifs d'accords (et la basse du 0.1 qui suit le motif) : en ternaire seulement.
    swinguerFrappes (t.frappes, std::clamp (t.nbFrappes, 0, frappesMax), t.noiresMotif, ternaire);
    for (int j = 0; j < std::clamp (t.nbAutres, 0, accordsMax); ++j)
        swinguerFrappes (t.autres[j].frappes, std::clamp (t.autres[j].nbFrappes, 0, frappesMax), t.autres[j].noiresMotif, ternaire);
}

namespace
{
// Etape AH : la grille de la table (la meme case que ecrireLignes et appliquerTernaire), en noires.
double noiresCaseTable (const Table& t) noexcept
{
    const double mesure = t.mesureLignes > 0.0 ? t.mesureLignes : 4.0;
    const int temps = std::clamp (tempsGrilleHote (mesure, t.mesureNum, t.mesureDen) * std::clamp (t.mesuresParAccord, 1, 4), 1, 32);
    return static_cast<double> (temps) / std::max (1, t.accordsParMesure);
}

// Les gabarits de la mesure de 4 temps ne valent qu'en 4/4 (mesure de l'hote).
compost::Groove grooveDe (const Reglages& r, const Table& t) noexcept
{
    if (grilleEtiree (t))
        return compost::Groove::aucun; // etape AL : 6/8, 12/8, 7/8 (grille qui n'est pas en noires)
    return compost::grooveSelonMesure (static_cast<compost::Groove> (std::clamp (r.groove, 0, nbGrooves - 1)),
                                       t.mesureLignes > 0.0 ? t.mesureLignes : 4.0);
}

void forcesLigne (NoteLigne* notes, int n, double noiresCase, compost::Groove g) noexcept
{
    for (int i = 0; i < n; ++i)
        notes[i].force = static_cast<std::uint8_t> (std::clamp (
            static_cast<int> (std::lround (notes[i].force * compost::forceGroove (notes[i].debut * noiresCase, g, toleranceTable))), 1, 127));
}

void forcesFrappes (FrappeTable* frappes, int n, double noires, compost::Groove g) noexcept
{
    for (int i = 0; i < n; ++i)
        frappes[i].force = std::clamp (static_cast<int> (std::lround (frappes[i].force * compost::forceGroove (frappes[i].debut * noires, g, toleranceTable))), 1, 127);
}

void datesLigne (NoteLigne* notes, int n, double noiresCase, compost::Groove g) noexcept
{
    if (notes == nullptr || ! (noiresCase > 1.0e-9))
        return;
    for (int i = 0; i < n; ++i)
    {
        auto& x = notes[i];
        const double d = x.debut * noiresCase, f = x.fin * noiresCase;
        if (compost::pasDuGroove (d, toleranceTable) < 0)
        {
            // Hors grille (ternaire, triolets) : l'attaque ne bouge pas ; une fin sur la grille suit (pas de chevauchement).
            if (compost::pasDuGroove (f, toleranceTable) >= 0)
                x.fin = static_cast<float> (std::max (d + 1.0e-6, compost::placerGroove (f, g, toleranceTable)) / noiresCase);
            continue;
        }
        const double d2 = std::max (0.0, compost::placerGroove (d, g, toleranceTable));
        double f2 = compost::placerGroove (f, g, toleranceTable);
        if (f2 <= d2 + 1.0e-6)
            f2 = d2 + std::max (1.0e-6, (f - d) * 0.5);
        x.debut = static_cast<float> (d2 / noiresCase);
        x.fin = static_cast<float> (f2 / noiresCase);
    }
    for (int i = 1; i < n; ++i)
        for (int k = i; k > 0 && notes[k].debut < notes[k - 1].debut; --k)
            std::swap (notes[k], notes[k - 1]);
}

void datesFrappes (FrappeTable* frappes, int n, double noires, compost::Groove g) noexcept
{
    if (! (noires > 1.0e-3))
        return;
    for (int i = 0; i < n; ++i)
    {
        auto& x = frappes[i];
        const double d = x.debut * noires, f = x.fin * noires;
        if (compost::pasDuGroove (d, toleranceTable) < 0)
        {
            if (compost::pasDuGroove (f, toleranceTable) >= 0)
                x.fin = std::clamp (std::max (d + 1.0e-6, compost::placerGroove (f, g, toleranceTable)) / noires, x.debut, 1.0);
            continue;
        }
        const double d2 = compost::placerGroove (d, g, toleranceTable);
        const double f2 = compost::placerGroove (f, g, toleranceTable);
        x.debut = std::clamp (d2 / noires, 0.0, 1.0);
        x.fin = std::clamp (std::max (f2, d2 + 1.0e-6) / noires, x.debut, 1.0);
    }
    for (int i = 1; i < n; ++i)
        for (int k = i; k > 0 && frappes[k].debut < frappes[k - 1].debut; --k)
            std::swap (frappes[k], frappes[k - 1]);
}
} // namespace

void grooverForcesTable (Table& t, const Reglages& r) noexcept
{
    const auto g = grooveDe (r, t);
    if (g == compost::Groove::aucun)
        return;
    const double nc = noiresCaseTable (t);
    if (! retouchee (r, partieBatterie, t.cases)) // etape BE : jouee telle quelle
        forcesLigne (t.batterie, std::clamp (t.nbBatterie, 0, notesBatterieMax), nc, g);
    if (! retouchee (r, partieBasse, t.cases)) // etape BE : jouee telle quelle
        forcesLigne (t.basse, std::clamp (t.nbBasse, 0, notesLigneMax), nc, g);
    if (! retouchee (r, partieArpege, t.cases)) // etape BE : jouee telle quelle
        forcesLigne (t.arpege, std::clamp (t.nbArpege, 0, notesLigneMax), nc, g);
    if (! retouchee (r, partieMelodie, t.cases)) // etape BE : jouee telle quelle
        forcesLigne (t.melodie, std::clamp (t.nbMelodie, 0, notesLigneMax), nc, g);
    forcesLigne (t.ornements, std::clamp (t.nbOrnements, 0, notesLigneMax), nc, g);
    if (! retouchee (r, partieNappe, t.cases)) // etape BE : jouee telle quelle
        forcesLigne (t.nappe, std::clamp (t.nbNappe, 0, notesLigneMax), nc, g); // etape AN
    if (! retouchee (r, partieContrechant, t.cases)) // etape BE : jouee telle quelle
        forcesLigne (t.contrechant, std::clamp (t.nbContrechant, 0, notesContrechantMax), nc, g); // etape AO
    // Un motif qui dure l'accord (noiresMotif 0) : ses frappes lues sur la case.
    forcesFrappes (t.frappes, std::clamp (t.nbFrappes, 0, frappesMax), t.noiresMotif > 1.0e-3 ? t.noiresMotif : nc, g);
    for (int j = 0; j < std::clamp (t.nbAutres, 0, accordsMax); ++j)
        forcesFrappes (t.autres[j].frappes, std::clamp (t.autres[j].nbFrappes, 0, frappesMax),
                       t.autres[j].noiresMotif > 1.0e-3 ? t.autres[j].noiresMotif : nc, g);
}

void grooverDatesTable (Table& t, const Reglages& r) noexcept
{
    const auto g = grooveDe (r, t);
    if (g == compost::Groove::aucun)
        return;
    const double nc = noiresCaseTable (t);
    if (! retouchee (r, partieBatterie, t.cases)) // etape BE : jouee telle quelle
        datesLigne (t.batterie, std::clamp (t.nbBatterie, 0, notesBatterieMax), nc, g);
    if (! retouchee (r, partieBasse, t.cases)) // etape BE : jouee telle quelle
        datesLigne (t.basse, std::clamp (t.nbBasse, 0, notesLigneMax), nc, g);
    if (! retouchee (r, partieArpege, t.cases)) // etape BE : jouee telle quelle
        datesLigne (t.arpege, std::clamp (t.nbArpege, 0, notesLigneMax), nc, g);
    if (! retouchee (r, partieMelodie, t.cases)) // etape BE : jouee telle quelle
        datesLigne (t.melodie, std::clamp (t.nbMelodie, 0, notesLigneMax), nc, g);
    datesLigne (t.ornements, std::clamp (t.nbOrnements, 0, notesLigneMax), nc, g);
    if (! retouchee (r, partieNappe, t.cases)) // etape BE : jouee telle quelle
        datesLigne (t.nappe, std::clamp (t.nbNappe, 0, notesLigneMax), nc, g); // etape AN
    if (! retouchee (r, partieContrechant, t.cases)) // etape BE : jouee telle quelle
        datesLigne (t.contrechant, std::clamp (t.nbContrechant, 0, notesContrechantMax), nc, g); // etape AO
    datesFrappes (t.frappes, std::clamp (t.nbFrappes, 0, frappesMax), t.noiresMotif, g);
    for (int j = 0; j < std::clamp (t.nbAutres, 0, accordsMax); ++j)
        datesFrappes (t.autres[j].frappes, std::clamp (t.autres[j].nbFrappes, 0, frappesMax), t.autres[j].noiresMotif, g);
}

// Etape BG (OSC) : la fonction de chaque accord de la table, par la theorie de fonctions du style (son profil), sinon par
// celle de Quinn (savoir/fonctions/quinn.json). Plusieurs etiquettes a egalite : la premiere. Systeme du mode sans
// theorie (pas douze pas) : rien.
static void ecrireFonctions (const compost::Base& base, const compost::Composition& c, Table& t)
{
    for (auto& f : t.fonctions)
        f[0] = 0;
    const auto* mode = base.mode (c.recette.mode);
    const auto* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (s == nullptr)
        return;
    const auto* profil = c.recette.style.empty() ? nullptr : base.profil (c.recette.style);
    const compost::Fonction* fonction = profil != nullptr && ! profil->fonction.empty() ? base.fonction (profil->fonction) : nullptr;
    if (fonction == nullptr)
        fonction = base.fonction ("fonction-quinn");
    if (fonction == nullptr || fonction->systeme != s->id)
        return;
    const int n = std::min ({ t.cases, casesMax, static_cast<int> (c.accords.size()) });
    for (int k = 0; k < n; ++k)
    {
        const auto etiquettes = compost::etiquettesDe (*fonction, compost::degresAccord (*s, c.accords[static_cast<size_t> (k)]));
        if (etiquettes.empty())
            continue;
        const auto& e = etiquettes.front();
        std::memcpy (t.fonctions[k], e.data(), std::min (e.size(), static_cast<size_t> (fonctionMax - 1)));
    }
}

// Etape BH (regle accordage-micro) : l'ecart de chaque classe dans le ton de la table (tonique et mode des reglages,
// ceux de la partie), selon l'accordage choisi. Tempere, ou ton illisible : tout a 0.
void accorderTable (const compost::Base& base, const Reglages& r, Table& t)
{
    t.accordage = 0;
    for (auto& e : t.ecarts)
        e = 0.0f;
    if (r.accordage <= 0 || r.accordage >= nbAccordages || r.gamme < 0 || r.gamme >= nbModes)
        return;
    const auto* mode = base.mode (modesDuPlugin[r.gamme]);
    const auto* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    const auto* a = systeme != nullptr ? compost::accordageDe (*systeme, accordagesDuPlugin[r.accordage]) : nullptr;
    const auto tonique = a != nullptr ? compost::toniqueSimple (*systeme, *mode, ((r.tonique % 12) + 12) % 12) : std::nullopt;
    if (! tonique || systeme->periode != classesAccordage)
        return;
    const auto e = compost::ecartsDuTon (*systeme, *a, mode, *tonique);
    for (int k = 0; k < classesAccordage && k < static_cast<int> (e.size()); ++k)
        t.ecarts[k] = static_cast<float> (e[static_cast<size_t> (k)]);
    t.accordage = r.accordage;
}

bool composerTable (const compost::Base& base, const Reglages& r, Table& t, std::string& erreur)
{
    auto composee = composerRecette (base, r, erreur);
    // Etape Z : des notes imposees devenues impossibles (un autre reglage a change les tessitures ou les sons) ne font
    // pas taire le chef : il compose sans elles et le dit.
    std::string sansImposees;
    if (! composee && ! notesQuiValent (r).empty() && erreur.find ("voix-note-imposee") != std::string::npos)
    {
        sansImposees = erreur;
        auto libre = r;
        libre.parCase.note = {};
        composee = composerRecette (base, libre, erreur);
    }
    if (! composee)
        return false;
    // Etape Y : des accords de durees differentes. La composition est decoupee en cases d'une unite (la plus petite
    // duree du cycle) : un accord qui dure plusieurs unites est repete, et les lignes se calculent sur cette grille.
    Decoupe d;
    if (! decouper (composee, r, d, erreur))
        return false;
    const auto& composition = d.decoupee ? d.composition : composee;
    const Reglages& ru = d.decoupee ? d.reglages : r;
    if (! tableDe (composition, t, erreur))
        return false;
    t.jeuxSons = r.jeuxSons;
    t.variantesSons = r.variantesSons;
    ecrireOrthographe (base, composition, t);
    if (! ecrireMotif (base, r.motif, t, erreur))
        return false;
    t.mesuresParAccord = ru.mesuresParAccord;
    // Champs par case : accord de chaque case de la table, motif propre, gate.
    t.accords = r.accords;
    t.decoupee = d.decoupee;
    for (int k = 0; k < t.cases; ++k)
    {
        const int i = d.decoupee ? d.caseDe[static_cast<size_t> (k)] : k;
        t.caseDe[k] = static_cast<std::int8_t> (i % std::max (1, r.accords));
        t.suite[k] = static_cast<std::int8_t> (d.decoupee ? d.suite[static_cast<size_t> (k)] : 0);
        t.longueur[k] = static_cast<std::int8_t> (d.decoupee ? d.longueur[static_cast<size_t> (k)] : 1);
    }
    if (! ecrireMotifsDesCases (base, r, t, erreur))
        return false;
    appliquerGate (t, r.gateAccords);
    // Une ligne refusee (trop de notes, moteur qui refuse) se tait et le dit ; les accords sont publies quand meme.
    // Etape AE : la courbe de tension, calculee sur la composition d'origine (ses phrases), lue par case de la table.
    std::vector<double> courbe;
    {
        // Etape BG : la courbe est lue aussi sans "tension" (l'OSC envoie la tension de chaque accord) ; elle ne pilote les
        // velocites (nuance) que si la recette le demande.
        const auto co = compost::courbeTension (base, composee, {});
        for (int k = 0; k < t.cases && ! co.empty(); ++k)
        {
            const int i = std::clamp (d.decoupee ? d.caseDe[static_cast<size_t> (k)] : k, 0, static_cast<int> (co.size()) - 1);
            const double v = std::clamp (co[static_cast<size_t> (i)], 0.0, 1.0);
            t.tension[k] = static_cast<std::uint8_t> (std::lround (100.0 * v));
            if (! composee.recette.tension)
                continue;
            courbe.push_back (co[static_cast<size_t> (i)]);
            t.nuance[k] = static_cast<std::uint8_t> (std::clamp (static_cast<int> (std::lround (100.0 * compost::nuance (courbe.back()))), 1, 255));
        }
    }
    ecrireFonctions (base, composition, t);
    // Etape AJ (regle critique-piece) : les verdicts de la conduite des voix, a la premiere case de leur accord.
    // Decoupee : a la premiere case de l'accord, a chaque tour (un cycle de demi-mesures impair se joue deux fois).
    for (const auto& v : composee.realisation.verdicts)
    {
        if (! d.decoupee)
            ajouterRemarque (t, partieAccords, v.accord, v);
        else
            for (int j = 0; j < t.cases; ++j)
                if (d.caseDe[static_cast<size_t> (j)] == v.accord && d.suite[static_cast<size_t> (j)] == 0)
                    ajouterRemarque (t, partieAccords, j, v);
    }
    std::string alerte;
    if (! ecrireLignes (base, composition, ru, t, alerte, courbe))
    {
        if (alerte.size() >= sizeof (t.alerte))
            alerte.resize (sizeof (t.alerte) - 1);
        std::memcpy (t.alerte, alerte.data(), alerte.size());
        t.alerte[alerte.size()] = 0;
    }
    // Etape AF : les ornements d'accords, sur les notes que la lecture joue (motifs, durees et gate poses).
    if (std::string refus; ! ecrireOrnements (base, r, t, refus) && t.alerte[0] == 0)
    {
        refus.resize (std::min (refus.size(), sizeof (t.alerte) - 1));
        std::memcpy (t.alerte, refus.data(), refus.size());
        t.alerte[refus.size()] = 0;
    }
    // Etape DB (regle fx-coupure) : la ligne des ornements s'ecrit apres la coupe des autres lignes, on la coupe ici.
    if (aCoupure (t))
        couperTable (t, t.coupureDebut, t.coupureFin);
    // Etape Y : une basse tenue sur un accord de plusieurs cases tient tout l'accord (pas une note par case).
    if (d.decoupee && r.basseJeu == 1 && ! t.basseEcrite && t.nbBasse > 1)
    {
        int n = 0;
        for (int i = 0; i < t.nbBasse; ++i)
        {
            const auto& x = t.basse[i];
            const int k = static_cast<int> (std::lround (x.debut));
            if (n > 0 && std::abs (x.debut - static_cast<float> (k)) < 1.0e-4f && k > 0 && k < t.cases && suiteDe (t, k) > 0
                && t.basse[n - 1].hauteur == x.hauteur && std::abs (t.basse[n - 1].fin - x.debut) < 1.0e-4f)
            {
                t.basse[n - 1].fin = x.fin;
                continue;
            }
            t.basse[n++] = x;
        }
        t.nbBasse = n;
    }
    // Etape Z : les voix dont la note imposee est jouee telle quelle (pour la portee).
    for (int k = 0; k < t.cases && sansImposees.empty(); ++k)
    {
        const int i = caseDuCycle (t, k);
        t.imposees[k] = 0;
        for (const auto& n : notesQuiValent (r))
            if (n.indice == i && t.hauteurs[k][n.voix] == n.hauteur)
                t.imposees[k] = static_cast<std::uint8_t> (t.imposees[k] | (1u << n.voix));
    }
    if (! sansImposees.empty())
    {
        auto texte = "notes imposees ignorees : " + sansImposees;
        if (t.alerte[0] != 0)
            texte = std::string (t.alerte) + " ; " + texte;
        if (texte.size() >= sizeof (t.alerte))
            texte.resize (sizeof (t.alerte) - 1);
        std::memcpy (t.alerte, texte.data(), texte.size());
        t.alerte[texte.size()] = 0;
    }
    grooverForcesTable (t, r); // etape AH : les forces du groove sur les dates droites
    appliquerTernaire (t, r); // etape AG : en dernier, sur les notes ecrites droit
    grooverDatesTable (t, r); // etape AH : les decalages du groove, apres le ternaire
    erreur.clear();
    t.tonique = r.tonique;
    t.gamme = r.gamme;
    t.accords = r.accords;
    accorderTable (base, r, t); // etape BH
    return true;
}

std::optional<compost::Demande> demandeDe (const compost::Base& base, const Reglages& reglages, std::string& erreur)
{
    // Memes bornes et memes traductions que la recette : on passe par elle, puis on lit sa section. La demande est celle
    // des cases saisies : la progression choisie n'en fait pas partie.
    auto r = reglages;
    r.choix = {};
    const auto texte = recetteDe (base, r, erreur);
    if (texte.empty())
        return std::nullopt;
    const auto lu = compost::lireRecette (base, texte);
    if (! lu)
    {
        erreur = lu.erreur;
        return std::nullopt;
    }
    return compost::demandeDe (*lu.valeur, 0); // celle que composer() fait pour la section
}

Contexte contexteDe (const Reglages& r)
{
    Contexte c;
    c.gamme = r.gamme;
    c.poids = proportions (r.poids);
    c.sons = r.sons;
    c.accords = r.accords;
    c.rythme = r.rythmeHarmonique;
    // Etape AE : la cadence de la partie entre dans la recette (et la liste) quand la tension vaut.
    if (! r.styleAncien && r.energie != energieSans)
    {
        const auto& connues = compost::partiesConnues();
        const auto& id = connues[static_cast<size_t> (std::clamp (r.partie, 0, static_cast<int> (connues.size()) - 1))].first;
        c.cadence = static_cast<int> (std::lround (100.0 * compost::profilPartie (id).cadence));
    }
    // Etape AI : les cases de passage entrent dans la recette (et la liste) quand la partie module.
    if (partieModule (r))
        c.modulation = 1 + r.gammePrincipale + 100 * r.toniquePrincipale + 10000 * (r.passage + 10 * r.tonalite);
    c.rang = r.rang;
    c.graine = r.graine;
    for (int i = 0; i < r.accords && i < accordsMax; ++i) // les cases gardees au-dela du cycle ne comptent pas
        c.cases[static_cast<size_t> (i)] = r.cases[static_cast<size_t> (i)];
    return c;
}

bool memeListe (const Contexte& a, const Contexte& b)
{
    return a.gamme == b.gamme && a.poids == b.poids && a.sons == b.sons && a.accords == b.accords && a.cases == b.cases
           && a.rythme == b.rythme && a.cadence == b.cadence && a.modulation == b.modulation;
}

std::string accordDuChoix (const Choix& c, int i)
{
    if (i < 0 || i >= accordsMax)
        return {};
    const auto& a = c.accords[static_cast<size_t> (i)];
    return std::string (a.data(), ::strnlen (a.data(), a.size()));
}

bool choixValide (const compost::Base& base, const Reglages& r)
{
    const auto& c = r.choix;
    if (! c.rempli || c.heritage || ! (c.contexte == contexteDe (r)))
        return false;
    for (int i = 0; i < r.accords; ++i)
    {
        const auto accord = accordDuChoix (c, i);
        std::string erreur;
        if (accord.empty() || (r.imposee (i) && r.chiffrage (i) != accord) || ! chiffrageLisible (base, r, accord, erreur))
            return false;
    }
    return true;
}

compost::Catalogue catalogueDe (const compost::Base& base, const Reglages& r, std::string& erreur)
{
    const LocaleC localeC; // la recette passe par le lecteur JSON (nombres en "C")
    const auto d = demandeDe (base, r, erreur);
    if (! d)
    {
        compost::Catalogue c;
        c.erreur = erreur;
        return c;
    }
    auto c = compost::catalogue (base, *d, tailleListe);
    erreur = c.erreur;
    return c;
}

bool remplirChoix (const Reglages& r, const std::vector<std::string>& cases, Choix& c)
{
    if (r.accords < 1 || r.accords > accordsMax || cases.size() != static_cast<size_t> (r.accords))
        return false;
    Choix nouveau;
    nouveau.rempli = true;
    nouveau.contexte = contexteDe (r);
    for (int i = 0; i < r.accords; ++i)
    {
        const auto& texte = cases[static_cast<size_t> (i)];
        if (texte.empty() || texte.size() >= static_cast<size_t> (chiffrageMax))
            return false;
        saisir (nouveau.accords[static_cast<size_t> (i)], texte);
        if (accordDuChoix (nouveau, i) != texte)
            return false; // caractere de controle : saisir a laisse la case vide
    }
    c = nouveau;
    return true;
}

bool choisirProgression (const compost::Base& base, const Reglages& r, const compost::Catalogue& liste, Choix& c,
                         std::string& erreur)
{
    const LocaleC localeC;
    auto sans = r;
    sans.choix = {};
    const auto d = demandeDe (base, sans, erreur);
    if (! d)
        return false;
    std::vector<std::string> cases;
    if (r.choix.heritage && r.choix.contexte == contexteDe (r))
    {
        // Etat d'avant le rang : le calcul de composer() avec surprise, graine et le profil du reglage "style" d'alors,
        // qui redonne la progression d'avant.
        auto ancien = sans;
        ancien.styleAncien = true;
        const auto da = demandeDe (base, ancien, erreur);
        if (! da)
            return false;
        const auto p = compost::progression (base, *da);
        if (! p)
        {
            erreur = p.erreur;
            return false;
        }
        for (int i = 0; i < r.accords && i < static_cast<int> (p.pas.size()); ++i)
            cases.push_back (p.pas[static_cast<size_t> (i)].chiffrage);
    }
    else if (! liste || liste.progressions.empty())
    {
        // Pas de liste (catalogue refuse) : le generateur au style mesure, avec la graine.
        auto g = *d;
        g.surprise = 0.5;
        const auto p = compost::progression (base, g);
        if (! p)
        {
            erreur = p.erreur;
            return false;
        }
        for (int i = 0; i < r.accords && i < static_cast<int> (p.pas.size()); ++i)
            cases.push_back (p.pas[static_cast<size_t> (i)].chiffrage);
    }
    else
    {
        const auto choisi = compost::choisirAuRang (base, *d, liste, static_cast<double> (r.rang) / rangEchelle, r.graine != 0);
        if (! choisi)
        {
            erreur = choisi.erreur;
            return false;
        }
        cases = choisi.progression.cases;
    }
    if (! remplirChoix (r, cases, c))
    {
        erreur = "progression choisie hors des bornes (longueur ou chiffrage trop long)";
        return false;
    }
    erreur.clear();
    return true;
}

bool noterStyles (const compost::Base& base, const compost::Demande& d, std::vector<LigneListe>& lignes, std::string& erreur)
{
    const LocaleC localeC;
    std::vector<std::vector<compost::Accord>> progressions;
    for (const auto& l : lignes)
    {
        std::vector<compost::Accord> accords;
        for (size_t i = 0; i < l.cases.size(); ++i)
        {
            const auto* mode = base.mode (d.mode);
            const auto* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
            const auto lu = s != nullptr ? compost::lireAccord (*s, mode->degres, l.cases[i]) : compost::Lu<compost::Accord> {};
            if (! lu)
            {
                erreur = "accord illisible dans la liste : " + l.cases[i];
                return false;
            }
            accords.push_back (*lu.valeur);
        }
        progressions.push_back (std::move (accords));
    }
    const auto sc = compost::scoresStyle (base, d, progressions);
    if (! sc)
    {
        erreur = sc.erreur;
        return false;
    }
    for (int k = 0; k < nbStylesPeses; ++k)
    {
        const auto it = std::find (sc.profils.begin(), sc.profils.end(), stylesPeses[k]);
        if (it == sc.profils.end())
            continue; // style absent de la base : score 0
        const auto s = static_cast<size_t> (it - sc.profils.begin());
        for (size_t i = 0; i < lignes.size(); ++i)
            lignes[i].scores[static_cast<size_t> (k)] = static_cast<float> (sc.scores[i][s]);
    }
    erreur.clear();
    return true;
}

bool noterFamilles (const compost::Base& base, const compost::Demande& d, std::vector<LigneListe>& lignes, std::string& erreur)
{
    const LocaleC localeC;
    const auto* mode = base.mode (d.mode);
    const auto* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (s == nullptr)
    {
        erreur = "mode inconnu : " + d.mode;
        return false;
    }
    for (auto& l : lignes)
    {
        std::vector<compost::Accord> accords;
        for (const auto& c : l.cases)
        {
            const auto lu = compost::lireAccord (*s, mode->degres, c);
            if (! lu)
            {
                erreur = "accord illisible dans la liste : " + c;
                return false;
            }
            accords.push_back (*lu.valeur);
        }
        l.familles = compost::famillesDe (*s, mode->degres, accords, d.boucle);
    }
    erreur.clear();
    return true;
}

bool montreeParFamille (const LigneListe& l, int filtre) noexcept
{
    return filtre < 0 || filtre >= compost::nbFamilles || (l.familles & (1u << filtre)) != 0;
}

bool montreeParFiltre (const LigneListe& l, int filtre) noexcept
{
    return filtre < 0 || filtre >= nbStylesPeses || l.scores[static_cast<size_t> (filtre)] >= static_cast<float> (compost::seuilFiltreStyle);
}

void marquerRotations (std::vector<LigneListe>& lignes)
{
    // La rotation qui commence par le plus petit texte represente la boucle : deux lignes qui ont la meme jouent la meme
    // boucle a partir de deux cases differentes.
    std::map<std::vector<std::string>, int> premieres;
    for (size_t i = 0; i < lignes.size(); ++i)
    {
        const auto& c = lignes[i].cases;
        auto meilleure = c;
        for (size_t k = 1; k < c.size(); ++k)
        {
            std::vector<std::string> r (c.begin() + static_cast<std::ptrdiff_t> (k), c.end());
            r.insert (r.end(), c.begin(), c.begin() + static_cast<std::ptrdiff_t> (k));
            meilleure = std::min (meilleure, r);
        }
        const auto [ou, neuve] = premieres.emplace (meilleure, static_cast<int> (i));
        lignes[i].rotationDe = neuve ? -1 : ou->second;
    }
}

compost::Suggestions suggestionsDe (const compost::Base& base, const Reglages& r, int indice)
{
    const LocaleC localeC; // la recette passe par le lecteur JSON (nombres en "C")
    std::string erreur;
    const auto d = demandeDe (base, r, erreur);
    if (! d)
    {
        compost::Suggestions s;
        s.erreur = erreur;
        return s;
    }
    return compost::suggestions (base, *d, indice);
}

bool dispositionEcoute (const compost::Base& base, const Reglages& r, const std::string& chiffrage, int (&hauteurs)[voixTable])
{
    const auto* mode = r.gamme >= 0 && r.gamme < nbModes ? base.mode (modesDuPlugin[r.gamme]) : nullptr;
    const auto* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (systeme == nullptr || systeme->periode != 12 || chiffrage.empty() || chiffrage.size() >= static_cast<size_t> (chiffrageMax))
        return false;
    const auto ton = compost::toniqueSimple (*systeme, *mode, ((r.tonique % 12) + 12) % 12);
    const auto lu = compost::lireAccord (*systeme, mode->degres, chiffrage);
    if (! ton || ! lu || ! lu.valeur.has_value())
        return false;
    const auto sons = compost::notesAccord (*systeme, *ton, *lu.valeur);
    if (sons.empty())
        return false;
    // La basse : le premier son rendu par le moteur (la note de basse de l'accord), entre mi2 (40) et re#3 (51).
    const int basse = systeme->classeNote (sons.front());
    hauteurs[0] = 40 + ((basse - 40) % 12 + 12) % 12;
    // Le dessus : les autres sons, puis la fondamentale reprise, serres a partir du sol3 (55).
    int dessus[voixTable - 1] {};
    int n = 0;
    for (size_t k = 1; k < sons.size() && n < voixTable - 1; ++k)
        dessus[n++] = systeme->classeNote (sons[k]);
    // Doublure : la fondamentale (dans la liste de la basse vers le haut, elle est a l'indice taille - renversement).
    const auto taille = static_cast<int> (sons.size());
    const int fondamentale = ((taille - lu.valeur->renversement) % taille + taille) % taille;
    while (n < voixTable - 1)
        dessus[n++] = systeme->classeNote (sons[static_cast<size_t> (fondamentale)]);
    int plancher = 55;
    for (int v = 0; v < voixTable - 1; ++v)
    {
        int h = plancher + ((dessus[v] - plancher) % 12 + 12) % 12;
        hauteurs[v + 1] = h;
        plancher = h + 1;
    }
    std::sort (hauteurs + 1, hauteurs + voixTable);
    return true;
}

bool chiffrageLisible (const compost::Base& base, const Reglages& r, const std::string& chiffrage, std::string& erreur)
{
    const auto* mode = r.gamme >= 0 && r.gamme < nbModes ? base.mode (modesDuPlugin[r.gamme]) : nullptr;
    const auto* systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (systeme == nullptr)
    {
        erreur = "mode absent de la base";
        return false;
    }
    if (chiffrage.empty() || chiffrage == "?" || chiffrage.size() >= static_cast<size_t> (chiffrageMax))
    {
        erreur = "chiffrage vide ou trop long";
        return false;
    }
    const auto lu = compost::lireAccord (*systeme, mode->degres, chiffrage);
    erreur = lu ? std::string() : lu.erreur;
    return static_cast<bool> (lu);
}

//==============================================================================
namespace
{
struct ModeDes
{
    const compost::Mode* mode = nullptr;
    const compost::Systeme* systeme = nullptr;
};

ModeDes modeDes (const compost::Base& base, const Reglages& r)
{
    ModeDes m;
    m.mode = r.gamme >= 0 && r.gamme < nbModes ? base.mode (modesDuPlugin[r.gamme]) : nullptr;
    m.systeme = m.mode != nullptr ? base.systeme (m.mode->systeme) : nullptr;
    if (m.systeme == nullptr)
        m.mode = nullptr;
    return m;
}

// Nom court d'un mode : "Eolien (mineur naturel)" devient "Eolien".
std::string nomCourt (const compost::Mode& m)
{
    const auto p = m.nom.find (" (");
    return p == std::string::npos ? m.nom : m.nom.substr (0, p);
}
} // namespace

std::vector<std::string> accordsDuModeDe (const compost::Base& base, const Reglages& r)
{
    std::vector<std::string> liste;
    const auto m = modeDes (base, r);
    if (m.mode == nullptr)
        return liste;
    // En quatre sons, le moteur choisit parmi les triades ET les accords de septieme : on montre les deux.
    for (const int sons : { 3, 4 })
    {
        if (sons == 4 && r.sons != 4)
            break;
        for (const auto& a : compost::accordsDuMode (*m.systeme, m.mode->degres, sons))
            if (auto c = compost::ecrireAccord (*m.systeme, m.mode->degres, a); ! c.empty())
                liste.push_back (std::move (c));
    }
    return liste;
}

std::string chiffrageAffiche (const compost::Base& base, int gamme, const std::string& classique, bool moderne)
{
    if (! moderne || classique.empty())
        return classique;
    Reglages r;
    r.gamme = gamme;
    const auto m = modeDes (base, r);
    if (m.mode == nullptr)
        return classique;
    const auto lu = compost::lireAccord (*m.systeme, m.mode->degres, classique);
    if (! lu || ! compost::accordValide (*m.systeme, *lu.valeur))
        return classique;
    auto texte = compost::ecrireAccordReference (*m.systeme, *lu.valeur);
    return texte.empty() ? classique : texte;
}

std::string classiqueDepuisModerne (const compost::Base& base, int gamme, const std::string& moderne)
{
    Reglages r;
    r.gamme = gamme;
    const auto m = modeDes (base, r);
    if (m.mode == nullptr || moderne.empty())
        return {};
    const auto lu = compost::lireAccordReference (*m.systeme, moderne);
    if (! lu || ! compost::accordValide (*m.systeme, *lu.valeur))
        return {};
    return compost::ecrireAccord (*m.systeme, m.mode->degres, *lu.valeur);
}

std::string grilleDuCycle (const compost::Base& base, const Reglages& r, const Table& t, bool moderne)
{
    const auto m = modeDes (base, r);
    const int accords = std::clamp (r.accords, 1, accordsMax);
    if (m.mode == nullptr || t.cases <= 0 || t.cases > casesMax || t.accords != accords || t.gamme != r.gamme)
        return {};
    std::vector<compost::AccordGrille> cycle;
    for (int i = 0; i < accords; ++i)
    {
        std::string chiffrage;
        for (int k = 0; k < t.cases && chiffrage.empty(); ++k)
            if (caseDuCycle (t, k) == i && suiteDe (t, k) == 0)
                chiffrage = std::string (t.chiffrages[k], strnlen (t.chiffrages[k], chiffrageMax));
        if (chiffrage.empty())
            return {};
        cycle.push_back ({ chiffrage, r.demiMesuresCase (i) });
    }
    return compost::ecrireGrille (*m.systeme, m.mode->degres, compost::grilleDAccords (cycle, 2),
                                  moderne ? compost::Notation::moderne : compost::Notation::classique);
}

CycleDeGrille lireGrilleCycle (const compost::Base& base, const Reglages& r, const std::string& texte, bool moderne)
{
    CycleDeGrille c;
    const auto m = modeDes (base, r);
    if (m.mode == nullptr)
    {
        c.erreur = "mode inconnu";
        return c;
    }
    const auto g = compost::lireGrille (*m.systeme, m.mode->degres, texte, moderne ? compost::Notation::moderne : compost::Notation::classique);
    if (! g)
    {
        c.erreur = g.erreur;
        c.position = g.position;
        return c;
    }
    const auto a = compost::accordsDeGrille (*g.valeur, 2); // en demi-mesures
    if (! a)
    {
        c.erreur = a.erreur;
        return c;
    }
    const auto& accords = *a.valeur;
    if (accords.size() < 2 || static_cast<int> (accords.size()) > accordsMax)
    {
        c.erreur = std::to_string (accords.size()) + " accord(s) : le cycle en a de 2 a " + std::to_string (accordsMax);
        return c;
    }
    int debut = 0; // en demi-mesures
    for (size_t i = 0; i < accords.size(); ++i)
    {
        const auto& x = accords[i];
        const int mesure = debut / 2 + 1;
        debut += x.pas;
        int duree = -1;
        for (int d = 1; d < nbDureesCase; ++d)
            if (demiMesuresDe (d) == x.pas)
                duree = d;
        if (duree < 0)
        {
            c.erreur = "mesure " + std::to_string (mesure) + " : \"" + x.chiffrage + "\" dure " + std::to_string (x.pas)
                       + " demi-mesures ; attendu 1/2, 1, 2 ou 4 mesures";
            return c;
        }
        std::string erreur;
        if (x.chiffrage != "?" && ! chiffrageLisible (base, r, x.chiffrage, erreur))
        {
            c.erreur = "mesure " + std::to_string (mesure) + " : \"" + x.chiffrage + "\" : " + erreur;
            return c;
        }
        c.duree[i] = static_cast<std::int8_t> (x.pas == r.demiMesures() ? dureeCommeProgression : duree);
        if (x.chiffrage != "?")
            saisir (c.cases[i], x.chiffrage);
    }
    c.accords = static_cast<int> (accords.size());
    return c;
}

std::vector<Emprunt> empruntsDe (const compost::Base& base, const Reglages& r)
{
    std::vector<Emprunt> liste;
    const auto m = modeDes (base, r);
    if (m.mode == nullptr)
        return liste;
    const auto& sys = *m.systeme;
    const auto& degres = m.mode->degres;
    const bool septiemes = r.sons == 4; // triades, et en quatre sons les septiemes aussi (comme le moteur)

    // Deux accords sont le meme s'ils ont les memes sons dans le meme ordre (la basse comprise).
    std::vector<std::vector<int>> vus;
    const auto dejaVu = [&] (const compost::Accord& a)
    {
        const auto classes = compost::classesAccord (sys, a);
        if (std::find (vus.begin(), vus.end(), classes) != vus.end())
            return true;
        vus.push_back (classes);
        return false;
    };
    for (const int n : { 3, 4 })
        if (n == 3 || septiemes)
            for (const auto& a : compost::accordsDuMode (sys, degres, n))
                dejaVu (a);

    // Garde un chiffrage s'il se relit dans le mode en un accord neuf.
    const auto ajouter = [&] (const std::string& chiffrage, const std::string& origine)
    {
        if (static_cast<int> (liste.size()) >= empruntsMax || chiffrage.empty() || chiffrage.size() >= static_cast<size_t> (chiffrageMax))
            return;
        const auto lu = compost::lireAccord (sys, degres, chiffrage);
        if (! lu || ! compost::accordValide (sys, *lu.valeur) || dejaVu (*lu.valeur))
            return;
        liste.push_back ({ chiffrage, origine });
    };

    // Dominantes secondaires : V (ou V7) de chaque accord majeur ou mineur du mode, sauf la tonique.
    const auto triades = compost::accordsDuMode (sys, degres, 3);
    for (const auto& cible : triades)
    {
        const auto texte = compost::ecrireAccord (sys, degres, cible);
        const bool nonVisee = texte.find ("°") != std::string::npos || texte.find ("ø") != std::string::npos
                              || texte.find ('+') != std::string::npos;
        if (texte.empty() || nonVisee || cible.fondamentale == triades.front().fondamentale)
            continue;
        ajouter (std::string (septiemes ? "V7/" : "V/") + texte, "dominante secondaire");
    }

    static const char* const paralleles[] = { "ionien", "eolien", "mineur-harmonique", "mixolydien", "dorien",
                                              "phrygien", "lydien", "mineur-melodique" };
    // Les triades de tous les modes paralleles d'abord, puis (en quatre sons) leurs septiemes.
    for (const int n : { 3, 4 })
    {
        if (n == 4 && ! septiemes)
            break;
        for (const auto* id : paralleles)
        {
            const auto* source = base.mode (id);
            if (source == nullptr || source == m.mode || source->systeme != m.mode->systeme)
                continue;
            for (const auto& a : compost::accordsDuMode (sys, source->degres, n))
            {
                // Les accords diminues et augmentes d'un autre mode sont rarement empruntes : on les laisse a la saisie.
                const auto texte = compost::ecrireAccord (sys, degres, a);
                if (texte.find ("°") == std::string::npos && texte.find ('+') == std::string::npos)
                    ajouter (texte, nomCourt (*source));
            }
        }
    }

    return liste;
}

//==============================================================================
std::uint64_t Diffusion::nouvelIdentifiant() noexcept
{
    static std::atomic<std::uint64_t> suivant { 0 };
    return ++suivant;
}

void Diffusion::publier (const Table& t, std::uint64_t auteur)
{
    const juce::SpinLock::ScopedLockType v (verrou);
    table = t;
    table.numero = ++compteur;
    if (table.numero == 0) // apres 4 milliards d'ecritures : 0 veut dire "aucune table" chez le lecteur
        table.numero = ++compteur;
    auteurCourant = auteur;
    numeroSource = t.numero;
}

bool Diffusion::lire (Table& dest, std::uint64_t auteur) noexcept
{
    const juce::SpinLock::ScopedTryLockType v (verrou);
    if (! v.isLocked() || auteur == 0 || auteurCourant.load() != auteur || table.numero == dest.numero)
        return false;
    dest = table;
    return true;
}

Table Diffusion::derniere (std::uint64_t auteur) const
{
    const juce::SpinLock::ScopedLockType v (const_cast<juce::SpinLock&> (verrou));
    return auteur != 0 && auteurCourant.load() == auteur ? table : Table {};
}

bool Diffusion::derniereSi (Table& dest, std::uint64_t auteur) const
{
    const juce::SpinLock::ScopedLockType v (const_cast<juce::SpinLock&> (verrou));
    if (auteur == 0 || auteurCourant.load() != auteur)
    {
        if (dest.cases == 0 && dest.numero == 0)
            return false;
        dest = Table {};
        return true;
    }
    if (table.numero == dest.numero)
        return false;
    dest = table;
    return true;
}

//==============================================================================
Chef::Chef (const compost::Base& b, std::function<bool (Reglages&)> reglages, Diffusion* d, std::function<bool()> meneur,
            std::uint64_t id, std::function<bool (const Choix&, const Choix&)> retenu)
    : juce::Thread ("Compost chef"), base (b), lireReglages (std::move (reglages)), retenir (std::move (retenu)), diffusion (d),
      estMeneur (std::move (meneur)), auteur (id)
{
    startThread (juce::Thread::Priority::low);
}

void Chef::diffuser()
{
    // Meneur et toujours chef (un meneur passe pupitre sans recevoir de bloc reste meneur : il ne diffuse plus).
    Reglages r;
    if (diffusion == nullptr || auteur == 0 || estMeneur == nullptr || ! estMeneur() || ! lireReglages (r))
        return;
    const auto t = derniere();
    if (t.cases > 0 && ! diffusion->aJour (auteur, t.numero))
        diffusion->publier (t, auteur);
}

Chef::~Chef()
{
    // Une composition en cours se termine (quelques dizaines de ms au plus avec les bornes des reglages).
    signalThreadShouldExit();
    notify();
    stopThread (10000);
}

bool Chef::lire (Table& dest) noexcept
{
    const juce::SpinLock::ScopedTryLockType verrou (verrouTable);
    if (! verrou.isLocked() || publiee.numero == dest.numero)
        return false;
    dest = publiee;
    return true;
}

Table Chef::derniere() const
{
    const juce::SpinLock::ScopedLockType verrou (const_cast<juce::SpinLock&> (verrouTable));
    return publiee;
}

bool Chef::derniereSi (Table& dest) const
{
    const juce::SpinLock::ScopedLockType verrou (const_cast<juce::SpinLock&> (verrouTable));
    if (publiee.numero == dest.numero)
        return false;
    dest = publiee;
    return true;
}

std::string Chef::erreur() const
{
    const juce::ScopedLock verrou (verrouEtat);
    return message;
}

std::shared_ptr<const ListeVue> Chef::liste() const
{
    const juce::ScopedLock verrou (verrouEtat);
    return vue;
}

const compost::Catalogue& Chef::catalogueDe (const Reglages& r, std::string& erreur)
{
    // La demande sans le choix, ecrite en texte : la liste se recalcule quand elle change (pas pour le rang, la graine
    // ou la tonique). Hors du fil audio et du fil de message : jusqu'a 0,2 s (8 cases, quatre sons).
    auto sans = r;
    sans.choix = {};
    std::string cle;
    if (const auto d = demandeDe (base, sans, erreur))
    {
        cle = d->profil + "|" + d->mode + "|" + std::to_string (d->sons) + "|" + (d->departTonique ? "t" : "-") + (d->boucle ? "b" : "-")
              + "|" + std::to_string (d->cadence) + "|" + std::to_string (d->phrase) + "|" + std::to_string (d->repetition) + "|"
              + std::to_string (d->acceleration);
        double somme = 0.0;
        for (const auto& [id, w] : d->styles)
            somme += w;
        for (const auto& [id, w] : d->styles) // le melange (proportions), pas les valeurs : meme liste pour 50 % et 100 %
            cle += "|" + id + "=" + std::to_string (somme > 0.0 ? std::llround (w / somme * 10000.0) : 0);
        for (const auto& c : d->cases)
            cle += "|" + c;
        cle += "#";
        for (const auto& e : d->emprunts)
            cle += "|" + e;
    }
    else
        cle = "!" + erreur;
    if (cle == cleCatalogue)
    {
        erreur = erreurCatalogue;
        return catalogue;
    }
    cleCatalogue = cle;
    catalogue = compost_plugin::catalogueDe (base, sans, erreurCatalogue);
    erreur = erreurCatalogue;

    auto nouvelle = std::make_shared<ListeVue>();
    nouvelle->numero = ++numeroListe;
    nouvelle->contexte = contexteDe (r);
    nouvelle->masse = catalogue.masse;
    nouvelle->permises = catalogue.permises;
    nouvelle->complet = catalogue && catalogue.complet();
    nouvelle->erreur = erreurCatalogue;
    double debut = 0.0;
    for (const auto& e : catalogue.progressions)
    {
        nouvelle->lignes.push_back ({ e.cases, e.part, debut, -1, {} });
        debut += e.part;
    }
    marquerRotations (nouvelle->lignes);
    if (const auto d = demandeDe (base, sans, erreur); d && catalogue)
    {
        std::string inutile;
        nouvelle->notee = noterStyles (base, *d, nouvelle->lignes, inutile);
        nouvelle->familles = noterFamilles (base, *d, nouvelle->lignes, inutile);
    }
    erreur = erreurCatalogue;
    const juce::ScopedLock verrou (verrouEtat);
    vue = std::move (nouvelle);
    return catalogue;
}

bool Chef::attendre (int millisecondes)
{
    const auto fin = juce::Time::getMillisecondCounterHiRes() + millisecondes;
    while (juce::Time::getMillisecondCounterHiRes() < fin)
    {
        Reglages courants;
        const bool chef = lireReglages (courants);
        {
            const juce::ScopedLock verrou (verrouEtat);
            if (! chef || (dejaTraite && traites == courants))
                return true;
        }
        notify();
        juce::Thread::sleep (2);
    }
    return false;
}

void Chef::run()
{
    // Le lecteur JSON du moteur (choc, strtod) suit la langue du fil : "0.50" doit se lire pareil chez tous les hotes.
    const LocaleC localeC;
    while (! threadShouldExit())
    {
        Reglages r, encore;
        bool nouveau = false;
        // Deux lectures identiques a quelques ms d'ecart : un preset ou un rappel d'etat qui change plusieurs
        // parametres ne donne pas une composition melangee.
        bool chef = lireReglages (r);
        if (chef)
        {
            wait (5);
            chef = lireReglages (encore);
            if (chef && ! (encore == r))
                continue;
        }
        if (chef)
        {
            const juce::ScopedLock verrou (verrouEtat);
            nouveau = ! dejaTraite || ! (traites == r);
        }
        if (nouveau)
        {
            // Une composition a la fois ; si les reglages bougent pendant ce temps, la boucle repart sur les derniers.
            Table t;
            std::string err;
            // La progression : le choix enregistre s'il vaut encore (compose tout de suite, la liste vient apres), sinon
            // un choix au rang dans la liste, enregistre chez le proprietaire. Choix refuse (un reglage, un etat ou un
            // emplacement arrive) : rien n'est publie, la boucle relit.
            auto compose = r;
            bool ok = true;
            const bool valide = choixValide (base, compose);
            if (! valide)
            {
                const auto& liste = catalogueDe (r, err);
                Choix choisi;
                ok = choisirProgression (base, compose, liste, choisi, err);
                if (ok)
                {
                    compose.choix = choisi;
                    if (retenir != nullptr)
                    {
                        if (! retenir (r.choix, choisi))
                        {
                            wait (5);
                            continue;
                        }
                        r.choix = choisi; // les reglages traites sont ceux du proprietaire maintenant
                    }
                }
            }
            ok = ok && composerTable (base, compose, t, err);
            if (ok)
            {
                const juce::SpinLock::ScopedLockType verrou (verrouTable);
                t.numero = publiee.numero + 1;
                t.auCycle = auCycle.load();
                publiee = t;
            }
            {
                const juce::ScopedLock verrou (verrouEtat);
                message = ok ? std::string() : err;
                traites = r;
                dejaTraite = true;
                diffuser();
            }
            if (valide)
            {
                std::string inutile;
                catalogueDe (r, inutile); // la liste pour l'interface, une fois la table publiee
            }
            continue; // relire tout de suite : la derniere demande gagne
        }
        // Meneur nouveau (le premier chef est parti) ou table pas encore diffusee : les pupitres la recoivent ici.
        diffuser();
        wait (20);
    }
}
}
