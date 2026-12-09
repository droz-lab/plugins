#include "Generateur.h"

#include <droz/rng.h>

#include <algorithm>
#include <cmath>

namespace pf
{
namespace
{
constexpr float pi = 3.14159265358979f;

std::uint32_t melange (std::uint32_t a, std::uint32_t b) noexcept
{
    std::uint32_t x = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u + (a << 6) + (a >> 2));
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x ? x : 0x1234567u;
}

float gauss (droz::Rng& r) noexcept
{
    // Box-Muller : deux tirages uniformes, une valeur de loi normale centree reduite.
    const float u1 = std::max (1.0e-7f, r.uni());
    const float u2 = r.uni();
    return std::sqrt (-2.0f * std::log (u1)) * std::cos (2.0f * pi * u2);
}

float uniformeAutour (droz::Rng& r, const Plage& p, float mini, float maxi) noexcept
{
    return std::clamp (p.base + p.alea * r.bi(), mini, maxi);
}

float proportionnel (droz::Rng& r, const Plage& p, float mini, float maxi) noexcept
{
    // Temps : l'alea est une fraction (+/- 50 % pour 0,5).
    return std::clamp (p.base * (1.0f + std::clamp (p.alea, 0.0f, 1.0f) * r.bi()), mini, maxi);
}

struct Case
{
    int tic = 0, duree = 6;
    float force = 0.5f; // poids metrique 0..1
    float cle = 0.0f;
    bool prise = false;
};

int ticsTemps (int sigDen) noexcept
{
    const int den = sigDen == 2 || sigDen == 8 || sigDen == 16 ? sigDen : 4;
    return 4 * ticsParNoire / den;
}

float forceMetrique (int tic, int ticsMesure, int ticsTps) noexcept
{
    if (tic % ticsMesure == 0) return 1.0f;
    if (tic % ticsTps == 0) return 0.8f;
    if (ticsTps % 2 == 0 && tic % (ticsTps / 2) == 0) return 0.55f;
    if (ticsTps % 4 == 0 && tic % (ticsTps / 4) == 0) return 0.38f;
    if (ticsTps % 3 == 0 && tic % (ticsTps / 3) == 0) return 0.42f; // triolets
    return 0.25f;
}
} // namespace

int ticsFill (int longueur, int sigNum, int sigDen) noexcept
{
    const int num = std::clamp (sigNum, 1, 16);
    const int tps = ticsTemps (sigDen);
    int temps = longueur <= 0 ? 1 : longueur == 1 ? 2 : longueur == 2 ? num : longueur == 3 ? 2 * num : 4 * num;
    while (temps > 1 && temps * tps > maxTics)
        --temps;
    return temps * tps;
}

int pasGrille (int grille) noexcept
{
    switch (grille)
    {
        case 0: return 12; // 1/8
        case 1: return 6;  // 1/16
        case 2: return 3;  // 1/32
        case 3: return 8;  // 1/8T
        case 4: return 4;  // 1/16T
        case 6: return 4;  // mix ternaire : affiche en doubles croches de triolet
        default: return 6; // mix binaire : affiche en doubles croches
    }
}

std::uint32_t seedSuivante (std::uint32_t seed) noexcept
{
    return melange (seed, 0xA5A5u) % 1000000u;
}

void trierCoups (Fill& f) noexcept
{
    for (int i = 1; i < f.nbCoups; ++i)
    {
        const Coup c = f.coups[i];
        int j = i - 1;
        while (j >= 0 && f.coups[j].tic > c.tic)
        {
            f.coups[j + 1] = f.coups[j];
            --j;
        }
        f.coups[j + 1] = c;
    }
}

int choisirSon (const InfoPool& pool, Tag tag, float u) noexcept
{
    float total = 0.0f;
    for (int i = 0; i < pool.nb; ++i)
        if (pool.sons[i].tirable && pool.sons[i].tag == tag)
            total += pool.sons[i].poids;
    if (total <= 0.0f)
        return -1;
    float x = u * total;
    int dernier = -1;
    for (int i = 0; i < pool.nb; ++i)
        if (pool.sons[i].tirable && pool.sons[i].tag == tag)
        {
            dernier = i;
            x -= pool.sons[i].poids;
            if (x < 0.0f)
                return i;
        }
    return dernier;
}

void tirerReglages (Coup& c, const ReglagesSon& r, std::uint32_t graine) noexcept
{
    namespace b = bornes;
    droz::Rng rng;
    rng.seed (graine);
    // Pitch : gaussienne centree sur la base ; la largeur est l'ecart type. Le plus souvent pres du centre.
    c.pitch = std::clamp (r.pitch.base + std::max (0.0f, r.pitch.alea) * 0.5f * gauss (rng), -b::pitchMax, b::pitchMax);
    // Coupures : en octaves autour de la base ; un filtre grand ouvert sans hasard reste grand ouvert.
    c.coupeBas = std::clamp (r.coupeBas.base * std::exp2 (r.coupeBas.alea * rng.bi()), b::coupureMin, b::coupureMax);
    c.coupeHaut = std::clamp (r.coupeHaut.base * std::exp2 (r.coupeHaut.alea * rng.bi()), b::coupureMin, b::coupureMax);
    if (c.coupeHaut < c.coupeBas)
        c.coupeHaut = c.coupeBas;
    c.envA = std::clamp (r.envA.base + r.envA.alea * b::envAMax * 0.5f * rng.bi(), 0.0f, b::envAMax);
    c.envD = proportionnel (rng, r.envD, b::envDMin, b::envDMax);
    c.envR = proportionnel (rng, r.envR, b::envRMin, b::envRMax);
    c.volumeDb = uniformeAutour (rng, r.volume, b::volumeMin, b::volumeMax);
    // Tires apres les autres : les fills d'avant ces reglages gardent leurs valeurs.
    c.envS = std::clamp (r.envS.base + r.envS.alea * 0.5f * rng.bi(), 0.0f, 1.0f);
    c.haas = std::clamp (r.haas.base + std::max (0.0f, r.haas.alea) * 0.5f * gauss (rng), -b::haasMax, b::haasMax);
}

void retirerSon (Fill& f, int son, const ReglagesSon& r) noexcept
{
    for (int i = 0; i < f.nbCoups; ++i)
        if (f.coups[i].son == son)
            tirerReglages (f.coups[i], r, melange (f.seed ^ f.mutation, static_cast<std::uint32_t> (f.coups[i].tic * 131 + son)));
}

namespace
{
/** Tags disponibles dans le pool. */
void tagsDispos (const InfoPool& pool, bool dispo[nbTags]) noexcept
{
    for (int t = 0; t < nbTags; ++t)
        dispo[t] = false;
    for (int i = 0; i < pool.nb; ++i)
        if (pool.sons[i].tirable)
            dispo[static_cast<int> (pool.sons[i].tag)] = true;
}

/** Toms tirables, du plus aigu au plus grave. */
int tomsRanges (const InfoPool& pool, int out[maxSons]) noexcept
{
    int n = 0;
    for (int i = 0; i < pool.nb; ++i)
        if (pool.sons[i].tirable && pool.sons[i].tag == Tag::tom)
            out[n++] = i;
    for (int i = 1; i < n; ++i)
    {
        const int v = out[i];
        int j = i - 1;
        while (j >= 0 && pool.sons[out[j]].hauteur < pool.sons[v].hauteur)
        {
            out[j + 1] = out[j];
            --j;
        }
        out[j + 1] = v;
    }
    return n;
}

/** Choisit le son d'un coup : le tag selon le role, puis le son selon son poids (toms : du haut vers le bas). */
int sonPourCoup (const InfoPool& pool, Tag tag, float progression, droz::Rng& rng, float complexite) noexcept
{
    if (tag == Tag::tom)
    {
        int toms[maxSons];
        const int n = tomsRanges (pool, toms);
        if (n > 0)
        {
            // Un batteur descend ses toms : la progression choisit le tom, la complexite brouille un peu l'ordre.
            float pos = progression * static_cast<float> (n) + complexite * 0.9f * rng.bi();
            const int k = std::clamp (static_cast<int> (pos), 0, n - 1);
            // Poids : un tom de poids nul n'est pas tirable ; 50 % (le defaut) = toujours pris a sa place, moins = plus rare.
            if (rng.uni() < 2.0f * pool.sons[toms[k]].poids + 0.05f)
                return toms[k];
            return choisirSon (pool, Tag::tom, rng.uni());
        }
    }
    return choisirSon (pool, tag, rng.uni());
}

Tag repli (Tag t, const bool dispo[nbTags]) noexcept
{
    // Si le pool n'a pas ce tag : le son le plus proche dans le role.
    static const Tag ordre[nbTags][nbTags] = {
        { Tag::kick, Tag::tom, Tag::perc, Tag::snare, Tag::hat, Tag::cymbale, Tag::glitch },
        { Tag::snare, Tag::perc, Tag::tom, Tag::hat, Tag::kick, Tag::cymbale, Tag::glitch },
        { Tag::tom, Tag::snare, Tag::perc, Tag::kick, Tag::hat, Tag::cymbale, Tag::glitch },
        { Tag::hat, Tag::perc, Tag::cymbale, Tag::snare, Tag::tom, Tag::kick, Tag::glitch },
        { Tag::cymbale, Tag::hat, Tag::perc, Tag::snare, Tag::tom, Tag::kick, Tag::glitch },
        { Tag::perc, Tag::hat, Tag::glitch, Tag::snare, Tag::tom, Tag::kick, Tag::cymbale },
        { Tag::glitch, Tag::perc, Tag::hat, Tag::snare, Tag::tom, Tag::kick, Tag::cymbale },
        { Tag::perc, Tag::hat, Tag::glitch, Tag::snare, Tag::tom, Tag::kick, Tag::cymbale }, // misc : jamais vu ici
    };
    for (auto c : ordre[static_cast<int> (t)])
        if (dispo[static_cast<int> (c)])
            return c;
    return t;
}

/** Kit du fill : au plus maxSonsFill sons tirables, un par role d'abord, puis surtout toms et caisses.
    Un son glitch entre dans le kit d'autant plus souvent que la complexite est haute.
    `deja` (peut etre nul) : sons gardes d'office (ceux d'un fill qu'on mute). */
void restreindre (InfoPool& p, droz::Rng& rng, const bool* deja, float complexite, int limite) noexcept
{
    limite = std::clamp (limite, 1, maxSonsFill);
    int nb = 0;
    for (int i = 0; i < p.nb; ++i)
        nb += p.sons[i].tirable ? 1 : 0;
    if (nb <= limite)
        return;
    bool garde[maxSons] {};
    int pris = 0;
    if (deja != nullptr)
        for (int i = 0; i < p.nb && pris < limite; ++i)
            if (deja[i] && p.sons[i].tirable)
            {
                garde[i] = true;
                ++pris;
            }
    // Tirage parmi les sons pas encore pris d'un tag (selon les poids).
    auto prendre = [&p, &garde, &pris, limite] (Tag t, droz::Rng& r) {
        if (pris >= limite)
            return;
        InfoPool& q = p;
        float total = 0.0f;
        for (int i = 0; i < q.nb; ++i)
            if (q.sons[i].tirable && ! garde[i] && q.sons[i].tag == t)
                total += q.sons[i].poids;
        if (total <= 0.0f)
            return;
        float x = r.uni() * total;
        for (int i = 0; i < q.nb; ++i)
            if (q.sons[i].tirable && ! garde[i] && q.sons[i].tag == t)
            {
                x -= q.sons[i].poids;
                if (x < 0.0f || i == q.nb - 1)
                {
                    garde[i] = true;
                    ++pris;
                    return;
                }
            }
    };
    auto aDeja = [&p, &garde] (Tag t) {
        for (int i = 0; i < p.nb; ++i)
            if (garde[i] && p.sons[i].tag == t)
                return true;
        return false;
    };
    static const Tag roles[] = { Tag::snare, Tag::kick, Tag::tom, Tag::hat, Tag::cymbale, Tag::perc };
    // Le glitch a son propre tirage : qu'il entre ou non ne change pas les autres sons du kit.
    droz::Rng rGlitch;
    rGlitch.seed (static_cast<std::uint32_t> (rng.uni() * 4.0e9f) + 77u);
    const float uGlitch = rGlitch.uni();
    for (auto t : roles)
        if (! aDeja (t))
            prendre (t, rng);
    if (uGlitch < complexite && ! aDeja (Tag::glitch))
        prendre (Tag::glitch, rGlitch);
    static const Tag suite[] = { Tag::tom, Tag::snare, Tag::tom, Tag::kick, Tag::perc, Tag::hat, Tag::tom, Tag::snare };
    for (int tour = 0; tour < 3 && pris < limite; ++tour)
        for (auto t : suite)
            prendre (t, rng);
    for (int i = 0; i < p.nb; ++i)
        if (! garde[i])
            p.sons[i].tirable = false;
}

void remplirAccents (Fill& f, droz::Rng& rng, int ticsTps) noexcept
{
    f.nbAccents = std::min (maxAccents, std::max (1, f.tics / f.caseTics));
    const int forme = rng.range (4);
    for (int i = 0; i < f.nbAccents; ++i)
    {
        const float t = f.nbAccents > 1 ? static_cast<float> (i) / static_cast<float> (f.nbAccents - 1) : 1.0f;
        const int tic = i * f.caseTics;
        const bool temps = tic % ticsTps == 0;
        float v = 0.8f;
        switch (forme)
        {
            case 0: v = 0.55f + 0.45f * t; break;                                   // montee
            case 1: v = (temps ? 1.0f : 0.68f) * (0.85f + 0.15f * t); break;        // accents sur les temps
            case 2: v = 0.62f + 0.38f * std::abs (2.0f * t - 1.0f); break;           // creux puis montee
            default: v = t > 0.75f ? 1.0f : (temps ? 0.9f : 0.72f); break;          // dernier temps appuye
        }
        f.accents[i] = std::clamp (v + 0.04f * rng.bi(), 0.05f, 1.0f);
    }
}
} // namespace

void generer (Fill& f, const ParamsGen& p, const InfoPool& poolComplet, std::uint32_t seed) noexcept
{
    droz::Rng rng;
    rng.seed (melange (seed, 0x51u));
    InfoPool pool = poolComplet;
    {
        droz::Rng rk;
        rk.seed (melange (seed, 0x8Bu));
        restreindre (pool, rk, nullptr, std::clamp (p.complexite, 0.0f, 1.0f), p.sonsMax);
    }

    const float densite = std::clamp (p.densite, 0.0f, 1.0f);
    const float complexite = std::clamp (p.complexite, 0.0f, 1.0f);
    const int ticsTps = ticsTemps (p.sigDen);
    const int ticsMesure = std::clamp (p.sigNum, 1, 16) * ticsTps;

    f.seed = seed;
    f.mutation = 0;
    // Accents : leur propre tirage (ils ne bougent pas quand la densite ou la complexite change).
    droz::Rng rAccents;
    rAccents.seed (melange (seed, 0xACCEu));
    for (int i = 0; i < maxAccents; ++i)
        f.pitchs[i] = f.serres[i] = f.haass[i] = 0.0f;
    f.tics = ticsFill (p.longueur, p.sigNum, p.sigDen);
    f.nbCoups = 0;
    const bool mixte = p.grille == static_cast<int> (Grille::mixte) || p.grille == static_cast<int> (Grille::mixteT);
    const bool ternaire = p.grille == static_cast<int> (Grille::mixteT);
    f.caseTics = std::min (pasGrille (p.grille), f.tics);
    f.uniteSwing = (p.grille == 3 || p.grille == 4 || ternaire) ? 0 : (p.grille == 0 ? 12 : p.grille == 2 ? 3 : 6);

    // 1. Les cases candidates.
    static constexpr int maxCases = maxTics / 3;
    Case cases[maxCases];
    int nbCases = 0;
    if (! mixte)
    {
        for (int tic = 0; tic + f.caseTics <= f.tics && nbCases < maxCases; tic += f.caseTics)
            cases[nbCases++] = { tic, f.caseTics, forceMetrique (tic, ticsMesure, ticsTps) };
    }
    else
    {
        // Mix : chaque temps choisit sa subdivision, binaire (croche, double, triple croche) ou ternaire (triolets de
        // croches, de doubles, de triples). Plus c'est complexe, plus on va vers les petites valeurs.
        static const int choixB[] = { 12, 6, 3 };
        static const int choixT[] = { 8, 4, 2 };
        const int* choix = ternaire ? choixT : choixB;
        for (int debut = 0; debut < f.tics && nbCases < maxCases; debut += ticsTps)
        {
            float poids[3] = { 0.6f - 0.4f * complexite, 1.0f, 0.05f + 0.6f * complexite };
            float total = 0.0f;
            for (int k = 0; k < 3; ++k)
            {
                if (ticsTps % choix[k] != 0)
                    poids[k] = 0.0f;
                total += poids[k];
            }
            float x = rng.uni() * total;
            int pas = ticsTps;
            for (int k = 0; k < 3; ++k)
                if ((x -= poids[k]) < 0.0f && poids[k] > 0.0f) { pas = choix[k]; break; }
            for (int tic = debut; tic < debut + ticsTps && tic + pas <= f.tics && nbCases < maxCases; tic += pas)
                cases[nbCases++] = { tic, pas, forceMetrique (tic, ticsMesure, ticsTps) };
        }
    }

    // 2. Combien de coups, et ou. Densite basse : peu de coups, sur les temps forts (lisible, aere).
    const float part = 0.1f + 0.85f * std::pow (densite, 1.15f);
    int cible = std::clamp (static_cast<int> (std::lround (part * static_cast<float> (nbCases))), 1, nbCases);
    const float syncope = 0.55f * complexite;
    for (int i = 0; i < nbCases; ++i)
    {
        auto& c = cases[i];
        const float t = static_cast<float> (c.tic) / static_cast<float> (f.tics);
        const float metrique = (1.0f - syncope) * c.force + syncope * (1.0f - 0.6f * c.force);
        const float montee = 0.65f + 0.7f * t; // un fill se remplit vers sa fin
        c.cle = metrique * montee * (0.45f + 0.55f * rng.uni());
    }
    for (int k = 0; k < cible; ++k)
    {
        int meilleur = -1;
        for (int i = 0; i < nbCases; ++i)
            if (! cases[i].prise && (meilleur < 0 || cases[i].cle > cases[meilleur].cle))
                meilleur = i;
        if (meilleur < 0)
            break;
        cases[meilleur].prise = true;
    }

    // 3. Le role de chaque coup.
    bool dispo[nbTags];
    tagsDispos (pool, dispo);
    bool rien = true;
    for (bool d : dispo)
        rien = rien && ! d;
    if (rien)
    {
        remplirAccents (f, rAccents, ticsTps);
        return; // pool vide ou tout exclu : fill vide, silence
    }

    int tagPrecedent = -1;
    int premier = -1;
    for (int i = 0; i < nbCases; ++i)
        if (cases[i].prise) { premier = i; break; }

    for (int i = 0; i < nbCases && f.nbCoups < maxCoups; ++i)
    {
        const auto& c = cases[i];
        if (! c.prise)
            continue;
        // Tirages propres a la case : changer la densite ajoute ou retire des coups sans changer les autres.
        droz::Rng rc;
        rc.seed (melange (seed, 0x3000u + static_cast<std::uint32_t> (c.tic)));
        const float t = static_cast<float> (c.tic) / static_cast<float> (f.tics);
        float w[nbTags] {};
        w[static_cast<int> (Tag::kick)] = c.force >= 0.8f ? 1.1f : 0.08f + 0.2f * complexite * (c.force < 0.5f ? 1.0f : 0.3f);
        w[static_cast<int> (Tag::snare)] = 1.0f + 0.4f * (1.0f - std::abs (2.0f * t - 1.0f));
        w[static_cast<int> (Tag::tom)] = 0.25f + 1.5f * t;
        w[static_cast<int> (Tag::hat)] = (1.0f - t) * (c.force < 0.6f ? 0.7f : 0.25f);
        w[static_cast<int> (Tag::perc)] = 0.08f + 0.35f * complexite * (c.force < 0.6f ? 1.0f : 0.4f);
        w[static_cast<int> (Tag::cymbale)] = (i == premier && c.force >= 0.8f) ? 0.35f : 0.0f;
        // Glitch : rare et plutot hors des temps forts ; il monte vite avec la complexite.
        w[static_cast<int> (Tag::glitch)] = 0.6f * complexite * complexite * (c.force < 0.8f ? 1.0f : 0.3f);

        for (int k = 0; k < nbTags; ++k)
            if (! dispo[k])
                w[k] = 0.0f;

        int tag = -1;
        // Peu complexe : on garde le meme son par blocs (roulement de caisse, puis toms).
        if (tagPrecedent >= 0 && dispo[tagPrecedent] && rc.uni() < 0.7f * (1.0f - complexite) && tagPrecedent != static_cast<int> (Tag::cymbale)
            && ! (tagPrecedent == static_cast<int> (Tag::kick) && c.force < 0.8f))
            tag = tagPrecedent;
        if (i == premier && c.force >= 0.8f && dispo[static_cast<int> (Tag::kick)] && rc.uni() < 0.6f)
            tag = static_cast<int> (Tag::kick);

        if (tag < 0)
        {
            float total = 0.0f;
            for (float x : w)
                total += x;
            if (total <= 0.0f)
                tag = static_cast<int> (repli (Tag::snare, dispo));
            else
            {
                float x = rc.uni() * total;
                tag = nbTags - 1;
                for (int k = 0; k < nbTags; ++k)
                    if ((x -= w[k]) < 0.0f && w[k] > 0.0f) { tag = k; break; }
            }
        }
        tag = static_cast<int> (repli (static_cast<Tag> (tag), dispo));
        const int son = sonPourCoup (pool, static_cast<Tag> (tag), t, rc, complexite);
        if (son < 0)
            continue;
        tagPrecedent = tag;

        Coup coup;
        coup.tic = static_cast<std::int16_t> (c.tic);
        coup.duree = static_cast<std::int16_t> (c.duree);
        coup.son = static_cast<std::uint8_t> (son);
        coup.velocite = c.force >= 0.8f ? 0.95f : (c.force >= 0.5f ? 0.82f : 0.72f);
        if (tag == static_cast<int> (Tag::hat) || tag == static_cast<int> (Tag::perc))
            coup.velocite *= 0.8f; // remplissage leger
        // Ghost notes : caisse claire tres douce sur les temps faibles, plus nombreuses avec la complexite.
        if (tag == static_cast<int> (Tag::snare) && c.force < 0.5f && rc.uni() < 0.55f * complexite)
        {
            coup.velocite = 0.25f + 0.1f * rc.uni();
            coup.fantome = 1;
        }
        // Ratchets : plus probables avec la complexite, surtout sur caisse, charleston et toms.
        const float pr = std::clamp (p.ratchetProb, 0.0f, 1.0f) * (0.4f + 0.6f * complexite)
                         * (tag == static_cast<int> (Tag::kick) || tag == static_cast<int> (Tag::cymbale) ? 0.3f : 1.0f);
        if (rc.uni() < pr)
        {
            const int maxi = std::clamp (p.ratchetMax, 2, 4);
            coup.ratchet = static_cast<std::uint8_t> (2 + std::min (maxi - 2, static_cast<int> (rc.uni() * (0.6f + complexite) * static_cast<float> (maxi - 1))));
        }
        f.coups[f.nbCoups++] = coup;
    }

    // Ghost notes en plus, sur des cases vides, quand c'est complexe et qu'il y a de la place.
    const int snare = choisirSon (pool, Tag::snare, 0.0f) >= 0 ? 1 : 0;
    if (snare)
        for (int i = 0; i < nbCases && f.nbCoups < maxCoups; ++i)
        {
            const auto& c = cases[i];
            if (c.prise || c.force >= 0.5f)
                continue;
            droz::Rng rc;
            rc.seed (melange (seed, 0x5000u + static_cast<std::uint32_t> (c.tic)));
            if (rc.uni() < 0.22f * complexite * (0.3f + densite))
            {
                Coup coup;
                coup.tic = static_cast<std::int16_t> (c.tic);
                coup.duree = static_cast<std::int16_t> (c.duree);
                coup.son = static_cast<std::uint8_t> (choisirSon (pool, Tag::snare, rc.uni()));
                coup.velocite = 0.2f + 0.12f * rc.uni();
                coup.fantome = 1;
                f.coups[f.nbCoups++] = coup;
            }
        }

    trierCoups (f);
    for (int i = 0; i < f.nbCoups; ++i)
    {
        auto& coup = f.coups[i];
        tirerReglages (coup, pool.sons[coup.son].reglages, melange (f.seed ^ f.mutation, static_cast<std::uint32_t> (coup.tic * 131 + coup.son)));
    }
    remplirAccents (f, rAccents, ticsTps);
    // Courbes tirees par la generation (options) : seme par la seed, comme le reste.
    if (p.genPitch)
        aleaPitchs (f, melange (seed, 0x61u));
    if (p.genSerre)
        aleaSerres (f, melange (seed, 0x62u));
    if (p.genHaas)
        aleaHaas (f, melange (seed, 0x63u));
}

void muter (Fill& f, const Fill& in, float intensite, const ParamsGen& p, const InfoPool& poolComplet, std::uint32_t graine) noexcept
{
    InfoPool pool = poolComplet;
    {
        bool deja[maxSons] {};
        for (int i = 0; i < in.nbCoups; ++i)
            if (in.coups[i].son < maxSons)
                deja[in.coups[i].son] = true;
        droz::Rng rk;
        rk.seed (melange (in.seed ^ graine, 0x8Bu));
        restreindre (pool, rk, deja, std::clamp (p.complexite, 0.0f, 1.0f), p.sonsMax);
    }
    f = in;
    f.mutation = graine ? graine : 1u;
    droz::Rng rng;
    rng.seed (melange (in.seed ^ (in.mutation * 7919u), graine));
    const float k = std::clamp (intensite, 0.0f, 1.0f);
    const float complexite = std::clamp (p.complexite, 0.0f, 1.0f);

    bool dispo[nbTags];
    tagsDispos (pool, dispo);

    // Coups existants : retirer, deplacer d'une case, changer de son, de velocite, de ratchet.
    int n = 0;
    for (int i = 0; i < in.nbCoups; ++i)
    {
        Coup c = in.coups[i];
        if (c.son >= pool.nb || ! pool.sons[c.son].tirable)
        {
            const int autre = choisirSon (pool, repli (pool.sons[c.son % maxSons].tag, dispo), rng.uni());
            if (autre < 0)
                continue;
            c.son = static_cast<std::uint8_t> (autre);
        }
        const float x = rng.uni();
        if (x < 0.18f * k && i > 0)
            continue; // retire (jamais le premier coup)
        if (rng.uni() < 0.3f * k)
        {
            const int sens = rng.uni() < 0.5f ? -1 : 1;
            const int tic = c.tic + sens * c.duree;
            if (tic >= 0 && tic + c.duree <= f.tics)
                c.tic = static_cast<std::int16_t> (tic);
        }
        if (rng.uni() < 0.35f * k)
        {
            const Tag tag = pool.sons[c.son].tag;
            const Tag nouveau = (rng.uni() < 0.5f * k) ? repli (static_cast<Tag> (rng.range (nbTagsMoteur)), dispo) : tag;
            const int s = choisirSon (pool, nouveau == Tag::cymbale ? tag : nouveau, rng.uni());
            if (s >= 0)
                c.son = static_cast<std::uint8_t> (s);
        }
        if (rng.uni() < 0.5f * k)
            c.velocite = std::clamp (c.velocite + 0.3f * k * rng.bi(), 0.15f, 1.0f);
        if (rng.uni() < 0.25f * k * (0.5f + complexite))
            c.ratchet = static_cast<std::uint8_t> (c.ratchet > 1 ? 1 : 2 + rng.range (std::clamp (p.ratchetMax, 2, 4) - 1));
        f.coups[n++] = c;
    }
    f.nbCoups = n;

    // Coups ajoutes sur la grille du fill.
    const int ajouts = static_cast<int> (std::lround (k * 0.25f * static_cast<float> (std::max (1, f.tics / f.caseTics)) * rng.uni()));
    for (int a = 0; a < ajouts && f.nbCoups < maxCoups; ++a)
    {
        const int cases = std::max (1, f.tics / f.caseTics);
        const int tic = rng.range (cases) * f.caseTics;
        bool libre = true;
        for (int i = 0; i < f.nbCoups; ++i)
            libre = libre && f.coups[i].tic != tic;
        if (! libre)
            continue;
        const float t = static_cast<float> (tic) / static_cast<float> (f.tics);
        const Tag tag = repli (t > 0.5f ? Tag::tom : (rng.uni() < 0.5f ? Tag::snare : Tag::hat), dispo);
        const int s = sonPourCoup (pool, tag, t, rng, complexite);
        if (s < 0)
            continue;
        Coup c;
        c.tic = static_cast<std::int16_t> (tic);
        c.duree = static_cast<std::int16_t> (f.caseTics);
        c.son = static_cast<std::uint8_t> (s);
        c.velocite = 0.5f + 0.4f * rng.uni();
        f.coups[f.nbCoups++] = c;
    }

    trierCoups (f);
    // Un coup par pas : apres deplacement, un coup qui tombe dans la case du precedent est retire.
    n = 0;
    for (int i = 0; i < f.nbCoups; ++i)
        if (n == 0 || f.coups[i].tic >= f.coups[n - 1].tic + std::max<int> (1, f.coups[n - 1].duree))
            f.coups[n++] = f.coups[i];
    f.nbCoups = n;

    for (int i = 0; i < f.nbCoups; ++i)
    {
        auto& c = f.coups[i];
        if (rng.uni() < 0.5f * k || c.son >= pool.nb)
            tirerReglages (c, pool.sons[c.son % maxSons].reglages, melange (f.seed ^ f.mutation, static_cast<std::uint32_t> (c.tic * 131 + c.son)));
    }
    for (int i = 0; i < f.nbAccents; ++i)
        f.accents[i] = std::clamp (f.accents[i] + 0.15f * k * rng.bi(), 0.05f, 1.0f);
}

void aleaAccents (Fill& f, int sigDen, std::uint32_t graine) noexcept
{
    droz::Rng rng;
    rng.seed (melange (graine, 0xACC2u));
    remplirAccents (f, rng, ticsTemps (sigDen));
    const float bruit = 0.1f + 0.25f * rng.uni();
    for (int i = 0; i < f.nbAccents; ++i)
        f.accents[i] = std::clamp (f.accents[i] + bruit * rng.bi(), 0.05f, 1.0f);
    // Ratchets (vague 5) : chaque repetition a son accent, en crescendo, en decrescendo ou au hasard.
    for (int i = 0; i < f.nbCoups; ++i)
    {
        auto& c = f.coups[i];
        const float base = f.accents[f.pasA (c.tic)];
        const int forme = rng.range (3);
        for (int k = 1; k < 4; ++k)
        {
            const float x = static_cast<float> (k);
            const float v = forme == 0 ? base - 0.18f * x : (forme == 1 ? base * (0.55f + 0.15f * x) : base + bruit * 1.5f * rng.bi());
            c.accentRatchet[k] = std::clamp (v, 0.05f, 1.0f);
        }
    }
}

void aleaPitchs (Fill& f, std::uint32_t graine) noexcept
{
    droz::Rng rng;
    rng.seed (melange (graine, 0x917Cu));
    const int n = std::max (1, f.nbAccents);
    const int forme = rng.range (5);
    const float ampleur = 2.0f + std::floor (rng.uni() * 4.0f); // 2 a 5 demi-tons, parfois plus
    const float extreme = rng.uni() < 0.15f ? 12.0f : ampleur;
    float marche = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float t = n > 1 ? static_cast<float> (i) / static_cast<float> (n - 1) : 1.0f;
        float v = 0.0f;
        switch (forme)
        {
            case 0: v = ampleur * (1.0f - 2.0f * t); break;                          // descente (toms qui tombent)
            case 1: v = -ampleur * 0.5f + ampleur * 1.5f * t; break;                 // montee
            case 2: marche += static_cast<float> (rng.range (3) - 1); v = marche; break; // marche au hasard
            case 3: v = (i % 2 == 0) ? 0.0f : (rng.uni() < 0.5f ? extreme : -ampleur); break; // un pas sur deux
            default: v = rng.uni() < 0.35f ? std::round (rng.bi() * ampleur) : 0.0f; break; // quelques accidents
        }
        f.pitchs[i] = std::clamp (std::round (v), -12.0f, 12.0f);
    }
    // Ratchets : la repetition continue la pente du pas.
    for (int i = 0; i < f.nbCoups; ++i)
    {
        auto& c = f.coups[i];
        const float base = f.pitchs[f.pasA (c.tic)];
        const float pente = static_cast<float> (rng.range (3) - 1) * (rng.uni() < 0.5f ? 1.0f : 2.0f);
        for (int k = 1; k < 4; ++k)
            c.pitchRatchet[k] = std::clamp (base + pente * static_cast<float> (k), -12.0f, 12.0f);
    }
}

void aleaSerres (Fill& f, std::uint32_t graine) noexcept
{
    droz::Rng rng;
    rng.seed (melange (graine, 0x5E44u));
    const int n = std::max (1, f.nbAccents);
    const int forme = rng.range (4);
    for (int i = 0; i < n; ++i)
    {
        const float t = n > 1 ? static_cast<float> (i) / static_cast<float> (n - 1) : 1.0f;
        float v = 0.0f;
        switch (forme)
        {
            case 0: v = -0.4f + 1.2f * t; break;                       // de plus en plus serre
            case 1: v = (i % 2 == 0) ? 0.5f : -0.4f; break;            // serre sur les pas pairs, ouvert ailleurs
            case 2: v = 0.7f * rng.bi(); break;                        // au hasard
            default: v = 0.6f - 1.0f * t; break;                       // se relache vers la fin
        }
        f.serres[i] = std::clamp (v + 0.1f * rng.bi(), -1.0f, 1.0f);
    }
    for (int i = 0; i < f.nbCoups; ++i)
    {
        auto& c = f.coups[i];
        const float base = f.serres[f.pasA (c.tic)];
        for (int k = 1; k < 4; ++k)
            c.serreRatchet[k] = std::clamp (base + 0.25f * rng.bi(), -1.0f, 1.0f);
    }
}

void aleaHaas (Fill& f, std::uint32_t graine) noexcept
{
    droz::Rng rng;
    rng.seed (melange (graine, 0x4A45u));
    const int n = std::max (1, f.nbAccents);
    const int forme = rng.range (4);
    const float ampleur = 4.0f + 12.0f * rng.uni(); // ms
    for (int i = 0; i < n; ++i)
    {
        float v = 0.0f;
        switch (forme)
        {
            case 0: v = (i % 2 == 0) ? -ampleur : ampleur; break;                                  // ping-pong
            case 1: v = ((i / 2) % 2 == 0) ? -ampleur : ampleur; break;                            // par paires
            case 2: v = rng.uni() < 0.4f ? 0.0f : ampleur * static_cast<float> (rng.range (3) - 1); break; // marches au hasard
            default: v = ampleur * (2.0f * static_cast<float> (i) / static_cast<float> (std::max (1, n - 1)) - 1.0f); break; // traversee
        }
        f.haass[i] = std::clamp (std::round (v), -bornes::haasMax, bornes::haasMax);
    }
    for (int i = 0; i < f.nbCoups; ++i)
    {
        auto& c = f.coups[i];
        const float base = f.haass[f.pasA (c.tic)];
        for (int k = 1; k < 4; ++k)
            c.haasRatchet[k] = rng.uni() < 0.5f ? -base : base; // les repetitions sautent d'un cote a l'autre
    }
}

int coupA (const Fill& f, int tic, int sauf) noexcept
{
    for (int i = 0; i < f.nbCoups; ++i)
        if (i != sauf && tic >= f.coups[i].tic && tic < f.coups[i].tic + std::max<int> (1, f.coups[i].duree))
            return i;
    return -1;
}

int pasLibre (const Fill& f, int depuis) noexcept
{
    const int pas = std::max (1, f.caseTics);
    for (int tic = std::max (0, depuis); tic + pas <= f.tics; tic += pas)
        if (coupA (f, tic) < 0)
            return tic;
    return -1;
}

void remplacerSon (Fill& f, int ancien, int nouveau, const InfoPool& pool) noexcept
{
    if (nouveau < 0 || nouveau >= pool.nb || ancien == nouveau)
        return;
    for (int i = 0; i < f.nbCoups; ++i)
    {
        auto& c = f.coups[i];
        if (c.son != ancien)
            continue;
        c.son = static_cast<std::uint8_t> (nouveau);
        tirerReglages (c, pool.sons[nouveau].reglages, melange (f.seed ^ f.mutation, static_cast<std::uint32_t> (c.tic * 131 + nouveau)));
    }
}

void garderCourbes (Fill& f, const Fill& ancien) noexcept
{
    if (f.nbAccents != ancien.nbAccents || f.caseTics != ancien.caseTics)
        return;
    for (int i = 0; i < f.nbAccents; ++i)
    {
        f.accents[i] = ancien.accents[i];
        f.pitchs[i] = ancien.pitchs[i];
        f.serres[i] = ancien.serres[i];
        f.haass[i] = ancien.haass[i];
    }
    for (int i = 0; i < f.nbCoups; ++i)
        for (int j = 0; j < ancien.nbCoups; ++j)
            if (ancien.coups[j].tic == f.coups[i].tic)
            {
                for (int k = 0; k < 4; ++k)
                {
                    f.coups[i].pitchRatchet[k] = ancien.coups[j].pitchRatchet[k];
                    f.coups[i].serreRatchet[k] = ancien.coups[j].serreRatchet[k];
                    f.coups[i].haasRatchet[k] = ancien.coups[j].haasRatchet[k];
                    f.coups[i].accentRatchet[k] = ancien.coups[j].accentRatchet[k];
                }
                break;
            }
}
void fusionnerPlage (Fill& out, const Fill& base, const Fill& neuf, int debut, int fin) noexcept
{
    if (&out != &base)
        out = base;
    debut = std::max (0, debut);
    fin = std::min (fin, base.tics);
    int n = 0;
    for (int i = 0; i < base.nbCoups; ++i)
        if (base.coups[i].tic < debut || base.coups[i].tic >= fin)
            out.coups[n++] = base.coups[i];
    for (int i = 0; i < neuf.nbCoups && n < maxCoups; ++i)
    {
        const auto& c = neuf.coups[i];
        if (c.tic < debut || c.tic >= fin)
            continue;
        out.coups[n] = c;
        // La case ne deborde pas de la plage (le coup suivant, hors selection, garde la sienne).
        out.coups[n].duree = static_cast<std::int16_t> (std::max (1, std::min (static_cast<int> (c.duree), fin - c.tic)));
        ++n;
    }
    out.nbCoups = n;
    trierCoups (out);
}
} // namespace pf
