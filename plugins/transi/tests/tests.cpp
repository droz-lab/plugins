// Tests propres a Droz Transi. Trois parties : modele (courbes, randoms, projet), moteur (son), plugin (etat, notes, historique).
// Un argument de plus, "rendus <dossier>", ecrit chaque preset en WAV.

#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <cstdio>
#include <cstring>

using namespace transi;

namespace
{
int rates = 0;
void verifie (bool ok, const juce::String& quoi)
{
    if (! ok)
        ++rates;
    std::printf ("  %s  %s\n", ok ? "OK   " : "ECHEC", quoi.toRawUTF8());
}
juce::String texte (const Etat& e) { return versArbre (e).toXmlString(); }
juce::String hz (double x) { return juce::String (x, 3); }

float maxi (const juce::AudioBuffer<float>& b, double sr, double de, double a)
{
    const int i = juce::jlimit (0, b.getNumSamples(), (int) (de * sr)), j = juce::jlimit (i, b.getNumSamples(), (int) (a * sr));
    return j > i ? b.getMagnitude (i, j - i) : 0.0f;
}
float dB (float x) { return 20.0f * std::log10 (juce::jmax (1.0e-7f, x)); }

/** Une lane synthe nue, sans effet : la note de base, tenue. */
Etat nu (Type t = Type::synth, int mesures = 2, float centre = 0.5f)
{
    Etat e;
    e.mesures = mesures;
    e.centre = centre;
    e.master = nouvelleLane (Type::master, uidMaster);
    e.lanes = { nouvelleLane (t, 1) };
    auto& l = e.lanes[0];
    l.v[nz_lvl] = 0;
    l.v[wt_det] = 0;
    l.v[wt_pos] = 0;
    l.ch[chUni] = 1;
    return e;
}
RenduPtr rendre (const Etat& e, Banque& b, double sr = 48000, double bpm = 120)
{
    Atelier a;
    return a.calculer (*fairePlan (e, b), sr, bpm, [] { return false; });
}
bool pareil (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    if (a.getNumSamples() != b.getNumSamples())
        return false;
    for (int c = 0; c < 2; ++c)
        if (std::memcmp (a.getReadPointer (c), b.getReadPointer (c), (size_t) a.getNumSamples() * sizeof (float)) != 0)
            return false;
    return true;
}
bool fini (const juce::AudioBuffer<float>& a)
{
    for (int c = 0; c < a.getNumChannels(); ++c)
        for (int i = 0; i < a.getNumSamples(); ++i)
            if (! std::isfinite (a.getSample (c, i)))
                return false;
    return true;
}
/** Le moteur en direct, comme dans l'hote : une note au premier echantillon, blocs donnes. */
juce::AudioBuffer<float> direct (const Etat& e, Banque& b, double sr, double bpm, double secondes, const std::vector<int>& blocs, const std::function<void (Moteur&, int)>& pendant = {})
{
    auto m = std::make_unique<Moteur>();
    m->prepare (sr, fairePlan (e, b));
    const auto d = Directs::de (e);
    juce::AudioBuffer<float> o (2, (int) (secondes * sr));
    o.clear();
    m->note();
    for (int i = 0, k = 0; i < o.getNumSamples(); ++k)
    {
        const int n = juce::jmin (blocs[(size_t) k % blocs.size()], o.getNumSamples() - i);
        if (pendant)
            pendant (*m, i);
        m->rendre (d, bpm, o.getWritePointer (0, i), o.getWritePointer (1, i), n);
        i += n;
    }
    return o;
}
float plusGrandSaut (const juce::AudioBuffer<float>& b, int de, int a)
{
    float s = 0;
    for (int c = 0; c < 2; ++c)
        for (int i = juce::jmax (1, de); i < juce::jmin (a, b.getNumSamples()); ++i)
            s = juce::jmax (s, std::abs (b.getSample (c, i) - b.getSample (c, i - 1)));
    return s;
}

// ---------------------------------------------------------------- modele
Etat tousDepuis (int i)
{
    auto e = preset (i % nomsPresets().size());
    return i < nomsPresets().size() ? e : varierAutomations (varier (e, 1.0f, (juce::uint32) i), 1.0f, (juce::uint32) i * 7);
}
bool sens (const Courbe& a, const Courbe& b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 1; i < a.size(); ++i)
        if ((a[i].y - a[i - 1].y) * (b[i].y - b[i - 1].y) < 0)
            return false;
    return true;
}

void modele()
{
    std::printf ("modele\n");
    {
        const Courbe c { { -1, 0, 0 }, { 0, 1, 0 }, { 0, .2f, 0 }, { 1, 0, 0 } };
        verifie (juce::approximatelyEqual (lire (c, -.5f), .5f) && lire (c, -1e-6f) > .99f && juce::approximatelyEqual (lire (c, 0), .2f) && lire (c, 2) <= 0, "courbe : milieu, coupure nette, bouts");
        verifie (lire ({ { -1, 0, .8f }, { 1, 1, 0 } }, 0) < .3f && lire ({ { -1, 0, -.8f }, { 1, 1, 0 } }, 0) > .7f, "courbe : la pente courbe le segment");
        bool ok = true;
        for (float c0 : { 0.0f, .2f, .5f, 1.0f })
            for (double u = 0; u <= 1; u += .01)
                ok = ok && std::abs (uDe (c0, pDe (c0, u)) - u) < 1e-6;
        verifie (ok, "place dans la fenetre : aller-retour, centre aux deux bouts compris");
        ok = true;
        for (int i = 0; i < nbIds; ++i)
        {
            for (float y : { 0.0f, .3f, .77f, 1.0f })
                ok = ok && std::abs (norme (i, vraie (i, y)) - y) < 1e-4f;
            if (std::abs (normeDepuisTexte (i, texteDe (i, .5f)) - .5f) >= .03f && reglage (i).unite != Unite::tenu)
                std::printf ("         %s : %s -> %f\n", reglage (i).cle, texteDe (i, .5f).toRawUTF8(), (double) normeDepuisTexte (i, texteDe (i, .5f)));
            ok = ok && idDepuisCle (reglage (i).cle) == i && std::abs (normeDepuisTexte (i, texteDe (i, .5f)) - (reglage (i).unite == Unite::tenu ? 1.0f : .5f)) < .03f;
        }
        verifie (ok, "reglages : unites, identifiants, saisie au clavier");
    }
    {
        bool ok = true;
        for (int i = 0; i < 40; ++i)
        {
            auto e = tousDepuis (i);
            e.lanes[0].nom = juce::String::fromUTF8 ("Élan <&>");
            e.lanes[0].verrous.set (f_lp);
            e.lanes[0].verrousChoix.set (vForme2);
            Etat f, g;
            ok = ok && depuisArbre (versArbre (e), f) && depuisArbre (versArbre (f), g) && texte (f) == texte (g) && f.lanes[0].nom == e.lanes[0].nom && f.lanes[0].verrous == e.lanes[0].verrous
                 && f.lanes[0].verrousChoix == e.lanes[0].verrousChoix;
            for (size_t l = 0; ok && l < e.lanes.size(); ++l)
                for (int id : reglagesDe (e.lanes[l].type))
                    ok = ok && std::abs (e.lanes[l].v[(size_t) id] - f.lanes[l].v[(size_t) id]) < 1e-4f && e.lanes[l].courbes[(size_t) id].size() == f.lanes[l].courbes[(size_t) id].size();
        }
        verifie (ok, "projet : ecrit puis relu a l'identique (40 etats)");
        Etat e = presetDepart();
        const auto avant = texte (e);
        verifie (! depuisArbre (juce::ValueTree ("AUTRE"), e) && texte (e) == avant, "projet illisible : l'etat reste");
        juce::ValueTree t = versArbre (e).createCopy();
        t.setProperty ("centre", "nan", nullptr);
        t.setProperty ("mesures", -7, nullptr);
        t.getChildWithName ("LANE").setProperty ("fx", "reverb+ reverb+ inconnu+", nullptr);
        t.getChildWithName ("LANE").setProperty ("uni", 900, nullptr);
        verifie (depuisArbre (t, e) && e.mesures == 1 && e.lanes[0].ordre.size() == 6 && e.lanes[0].ch[chUni] == 16, "projet abime : remis d'aplomb");
    }
    { // randoms, sur 200 etats
        bool eteints = true, garde = true, verrous = true, automs = true, sources = true, graines = true, bornes = true, bouge = true;
        const auto sons = Banque().tous();
        for (int i = 0; i < 200; ++i)
        {
            auto e = tousDepuis (i);
            Alea R ((juce::uint32) i + 5);
            auto& lv = e.lanes[(size_t) R.entier ((int) e.lanes.size())];
            const int id = reglagesDe (lv.type)[(size_t) R.entier ((int) reglagesDe (lv.type).size())];
            lv.verrous.set ((size_t) id);
            lv.verrousChoix.set (chTable);
            lv.verrousChoix.set (vSample);
            const float dose = .05f + .95f * R();
            const auto a = varier (e, dose, (juce::uint32) i), b = varierAutomations (e, dose, (juce::uint32) i), c = varierSources (e, (juce::uint32) i, sons);
            graines = graines && texte (a) == texte (varier (e, dose, (juce::uint32) i));
            bouge = bouge && texte (a) != texte (e) && texte (b) != texte (e);
            for (const auto* s : { &a, &b, &c })
            {
                garde = garde && s->mesures == e.mesures && juce::exactlyEqual (s->centre, e.centre) && s->lanes.size() == e.lanes.size()
                        && juce::exactlyEqual (s->master.v[m_in], e.master.v[m_in]);
                const auto& lw = *s->lane (lv.uid);
                verrous = verrous && juce::exactlyEqual (lw.v[(size_t) id], lv.v[(size_t) id]) && lw.courbes[(size_t) id] == lv.courbes[(size_t) id] && lw.liens[(size_t) id] == lv.liens[(size_t) id]
                          && lw.ch[chTable] == lv.ch[chTable] && lw.smp.id == lv.smp.id;
                if (const int m = lv.liens[(size_t) id].m; m >= 0)
                    verrous = verrous && s->maitresses[(size_t) m].pts == e.maitresses[(size_t) m].pts;
                for (size_t l = 0; l < e.lanes.size(); ++l)
                {
                    const auto &x = e.lanes[l], &y = s->lanes[l];
                    eteints = eteints && x.fx == y.fx && x.type == y.type && x.lfo[0].on == y.lfo[0].on && x.lfo[1].on == y.lfo[1].on && x.ch[chFiltre] == y.ch[chFiltre];
                    for (int k : reglagesDe (x.type))
                    {
                        if (! sert (x, k))
                            eteints = eteints && juce::exactlyEqual (x.v[(size_t) k], y.v[(size_t) k]) && x.automatise (k) == y.automatise (k);
                        bornes = bornes && y.v[(size_t) k] >= 0 && y.v[(size_t) k] <= 1;
                        for (const auto& q : y.courbes[(size_t) k])
                            bornes = bornes && q.y >= 0 && q.y <= 1 && q.p >= -1 && q.p <= 1;
                        if (! x.courbes[(size_t) k].empty() && x.tirees[(size_t) k].empty())
                            garde = garde && sens (x.courbes[(size_t) k], y.courbes[(size_t) k]);
                    }
                }
            }
            for (size_t l = 0; l < e.lanes.size(); ++l)
            {
                automs = automs && b.lanes[l].v == e.lanes[l].v && b.lanes[l].ordre == e.lanes[l].ordre && b.lanes[l].smp.id == e.lanes[l].smp.id && b.lanes[l].ch == e.lanes[l].ch;
                sources = sources && c.lanes[l].v == e.lanes[l].v && c.lanes[l].courbes == e.lanes[l].courbes;
            }
        }
        verifie (graines, "random : meme graine, meme tirage");
        verifie (bouge, "random : quelque chose change a chaque fois");
        verifie (eteints, "random : rien ne s'allume ni ne s'eteint, le mode du filtre reste");
        verifie (garde, "random : duree, centre, lanes et sens des courbes gardes");
        verifie (verrous, "cadenas : reglage, choix, sample et courbe maitresse suivie ne bougent pas");
        verifie (automs, "random des automations : ni potard, ni effet, ni son");
        verifie (sources, "random des sources : ni reglage, ni courbe");
        verifie (bornes, "random : tout reste dans les bornes");
    }
    {
        auto e = preset (0);
        e.lanes[0].verrou = true;
        const auto a = varier (e, 1, 3), b = varierAutomations (e, 1, 3);
        verifie (laneVersArbre (a.lanes[0]).isEquivalentTo (laneVersArbre (e.lanes[0])) && laneVersArbre (b.lanes[0]).isEquivalentTo (laneVersArbre (e.lanes[0])) && a.maitresses[0].pts == e.maitresses[0].pts,
                 "cadenas de lane : rien ne bouge, sa courbe maitresse non plus");
        e = preset (0);
        const auto c = varierAutomations (e, .5f, 9, 2);
        verifie (laneVersArbre (c.lanes[0]).isEquivalentTo (laneVersArbre (e.lanes[0])) && ! laneVersArbre (c.lanes[1]).isEquivalentTo (laneVersArbre (e.lanes[1])) && c.maitresses[0].pts == e.maitresses[0].pts,
                 "de d'une lane : elle seule change");
    }
    {
        auto e = preset (0);
        const float p0 = .3f;
        const float avant = valeur (e, e.lanes[0], f_lp, p0, 0);
        retirerMaitresse (e, 0);
        verifie (e.maitresses.empty() && std::abs (valeur (e, e.lanes[0], f_lp, p0, 0) - avant) < 1e-5f && ! e.lanes[0].liens[f_lp].actif(), "courbe maitresse retiree : le reglage garde son mouvement");
        e = varierAutomations (preset (0), 1, 4);
        auto& l = e.lanes[0];
        const auto v = l.v;
        l.act = f_lp;
        retirerAutomations (l);
        bool vide = true;
        for (int i = 0; i < nbIds; ++i)
            vide = vide && ! l.automatise (i) && l.tirees[(size_t) i].empty();
        verifie (vide && l.v == v && l.act == vol && e.maitresses.size() == 1 && e.lanes[1].automatise (vol), "clic droit, tout reinitialiser : la lane perd ses automations, garde ses potards ; le reste ne bouge pas");
        e = preset (0);
        changerType (e.lanes[0], Type::sample);
        verifie (e.lanes[0].automatise (vol) && e.lanes[0].fx[fxReverb] && ! e.lanes[0].automatise (nz_lvl), "changer de type : volume et effets gardes");
    }
}

// ---------------------------------------------------------------- moteur
void moteur()
{
    std::printf ("moteur\n");
    Banque banque;
    {
        const auto e = preset (0);
        const auto a = direct (e, banque, 48000, 120, 6, { 512 }), b = direct (e, banque, 48000, 120, 6, { 512 }), c = direct (e, banque, 48000, 120, 6, { 1, 37, 1024, 16, 333 });
        verifie (pareil (a, b), "deterministe : deux rendus identiques au bit pres");
        verifie (pareil (a, c), "independant de la taille de bloc, au bit pres");
        const auto r = rendre (e, banque);
        Moteur m;
        m.prepare (48000, fairePlan (e, banque));
        float ecart = 0;
        for (int i = 0; i < 5 * 48000; ++i)
            ecart = juce::jmax (ecart, std::abs (a.getSample (0, i + m.latence()) - r->son.getSample (0, i)));
        verifie (ecart < 1e-6f, "bouton Jouer : le rendu de fond est le son de la note (ecart " + juce::String (dB (ecart), 0) + " dB)");
        auto deux = std::make_unique<Moteur>();
        deux->prepare (48000, fairePlan (e, banque));
        juce::AudioBuffer<float> o (2, 6 * 48000);
        o.clear();
        const auto d = Directs::de (e);
        for (int tour = 0; tour < 2; ++tour) // la seconde note part au milieu de la premiere
        {
            deux->note();
            o.clear();
            for (int i = 0; i + 512 <= (tour == 0 ? 2 * 48000 : o.getNumSamples()); i += 512)
                deux->rendre (d, 120, o.getWritePointer (0, i), o.getWritePointer (1, i), 512);
        }
        float e2 = 0;
        for (int i = 2000; i < 5 * 48000; ++i)
            e2 = juce::jmax (e2, std::abs (o.getSample (0, i) - a.getSample (0, i)));
        verifie (e2 < 1e-6f, "relancer au milieu : la meme transition, depuis le debut");
    }
    {
        for (double sr : { 44100.0, 96000.0, 192000.0 })
        {
            auto e = nu();
            e.lanes[0].courbes[vol] = { { -1, 0, 0 }, { 0, norme (vol, 0), 0 }, { 0, 0, 0 }, { 1, 0, 0 } };
            e.lanes[0].fx[fxDisto] = e.master.fx[fxComp] = true;
            const auto r = rendre (e, banque, sr);
            const double c = r->duree * .5;
            const float avant = maxi (r->son, sr, c - .02, c - .002), apres = maxi (r->son, sr, c + .06, c + .12);
            verifie (avant > .05f && dB (apres) < dB (avant) - 50, "coupure nette calee sur le centre a " + hz (sr) + " Hz, latences rattrapees (" + juce::String (dB (avant), 1) + " puis " + juce::String (dB (apres), 1) + " dB)");
        }
        auto e = nu();
        e.lanes[0].v[pitch] = norme (pitch, -12);
        const auto plein = rendre (e, banque);
        e.lanes[0].courbes[vol] = { { -1, norme (vol, 0), 0 }, { 0, norme (vol, 0), 0 }, { 0, 0, 0 }, { 1, 0, 0 } };
        const auto r = rendre (e, banque);
        const int c = 96000;
        const float pas = plusGrandSaut (plein->son, c - 4000, c + 4000), coupe = plusGrandSaut (r->son, c - 4000, c + 4000);
        verifie (coupe < pas * 3 + .02f, "coupure nette sans clic (saut " + hz (coupe) + " contre " + hz (pas) + " pour le son)");
    }
    {
        auto e = nu();
        e.lanes[0].v[wt_pos] = 0; // sinus a 110 Hz
        const auto r = rendre (e, banque);
        int passages = 0;
        for (int i = 48000; i < 96000; ++i)
            passages += r->son.getSample (0, i - 1) < 0 && r->son.getSample (0, i) >= 0 ? 1 : 0;
        verifie (std::abs (passages - 110) <= 1, "note de base juste (" + juce::String (passages) + " Hz pour 110)");
        // repliement : une scie tres aigue ne descend pas dans le grave
        e.lanes[0].v[wt_pos] = norme (wt_pos, 66.7f);
        e.lanes[0].v[pitch] = 1.0f;
        e.lanes[0].ch[chNote] = 78; // 11,8 kHz : rien n'a le droit de sonner sous 1 kHz
        const auto s = rendre (e, banque, 44100);
        SVF f, g;
        f.set (44100, 1000, .7f);
        g.set (44100, 1000, .7f);
        float bas = 0;
        for (int i = 0; i < 80000; ++i)
            if (const float x = g.lowpass (0, f.lowpass (0, s->son.getSample (0, i))); i > 4000)
                bas = juce::jmax (bas, std::abs (x));
        verifie (dB (bas) < dB (s->son.getMagnitude (0, 80000)) - 40, "onde aigue sans repliement dans le grave (" + juce::String (dB (bas), 0) + " dB)");
    }
    {
        for (int fit : { 1, 2 })
            for (float scan : { 1.0f, .3f })
            {
                auto e = nu (Type::sample);
                e.lanes[0].smp.fit = fit;
                e.lanes[0].courbes[sm_scan] = { { -1, norme (sm_scan, scan), .4f }, { 1, norme (sm_scan, 2.0f), 0 } };
                e.lanes[0].lfo[0].on = scan < .5f;
                e.lanes[0].lfo[0].cible = sm_scan;
                const auto r = rendre (e, banque);
                const auto& lu = r->lanes.at (1)->releve.lecture;
                const double fin = r->duree * (fit == 1 ? 1 : .5);
                float dernier = 0;
                size_t ou = 0;
                for (size_t i = 0; i < lu.size(); ++i)
                    if (lu[i] >= 0)
                    {
                        dernier = lu[i];
                        ou = i;
                    }
                verifie (dernier > .985f && std::abs ((double) ou * r->pasReleve - fin) < .06, juce::String (fit == 1 ? "Fit" : "Fit 1/2") + ", scan de " + hz (scan) + " a 2 : lu en entier (" + hz (dernier) + "), fini a "
                                                                                                   + hz ((double) ou * r->pasReleve) + " s sur " + hz (fin));
            }
        auto e = nu (Type::sample, 4);
        e.lanes[0].smp.id = "texture-metal";
        const auto r = rendre (e, banque, 44100);
        const auto s = banque.son ("texture-metal");
        double ecart = 0, ref = 0;
        for (int i = 2000; i < 200000; ++i)
        {
            const double x = s->audio.getSample (0, i) * 0.7 * std::sqrt (0.5) * std::sqrt (2.0), y = r->son.getSample (0, i);
            ecart += (x - y) * (x - y);
            ref += x * x;
        }
        verifie (ecart < ref * 1e-4, "sample a vitesse et hauteur normales : le son d'origine (ecart " + juce::String (10 * std::log10 (ecart / ref + 1e-12), 0) + " dB)");
        e.lanes[0].smp.id = "disparu";
        verifie (rendre (e, banque)->son.getMagnitude (0, 48000) <= 0, "sample absent : silence, pas de plantage");
    }
    {
        // extremes : tout au maximum, plafond tenu, rien d'infini, retour au silence
        for (int tour = 0; tour < 4; ++tour)
        {
            auto e = tousDepuis (30 + tour * 9);
            e.mesures = 1;
            e.chaque ([tour] (Lane& l)
            {
                for (int f : fxPossibles (l.type))
                    l.fx[(size_t) f] = true;
                for (int i = 0; i < nbIds; ++i)
                    if (i != r_dec && i != out)
                        l.v[(size_t) i] = tour % 2 ? 1.0f : (float) (i * 37 % 11) / 10.0f;
                l.v[r_frz] = 1;
                l.lfo[0].on = l.lfo[1].on = l.type != Type::master;
                l.ch[chDisto] = tour;
                l.ch[chFiltre] = tour % 3;
            });
            const auto r = rendre (e, banque);
            verifie (fini (r->son) && r->son.getMagnitude (0, r->son.getNumSamples()) <= .967f && r->secondes() < 44, "extremes " + juce::String (tour) + " : plafond tenu, son fini en " + hz (r->secondes()) + " s");
        }
    }
    {
        // changer la structure pendant le son : pas de saut
        const auto e = [] { auto x = nu(); x.lanes[0].v[pitch] = norme (pitch, -12); return x; }();
        const float repos = plusGrandSaut (direct (e, banque, 48000, 120, 3, { 256 }), 24000, 100000);
        auto f = e;
        f.lanes[0].fx[fxFiltre] = f.lanes[0].fx[fxDelai] = f.master.fx[fxDisto] = true;
        auto g = f;
        std::swap (g.lanes[0].ordre[0], g.lanes[0].ordre[4]);
        g.lanes[0].ch[chFiltre] = 0;
        auto h = g;
        h.lanes[0].on = false;
        PlanPtr p = fairePlan (e, banque);
        const auto o = direct (e, banque, 48000, 120, 3, { 256 }, [&] (Moteur& m, int i)
        {
            const Etat* n = i == 25600 ? &f : i == 51200 ? &g : i == 76800 ? &h : nullptr;
            if (n != nullptr)
                m.publier (p = fairePlan (*n, banque, p.get()));
        });
        const float s = plusGrandSaut (o, 24000, 100000);
        for (int i = 24000; i < 100000; ++i)
            if (std::abs (o.getSample (0, i) - o.getSample (0, i - 1)) > .03f)
                std::printf ("         saut %.3f a %d (%.3f -> %.3f)\n", (double) std::abs (o.getSample (0, i) - o.getSample (0, i - 1)), i, (double) o.getSample (0, i - 1), (double) o.getSample (0, i));
        verifie (s < repos * 2.5f + .02f, "allumer, deplacer, couper pendant le son : sans clic (" + hz (s) + " contre " + hz (repos) + ")");
        verifie (maxi (o, 48000, 1.75, 3) < 1e-4f, "lane coupee : silence");
    }
    {
        // le tempo change en route : la fenetre suit
        auto e = nu();
        auto m = std::make_unique<Moteur>();
        m->prepare (48000, fairePlan (e, banque));
        juce::AudioBuffer<float> o (2, 48000 * 6);
        o.clear();
        m->note();
        for (int i = 0; i + 480 <= o.getNumSamples(); i += 480)
            m->rendre (Directs::de (e), i < 96000 ? 120 : 60, o.getWritePointer (0, i), o.getWritePointer (1, i), 480);
        verifie (maxi (o, 48000, 5.8, 5.98) > .05f, "tempo divise par deux au milieu : la fenetre s'allonge");
        verifie (std::abs (rendre (e, banque, 48000, 60)->duree - 8) < 1e-9, "duree en mesures au tempo");
    }
}

// ---------------------------------------------------------------- plugin
struct Tete : juce::AudioPlayHead
{
    bool joue = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm (120.0);
        p.setIsPlaying (joue);
        return p;
    }
};
juce::AudioBuffer<float> jouer (PluginProcessor& p, double secondes, bool note)
{
    juce::AudioBuffer<float> o (2, (int) (secondes * 48000)), b (2, 480);
    for (int i = 0; i + 480 <= o.getNumSamples(); i += 480)
    {
        juce::MidiBuffer m;
        if (i == 0 && note)
            m.addEvent (juce::MidiMessage::noteOn (1, 23, 0.4f), 100);
        p.processBlock (b, m);
        for (int c = 0; c < 2; ++c)
            o.copyFrom (c, i, b, c, 0, 480);
    }
    return o;
}
bool attendre (PluginProcessor& p, int secondes = 40)
{
    for (int i = 0; i < secondes * 50 && p.atelier.occupe(); ++i)
        juce::Thread::sleep (20);
    return ! p.atelier.occupe() && p.atelier.dernier() != nullptr;
}

void plugin()
{
    std::printf ("plugin\n");
    PluginProcessor p;
    p.setPlayConfigDetails (0, 2, 48000, 480);
    p.prepareToPlay (48000, 480);
    verifie (jouer (p, .5, false).getMagnitude (0, 24000) <= 0, "sans note : silence");
    verifie (jouer (p, 2, true).getMagnitude (0, 96000) > .01f, "une note, n'importe laquelle, lance la transition");
    {
        Tete t;
        p.setPlayHead (&t);
        jouer (p, 1.5, true);
        t.joue = false;
        const auto o = jouer (p, 1, false);
        verifie (maxi (o, 48000, .1, 1) <= 0, "arret de l'hote : la transition s'arrete");
        verifie (jouer (p, 1.5, true).getMagnitude (0, 72000) > .01f, "transport arrete : une note joue quand meme");
        p.setPlayHead (nullptr);
    }
    { // historique et parametres
        const auto a = texte (p.etat());
        p.changer ([] (Etat& e) { retirerAutomations (e.lanes[0]); });
        const auto b = texte (p.etat());
        p.changer ([] (Etat& e) { e = preset (3); });
        verifie (std::abs (p.getParameters()[1]->getValue() - .0625f) < 1e-5f, "charger un preset pousse les parametres de l'hote");
        p.annuler();
        const bool un = texte (p.etat()) == b;
        p.annuler();
        verifie (un && texte (p.etat()) == a && ! p.peutAnnuler(), "annuler deux fois, dont la remise a zero des automations");
        p.retablir();
        verifie (texte (p.etat()) == b, "retablir");
    }
    { // l'hote bouge un parametre
        auto* v = p.getParameters()[4]; // l1_vol
        v->setValueNotifyingHost (.25f);
        juce::MemoryBlock m;
        p.getStateInformation (m); // avant meme que le modele ait suivi
        PluginProcessor q;
        q.setStateInformation (m.getData(), (int) m.getSize());
        verifie (std::abs (q.etat().lanes[0].v[vol] - .25f) < 1e-5f && texte (q.etat()).length() > 500, "projet : le geste de l'hote est garde");
        q.setStateInformation ("rien", 4);
        verifie (std::abs (q.etat().lanes[0].v[vol] - .25f) < 1e-5f, "etat corrompu ignore");
    }
    { // sample charge : garde dans le projet
        juce::AudioBuffer<float> s (2, 20000);
        Rng r;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 20000; ++i)
                s.setSample (c, i, r.bi() * .5f);
        Rendu w;
        w.son = s;
        w.sr = 44100;
        juce::TemporaryFile f (".wav");
        juce::String erreur;
        verifie (Atelier::ecrireWav (w, f.getFile()), "ecrire un WAV");
        const auto id = p.banque.charger (f.getFile(), erreur);
        p.changer ([&id] (Etat& e) { changerType (e.lanes[0], Type::sample); e.lanes[0].smp.id = id; });
        juce::MemoryBlock m;
        p.getStateInformation (m);
        PluginProcessor q;
        q.setStateInformation (m.getData(), (int) m.getSize());
        const auto x = p.banque.son (id), y = q.banque.son (id);
        verifie (id.isNotEmpty() && x != nullptr && y != nullptr && x->longueur() == y->longueur() && std::abs (x->audio.getSample (1, 777) - y->audio.getSample (1, 777)) < 1e-5f, "sample charge, garde dans le projet");
        verifie (p.banque.charger (juce::File::getCurrentWorkingDirectory().getChildFile ("absent.wav"), erreur).isEmpty() && erreur.isNotEmpty(), "fichier illisible : un message, pas de plantage");
    }
    { // rendu de fond et ecoute
        p.changer ([] (Etat& e) { e = preset (0); });
        verifie (attendre (p), "rendu en arriere-plan");
        const auto r = p.atelier.dernier();
        p.prepareToPlay (48000, 480); // les notes d'avant se taisent
        p.ecoute.donner (r);
        p.ecoute.jouer (0, 1, .3);
        const auto o = jouer (p, 1, false);
        const int i0 = (int) (.3 * r->duree * 48000);
        float ecart = 0;
        for (int i = 2000; i < 40000; ++i)
            ecart = juce::jmax (ecart, std::abs (o.getSample (0, i) - r->son.getSample (0, i0 + i)));
        verifie (o.getMagnitude (0, 48000) > .01f && ecart < 1e-6f, "Jouer depuis la tete de lecture : le meme son, queues comprises");
        p.ecoute.stopper();
        verifie (maxi (jouer (p, .5, false), 48000, .1, .5) <= 0 && ! p.ecoute.joue(), "Stop");
        p.ecoute.boucler (true);
        p.ecoute.jouer (.25, .3125, .25);
        jouer (p, 3, false);
        const double t = p.ecoute.temps() / r->duree;
        verifie (p.ecoute.joue() && t >= .25 && t <= .3126, "boucle dans la zone choisie");
        p.ecoute.stopper();
        jouer (p, .2, false);
    }
    { // etat recu sur un autre fil
        PluginProcessor q;
        juce::MemoryBlock m;
        p.getStateInformation (m);
        std::thread ([&] { q.setStateInformation (m.getData(), (int) m.getSize()); }).join();
        juce::MemoryBlock n;
        q.getStateInformation (n);
        verifie (n.getSize() > 1000 && m == n, "projet charge depuis un autre fil : garde tout de suite");
    }
}

int rendus (const juce::File& dossier)
{
    dossier.createDirectory();
    Banque b;
    Atelier a;
    for (int i = 0; i < nomsPresets().size(); ++i)
    {
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        const auto r = a.calculer (*fairePlan (preset (i), b), 48000, 120, [] { return false; });
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::printf ("%-20s %6.2f s, crete %5.1f dB, calcul %4.1f %% du temps reel\n", nomsPresets()[i].toRawUTF8(), r->secondes(), (double) dB (r->son.getMagnitude (0, r->son.getNumSamples())), ms / 10.0 / r->secondes());
        Atelier::ecrireWav (*r, dossier.getChildFile (juce::File::createLegalFileName (juce::String (i + 1) + ".wav")));
    }
    return 0;
}
} // namespace

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI init;
    const juce::String q (argc > 1 ? argv[1] : "tout");
    if (q == "rendus" && argc > 2)
        return rendus (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
    if (q == "modele" || q == "tout")
        modele();
    if (q == "moteur" || q == "tout")
        moteur();
    if (q == "plugin" || q == "tout")
        plugin();
    std::printf (rates == 0 ? "tout passe\n" : "%d echec(s)\n", rates);
    return rates == 0 ? 0 : 1;
}
