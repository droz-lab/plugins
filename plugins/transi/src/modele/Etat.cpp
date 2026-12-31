#include "Etat.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace transi
{
static float forme (float x, float t) noexcept
{
    return std::abs (t) < 1.0e-3f ? x : (std::exp (t * 6.0f * x) - 1.0f) / (std::exp (t * 6.0f) - 1.0f);
}

float lire (const Courbe& c, float p) noexcept
{
    if (c.empty())
        return 0.0f;
    const auto suivant = std::upper_bound (c.begin(), c.end(), p, [] (float x, const Point& q) { return x < q.p; });
    if (suivant == c.begin())
        return c.front().y;
    const auto& a = *(suivant - 1);
    if (suivant == c.end())
        return a.y;
    return a.y + (suivant->y - a.y) * forme ((p - a.p) / (suivant->p - a.p), a.t);
}

Lane* Etat::lane (int uid) noexcept
{
    if (uid == uidMaster)
        return &master;
    for (auto& l : lanes)
        if (l.uid == uid)
            return &l;
    return nullptr;
}

int Etat::uidLibre() const noexcept
{
    int u = 1;
    for (auto& l : lanes)
        u = juce::jmax (u, l.uid + 1);
    return u;
}

float pDe (float centre, double u) noexcept
{
    const double c = centre;
    if (u < c)
        return (float) (u / c - 1.0);
    return 1.0 - c < 1.0e-6 ? 0.0f : (float) juce::jmin (1.0, (u - c) / (1.0 - c));
}

double uDe (float centre, float p) noexcept
{
    const double c = centre;
    return p < 0.0f ? (p + 1.0) * c : c + p * (1.0 - c);
}

Lane nouvelleLane (Type t, int uid)
{
    Lane l;
    l.uid = uid;
    l.type = t;
    l.graine = juce::jmax (1, uid);
    for (int i = 0; i < nbIds; ++i)
        l.v[(size_t) i] = defautDe (i);
    l.ordre = fxPossibles (t);
    l.ch = { 0, 1, 2, 0, 0, 1, 0, 0, 0, 0, 0, 5, 45, 0, 0 };
    l.lfo[0].cible = t == Type::master ? m_in : vol;
    l.lfo[1].cible = t == Type::master ? m_in : pan;
    l.act = t == Type::master ? m_in : vol;
    return l;
}

juce::String nomLane (const Etat& e, const Lane& l)
{
    if (l.nom.isNotEmpty())
        return l.nom;
    if (l.type == Type::master)
        return "Master";
    for (size_t i = 0; i < e.lanes.size(); ++i)
        if (e.lanes[i].uid == l.uid)
            return "Lane " + juce::String ((int) i + 1);
    return "Lane";
}

bool sert (const Lane& l, int id) noexcept
{
    if (const int f = fxDe (id); f >= 0)
        return l.fx[(size_t) f] && ! sansEffet (l, id);
    auto vit = [&l] (int j) { return l.automatise (j) || l.v[(size_t) j] > 0.0f; };
    switch (id)
    {
        case l1_spd: case l1_amt: return l.lfo[0].on;
        case l2_spd: case l2_amt: return l.lfo[1].on;
        case wt_lvl: case wt_pos: case wt_det: case wt_bld: case wt_spr: case wt_str: case wt_shift: return vit (wt_lvl);
        case nz_lvl: case nz_tone: return vit (nz_lvl);
        case pitch: return ! sansEffet (l, id);
        case passage: case pass_w: return vit (passage);
        case au_hz: return l.automatise (au_hz) || std::abs (l.v[au_hz] - defautDe (au_hz)) > 1.0e-4f; // a zero, eteint
        default: return true;
    }
}

// ----------------------------------------------------------------
static void montrerUtile (Lane& l)
{
    if (l.automatise (l.act))
        return;
    for (int i : reglagesDe (l.type))
        if (l.automatise (i))
        {
            l.act = i;
            return;
        }
    l.act = l.type == Type::master ? m_in : vol;
}

void retirerAutomation (Lane& l, int id)
{
    l.courbes[(size_t) id].clear();
    l.liens[(size_t) id] = {};
    l.tirees[(size_t) id].clear();
    if (l.act == id)
        montrerUtile (l);
}

void retirerAutomations (Lane& l)
{
    for (int i = 0; i < nbIds; ++i)
    {
        l.courbes[(size_t) i].clear();
        l.liens[(size_t) i] = {};
        l.tirees[(size_t) i].clear();
    }
    montrerUtile (l);
}

void retirerMaitresse (Etat& e, int m)
{
    if (m < 0 || m >= (int) e.maitresses.size())
        return;
    const auto pts = e.maitresses[(size_t) m].pts;
    e.chaque ([&] (Lane& l)
    {
        for (int i = 0; i < nbIds; ++i)
        {
            auto& k = l.liens[(size_t) i];
            if (k.m == m)
            {
                auto c = pts;
                for (auto& q : c)
                    q.y = k.a + (k.b - k.a) * q.y;
                l.courbes[(size_t) i] = c;
                k = {};
            }
            else if (k.m > m)
                --k.m;
        }
    });
    e.maitresses.erase (e.maitresses.begin() + m);
}

// ---------------------------------------------------------------- lane audio
bool operator== (const RefSample& a, const RefSample& b) noexcept
{
    auto x = [] (double u, double v) { return juce::exactlyEqual (u, v); };
    return a.id == b.id && a.num == b.num && a.boucle == b.boucle && a.envers == b.envers && x (a.depart, b.depart) && x (a.fin, b.fin) && x (a.temps, b.temps) && x (a.tours, b.tours)
           && x (a.phase, b.phase) && a.fondus == b.fondus && a.pentes == b.pentes && a.warp == b.warp && x (a.vitesse, b.vitesse) && x (a.tempo, b.tempo) && x (a.gain, b.gain) && x (a.pitch, b.pitch)
           && x (a.hz, b.hz) && a.bande == b.bande && a.tonal == b.tonal;
}

void RefSample::auTempo (double bpm) noexcept
{
    if (! warp || ! (bpm > 0))
        return;
    vitesse = vitesseA (bpm);
    fondus = { fonduA (0, bpm), fonduA (1, bpm) };
    tempo = bpm;
}

Bloc::Bloc (const RefSample& s, double secondes, double bpm) noexcept
    : vitesse (juce::jlimit (1.0e-3, 1.0e3, s.vitesseA (bpm))), depart (s.depart * secondes), tour (juce::jmax (1.0e-4, (s.fin - s.depart) * secondes)),
      longueur ((s.boucle ? s.tours * tour : tour) / vitesse), phase (s.boucle ? s.phase * tour : 0.0),
      entree (juce::jmin (s.fonduA (0, bpm), longueur)), sortie (juce::jmin (s.fonduA (1, bpm), longueur - entree)), pentes (s.pentes), boucle (s.boucle), warp (s.warp)
{
}

double Bloc::chemin (double e) const noexcept
{
    double c = phase + e * vitesse;
    if (boucle && c >= tour)
        c -= std::floor (c / tour) * tour;
    return c;
}

float courbeFondu (double x, float pente) noexcept { return forme ((float) juce::jlimit (0.0, 1.0, x), pente); }

float Bloc::gain (double e) const noexcept
{
    constexpr double net = 0.002; // meme sans fondu, un bord ne claque pas ; le vrai debut du fichier garde son attaque
    const double a = e / juce::jmax (depart <= 0.0 && phase <= 0.0 ? 0.0003 : net, entree), b = (longueur - e) / juce::jmax (net, sortie);
    if (a >= 1.0 && b >= 1.0)
        return 1.0f;
    return juce::jmin (courbeFondu (a, entree > net ? pentes[0] : 0.0f), courbeFondu (b, sortie > net ? pentes[1] : 0.0f));
}

RefSample tirerBloc (const RefSample& s, double secondes, double bpm, bool gauche, double dt)
{
    auto r = s;
    const Bloc b (s, secondes, bpm);
    if (! (secondes > 0) || ! (bpm > 0))
        return r;
    const double mini = juce::jmin (blocMin, b.longueur), v = b.vitesse;
    if (gauche)
    {
        dt = juce::jmin (dt, b.longueur - mini);
        if (s.boucle)
        {
            dt = juce::jmax (dt, -600.0);
            r.tours = (b.longueur - dt) * v / b.tour;
            r.phase = s.phase + dt * v / b.tour;
            r.phase -= std::floor (r.phase);
        }
        else
        {
            dt = juce::jmax (dt, -b.depart / v);
            r.depart = (b.depart + dt * v) / secondes;
        }
        r.temps = s.temps + dt * bpm / 60.0;
    }
    else if (s.boucle)
        r.tours = juce::jlimit (mini, 600.0, b.longueur + dt) * v / b.tour;
    else
        r.fin = juce::jlimit (s.depart + mini * v / secondes, 1.0, s.fin + dt * v / secondes);
    return r;
}

RefSample etirerBloc (const RefSample& s, double secondes, double bpm, bool gauche, double dt)
{
    auto r = s;
    const Bloc b (s, secondes, bpm);
    if (! (secondes > 0) || ! (bpm > 0))
        return r;
    r.auTempo (bpm);
    const double voulue = b.longueur + (gauche ? -dt : dt), matiere = b.longueur * b.vitesse;
    r.vitesse = juce::jlimit (vitesseMin, vitesseMax, matiere / juce::jmax (blocMin, voulue) / s.etire());
    const double longueur = matiere / (r.vitesse * s.etire()), echelle = longueur / b.longueur;
    for (auto& f : r.fondus)
        f *= echelle;
    if (gauche)
        r.temps = s.temps + (b.longueur - longueur) * bpm / 60.0;
    return r;
}

RefSample defilerBloc (const RefSample& s, double secondes, double bpm, double dt)
{
    auto r = s;
    if (! (secondes > 0))
        return r;
    const double part = -dt * Bloc (s, secondes, bpm).vitesse / secondes; // tirer vers la droite montre ce qui precede
    if (s.boucle)
    {
        r.phase = s.phase + part / juce::jmax (1.0e-6, s.fin - s.depart);
        r.phase -= std::floor (r.phase);
        return r;
    }
    const double d = juce::jlimit (-s.depart, 1.0 - s.fin, part);
    r.depart = s.depart + d;
    r.fin = s.fin + d;
    return r;
}

bool couperBloc (const RefSample& s, double secondes, double bpm, double e, RefSample& a, RefSample& b)
{
    const double l = Bloc (s, secondes, bpm).longueur;
    if (e < blocMin || e > l - blocMin)
        return false;
    a = tirerBloc (s, secondes, bpm, false, e - l);
    b = tirerBloc (s, secondes, bpm, true, e);
    a.fondus[1] = b.fondus[0] = 0;
    a.pentes[1] = b.pentes[0] = 0;
    return true;
}

void retournerBloc (RefSample& s)
{
    s.envers = ! s.envers;
    s.depart = 1.0 - std::exchange (s.fin, 1.0 - s.depart);
    if (s.boucle) // le meme instant du bloc se lit dans l'autre sens
    {
        s.phase = 1.0 - (s.phase + s.tours);
        s.phase -= std::floor (s.phase);
    }
    std::swap (s.fondus[0], s.fondus[1]);
    std::swap (s.pentes[0], s.pentes[1]);
}

void bouclerBloc (RefSample& s, bool oui)
{
    if (s.boucle == oui)
        return;
    s.boucle = oui;
    s.tours = oui ? 2.0 : 1.0;
    s.phase = 0;
}

void warperBloc (RefSample& s, bool oui, double bpm)
{
    if (s.warp == oui)
        return;
    s.auTempo (bpm);
    const double v = s.vitesseA (bpm);
    s.tempo = bpm;
    s.warp = oui;
    s.bande = true;
    s.vitesse = juce::jlimit (vitesseMin, vitesseMax, v / s.etire());
}

double longueurEnTemps (const RefSample& s, double secondes, double bpm) noexcept { return Bloc (s, secondes, bpm).longueur * bpm / 60.0; }

RefSample* blocDe (Lane& l, int num) noexcept
{
    for (auto& b : l.blocs)
        if (b.num == num)
            return &b;
    return nullptr;
}
const RefSample* blocDe (const Lane& l, int num) noexcept { return blocDe (const_cast<Lane&> (l), num); }

int numLibre (const Lane& l) noexcept
{
    int n = 1;
    for (const auto& b : l.blocs)
        n = juce::jmax (n, b.num + 1);
    return n;
}

void rangerBlocs (Lane& l)
{
    std::stable_sort (l.blocs.begin(), l.blocs.end(), [] (const RefSample& a, const RefSample& b) { return a.temps < b.temps; });
}

int ajouterBloc (Lane& l, RefSample s, const Durees& durees, double bpm)
{
    if ((int) l.blocs.size() >= maxBlocs)
        return 0;
    const int num = s.num = numLibre (l);
    l.blocs.push_back (std::move (s));
    recouvrir (l, num, durees, bpm);
    return num;
}

void recouvrir (Lane& l, int num, const Durees& durees, double bpm, const std::function<bool (int)>& laisser)
{
    const auto* q = blocDe (l, num);
    if (q == nullptr)
        return;
    const double s = 60.0 / bpm, a = q->temps * s, z = a + Bloc (*q, durees (q->id), bpm).longueur;
    std::vector<RefSample> garde;
    int neuf = numLibre (l), total = (int) l.blocs.size(); // un bloc coupe en deux en ajoute un
    for (const auto& o : l.blocs)
    {
        const double sec = durees (o.id);
        if (o.num == num || sec <= 0 || (laisser && laisser (o.num)))
        {
            garde.push_back (o);
            continue;
        }
        const double oa = o.temps * s, oz = oa + Bloc (o, sec, bpm).longueur;
        if (oz <= a + 1.0e-4 || oa >= z - 1.0e-4)
        {
            garde.push_back (o);
            continue;
        }
        RefSample g, d;
        if (a - oa >= blocMin)
        {
            g = tirerBloc (o, sec, bpm, false, a - oz);
            g.fondus[1] = 0;
            g.pentes[1] = 0;
            garde.push_back (g);
        }
        if (const bool deux = a - oa >= blocMin; oz - z >= blocMin && (! deux || total < maxBlocs))
        {
            d = tirerBloc (o, sec, bpm, true, z - oa);
            d.fondus[0] = 0;
            d.pentes[0] = 0;
            if (deux)
            {
                d.num = neuf++;
                ++total;
            }
            garde.push_back (d);
        }
    }
    l.blocs = std::move (garde);
    rangerBlocs (l);
}

void poserBloc (Lane& l, const RefSample& neuf, Bouge quoi, const Durees& durees, double bpm)
{
    auto* q = blocDe (l, neuf.num);
    if (q == nullptr)
        return;
    const double s = 60.0 / bpm;
    auto fin = [&] (const RefSample& b) { return b.temps * s + Bloc (b, durees (b.id), bpm).longueur; };
    const double a = q->temps * s, z = fin (*q);
    std::vector<int> avant, apres; // deja a cheval, a gauche et a droite
    for (const auto& o : l.blocs)
        if (o.num != neuf.num && durees (o.id) > 0 && o.temps * s < z - 1.0e-4 && fin (o) > a + 1.0e-4)
            (o.temps < q->temps ? avant : apres).push_back (o.num);
    *q = neuf;
    if (quoi == Bouge::rien)
    {
        // un reglage qui allonge (boucle, fichier entier, autre son) s'arrete au voisin : seul un geste a la souris recouvre
        if (const double sec = durees (neuf.id); sec > 0 && fin (neuf) > z + 1.0e-6)
        {
            double mur = apres.empty() ? 1.0e9 : z;
            for (const auto& o : l.blocs)
                if (o.num != neuf.num && o.temps * s >= z - 1.0e-4)
                    mur = juce::jmin (mur, o.temps * s);
            if (fin (neuf) > mur)
                *q = tirerBloc (neuf, sec, bpm, false, mur - fin (neuf));
        }
        return rangerBlocs (l);
    }
    const auto& garde = quoi == Bouge::gauche ? apres : avant;
    recouvrir (l, neuf.num, durees, bpm, [&] (int n) { return quoi != Bouge::tout && std::find (garde.begin(), garde.end(), n) != garde.end(); });
}

bool croiser (Lane& l, int num, bool gauche, double dt, const Durees& durees, double bpm)
{
    auto* q = blocDe (l, num);
    if (q == nullptr)
        return false;
    const double s = 60.0 / bpm;
    auto debut = [&] (const RefSample& b) { return b.temps * s; };
    auto fin = [&] (const RefSample& b) { return debut (b) + Bloc (b, durees (b.id), bpm).longueur; };
    RefSample* voisin = nullptr;
    for (auto& o : l.blocs)
    {
        if (o.num == num || durees (o.id) <= 0)
            continue;
        // colle, ou deja en fondu enchaine de ce cote
        const double ecart = gauche ? fin (o) - debut (*q) : fin (*q) - debut (o);
        const bool avant = gauche ? debut (o) < debut (*q) : debut (o) > debut (*q);
        if (avant && ecart > -0.002 && (voisin == nullptr || std::abs (ecart) < 0.002))
            voisin = &o;
    }
    if (voisin == nullptr)
        return false;
    const double place = gauche ? fin (*voisin) - debut (*q) : fin (*q) - debut (*voisin); // recouvrement present
    const double maxi = juce::jmin (Bloc (*voisin, durees (voisin->id), bpm).longueur, Bloc (*q, durees (q->id), bpm).longueur + juce::jmax (0.0, dt)) - blocMin;
    const double voulu = juce::jlimit (0.0, juce::jmax (0.0, maxi), place + dt);
    *q = tirerBloc (*q, durees (q->id), bpm, gauche, gauche ? place - voulu : voulu - place);
    const double eu = juce::jmax (0.0, gauche ? fin (*voisin) - debut (*q) : fin (*q) - debut (*voisin));
    auto poser = [&] (RefSample& b, int k)
    {
        const double total = Bloc (b, durees (b.id), bpm).longueur, autre = b.fonduA (1 - k, bpm);
        const double f = juce::jmin (eu, total);
        const double echelle = b.warp ? bpm / b.tempo : 1.0; // rendu au tempo de reference
        b.fondus[(size_t) k] = f * echelle;
        b.fondus[(size_t) (1 - k)] = juce::jmin (autre, total - f) * echelle;
    };
    poser (*q, gauche ? 0 : 1);
    poser (*voisin, gauche ? 1 : 0);
    rangerBlocs (l);
    return true;
}

void convertirSamples (Etat& e, const Durees& durees)
{
    for (auto& l : e.lanes)
    {
        if (l.type != Type::sample)
            continue;
        constexpr double bpm = 120; // le projet ne dit pas son tempo : seul un bloc non cale sur la fenetre en depend
        auto s = l.smp;
        const auto a = l.ancien;
        const double sec = juce::jmax (0.02, durees (s.id)), total = e.mesures * temps4;
        double v = 0;
        for (int k = 0; k < 256; ++k)
            v += vraie (sm_scan, valeur (e, l, sm_scan, pDe (e.centre, (k + 0.5) / 256), l.v[sm_scan])) / 256;
        if (std::abs (v - 1.0) < 0.005)
            v = 1.0;
        s.num = 1;
        s.fin = 1;
        s.tours = 1;
        s.phase = 0;
        s.tempo = bpm;
        const double lue = sec * (s.fin - s.depart);
        if (a.fit > 0)
        {
            const double longueur = juce::jmax (0.05, (a.fit == 2 ? (double) e.centre : 1.0) * total) * 60.0 / bpm;
            s.boucle = false;
            s.temps = -e.centre * total;
            s.warp = true;
            s.vitesse = juce::jlimit (vitesseMin, vitesseMax, lue / longueur);
            if (a.tape)
                s.pitch = (float) juce::jlimit (-48.0, 48.0, 12.0 * std::log2 (s.vitesse));
        }
        else
        {
            s.temps = (uDe (e.centre, a.debut) - e.centre) * total;
            s.warp = ! a.tape && ! juce::exactlyEqual (v, 1.0);
            s.vitesse = juce::jlimit (vitesseMin, vitesseMax, v);
            if (a.tape && ! l.automatise (pitch))
            {
                s.vitesse = juce::jlimit (vitesseMin, vitesseMax, v * std::exp2 (vraie (pitch, l.v[pitch]) / 12.0));
                l.v[pitch] = defautDe (pitch);
            }
            if (s.boucle) // elle tournait jusqu'au bout de la fenetre
                s.tours = juce::jmax (1.0, ((1.0 - e.centre) * total - s.temps) * 60.0 / bpm * s.vitesse / lue);
        }
        changerType (l, Type::audio);
        l.blocs = { s };
        l.ancien = {};
    }
}

/** Enleve les courbes et les LFO des reglages que cette lane n'a pas. */
static void purger (Lane& l)
{
    const auto& garde = reglagesDe (l.type);
    for (int i = 0; i < nbIds; ++i)
        if (std::find (garde.begin(), garde.end(), i) == garde.end())
        {
            l.courbes[(size_t) i].clear();
            l.liens[(size_t) i] = {};
            l.tirees[(size_t) i].clear();
        }
    for (auto& f : l.lfo)
        if (std::find (garde.begin(), garde.end(), f.cible) == garde.end())
        {
            f.cible = vol;
            f.on = false; // plutot que de le laisser bouger autre chose
        }
    if (std::find (garde.begin(), garde.end(), l.act) == garde.end())
        l.act = vol;
    montrerUtile (l);
}

const std::vector<int>& reglagesSon (const Lane& l)
{
    static const std::vector<int> mixte = [] { auto v = reglagesDe (Type::synth); v.insert (v.end(), { nz_lvl, nz_tone }); return v; }();
    return l.mixte ? mixte : reglagesDe (l.type);
}

void separer (Etat& e)
{
    std::vector<Lane> bruits;
    for (auto& l : e.lanes)
    {
        if (! std::exchange (l.mixte, false) || l.type != Type::synth)
            continue;
        auto sonne = [&l] (int id) { return l.automatise (id) || l.v[(size_t) id] > 0.0f; };
        if (! sonne (nz_lvl))
            purger (l);
        else if (! sonne (wt_lvl))
            changerType (l, Type::noise);
        else if ((int) (e.lanes.size() + bruits.size()) >= Etat::maxLanes)
            l.mixte = true;
        else
        {
            bruits.push_back (l);
            purger (l);
        }
    }
    for (auto& b : bruits)
    {
        b.uid = e.uidLibre();
        b.type = Type::noise;
        b.blocs.clear();
        purger (b);
        if (b.nom.isNotEmpty())
            b.nom = b.nom.substring (0, 18) + " noise";
        e.lanes.push_back (b);
    }
}

void transposer (Lane& l, float dt)
{
    if (l.type == Type::master || std::abs (dt) < 1.0e-6f)
        return;
    if (l.type == Type::synth)
    {
        const int entier = juce::jlimit (12, 96, l.ch[chNote] + juce::roundToInt (dt)) - l.ch[chNote];
        l.ch[chNote] += entier;
        dt -= (float) entier;
        if (std::abs (dt) < 1.0e-6f)
            return;
    }
    const float d = dt / (reglage (pitch).b - reglage (pitch).a);
    auto monte = [d] (float& y) { y = juce::jlimit (0.0f, 1.0f, y + d); };
    const auto z = (size_t) pitch;
    monte (l.v[z]);
    for (auto* c : { &l.courbes[z], &l.tirees[z] })
        for (auto& q : *c)
            monte (q.y);
    if (l.liens[z].actif())
    {
        monte (l.liens[z].a);
        monte (l.liens[z].b);
    }
}

void figerHauteur (Etat& e)
{
    if (const float dt = std::exchange (e.hauteur, 0.0f); std::abs (dt) > 0.0f)
        for (auto& l : e.lanes)
            transposer (l, dt);
}

void convertirTon (Etat& e, const std::function<int (const juce::String&)>& cleDe)
{
    const int voulu = std::exchange (e.ton, -1);
    int cle = std::exchange (e.cle, -1);
    if (voulu < 0)
        return;
    for (const auto& l : e.lanes)
    {
        if (cle >= 0)
            break;
        if (l.type == Type::audio)
        {
            for (const auto& s : l.blocs)
                if (const int k = cleDe (s.id); cle < 0 && k >= 0 && s.tonal != 2)
                    cle = (k + juce::roundToInt (s.pitch) + 48) % 12;
        }
        else if (l.type == Type::grain)
            cle = cleDe (l.smp.id);
    }
    for (const auto& l : e.lanes)
        if (cle < 0 && l.type == Type::synth && sert (l, wt_lvl))
            cle = l.ch[chNote] % 12;
    const float dt = cle < 0 ? 0.0f : (float) ((voulu - cle + 18) % 12 - 6);
    for (auto& l : e.lanes)
        if (l.type == Type::audio)
        {
            for (auto& s : l.blocs)
                if (s.tonal == 1 || (s.tonal == 0 && cleDe (s.id) >= 0))
                {
                    s.pitch = juce::jlimit (-48.0f, 48.0f, s.pitch + dt);
                    s.bande = false; // un ancien projet garde sa duree
                }
        }
        else if (l.type == Type::synth || (l.type == Type::grain && cleDe (l.smp.id) >= 0))
            transposer (l, dt);
}

void verrouillerPitchs (Lane& l, bool oui)
{
    for (int i = 0; i < nbIds; ++i)
        if (const auto z = (size_t) i; oui && toucheAuPitch (i) && ! l.verrous[z])
            l.verrous[z] = l.verrousBouton[z] = true;
    if (! oui)
    {
        l.verrous &= ~l.verrousBouton;
        l.verrousBouton.reset();
        l.accord = {};
    }
}
void verrouillerPitchs (Etat& e, bool oui)
{
    e.verrouPitch = oui;
    e.chaque ([oui] (Lane& l) { verrouillerPitchs (l, oui); });
}

void changerType (Lane& l, Type t, int num)
{
    if (l.type == t || t == Type::master || l.type == Type::master)
        return;
    l.type = t;
    l.mixte = false;
    purger (l);
    if (t == Type::audio && l.blocs.empty()) // les samples d'avant reviennent ; sinon le son du granulaire suit, sur la ligne centrale
    {
        l.blocs = { l.smp };
        l.blocs[0].num = 1;
    }
    else if (t == Type::grain && ! l.blocs.empty())
        l.smp = { (blocDe (l, num) != nullptr ? *blocDe (l, num) : l.blocs[0]).id };
    if (t == Type::noise && ! l.automatise (nz_lvl) && l.v[nz_lvl] <= 0)
        l.v[nz_lvl] = defautDe (nz_lvl); // un vieux synthe sans bruit : on doit l'entendre
}

static float propre (float x, float a, float b, float sinon) noexcept { return std::isfinite (x) ? juce::jlimit (a, b, x) : sinon; }

static void assainirCourbe (Courbe& c)
{
    for (auto& q : c)
        q = { propre (q.p, -1, 1, 0), propre (q.y, 0, 1, 0), propre (q.t, -1, 1, 0) };
    std::stable_sort (c.begin(), c.end(), [] (const Point& a, const Point& b) { return a.p < b.p; });
    if (c.size() > 2000)
        c.resize (2000);
}

void assainir (Etat& e)
{
    e.mesures = juce::jlimit (1, Etat::maxMesures, e.mesures);
    e.centre = propre (e.centre, 0, 1, 0.3125f);
    if ((int) e.maitresses.size() > Etat::maxMaitresses)
        e.maitresses.resize ((size_t) Etat::maxMaitresses);
    for (auto& m : e.maitresses)
    {
        assainirCourbe (m.pts);
        if (m.pts.empty())
            m.pts = { { -1, 0, 0 }, { 1, 1, 0 } };
    }
    while ((int) e.lanes.size() > Etat::maxLanes)
        e.lanes.pop_back();
    if (e.lanes.empty())
        e.lanes.push_back (nouvelleLane (Type::noise, 1));
    e.master.type = Type::master;
    e.master.uid = uidMaster;
    std::vector<int> vus;
    for (auto& l : e.lanes)
    {
        if (l.type == Type::master)
            l.type = Type::synth;
        if (l.uid <= 0 || std::find (vus.begin(), vus.end(), l.uid) != vus.end())
            l.uid = e.uidLibre();
        vus.push_back (l.uid);
    }
    e.chaque ([&e] (Lane& l)
    {
        l.graine = juce::jmax (1, l.graine);
        l.verrousBouton &= l.verrous;
        for (int i = 0; i < nbIds; ++i)
        {
            l.v[(size_t) i] = propre (l.v[(size_t) i], 0, 1, defautDe (i));
            assainirCourbe (l.courbes[(size_t) i]);
            auto& k = l.liens[(size_t) i];
            if (k.m >= (int) e.maitresses.size() || k.m < 0)
                k = {};
            k.a = propre (k.a, 0, 1, 0);
            k.b = propre (k.b, 0, 1, 1);
        }
        // l'ordre contient chaque effet possible une fois
        const auto& tous = fxPossibles (l.type);
        std::vector<int> o;
        for (int f : l.ordre)
            if (std::find (tous.begin(), tous.end(), f) != tous.end() && std::find (o.begin(), o.end(), f) == o.end())
                o.push_back (f);
        for (int f : tous)
            if (std::find (o.begin(), o.end(), f) == o.end())
                o.push_back (f);
        l.ordre = o;
        for (int f = 0; f < nbFx; ++f)
            if (std::find (tous.begin(), tous.end(), f) == tous.end())
                l.fx[(size_t) f] = false;
        for (int c = 0; c < nbChoix; ++c)
            l.ch[(size_t) c] = c == chUni ? juce::jlimit (1, 16, l.ch[chUni])
                             : c == chNote ? juce::jlimit (12, 96, l.ch[chNote])
                                           : juce::jlimit (0, nomsChoix (c).size() - 1, l.ch[(size_t) c]);
        l.mixte = l.mixte && l.type == Type::synth;
        const auto& ids = reglagesSon (l);
        auto connu = [&ids] (int i) { return std::find (ids.begin(), ids.end(), i) != ids.end(); };
        for (int i = 0; i < nbIds; ++i)
            if (! automatisable (i)) // l'etait en 0.1.0 pour l'interieur du delai et de la reverb : le potard reprend la main
            {
                l.courbes[(size_t) i].clear();
                l.liens[(size_t) i] = {};
                l.tirees[(size_t) i].clear();
            }
        for (auto& f : l.lfo)
        {
            f.forme = juce::jlimit (0, nomsFormes().size() - 1, f.forme);
            if (! automatisable (f.cible))
                f.on = false; // plutot que de le laisser bouger autre chose
            if (! connu (f.cible) || ! automatisable (f.cible))
                f.cible = l.type == Type::master ? m_in : vol;
        }
        if (! connu (l.act) || ! automatisable (l.act))
            l.act = l.type == Type::master ? m_in : vol;
        l.ancien.debut = propre (l.ancien.debut, -1, 1, -1);
        l.ancien.fit = juce::jlimit (0, 2, l.ancien.fit);
        l.couleur = l.couleur >= 0 && l.couleur < nbCouleurs ? l.couleur : -1;
        auto net = [] (double x, double a, double b, double sinon) { return std::isfinite (x) ? juce::jlimit (a, b, x) : sinon; };
        auto range = [&net] (RefSample& s)
        {
            s.depart = net (s.depart, 0, 0.9999, 0);
            s.fin = net (s.fin, 0, 1, 1);
            if (s.fin < s.depart + 1.0e-5)
                s.fin = 1;
            s.temps = net (s.temps, -4096, 4096, 0);
            s.tours = net (s.tours, 1.0e-3, 1.0e5, 1);
            s.phase = net (s.phase, 0, 1, 0);
            for (auto& f : s.fondus)
                f = net (f, 0, 600, 0);
            for (auto& f : s.pentes)
                f = propre (f, -1, 1, 0);
            s.vitesse = net (s.vitesse, vitesseMin, vitesseMax, 1);
            s.tempo = net (s.tempo, 10, 1000, 120);
            s.gain = propre (s.gain, -36, 24, 0);
            s.pitch = propre (s.pitch, -48, 48, 0);
            s.hz = propre (s.hz, -1000, 1000, 0);
            s.tonal = juce::jlimit (0, 2, s.tonal);
        };
        range (l.smp);
        if ((int) l.blocs.size() > maxBlocs)
            l.blocs.resize ((size_t) maxBlocs);
        std::vector<int> nums;
        for (auto& s : l.blocs)
        {
            range (s);
            if (s.num <= 0 || std::find (nums.begin(), nums.end(), s.num) != nums.end())
                s.num = numLibre (l);
            nums.push_back (s.num);
        }
        rangerBlocs (l);
    });
    e.cle = e.cle >= 0 && e.cle < 12 ? e.cle : -1;
    e.ton = e.ton >= 0 && e.ton < 12 ? e.ton : -1;
    e.hauteur = propre (e.hauteur, -hauteurMaxi, hauteurMaxi, 0);
    e.depart = std::isfinite (e.depart) ? juce::jlimit (0.0, 0.999, e.depart) : 0.0;
}

// ---------------------------------------------------------------- projet
juce::StringArray sonsUtiles (const Etat& e)
{
    juce::StringArray u;
    for (const auto& l : e.lanes)
    {
        if (l.type == Type::grain)
            u.addIfNotAlreadyThere (l.smp.id);
        if (l.type == Type::noise && l.perso.isNotEmpty())
            u.addIfNotAlreadyThere (l.perso);
        for (const auto& b : l.blocs)
            u.addIfNotAlreadyThere (b.id);
    }
    return u;
}

juce::String courbeVersTexte (const Courbe& c)
{
    juce::String s;
    for (const auto& q : c)
        s << juce::String (q.p, 9) << ' ' << juce::String (q.y, 9) << ' ' << juce::String (q.t, 6) << ';';
    return s;
}

Courbe courbeDepuisTexte (const juce::String& s)
{
    Courbe c;
    for (const auto& m : juce::StringArray::fromTokens (s, ";", {}))
    {
        const auto n = juce::StringArray::fromTokens (m, " ", {});
        if (n.size() >= 2)
            c.push_back ({ n[0].getFloatValue(), n[1].getFloatValue(), n[2].getFloatValue() });
    }
    return c;
}

template <size_t N, typename F> static juce::String bitsVersTexte (const std::bitset<N>& b, F&& cle)
{
    juce::StringArray a;
    for (size_t i = 0; i < N; ++i)
        if (b[i])
            a.add (cle ((int) i));
    return a.joinIntoString (" ");
}

static juce::ValueTree blocVersArbre (const RefSample& s)
{
    juce::ValueTree t ("BLOC");
    auto pose = [&t] (const char* n, const juce::var& v) { t.setProperty (n, v, nullptr); };
    pose ("son", s.id);
    pose ("num", s.num);
    pose ("temps", s.temps);
    pose ("depart", s.depart);
    pose ("fin", s.fin);
    pose ("boucle", s.boucle);
    pose ("envers", s.envers);
    pose ("warp", s.warp);
    pose ("vitesse", s.vitesse);
    pose ("tempo", s.tempo);
    pose ("tours", s.tours);
    pose ("phase", s.phase);
    pose ("entree", s.fondus[0]);
    pose ("sortie", s.fondus[1]);
    pose ("penteEntree", s.pentes[0]);
    pose ("penteSortie", s.pentes[1]);
    pose ("gain", s.gain);
    pose ("pitch", s.pitch);
    pose ("hz", s.hz);
    pose ("bande", s.bande);
    pose ("tonal", s.tonal);
    return t;
}

static RefSample blocDepuisArbre (const juce::ValueTree& t)
{
    RefSample s;
    auto x = [&t] (const char* n, double sinon) { return (double) t.getProperty (n, sinon); };
    s.id = t["son"].toString();
    s.num = t["num"];
    s.temps = x ("temps", 0);
    s.depart = x ("depart", 0);
    s.fin = x ("fin", 1);
    s.boucle = t["boucle"];
    s.envers = t["envers"];
    s.warp = t["warp"];
    s.vitesse = x ("vitesse", 1);
    s.tempo = x ("tempo", 120);
    s.tours = x ("tours", 1);
    s.phase = x ("phase", 0);
    s.fondus = { x ("entree", 0), x ("sortie", 0) };
    s.pentes = { (float) x ("penteEntree", 0), (float) x ("penteSortie", 0) };
    s.gain = (float) x ("gain", 0);
    s.pitch = (float) x ("pitch", 0);
    s.hz = (float) x ("hz", 0);
    s.bande = t.getProperty ("bande", std::abs (s.pitch) < 1.0e-6f); // d'avant la 0.5.0 : un sample pitche garde sa duree
    s.tonal = t["tonal"];
    return s;
}

juce::ValueTree laneVersArbre (const Lane& l)
{
    juce::ValueTree t ("LANE");
    auto pose = [&t] (const char* n, const juce::var& v) { t.setProperty (n, v, nullptr); };
    pose ("uid", l.uid);
    pose ("nom", l.nom);
    pose ("type", (int) l.type);
    pose ("graine", l.graine);
    pose ("on", l.on);
    pose ("solo", l.solo);
    pose ("verrou", l.verrou);
    pose ("ouverte", l.ouverte);
    pose ("hauteur", l.hauteur);
    pose ("act", reglage (l.act).cle);
    pose ("verrous", bitsVersTexte (l.verrous, [] (int i) { return juce::String (reglage (i).cle); }));
    if (l.accord.tire.isNotEmpty())
    {
        pose ("tire", l.accord.tire);
        pose ("tireCle", l.accord.cle);
    }
    if (l.verrousBouton.any())
        pose ("verrousBouton", bitsVersTexte (l.verrousBouton, [] (int i) { return juce::String (reglage (i).cle); }));
    pose ("verrousChoix", bitsVersTexte (l.verrousChoix, [] (int i) { return juce::String (cleChoix (i)); }));
    juce::StringArray ordre;
    for (int f : l.ordre)
        ordre.add (juce::String (infoFx (f).cle) + (l.fx[(size_t) f] ? "+" : "-"));
    pose ("fx", ordre.joinIntoString (" "));
    for (int c = 0; c < nbChoix; ++c)
        pose (cleChoix (c), l.ch[(size_t) c]);
    for (int i = 0; i < 2; ++i)
    {
        const auto& f = l.lfo[(size_t) i];
        pose (i == 0 ? "lfo1" : "lfo2", juce::String (f.on ? "1 " : "0 ") + juce::String (f.forme) + " " + reglage (f.cible).cle);
    }
    pose ("lfoPre", juce::String (l.lfo[0].pre ? "1" : "0") + (l.lfo[1].pre ? " 1" : " 0"));
    pose ("passagePre", l.passagePre);
    if (l.couleur >= 0)
        pose ("couleur", l.couleur);
    if (l.type == Type::grain)
        pose ("son", l.smp.id);
    if (l.type == Type::noise && l.perso.isNotEmpty())
        pose ("perso", l.perso);
    for (const auto& s : l.blocs) // meme en synthe ou granulaire : ils reviennent si la lane redevient Audio
        t.appendChild (blocVersArbre (s), nullptr);

    juce::ValueTree v ("VALEURS");
    for (int i : reglagesSon (l))
    {
        // entre 0 et 1, au bit pres. Si la plage d'un reglage change un jour, convertir ici selon version_etat
        v.setProperty (reglage (i).cle, l.v[(size_t) i], nullptr);
        if (l.automatise (i))
        {
            juce::ValueTree c ("AUTO");
            c.setProperty ("r", reglage (i).cle, nullptr);
            if (const auto& k = l.liens[(size_t) i]; k.actif())
            {
                c.setProperty ("m", k.m, nullptr);
                c.setProperty ("a", k.a, nullptr);
                c.setProperty ("b", k.b, nullptr);
                if (k.hasard)
                    c.setProperty ("hasard", true, nullptr);
            }
            else
            {
                c.setProperty ("pts", courbeVersTexte (l.courbes[(size_t) i]), nullptr);
                if (! l.tirees[(size_t) i].empty() && l.tirees[(size_t) i] == l.courbes[(size_t) i])
                    c.setProperty ("tiree", true, nullptr);
            }
            t.appendChild (c, nullptr);
        }
    }
    t.appendChild (v, nullptr);
    return t;
}

static Lane laneDepuisArbre (const juce::ValueTree& t, bool master)
{
    const int k = t.getProperty ("type", 0);
    const auto type = master ? Type::master : k == (int) Type::audio || k == (int) Type::noise ? (Type) k : (Type) juce::jlimit (0, 2, k);
    auto l = nouvelleLane (type, (int) t.getProperty ("uid", 0));
    l.nom = t["nom"].toString().substring (0, 40);
    l.graine = t.getProperty ("graine", 1);
    l.on = t.getProperty ("on", true);
    l.solo = t["solo"];
    l.verrou = t["verrou"];
    l.ouverte = t["ouverte"];
    l.hauteur = juce::jlimit (hauteurMin, hauteurMax, (int) t.getProperty ("hauteur", hauteurNormale));
    if (const int a = idDepuisCle (t["act"].toString()); a != aucunId)
        l.act = a;
    l.accord = { t["tire"].toString(), juce::jlimit (-2, 11, (int) t.getProperty ("tireCle", -1)) };
    for (auto [cle, bits] : { std::pair { "verrous", &l.verrous }, { "verrousBouton", &l.verrousBouton } })
        for (const auto& s : juce::StringArray::fromTokens (t[cle].toString(), " ", {}))
            if (const int i = idDepuisCle (s); i != aucunId)
                bits->set ((size_t) i);
    const auto vc = juce::StringArray::fromTokens (t["verrousChoix"].toString(), " ", {});
    for (int c = 0; c < nbVerrousChoix; ++c)
        l.verrousChoix.set ((size_t) c, vc.contains (cleChoix (c)));
    if (t.hasProperty ("fx"))
    {
        l.ordre.clear();
        for (const auto& s : juce::StringArray::fromTokens (t["fx"].toString(), " ", {}))
            for (int f = 0; f < nbFx; ++f)
                if (s.dropLastCharacters (1) == infoFx (f).cle)
                {
                    l.ordre.push_back (f);
                    l.fx[(size_t) f] = s.endsWithChar ('+');
                }
    }
    for (int c = 0; c < nbChoix; ++c)
        l.ch[(size_t) c] = t.getProperty (cleChoix (c), l.ch[(size_t) c]);
    for (int i = 0; i < 2; ++i)
    {
        const auto n = juce::StringArray::fromTokens (t[i == 0 ? "lfo1" : "lfo2"].toString(), " ", {});
        if (n.size() == 3)
        {
            auto& f = l.lfo[(size_t) i];
            f.on = n[0] == "1";
            f.forme = n[1].getIntValue();
            if (const int c = idDepuisCle (n[2]); c != aucunId)
                f.cible = c;
        }
    }
    // Avant la 0.3.0, rien ne disait pre ou post : un LFO sur le volume ou l'entree passait avant les effets, le reste apres
    const auto pre = juce::StringArray::fromTokens (t["lfoPre"].toString(), " ", {});
    for (int i = 0; i < 2; ++i)
        l.lfo[(size_t) i].pre = pre.size() == 2 ? pre[i] == "1" : l.lfo[(size_t) i].cible == vol || l.lfo[(size_t) i].cible == m_in;
    l.passagePre = t["passagePre"];
    l.couleur = t.getProperty ("couleur", -1);
    l.smp.id = t.getProperty ("son", l.smp.id).toString();
    l.perso = t["perso"].toString();
    const auto v = t.getChildWithName ("VALEURS");
    l.mixte = type == Type::synth && v.hasProperty (reglage (nz_lvl).cle); // avant la 0.4.0 : voir separer()
    for (int i = 0; i < nbIds; ++i)
        if (v.hasProperty (reglage (i).cle))
            l.v[(size_t) i] = (float) v[reglage (i).cle];
    for (const auto& c : t)
        if (c.hasType ("BLOC") && ! master)
            l.blocs.push_back (blocDepuisArbre (c));
    if (type == Type::sample || (type == Type::audio && ! t.hasProperty ("lfoPre"))) // un seul son par lane, avant la 0.3.0
    {
        l.smp.num = 1;
        l.smp.boucle = t["sonBoucle"];
        l.smp.envers = t["sonEnvers"];
        l.smp.depart = t.getProperty ("sonDepart", 0.0);
        l.smp.fin = t.getProperty ("sonFin", 1.0);
        l.smp.temps = t.getProperty ("sonTemps", 0.0);
        l.smp.tours = t.getProperty ("sonTours", 1.0);
        l.smp.phase = t.getProperty ("sonPhase", 0.0);
        l.smp.fondus = { (double) t.getProperty ("sonEntree", 0.0), (double) t.getProperty ("sonSortie", 0.0) };
        l.ancien = { (float) t.getProperty ("sonDebut", -1.0f), (int) t["sonFit"], (bool) t["sonTape"] };
        if (type == Type::audio)
        {
            l.smp.gain = vraie (au_gain, l.v[au_gain]);
            if (std::abs (l.smp.gain) < 1.0e-3f)
                l.smp.gain = 0;
            l.blocs = { l.smp };
            l.smp = { l.smp.id };
        }
    }
    l.v[au_gain] = defautDe (au_gain); // le gain est a chaque sample desormais
    for (const auto& c : t)
        if (c.hasType ("AUTO"))
            if (const int i = idDepuisCle (c["r"].toString()); i != aucunId)
            {
                if (c.hasProperty ("m"))
                    l.liens[(size_t) i] = { (int) c["m"], (float) c["a"], (float) c["b"], (bool) c["hasard"] };
                else
                    l.courbes[(size_t) i] = courbeDepuisTexte (c["pts"].toString());
                if ((bool) c["tiree"])
                    l.tirees[(size_t) i] = l.courbes[(size_t) i];
            }
    return l;
}

juce::ValueTree versArbre (const Etat& e)
{
    juce::ValueTree t ("TRANSI");
    t.setProperty ("mesures", e.mesures, nullptr);
    t.setProperty ("centre", e.centre, nullptr);
    t.setProperty ("preset", e.preset, nullptr);
    t.setProperty ("hauteur", e.hauteur, nullptr);
    t.setProperty ("depart", e.depart, nullptr);
    t.setProperty ("verrouPitch", e.verrouPitch, nullptr);
    for (const auto& m : e.maitresses)
    {
        juce::ValueTree c ("MAITRESSE");
        c.setProperty ("nom", m.nom, nullptr);
        c.setProperty ("pts", courbeVersTexte (m.pts), nullptr);
        c.setProperty ("verrou", m.verrou, nullptr);
        c.setProperty ("ouverte", m.ouverte, nullptr);
        c.setProperty ("hauteur", m.hauteur, nullptr);
        t.appendChild (c, nullptr);
    }
    for (const auto& l : e.lanes)
        t.appendChild (laneVersArbre (l), nullptr);
    juce::ValueTree m ("MASTER");
    m.appendChild (laneVersArbre (e.master), nullptr);
    t.appendChild (m, nullptr);
    return t;
}

bool depuisArbre (const juce::ValueTree& t, Etat& e)
{
    if (! t.hasType ("TRANSI"))
        return false;
    Etat n;
    n.mesures = t.getProperty ("mesures", 4);
    n.centre = t.getProperty ("centre", 0.3125f);
    n.preset = t["preset"].toString();
    n.cle = t.getProperty ("cle", -1);
    n.ton = t.getProperty ("ton", -1);
    n.hauteur = t.getProperty ("hauteur", 0.0f);
    n.depart = t.getProperty ("depart", 0.0);
    n.verrouPitch = t["verrouPitch"];
    n.master = nouvelleLane (Type::master, uidMaster);
    for (const auto& c : t)
    {
        if (c.hasType ("MAITRESSE"))
            n.maitresses.push_back ({ c["nom"].toString(), courbeDepuisTexte (c["pts"].toString()), (bool) c["verrou"], (bool) c["ouverte"], juce::jlimit (hauteurMin, hauteurMax, (int) c.getProperty ("hauteur", hauteurNormale)) });
        else if (c.hasType ("LANE"))
            n.lanes.push_back (laneDepuisArbre (c, false));
        else if (c.hasType ("MASTER") && c.getNumChildren() > 0)
            n.master = laneDepuisArbre (c.getChild (0), true);
    }
    separer (n);
    assainir (n);
    e = std::move (n);
    return true;
}
} // namespace transi
