#include "Moteur.h"

#include <droz/rng.h>

namespace snare
{
namespace
{
constexpr double deuxPi = 6.283185307179586;

/** Lecture interpolee (Hermite 4 points). Hors du sample : 0. */
inline float lire (const std::vector<float>& c, double pos) noexcept
{
    const int n = static_cast<int> (c.size());
    const int i = static_cast<int> (std::floor (pos));
    if (i < -2 || i > n)
        return 0.0f;
    const float f = static_cast<float> (pos - i);
    auto at = [&] (int k) { return (k >= 0 && k < n) ? c[static_cast<size_t> (k)] : 0.0f; };
    if (f == 0.0f)
        return at (i);
    const float xm1 = at (i - 1), x0 = at (i), x1 = at (i + 1), x2 = at (i + 2);
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
}

inline float frequenceFiltre (float x) noexcept
{
    // gauche : passe-bas de 20 kHz a 40 Hz ; droite : passe-haut de 10 Hz a 12 kHz
    return x < 0.0f ? 20000.0f * std::pow (40.0f / 20000.0f, -x) : 10.0f * std::pow (1200.0f, x);
}

inline float saturer (float x, float s) noexcept
{
    if (s <= 1.0e-5f)
        return x;
    const float g = 1.0f + 24.0f * s * s;
    return (1.0f - s) * x + s * std::tanh (g * x) / std::sqrt (g);
}
} // namespace

Moteur::Moteur() { prepare (48000.0); }

void Moteur::prepare (double sampleRate)
{
    sr = sampleRate > 1000.0 ? sampleRate : 48000.0;
    for (auto& l : lisse)
    {
        l.vol.reset (sr, 15.0f);
        l.panL.reset (sr, 15.0f);
        l.panR.reset (sr, 15.0f);
        l.pitch.reset (sr, 10.0f);
        l.filtre.reset (sr, 15.0f);
        l.sat.reset (sr, 15.0f);
        l.haas.reset (sr, 30.0f);
        l.largeur.reset (sr, 15.0f);
    }
    // retard de Haas : 30 ms au plus, plus la marge de l'interpolation
    tailleRetard = static_cast<int> (std::ceil (haasMaxMs * 0.001 * sr)) + 4;
    for (auto& r : retard)
        for (auto& c : r)
            c.assign (static_cast<size_t> (tailleRetard), 0.0f);
    reinitialiser();
    caler();
}

void Moteur::reinitialiser() noexcept
{
    for (auto& v : voix)
        v.active = false;
    for (auto& r : retard)
        for (auto& c : r)
            std::fill (c.begin(), c.end(), 0.0f);
    ecriture = 0;
    queueRetard = 0;
    for (auto& p : precedent)
        for (float& x : p)
            x = 0.0f;
}

void Moteur::caler() noexcept
{
    bool solo = false;
    for (const auto& l : params.l)
        solo = solo || (l.solo && l.on);
    for (int k = 0; k < nbLayers; ++k)
    {
        const auto& l = params.l[k];
        const bool joue = l.on && ! l.mute && (! solo || l.solo);
        lisse[k].vol.snap (joue ? dbVersGain (l.volDb) : 0.0f);
        lisse[k].panL.snap (std::min (1.0f, 1.0f - l.pan));
        lisse[k].panR.snap (std::min (1.0f, 1.0f + l.pan));
        lisse[k].pitch.snap (l.pitch + params.pitchMaster);
        lisse[k].filtre.snap (l.filtre);
        lisse[k].sat.snap (l.sat);
        lisse[k].haas.snap (std::clamp (l.haasMs, -haasMaxMs, haasMaxMs));
        lisse[k].largeur.snap (std::clamp (l.largeur, 0.0f, 2.0f));
    }
}

bool Moteur::actif() const noexcept
{
    for (const auto& v : voix)
        if (v.active)
            return true;
    return queueRetard > 0;
}

double Moteur::positionDernierCoup() const noexcept
{
    std::uint64_t meilleur = 0;
    double pos = -1.0;
    for (int i = 0; i < maxVoix; ++i)
        if (voix[i].active && voix[i].fondu == 0 && ordre[i] >= meilleur)
        {
            meilleur = ordre[i];
            pos = static_cast<double> (voix[i].t) / sr;
        }
    return pos;
}

std::uint64_t Moteur::generationMin() const noexcept
{
    std::uint64_t g = modele.generation;
    for (const auto& v : voix)
        if (v.active)
            g = std::min (g, v.m.generation);
    return g;
}

//==============================================================================
float Moteur::tirage (int layer, int quoi, std::uint32_t graine) noexcept
{
    float u = droz::hash01 (graine * 2654435761u + static_cast<std::uint32_t> (layer * 97 + quoi * 13 + 1)) * 2.0f - 1.0f;
    float& prec = precedent[layer][quoi];
    // jamais deux fois de suite presque la meme valeur
    if (std::abs (u - prec) < 0.3f)
        u = std::clamp (prec + (prec >= 0.0f ? -0.6f : 0.6f), -1.0f, 1.0f);
    prec = u;
    return u;
}

void Moteur::declencher (const OptionsCoup& o) noexcept
{
    const int coupe = std::max (1, static_cast<int> (coupeFondu * sr));
    int actives = 0;
    for (auto& v : voix)
        if (v.active && v.fondu == 0)
            ++actives;

    if (! params.queues)
    {
        for (auto& v : voix)
            if (v.active && v.fondu == 0)
                v.fondu = coupe;
    }
    else if (actives >= maxVoix)
    {
        int vieille = -1;
        for (int i = 0; i < maxVoix; ++i)
            if (voix[i].active && voix[i].fondu == 0 && (vieille < 0 || ordre[i] < ordre[vieille]))
                vieille = i;
        if (vieille >= 0)
            voix[vieille].fondu = coupe;
    }

    int libre = -1;
    for (int i = 0; i < maxVoix && libre < 0; ++i)
        if (! voix[i].active)
            libre = i;
    if (libre < 0) // toutes en fondu : on prend la plus vieille
    {
        libre = 0;
        for (int i = 1; i < maxVoix; ++i)
            if (ordre[i] < ordre[libre])
                libre = i;
    }
    ordre[libre] = ++compteur;
    demarrerVoix (voix[libre], o);
}

void Moteur::demarrerVoix (Voix& v, const OptionsCoup& o) noexcept
{
    v.active = true;
    v.t = 0;
    v.fondu = 0;
    v.silence = 0;
    v.note = o.note;
    v.m = modele;
    v.parts = params.parts;
    v.zones = params;
    v.masterEnv = params.masterEnvOn && modele.envMaster.n > 0;
    v.curseurMaster = 0;

    const float vel = std::clamp (o.velocite, 0.0f, 1.0f);
    const float s = std::clamp (params.sensibilite, 0.0f, 1.0f);
    v.velGain = (1.0f - s) + s * vel * vel;
    v.velX = 0.0f;
    v.attaqueGain = 1.0f;
    if (params.expressive)
    {
        const float d = std::clamp (params.doseExpressive, 0.0f, 1.0f) * (vel - 0.7f);
        v.attaqueGain = std::clamp (1.0f + 1.6f * d, 0.5f, 1.6f);
        v.velX = 0.6f * d;
    }

    const float dose = o.variations ? std::clamp (params.variation, 0.0f, 1.0f) : 0.0f;
    const float keyRatio = std::exp2 (static_cast<float> (o.note - 60) / 12.0f);

    for (int k = 0; k < nbLayers; ++k)
    {
        const auto& pl = params.l[k];
        auto& e = v.e[k];
        // hors Parts, un sample reste cale a gauche (aucune raison de le decaler) ; SYNTH garde son decalage
        v.decal[k] = (params.parts || k == idxSynth) ? std::max (0.0f, pl.decal) : 0.0f;
        v.fin[k] = std::max (0.0f, pl.fin);
        v.fout[k] = std::max (0.0f, pl.fout);
        v.cin[k] = std::clamp (pl.courbeIn, -1.0f, 1.0f);
        v.cout[k] = std::clamp (pl.courbeOut, -1.0f, 1.0f);
        v.role[k] = (k == idxSynth) ? Role::libre : pl.role;
        v.keytrack[k] = pl.keytrack;
        v.envPitch[k] = pl.envPitch;
        v.inverse[k] = pl.inverse != v.m.l[k].alignInverse;
        v.joue[k] = pl.on && (k == idxSynth || v.m.l[k].ech != nullptr);

        e.pos = 0.0;
        e.demarre = false;
        e.fini = ! v.joue[k];
        e.entreeVide = false;
        e.curseur[0] = e.curseur[1] = e.curseur[2] = 0;
        e.filtre.reset();
        e.filtreX = 1000.0f; // force le premier reglage
        e.keyRatio = pl.keytrack ? keyRatio : 1.0f;

        const float a = dose;
        e.varVol = a * pl.varVol > 0.0f ? dbVersGain (3.0f * a * pl.varVol * tirage (k, 0, o.graine)) : 1.0f;
        e.varPitch = a * pl.varPitch > 0.0f ? 0.3f * a * pl.varPitch * tirage (k, 1, o.graine) : 0.0f;
        e.varFiltre = a * pl.varFiltre > 0.0f ? 0.15f * a * pl.varFiltre * tirage (k, 2, o.graine) : 0.0f;
        e.varDepart = 0;
        if (a * pl.varDepart > 0.0f && v.m.l[k].ech != nullptr)
            e.varDepart = static_cast<int> (std::lround (0.002 * v.m.l[k].ech->sr * a * pl.varDepart * tirage (k, 3, o.graine)));
    }

    // SYNTH : points qui suivent la note, puis phase de depart (au point de verrou s'il y en a un)
    auto& ms = v.m.l[idxSynth];
    if (v.keytrack[idxSynth])
        for (int i = 0; i < ms.env[1].n; ++i)
            if (ms.env[1].p[i].suit)
                ms.env[1].p[i].v *= keyRatio;

    const auto& ps = params.l[idxSynth];
    double phase = ps.phase / 360.0 * deuxPi;
    if (ms.verrouPhase >= 0 && ms.verrouPhase < ms.env[1].n && v.envPitch[idxSynth])
    {
        // integre la frequence jusqu'au point de verrou, comme le rendu le fera, et part d'autant en arriere
        const double tk = ms.env[1].p[ms.verrouPhase].t;
        const float ratio = std::exp2 ((ps.pitch + v.e[idxSynth].varPitch) / 12.0f);
        int curseur = 0;
        double acc = 0.0;
        const double pas = 1000.0 / sr;
        for (double t = 0.0; t < tk; t += pas)
            acc += deuxPi * std::clamp (ms.env[1].valeur (static_cast<float> (t), curseur) * ratio, 5.0f, static_cast<float> (sr * 0.45)) / sr;
        phase -= acc;
    }
    v.phase0 = std::fmod (phase, deuxPi);
}

//==============================================================================
void Moteur::zonesEffectives (const Params& p, float b[2], float x[2]) noexcept
{
    b[0] = std::max (0.5f, p.frontiere[0]);
    b[1] = std::max (b[0] + 1.0f, p.frontiere[1]);
    x[0] = std::clamp (p.fondu[0], 0.1f, 2.0f * b[0]);
    x[1] = std::max (0.1f, p.fondu[1]);
    const float place = b[1] - b[0];
    if (0.5f * (x[0] + x[1]) > place)
    {
        const float k = place / (0.5f * (x[0] + x[1]));
        x[0] *= k;
        x[1] *= k;
    }
}

float Moteur::loiFondu (float u, float rho, bool entrant) noexcept
{
    u = std::clamp (u, 0.0f, 1.0f);
    rho = std::clamp (rho, 0.0f, 1.0f);
    const float d = u * u + (1.0f - u) * (1.0f - u) + 2.0f * rho * u * (1.0f - u);
    return (entrant ? u : 1.0f - u) / std::sqrt (std::max (d, 1.0e-9f));
}

float Moteur::gainZone (Role r, float t, const Params& p, const float rho[2]) noexcept
{
    if (r == Role::libre)
        return 1.0f;
    float b[2], x[2];
    zonesEffectives (p, b, x);
    float rh[2];
    for (int k = 0; k < 2; ++k)
        rh[k] = p.autoCourbe[k] ? rho[k] : 1.0f - std::clamp (p.courbe[k], 0.0f, 1.0f);

    // position dans chaque fondu croise (<0 : avant, >1 : apres)
    const float u0 = (t - (b[0] - 0.5f * x[0])) / x[0];
    const float u1 = (t - (b[1] - 0.5f * x[1])) / x[1];
    switch (r)
    {
        case Role::attaque:
            return u0 <= 0.0f ? 1.0f : (u0 >= 1.0f ? 0.0f : loiFondu (u0, rh[0], false));
        case Role::corps:
            if (u0 <= 0.0f || u1 >= 1.0f)
                return 0.0f;
            if (u0 < 1.0f)
                return loiFondu (u0, rh[0], true);
            if (u1 > 0.0f)
                return loiFondu (u1, rh[1], false);
            return 1.0f;
        case Role::queue:
            return u1 <= 0.0f ? 0.0f : (u1 >= 1.0f ? 1.0f : loiFondu (u1, rh[1], true));
        case Role::libre:
        default:
            return 1.0f;
    }
}

//==============================================================================
void Moteur::rendre (float* L, float* R, int n) noexcept
{
    bool solo = false;
    for (const auto& l : params.l)
        solo = solo || (l.solo && l.on);
    for (int k = 0; k < nbLayers; ++k)
    {
        const auto& l = params.l[k];
        const bool joue = l.on && ! l.mute && (! solo || l.solo);
        lisse[k].vol.setTarget (joue ? dbVersGain (l.volDb) : 0.0f);
        lisse[k].panL.setTarget (std::min (1.0f, 1.0f - l.pan));
        lisse[k].panR.setTarget (std::min (1.0f, 1.0f + l.pan));
        lisse[k].pitch.setTarget (l.pitch + params.pitchMaster);
        lisse[k].filtre.setTarget (l.filtre);
        lisse[k].sat.setTarget (l.sat);
        lisse[k].haas.setTarget (std::clamp (l.haasMs, -haasMaxMs, haasMaxMs));
        lisse[k].largeur.setTarget (std::clamp (l.largeur, 0.0f, 2.0f));
    }

    std::fill (L, L + n, 0.0f);
    std::fill (R, R + n, 0.0f);

    // Les lisseurs avancent par echantillon, une fois pour toutes les voix : rendu par echantillon.
    bool aucune = ! actif();
    for (int i = 0; i < n; ++i)
    {
        for (auto& l : lisse)
        {
            l.vol.next();
            l.panL.next();
            l.panR.next();
            l.pitch.next();
            l.filtre.next();
            l.sat.next();
            l.haas.next();
            l.largeur.next();
        }
        if (aucune)
            continue;
        bool voixActive = false;
        for (auto& v : voix)
            if (v.active)
            {
                voixActive = true;
                rendreVoix (v, L + i, R + i, 1);
            }
        // apres la derniere voix, les retards de Haas rendent encore leur fin
        if (voixActive)
            queueRetard = tailleRetard;
        else if (queueRetard > 0)
            --queueRetard;
        sortirLayers (L[i], R[i]);
        aucune = ! voixActive && queueRetard == 0;
    }
}

void Moteur::sortirLayers (float& L, float& R) noexcept
{
    for (int k = 0; k < nbLayers; ++k)
    {
        auto& ls = lisse[k];
        float x = accL[k], xr = accR[k];
        accL[k] = accR[k] = 0.0f;
        // Width : le milieu garde, le cote dose (0 = mono, 2 = double). A 100 %, le son passe tel quel.
        const float w = ls.largeur.current();
        if (w != 1.0f)
        {
            const float m = 0.5f * (x + xr), s = 0.5f * (x - xr) * w;
            x = m + s;
            xr = m - s;
        }
        // Haas : un canal en retard (interpolation lineaire). A 0, le son passe tel quel.
        auto& rg = retard[k][0];
        auto& rd = retard[k][1];
        rg[static_cast<size_t> (ecriture)] = x;
        rd[static_cast<size_t> (ecriture)] = xr;
        const float h = ls.haas.current();
        if (h != 0.0f)
        {
            const float d = static_cast<float> (std::min (std::abs (static_cast<double> (h)) * 0.001 * sr, static_cast<double> (tailleRetard - 2)));
            const int di = static_cast<int> (d);
            const float f = d - static_cast<float> (di);
            const int a = (ecriture - di + tailleRetard) % tailleRetard, b = (a - 1 + tailleRetard) % tailleRetard;
            auto& c = h < 0.0f ? rg : rd;
            const float y = c[static_cast<size_t> (a)] + f * (c[static_cast<size_t> (b)] - c[static_cast<size_t> (a)]);
            (h < 0.0f ? x : xr) = y;
        }
        L += x * ls.panL.current();
        R += xr * ls.panR.current();
    }
    ecriture = (ecriture + 1) % tailleRetard;
}

void Moteur::rendreVoix (Voix& v, float* L, float* R, int n) noexcept
{
    const float msParEch = static_cast<float> (1000.0 / sr);
    for (int i = 0; i < n; ++i)
    {
        const float tMs = static_cast<float> (v.t) * msParEch;
        bool tousFinis = true;

        // velocite (et attaque expressive : les premieres ms ressortent), coupe par un coup suivant, Master env
        float gv = v.velGain;
        if (v.attaqueGain != 1.0f)
        {
            const float b = std::max (2.0f, v.zones.frontiere[0]);
            const float w = tMs < b ? 1.0f : std::exp (-(tMs - b) / 6.0f);
            gv *= 1.0f + (v.attaqueGain - 1.0f) * w;
        }
        if (v.fondu > 0)
            gv *= static_cast<float> (v.fondu) / std::max (1.0f, coupeFondu * static_cast<float> (sr));
        if (v.masterEnv)
            gv *= std::max (0.0f, v.m.envMaster.valeur (tMs, v.curseurMaster));

        for (int k = 0; k < nbLayers; ++k)
        {
            auto& e = v.e[k];
            if (e.fini)
                continue;
            tousFinis = false;
            const auto& ml = v.m.l[k];
            const auto& ls = lisse[k];
            const float tl = tMs - v.decal[k] - ml.alignMs;
            if (tl < 0.0f)
                continue;

            float x = 0.0f, xr = 0.0f;
            bool stereo = false;
            float g = 1.0f;

            if (k == idxSynth)
            {
                float f = v.envPitch[k] ? ml.env[1].valeur (tl, e.curseur[1]) : (ml.env[1].n > 0 ? ml.env[1].p[0].v : 180.0f);
                f *= std::exp2 ((ls.pitch.current() + e.varPitch) / 12.0f);
                f = std::clamp (f, 5.0f, static_cast<float> (sr * 0.45));
                if (! e.demarre)
                {
                    e.demarre = true;
                    e.phase = v.phase0;
                }
                const auto& ps = params.l[k];
                x = static_cast<float> (std::sin (e.phase));
                if (ps.harm > 0.0f)
                {
                    float h = 0.0f;
                    for (int j = 0; j < nbHarmoniques; ++j)
                        if (ps.hGain[j] > 0.0f)
                            h += ps.hGain[j] * std::exp (-tl / std::max (1.0f, ps.hDecay[j]))
                                 * static_cast<float> (std::sin (ps.hRatio[j] * e.phase + ps.hPhase[j] * (deuxPi / 360.0)));
                    x += ps.harm * h;
                }
                xr = x; // SYNTH est mono : le meme son a gauche et a droite (au centre)
                e.phase += deuxPi * f / sr;
                if (e.phase > 1.0e6)
                    e.phase = std::fmod (e.phase, deuxPi);

                // fin : enveloppe de volume finie a zero, ou bord du layer
                const auto& ev = ml.env[0];
                if (ev.n > 0 && tl > ev.duree() && ev.p[ev.n - 1].v <= 1.0e-5f)
                    e.fini = true;
                if (ml.duree > 0.0f)
                {
                    const float reste = ml.duree - tl;
                    if (reste <= 0.0f)
                        e.fini = true;
                    g *= formeSegment (std::clamp (reste / std::max (0.5f, v.fout[k]), 0.0f, 1.0f), v.cout[k]);
                }
            }
            else
            {
                const auto* s = ml.ech;
                const double srS = s->sr;
                const float pitchSt = ls.pitch.current() + e.varPitch + (v.envPitch[k] ? ml.env[1].valeur (tl, e.curseur[1]) : 0.0f);
                const double rate = srS / sr * e.keyRatio * std::exp2 (static_cast<double> (pitchSt) / 12.0);
                if (! e.demarre)
                {
                    e.demarre = true;
                    e.pos = s->transitoire + ml.defil + e.varDepart + static_cast<double> (tl) * 0.001 * sr * rate;
                    // depart avant le sample, ou au milieu de son contenu (defilement) : micro-fondu, pas de clic
                    e.entreeVide = e.pos < 0.0;
                    e.microFondu = ! e.entreeVide && e.pos > s->transitoire + 1.0;
                    e.depuis = 0;
                }
                const int len = s->taille();
                if (e.pos >= len - 1)
                {
                    e.fini = true;
                    continue;
                }
                if (e.pos > -3.0)
                {
                    x = lire (s->g, e.pos);
                    stereo = s->stereo();
                    xr = stereo ? lire (s->d, e.pos) : x;
                }
                if (e.entreeVide) // le contenu commence pendant le coup : micro-fondu, pas de clic
                    g *= static_cast<float> (std::clamp (e.pos / 32.0, 0.0, 1.0));
                if (e.microFondu)
                {
                    const float lg = static_cast<float> (0.00075 * sr);
                    g *= std::min (1.0f, static_cast<float> (e.depuis) / lg);
                    if (++e.depuis > lg)
                        e.microFondu = false;
                }

                // fondu de sortie : jusqu'a la fin du sample ou au bord du layer
                float reste = static_cast<float> ((len - 1 - e.pos) / (rate * srS) * 1000.0);
                if (ml.duree > 0.0f)
                    reste = std::min (reste, ml.duree - tl);
                if (reste <= 0.0f)
                {
                    e.fini = true;
                    continue;
                }
                g *= formeSegment (std::clamp (reste / std::max (0.5f, v.fout[k]), 0.0f, 1.0f), v.cout[k]);
                e.pos += rate;
            }

            // fondu d'entree, enveloppe de volume, zone
            if (v.fin[k] > 0.0f)
                g *= formeSegment (std::min (1.0f, tl / v.fin[k]), v.cin[k]);
            g *= std::max (0.0f, ml.env[0].valeur (tl, e.curseur[0]));
            if (v.parts && v.role[k] != Role::libre)
                g *= gainZone (v.role[k], tMs, v.zones, v.m.rho);
            g *= ls.vol.current() * e.varVol;
            if (v.inverse[k])
                g = -g;

            // filtre un bouton (+ enveloppe, variation, velocite expressive)
            float fx = ls.filtre.current() + ml.env[2].valeur (tl, e.curseur[2]) + e.varFiltre;
            if (v.velX != 0.0f && fx <= 0.0f)
                fx = std::min (0.0f, fx + v.velX);
            fx = std::clamp (fx, -1.0f, 1.0f);
            const float mouille = std::min (1.0f, std::abs (fx) / 0.05f);
            if (mouille > 0.0f)
            {
                if ((v.t & 15) == 0 || std::abs (fx - e.filtreX) > 0.2f)
                {
                    e.filtre.regle (sr, frequenceFiltre (fx), 0.7071f + 7.0f * params.l[k].reso);
                    e.filtreX = fx;
                }
                const float yl = e.filtreX < 0.0f ? e.filtre.passeBas (0, x) : e.filtre.passeHaut (0, x);
                const float yr = e.filtreX < 0.0f ? e.filtre.passeBas (1, xr) : e.filtre.passeHaut (1, xr);
                x += mouille * (yl - x);
                xr += mouille * (yr - xr);
                e.filtre.assainir();
            }
            else
                e.filtreX = 1000.0f;

            const float sat = ls.sat.current();
            x = saturer (x * g, sat);
            xr = saturer (xr * g, sat);
            accL[k] += x * gv;
            accR[k] += xr * gv;
        }
        (void) L; // la sortie passe par accL / accR (Width, Haas, pan dans sortirLayers)
        (void) R;
        if (v.fondu > 0 && --v.fondu == 0)
            v.active = false;

        ++v.t;
        if (tousFinis || static_cast<double> (v.t) > dureeMaxCoup * sr)
            v.active = false;
    }
}

//==============================================================================
void Moteur::rendreCoup (const Params& p, const Modele& m, double sampleRate, int n, float* L, float* R, const OptionsRendu& o)
{
    auto mot = std::make_unique<Moteur>();
    Params q = p;
    for (int k = 0; k < nbLayers; ++k)
    {
        auto& l = q.l[k];
        if (o.seulLayer >= 0 && k != o.seulLayer)
            l.on = false;
        if (o.seulRole >= 0 && (k == idxSynth || ! p.parts || static_cast<int> (l.role) != o.seulRole))
            l.on = false;
        if (o.forcerActif && k == o.seulLayer)
        {
            l.on = true;
            l.mute = l.solo = false;
        }
        if (o.seulLayer >= 0 || o.seulRole >= 0)
            l.solo = false;
    }
    if (o.sansZones)
        q.parts = false;
    q.queues = false;
    mot->prepare (sampleRate);
    mot->setParams (q);
    mot->setModele (m);
    mot->caler();
    OptionsCoup c;
    c.note = o.note;
    c.velocite = o.velocite;
    c.variations = false;
    mot->declencher (c);
    for (int pos = 0; pos < n;)
    {
        const int k = std::min (512, n - pos);
        mot->rendre (L + pos, R + pos, k);
        pos += k;
    }
}

void Moteur::mesurerRho (const Params& p, Modele& m, double sampleRate)
{
    float b[2], x[2];
    zonesEffectives (p, b, x);
    for (int k = 0; k < 2; ++k)
    {
        m.rho[k] = 1.0f;
        if (! p.parts)
            continue;
        const float demi = std::max (1.0f, 0.5f * x[k]);
        const int debut = std::max (0, static_cast<int> ((b[k] - demi) * 0.001 * sampleRate));
        const int fin = static_cast<int> ((b[k] + demi) * 0.001 * sampleRate) + 1;
        std::vector<float> aL (static_cast<size_t> (fin)), aR (aL.size()), bL (aL.size()), bR (aL.size());
        OptionsRendu o;
        o.sansZones = true;
        o.seulRole = k == 0 ? static_cast<int> (Role::attaque) : static_cast<int> (Role::corps);
        Params q = p;
        rendreCoup (q, m, sampleRate, fin, aL.data(), aR.data(), o);
        o.seulRole = k == 0 ? static_cast<int> (Role::corps) : static_cast<int> (Role::queue);
        rendreCoup (q, m, sampleRate, fin, bL.data(), bR.data(), o);
        double ab = 0.0, aa = 0.0, bb = 0.0;
        for (int i = debut; i < fin; ++i)
        {
            const double u = aL[static_cast<size_t> (i)] + aR[static_cast<size_t> (i)];
            const double w = bL[static_cast<size_t> (i)] + bR[static_cast<size_t> (i)];
            ab += u * w;
            aa += u * u;
            bb += w * w;
        }
        if (aa > 1.0e-12 && bb > 1.0e-12)
            m.rho[k] = static_cast<float> (std::clamp (ab / std::sqrt (aa * bb), 0.0, 1.0));
    }
}
} // namespace snare
