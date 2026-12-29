#include "Moteur.h"

namespace transi
{
static constexpr float tranchant = 0.45f; // plus grand pas de gain par morceau : une coupure verticale dure environ 3 ms

int morceauPour (double sampleRate) noexcept { return sampleRate > 100000.0 ? 256 : sampleRate > 50000.0 ? 128 : 64; }

static float versCible (float g, float cible) noexcept { return g + juce::jlimit (-tranchant, tranchant, cible - g); }

static void rampe (float* x, int n, float a, float b) noexcept
{
    const float d = (b - a) / (float) n;
    for (int i = 0; i < n; ++i)
        x[i] *= a + d * (float) (i + 1);
}

// ---------------------------------------------------------------- plan
static juce::uint64 empreinte (const Lane& l, bool master)
{
    juce::uint64 h = 1469598103934665603ull;
    auto m = [&h] (juce::uint64 x) { h = (h ^ x) * 1099511628211ull; };
    m ((juce::uint64) l.uid);
    m ((juce::uint64) l.type);
    for (int f : l.ordre)
        m ((juce::uint64) (f * 2 + (l.fx[(size_t) f] ? 1 : 0)));
    m ((juce::uint64) (l.ch[chFiltre] == 2 ? 1 : 0)); // le mode Clean n'a pas la meme latence
    if (! master)
    {
        m ((juce::uint64) l.ch[chTable]);
        m ((juce::uint64) l.ch[chNoise]);
        m ((juce::uint64) l.smp.id.hashCode64());
        m ((juce::uint64) (l.smp.envers ? 1 : 0) + (l.smp.tape ? 2u : 0u) + (l.smp.boucle ? 4u : 0u) + (juce::uint64) l.smp.fit * 8u);
        m ((juce::uint64) (l.smp.depart * 1.0e9));
        if (l.type == Type::audio) // le bloc se lit autrement ; sa place, elle, se rattrape en fondu (LecteurBloc)
            for (double x : { l.smp.fin * 1.0e9, l.smp.phase * 1.0e9, l.smp.tours * 1.0e6 })
                m ((juce::uint64) x);
    }
    return h;
}

/** Vitesse de lecture d'un sample (secondes par seconde), sans LFO. */
static double vitesseEn (const Etat& e, const Lane& l, float p) noexcept
{
    double x = vraie (sm_scan, valeur (e, l, sm_scan, p, l.v[sm_scan]));
    if (l.smp.tape)
        x *= std::exp2 (vraie (pitch, valeur (e, l, pitch, p, l.v[pitch])) / 12.0);
    return x;
}

PlanPtr fairePlan (const Etat& e, Banque& banque, const Plan* precedent, const Directs* hote)
{
    auto p = std::make_shared<Plan>();
    p->avecHote = hote != nullptr;
    if (hote != nullptr)
        p->hote = *hote;
    p->e = e;
    (void) WavetableBank::get(); // tables construites ici, jamais sur le fil audio
    for (auto type : { Type::synth, Type::sample, Type::grain, Type::audio, Type::master })
        (void) reglagesDe (type);
    bool solo = false;
    for (const auto& l : e.lanes)
        solo = solo || l.solo;
    std::array<bool, Etat::maxLanes> pris {};
    p->place.fill (-1);
    const int n = juce::jmin ((int) e.lanes.size(), Etat::maxLanes);
    if (precedent != nullptr)
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < juce::jmin ((int) precedent->e.lanes.size(), Etat::maxLanes); ++j)
                if (precedent->e.lanes[(size_t) j].uid == e.lanes[(size_t) i].uid)
                {
                    p->place[(size_t) i] = precedent->place[(size_t) j];
                    pris[(size_t) precedent->place[(size_t) j]] = true;
                }
    for (int i = 0; i < n; ++i)
    {
        const auto z = (size_t) i;
        const auto& l = e.lanes[z];
        if (p->place[z] < 0)
            for (int k = 0; k < Etat::maxLanes; ++k)
                if (! pris[(size_t) k])
                {
                    p->place[z] = k;
                    pris[(size_t) k] = true;
                    break;
                }
        p->audible[z] = solo ? l.solo : l.on; // le solo l'emporte sur le muet
        p->structure[z] = empreinte (l, false);
        if (aUnSon (l.type))
            p->sons[z] = banque.son (l.smp.id);
        if (l.type == Type::sample && l.smp.fit > 0)
        {
            const double fin = l.smp.fit == 2 ? e.centre : 1.0;
            constexpr int N = 2048;
            double s = 0;
            for (int k = 0; k < N; ++k)
                s += vitesseEn (e, l, pDe (e.centre, (k + 0.5) / N * fin));
            p->total[z] = s / N * fin;
        }
    }
    p->structure[Etat::maxLanes] = empreinte (e.master, true);
    return p;
}

Directs Directs::de (const Etat& e) noexcept
{
    Directs d;
    d.mesures = e.mesures;
    d.centre = e.centre;
    d.entree = e.master.v[m_in];
    for (size_t i = 0; i < e.lanes.size() && i < d.lanes.size(); ++i)
        d.lanes[i] = { e.lanes[i].v[vol], e.lanes[i].v[pitch], e.lanes[i].v[f_lp], e.lanes[i].v[passage] };
    return d;
}

/** Une valeur de l'hote ne compte que si elle a bouge depuis le plan : sinon un changement d'ordre des lanes ferait jouer
    un instant la valeur d'une autre place. */
Directs Plan::accorder (const Directs& d) const noexcept
{
    if (! avecHote)
        return d;
    auto r = Directs::de (e);
    auto suit = [] (auto& ici, auto maintenant, auto avant) { if (! juce::exactlyEqual (maintenant, avant)) ici = maintenant; };
    suit (r.mesures, d.mesures, hote.mesures);
    suit (r.centre, d.centre, hote.centre);
    suit (r.entree, d.entree, hote.entree);
    for (size_t i = 0; i < e.lanes.size() && i < r.lanes.size(); ++i)
    {
        suit (r.lanes[i].volume, d.lanes[i].volume, hote.lanes[i].volume);
        suit (r.lanes[i].hauteur, d.lanes[i].hauteur, hote.lanes[i].hauteur);
        suit (r.lanes[i].coupe, d.lanes[i].coupe, hote.lanes[i].coupe);
        suit (r.lanes[i].passe, d.lanes[i].passe, hote.lanes[i].passe);
    }
    return r;
}

// ---------------------------------------------------------------- horloge
Instant Horloge::zero (const Directs& d, double bpm, int n) const noexcept
{
    Instant t;
    t.bpm = bpm;
    t.duree = juce::jlimit (1, Etat::maxMesures, d.mesures) * 240.0 / bpm;
    t.centre = juce::jlimit (0.0f, 1.0f, d.centre);
    t.p = pDe (t.centre, 0.0);
    t.n = n;
    t.reste = t.duree * sr;
    t.resteCentre = t.centre * t.duree * sr;
    return t;
}

Instant Horloge::avancer (const Directs& d, double bpm, int n) noexcept
{
    auto t = zero (d, bpm, n);
    const double pas = n / (t.duree * sr);
    t.reste = (1.0 - debut) * t.duree * sr;
    t.resteCentre = (t.centre - debut) * t.duree * sr;
    t.fenetre = debut < 1.0;
    debut += pas;
    temps += n / sr;
    t.u = debut;
    t.temps = temps;
    t.p = pDe (t.centre, juce::jmin (1.0, debut));
    return t;
}

// ---------------------------------------------------------------- alignement
void Aligneur::prepare (double sampleRate, int retardMaximal)
{
    retardMax = retardMaximal;
    anneau.setSize (2, juce::nextPowerOfTwo (retardMax + Effets::maxMorceau + 1));
    coef = (float) std::exp (-1.0 / (0.0015 * sampleRate));
    pas = (float) (1.0 / (0.004 * sampleRate));
    lancer (retardMax);
}

void Aligneur::lancer (int nouveauRetard) noexcept
{
    anneau.clear();
    ecrit = trou = 0;
    retard = nouveauRetard;
    gain = 1.0f;
    dernier[0] = dernier[1] = ecart[0] = ecart[1] = 0;
    raccord = tombe = false;
}

bool Aligneur::chuter (juce::AudioBuffer<float>& b, int n) noexcept
{
    if (std::exchange (tombe, true) == false)
        anneau.clear(); // si la lane revient, elle ne ressort pas ce qui y attendait
    if (std::abs (dernier[0]) + std::abs (dernier[1]) < 1.0e-6f)
        return false;
    for (int c = 0; c < 2; ++c)
        for (int k = 0; k < n; ++k)
            b.setSample (c, k, dernier[c] *= coef);
    return true;
}

void Aligneur::changer (int nouveauRetard) noexcept
{
    retard = nouveauRetard;
    trou = retardMax + 32;
    gain = 0.0f;
    raccord = true;
}

void Aligneur::traiter (juce::AudioBuffer<float>& b, int n) noexcept
{
    const int masque = anneau.getNumSamples() - 1;
    auto *l = b.getWritePointer (0), *r = b.getWritePointer (1), *zl = anneau.getWritePointer (0), *zr = anneau.getWritePointer (1);
    if (raccord)
        for (int c = 0; c < 2; ++c)
            ecart[c] = dernier[c];
    raccord = tombe = false;
    for (int k = 0; k < n; ++k)
    {
        zl[ecrit] = std::isfinite (l[k]) ? l[k] : 0.0f;
        zr[ecrit] = std::isfinite (r[k]) ? r[k] : 0.0f;
        const int q = (ecrit - retard) & masque;
        l[k] = zl[q];
        r[k] = zr[q];
        ecrit = (ecrit + 1) & masque;
        if (gain < 1.0f)
        {
            if (trou > 0)
                --trou;
            else
                gain = juce::jmin (1.0f, gain + pas);
            ecart[0] *= coef;
            ecart[1] *= coef;
            l[k] = l[k] * gain + ecart[0];
            r[k] = r[k] * gain + ecart[1];
        }
    }
    dernier[0] = l[n - 1];
    dernier[1] = r[n - 1];
}

// ---------------------------------------------------------------- LFO
void Balanciers::lancer (int graine) noexcept
{
    for (int j = 0; j < 2; ++j)
    {
        o[j].phase = 0;
        o[j].rng.seed ((uint32_t) (77 + j + graine * 31));
        o[j].tenue = o[j].rng.bi();
    }
}

template <typename F> void Balanciers::avancer (const Etat& e, const Lane& l, float p, double dt, F&& fixe) noexcept
{
    for (int j = 0; j < 2; ++j)
    {
        ajout[j] = 0;
        const auto& f = l.lfo[(size_t) j];
        if (! f.on)
            continue;
        const int spd = j == 0 ? l1_spd : l2_spd, amt = j == 0 ? l1_amt : l2_amt;
        auto& q = o[j];
        q.phase += vraie (spd, valeur (e, l, spd, p, fixe (spd))) * dt;
        if (q.phase >= 1.0)
        {
            q.phase -= std::floor (q.phase);
            q.tenue = q.rng.bi();
        }
        const float ph = (float) q.phase;
        const float w = f.forme == 0 ? std::sin (juce::MathConstants<float>::twoPi * ph) : f.forme == 1 ? 1.0f - 4.0f * std::abs (ph - 0.5f)
                      : f.forme == 2 ? 1.0f - 2.0f * ph : f.forme == 3 ? (ph < 0.5f ? 1.0f : -1.0f) : q.tenue;
        ajout[j] = w * valeur (e, l, amt, p, fixe (amt)) * 0.5f;
    }
}

float Balanciers::sur (const Lane& l, int id, float y) const noexcept
{
    for (int j = 0; j < 2; ++j)
        if (l.lfo[(size_t) j].on && l.lfo[(size_t) j].cible == id)
        {
            // le volume ne fait que creuser, et un silence reste un silence
            if (id == vol || id == m_in)
                y = y <= 0.0f ? 0.0f : y + ajout[j] * 0.5f - std::abs (ajout[j]) * 0.5f;
            else
                y += ajout[j];
        }
    return juce::jlimit (0.0f, 1.0f, y);
}

// ---------------------------------------------------------------- voie
void Voie::prepare (double sampleRate)
{
    sr = sampleRate;
    fx.prepare (sr);
    onde.prepare (sr);
    bruit.prepare (sr);
    lecteur.prepare (sr);
    grains.prepare (sr);
    bloc.prepare (sr);
    decaleur.prepare (sr);
    aligne.prepare (sr, fx.latenceMax (Type::synth));
    structure = 0;
    uid = -1;
}

void Voie::lire (const Plan& p, int i, const Directs& d, const Instant& t) noexcept
{
    const auto& l = p.e.lanes[(size_t) i];
    const auto& q = d.lanes[(size_t) i];
    auto fixe = [&] (int id) noexcept
    {
        switch (id)
        {
            case vol: return q.volume;
            case pitch: return q.hauteur;
            case f_lp: return q.coupe;
            case passage: return q.passe;
            default: return l.v[(size_t) id];
        }
    };
    lfo.avancer (p.e, l, t.p, t.n / sr, fixe);
    for (int id : reglagesDe (l.type))
    {
        if (const int f = fxDe (id); f >= 0 && ! l.fx[(size_t) f])
            continue;
        v[(size_t) id] = vraie (id, lfo.sur (l, id, valeur (p.e, l, id, t.p, fixe (id))));
    }
    // Passage : l'objet passe au centre, sa hauteur plonge comme une voiture qui croise
    if (v[passage] > 0.05f)
        v[pitch] -= 4.0f * v[passage] * 0.01f * (float) std::tanh ((juce::jmin (1.0, t.u) - t.centre) * t.duree / v[pass_w] * 2.0);
}

void Voie::lancer (const Plan& p, int i, const Directs& d, const Instant& t) noexcept
{
    const auto& l = p.e.lanes[(size_t) i];
    lfo.lancer (l.graine);
    lire (p, i, d, t);
    Rng r;
    r.seed ((uint32_t) (1234 + l.graine * 977));
    onde.reset (r);
    bruit.reset ((uint32_t) l.graine);
    lecteur.reset();
    grains.reset (r.next());
    bloc.reset();
    decaleur.reset();
    gBloc = juce::Decibels::decibelsToGain (v[au_gain]);
    structure = p.structure[(size_t) i];
    uid = l.uid;
    type = l.type;
    allumes = l.fx;
    int retard = aligne.maximum();
    for (int f : l.ordre)
        if (l.fx[(size_t) f])
        {
            fx.reset (f, l, v, t.bpm, true);
            retard -= fx.latence (f, l);
        }
    aligne.lancer (juce::jmax (0, retard));
    gVol = gG = gD = gBruit = 0;
    gSolo = p.audible[(size_t) i] ? 1.0f : 0.0f;
    air[0] = air[1] = 0;
    fait = 0;
}

/** La structure a change pendant le son : on repart proprement, le raccord efface le saut. */
void Voie::adapter (const Plan& p, int i, const Instant& t) noexcept
{
    const auto& l = p.e.lanes[(size_t) i];
    int retard = aligne.maximum();
    for (int f : l.ordre)
        if (l.fx[(size_t) f])
        {
            if (! allumes[(size_t) f] || uid != l.uid)
                fx.reset (f, l, v, t.bpm, t.fenetre);
            retard -= fx.latence (f, l);
        }
    aligne.changer (juce::jmax (0, retard));
    allumes = l.fx;
    if (type != l.type || uid != l.uid)
    {
        lecteur.reset();
        bloc.reset();
        decaleur.reset();
        fait = 0;
    }
    type = l.type;
    uid = l.uid;
    structure = p.structure[(size_t) i];
}

void Voie::rendre (const Plan& p, int i, const Directs& d, const Instant& t, juce::AudioBuffer<float>& b, Releve* releve) noexcept
{
    const auto& l = p.e.lanes[(size_t) i];
    const int n = t.n;
    lire (p, i, d, t);
    if (structure != p.structure[(size_t) i])
        adapter (p, i, t);
    b.clear (0, n);
    auto *L = b.getWritePointer (0), *R = b.getWritePointer (1);

    float posLue = -1.0f;
    if (t.fenetre)
    {
        const auto* son = p.sons[(size_t) i].get();
        if (l.type == Type::synth)
        {
            onde.rendre (WavetableBank::get()[l.ch[chTable]],
                         { v[wt_lvl] * 0.01f, v[wt_pos] * 0.01f, v[wt_det] * 0.01f, v[wt_bld] * 0.01f, v[wt_spr] * 0.01f, v[wt_str] * 0.01f, v[wt_shift],
                           (float) l.ch[chNote] + v[pitch], l.ch[chUni] }, L, R, n);
            const float cible = std::pow (v[nz_lvl] * 0.01f, 1.5f);
            if (cible > 1.0e-5f || gBruit > 1.0e-5f)
            {
                bruit.control (l.ch[chNoise], v[nz_tone] * 0.01f, 440.0f * std::exp2 (((float) l.ch[chNote] + v[pitch] - 69.0f) / 12.0f), n);
                const float pas = (cible - gBruit) / (float) n;
                for (int k = 0; k < n; ++k)
                {
                    float x = 0, y = 0;
                    bruit.tick (x, y);
                    gBruit += pas;
                    L[k] += x * gBruit;
                    R[k] += y * gBruit;
                }
                gBruit = cible;
            }
        }
        else if (l.type == Type::sample && son != nullptr)
        {
            const Vue lu (*son, l.smp.depart, l.smp.envers);
            const double secondes = lu.N / lu.sr;
            const double t0 = l.smp.fit > 0 ? 0.0 : uDe (t.centre, l.smp.debut);
            const double fin = l.smp.fit == 2 ? t.centre : 1.0, avant = t.u - n / (t.duree * sr);
            const int saut = juce::jlimit (0, n, (int) std::llround ((t0 - avant) * t.duree * sr));
            if (avant < fin && saut < n && ! lecteur.fini())
            {
                double vit = v[sm_scan] * (l.smp.tape ? std::exp2 (v[pitch] / 12.0) : 1.0);
                if (l.smp.fit > 0)
                {
                    // Fit : le chemin restant est reparti sur le temps restant, la courbe de scan garde sa forme
                    const double total = juce::jmax (1.0e-6, p.total[(size_t) i]), nominal = secondes / (total * t.duree);
                    const double resteLu = secondes - lecteur.position() / son->sr, resteChemin = juce::jmax (1.0e-9, (total - fait) * t.duree);
                    fait += vitesseEn (p.e, l, pDe (t.centre, avant + 0.5 * n / (t.duree * sr))) * n / (t.duree * sr);
                    vit *= juce::jlimit (nominal * 0.25, nominal * 4.0, resteLu / resteChemin);
                }
                if (std::abs (vit - 1.0) < 1.0e-5) // l'aller-retour 0..1 du reglage ne doit pas faire deriver la lecture normale
                    vit = 1.0;
                const double reste = (fin - avant) * t.duree * sr - saut;
                lecteur.rendre (lu, vit, v[pitch], l.smp.boucle && l.smp.fit == 0, l.smp.tape, reste, L + saut, R + saut, n - saut);
                const float q = (float) lecteur.part (lu, l.smp.boucle && l.smp.fit == 0);
                posLue = l.smp.envers ? 1.0f - q : q;
            }
        }
        else if (l.type == Type::audio && son != nullptr)
        {
            const Bloc quoi (l.smp, son->secondes());
            const double ici = t.u * t.duree - n / sr; // secondes depuis le debut de la fenetre, au premier echantillon
            bloc.rendre (*son, quoi, l.smp.envers, ici - t.centre * t.duree - l.smp.temps * 60.0 / t.bpm, v[pitch], L, R, n);
            posLue = bloc.place();
            const float g1 = juce::Decibels::decibelsToGain (v[au_gain]);
            rampe (L, n, gBloc, g1);
            rampe (R, n, gBloc, g1);
            gBloc = g1;
            const bool vise = (l.lfo[0].on && l.lfo[0].cible == au_hz) || (l.lfo[1].on && l.lfo[1].cible == au_hz);
            decaleur.traiter (L, R, n, v[au_hz], vise || l.automatise (au_hz) || std::abs (v[au_hz]) > 0.01f);
        }
        else if (l.type == Type::grain && son != nullptr)
            grains.rendre (*son, { v[gr_pos] * 0.01f, v[gr_size], v[gr_dens], v[gr_spray] * 0.01f, v[gr_rev] * 0.01f, v[gr_wide] * 0.01f, v[pitch] }, true, L, R, n,
                           releve != nullptr ? &releve->grains : nullptr, t.temps - n / sr);

        // bords de la fenetre : 5 ms de fondu
        const double bord = 0.0058 * sr, ecoule = t.temps * sr - n;
        if (ecoule < bord || t.reste < bord + n)
            for (int k = 0; k < n; ++k)
            {
                const float w = (float) juce::jlimit (0.0, 1.0, juce::jmin ((ecoule + k + 1) / bord, (t.reste - k - 1) / bord));
                L[k] *= w;
                R[k] *= w;
            }
    }
    if (releve != nullptr)
        releve->lecture.push_back (posLue);

    const float vise = t.fenetre ? gainDe (v[vol]) : 0.0f, g1 = versCible (gVol, vise);
    rampe (L, n, gVol, g1);
    rampe (R, n, gVol, g1);
    gVol = g1;

    juce::AudioBuffer<float> vueB (b.getArrayOfWritePointers(), 2, n);
    for (int f : l.ordre)
        if (l.fx[(size_t) f])
            fx.traiter (f, l, v, t.bpm, t.fenetre, vueB);

    // Passage : plus loin = plus sombre, moins fort, et de cote
    const float a = v[passage] * 0.01f, ec = (float) ((juce::jmin (1.0, t.u) - t.centre) * t.duree / v[pass_w]);
    if (a > 0.0005f)
    {
        const float co = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * juce::jmin (0.45f, 18000.0f / (1.0f + ec * ec * 5.0f * a) / (float) sr));
        for (int k = 0; k < n; ++k)
        {
            air[0] += (L[k] - air[0]) * co;
            air[1] += (R[k] - air[1]) * co;
            L[k] += (air[0] - L[k]) * a;
            R[k] += (air[1] - R[k]) * a;
        }
    }
    const float pa = juce::jlimit (-1.0f, 1.0f, v[pan] * 0.01f + a * std::tanh (ec * 1.6f) * 0.9f), angle = (pa + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
    const float o = gainDe (v[out]) * std::pow (1.0f / (1.0f + ec * ec), a * 0.6f);
    gSolo = versCible (gSolo, p.audible[(size_t) i] ? 1.0f : 0.0f);
    const float cg = o * gSolo * juce::jmin (1.0f, std::cos (angle) * juce::MathConstants<float>::sqrt2);
    const float cd = o * gSolo * juce::jmin (1.0f, std::sin (angle) * juce::MathConstants<float>::sqrt2);
    const bool debut = t.temps * sr < n + 0.5;
    const float ng = debut ? cg : versCible (gG, cg), nd = debut ? cd : versCible (gD, cd);
    rampe (L, n, debut ? cg : gG, ng);
    rampe (R, n, debut ? cd : gD, nd);
    gG = ng;
    gD = nd;

    // alignement sur la lane la plus en retard
    aligne.traiter (b, n);
}

// ---------------------------------------------------------------- master
void Maitre::prepare (double sampleRate)
{
    sr = sampleRate;
    fx.prepare (sr);
    aligne.prepare (sr, fx.latenceMax (Type::master));
    anticipation = juce::jmax (8, (int) (0.002 * sr));
    for (auto& z : ligne)
        z.assign ((size_t) anticipation, 0.0f);
    besoin.assign ((size_t) anticipation, 1.0f);
    lisse.assign ((size_t) anticipation, 1.0f);
    coefRetour = (float) (1.0 - std::exp (-1.0 / (0.06 * sr)));
}

void Maitre::lire (const Plan& p, const Directs& d, const Instant& t) noexcept
{
    const auto& l = p.e.master;
    auto fixe = [&] (int id) noexcept { return id == m_in ? d.entree : l.v[(size_t) id]; };
    lfo.avancer (p.e, l, t.p, t.n / sr, fixe);
    for (int id : reglagesDe (Type::master))
    {
        if (const int f = fxDe (id); f >= 0 && ! l.fx[(size_t) f])
            continue;
        v[(size_t) id] = vraie (id, lfo.sur (l, id, valeur (p.e, l, id, t.p, fixe (id))));
    }
}

void Maitre::lancer (const Plan& p, const Directs& d, const Instant& t) noexcept
{
    lfo.lancer (p.e.master.graine);
    lire (p, d, t);
    const auto& l = p.e.master;
    int retard = aligne.maximum();
    for (int f : l.ordre)
        if (l.fx[(size_t) f])
        {
            fx.reset (f, l, v, t.bpm, true);
            retard -= fx.latence (f, l);
        }
    aligne.lancer (juce::jmax (0, retard));
    allumes = l.fx;
    structure = p.structure[Etat::maxLanes];
    ecritLim = 0;
    for (auto& z : ligne)
        std::fill (z.begin(), z.end(), 0.0f);
    std::fill (besoin.begin(), besoin.end(), 1.0f);
    std::fill (lisse.begin(), lisse.end(), 1.0f);
    somme = (double) anticipation;
    env = 1.0f;
    gEntree = gainDe (v[m_in]);
}

void Maitre::rendre (const Plan& p, const Directs& d, const Instant& t, juce::AudioBuffer<float>& b) noexcept
{
    const auto& l = p.e.master;
    const int n = t.n;
    lire (p, d, t);
    if (structure != p.structure[Etat::maxLanes])
    {
        int retard = aligne.maximum();
        for (int f : l.ordre)
            if (l.fx[(size_t) f])
            {
                if (! allumes[(size_t) f])
                    fx.reset (f, l, v, t.bpm, t.fenetre);
                retard -= fx.latence (f, l);
            }
        aligne.changer (juce::jmax (0, retard));
        allumes = l.fx;
        structure = p.structure[Etat::maxLanes];
    }
    const float g1 = versCible (gEntree, gainDe (v[m_in]));
    for (int c = 0; c < 2; ++c)
        rampe (b.getWritePointer (c), n, gEntree * 0.7f, g1 * 0.7f);
    gEntree = g1;
    juce::AudioBuffer<float> vueB (b.getArrayOfWritePointers(), 2, n);
    for (int f : l.ordre)
        if (l.fx[(size_t) f])
            fx.traiter (f, l, v, t.bpm, t.fenetre, vueB);
    aligne.traiter (b, n);
    limiter (b.getWritePointer (0), b.getWritePointer (1), n);
}

/** Gain = moyenne glissante, sur l'anticipation, du plus petit gain demande : il arrive en bas pile quand la crete sort. */
void Maitre::limiter (float* l, float* r, int n) noexcept
{
    constexpr float plafond = 0.966f;
    for (int i = 0; i < n; ++i)
    {
        const auto z = (size_t) ecritLim;
        const float crete = juce::jmax (std::abs (l[i]), std::abs (r[i])), g = crete > plafond ? plafond / crete : 1.0f;
        besoin[z] = g;
        // retour progressif, descente immediate vers le plus petit gain des 2 dernieres ms
        float mini = 1.0f;
        if (g < 1.0f || env < 0.99999f)
            for (float x : besoin)
                mini = juce::jmin (mini, x);
        env = mini < env ? mini : env + (mini - env) * coefRetour;
        somme += (double) env - (double) lisse[z];
        lisse[z] = env;
        const float gain = juce::jmin (1.0f, (float) (somme / anticipation));
        const float a = ligne[0][z], c = ligne[1][z];
        ligne[0][z] = l[i];
        ligne[1][z] = r[i];
        l[i] = juce::jlimit (-plafond, plafond, a * gain);
        r[i] = juce::jlimit (-plafond, plafond, c * gain);
        if (++ecritLim >= anticipation)
        {
            ecritLim = 0;
            somme = 0; // recompte a chaque tour : les erreurs d'arrondi ne s'accumulent pas
            for (float x : lisse)
                somme += (double) x;
        }
    }
}

// ---------------------------------------------------------------- moteur
void Moteur::prepare (double sampleRate, PlanPtr p)
{
    const juce::ScopedLock sl (preparation);
    sr = sampleRate;
    K = morceauPour (sr);
    for (auto& v : voies)
        v.prepare (sr);
    maitre.prepare (sr);
    horloge.prepare (sr);
    file.setSize (2, K);
    tampon.setSize (2, K);
    fondu.setSize (2, 2 * K + 512);
    file.clear();
    fondu.clear();
    for (size_t i = 0; i < p->e.lanes.size(); ++i)
        voies[(size_t) p->place[i]].assurer (p->e.lanes[i]);
    maitre.assurer (p->e.master);
    {
        const juce::SpinLock::ScopedLockType e (echange);
        attente = nullptr;
        neuf = false;
    }
    actuel = std::move (p);
    joue = demande = stop = false;
    lus = K;
    resteFondu = 0;
    vue = -1.0;
}

void Moteur::publier (PlanPtr p)
{
    const juce::ScopedLock sl (preparation);
    for (size_t i = 0; i < p->e.lanes.size(); ++i)
        voies[(size_t) p->place[i]].assurer (p->e.lanes[i]);
    maitre.assurer (p->e.master);
    PlanPtr vieux; // libere ici, hors du verrou
    {
        const juce::SpinLock::ScopedLockType e (echange);
        vieux = std::move (attente);
        attente = std::move (p);
        neuf = true;
    }
}

void Moteur::demarrer (const Directs& direct, double bpm) noexcept
{
    const auto d = actuel->accorder (direct);
    for (auto& v : voies)
        v.taire();
    horloge.lancer();
    const auto t = horloge.zero (d, bpm, K);
    for (size_t i = 0; i < actuel->e.lanes.size(); ++i)
        voies[(size_t) actuel->place[i]].lancer (*actuel, (int) i, d, t);
    maitre.lancer (*actuel, d, t);
    joue = true;
    lus = K;
    calme = 0;
    apres = 0;
}

void Moteur::morceau (const Directs& direct, double bpm, juce::AudioBuffer<float>& b) noexcept
{
    const auto d = actuel->accorder (direct);
    std::array<bool, Etat::maxLanes> sonne {};
    const auto t = horloge.avancer (d, bpm, K);
    b.clear();
    for (size_t i = 0; i < actuel->e.lanes.size(); ++i)
    {
        if (voies[(size_t) actuel->place[i]].dort (*actuel, (int) i)) // une lane muette ne coute rien
            continue;
        sonne[(size_t) actuel->place[i]] = true;
        voies[(size_t) actuel->place[i]].rendre (*actuel, (int) i, d, t, tampon);
        for (int c = 0; c < 2; ++c)
            b.addFrom (c, 0, tampon, c, 0, K);
    }
    for (size_t k = 0; k < voies.size(); ++k) // lane supprimee ou coupee a l'instant : elle retombe sans claquer
        if (! sonne[k] && voies[k].chuter (tampon, K))
            for (int c = 0; c < 2; ++c)
                b.addFrom (c, 0, tampon, c, 0, K);
    maitre.rendre (*actuel, d, t, b);
    vue.store (t.fenetre ? juce::jmin (1.0, t.u) : -1.0, std::memory_order_relaxed);
    if (! t.fenetre)
    {
        apres += K / sr;
        calme = b.getMagnitude (0, K) < 1.0e-5f ? calme + K : 0;
        constexpr double maxi = 40.0; // une queue de reverb de 20 s a le temps de mourir
        if (apres > maxi - 2.0)
            b.applyGain ((float) juce::jmax (0.0, (maxi - apres) / 2.0));
        if (calme > (int) (1.6 * sr) || apres >= maxi)
            joue = false;
    }
}

/** Quelques ms de la transition en cours, en fondu, pour qu'une relance ou un arret ne claque pas. */
void Moteur::preparerFondu (const Directs& d, double bpm) noexcept
{
    const int total = juce::jmin (fondu.getNumSamples(), juce::jmax (K, (int) (0.005 * sr)));
    int fait = 0;
    while (fait < total)
    {
        if (lus >= K)
        {
            morceau (d, bpm, file);
            lus = 0;
        }
        const int m = juce::jmin (total - fait, K - lus);
        for (int c = 0; c < 2; ++c)
            fondu.copyFrom (c, fait, file, c, lus, m);
        fait += m;
        lus += m;
    }
    fondu.applyGainRamp (0, total, 1.0f, 0.0f);
    resteFondu = total;
}

void Moteur::rendre (const Directs& d, double bpm, float* l, float* r, int n) noexcept
{
    {
        const juce::SpinLock::ScopedTryLockType e (echange);
        if (e.isLocked() && neuf)
        {
            std::swap (actuel, attente); // l'ancien repart vers le fil message, qui le liberera
            neuf = false;
        }
    }
    if (actuel == nullptr)
        return;
    if (demande || stop)
    {
        if (joue)
            preparerFondu (d, bpm);
        joue = false;
        if (stop)
            vue.store (-1.0, std::memory_order_relaxed);
        if (demande)
            demarrer (d, bpm);
        demande = stop = false;
    }
    int i = 0;
    while (i < n && joue)
    {
        if (lus >= K)
        {
            morceau (d, bpm, file);
            lus = 0;
        }
        const int m = juce::jmin (n - i, K - lus);
        juce::FloatVectorOperations::add (l + i, file.getReadPointer (0) + lus, m);
        juce::FloatVectorOperations::add (r + i, file.getReadPointer (1) + lus, m);
        i += m;
        lus += m;
    }
    if (resteFondu > 0)
    {
        const int total = juce::jmin (fondu.getNumSamples(), juce::jmax (K, (int) (0.005 * sr))), m = juce::jmin (n, resteFondu), o = total - resteFondu;
        juce::FloatVectorOperations::add (l, fondu.getReadPointer (0) + o, m);
        juce::FloatVectorOperations::add (r, fondu.getReadPointer (1) + o, m);
        resteFondu -= m;
    }
}
} // namespace transi
