#include "Lecteur.h"

#include <algorithm>
#include <cmath>

namespace pf
{
void Lecteur::prepare (double sampleRate) noexcept
{
    sr = sampleRate > 0.0 ? sampleRate : 48000.0;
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
    enFill = true;
    arretDemande = -1;
    gainLance = gainNote;
    swingLance = std::clamp (swing, 0.0f, 1.0f);
    construireEvts();
    prochain = 0;
}

void Lecteur::mettreAJour (const Fill& f) noexcept
{
    if (! enFill)
        return;
    fill = f;
    construireEvts();
    // Les evenements deja passes ne rejouent pas ; ceux qui restent suivent le nouveau fill.
    prochain = 0;
    while (prochain < nbEvts && evts[prochain].t < horloge)
        ++prochain;
}

void Lecteur::construireEvts() noexcept
{
    longueurEch = static_cast<std::int64_t> (std::ceil (fill.tics * echParTic));
    nbEvts = 0;
    const float sw = swingLance;
    for (int i = 0; i < fill.nbCoups && nbEvts < maxEvts; ++i)
    {
        const auto& c = fill.coups[i];
        double decal = 0.0;
        const int u = fill.uniteSwing;
        if (u > 0 && c.tic % (2 * u) == u)
            decal = static_cast<double> (sw) * u * 0.5; // 100 % : le contretemps recule d'une demi-unite (3 pour 1)
        const int r = std::clamp (static_cast<int> (c.ratchet), 1, 4);
        const float base = dbEnGain (c.volumeDb) * c.velocite * fill.accentA (c.tic) * gainLance;
        for (int k = 0; k < r && nbEvts < maxEvts; ++k)
        {
            const double tic = c.tic + decal + static_cast<double> (k) * c.duree / r;
            Evt e;
            e.t = static_cast<std::int64_t> (std::llround (tic * echParTic));
            e.coup = i;
            e.gain = base * (k == 0 ? 1.0f : std::pow (0.88f, static_cast<float> (k)));
            e.pitch = fill.pitchDe (c, k);
            e.serre = fill.serreDe (c, k);
            e.haas = fill.haasDe (c, k);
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

void Lecteur::arreter (int decalage) noexcept
{
    arretDemande = std::max (0, decalage);
}

void Lecteur::eteindre (Voix& v, int a, float secondes) noexcept
{
    const float pas = 1.0f / std::max (1.0f, secondes * static_cast<float> (sr));
    if (v.arretA >= 0)
    {
        v.pasArret = std::max (v.pasArret, pas); // deja en extinction : on garde la plus rapide
        return;
    }
    v.arretA = std::max (0, a);
    v.phaseArret = 0.0f;
    v.pasArret = pas;
}

void Lecteur::ecouter (int son, const DonneesPool& pool, int decalage) noexcept
{
    if (son < 0 || son >= pool.info.nb)
        return;
    const auto& r = pool.info.sons[son].reglages;
    Coup c;
    c.son = static_cast<std::uint8_t> (son);
    c.pitch = r.pitch.base;
    c.coupeBas = r.coupeBas.base;
    c.coupeHaut = r.coupeHaut.base;
    c.envA = r.envA.base;
    c.envD = r.envD.base;
    c.envR = r.envR.base;
    c.volumeDb = r.volume.base;
    c.envS = r.envS.base;
    c.haas = r.haas.base;
    demarrerVoix (c, dbEnGain (c.volumeDb) * 0.9f, decalage, pool);
}

void Lecteur::demarrerVoix (const Coup& c, float gain, int decalage, const DonneesPool& pool, float pitchPlus, float serre,
                            float haasPlus) noexcept
{
    if (c.son >= pool.info.nb)
        return;
    const auto& a = pool.audio[c.son];
    if (a.g == nullptr || a.fin <= a.debut + 4)
        return;

    // Mono : le coup eteint les sons en cours (fondu de 3 ms, jusqu'a 12 ms pour un son grave : pas de clic sur la
    // basse, et les basses de deux kicks ne s'empilent pas).
    if (mono)
        for (auto& x : voix)
            if (x.active)
            {
                const float h = x.son >= 0 && x.son < pool.info.nb ? pool.info.sons[x.son].hauteur : 1000.0f;
                const float t = std::clamp (std::log2 (std::max (h, 1.0f) / 200.0f) / std::log2 (10.0f), 0.0f, 1.0f);
                eteindre (x, decalage, 0.012f - 0.009f * t);
            }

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
    v->son = c.son;
    v->arretA = -1;
    v->g = a.g;
    v->d = a.d != nullptr ? a.d : a.g;
    v->debut = a.debut;
    v->fin = a.fin;
    v->pos = a.debut;
    v->pas = std::exp2 (static_cast<double> (std::clamp (c.pitch + pitchPlus + pitchKit, -36.0f, 36.0f)) / 12.0) * a.sr / sr;
    v->fondu = std::max ({ 1.0, 0.003 * a.sr, static_cast<double> (a.fonduFin) });
    v->fonduDebut = static_cast<double> (std::max (0, a.fonduDebut));

    // Tightness du pas : positif = attaque plus forte (+6 dB au plus) et queue plus courte ; negatif = attaque
    // adoucie et queue remontee (+8 dB au plus). Courbes douces : rien ne claque.
    const float s = std::clamp (serre, -1.0f, 1.0f);
    v->serre = std::abs (s) > 1.0e-3f;
    const auto fs = static_cast<float> (sr);
    if (s > 0.0f)
    {
        v->tsA = 1.0f * s;
        v->cA = std::exp (-1.0f / (0.006f * fs));
        v->tsMaintien = static_cast<int> (0.004f * fs);
        const float k = 45.0f * std::pow (s, 1.5f); // 1/s
        v->cS = std::exp (-k / fs);
        v->tsS = 0.0f;
    }
    else
    {
        v->tsA = 0.6f * s;
        v->cA = std::exp (-1.0f / (0.015f * fs));
        v->tsMaintien = 0;
        v->tsS = -1.5f * s;
        v->cS = std::exp (-1.0f / (0.03f * fs));
    }
    v->eA = 1.0f;
    v->eS = 1.0f;
    v->sus = 1.0f;
    v->gain = gain;
    v->age = 0;
    v->retard = std::max (0, decalage);
    v->aEch = std::max (8, static_cast<int> (c.envA * 0.001 * sr));
    v->dEch = std::max (1, static_cast<int> (c.envD * 0.001 * sr));
    v->rEch = std::max (8, static_cast<int> (c.envR * 0.001 * sr));
    v->maintien = std::clamp (c.envS, 0.0f, 1.0f);
    // Haas : un canal part plus tard (lecture decalee dans le fichier, aucune ligne a retard).
    const double haas = std::clamp (static_cast<double> (c.haas + haasPlus), -20.0, 20.0) * 0.001 * sr * v->pas;
    v->decalG = haas < 0.0 ? -haas : 0.0;
    v->decalD = haas > 0.0 ? haas : 0.0;
    // Filtre : coupe-bas et coupe-haut 12 dB/oct (Butterworth), chacun saute quand il est grand ouvert.
    v->hp = c.coupeBas > 22.0f;
    v->lp = c.coupeHaut < 19500.0f;
    v->svfHp.reset();
    v->svfLp.reset();
    v->svfHp.regle (sr, c.coupeBas, 0.7071f);
    v->svfLp.regle (sr, c.coupeHaut, 0.7071f);
}

void Lecteur::rendreVoix (Voix& v, float* g, float* d, int n) noexcept
{
    int i = std::min (v.retard, n);
    v.retard -= i;
    for (; i < n; ++i)
    {
        // Enveloppe : attaque lineaire, maintien (decay), relache exponentielle qui finit a zero.
        // Enveloppe : attaque lineaire, decay de 1 vers le niveau de maintien (exponentiel ; maintien a 1 = palier),
        // relache exponentielle qui finit a zero. Haas : la relache attend le canal retarde.
        float env;
        if (v.age < v.aEch)
            env = static_cast<float> (v.age) / static_cast<float> (v.aEch);
        else if (v.age < v.aEch + v.dEch)
        {
            if (v.maintien >= 0.999f)
                env = 1.0f;
            else
            {
                const float x = static_cast<float> (v.age - v.aEch) / static_cast<float> (v.dEch);
                env = v.maintien + (1.0f - v.maintien) * std::exp (-4.6f * x) * (1.0f - x);
            }
        }
        else
        {
            if (v.maintien <= 0.0f)
            {
                v.active = false;
                return;
            }
            const auto r = static_cast<float> (v.age - v.aEch - v.dEch);
            if (r >= static_cast<float> (v.rEch))
            {
                v.active = false;
                return;
            }
            const float x = r / static_cast<float> (v.rEch);
            env = v.maintien * std::exp (-4.6f * x) * (1.0f - x);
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
        float sg, sd;
        if (v.decalG <= 0.0 && v.decalD <= 0.0)
        {
            sg = hermite (lit (v.g, ip - 1), lit (v.g, ip), lit (v.g, ip + 1), lit (v.g, ip + 2));
            sd = v.d == v.g ? sg : hermite (lit (v.d, ip - 1), lit (v.d, ip), lit (v.d, ip + 1), lit (v.d, ip + 2));
        }
        else
        {
            // Un canal lu plus tot dans le fichier (decale), interpolation lineaire suffisante (20 ms au plus).
            auto litDecale = [&lit] (const float* s, double p) {
                const auto k = static_cast<std::int64_t> (std::floor (p));
                const auto t = static_cast<float> (p - static_cast<double> (k));
                return lit (s, k) + t * (lit (s, k + 1) - lit (s, k));
            };
            sg = litDecale (v.g, v.pos - v.decalG);
            sd = litDecale (v.d, v.pos - v.decalD);
        }

        // Fondus : celui du son (entree), et en fin de region le plus long du son et de 3 ms (rien ne claque).
        auto fondus = [&v] (double p) {
            float k = 1.0f;
            const double reste = v.fin - p;
            if (reste < v.fondu)
                k *= static_cast<float> (std::clamp (reste / v.fondu, 0.0, 1.0));
            const double ecoule = p - v.debut;
            if (ecoule < v.fonduDebut)
                k *= static_cast<float> (std::clamp (ecoule / v.fonduDebut, 0.0, 1.0));
            return k;
        };
        sg *= fondus (v.pos - v.decalG);
        sd *= fondus (v.pos - v.decalD);

        if (v.hp)
        {
            sg = v.svfHp.passeHaut (0, sg);
            sd = v.svfHp.passeHaut (1, sd);
        }
        if (v.lp)
        {
            sg = v.svfLp.passeBas (0, sg);
            sd = v.svfLp.passeBas (1, sd);
        }

        float ts = 1.0f;
        if (v.serre)
        {
            if (v.tsS > 0.0f)
            {
                ts = (1.0f + v.tsA * v.eA) * (1.0f + v.tsS * (1.0f - v.eS));
                v.eS *= v.cS;
            }
            else
            {
                ts = (1.0f + v.tsA * v.eA) * v.sus;
                if (v.age >= v.tsMaintien)
                    v.sus *= v.cS;
            }
            v.eA *= v.cA;
        }
        float a = env * v.gain * ts;
        if (v.arretA >= 0 && i >= v.arretA)
        {
            // Extinction en cosinus (Gate, Mono) : douce au debut et a la fin, aucun clic.
            v.phaseArret += v.pasArret;
            if (v.phaseArret >= 1.0f)
            {
                v.active = false;
                return;
            }
            a *= 0.5f + 0.5f * std::cos (3.14159265f * v.phaseArret);
        }
        g[i] += sg * a;
        d[i] += sd * a;

        v.pos += v.pas;
        ++v.age;
        if (v.pos >= v.fin + std::max (v.decalG, v.decalD))
        {
            v.active = false;
            return;
        }
    }
    if (v.arretA > 0)
        v.arretA = 0; // l'extinction continue des le debut du bloc suivant
    v.svfHp.assainir();
    v.svfLp.assainir();
}

void Lecteur::process (float* g, float* d, int n, const DonneesPool& pool) noexcept
{
    if (n <= 0)
        return;
    if (arretDemande >= 0)
    {
        // Gate : plus aucun coup apres l'arret, les voix en cours s'eteignent en 5 ms.
        const int a = std::min (arretDemande, n - 1);
        if (enFill)
            while (prochain < nbEvts && evts[prochain].t < horloge + a)
            {
                const auto& e = evts[prochain];
                demarrerVoix (fill.coups[e.coup], e.gain, static_cast<int> (std::max<std::int64_t> (0, e.t - horloge)), pool, e.pitch, e.serre, e.haas);
                ++prochain;
            }
        enFill = false;
        for (auto& v : voix)
            if (v.active)
                eteindre (v, std::max (a, v.retard), 0.005f);
        arretDemande = -1;
    }
    if (enFill)
    {
        // Evenements de ce bloc, a l'echantillon pres.
        while (prochain < nbEvts && evts[prochain].t < horloge + n)
        {
            const auto& e = evts[prochain];
            const int decalage = static_cast<int> (std::max<std::int64_t> (0, e.t - horloge));
            const auto& c = fill.coups[e.coup];
            demarrerVoix (c, e.gain, decalage, pool, e.pitch, e.serre, e.haas);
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
