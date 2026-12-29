#include "Etat.h"
#include <algorithm>
#include <cmath>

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
    l.ch = { 0, 1, 2, 0, 0, 1, 0, 0, 0, 0, 0, 5, 45 };
    l.lfo[1].cible = pan;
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
    if (l.type == Type::master)
        return true;
    auto vit = [&l] (int j) { return l.automatise (j) || l.v[(size_t) j] > 0.0f; };
    switch (id)
    {
        case l1_spd: case l1_amt: return l.lfo[0].on;
        case l2_spd: case l2_amt: return l.lfo[1].on;
        case wt_lvl: case wt_pos: case wt_det: case wt_bld: case wt_spr: case wt_str: case wt_shift: return vit (wt_lvl);
        case nz_lvl: case nz_tone: return vit (nz_lvl);
        case passage: case pass_w: return vit (passage);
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

void changerType (Lane& l, Type t)
{
    if (l.type == t || t == Type::master || l.type == Type::master)
        return;
    l.type = t;
    const auto& garde = reglagesDe (t);
    for (int i = 0; i < nbIds; ++i)
        if (std::find (garde.begin(), garde.end(), i) == garde.end())
        {
            l.courbes[(size_t) i].clear();
            l.liens[(size_t) i] = {};
            l.tirees[(size_t) i].clear();
        }
    for (auto& f : l.lfo)
        if (std::find (garde.begin(), garde.end(), f.cible) == garde.end())
            f.cible = vol;
    if (std::find (garde.begin(), garde.end(), l.act) == garde.end())
        l.act = vol;
    montrerUtile (l);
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
        e.lanes.push_back (nouvelleLane (Type::synth, 1));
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
        const auto& ids = reglagesDe (l.type);
        auto connu = [&ids] (int i) { return std::find (ids.begin(), ids.end(), i) != ids.end(); };
        for (auto& f : l.lfo)
        {
            f.forme = juce::jlimit (0, nomsFormes().size() - 1, f.forme);
            if (! connu (f.cible))
                f.cible = l.type == Type::master ? m_in : vol;
        }
        if (! connu (l.act))
            l.act = l.type == Type::master ? m_in : vol;
        l.smp.debut = propre (l.smp.debut, -1, 1, -1);
        l.smp.fit = juce::jlimit (0, 2, l.smp.fit);
    });
}

// ---------------------------------------------------------------- projet
juce::String courbeVersTexte (const Courbe& c)
{
    juce::String s;
    for (const auto& q : c)
        s << juce::String (q.p, 9) << ' ' << juce::String (q.y, 9) << ' ' << juce::String (q.t, 6) << ';';
    return s;
}

static Courbe courbeDepuisTexte (const juce::String& s)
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
    pose ("son", l.smp.id);
    pose ("sonDebut", l.smp.debut);
    pose ("sonBoucle", l.smp.boucle);
    pose ("sonEnvers", l.smp.envers);
    pose ("sonTape", l.smp.tape);
    pose ("sonFit", l.smp.fit);

    juce::ValueTree v ("VALEURS");
    for (int i : reglagesDe (l.type))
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
    const auto type = master ? Type::master : (Type) juce::jlimit (0, 2, (int) t.getProperty ("type", 0));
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
    for (const auto& s : juce::StringArray::fromTokens (t["verrous"].toString(), " ", {}))
        if (const int i = idDepuisCle (s); i != aucunId)
            l.verrous.set ((size_t) i);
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
    l.smp.id = t.getProperty ("son", l.smp.id).toString();
    l.smp.debut = t.getProperty ("sonDebut", -1.0f);
    l.smp.boucle = t["sonBoucle"];
    l.smp.envers = t["sonEnvers"];
    l.smp.tape = t["sonTape"];
    l.smp.fit = t["sonFit"];
    const auto v = t.getChildWithName ("VALEURS");
    for (int i = 0; i < nbIds; ++i)
        if (v.hasProperty (reglage (i).cle))
            l.v[(size_t) i] = (float) v[reglage (i).cle];
    for (const auto& c : t)
        if (c.hasType ("AUTO"))
            if (const int i = idDepuisCle (c["r"].toString()); i != aucunId)
            {
                if (c.hasProperty ("m"))
                    l.liens[(size_t) i] = { (int) c["m"], (float) c["a"], (float) c["b"] };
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
    assainir (n);
    e = std::move (n);
    return true;
}
} // namespace transi
