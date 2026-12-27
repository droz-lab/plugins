#pragma once
// 0.13 : fill "batteur" et phrases de montee, d'apres le moteur de Patafill (yoy, plugins/patafill/src/moteur/Generateur.cpp,
// branche ccr-3946a355-m8dlev, commit f9428ff ; repris avec son accord, via Zomban, le 2026-12-12).
// Ce qui est repris : la logique, pas le code. Densite cible des coups, poids metrique melange a la syncope, montee de
// l'envie de jouer au fil du fill, roles selon la place (kick sur les temps forts, caisse au milieu, toms de plus en plus
// presents et qui descendent de l'aigu au grave, hats qui s'effacent, percus selon la complexite), blocs de meme son quand
// la complexite est basse, subdivision mixte par temps, ratchets, formes d'accents, kit limite a quelques sons par fill.
// Difference : Patafill tire tout le fill d'un coup ; ici chaque pas se decide seul (fonction pure de la graine et du pas),
// pour que la grille, la lecture et l'export restent identiques sans memoire ni allocation sur le fil audio.
// Inclus par Generateur.h (Kit, Reglages, hash, note, pasParTemps sont definis avant).

#include <cmath>
#include <cstring>

namespace dds::batteur
{
enum Role : uint8_t { rien, kick, caisse, tom, hat, percu };

/** Les pistes du kit, rangees par role. Toms (et congas) de l'aigu au grave. */
struct Voix
{
    int toms[6] {};
    int nToms = 0;
    int percus[6] {};
    int nPercus = 0;
    int clap = -1, crash = -1;
    // 0.25 (Zomban) : orchestration par les roles. La caisse du fill = la piste Backbeat, le hat = l'Accompagnement,
    // les percus = d'abord la Reponse (un accent sur une rim plutot qu'un tom, comme un batteur).
    int caisse = 2, hat = 4;
    int reponse[4] {};
    int nReponse = 0;
};

inline bool sonEst (const Kit& kit, int v, const char* s) noexcept { return kit.son[v] != nullptr && std::strcmp (kit.son[v], s) == 0; }

inline Voix voixDu (const Kit& kit) noexcept
{
    Voix V;
    static constexpr const char* ordreToms[] = { "conga", "tomh", "tom", "toml" }; // aigu -> grave
    for (const char* t : ordreToms)
        for (int v = 8; v < nbPistes && V.nToms < 6; ++v)
            if (sonEst (kit, v, t))
                V.toms[V.nToms++] = v;
    // 0.35 : sans crash, la ride porte les coups de cymbale du fill
    if (V.crash < 0)
        for (int v = 4; v < nbPistes; ++v)
            if (sonEst (kit, v, "ride"))
            {
                V.crash = v;
                break;
            }
    // 0.35 : sans tom ni conga, le fill descend sur les peaux du kit (ka aigu, log, doum grave), comme un percussionniste
    static constexpr const char* ordrePeaux[] = { "ka", "log", "doum" };
    if (V.nToms == 0)
        for (const char* t : ordrePeaux)
            for (int v = 8; v < nbPistes && V.nToms < 6; ++v)
                if (sonEst (kit, v, t))
                    V.toms[V.nToms++] = v;
    for (int v = 8; v < nbPistes; ++v)
    {
        if (sonEst (kit, v, "clap"))
            V.clap = v;
        else if (sonEst (kit, v, "crash"))
            V.crash = v;
        else
        {
            bool estTom = false;
            for (int i = 0; i < V.nToms; ++i)
                estTom = estTom || V.toms[i] == v;
            if (! estTom && V.nPercus < 6)
                V.percus[V.nPercus++] = v;
        }
    }
    return V;
}

/** 0.25 : les voix du fill selon les roles des pistes (roles::resoudre) : Backbeat, Accompagnement, Reponse. */
inline Voix voixDesRoles (const Reglages& r, const Kit& kit) noexcept
{
    Voix V = voixDu (kit);
    roles::Role ro[maxPistes];
    rolesDuKit (styleDuRang (r.style), kit, r.role, ro);
    for (int v = 0; v < nbPistes; ++v)
        if (ro[v] == roles::backbeat && sonEst (kit, v, "snare") && v != 3)
        {
            V.caisse = v;
            break;
        }
    for (int v = 4; v < nbPistes; ++v)
        if (ro[v] == roles::accompagnement && (sonEst (kit, v, "ch") || sonEst (kit, v, "ch2")))
        {
            V.hat = v;
            break;
        }
    for (int v = 0; v < nbPistes && V.nReponse < 4; ++v)
        if (ro[v] == roles::reponse && v != V.clap && v != V.crash)
            V.reponse[V.nReponse++] = v;
    return V;
}
} // namespace dds::batteur
#include "Jeux.h"
namespace dds::batteur
{
/** Ce que joue le pas s d'un fill : un role, sa piste, et ce qui l'accompagne. */
struct Coup
{
    Role role = rien;
    int piste = -1;
    double vel = 0.0;
    int roll = 1;
    bool kickSous = false;   // le kick double un coup de caisse ou de tom sur un temps
    bool clapDouble = false; // le clap double la caisse vers la fin
    bool ghost = false;      // ghost de caisse sur un pas faible
    bool cymbale = false;    // open hat d'attaque au debut du fill
};

/** Poids metrique d'un pas : temps 1, autres temps, demi-temps, le reste. */
inline double poidsMetrique (int s, int N, int bt) noexcept
{
    if (s % N == 0)
        return 1.0;
    if (s % bt == 0)
        return 0.8;
    if (bt % 2 == 0 && s % (bt / 2) == 0)
        return 0.55;
    return 0.3;
}

/** Le pas s (0..N-1) d'un fill de FL pas qui finit la mesure ; fr = progression 0..1 ; force = 0..1 (energie, montee). */
inline Coup coup (const Reglages& r, const Voix& V, int64_t sd, int N, int s, int FL, double fr, double force) noexcept
{
    Coup c;
    const int bt = pasParTemps (N);
    const int t = s - (N - FL);
    const double cx = borne (r.complexite, 0.0, 1.0);
    // 0.25 (Zomban) : une phrase qui se repete. Six fois sur dix (fill d'au moins deux temps), la premiere cellule
    // (un temps, ou deux quand le fill est long) revient a chaque temps et seul le dernier temps se developpe.
    const int cellule = FL >= 4 * bt ? 2 * bt : bt;
    const bool repete = FL >= 2 * bt && hash (sd, 0, 95) < 0.6 && t < FL - bt;
    const int sh = repete ? (N - FL) + t % cellule : s; // position qui sert aux tirages (le poids metrique reste le vrai)
    const auto H = [&] (int a, int b) { return hash (sd, a == s ? sh : a, b); };

    // subdivision du temps (grille mixte de Patafill) : noires, croches ou doubles, plus fines vers la fin
    const int temps = sh / bt;
    int sub = 1;
    {
        const double u = H (temps, 11), fin = 0.5 * fr + 0.3 * cx + 0.2 * force;
        if (bt % 2 == 0)
            sub = u < fin ? 1 : (u < fin + 0.4 ? std::max (1, bt / 2) : bt);
        else
            sub = u < fin + 0.2 ? 1 : bt; // ternaire : triolets ou temps
        if (temps == (N - 1) / bt)
            sub = std::min (sub, std::max (1, bt / 2)); // le dernier temps n'est jamais en noire
    }
    const bool candidat = (s % bt) % sub == 0;

    // envie de jouer (densite cible de Patafill, ponderee par le temps fort, la syncope et la montee)
    const double dens = borne (0.3 + 0.45 * r.densite + 0.25 * force, 0.0, 1.0);
    const double part = 0.1 + 0.85 * std::pow (dens, 1.15);
    const double w = poidsMetrique (s, N, bt);
    const double cle = (1.0 - 0.6 * cx) * w + 0.6 * cx * (1.0 - w) * H (s, 12);
    const double p = borne (part * (0.85 + 0.9 * cle) * (0.8 + 0.6 * fr), 0.0, 1.0);
    bool joue = candidat && H (s, 13) < p;
    if (t == FL - 1 && H (0, 14) < 0.2)
        joue = false; // respiration juste avant l'arrivee
    if (t == 0 && FL >= bt)
        joue = true;   // le fill s'annonce

    if (! joue)
    {
        // ghost de caisse sur un pas faible, surtout au debut
        if (w < 0.5 && H (s, 15) < 0.25 * cx * (1.0 - fr))
        {
            c.ghost = true;
            c.vel = 30 + 12 * H (s, 16);
        }
        return c;
    }

    // role : un tirage par bloc (meme son sur un temps ou un demi-temps quand la complexite est basse)
    const int bloc = cx < 0.3 ? bt : (cx < 0.6 ? std::max (1, bt / 2) : 1);
    const double wk = (s % bt == 0) ? 0.9 : 0.12;
    const double wc = 0.55 + 0.9 * std::sin (3.14159265358979 * fr);
    const double wt = V.nToms > 0 ? 0.25 + 1.5 * fr : 0.0;
    const double wh = 0.9 * (1.0 - fr) + (V.nToms == 0 && V.nPercus == 0 ? 0.3 : 0.0);
    const double wp = (V.nPercus > 0 || V.nReponse > 0) ? 0.15 + 0.7 * cx + (V.nReponse > 0 ? 0.25 : 0.0) : 0.0;
    const double somme = wk + wc + wt + wh + wp;
    double u = hash (sd, sh / bloc, 21) * somme;
    if ((u -= wk) < 0.0)
        c.role = kick;
    else if ((u -= wc) < 0.0)
        c.role = caisse;
    else if ((u -= wt) < 0.0)
        c.role = tom;
    else if ((u -= wh) < 0.0)
        c.role = hat;
    else
        c.role = percu;

    switch (c.role)
    {
        case kick: c.piste = 0; break;
        case caisse: c.piste = V.caisse; break;
        case tom:
        {
            // de l'aigu au grave avec la progression ; parfois en aller-retour
            const double j = (H (s, 41) - 0.5) * 0.8 * cx;
            int i = static_cast<int> (std::floor ((fr + j) * V.nToms));
            if (H (0, 42) < 0.2)
                i = t % 2 == 0 ? 0 : V.nToms - 1;
            c.piste = V.toms[std::clamp (i, 0, V.nToms - 1)];
            break;
        }
        case hat:
        {
            static constexpr int hats[] = { 4, 4, 5, 7 }; // le plus souvent le charley ferme, parfois le 2e ou la ride
            c.piste = hats[static_cast<int> (H (0, 43) * 4) & 3];
            if (c.piste == 4)
                c.piste = V.hat;
            break;
        }
        case percu:
        {
            // 0.25 : la Reponse d'abord (accent sur sa rim ou sa percu), sinon deux percus par fill au plus (restreindre de Patafill)
            if (V.nReponse > 0 && (V.nPercus == 0 || H (0, 54) < 0.7))
            {
                c.piste = V.reponse[static_cast<int> (H (s, 55) * V.nReponse) % V.nReponse];
                break;
            }
            const int a = V.percus[static_cast<int> (H (0, 51) * V.nPercus) % V.nPercus];
            const int b = V.percus[static_cast<int> (H (0, 52) * V.nPercus) % V.nPercus];
            c.piste = H (s, 53) < 0.6 ? a : b;
            break;
        }
        case rien: break;
    }

    // force : crescendo + une des quatre formes d'accents (remplirAccents de Patafill)
    double vel = 58.0 + 50.0 * fr * (0.7 + 0.5 * force);
    switch (static_cast<int> (H (0, 61) * 4))
    {
        case 1: vel += s % bt == 0 ? 16 : -6; break;
        case 2: vel += (t % 8 == 0 || t % 8 == 3 || t % 8 == 6) ? 16 : -6; break;
        case 3: vel += t % 2 == 0 ? 10 : -10; break;
        default: break;
    }
    c.vel = borne (vel, 30.0, 127.0);

    // ratchets : plus nombreux avec la complexite et vers la fin
    if (c.role == caisse || c.role == tom || c.role == hat)
        if (H (s, 71) < (0.05 + 0.35 * cx) * (0.5 + fr))
            c.roll = 2 + static_cast<int> (H (s, 72) * std::min (3.0, 1.0 + 3.0 * cx));

    c.kickSous = (c.role == caisse || c.role == tom) && s % bt == 0 && H (s, 81) < 0.35 + 0.3 * force;
    c.clapDouble = c.role == caisse && V.clap >= 0 && fr > 0.6 && H (0, 82) < 0.5;
    c.cymbale = t == 0 && s % bt == 0 && H (0, 83) < 0.25;
    return c;
}

/** fillX du type "batteur" : 1 = la piste v joue `out` (vide = silence), 0 = ne touche pas. */
inline int jouer (const Reglages& r, const Kit& kit, int64_t sd, int v, int s, int N, int FL, double fr, const Pas& x, Pas& out) noexcept
{
    out = Pas {};
    const auto& st = styleDuRang (r.style);
    if (v < 12 && st.timeline[v])
    {
        out = x; // une pulsation protegee (clave, cloche) continue pendant le fill
        return 1;
    }
    // fill d'une mesure ou plus : une fois sur trois le groove continue jusqu'au milieu de la mesure (remplissage
    // "demi-mesure" de Compost : le batteur garde le groove, puis part) ; sinon le break prend toute la place
    // (pas pour les fills de fin d'arc sur deux mesures : leur progression ne repart pas de 0 a chaque mesure)
    const bool simple = std::abs (fr - (s - (N - FL)) / static_cast<double> (FL)) < 1.0e-9;
    if (simple && FL >= N && N >= 8 && hash (sd, 0, 91) < 0.35)
    {
        const int debut = N / 2;
        if (s < debut)
            return 0;
        FL = N - debut;
        fr = (s - debut) / static_cast<double> (FL);
    }
    const Voix V = voixDesRoles (r, kit);
    // 0.13 (Zomban) : six fois sur dix, le break enchaine des jeux de batteur (Jeux.h) ; sinon, coup par coup a la Patafill
    if (hash (sd, 0, 92) < 0.6)
    {
        const auto F = jeux::pasFill (r, V, sd, s, N, FL, fr, V.crash >= 0 ? V.crash : 6);
        for (int i = 0; i < F.n; ++i)
            if (F.piste[i] == v)
                out = note (F.vel[i], 100, 5, static_cast<uint8_t> (std::clamp (F.roll[i], 1, 4)));
        return 1;
    }
    const double force = borne (r.energie, 0.0, 1.0);
    const Coup c = coup (r, V, sd, N, s, FL, fr, force);
    const auto mk = [] (double vel, int roll = 1) { return note (vel, 100, 5, static_cast<uint8_t> (std::clamp (roll, 1, 4))); };
    if (v == c.piste)
        out = mk (c.vel, c.roll);
    else if (v == 0 && c.kickSous)
        out = mk (std::max (90.0, c.vel));
    else if (v == V.clap && c.clapDouble)
        out = mk (c.vel * 0.9);
    else if (v == 3 && c.ghost)
        out = mk (c.vel);
    else if (v == (V.crash >= 0 ? V.crash : 6) && c.cymbale) // 0.35 : la vraie crash du kit, sinon l'open hat
        out = mk (100);
    return 1;
}
} // namespace dds::batteur
