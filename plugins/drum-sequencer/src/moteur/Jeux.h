#pragma once
// 0.13 (Zomban 2026-12-12 : "des phrases plus complexes qui reprennent des jeux de batteurs, avec plus de sons et plus de
// longueur") : un vocabulaire de jeux de batteur, chacun ecrit en 4 niveaux de densite sur une cellule de 2 temps.
// La montee de drop et le fill "batteur" enchainent ces cellules ; le choix du jeu suit la logique de Patafill (rôles
// selon la place : hats et ghosts au debut, caisse au milieu, toms et unissons a la fin ; les jeux complexes demandent
// de la complexite), le niveau suit la progression. Fonctions pures du pas : grille, lecture et export identiques.
// Inclus par Batteur.h (Voix y est defini).

#include <cmath>

namespace dds::jeux
{
/** Symboles d'une cellule (8 cases = 2 temps en doubles croches) :
    K kick, S caisse, s ghost, R caisse en roll, C clap + caisse, T tom qui descend avec la cellule, A tom aigu, M tom medium,
    L tom grave, F flam sur tom aigu, G flam sur tom grave, + kick + tom grave, * kick + crash, H charley ferme, h open hat,
    Q charley en roll, P percu (deux par phrase), B ride ou cloche, . rien. */
struct Idee
{
    const char* nom;
    double centre;     // ou il vit dans une phrase (0 debut .. 1 fin), comme les poids de role de Patafill
    double complexite; // complexite qu'il demande
    const char* niv[4];
};

inline constexpr Idee IDEES[] = {
    { "roulement", 0.55, 0.0, { "S.......", "S...S...", "S.S.S.S.", "SSSSRRRR" } },
    { "lineaire", 0.45, 0.5, { "K..S....", "K..S..K.", "K.SsK.Ss", "KSsKSsKS" } },
    { "paradiddle", 0.5, 0.6, { "S...T...", "S.T.S.TT", "STSSTSTT", "RTSSRTSS" } },
    { "cascade", 0.85, 0.2, { "A.......", "A...M...", "A.A.M.L.", "AAMMLLLL" } },
    { "3-3-2", 0.6, 0.45, { "S..S..S.", "S.sS.sS.", "SsTSsTSs", "STTSTTSS" } },
    { "unisson", 0.9, 0.1, { "+.......", "+...+...", "+..+..+.", "+.+.++++" } },
    { "flas", 0.75, 0.55, { "F.......", "F...F...", "F.F.G.G.", "FFGGFFGG" } },
    { "doubles", 0.35, 0.35, { "K.....S.", "KK..S...", "KK.SKK.S", "KKSSKKSS" } },
    { "ghosts", 0.2, 0.4, { ".s.s.s.s", "s.ssS.ss", "sSssSsSs", "SsSsSRSR" } },
    { "hats", 0.1, 0.0, { "H.H.H.H.", "HHHHHHHH", "HHhHHHhH", "QQQQQQQQ" } },
    { "percus", 0.3, 0.2, { "P.......", "P..P..P.", "P.PPP.PP", "PPPPPPPP" } },
    { "ride", 0.25, 0.1, { "B...B...", "B.B.B.B.", "BBB.BBB.", "BBBBBBBB" } },
    { "clap", 0.7, 0.2, { "C.......", "C...C...", "C.C.C.CC", "CCCCRRRR" } },
};
inline constexpr int nbIdees = static_cast<int> (sizeof (IDEES) / sizeof (IDEES[0]));
enum : int { iRoulement, iLineaire, iParadiddle, iCascade, i332, iUnisson, iFlas, iDoubles, iGhosts, iHats, iPercus, iRide, iClap };

/** Un jeu tire selon la place dans la phrase (f), la complexite et le kit ; `sauf` = un jeu a eviter (-1 = aucun). */
inline int choisir (int64_t graine, int cle, double f, double cx, const batteur::Voix& V, int sauf) noexcept
{
    double w[nbIdees];
    double somme = 0.0;
    for (int i = 0; i < nbIdees; ++i)
    {
        const auto& d = IDEES[i];
        const double e = (f - d.centre) / 0.35;
        double x = std::exp (-e * e) * (d.complexite <= cx + 0.25 ? 1.0 : 0.25);
        if ((i == iCascade || i == iFlas) && V.nToms == 0 && V.nPercus == 0)
            x = 0.0;
        if (i == iPercus && V.nPercus == 0)
            x = 0.0;
        if (i == iClap && V.clap < 0)
            x = 0.0;
        if (i == sauf)
            x = 0.0;
        w[i] = x;
        somme += x;
    }
    if (somme <= 0.0)
        return iRoulement;
    double u = hash (graine, cle, 1701) * somme;
    for (int i = 0; i < nbIdees; ++i)
        if ((u -= w[i]) < 0.0)
            return i;
    return iRoulement;
}

/** Le symbole joue au pas t d'une phrase (cellule de 2 temps). Ternaire : les 6 pas de la cellule prennent 6 des 8 cases. */
inline char symbole (int idee, int niveau, int t, int bt) noexcept
{
    const int Lc = 2 * bt;
    const int i = ((t % Lc) + Lc) % Lc * 8 / Lc;
    return IDEES[std::clamp (idee, 0, nbIdees - 1)].niv[std::clamp (niveau, 0, 3)][i];
}

/** Coups d'un pas : jusqu'a deux pistes (unissons). */
struct Frappe
{
    int piste[2] { -1, -1 };
    double vel[2] {};
    int roll[2] { 1, 1 };
    int n = 0;
    void ajouter (int v, double vl, int r = 1) noexcept
    {
        if (v < 0 || n >= 2)
            return;
        piste[n] = v;
        vel[n] = vl;
        roll[n] = r;
        ++n;
    }
    bool sur (int v) const noexcept { return (n > 0 && piste[0] == v) || (n > 1 && piste[1] == v); }
};

/** Orchestration d'un symbole. f = progression de la phrase (crescendo, tom qui descend), graine = choix des percus. */
inline Frappe frapper (char c, const batteur::Voix& V, double f, int64_t graine, int t, int crash) noexcept
{
    Frappe F;
    const double base = 70.0 + 45.0 * f;
    const int nt = V.nToms > 0 ? V.nToms : V.nPercus;
    const auto tomA = [&] (int i) { return V.nToms > 0 ? V.toms[std::clamp (i, 0, V.nToms - 1)] : (V.nPercus > 0 ? V.percus[std::clamp (i, 0, V.nPercus - 1)] : 2); };
    const int haut = tomA (0), bas = tomA (nt - 1), milieu = tomA (nt / 2);
    // 0.25 (Zomban) : la Reponse d'abord pour les percus (accent sur une rim plutot qu'un tom), caisse = Backbeat, hat = Accompagnement
    const int p1 = V.nReponse > 0 ? V.reponse[static_cast<int> (hash (graine, 1714) * V.nReponse) % V.nReponse]
                                  : (V.nPercus > 0 ? V.percus[static_cast<int> (hash (graine, 1711) * V.nPercus) % V.nPercus] : V.caisse);
    const int p2 = V.nPercus > 0 ? V.percus[static_cast<int> (hash (graine, 1712) * V.nPercus) % V.nPercus] : 2;
    switch (c)
    {
        case 'K': F.ajouter (0, base + 10); break;
        case 'S': F.ajouter (V.caisse, base + 8); break;
        case 's': F.ajouter (3, 34 + 10 * f); break;
        case 'R': F.ajouter (V.caisse, base, 2); break;
        case 'C': F.ajouter (V.caisse, base + 6); F.ajouter (V.clap, base); break;
        case 'T': F.ajouter (tomA (static_cast<int> (std::floor (f * nt + 0.15 * (t % 2)))), base + 4); break;
        case 'A': F.ajouter (haut, base + 4); break;
        case 'M': F.ajouter (milieu, base + 4); break;
        case 'L': F.ajouter (bas, base + 8); break;
        case 'F': F.ajouter (haut, base + 6, 2); break;
        case 'G': F.ajouter (bas, base + 8, 2); break;
        case '+': F.ajouter (0, base + 14); F.ajouter (V.nToms > 0 ? bas : 2, base + 12); break;
        case '*': F.ajouter (0, base + 14); F.ajouter (crash, 110); break;
        case 'H': F.ajouter (V.hat, base - 8); break;
        case 'h': F.ajouter (6, base); break;
        case 'Q': F.ajouter (V.hat, base - 4, 3); break;
        case 'P': F.ajouter (t % 4 < 2 ? p1 : p2, base - 4); break;
        case 'B': F.ajouter (V.nPercus > 0 && hash (graine, 1713) < 0.4 ? p1 : 7, base - 6); break;
        default: break;
    }
    for (int i = 0; i < F.n; ++i)
        F.vel[i] = borne (F.vel[i], 20.0, 127.0);
    return F;
}

/** Accents a la Patafill (remplirAccents) : temps, 3-3-2 ou alternance ; un tirage par phrase. */
inline double accent (int64_t graine, int t, int bt) noexcept
{
    switch (static_cast<int> (hash (graine, 1721) * 3))
    {
        case 0: return t % bt == 0 ? 12.0 : -4.0;
        case 1: return (t % 8 == 0 || t % 8 == 3 || t % 8 == 6) ? 12.0 : -4.0;
        default: return t % 2 == 0 ? 6.0 : -6.0;
    }
}

//==============================================================================
// Fill "batteur" en jeux : cellules de 2 temps ; la derniere est une relance (jeu de fin : cascade, flas, unisson, 3-3-2)

inline Frappe pasFill (const Reglages& r, const batteur::Voix& V, int64_t sd, int s, int N, int FL, double fr, int crash) noexcept
{
    const int bt = pasParTemps (N), Lc = 2 * bt;
    const int t = s - (N - FL);
    const int nbC = std::max (1, (FL + Lc - 1) / Lc), j = t / Lc;
    const double cx = borne (r.complexite, 0.0, 1.0);
    const double f0 = static_cast<double> (j) / nbC;
    int idee;
    if (j == nbC - 1 && nbC > 1)
        idee = choisir (sd, 900 + j, 0.85, cx, V, -1);
    else
        idee = choisir (sd, j, 0.4 + 0.45 * f0, cx, V, -1);
    const double niveauF = borne (0.25 + 0.45 * r.energie + 0.2 * r.densite + 0.35 * fr, 0.0, 0.999);
    const int niveau = static_cast<int> (niveauF * 4);
    Frappe F = frapper (symbole (idee, niveau, t, bt), V, fr, sd, t, crash);
    const double a = accent (sd, t, bt);
    for (int i = 0; i < F.n; ++i)
    {
        F.vel[i] = borne (F.vel[i] + a, 20.0, 127.0);
        // ratchets de Patafill : plus nombreux avec la complexite et vers la fin
        if (F.roll[i] == 1 && F.piste[i] != 0 && hash (sd, t, 1731) < (0.03 + 0.2 * cx) * (0.4 + fr))
            F.roll[i] = 2;
    }
    return F;
}
} // namespace dds::jeux
