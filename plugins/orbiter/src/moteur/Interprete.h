// De l'idee a la table jouee : re-realisation sur la grille courante, Vie, energie (5 paliers), drops, octave.
// Markov : variante de l'idee apprise sur elle-meme. C++ pur ; alloue seulement dans markov().
#pragma once

#include "Compositeur.h"
#include "Harmonie.h"
#include "Types.h"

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
    return r == Role::sub || r == Role::basse || r == Role::arpege || r == Role::lead || r == Role::contrechant;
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
inline void interpreter (const Idee& idee, const Harmonie& h, const Jeu& j, uint32_t cycleNo, Table& out) noexcept
{
    out.nb = 0;
    out.cycle = h.cycle > 0.0 ? h.cycle : 16.0;
    if (idee.notes.empty() || idee.cycle <= 0.0)
        return;
    using droz::boson::PhaseDrop;
    const Role r = j.role;
    // Drops : la respiration fait taire tout sauf le drone ; la montee fait taire le sub
    if (j.drop == PhaseDrop::respiration && r != Role::drone)
        return;
    if (j.drop == PhaseDrop::montee && r == Role::sub)
        return;
    int p = palier (j.energie);
    if (j.drop == PhaseDrop::impact)
        p = 4;
    if (j.drop == PhaseDrop::montee && (r == Role::arpege || r == Role::lead || r == Role::accords))
        p = std::max (p, 3);
    // Couleur du style : l'ambient reste aere, la tech tient son pouls, le dubstep laisse de l'air au lead et a l'arpege
    switch (j.style)
    {
        case Style::ambient: p = std::min (p, 2); break;
        case Style::tech: if (r == Role::basse || r == Role::arpege) p = std::max (p, 2); break;
        case Style::dubstep: if (r == Role::lead || r == Role::arpege || r == Role::accords) p = std::min (p, 3); break;
        case Style::suit: case Style::dubTechno: case Style::idm: case Style::folktronica: break;
    }
    // Densite : les notes d'ornement partent d'abord ; jamais plus fin que le plus simple de l'idee
    int minPoids = 3;
    for (const auto& n : idee.notes)
        minPoids = std::min<int> (minPoids, n.poids);
    const int permis = std::max (p, minPoids);
    const double vel = (0.72 + 0.1 * p) * (j.style == Style::ambient ? 0.85 : 1.0);
    // Evolution : cycles 0, 1, 3 d'un groupe de 4 = A ; cycle 2 = B ; le groupe change tous les 4 cycles
    const uint32_t groupe = cycleNo / 4u;
    const bool B = (cycleNo % 4u) == 2u;
    const uint64_t g = hacher (j.graine ^ (0xA5A5ull + groupe * 0x9E37ull + (B ? 0x51ull : 0ull)));
    const double vie = std::clamp ((double) j.vie, 0.0, 1.0) * (B ? 1.5 : 1.0) * (j.style == Style::idm ? 1.5 : (j.style == Style::ambient ? 0.6 : 1.0));
    const int octaveRole = (r == Role::arpege && p == 4) ? 12 : 0;

    for (double base = 0.0; base < out.cycle - 1.0e-9; base += idee.cycle)
    {
        for (size_t i = 0; i < idee.notes.size() && out.nb < maxNotes; ++i)
        {
            const auto& nf = idee.notes[i];
            if (nf.poids > permis)
                continue;
            const double debut = base + nf.debut;
            if (debut >= out.cycle - 1.0e-9)
                break;
            double fin = std::min (base + nf.fin, out.cycle);
            int pas = nf.pas;
            int force = (int) std::lround (nf.force * vel);
            // Vie : ornements plus mobiles que la structure ; pas de vie sur les tenues polyphoniques
            if (vie > 0.0 && monophonique (r))
            {
                const double x = tirage (g, i, (uint64_t) (base * 16.0));
                const double seuil = (nf.poids == 0 ? 0.08 : 0.3) * vie;
                if (x < seuil)
                {
                    const double y = tirage (g, i + 7919, 3);
                    if (nf.poids > 0 && y < 0.35)
                        continue;                                 // un silence
                    if (y < 0.7)
                        pas += (tirage (g, i, 11) < 0.5 ? -1 : 1); // une note voisine
                    else if (r == Role::lead || r == Role::arpege)
                        pas += 7 * (tirage (g, i, 13) < 0.5 ? -1 : 1); // un saut d'octave (7 notes)
                    else
                        force = (int) (force * 0.6);              // un fantome
                }
            }
            // Kick du Drum Sequencer (sub et basse) : suivre = la structure et les frappes ; eviter = laisser la place
            const bool basse = r == Role::basse || r == Role::sub;
            double debutJoue = debut;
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
            hauteur += 12 * std::clamp (j.octave, -3, 3) + octaveRole;
            if (hauteur < 0 || hauteur > 127)
                continue;
            // une note qui deborde sur l'accord suivant est coupee a la fin de la case pour les roles mobiles
            if (monophonique (r) && r != Role::sub)
            {
                const auto& cc = h.cases[(size_t) std::max (0, c)];
                const double finCase = cc.debut + cc.duree;
                if (fin > finCase + 1.0e-9 && std::fmod (debut, out.cycle) < finCase)
                    fin = std::max (debut + 0.05, finCase);
            }
            auto& n = out.notes[(size_t) out.nb++];
            n.debut = debutJoue;
            n.fin = std::max (fin, debutJoue + 0.02);
            n.hauteur = (int16_t) hauteur;
            n.force = (uint8_t) std::clamp (force, 1, 127);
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
            n.debut = t;
            n.fin = t + 0.5;
            n.hauteur = (int16_t) hauteur;
            n.force = (uint8_t) std::clamp ((int) std::lround (100 * vel), 1, 127);
        }
    }
}
} // namespace gen
