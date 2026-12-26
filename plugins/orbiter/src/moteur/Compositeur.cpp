#include "Compositeur.h"
#include "Phrase.h"
#include "Styles.h"

#include "compost/fx.h"
#include "compost/lignes.h"
#include "compost/motifs.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <droz/gen/acid.h>
#include <droz/gen/percs.h>
#include <droz/gen/rare.h>

#include <algorithm>
#include <cmath>

namespace gen
{
namespace
{
using compost::JeuBasse;

const std::vector<JeuBasse>& jeuxBasse()
{
    static const std::vector<JeuBasse> j { JeuBasse::tenue, JeuBasse::pulsee, JeuBasse::fondamentaleQuinte, JeuBasse::octaves,
                                           JeuBasse::croches, JeuBasse::contretemps, JeuBasse::roulante, JeuBasse::psytrance,
                                           JeuBasse::pointee, JeuBasse::dub, JeuBasse::drumAndBass, JeuBasse::hipHop,
                                           JeuBasse::poussee, JeuBasse::reggae, JeuBasse::funk, JeuBasse::slap,
                                           JeuBasse::galop, JeuBasse::tumbao, JeuBasse::bossa, JeuBasse::afrobeat,
                                           JeuBasse::marchante, JeuBasse::fondamentaleQuinteOctave, JeuBasse::arpege135,
                                           JeuBasse::shuffle, JeuBasse::pedale };
    return j;
}

const std::vector<JeuBasse>& jeuxSub()
{
    static const std::vector<JeuBasse> j { JeuBasse::tenue, JeuBasse::pulsee, JeuBasse::dub, JeuBasse::contretemps, JeuBasse::pedale };
    return j;
}

const std::vector<const char*>& motifsAccords()
{
    static const std::vector<const char*> m { "motif-plaque", "motif-blanches", "motif-noires", "motif-croches", "motif-house",
                                              "motif-skank-reggae", "motif-bubble", "motif-funk", "motif-tresillo",
                                              "motif-clave-son-3-2", "motif-folk", "motif-arpege-montant", "motif-ghost" };
    return m;
}

const char* profilDe (const Demande& d)
{
    if (d.style != Style::suit)
        if (const char* p = profilStyle (d.style).profil)
            return p;
    static const char* const ids[12] = { "rock-pop-folk", "style-jazz", "style-blues", "style-latin", "style-folk", "style-soul-funk",
                                         "style-classique", "style-electro", "style-hip-hop", "style-reggae", "style-metal", "style-punk" };
    if (d.styleCosmogony >= 0 && d.styleCosmogony < 12)
        return ids[d.styleCosmogony];
    return "style-electro";
}

/** La grille de Boson en cases de Compost : une ou deux cases par mesure (Compost ne coupe pas plus fin) ; la vraie
    grille sert ensuite a la re-realisation, donc rien n'est perdu a l'ecoute. */
std::vector<std::string> progression (const Harmonie& h, int& accordsParMesure, int& mesures)
{
    mesures = std::max (1, (int) std::ceil (h.cycle / 4.0 - 1.0e-9));
    accordsParMesure = 1;
    for (int i = 0; i < h.nbCases; ++i)
        if (std::fmod (h.cases[(size_t) i].debut, 4.0) > 1.0e-6)
            accordsParMesure = 2;
    const double pas = 4.0 / accordsParMesure;
    std::vector<std::string> p;
    for (int k = 0; k < mesures * accordsParMesure; ++k)
    {
        const int c = h.caseA (k * pas + 1.0e-6);
        p.push_back (chiffrage (h, h.cases[(size_t) std::max (0, c)].accord));
    }
    return p;
}

void filtrerDeuxVoix (std::vector<Note>& notes)
{
    // Garde, a chaque attaque, la note la plus grave et la plus aigue (fondamentale et quinte d'un drone)
    std::vector<Note> garde;
    size_t i = 0;
    while (i < notes.size())
    {
        size_t j = i;
        while (j < notes.size() && std::abs (notes[j].debut - notes[i].debut) < 1.0e-6)
            ++j;
        auto bas = notes[i], haut = notes[i];
        for (size_t k = i; k < j; ++k)
        {
            if (notes[k].hauteur < bas.hauteur) bas = notes[k];
            if (notes[k].hauteur > haut.hauteur) haut = notes[k];
        }
        garde.push_back (bas);
        if (haut.hauteur != bas.hauteur)
            garde.push_back (haut);
        i = j;
    }
    notes = garde;
}

/** Les jeux de basse en doubles croches d'Orbiter : un motif de 4 doubles croches par temps, sur la fondamentale de
    l'accord (octave au-dessus sur les doubles impaires en Roulante). Registre de la basse. */
std::vector<Note> basse16 (const Harmonie& h, int jeu, int bas, int haut)
{
    static const bool motifs[3][4] = { { true, true, true, true },     // roulante : 1 1 1 1
                                       { true, false, true, true },    // galop : x . x x
                                       { false, true, true, true } };  // off-beat psytrance : . x x x (le kick a le temps)
    const int k = std::clamp (jeu - premierJeuOrbiter, 0, 2);
    std::vector<Note> notes;
    const int centre = (bas + haut) / 2;
    for (double t = 0.0; t < h.cycle - 1.0e-9; t += 0.25)
    {
        const int s = (int) std::lround (std::fmod (t, 1.0) * 4.0) % 4;
        if (! motifs[k][s])
            continue;
        const int c = h.caseA (t + 1.0e-6);
        int r = h.fondamentale (h.cases[(size_t) std::max (0, c)].accord);
        while (r < centre - 6) r += 12;
        while (r > centre + 6) r -= 12;
        if (k == 0 && (s % 2) == 1 && r + 12 <= haut + 7)
            r += 12;
        notes.push_back ({ t, t + 0.2, (int16_t) r, (uint8_t) (s == 0 ? 104 : (s == 2 ? 92 : 84)) });
    }
    return notes;
}
} // namespace

void subdiviser (std::vector<Note>& notes, double pas)
{
    if (pas <= 0.0 || notes.empty())
        return;
    std::vector<Note> r;
    for (size_t i = 0; i < notes.size(); ++i)
    {
        const auto& n = notes[i];
        double fin = n.fin;
        if (i + 1 < notes.size() && notes[i + 1].debut > n.debut + 1.0e-6)
            fin = std::max (fin, notes[i + 1].debut);   // la place jusqu'a la note suivante
        const int nb = std::max (1, (int) std::floor ((fin - n.debut) / pas + 1.0e-6));
        if (nb == 1)
        {
            r.push_back (n);
            continue;
        }
        for (int k = 0; k < nb; ++k)
        {
            const double d = n.debut + k * pas;
            r.push_back ({ d, d + pas * 0.85, n.hauteur, (uint8_t) std::clamp (k == 0 ? (int) n.force : (int) n.force - 10, 1, 127) });
        }
    }
    notes = std::move (r);
}

const std::vector<const char*>& jeux (Role r)
{
    static const std::vector<const char*> sub { "Tenue", "Puls\xC3\xA9" "e", "Dub", "Contretemps", "P\xC3\xA9" "dale" };
    static const std::vector<const char*> basse { "Tenue", "Puls\xC3\xA9" "e", "Fondamentale-quinte", "Octaves", "Croches", "Contretemps",
                                                  "Roulante", "Psytrance", "Point\xC3\xA9" "e", "Dub", "Drum and bass", "Hip-hop 808",
                                                  "Pouss\xC3\xA9" "e", "Reggae", "Funk", "Slap", "Galop", "Tumbao", "Bossa", "Afrobeat",
                                                  "Marchante", "1-5-8-5", "1-3-5-3", "Shuffle", "P\xC3\xA9" "dale",
                                                  "Roulante 16e", "Galop 16e", "Off-beat 16e" };
    static const std::vector<const char*> drone { "3 voix", "Fondamentale et quinte", "Large, 4 voix" };
    static const std::vector<const char*> pad { "Ouverte", "Large", "Par accord", "Par mesure", "Serr\xC3\xA9" "e" };
    static const std::vector<const char*> accords { "Plaqu\xC3\xA9", "Blanches", "Noires", "Croches", "House", "Skank", "Bubble",
                                                    "Funk", "Tresillo", "Clave", "Folk", "Arp\xC3\xA8" "ge", "Ghost",
                                                    "Frapp\xC3\xA9" }; // 0.21 : une frappe courte au debut de l'accord
    static const std::vector<const char*> arpege { "Montant", "Descendant", "Montant-descendant", "Aller-retour r\xC3\xA9" "p\xC3\xA9" "t\xC3\xA9",
                                                   "Convergent", "Divergent", "Pivot grave", "Pivot aigu", "Alberti", "M\xC3\xA9" "lang\xC3\xA9" };
    static const std::vector<const char*> lead { "Rondes", "Blanches", "Noires", "Croches", "P\xC3\xA9" "riode", "Sentence" };
    static const std::vector<const char*> contre { "Notes longues", "Compl\xC3\xA9" "mentaire", "R\xC3\xA9" "ponse" };
    static const std::vector<const char*> acidJ (std::begin (droz::gen::nomsFamillesAcid), std::end (droz::gen::nomsFamillesAcid));
    static const std::vector<const char*> percsJ (std::begin (droz::gen::nomsJeuxPercs), std::end (droz::gen::nomsJeuxPercs));
    static const std::vector<const char*> rareJ (std::begin (droz::gen::nomsSortesRare), std::end (droz::gen::nomsSortesRare));
    static const std::vector<const char*> transJ { "Discret", "Transitions", "Plein" };
    switch (r)
    {
        case Role::acid: return acidJ;
        case Role::percs: return percsJ;
        case Role::earcandy: return rareJ;
        case Role::transitions: return transJ;
        case Role::sub: return sub;
        case Role::basse: return basse;
        case Role::drone: return drone;
        case Role::pad: return pad;
        case Role::accords: return accords;
        case Role::arpege: return arpege;
        case Role::lead: return lead;
        case Role::contrechant: return contre;
    }
    return basse;
}

int jeuDefaut (Role r)
{
    switch (r)
    {
        case Role::sub: return 0;
        case Role::basse: return 4;     // croches
        case Role::drone: return 0;
        case Role::pad: return 0;
        case Role::accords: return 0;
        case Role::arpege: return 0;
        case Role::lead: return 3;
        case Role::contrechant: return 1;
        case Role::acid: return 1;
        case Role::percs: return 1;
        case Role::earcandy: return 0;
        case Role::transitions: return 1;
    }
    return 0;
}

std::vector<NoteFonction> enFonctions (const Harmonie& h, const std::vector<Note>& notes)
{
    std::vector<NoteFonction> f;
    f.reserve (notes.size());
    for (const auto& n : notes)
    {
        const int c = h.caseA (n.debut + 1.0e-6);
        const int racine = h.fondamentale (h.cases[(size_t) std::max (0, c)].accord);
        NoteFonction x;
        x.debut = n.debut;
        x.fin = n.fin;
        x.force = n.force;
        x.hauteurOrigine = n.hauteur;
        x.ccA = n.ccA;
        x.ccB = n.ccB;
        x.fixe = n.fixe;
        x.groupe = n.groupe;
        int pas = 0, reste = 0;
        if (! n.fixe)
            h.distance (racine, n.hauteur, pas, reste);
        x.pas = (int16_t) pas;
        x.reste = (int8_t) reste;
        // structure : sur un temps, ou l'attaque d'un accord ; ornement sinon
        const double dansTemps = std::fmod (n.debut, 1.0);
        x.poids = (uint8_t) (dansTemps < 1.0e-6 ? (std::fmod (n.debut, 2.0) < 1.0e-6 ? 0 : 1) : (std::fmod (n.debut, 0.5) < 1.0e-6 ? 2 : 3));
        f.push_back (x);
    }
    return f;
}

namespace
{
/** La hauteur a `pas` notes de gamme au-dessus de la fondamentale de l'accord sous t, la fondamentale prise au plus
    pres de `centre`, plus `octave` octaves. */
int realiser (const Harmonie& h, double t, int pas, int octave, int centre)
{
    const int c = h.caseA (t + 1.0e-6);
    int r = h.fondamentale (h.cases[(size_t) std::max (0, c)].accord);
    while (r < centre - 6) r += 12;
    while (r >= centre + 6) r -= 12;
    return h.hauteur (r, pas, 0) + 12 * octave;
}

Note noteDe (double debut, double fin, int hauteur, int force) noexcept
{
    Note n;
    n.debut = debut;
    n.fin = fin;
    n.hauteur = (int16_t) std::clamp (hauteur, 0, 127);
    n.force = (uint8_t) std::clamp (force, 1, 127);
    return n;
}

int8_t cc7 (int v) noexcept { return (int8_t) (v < 0 ? -1 : std::min (v, 127)); }

/** Le poids d'une note qui vient d'un moteur de libs/droz_gen (0 a 3). */
uint8_t poidsDe (int p) noexcept { return (uint8_t) std::clamp (p, 0, 3); }
} // namespace

Idee composerNouveau (const Demande& d)
{
    Idee idee;
    const auto& h = d.harmonie;
    const int mesures = std::max (1, (int) std::ceil (h.cycle / 4.0 - 1.0e-9));
    const double cycle = mesures * 4.0;
    const auto& rg = d.reglages;
    const int jeu = std::max (0, d.jeu);
    std::vector<Note> notes;
    std::vector<uint8_t> poids;
    const auto ajouter = [&] (const Note& n, int p) { notes.push_back (n); poids.push_back (poidsDe (p)); };
    switch (d.role)
    {
        case Role::acid:
        {
            droz::gen::DemandeAcid a;
            a.famille = (droz::gen::FamilleAcid) std::clamp (jeu, 0, droz::gen::nbFamillesAcid - 1);
            a.pas = rg.acidLongueur > 0 ? 32 : 16;
            a.silences = rg.acidSilences;
            a.slides = rg.acidSlides;
            a.accents = rg.acidAccents;
            a.graine = d.graine;
            for (const auto& e : droz::gen::evenementsAcid (droz::gen::acid (a), mesures))
            {
                auto n = noteDe (e.debut, e.fin, realiser (h, e.debut, e.pas, e.octave, 45), e.force);
                n.ccA = cc7 (e.cc);
                ajouter (n, e.poids);
            }
            break;
        }
        case Role::percs:
        {
            droz::gen::DemandePercs p;
            p.jeu = std::clamp (jeu, 0, droz::gen::nbJeuxPercs - 1);
            p.mesures = mesures;
            p.couleur = (droz::gen::CouleurPercs) std::clamp (rg.percCouleur, 0, 2);
            p.evite = rg.percEvite;
            p.graine = d.graine;
            int rang = 0;
            for (const auto& e : droz::gen::percs (p))
            {
                Note n;
                if (p.couleur == droz::gen::CouleurPercs::bruit)
                {
                    // bruits : trois touches fixes (un Drum Rack ou un synthe de bruit), la hauteur ne suit pas la grille
                    n = noteDe (e.debut, e.fin, 60 + 2 * e.voix, e.force);
                    n.fixe = 1;
                }
                else if (p.couleur == droz::gen::CouleurPercs::pluck)
                {
                    // plucks : les sons de l'accord en tournant, haut (centre 72) ; l'appoint une octave au-dessus
                    static constexpr int tour[4] = { 0, 2, 4, 2 };
                    const int pas = e.voix == 0 ? tour[(rang++) % 4] : (e.voix == 1 ? 4 : 2);
                    n = noteDe (e.debut, e.fin, realiser (h, e.debut, pas, e.voix == 1 ? 1 : 0, 72), e.force);
                }
                else
                {
                    // bois et peau : deux percussions accordees (fondamentale, quinte), registre medium
                    n = noteDe (e.debut, e.fin, realiser (h, e.debut, e.voix == 1 ? 4 : 0, e.voix == 2 ? 1 : 0, 60), e.force);
                }
                n.ccA = cc7 (e.cc);
                n.ccB = cc7 (e.cc2);
                ajouter (n, e.poids);
            }
            break;
        }
        case Role::earcandy:
        {
            droz::gen::DemandeRare r;
            r.sorte = (droz::gen::SorteRare) std::clamp (jeu, 0, droz::gen::nbSortesRare - 1);
            r.mesures = mesures;
            r.graine = d.graine;
            for (const auto& e : droz::gen::rare (r))
            {
                Note n;
                if (e.note)
                    n = noteDe (e.debut, e.fin, realiser (h, e.debut, e.pas, e.octave, 60), e.force); // octave +1 du moteur : autour de do5-do6
                else
                {
                    n = noteDe (e.debut, e.fin, 0, 1);
                    n.hauteur = -1;
                    n.fixe = 1;
                }
                n.ccA = cc7 (e.cc);
                n.groupe = (uint16_t) e.groupe;
                ajouter (n, e.poids);
            }
            break;
        }
        case Role::transitions:
        {
            // dans la boucle : le passage d'une grille a elle-meme (coup inverse, bruit montant), si demande ; les
            // drops de Cosmogony sont ecrits a part (composerDrop) et joues a leur date
            if (! rg.transFins)
                break;
            compost::ContexteFx c;
            c.sections.push_back ({ 0.0, cycle, "boucle", 0.5 });
            c.precedente = c.suivante = "boucle";
            c.energiePrecedente = c.energieSuivante = 0.5;
            compost::ReglagesFx rf;
            static const compost::JeuFx jeux[3] = { compost::JeuFx::discret, compost::JeuFx::transitions, compost::JeuFx::plein };
            rf.jeu = jeux[std::clamp (jeu, 0, 2)];
            rf.montee = 1;
            rf.numero = 0;
            const auto res = compost::composerFx (c, rf);
            for (const auto& n : res.ligne.notes)
            {
                auto x = noteDe (n.debut, n.fin, n.hauteur, n.force);
                x.fixe = 1;
                ajouter (x, 1);
            }
            break;
        }
        case Role::sub: case Role::basse: case Role::drone: case Role::pad: case Role::accords: case Role::arpege:
        case Role::lead: case Role::contrechant: break;
    }
    // tri par date (stable : les rafales restent dans leur ordre)
    std::vector<size_t> ordre (notes.size());
    for (size_t i = 0; i < ordre.size(); ++i) ordre[i] = i;
    std::stable_sort (ordre.begin(), ordre.end(), [&] (size_t a, size_t b) { return notes[a].debut < notes[b].debut; });
    std::vector<Note> triees;
    std::vector<uint8_t> poidsTries;
    for (auto i : ordre)
        if (notes[i].debut < cycle - 1.0e-9)
        {
            auto n = notes[i];
            n.fin = std::min (n.fin, cycle);
            triees.push_back (n);
            poidsTries.push_back (poids[i]);
        }
    idee.cycle = cycle;
    idee.notes = enFonctions (h, triees);
    for (size_t i = 0; i < idee.notes.size(); ++i)
        idee.notes[i].poids = poidsTries[i];
    if (idee.notes.empty() && d.role != Role::transitions)
        idee.erreur = "le moteur n'a rien \xC3\xA9" "crit pour ce r\xC3\xB4le";
    return idee;
}

std::vector<Note> composerDrop (int jeu, int monteeMesures, int intensite)
{
    std::vector<Note> r;
    const int m = std::clamp (monteeMesures, 1, 32);
    const double debutDrop = m * 4.0;
    compost::ContexteFx c;
    c.sections.push_back ({ 0.0, debutDrop, "montee", 0.35 });
    c.sections.push_back ({ debutDrop, debutDrop + 16.0, "drop", std::clamp (0.45 + 0.11 * intensite, 0.5, 1.0) });
    c.precedente = "couplet";
    c.energiePrecedente = 0.35;
    compost::ReglagesFx rf;
    static const compost::JeuFx jeux[3] = { compost::JeuFx::discret, compost::JeuFx::transitions, compost::JeuFx::plein };
    rf.jeu = jeux[std::clamp (jeu, 0, 2)];
    rf.montee = std::min (m, 8);
    rf.numero = 1; // seulement pour que la courbe existe ; le numero joue est `cc_a`
    const auto res = compost::composerFx (c, rf);
    if (! res)
        return r;
    for (const auto& n : res.ligne.notes)
    {
        auto x = noteDe (n.debut - debutDrop, n.fin - debutDrop, n.hauteur, n.force);
        x.fixe = 1;
        r.push_back (x);
    }
    // la courbe : un CC (sans note) a chaque changement, en doubles croches
    for (const auto& msg : compost::messagesFx (res.rampes, debutDrop + 16.0, 0.25))
    {
        Note x;
        x.debut = msg.date - debutDrop;
        x.fin = x.debut + 0.01;
        x.hauteur = -1;
        x.force = 1;
        x.fixe = 1;
        x.ccA = (int8_t) std::clamp (msg.valeur, 0, 127);
        r.push_back (x);
    }
    std::stable_sort (r.begin(), r.end(), [] (const Note& a, const Note& b) { return a.debut < b.debut; });
    if ((int) r.size() > maxNotes)
        r.resize ((size_t) maxNotes);
    return r;
}

Idee composer (const compost::Base& base, const Demande& d)
{
    if (d.role == Role::acid || d.role == Role::percs || d.role == Role::earcandy || d.role == Role::transitions)
        return composerNouveau (d);
    Idee idee;
    const auto& h = d.harmonie;
    compost::Recette r;
    r.tonique = nomTonique (h.tonique + h.transposition);
    r.mode = droz::boson::gamme (h.rangGamme).id;
    r.style = profilDe (d);
    r.graine = d.graine;
    r.temps = 4;
    const auto& rg = d.reglages;
    r.sons = (d.role == Role::accords && rg.quatreSons) ? 4 : 3;
    r.departTonique = false;
    r.boucle = true;
    int aps = 1, mesures = 4;
    compost::SectionRecette s;
    s.nom = "A";
    s.progression = progression (h, aps, mesures);
    s.mesures = mesures;
    s.accords = (int) s.progression.size();
    s.surprise = 0.0;
    r.accordsParMesure = aps;
    r.sections.push_back (s);

    const int jeu = std::max (0, d.jeu);
    const bool jeuOrbiter = d.role == Role::basse && jeu >= premierJeuOrbiter;
    auto& roles = r.roles;
    switch (d.role)
    {
        case Role::sub:
            roles.basse = true;
            roles.reglagesBasse.jeu = jeuxSub()[(size_t) std::min (jeu, (int) jeuxSub().size() - 1)];
            roles.reglagesBasse.jeuDonne = true;
            roles.reglagesBasse.registre = { 28, 43 };
            break;
        case Role::basse:
            roles.basse = true;
            roles.reglagesBasse.jeu = jeuOrbiter ? JeuBasse::pulsee : jeuxBasse()[(size_t) std::min (jeu, (int) jeuxBasse().size() - 1)];
            roles.reglagesBasse.jeuDonne = true;
            roles.reglagesBasse.registre = { 33, 57 };
            if (roles.reglagesBasse.jeu == JeuBasse::marchante)
            {
                roles.reglagesBasse.approche = compost::Approche::diatonique;
                roles.reglagesBasse.approcheDonnee = true;
            }
            if (rg.approche > 0)
            {
                static const compost::Approche a[3] = { compost::Approche::aucune, compost::Approche::diatonique, compost::Approche::chromatique };
                roles.reglagesBasse.approche = a[std::min (rg.approche, 3) - 1];
                roles.reglagesBasse.approcheDonnee = true;
            }
            break;
        case Role::drone:
        case Role::pad:
        {
            roles.nappe = true;
            auto& n = roles.reglagesNappe;
            if (d.role == Role::drone)
            {
                n.voix = jeu == 2 ? 4 : 3;
                n.ouverture = compost::OuvertureNappe::large;
                n.motif = compost::MotifNappe::tenue;
            }
            else
            {
                static const compost::OuvertureNappe ouv[5] = { compost::OuvertureNappe::ouverte, compost::OuvertureNappe::large, compost::OuvertureNappe::ouverte,
                                                                compost::OuvertureNappe::ouverte, compost::OuvertureNappe::serree };
                static const compost::MotifNappe mot[5] = { compost::MotifNappe::tenue, compost::MotifNappe::tenue, compost::MotifNappe::accord,
                                                            compost::MotifNappe::mesure, compost::MotifNappe::tenue };
                const int k = std::min (jeu, 4);
                n.voix = 4;
                n.ouverture = ouv[k];
                n.motif = mot[k];
            }
            static const compost::OuvertureNappe o[3] = { compost::OuvertureNappe::serree, compost::OuvertureNappe::ouverte, compost::OuvertureNappe::large };
            static const compost::MotifNappe mo[3] = { compost::MotifNappe::tenue, compost::MotifNappe::accord, compost::MotifNappe::mesure };
            if (rg.voix >= compost::voixNappeMin)
                n.voix = std::min (rg.voix, compost::voixNappeMax);
            if (rg.ouverture > 0)
                n.ouverture = o[std::min (rg.ouverture, 3) - 1];
            if (rg.rejeu > 0)
                n.motif = mo[std::min (rg.rejeu, 3) - 1];
            n.place = rg.place == 1 ? compost::PlaceNappe::dessus : compost::PlaceNappe::autour;
            break;
        }
        case Role::accords:
            r.motif = jeu >= (int) motifsAccords().size() ? motifsAccords()[0] : motifsAccords()[(size_t) jeu]; // Frappe = Plaque coupe
            break;
        case Role::arpege:
            roles.arpege = true;
            roles.reglagesArpege.ordre = (compost::OrdreArpege) std::min (jeu, 9);
        {
            static const double pas[6] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
            static const char* const vitesses[6] = { "1/4", "1/8", "1/8t", "1/16", "1/16t", "1/32" };
            static const compost::Redemarrage red[4] = { compost::Redemarrage::accord, compost::Redemarrage::mesure,
                                                         compost::Redemarrage::continu, compost::Redemarrage::proche };
            const int v = std::clamp (rg.arpVitesse, 0, 5);
            roles.reglagesArpege.pas = pas[v];
            roles.reglagesArpege.vitesse = vitesses[v];
            roles.reglagesArpege.voix = 1; // sans la basse : le role Basse la joue deja
            roles.reglagesArpege.octaves = std::clamp (rg.arpOctaves, 1, 4);
            roles.reglagesArpege.gate = std::clamp ((double) rg.arpGate, 0.1, 1.5);
            roles.reglagesArpege.redemarrage = red[std::clamp (rg.arpRedemarrage, 0, 3)];
        }
            break;
        case Role::lead:
        case Role::contrechant:
        {
            roles.melodie = true;
            auto& m = roles.reglagesMelodie;
            static const compost::DensiteMelodie dens[6] = { compost::DensiteMelodie::rondes, compost::DensiteMelodie::blanches,
                                                             compost::DensiteMelodie::noires, compost::DensiteMelodie::croches,
                                                             compost::DensiteMelodie::croches, compost::DensiteMelodie::croches };
            static const compost::FormePhrase formes[6] = { compost::FormePhrase::egale, compost::FormePhrase::egale, compost::FormePhrase::aaba,
                                                            compost::FormePhrase::aaba, compost::FormePhrase::periode, compost::FormePhrase::sentence };
            const int k = d.role == Role::lead ? std::min (jeu, 5) : 3;
            m.densite = dens[k];
            m.forme = formes[k];
            // Reponse : elle joue dans le trou de fin de phrase, donc une phrase de 4 mesures au plus (sur 8 mesures, on
            // n'entendait qu'une mesure sur 8)
            const int phraseMax = d.role == Role::contrechant && jeu == 2 ? std::clamp (rg.reponseMax, 1, 8) : 8;
            m.phrase = rg.melPhrase > 0 ? rg.melPhrase : std::clamp (mesures, 1, phraseMax);
            m.passage = std::clamp ((double) rg.melPassage, 0.0, 1.0);
            m.ornements = std::clamp ((double) rg.melOrnements, 0.0, 1.0);
            m.ambitus = std::clamp (rg.melAmbitus, 11, 24);
            m.liees = rg.melLiees;
            m.silences = 0.15;
            if (rg.melForme > 0)
            {
                static const compost::FormePhrase f[7] = { compost::FormePhrase::egale, compost::FormePhrase::ab, compost::FormePhrase::aaba,
                                                           compost::FormePhrase::abac, compost::FormePhrase::periode, compost::FormePhrase::sentence,
                                                           compost::FormePhrase::melangee };
                m.forme = f[std::min (rg.melForme, 7) - 1];
            }
            if (d.role == Role::contrechant)
            {
                roles.contrechant = true;
                roles.reglagesContrechant.jeu = (compost::JeuContrechant) std::min (jeu, 2);
                roles.reglagesContrechant.place = rg.contrePlace == 1 ? compost::PlaceContrechant::dessus : compost::PlaceContrechant::dessous;
                roles.reglagesContrechant.contraire = std::clamp ((double) rg.contreContraire, 0.0, 1.0);
            }
            break;
        }
        case Role::acid: case Role::percs: case Role::earcandy: case Role::transitions: break; // composerNouveau
    }

    const auto comp = compost::composer (base, r);
    if (! comp)
    {
        idee.erreur = comp.erreur;
        return idee;
    }
    std::vector<Note> notes;
    const auto prendre = [&] (const compost::LigneRole& l) {
        for (const auto& n : l.notes)
            notes.push_back ({ n.debut, n.fin, (int16_t) n.hauteur, (uint8_t) std::clamp (n.force, 1, 127) });
    };
    switch (d.role)
    {
        case Role::sub:
        case Role::basse: prendre (comp.basse); break;
        case Role::drone:
        case Role::pad: prendre (comp.nappe); break;
        case Role::arpege: prendre (comp.arpege); break;
        case Role::lead: prendre (comp.melodie); break;
        case Role::contrechant: prendre (comp.contrechant); break;
        case Role::acid: case Role::percs: case Role::earcandy: case Role::transitions: break;
        case Role::accords:
        {
            auto hauteurs = comp.realisation.hauteurs;
            for (auto& v : hauteurs)
                if (v.size() > 3 && ! rg.avecBasse)
                    v.erase (v.begin()); // la voix grave est a la basse
            const auto motif = compost::motifDesAccords (base, comp);
            const double parCase = 4.0 / aps;
            const bool frappe = jeu >= (int) motifsAccords().size(); // 0.21 « Frappe » : le Plaque, coupe a une croche
            for (const auto& n : compost::rythmer (motif, hauteurs, parCase, true))
                notes.push_back ({ n.debut, frappe ? std::min (n.fin, n.debut + 0.5) : n.fin, (int16_t) n.hauteur, (uint8_t) std::clamp (n.force, 1, 127) });
            break;
        }
    }
    if (jeuOrbiter)
        notes = basse16 (h, jeu, 33, 57);
    if ((d.role == Role::basse || d.role == Role::sub) && rg.subdivision > 0 && ! jeuOrbiter)
    {
        static const double pas[4] = { 1.0, 0.5, 0.25, 1.0 / 3.0 };
        std::sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.debut < b.debut; });
        subdiviser (notes, pas[std::min (rg.subdivision, 4) - 1]);
    }
    if (notes.empty())
    {
        idee.erreur = "le moteur n'a rien \xC3\xA9" "crit pour ce r\xC3\xB4le";
        return idee;
    }
    std::sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.debut < b.debut || (! (a.debut < b.debut) && ! (b.debut < a.debut) && a.hauteur < b.hauteur); });
    if (d.role == Role::drone)
    {
        for (auto& n : notes)
            n.hauteur = (int16_t) (n.hauteur - 12);
        if (d.jeu == 1)
            filtrerDeuxVoix (notes);
    }
    // Ce que le moteur a ecrit au-dela du cycle (il compose sur des mesures entieres) est replie dans le cycle
    const double cycle = mesures * 4.0;
    notes.erase (std::remove_if (notes.begin(), notes.end(), [cycle] (const Note& n) { return n.debut >= cycle - 1.0e-9; }), notes.end());
    for (auto& n : notes)
        n.fin = std::min (n.fin, cycle);
    idee.cycle = cycle;
    idee.notes = enFonctions (h, notes);
    // 0.21 : le plan de phrase (A A A B sur la grille, variation selon l'accord, liaisons)
    if (d.role == Role::sub || d.role == Role::basse || d.role == Role::pad || d.role == Role::accords || d.role == Role::arpege)
        appliquerPhrase (idee.notes, h, mesures, (PlanPhrase) std::clamp (rg.planPhrase, 0, nbPlansPhrase - 1), rg.liaisons,
                         d.role == Role::pad || d.role == Role::accords, d.graine,
                         d.role == Role::accords && std::max (0, d.jeu) >= (int) motifsAccords().size());
    return idee;
}
} // namespace gen
