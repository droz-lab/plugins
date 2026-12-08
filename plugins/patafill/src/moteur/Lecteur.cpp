#include "Lecteur.h"

#include <algorithm>
#include <cmath>

namespace pf
{
void Lecteur::prepare (double sampleRate) noexcept
{
    sr = sampleRate > 0.0 ? sampleRate : 48000.0;
    for (auto& v : voix)
        v.ts.prepare (sr);
    reset();
}

void Lecteur::reset() noexcept
{
    couper();
    nbEvts = prochain = 0;
    horloge = longueurEch = 0;
    enFill = false;
}

void Lecteur::couper() noexcept
{
    for (auto& v : voix)
        v.active = false;
}

void Lecteur::lancer (const Fill& f, const DonneesPool& pool, double bpm, float gainNote, float swing, int decalage) noexcept
{
    juce::ignoreUnused (pool);
    fill = f;
    bpm = std::clamp (bpm, 20.0, 999.0);
    echParTic = sr * 60.0 / bpm / static_cast<double> (ticsParNoire);
    horloge = -static_cast<std::int64_t> (std::max (0, decalage));
    longueurEch = static_cast<std::int64_t> (std::ceil (fill.tics * echParTic));
    enFill = true;
    nbEvts = prochain = 0;
    const float sw = std::clamp (swing, 0.0f, 1.0f);

    for (int i = 0; i < fill.nbCoups && nbEvts < maxEvts; ++i)
    {
        const auto& c = fill.coups[i];
        double decal = 0.0;
        const int u = fill.uniteSwing;
        if (u > 0 && c.tic % (2 * u) == u)
            decal = static_cast<double> (sw) * u * 0.5; // 100 % : le contretemps recule d'une demi-unite (3 pour 1)
        const int r = std::clamp (static_cast<int> (c.ratchet), 1, 4);
        const float base = dbEnGain (c.volumeDb) * c.velocite * fill.accentA (c.tic) * gainNote;
        for (int k = 0; k < r && nbEvts < maxEvts; ++k)
        {
            const double tic = c.tic + decal + static_cast<double> (k) * c.duree / r;
            Evt e;
            e.t = static_cast<std::int64_t> (std::llround (tic * echParTic));
            e.coup = i;
            e.gain = base * (k == 0 ? 1.0f : std::pow (0.88f, static_cast<float> (k)));
            evts[nbEvts++] = e;
        }
    }
    // Tri par instant (insertion : la liste est deja presque triee).
    for (int i = 1; i < nbEvts; ++i)
    {
        const Evt e = evts[i];
        int j = i - 1;
        while (j >= 0 && evts[j].t > e.t)
        {
            evts[j + 1] = evts[j];
            --j;
        }
        evts[j + 1] = e;
    }
}

void Lecteur::ecouter (int son, const DonneesPool& pool, int decalage) noexcept
{
    if (son < 0 || son >= pool.info.nb)
        return;
    const auto& r = pool.info.sons[son].reglages;
    Coup c;
    c.son = static_cast<std::uint8_t> (son);
    c.pitch = r.pitch.base;
    c.filtreMode = static_cast<std::uint8_t> (r.filtreMode);
    c.coupure = r.coupure.base;
    c.reso = r.reso.base;
    c.tsA = r.tsAttaque.base;
    c.tsM = r.tsMaintien.base;
    c.envA = r.envA.base;
    c.envD = r.envD.base;
    c.envR = r.envR.base;
    c.pitchEnv = r.pitchEnv.base;
    c.pitchEnvDuree = r.pitchEnvDuree.base;
    c.volumeDb = r.volume.base;
    demarrerVoix (c, dbEnGain (c.volumeDb) * 0.9f, decalage, pool);
}

void Lecteur::demarrerVoix (const Coup& c, float gain, int decalage, const DonneesPool& pool) noexcept
{
    if (c.son >= pool.info.nb)
        return;
    const auto& a = pool.audio[c.son];
    if (a.g == nullptr || a.fin <= a.debut + 4)
        return;

    // Voix libre, sinon la plus ancienne.
    Voix* v = nullptr;
    for (auto& x : voix)
        if (! x.active) { v = &x; break; }
    if (v == nullptr)
    {
        v = &voix[0];
        for (auto& x : voix)
            if (x.ordre < v->ordre)
                v = &x;
    }

    v->active = true;
    v->ordre = ++compteur;
    v->g = a.g;
    v->d = a.d != nullptr ? a.d : a.g;
    v->debut = a.debut;
    v->fin = a.fin;
    v->pos = a.debut;
    v->pas = std::exp2 (static_cast<double> (c.pitch) / 12.0) * a.sr / sr;
    v->fondu = std::max (1.0, 0.003 * a.sr);
    v->gain = gain;
    v->age = 0;
    v->retard = std::max (0, decalage);
    v->aEch = std::max (8, static_cast<int> (c.envA * 0.001 * sr));
    v->dEch = std::max (1, static_cast<int> (c.envD * 0.001 * sr));
    v->rEch = std::max (8, static_cast<int> (c.envR * 0.001 * sr));
    v->pitchEnv = c.pitchEnv;
    // L'enveloppe de pitch retombe a ~1 % de sa valeur au bout de sa duree.
    v->pitchCoef = static_cast<float> (std::exp (-4.6 / std::max (1.0, c.pitchEnvDuree * 0.001 * sr)));
    v->filtreMode = c.filtreMode;
    v->filtre = ! ((c.filtreMode == 0 && c.coupure >= 19500.0f) || (c.filtreMode == 1 && c.coupure <= 22.0f));
    v->svf.reset();
    v->svf.regle (sr, c.coupure, c.reso);
    v->shaper = std::abs (c.tsA) > 1.0e-3f || std::abs (c.tsM) > 1.0e-3f;
    v->tsA = c.tsA;
    v->tsM = c.tsM;
    v->ts.reset();
}

void Lecteur::rendreVoix (Voix& v, float* g, float* d, int n) noexcept
{
    int i = std::min (v.retard, n);
    v.retard -= i;
    for (; i < n; ++i)
    {
        // Enveloppe : attaque lineaire, maintien (decay), relache exponentielle qui finit a zero.
        float env;
        if (v.age < v.aEch)
            env = static_cast<float> (v.age) / static_cast<float> (v.aEch);
        else if (v.age < v.aEch + v.dEch)
            env = 1.0f;
        else
        {
            const auto r = static_cast<float> (v.age - v.aEch - v.dEch);
            if (r >= static_cast<float> (v.rEch))
            {
                v.active = false;
                return;
            }
            const float x = r / static_cast<float> (v.rEch);
            env = std::exp (-4.6f * x) * (1.0f - x);
        }

        // Lecture interpolee (Hermite 4 points), bornee a la region.
        const auto ip = static_cast<std::int64_t> (v.pos);
        const float fr = static_cast<float> (v.pos - static_cast<double> (ip));
        const auto deb = static_cast<std::int64_t> (v.debut), fin = static_cast<std::int64_t> (v.fin);
        auto lit = [deb, fin] (const float* s, std::int64_t k) { return (k < deb || k >= fin) ? 0.0f : s[k]; };
        auto hermite = [fr] (float xm1, float x0, float x1, float x2) {
            const float c1 = 0.5f * (x1 - xm1);
            const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
            const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
            return ((c3 * fr + c2) * fr + c1) * fr + x0;
        };
        float sg = hermite (lit (v.g, ip - 1), lit (v.g, ip), lit (v.g, ip + 1), lit (v.g, ip + 2));
        float sd = v.d == v.g ? sg : hermite (lit (v.d, ip - 1), lit (v.d, ip), lit (v.d, ip + 1), lit (v.d, ip + 2));

        // Fondu de fin de region (3 ms) : une tranche coupee ne claque pas.
        const double reste = v.fin - v.pos;
        if (reste < v.fondu)
        {
            const float k = static_cast<float> (std::max (0.0, reste / v.fondu));
            sg *= k;
            sd *= k;
        }

        if (v.filtre)
        {
            switch (v.filtreMode)
            {
                case 1: sg = v.svf.passeHaut (0, sg); sd = v.svf.passeHaut (1, sd); break;
                case 2: sg = v.svf.passeBande (0, sg); sd = v.svf.passeBande (1, sd); break;
                default: sg = v.svf.passeBas (0, sg); sd = v.svf.passeBas (1, sd); break;
            }
        }
        if (v.shaper)
        {
            const float k = v.ts.gain (std::max (std::abs (sg), std::abs (sd)), v.tsA, v.tsM);
            sg *= k;
            sd *= k;
        }

        const float a = env * v.gain;
        g[i] += sg * a;
        d[i] += sd * a;

        // Avance : pitch de base et enveloppe de pitch.
        double pas = v.pas;
        if (std::abs (v.pitchEnv) > 0.0f)
        {
            pas *= std::exp2 (static_cast<double> (v.pitchEnv) / 12.0);
            v.pitchEnv *= v.pitchCoef;
            if (std::abs (v.pitchEnv) < 1.0e-3f)
                v.pitchEnv = 0.0f;
        }
        v.pos += pas;
        ++v.age;
        if (v.pos >= v.fin)
        {
            v.active = false;
            return;
        }
    }
    if (v.filtre)
        v.svf.assainir();
}

void Lecteur::process (float* g, float* d, int n, const DonneesPool& pool) noexcept
{
    if (n <= 0)
        return;
    if (enFill)
    {
        // Evenements de ce bloc, a l'echantillon pres.
        while (prochain < nbEvts && evts[prochain].t < horloge + n)
        {
            const auto& e = evts[prochain];
            const int decalage = static_cast<int> (std::max<std::int64_t> (0, e.t - horloge));
            const auto& c = fill.coups[e.coup];
            demarrerVoix (c, e.gain, decalage, pool);
            ++prochain;
        }
        horloge += n;
        if (prochain >= nbEvts && horloge >= longueurEch)
            enFill = false;
    }
    for (auto& v : voix)
        if (v.active)
            rendreVoix (v, g, d, n);
}

bool Lecteur::joue() const noexcept
{
    if (enFill)
        return true;
    for (const auto& v : voix)
        if (v.active)
            return true;
    return false;
}

int Lecteur::voixActives() const noexcept
{
    int k = 0;
    for (const auto& v : voix)
        k += v.active ? 1 : 0;
    return k;
}

double Lecteur::ticCourant() const noexcept
{
    if (! enFill || horloge < 0)
        return -1.0;
    return static_cast<double> (horloge) / echParTic;
}
} // namespace pf
