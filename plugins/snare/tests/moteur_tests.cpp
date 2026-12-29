// Tests du moteur de Droz Snare, en C++ pur (sans JUCE). Lances par ctest (snare_moteur).
#include "moteur/Analyse.h"
#include "moteur/Moteur.h"

#include <cstdio>
#include <functional>
#include <random>

using namespace snare;

namespace
{
int echecs = 0;
constexpr double SR = 48000.0;

void verifier (bool ok, const char* nom, const char* detail = "")
{
    std::printf ("  %s  %s %s\n", ok ? "OK    " : "ECHEC ", nom, detail);
    if (! ok)
        ++echecs;
}

/** Snare de synthese : bruit qui decroit + corps sinus, deterministe. */
std::unique_ptr<Echantillon> snareTest (unsigned graine, float corpsHz = 190.0f, double sr = SR, float secondes = 0.5f)
{
    auto e = std::make_unique<Echantillon>();
    e->sr = sr;
    const int n = static_cast<int> (secondes * sr);
    e->g.resize (static_cast<size_t> (n));
    std::minstd_rand rng (graine);
    std::uniform_real_distribution<float> d (-1.0f, 1.0f);
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float> (i / sr);
        const float bruit = d (rng) * std::exp (-t / 0.06f) * 0.5f;
        const float corps = std::sin (6.2831853f * corpsHz * t) * std::exp (-t / 0.12f) * 0.6f;
        e->g[static_cast<size_t> (i)] = (bruit + corps) * std::min (1.0f, t / 0.0005f);
    }
    e->nom = "test";
    analyserEchantillon (*e);
    return e;
}

/** Sinus doux (fondu d'entree 2 ms) : tout grand saut en sortie est un clic. */
std::unique_ptr<Echantillon> sinusDoux (float hz = 200.0f, float secondes = 1.0f)
{
    auto e = std::make_unique<Echantillon>();
    e->sr = SR;
    const int n = static_cast<int> (secondes * SR);
    e->g.resize (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float> (i / SR);
        e->g[static_cast<size_t> (i)] = 0.8f * std::sin (6.2831853f * hz * t) * std::min (1.0f, t / 0.002f);
    }
    e->transitoire = 0;
    return e;
}

struct Rendu
{
    std::vector<float> L, R;
};

Rendu rendre (const Params& p, const Modele& m, int n, OptionsRendu o = {})
{
    Rendu r;
    r.L.resize (static_cast<size_t> (n));
    r.R.resize (static_cast<size_t> (n));
    Moteur::rendreCoup (p, m, SR, n, r.L.data(), r.R.data(), o);
    return r;
}

Params paramsVides()
{
    Params p;
    for (auto& l : p.l)
        l.on = false;
    return p;
}

Modele modeleVide()
{
    Modele m;
    for (int k = 0; k < nbLayers; ++k)
        enveloppesParDefaut (m.l[k].env, k == idxSynth);
    return m;
}

float ecartMax (const std::vector<float>& a, const std::vector<float>& b, int debut = 0, int fin = -1)
{
    if (fin < 0)
        fin = static_cast<int> (std::min (a.size(), b.size()));
    float m = 0.0f;
    for (int i = debut; i < fin; ++i)
        m = std::max (m, std::abs (a[static_cast<size_t> (i)] - b[static_cast<size_t> (i)]));
    return m;
}

float saut (const std::vector<float>& a, int debut = 1, int fin = -1)
{
    if (fin < 0)
        fin = static_cast<int> (a.size());
    float m = 0.0f;
    for (int i = std::max (1, debut); i < fin; ++i)
        m = std::max (m, std::abs (a[static_cast<size_t> (i)] - a[static_cast<size_t> (i - 1)]));
    return m;
}

double energie (const std::vector<float>& a)
{
    double e = 0.0;
    for (float v : a)
        e += static_cast<double> (v) * v;
    return e;
}

//==============================================================================
void testBoutABout()
{
    std::printf ("Bout a bout\n");
    auto s = snareTest (7);
    Params p = paramsVides();
    Modele m = modeleVide();
    const Role roles[3] { Role::attaque, Role::corps, Role::queue };
    for (int k = 0; k < 3; ++k)
    {
        p.l[k].on = true;
        p.l[k].role = roles[k];
        m.l[k].ech = s.get();
    }
    p.parts = true;
    Moteur::mesurerRho (p, m, SR);
    char d[128];
    std::snprintf (d, sizeof d, "(rho %.4f / %.4f)", m.rho[0], m.rho[1]);
    verifier (m.rho[0] > 0.999f && m.rho[1] > 0.999f, "meme sample des deux cotes : ressemblance 1, fondu lineaire", d);

    const int n = static_cast<int> (0.45 * SR);
    // chaque layer est muet hors de sa zone, fondu compris
    float b[2], x[2];
    Moteur::zonesEffectives (p, b, x);
    bool muet = true;
    for (int k = 0; k < 3; ++k)
    {
        OptionsRendu o;
        o.seulLayer = k;
        const auto r = rendre (p, m, n, o);
        for (int i = 0; i < n; ++i)
        {
            const float t = static_cast<float> (i * 1000.0 / SR);
            bool dedans = true;
            if (k == 0)
                dedans = t < b[0] + 0.5f * x[0] + 0.03f;
            if (k == 1)
                dedans = t > b[0] - 0.5f * x[0] - 0.03f && t < b[1] + 0.5f * x[1] + 0.03f;
            if (k == 2)
                dedans = t > b[1] - 0.5f * x[1] - 0.03f;
            if (! dedans && std::abs (r.L[static_cast<size_t> (i)]) > 0.0f)
                muet = false;
        }
    }
    verifier (muet, "chaque layer est muet hors de sa zone (fondus compris)");

    // la somme des trois = le sample d'origine joue seul
    const auto somme = rendre (p, m, n);
    Params q = paramsVides();
    q.l[0].on = true;
    Modele m1 = modeleVide();
    m1.l[0].ech = s.get();
    const auto seul = rendre (q, m1, n);
    const float e = ecartMax (somme.L, seul.L);
    std::snprintf (d, sizeof d, "(ecart max %.2e)", e);
    verifier (e < 1.0e-5f, "meme sample dans les trois roles = sample d'origine, sans creux ni bosse", d);

    // deux sons sans rapport : la courbe auto garde l'energie (pas de creux au milieu du fondu)
    auto s2 = snareTest (99, 330.0f);
    m.l[1].ech = s2.get();
    Moteur::mesurerRho (p, m, SR);
    std::snprintf (d, sizeof d, "(rho %.3f)", m.rho[0]);
    verifier (m.rho[0] < 0.6f, "deux sons differents : ressemblance basse, fondu vers la puissance constante", d);
    bool loi = true;
    for (float u = 0.0f; u <= 1.0f; u += 0.05f)
        for (float rho : { 0.0f, 0.5f, 1.0f })
        {
            const float gi = Moteur::loiFondu (u, rho, true), go = Moteur::loiFondu (u, rho, false);
            loi = loi && std::abs (gi * gi + go * go + 2 * rho * gi * go - 1.0f) < 1.0e-4f;
        }
    verifier (loi, "loi de fondu : energie constante pour toute ressemblance");
}

void testSuperpose()
{
    std::printf ("Superpose\n");
    auto a = snareTest (1), b = snareTest (2, 240.0f), c = snareTest (3, 160.0f);
    Params p = paramsVides();
    Modele m = modeleVide();
    const Echantillon* s[3] { a.get(), b.get(), c.get() };
    for (int k = 0; k < 3; ++k)
    {
        p.l[k].on = true;
        m.l[k].ech = s[k];
        p.l[k].decal = 3.0f * k;
        p.l[k].pitch = -2.0f + 2.0f * k;
        p.l[k].filtre = -0.3f + 0.3f * k;
        p.l[k].pan = -0.5f + 0.5f * k;
    }
    p.l[idxSynth].on = true;
    const int n = static_cast<int> (0.4 * SR);
    const auto tout = rendre (p, m, n);
    std::vector<float> somme (static_cast<size_t> (n), 0.0f);
    for (int k : { 0, 1, 2, idxSynth })
    {
        OptionsRendu o;
        o.seulLayer = k;
        const auto r = rendre (p, m, n, o);
        for (int i = 0; i < n; ++i)
            somme[static_cast<size_t> (i)] += r.L[static_cast<size_t> (i)];
    }
    char d[64];
    const float e = ecartMax (tout.L, somme);
    std::snprintf (d, sizeof d, "(ecart %.2e)", e);
    verifier (e < 1.0e-5f, "somme des layers Libres = layers rendus separement", d);
}

void testMixte()
{
    std::printf ("Mixte\n");
    auto a = snareTest (4), b = snareTest (5, 230.0f), lib = snareTest (6, 150.0f);
    Params p = paramsVides();
    Modele m = modeleVide();
    p.parts = true;
    p.l[0].on = p.l[1].on = p.l[2].on = true;
    p.l[0].role = Role::attaque;
    p.l[1].role = Role::corps;
    p.l[2].role = Role::libre;
    m.l[0].ech = a.get();
    m.l[1].ech = b.get();
    m.l[2].ech = lib.get();
    const int n = static_cast<int> (0.4 * SR);
    OptionsRendu o;
    o.seulLayer = 2;
    const auto avant = rendre (p, m, n, o);
    Params q = p;
    q.frontiere[0] = 40.0f;
    q.frontiere[1] = 150.0f;
    q.fondu[0] = 30.0f;
    const auto apres = rendre (q, m, n, o);
    verifier (ecartMax (avant.L, apres.L) == 0.0f, "un layer Libre ne change pas quand on bouge les frontieres");
    // et dans le mixage complet : seule la part des zones change
    const auto toutA = rendre (p, m, n), toutB = rendre (q, m, n);
    std::vector<float> zA (static_cast<size_t> (n)), zB (zA.size());
    for (int k : { 0, 1 })
    {
        OptionsRendu ok;
        ok.seulLayer = k;
        const auto ra = rendre (p, m, n, ok), rb = rendre (q, m, n, ok);
        for (int i = 0; i < n; ++i)
        {
            zA[static_cast<size_t> (i)] += ra.L[static_cast<size_t> (i)];
            zB[static_cast<size_t> (i)] += rb.L[static_cast<size_t> (i)];
        }
    }
    float e = 0.0f;
    for (int i = 0; i < n; ++i)
        e = std::max (e, std::abs ((toutA.L[static_cast<size_t> (i)] - zA[static_cast<size_t> (i)]) - (toutB.L[static_cast<size_t> (i)] - zB[static_cast<size_t> (i)])));
    verifier (e < 1.0e-5f, "mixage complet : la part Libre reste identique");
}

void testDefilement()
{
    std::printf ("Defilement\n");
    auto s = snareTest (8);
    Params p = paramsVides();
    Modele m = modeleVide();
    p.l[0].on = true;
    m.l[0].ech = s.get();
    const int n = static_cast<int> (0.3 * SR);
    const auto base = rendre (p, m, n + 2000);
    for (int decal : { 1, 37, 480, 1500 })
    {
        Modele md = m;
        md.l[0].defil = decal;
        const auto r = rendre (p, md, n);
        // fondu de sortie identique : on compare loin de la fin du sample
        char d[64];
        // les 0,75 premieres ms portent le micro-fondu de depart (contenu pris au milieu)
        const float e = ecartMax (r.L, std::vector<float> (base.L.begin() + decal, base.L.begin() + decal + n), 40);
        std::snprintf (d, sizeof d, "(%d ech., ecart %.2e)", decal, e);
        verifier (e < 1.0e-6f, "le contenu avance du bon nombre d'echantillons", d);
    }
    // en zone : la fenetre et l'enveloppe ne bougent pas
    p.parts = true;
    p.l[0].role = Role::corps;
    m.l[0].env[0].vider();
    m.l[0].env[0].ajouter (0.0f, 1.0f);
    m.l[0].env[0].ajouter (200.0f, 0.2f, 0.3f);
    Modele md = m;
    md.l[0].defil = 300;
    const auto rz = rendre (p, md, n);
    Params libre = p;
    libre.parts = false;
    const auto rl = rendre (libre, md, n);
    float e = 0.0f;
    const float rho[2] { 1.0f, 1.0f };
    for (int i = 0; i < n; ++i)
        e = std::max (e, std::abs (rz.L[static_cast<size_t> (i)] - rl.L[static_cast<size_t> (i)] * Moteur::gainZone (Role::corps, static_cast<float> (i * 1000.0 / SR), p, rho)));
    verifier (e < 1.0e-5f, "zones et enveloppes immobiles pendant le defilement");
    // au-dela du debut du sample : silence puis contenu, sans saut
    Modele avant = m;
    avant.l[0].defil = -2400;
    p.parts = false;
    const auto ra = rendre (p, avant, n);
    float silence = 0.0f;
    for (int i = 0; i < 2300; ++i)
        silence = std::max (silence, std::abs (ra.L[static_cast<size_t> (i)]));
    verifier (silence == 0.0f, "avant le debut du sample : silence");
}

void testPhase()
{
    std::printf ("Phase\n");
    auto s = snareTest (11);
    for (int cas = 0; cas < 3; ++cas)
    {
        Params p = paramsVides();
        Modele m = modeleVide();
        p.l[0].on = p.l[1].on = true;
        m.l[0].ech = m.l[1].ech = s.get();
        p.l[1].volDb = -3.0f;
        p.parts = true;              // le decalage ne joue qu'en mode Parts (layers Libres : frontieres sans effet)
        if (cas == 0 || cas == 2)
            p.l[1].decal = 1.0f;     // 1 ms plus tard
        if (cas == 1 || cas == 2)
            p.l[1].inverse = true;   // polarite inversee
        const auto res = alignerPhases (p, m, SR, -1, 0);
        const auto r = rendre (p, m, static_cast<int> (0.3 * SR));
        Params q = paramsVides();
        q.l[0].on = true;
        Modele mq = modeleVide();
        mq.l[0].ech = s.get();
        const auto un = rendre (q, mq, static_cast<int> (0.3 * SR));
        const double gain = energie (r.L) / energie (un.L);
        const double attendu = std::pow (1.0 + std::pow (10.0, -3.0 / 20.0), 2.0);
        char d[128];
        std::snprintf (d, sizeof d, "(decalage %.3f ms, polarite %s, cumul %.2f / %.2f)", res.empty() ? 0.0f : res[0].decalageMs,
                       ! res.empty() && res[0].inverse ? "retournee" : "gardee", gain, attendu);
        const char* nom = cas == 0 ? "copie decalee de 1 ms realignee" : (cas == 1 ? "copie inversee remise en phase" : "copie decalee et inversee realignee");
        verifier (! res.empty() && res[0].applique && gain > 0.98 * attendu, nom, d);
    }
    // gain negligeable : rien n'est applique
    Params p = paramsVides();
    Modele m = modeleVide();
    p.l[0].on = p.l[1].on = true;
    m.l[0].ech = m.l[1].ech = s.get();
    const auto res = alignerPhases (p, m, SR, -1, 0);
    verifier (! res.empty() && ! res[0].applique && m.l[1].alignMs == 0.0f, "deja en phase : rien n'est change");
}

/** Frequence instantanee mesuree par les passages a zero montants autour de t (ms). */
double frequenceA (const std::vector<float>& x, double tMs)
{
    const int c = static_cast<int> (tMs * 0.001 * SR);
    std::vector<double> z;
    for (int i = std::max (1, c - 1200); i < std::min (static_cast<int> (x.size()), c + 1200); ++i)
        if (x[static_cast<size_t> (i - 1)] < 0.0f && x[static_cast<size_t> (i)] >= 0.0f)
        {
            const double f = x[static_cast<size_t> (i - 1)] / (x[static_cast<size_t> (i - 1)] - x[static_cast<size_t> (i)]);
            z.push_back (i - 1 + f);
        }
    // la periode dont le milieu est le plus proche de c
    // frequence de chaque periode, placee a son milieu, puis interpolee a c
    for (size_t k = 2; k < z.size(); ++k)
    {
        const double m0 = 0.5 * (z[k - 1] + z[k - 2]), m1 = 0.5 * (z[k] + z[k - 1]);
        if (m1 >= c)
        {
            const double f0 = SR / (z[k - 1] - z[k - 2]), f1 = SR / (z[k] - z[k - 1]);
            return f0 + (f1 - f0) * (c - m0) / (m1 - m0);
        }
    }
    return 0.0;
}

void testSynth()
{
    std::printf ("SYNTH\n");
    Params p = paramsVides();
    Modele m = modeleVide();
    p.l[idxSynth].on = true;
    auto& ms = m.l[idxSynth];
    ms.env[0].vider();
    ms.env[0].ajouter (0.0f, 1.0f);
    ms.env[0].ajouter (300.0f, 1.0f);
    ms.env[0].ajouter (301.0f, 0.0f);
    ms.env[1].vider();
    ms.env[1].ajouter (0.0f, 400.0f, 0.0f);
    ms.env[1].ajouter (100.0f, 100.0f, 0.0f);
    ms.env[1].ajouter (300.0f, 100.0f);
    const auto r = rendre (p, m, static_cast<int> (0.32 * SR));
    double pire = 0.0;
    for (double t : { 15.0, 30.0, 50.0, 70.0, 90.0, 150.0, 250.0 })
    {
        const double attendu = t < 100.0 ? 400.0 - 3.0 * t : 100.0;
        pire = std::max (pire, std::abs (frequenceA (r.L, t) / attendu - 1.0));
        std::printf ("    t %.0f ms : %.1f Hz (attendu %.1f)\n", t, frequenceA (r.L, t), attendu);
    }
    char d[64];
    std::snprintf (d, sizeof d, "(ecart max %.2f %%)", 100.0 * pire);
    verifier (pire < 0.04, "la frequence mesuree suit la courbe dessinee", d);
    {
        // SYNTH est mono, au centre : meme niveau a gauche et a droite
        double eg = 0.0, ed = 0.0, diff = 0.0;
        for (size_t i = 0; i < r.L.size(); ++i)
        {
            eg += r.L[i] * r.L[i];
            ed += r.R[i] * r.R[i];
            diff = std::max (diff, (double) std::abs (r.L[i] - r.R[i]));
        }
        char c[96];
        std::snprintf (c, sizeof c, "(gauche %.3f, droite %.3f, ecart max %.2g)", std::sqrt (eg), std::sqrt (ed), diff);
        verifier (eg > 1.0 && diff < 1.0e-6, "SYNTH au centre (meme son a gauche et a droite)", c);
    }

    // keytrack selectif : seul le point marque suit la note
    p.l[idxSynth].keytrack = true;
    ms.env[1].p[0].suit = false;
    ms.env[1].p[1].suit = true;
    ms.env[1].p[2].suit = true;
    OptionsRendu o;
    o.note = 72;
    const auto rk = rendre (p, m, static_cast<int> (0.32 * SR), o);
    const double fFin = frequenceA (rk.L, 250.0), fDebut = frequenceA (rk.L, 2.0);
    std::snprintf (d, sizeof d, "(fin %.0f Hz, debut %.0f Hz)", fFin, fDebut);
    verifier (std::abs (fFin / 200.0 - 1.0) < 0.03 && fDebut > 330.0 && fDebut < 420.0, "keytrack selectif : seuls les points choisis suivent la note", d);

    // verrou de phase : changer l'attaque ne change pas le corps
    p.l[idxSynth].keytrack = false;
    ms.verrouPhase = 1;
    const auto r1 = rendre (p, m, static_cast<int> (0.3 * SR));
    ms.env[1].p[0].v = 900.0f;
    ms.env[1].p[0].courbe = 0.5f;
    const auto r2 = rendre (p, m, static_cast<int> (0.3 * SR));
    const int apres = static_cast<int> (0.12 * SR);
    const float e = ecartMax (r1.L, r2.L, apres);
    std::snprintf (d, sizeof d, "(ecart sur le corps %.3f)", e);
    verifier (e < 0.05f, "verrou de phase : nouvelle attaque, meme phase du corps", d);
    ms.verrouPhase = -1;
    const auto r3 = rendre (p, m, static_cast<int> (0.3 * SR));
    verifier (ecartMax (r1.L, r3.L, apres) > 0.3f, "sans verrou, la phase du corps bouge (le test a du sens)");

    // phase de depart : chaque coup part a la meme phase
    p.l[idxSynth].phase = 90.0f;
    const auto rp = rendre (p, m, 16);
    verifier (std::abs (rp.L[0] - 1.0f) < 1.0e-3f, "phase de depart 90 degres : le coup part au sommet");
}

void testClics()
{
    std::printf ("Clics\n");
    auto s = sinusDoux();
    auto s2 = sinusDoux (130.0f);
    Params p = paramsVides();
    Modele m = modeleVide();
    p.l[0].on = true;
    m.l[0].ech = s.get();
    const float pente = 6.2831853f * 200.0f * 0.8f / static_cast<float> (SR); // plus grand pas naturel du sinus
    const float seuil = 2.5f * pente;

    Moteur mot;
    mot.prepare (SR);
    mot.setParams (p);
    mot.setModele (m);
    mot.caler();
    const int n = static_cast<int> (1.5 * SR);
    std::vector<float> L (static_cast<size_t> (n)), R (L.size());
    std::minstd_rand rng (5);
    int pos = 0;
    int prochain = 0;
    int coups = 0;
    while (pos < n)
    {
        if (pos >= prochain)
        {
            OptionsCoup c;
            c.graine = static_cast<std::uint32_t> (pos);
            mot.declencher (c);
            prochain = pos + 300 + static_cast<int> (rng() % 3000);
            ++coups;
            // defilement et changement de sample pendant que ca joue
            Modele mm = m;
            mm.l[0].defil = static_cast<int> (rng() % 4000);
            mm.l[0].ech = (coups % 2) ? s2.get() : s.get();
            mot.setModele (mm);
        }
        const int k = std::min ({ 64, n - pos, prochain - pos });
        mot.rendre (L.data() + pos, R.data() + pos, k);
        pos += k;
    }
    char d[96];
    const float pire = saut (L);
    std::snprintf (d, sizeof d, "(%d coups, plus grand saut %.4f, seuil %.4f)", coups, pire, seuil);
    verifier (pire < seuil, "redeclenchement rapide, defilement et changement de sample sans clic", d);
}

void testRepetabilite()
{
    std::printf ("Repetabilite\n");
    auto a = snareTest (21), b = snareTest (22, 210.0f);
    Params p;
    Modele m = modeleVide();
    m.l[0].ech = a.get();
    m.l[1].ech = b.get();
    for (int k = 2; k < nbSamples; ++k)
        p.l[k].on = false;
    for (auto& l : p.l)
    {
        l.varVol = l.varPitch = l.varFiltre = l.varDepart = 0.8f;
        l.filtre = -0.2f;
        l.sat = 0.3f;
    }
    p.parts = true;
    p.l[0].role = Role::attaque;
    p.l[1].role = Role::corps;
    p.queues = true;
    const int n = static_cast<int> (1.2 * SR);
    auto passe = [&] (int bloc) {
        Moteur mot;
        mot.prepare (SR);
        mot.setParams (p);
        mot.setModele (m);
        mot.caler();
        std::vector<float> L (static_cast<size_t> (n)), R (L.size());
        const int coups[] { 0, 4410, 9000, 15000, 22050, 30000, 41000 };
        int pos = 0, c = 0;
        while (pos < n)
        {
            if (c < 7 && pos == coups[c])
            {
                OptionsCoup o;
                o.graine = static_cast<std::uint32_t> (coups[c] * 31 + 7);
                o.velocite = 0.5f + 0.07f * c;
                mot.declencher (o);
                ++c;
            }
            int k = std::min (bloc, n - pos);
            if (c < 7)
                k = std::min (k, coups[c] - pos);
            mot.rendre (L.data() + pos, R.data() + pos, k);
            pos += k;
        }
        return L;
    };
    const auto ref = passe (512);
    bool pareil = true;
    for (int bloc : { 16, 17, 64, 333, 2048 })
        pareil = pareil && ecartMax (ref, passe (bloc)) == 0.0f;
    verifier (pareil, "meme passage, meme son, blocs de 16 a 2048");
    verifier (ecartMax (ref, passe (512)) == 0.0f, "deux rendus identiques au bit pres");
    // les variations changent bien le son d'un coup a l'autre
    Moteur mot;
    mot.prepare (SR);
    mot.setParams (p);
    mot.setModele (m);
    mot.caler();
    std::vector<float> x (4800), y (4800), z (4800);
    OptionsCoup o;
    o.graine = 1;
    mot.declencher (o);
    mot.rendre (x.data(), z.data(), 4800);
    o.graine = 2;
    mot.declencher (o);
    mot.rendre (y.data(), z.data(), 4800);
    verifier (ecartMax (x, y, 200, 4800) > 1.0e-3f, "micro-variations : deux coups successifs different");
}

void testFin()
{
    std::printf ("Fin du coup\n");
    auto a = snareTest (31);
    Params p;
    Modele m = modeleVide();
    m.l[0].ech = a.get();
    Moteur mot;
    mot.prepare (SR);
    mot.setParams (p);
    mot.setModele (m);
    mot.caler();
    mot.declencher ({});
    std::vector<float> L (static_cast<size_t> (SR)), R (L.size());
    mot.rendre (L.data(), R.data(), static_cast<int> (SR));
    verifier (! mot.actif(), "le coup s'eteint de lui-meme (one-shot)");
    float fin = 0.0f;
    for (size_t i = L.size() - 4800; i < L.size(); ++i)
        fin = std::max (fin, std::abs (L[i]));
    verifier (fin == 0.0f, "silence vrai apres le coup");
    // transitoire detecte apres un blanc
    std::vector<float> x (4800, 0.0f);
    for (int i = 1000; i < 4800; ++i)
        x[static_cast<size_t> (i)] = std::sin (0.05f * i) * std::exp (-(i - 1000) / 800.0f);
    const int t = detecterTransitoire (x.data(), 4800, SR);
    verifier (t >= 995 && t <= 1010, "transitoire detecte au debut de l'attaque");
}

//==============================================================================
void testStereoMaster()
{
    std::printf ("Haas, Width, Pitch master, Master env (0.2.0)\n");
    char d[160];
    auto a = snareTest (41);
    // un sample stereo : la droite differe de la gauche (autre graine)
    auto st = snareTest (42);
    {
        auto b = snareTest (43);
        st->d = b->g;
        st->d.resize (st->g.size(), 0.0f);
    }
    Params p = paramsVides();
    p.l[0].on = true;
    Modele m = modeleVide();
    m.l[0].ech = a.get();
    const int n = static_cast<int> (0.4 * SR);
    const auto ref = rendre (p, m, n);

    // Haas : +10 ms retarde la droite de 480 echantillons, la gauche ne bouge pas
    p.l[0].haasMs = 10.0f;
    const auto h = rendre (p, m, n);
    const int dec = static_cast<int> (0.010 * SR);
    float eD = 0.0f;
    for (int i = dec; i < n; ++i)
        eD = std::max (eD, std::abs (h.R[static_cast<size_t> (i)] - ref.R[static_cast<size_t> (i - dec)]));
    std::snprintf (d, sizeof d, "(gauche %.2g, droite decalee %.2g)", ecartMax (h.L, ref.L), eD);
    verifier (ecartMax (h.L, ref.L) < 1.0e-6f && eD < 1.0e-5f && saut (h.R, 1, dec - 2) < 1.0e-6f, "Haas +10 ms : la droite arrive 10 ms apres", d);
    p.l[0].haasMs = -10.0f;
    const auto hg = rendre (p, m, n);
    verifier (ecartMax (hg.R, ref.R) < 1.0e-6f && energie (std::vector<float> (hg.L.begin(), hg.L.begin() + dec - 2)) < 1.0e-12,
              "Haas -10 ms : c'est la gauche qui arrive apres");
    p.l[0].haasMs = 0.0f;
    verifier (ecartMax (rendre (p, m, n).L, ref.L) == 0.0f, "Haas a 0 : le son passe tel quel (au bit pres)");

    // la fin du retard est rendue : rien n'est coupe, puis silence vrai
    {
        p.l[0].haasMs = 30.0f;
        Moteur mot;
        mot.prepare (SR);
        mot.setParams (p);
        mot.setModele (m);
        mot.caler();
        mot.declencher ({});
        std::vector<float> L (static_cast<size_t> (SR)), R (L.size());
        mot.rendre (L.data(), R.data(), static_cast<int> (SR));
        double eR = 0.0, eL = 0.0;
        for (size_t i = 0; i < L.size(); ++i)
        {
            eL += (double) L[i] * L[i];
            eR += (double) R[i] * R[i];
        }
        std::snprintf (d, sizeof d, "(energie gauche %.3f, droite %.3f)", eL, eR);
        verifier (std::abs (eL - eR) < 1.0e-3 * eL && ! mot.actif() && R.back() == 0.0f, "Haas 30 ms : la droite finie en entier, puis silence", d);
        p.l[0].haasMs = 0.0f;
    }

    // Width : 0 = mono, 100 % = tel quel, 200 % = cote double ; sans effet sur un sample mono
    m.l[0].ech = st.get();
    const auto s1 = rendre (p, m, n);
    p.l[0].largeur = 0.0f;
    const auto s0 = rendre (p, m, n);
    p.l[0].largeur = 2.0f;
    const auto s2 = rendre (p, m, n);
    float side2 = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const size_t j = static_cast<size_t> (i);
        side2 = std::max (side2, std::abs ((s2.L[j] - s2.R[j]) - 2.0f * (s1.L[j] - s1.R[j])));
    }
    std::snprintf (d, sizeof d, "(mono %.2g, cote x2 %.2g)", ecartMax (s0.L, s0.R), side2);
    verifier (ecartMax (s0.L, s0.R) < 1.0e-6f && side2 < 1.0e-5f && energie (s1.L) > 1.0, "Width : 0 % mono, 200 % stereo doublee", d);
    m.l[0].ech = a.get();
    p.l[0].largeur = 0.0f;
    verifier (ecartMax (rendre (p, m, n).L, ref.L) < 1.0e-6f, "Width sur un sample mono : rien ne change");
    p.l[0].largeur = 1.0f;

    // Pitch master : meme son que le pitch du layer
    p.pitchMaster = 7.0f;
    const auto pm = rendre (p, m, n);
    p.pitchMaster = 0.0f;
    p.l[0].pitch = 7.0f;
    const auto pl = rendre (p, m, n);
    p.l[0].pitch = 0.0f;
    std::snprintf (d, sizeof d, "(ecart %.2g)", ecartMax (pm.L, pl.L));
    verifier (ecartMax (pm.L, pl.L) < 1.0e-6f && ecartMax (pm.L, ref.L) > 0.05f, "Pitch master +7 = pitch du layer +7", d);

    // Master env : a plat (ou eteinte) ne change rien ; 0 apres 60 ms coupe tout le coup
    m.envMaster.vider();
    m.envMaster.ajouter (0.0f, 1.0f);
    verifier (ecartMax (rendre (p, m, n).L, ref.L) == 0.0f, "Master env a plat : le son passe tel quel");
    m.envMaster.ajouter (40.0f, 1.0f);
    m.envMaster.ajouter (60.0f, 0.0f);
    const auto me = rendre (p, m, n);
    const int apres = static_cast<int> (0.061 * SR);
    double reste = 0.0;
    for (int i = apres; i < n; ++i)
        reste += (double) me.L[static_cast<size_t> (i)] * me.L[static_cast<size_t> (i)];
    std::snprintf (d, sizeof d, "(energie apres 60 ms %.2g, avant %.3f)", reste, energie (me.L));
    verifier (reste < 1.0e-12 && ecartMax (me.L, ref.L, 0, static_cast<int> (0.039 * SR)) == 0.0f && saut (me.L) <= saut (ref.L) + 1.0e-3f,
              "Master env : le coup s'arrete a 60 ms, rien ne change avant", d);
    p.masterEnvOn = false;
    verifier (ecartMax (rendre (p, m, n).L, ref.L) == 0.0f, "Master env eteinte : le son d'origine");
}
} // namespace

int main()
{
    testBoutABout();
    testSuperpose();
    testMixte();
    testDefilement();
    testPhase();
    testSynth();
    testClics();
    testRepetabilite();
    testFin();
    testStereoMaster();
    std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
