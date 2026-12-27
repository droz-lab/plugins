// De l'idee a la table jouee : re-realisation sur la grille courante, Vie, energie (5 paliers), drops, octave.
// Markov : variante de l'idee apprise sur elle-meme. C++ pur ; alloue seulement dans markov().
#pragma once

#include "Compositeur.h"
#include "Styles.h"
#include "Harmonie.h"
#include "Types.h"

#include <droz/gen/rare.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace gen
{
/** Hachage deterministe (splitmix64) : meme entree, meme sortie, sur toutes les machines. */
inline uint64_t hacher (uint64_t x) noexcept
{
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

inline double tirage (uint64_t graine, uint64_t a, uint64_t b) noexcept
{
    return (double) (hacher (graine ^ hacher (a * 0x100000001B3ull + b)) >> 11) * (1.0 / 9007199254740992.0);
}

struct Jeu
{
    Role role = Role::basse;
    float vie = 0.4f;           // 0 a 1
    int octave = 0;             // -3 a +3
    float energie = 0.5f;       // 0 a 1 (bus, generale ou fixe)
    droz::boson::PhaseDrop drop = droz::boson::PhaseDrop::aucun;
    uint64_t graine = 1;
    Style style = Style::suit;  // le style joue : couleur de la trajectoire (paliers, vie)
    int kick = 0;               // 0 ignore, 1 suit, 2 evite (frappes de kick du Drum Sequencer)
    uint16_t kicks = 0;         // les doubles-croches de la mesure ou le kick a frappe (bit n = n-ieme double-croche)
    ReglagesVie detail;         // les doses de Vie par sorte de variation
    bool glide = false;         // deux notes qui se suivent se chevauchent (portamento d'un synthe mono en legato)
    uint16_t autres = 0;        // ear candy : doubles-croches de la derniere mesure prises par les autres pistes (Boson)
    float rarete = 0.6f;        // ear candy : 0 un objet par mesure, 1 un toutes les 16 mesures
};

/** La double-croche (0-15) d'une position, dans sa mesure de 4 noires. */
inline int seizieme (double t) noexcept
{
    const double m = std::fmod (std::max (0.0, t), 4.0);
    return (int) std::lround (m * 4.0) % 16;
}
inline bool surKick (uint16_t kicks, double t) noexcept { return ((static_cast<unsigned> (kicks) >> static_cast<unsigned> (seizieme (t))) & 1u) != 0u; }

inline int palier (float energie) noexcept { return std::clamp ((int) std::floor (energie * 5.0f), 0, 4); }

inline bool monophonique (Role r) noexcept
{
    return r == Role::sub || r == Role::basse || r == Role::arpege || r == Role::lead || r == Role::contrechant || r == Role::acid;
}

/** Markov d'ordre 1 sur les intervalles (en pas de gamme) d'une ligne monophonique : meme rythme, autres hauteurs,
    qui ressemblent a l'idee. Bornee au registre de l'idee. */
inline void markov (Idee& idee, uint64_t graine, double temperature = 0.6)
{
    auto& n = idee.notes;
    if (n.size() < 4)
        return;
    int lo = n[0].pas, hi = n[0].pas;
    std::vector<int> intervalles;
    for (size_t i = 1; i < n.size(); ++i)
    {
        intervalles.push_back (std::clamp (n[i].pas - n[i - 1].pas, -7, 7));
        lo = std::min<int> (lo, n[i].pas);
        hi = std::max<int> (hi, n[i].pas);
    }
    // table de transitions : intervalle precedent -> intervalle suivant (15 x 15)
    double t[15][15] {};
    for (size_t i = 1; i < intervalles.size(); ++i)
        t[intervalles[i - 1] + 7][intervalles[i] + 7] += 1.0;
    int prec = intervalles[0];
    int pas = n[0].pas;
    for (size_t i = 1; i < n.size(); ++i)
    {
        double poids[15] {};
        double somme = 0.0;
        for (int k = 0; k < 15; ++k)
        {
            // temperature : melange avec une loi douce (petits intervalles)
            const double doux = 1.0 / (1.0 + std::abs (k - 7));
            poids[k] = (1.0 - temperature) * t[prec + 7][k] + temperature * doux;
            const int cible = pas + (k - 7);
            if (cible < lo || cible > hi)
                poids[k] = 0.0;
            somme += poids[k];
        }
        int choisi = 7;
        if (somme > 0.0)
        {
            double x = tirage (graine, 77, i) * somme;
            for (int k = 0; k < 15; ++k)
            {
                x -= poids[k];
                if (x <= 0.0) { choisi = k; break; }
            }
        }
        const int iv = choisi - 7;
        pas += iv;
        prec = iv;
        // les notes de structure restent sur un son de l'accord (0, 2, 4 pas modulo la gamme)
        if (n[i].poids == 0)
        {
            const int nb = 7;
            const int mod = ((pas % nb) + nb) % nb;
            if (mod == 1 || mod == 3) pas -= 1;
            else if (mod == 5) pas -= 1;
            else if (mod == 6) pas += 1;
        }
        n[i].hauteurOrigine = (int16_t) (n[i].hauteurOrigine + (pas - n[i].pas) * 2); // registre approche
        n[i].pas = (int16_t) pas;
        n[i].reste = 0;
    }
}

/** Remplit la table jouee pour le cycle numero `cycleNo` (l'evolution en depend : forme A A B A sur 4 cycles). */
/** 21/12 (Zomban) : mode Gamme d'Orbiter : chaque note hors de la gamme (passage chromatique, accord emprunte,
    ornement) descend ou monte vers la note de gamme la plus proche (a egalite : celle du dessous). */
inline void rangerDansLaGamme (Table& t, const Harmonie& h) noexcept
{
    if (h.masque == 0)
        return;
    for (int i = 0; i < t.nb; ++i)
    {
        auto& n = t.notes[(size_t) i];
        if (n.hauteur < 0 || h.dansGamme (((n.hauteur % 12) + 12) % 12))
            continue;
        for (int d = 1; d < 12; ++d)
        {
            if (n.hauteur - d >= 0 && h.dansGamme ((((n.hauteur - d) % 12) + 12) % 12))
            {
                n.hauteur = (int16_t) (n.hauteur - d);
                break;
            }
            if (n.hauteur + d <= 127 && h.dansGamme ((((n.hauteur + d) % 12) + 12) % 12))
            {
                n.hauteur = (int16_t) (n.hauteur + d);
                break;
            }
        }
    }
}

inline void interpreter (const Idee& idee, const Harmonie& h, const Jeu& j, uint32_t cycleNo, Table& out) noexcept
{
    out.nb = 0;
    out.cycle = h.cycle > 0.0 ? h.cycle : 16.0;
    if (idee.notes.empty() || idee.cycle <= 0.0)
        return;
    using droz::boson::PhaseDrop;
    const Role r = j.role;
    // Drops : la respiration fait taire tout sauf le drone et l'ear candy ; la montee fait taire le sub. Les transitions
    // jouent la montee et l'impact a part (composerDrop, a la date de l'impact) : la boucle se tait pendant le drop.
    // 0.9.1 : la respiration n'est plus jouee ici (le processeur la joue a la note pres) ; gardee pour les anciens appels
    if (j.drop == PhaseDrop::respiration && r != Role::drone && r != Role::earcandy)
        return;
    if (j.drop != PhaseDrop::aucun && r == Role::transitions)
        return;
    if (j.drop == PhaseDrop::montee && r == Role::sub)
        return;
    int p = palier (j.energie);
    if (j.drop == PhaseDrop::impact)
        p = 4;
    if (j.drop == PhaseDrop::montee && (r == Role::arpege || r == Role::lead || r == Role::accords))
        p = std::max (p, 3);
    // Couleur du style : l'ambient reste aere, la tech tient son pouls, le dubstep laisse de l'air au lead et a l'arpege
    // 0.19 : la carte du style (Styles.h)
    const auto& ps = profilStyle (j.style);
    p = std::min (p, ps.palierMax);
    if (r == Role::lead || r == Role::arpege || r == Role::accords)
        p = std::min (p, ps.palierMelodie);
    if (r == Role::basse || r == Role::arpege)
        p = std::max (p, ps.palierPouls);
    // Densite : les notes d'ornement partent d'abord ; jamais plus fin que le plus simple de l'idee
    int minPoids = 3;
    for (const auto& n : idee.notes)
        minPoids = std::min<int> (minPoids, n.poids);
    const int permis = std::max (p, minPoids);
    // 22/12 : une idee de 3 notes ou moins (sub, nappes) ne perd pas ses notes de structure aux silences de la Vie :
    // sinon une instance sur trente se taisait tout un tour (tirages qui tombent tous sur « silence »)
    int notesJouables = 0;
    for (const auto& n : idee.notes)
        notesJouables += (n.poids <= permis && n.groupe == 0) ? 1 : 0;
    const bool silencesStructure = notesJouables > 3;
    const double vel = (0.72 + 0.1 * p) * ps.velocite;
    // Evolution : un groupe de L cycles (4 par defaut : A A B A) ; le cycle du milieu est B. Memoire : les variations
    // d'un groupe reviennent tous les P groupes (P = 1 : les memes a chaque groupe).
    const auto& dv = j.detail;
    const uint32_t L = (uint32_t) std::max (0, dv.evolution);
    uint32_t groupe = L > 0 ? cycleNo / L : 0u;
    const bool B = L >= 2 && (cycleNo % L) == L / 2u;
    if (dv.memoire > 0.0f)
        groupe %= (uint32_t) std::max (1, (int) std::lround (1.0 + (1.0 - std::clamp ((double) dv.memoire, 0.0, 1.0)) * 7.0));
    const uint64_t g = hacher (j.graine ^ (0xA5A5ull + groupe * 0x9E37ull + (B ? 0x51ull : 0ull)));
    const double vie = std::clamp ((double) j.vie, 0.0, 1.0) * (B ? 1.5 : 1.0) * ps.vie;
    const int octaveRole = (r == Role::arpege && p == 4) ? 12 : 0;
    // Ear candy : chaque objet joue ou se tait en entier, selon la Rarete (tire a chaque tour) et selon que sa place
    // est prise par une autre piste dans la derniere mesure
    int objets = 0;
    for (const auto& nf : idee.notes)
        objets = std::max<int> (objets, nf.groupe);
    uint64_t objetDecide = 0, objetTait = 0;
    const int mesuresIdee = std::max (1, (int) std::lround (idee.cycle / 4.0));
    const double chance = droz::gen::chanceObjet (j.rarete, mesuresIdee, std::max (1, objets));

    for (double base = 0.0; base < out.cycle - 1.0e-9; base += idee.cycle)
    {
        for (size_t i = 0; i < idee.notes.size() && out.nb < maxNotes; ++i)
        {
            const auto& nf = idee.notes[i];
            if (nf.groupe > 0 && nf.groupe < 64)
            {
                const uint64_t bit = 1ull << nf.groupe;
                if ((objetDecide & bit) == 0)
                {
                    objetDecide |= bit;
                    const bool joue = tirage (j.graine ^ 0xCA4DBull, nf.groupe, (uint64_t) cycleNo * 64u + (uint64_t) (base / std::max (1.0, idee.cycle)))
                                      < chance;
                    const bool prise = (j.autres >> (unsigned) seizieme (nf.debut) & 1u) != 0u;
                    if (! joue || prise)
                        objetTait |= bit;
                }
                if ((objetTait & bit) != 0)
                    continue;
            }
            if (nf.poids > permis)
                continue;
            double debut = base + nf.debut;
            if (debut >= out.cycle - 1.0e-9)
                break;
            double fin = std::min (base + nf.fin, out.cycle);
            int pas = nf.pas;
            int force = (int) std::lround (nf.force * vel);
            if (nf.fixe)
            {
                // hauteur fixe (frappes, bruits) ou CC seuls (rafale) : ni variation tonale, ni octave
                if (nf.hauteurOrigine >= 0 && r == Role::percs && j.kick != 0 && j.kicks != 0 && surKick (j.kicks, debut))
                    continue;
                auto& n = out.notes[(size_t) out.nb++];
                n = {};
                const double swf = retardSwing (ps.swing, debut); // 0.19 : swing du style
                n.debut = std::min (debut + swf, out.cycle - 0.01);
                n.fin = std::min (std::max (fin + swf, n.debut + 0.01), out.cycle);
                n.hauteur = nf.hauteurOrigine < 0 ? (int16_t) -1 : nf.hauteurOrigine;
                n.force = (uint8_t) std::clamp (force, 1, 127);
                n.ccA = nf.ccA;
                n.ccB = nf.ccB;
                n.fixe = 1;
                n.groupe = nf.groupe;
                continue;
            }
            // Vie : chaque sorte de variation a sa dose (detail), le potard Vie les dose toutes. Ornements et notes de
            // passage bougent plus que la structure. Pas de variation de hauteur sur les tenues polyphoniques.
            const bool mono = monophonique (r);
            const auto t = [&] (uint64_t a) { return tirage (g, i * 131u + a, (uint64_t) (base * 16.0)); };
            int ornement = 0;              // 1 appoggiature avant la note, 2 fantome avant la note
            bool doubler = false;
            if (vie > 0.0)
            {
                const bool structure = nf.poids == 0;
                if ((mono || r == Role::accords) && (! structure || silencesStructure) && t (1) < vie * dv.silences * (structure ? 0.12 : 0.45))
                    continue;                                                  // un silence
                if (mono && t (2) < vie * dv.tonales * (structure ? 0.1 : 0.35))
                {
                    const int sens = t (3) < 0.5 ? -1 : 1;
                    if ((r == Role::lead || r == Role::arpege) && t (4) < 0.3)
                        pas += 7 * sens;                                       // un saut d'octave (7 notes)
                    else
                        pas += sens;                                           // une note voisine
                }
                if (mono && t (5) < vie * dv.rythme * 0.3)
                {
                    const double y = t (6), duree = fin - debut;
                    if (y < 0.35 && debut >= 0.25 - 1.0e-9)
                        debut -= 0.25;                                         // anticipation
                    else if (y < 0.6 && duree >= 0.5 - 1.0e-9)
                        debut += 0.25;                                         // retard, syncope
                    else if (duree >= 0.5 - 1.0e-9)
                        doubler = true;                                        // deux doubles croches
                }
                if (dv.velocite > 0.0f)
                {
                    double f = 1.0 + (t (7) * 2.0 - 1.0) * 0.35 * vie * dv.velocite;
                    if (std::fmod (debut, 1.0) < 1.0e-6)
                        f *= 1.0 + 0.12 * vie * dv.velocite;                   // le temps un peu plus appuye
                    force = (int) std::lround (force * f);
                }
                if (dv.longueur > 0.0f && mono)
                {
                    const double k = 1.0 - (0.65 * t (8) - 0.15) * vie * dv.longueur; // plus court, parfois plus lie
                    fin = debut + std::max (0.05, (fin - debut) * k);
                }
                if (dv.humain > 0.0f)
                    debut = std::max (0.0, debut + (t (9) * 2.0 - 1.0) * 0.03 * vie * dv.humain); // quelques ms
                if (mono && t (10) < vie * dv.ornements * (structure ? 0.25 : 0.08) && debut >= 0.125)
                    ornement = (r == Role::basse || r == Role::sub) ? 2 : 1;
                debut = std::min (debut, out.cycle - 0.03);
                fin = std::max (fin, debut + 0.03);
            }
            // Kick du Drum Sequencer (sub et basse) : suivre = la structure et les frappes ; eviter = laisser la place
            const bool basse = r == Role::basse || r == Role::sub;
            double debutJoue = debut;
            {
                // 0.19 : swing du style (doubles-croches de contretemps en retard)
                const double sw = retardSwing (ps.swing, debut);
                if (sw > 0.0)
                {
                    debutJoue = std::min (debut + sw, out.cycle - 0.03);
                    fin = std::min (fin + sw, out.cycle);
                }
            }
            // Percs synthe : un kick du Drum Sequencer prend toujours la place (Suit ou Evite)
            if (r == Role::percs && j.kick != 0 && j.kicks != 0 && surKick (j.kicks, debut))
                continue;
            if (basse && j.kick != 0 && j.kicks != 0)
            {
                const bool sur = surKick (j.kicks, debut);
                if (j.kick == 1 && ! sur && nf.poids > 0)
                    continue;
                if (j.kick == 2 && sur)
                {
                    if (fin - debut <= 0.5 + 1.0e-9)
                        continue;
                    debutJoue = debut + 0.25; // une note longue part juste apres le kick
                }
            }
            const int c = h.caseA (debut + 1.0e-6);
            const int racine = h.fondamentale (h.cases[(size_t) std::max (0, c)].accord);
            int hauteur = h.hauteur (racine, pas, nf.reste);
            // garder le registre de l'idee : l'octave la plus proche de la hauteur d'origine
            while (hauteur - nf.hauteurOrigine > 6) hauteur -= 12;
            while (nf.hauteurOrigine - hauteur > 6) hauteur += 12;
            // 0.21 : l'octave choisie pour l'accord dans Cosmogony (Accord::octave, -2 a +2) deplace la partie sous cet accord
            const int octaveAccord = std::clamp ((int) h.cases[(size_t) std::max (0, c)].accord.octave, -2, 2);
            hauteur += 12 * (std::clamp (j.octave, -3, 3) + octaveAccord) + octaveRole;
            if (hauteur < 0 || hauteur > 127)
                continue;
            // une note qui deborde sur l'accord suivant est coupee a la fin de la case pour les roles mobiles
            if (monophonique (r) && r != Role::sub && ! nf.liee)
            {
                const auto& cc = h.cases[(size_t) std::max (0, c)];
                const double finCase = cc.debut + cc.duree;
                if (fin > finCase + 1.0e-9 && std::fmod (debut, out.cycle) < finCase)
                    fin = std::max (debut + 0.05, finCase);
            }
            if (ornement != 0 && out.nb < maxNotes - 1)
            {
                auto& o = out.notes[(size_t) out.nb++];
                o = {};
                const double avant = ornement == 2 ? 0.25 : 0.125;
                o.debut = std::max (0.0, debutJoue - avant);
                o.fin = debutJoue - 0.01;
                o.hauteur = (int16_t) std::clamp (ornement == 2 ? hauteur : h.pasDeGamme (hauteur, 1), 0, 127);
                o.force = (uint8_t) std::clamp ((int) (force * (ornement == 2 ? 0.45 : 0.7)), 1, 127);
            }
            const double finJouee = std::max (fin, debutJoue + 0.02);
            if (doubler && out.nb < maxNotes - 1)
            {
                const double milieu = debutJoue + (finJouee - debutJoue) * 0.5;
                auto& a = out.notes[(size_t) out.nb++];
                a = {};
                a.ccA = nf.ccA;
                a.ccB = nf.ccB;
                a.debut = debutJoue;
                a.fin = milieu - 0.01;
                a.hauteur = (int16_t) hauteur;
                a.force = (uint8_t) std::clamp (force, 1, 127);
                auto& b2 = out.notes[(size_t) out.nb++];
                b2 = {};
                b2.ccA = nf.ccA;
                b2.ccB = nf.ccB;
                b2.debut = milieu;
                b2.fin = finJouee;
                b2.hauteur = (int16_t) hauteur;
                b2.force = (uint8_t) std::clamp (force - 12, 1, 127);
                continue;
            }
            auto& n = out.notes[(size_t) out.nb++];
            n = {};
            n.ccA = nf.ccA;
            n.ccB = nf.ccB;
            n.groupe = nf.groupe;
            n.debut = debutJoue;
            n.fin = finJouee;
            n.hauteur = (int16_t) hauteur;
            n.force = (uint8_t) std::clamp (force, 1, 127);
        }
    }

    // Glide : une note tient jusqu'a l'attaque de la suivante (un peu apres), pour le portamento d'un synthe mono
    if (j.glide && monophonique (r))
        for (int i = 0; i < out.nb; ++i)
        {
            auto& a = out.notes[(size_t) i];
            int suivante = -1;
            for (int k = 0; k < out.nb; ++k)
                if (out.notes[(size_t) k].debut > a.debut + 1.0e-6 && (suivante < 0 || out.notes[(size_t) k].debut < out.notes[(size_t) suivante].debut))
                    suivante = k;
            if (suivante >= 0)
            {
                const auto& b2 = out.notes[(size_t) suivante];
                if (b2.hauteur != a.hauteur && b2.debut - a.fin < 0.5)
                    a.fin = std::min (out.cycle, b2.debut + 0.06);
            }
        }

    // Suivre : une frappe sans note de basse recoit la fondamentale de l'accord (croche, registre de l'idee)
    if ((r == Role::basse || r == Role::sub) && j.kick == 1 && j.kicks != 0 && out.nb > 0)
    {
        const int nbAvant = out.nb;
        int registre = 0;
        for (int i = 0; i < nbAvant; ++i)
            registre += out.notes[(size_t) i].hauteur;
        registre /= nbAvant;
        for (double t = 0.0; t < out.cycle - 1.0e-9 && out.nb < maxNotes; t += 0.25)
        {
            if (! surKick (j.kicks, t))
                continue;
            bool occupe = false;
            for (int i = 0; i < nbAvant && ! occupe; ++i)
                occupe = out.notes[(size_t) i].debut <= t + 1.0e-6 && out.notes[(size_t) i].fin > t + 1.0e-6;
            if (occupe)
                continue;
            const int c = h.caseA (t + 1.0e-6);
            int hauteur = h.fondamentale (h.cases[(size_t) std::max (0, c)].accord);
            while (hauteur - registre > 6) hauteur -= 12;
            while (registre - hauteur > 6) hauteur += 12;
            if (hauteur < 0 || hauteur > 127)
                continue;
            auto& n = out.notes[(size_t) out.nb++];
            n = {};
            n.debut = t;
            n.fin = t + 0.5;
            n.hauteur = (int16_t) hauteur;
            n.force = (uint8_t) std::clamp ((int) std::lround (100 * vel), 1, 127);
        }
    }
}
} // namespace gen
