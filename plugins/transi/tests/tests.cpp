// Tests propres a Droz Transi. Parties : modele (courbes, randoms, projet), moteur (son), raccords, plugin (etat,
// notes, historique), interface, clics (vraie souris), audio (lane audio et gestes de la 0.2.0).
// Un argument de plus, "rendus <dossier>", ecrit chaque preset en WAV.

#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <cstdio>
#include <cstring>
#include <thread>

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

/** Deroule un scenario d'interface : `travail` tourne a part, chaque ecran (f) passe par le fil message, qui vit normalement. */
void scenario (const std::function<void()>& travail)
{
    std::thread t ([&] { travail(); juce::MessageManager::getInstance()->stopDispatchLoop(); });
    juce::MessageManager::getInstance()->runDispatchLoop();
    t.join();
}
void ecran (const std::function<void()>& f, int puis = 60)
{
    juce::MessageManager::callSync (f);
    juce::Thread::sleep (puis);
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

// ---------------------------------------------------------------- raccords : boucle de sample, lane supprimee pendant le son
float plusGrandPas (const juce::AudioBuffer<float>& b, int de, int a)
{
    float m = 0;
    for (int i = juce::jmax (1, de); i < juce::jmin (a, b.getNumSamples()); ++i)
        m = juce::jmax (m, std::abs (b.getSample (0, i) - b.getSample (0, i - 1)));
    return m;
}
void raccords()
{
    Son s;
    s.sr = 48000;
    const int N = 12000;
    s.audio.setSize (2, N);
    s.mono.resize ((size_t) N);
    for (int i = 0; i < N; ++i) // un sinus coupe a sa crete : le pire bouclage
    {
        const float y = .5f * (float) std::sin (juce::MathConstants<double>::twoPi * 100.0 * (i + 120) / 48000.0 * (1.0 + 0.5 / 25.0));
        s.audio.setSample (0, i, y);
        s.audio.setSample (1, i, y);
        s.mono[(size_t) i] = y;
    }
    for (int cas = 0; cas < 4; ++cas)
    {
        LecteurSample q;
        q.prepare (48000);
        q.reset();
        juce::AudioBuffer<float> o (2, 48000 * 2);
        o.clear();
        for (int i = 0; i < o.getNumSamples(); i += 64)
            q.rendre (Vue (s, 0, (cas & 1) != 0), 1.0, 0.0f, true, (cas & 2) != 0, 1.0e9, o.getWritePointer (0) + i, o.getWritePointer (1) + i, 64);
        const float pas = plusGrandPas (o, 2000, o.getNumSamples());
        verifie (pas < .015f && o.getMagnitude (90000, 5000) > .3f, "boucle sans clic, " + juce::String ((cas & 2) != 0 ? "Tape" : "etire") + ((cas & 1) != 0 ? ", envers" : "") + " : pas " + juce::String (pas, 4));
    }
    Banque banque;
    for (const bool supprimer : { true, false })
    {
        Etat e = presetDepart();
        e.centre = .3f;
        e.lanes.resize (1);
        auto& l = e.lanes[0];
        l = nouvelleLane (Type::synth, 1);
        l.v[wt_lvl] = 1;
        l.v[nz_lvl] = 0;
        l.ch[chTable] = 0;
        l.ch[chNote] = 36;
        auto deux = l;
        deux.uid = 2;
        deux.v[vol] = 0;
        e.lanes.push_back (deux);
        auto moteur = std::make_unique<Moteur>();
        auto plan = fairePlan (e, banque);
        moteur->prepare (48000, plan);
        moteur->note();
        juce::AudioBuffer<float> o (2, 48000);
        o.clear();
        auto jouer1 = [&] (int de, int a) { for (int i = de; i < a; i += 64) moteur->rendre (Directs::de (e), 120, o.getWritePointer (0) + i, o.getWritePointer (1) + i, 64); };
        jouer1 (0, 24000);
        if (supprimer)
            e.lanes.erase (e.lanes.begin());
        else
            e.lanes[0].on = false;
        plan = fairePlan (e, banque, plan.get());
        moteur->publier (plan);
        jouer1 (24000, 47936);
        const float avant = plusGrandPas (o, 12000, 24000), pendant = plusGrandPas (o, 24000, 26000), niveau = o.getMagnitude (12000, 12000);
        verifie (niveau > .01f && pendant < juce::jmax (avant * 3, niveau * .08f) && o.getMagnitude (40000, 7000) < niveau * .01f, juce::String (supprimer ? "lane supprimee" : "lane coupee") + " pendant le son : pas de clic (" + juce::String (pendant, 4) + " contre " + juce::String (avant, 4) + ")");
    }
    // l'entree du master ne bouge pas avec les automations
    Etat e = preset (0);
    e.master.courbes[m_in] = { { -1, .2f, 0 }, { 1, .8f, 0 } };
    const auto n = varierAutomations (e, 1.0f, 5, -1);
    verifie (n.master.courbes[m_in] == e.master.courbes[m_in], "random des automations : l'entree du master est gardee");
    // un plan neuf prime sur ce que l'hote affichait
    Etat f = preset (0);
    const auto hote = Directs::de (f);
    std::swap (f.lanes[0], f.lanes[1]);
    f.lanes[0].v[vol] = .11f;
    const auto p = fairePlan (f, banque, nullptr, &hote);
    auto d = hote;
    d.lanes[1].volume = .77f;
    verifie (juce::exactlyEqual (p->accorder (d).lanes[0].volume, .11f) && juce::exactlyEqual (p->accorder (d).lanes[1].volume, .77f), "plan neuf : les valeurs suivent leur lane, l'hote garde la main");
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
    { // l'hote automatise pendant qu'on touche autre chose : sa valeur reste
        p.getParameters()[1]->setValueNotifyingHost (.8f);
        p.changer ([] (Etat& e) { e.lanes[0].v[pan] = .4f; });
        verifie (std::abs (p.getParameters()[1]->getValue() - .8f) < 1e-6f && std::abs (p.etat().centre - .8f) < 1e-6f, "l'interface n'ecrase pas l'automation de l'hote");
        p.changer ([] (Etat& e) { e = preset (0); });
        const bool net = p.etat().preset == nomsPresets()[0];
        p.changer ([] (Etat& e) { e.lanes[0].v[pan] = .3f; });
        verifie (p.etat().preset == nomsPresets()[0] + " *", "preset retouche : marque, on peut le rechoisir");
        juce::ignoreUnused (net);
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
// ---------------------------------------------------------------- interface : les gestes, faits a la vraie place des points
juce::MouseEvent souris (juce::Component& c, juce::Point<float> a, juce::Point<float> depart, int clics, juce::ModifierKeys m, bool bouge)
{
    const auto t = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), a, m, juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, &c, &c, t, depart, t, clics, bouge };
}
void geste (juce::Component& c, juce::Point<float> a, juce::Point<float> b, int touches = 0)
{
    const juce::ModifierKeys m (juce::ModifierKeys::leftButtonModifier | touches);
    c.mouseDown (souris (c, a, a, 1, m, false));
    if (a != b)
        for (int i = 1; i <= 8; ++i)
            c.mouseDrag (souris (c, a + (b - a) * ((float) i / 8), a, 1, m, true));
    c.mouseUp (souris (c, b, a, 1, m, a != b));
}

void gestes()
{
    auto p = std::make_unique<PluginProcessor>();
    p->setPlayConfigDetails (0, 2, 48000, 480);
    p->prepareToPlay (48000, 480);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto& e = static_cast<PluginEditor&> (*ed);
    auto& x = e.contexte();
    p->changer ([] (Etat& z) { z = preset (0); });
    e.actualiser();
    const int uid = p->etat().lanes[0].uid;
    auto dessin = [&]() -> vue::Courbes& { return e.lanes().rangee (uid)->dessin; };
    auto pts = [&] { return *x.pts (uid); };
    auto ici = [&] (int i) // place du point i dans le dessin
    {
        const auto q = pts()[(size_t) i];
        const auto& d = dessin();
        return juce::Point<float> ((float) uDe (p->etat().centre, q.p) * (float) d.getWidth(), (float) d.getHeight() - 8 - q.y * (float) (d.getHeight() - 16));
    };
    x.vue.grille = 0;
    const auto depart = pts();
    verifie (depart.size() >= 3, "interface : la lane montre sa courbe de volume");

    // un clic dans le vide ajoute un point la ou l'on clique
    geste (dessin(), { 700, 40 }, { 700, 40 });
    e.actualiser();
    verifie (pts().size() == depart.size() + 1, "interface : un clic ajoute un point");
    int n = -1;
    for (int i = 0; i < (int) pts().size(); ++i)
        if (std::abs (ici (i).x - 700) < 2 && std::abs (ici (i).y - 40) < 2)
            n = i;
    verifie (n >= 0, "interface : le point est sous la souris");
    if (n < 0)
        return;
    // le glisser le deplace, l'annulation le remet
    const auto a = ici (n);
    geste (dessin(), a, a + juce::Point<float> (40, 60));
    e.actualiser();
    verifie (ici (n).getDistanceFrom (a + juce::Point<float> (40, 60)) < 3, "interface : le point suit la souris");
    p->annuler();
    e.actualiser();
    verifie (ici (n).getDistanceFrom (a) < 1, "interface : annuler remet le point");
    // Alt + glisser courbe un segment sans toucher aux points
    const auto milieu = (ici (0) + ici (1)) / 2.0f;
    const auto y0 = pts()[0].y, y1 = pts()[1].y;
    geste (dessin(), milieu, milieu + juce::Point<float> (0, 30), juce::ModifierKeys::altModifier);
    e.actualiser();
    verifie (std::abs (pts()[0].t) > .05f && juce::exactlyEqual (y0, pts()[0].y) && juce::exactlyEqual (y1, pts()[1].y), "interface : Alt + glisser courbe le segment");
    // double-clic sur un point : supprime
    const auto avant = pts().size();
    x.ajoute = -1; // le clic qui a pose ce point est loin
    dessin().mouseDoubleClick (souris (dessin(), ici (n), ici (n), 2, juce::ModifierKeys::leftButtonModifier, false));
    e.actualiser();
    verifie (pts().size() == avant - 1, "interface : double-clic supprime le point");
    // crayon : la courbe suit le trait
    x.vue.crayon = true;
    geste (dessin(), { 100, 150 }, { 500, 20 });
    x.vue.crayon = false;
    e.actualiser();
    verifie (x.lu (uid, (float) pDe (p->etat().centre, 480.0 / dessin().getWidth())) > x.lu (uid, (float) pDe (p->etat().centre, 120.0 / dessin().getWidth())) + .5f, "interface : le crayon dessine");
    // tout prendre, supprimer
    e.keyPressed (juce::KeyPress ('a', juce::ModifierKeys::ctrlModifier, 0));
    e.keyPressed (juce::KeyPress (juce::KeyPress::deleteKey));
    e.actualiser();
    verifie (pts().size() == 1, "interface : tout prendre puis Suppr");
    verifie (! e.keyPressed (juce::KeyPress (juce::KeyPress::spaceKey)), "interface : Espace reste a l'hote");
    // clic droit, reinitialiser : plus aucune automation, et cela s'annule d'un coup
    bool dansMenu = false;
    const auto menu = x.menuLane (uid);
    for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
        if (it.getItem().text.contains (juce::String::fromUTF8 ("Réinitialiser toutes les automations")))
        {
            dansMenu = true;
            it.getItem().action();
        }
    e.actualiser();
    int reste = 0;
    for (int i = 0; i < nbIds; ++i)
        reste += p->etat().lanes[0].automatise (i) ? 1 : 0;
    verifie (dansMenu && reste == 0, "interface : reinitialiser toutes les automations");
    p->annuler();
    e.actualiser();
    for (int i = 0; i < nbIds; ++i)
        reste += p->etat().lanes[0].automatise (i) ? 1 : 0;
    verifie (reste >= 3, "interface : la reinitialisation s'annule");

    // l'etat est remplace pendant un geste, une selection, un menu : rien ne casse
    p->changer ([] (Etat& z) { z = preset (0); auto& c = z.lanes[0].courbes[vol]; c.clear(); for (int i = 0; i < 40; ++i) c.push_back ({ -1 + (float) i / 20, i % 2 ? .3f : .6f, 0 }); });
    e.actualiser();
    for (const int touche : { 0, (int) juce::ModifierKeys::altModifier })
    {
        const auto o = (ici (30) + ici (31)) / 2.0f;
        const juce::ModifierKeys m (juce::ModifierKeys::leftButtonModifier | touche);
        dessin().mouseDown (souris (dessin(), o, o, 1, m, false));
        dessin().mouseDrag (souris (dessin(), o + juce::Point<float> (0, 9), o, 1, m, true));
        p->annuler();
        dessin().mouseDrag (souris (dessin(), o + juce::Point<float> (0, 19), o, 1, m, true));
        dessin().mouseUp (souris (dessin(), o, o, 1, m, true));
        p->retablir();
        e.actualiser();
    }
    e.keyPressed (juce::KeyPress ('a', juce::ModifierKeys::ctrlModifier, 0));
    p->annuler();
    e.actualiser();
    geste (dessin(), ici (0), ici (0) + juce::Point<float> (0, 9));
    verifie (pts().size() < 40, "interface : etat remplace pendant un geste ou une selection");
    const auto formes = x.menuFormes (uid), lier = x.menuLier (uid, vol), lane = x.menuLane (uid);
    p->changer ([] (Etat& z) { for (auto& l : z.lanes) l.uid += 50; });
    for (const auto* q : { &formes, &lier, &lane })
        for (juce::PopupMenu::MenuItemIterator it (*q); it.next();)
            if (it.getItem().action != nullptr && it.getItem().text != "Renommer")
                it.getItem().action();
    p->annuler();
    p->vue.rang = uid;
    e.actualiser();
    verifie (p->etat().lane (uid) != nullptr, "interface : menu d'une lane disparue");

    // tous les ecrans de tous les presets se construisent et se dessinent, a la plus petite et a la plus grande taille
    bool dansLaBarre = true;
    for (int k = 0; k < nomsPresets().size(); ++k)
    {
        p->changer ([k] (Etat& z) { z = preset (k); for (auto& l : z.lanes) l.ouverte = true; z.master.ouverte = true; for (auto& m : z.maitresses) m.ouverte = true; });
        ed->setSize (k % 2 == 0 ? 1110 : 2400, k % 2 == 0 ? 640 : 1600);
        std::vector<int> rangs { uidMaster };
        p->etat().chaque ([&] (const Lane& l) { rangs.push_back (l.uid); });
        for (int i = 0; i < (int) p->etat().maitresses.size(); ++i)
            rangs.push_back (vue::Contexte::rangMaitresse (i));
        for (int r : rangs)
            for (int o = 0; o < 3; ++o)
                for (int mo : { -1, (int) fxDelai, (int) fxReverb })
                {
                    if (mo >= 0 && o != 1)
                        continue;
                    p->vue.rang = r;
                    p->vue.onglet = o;
                    p->vue.module = mo;
                    e.actualiser();
                    e.createComponentSnapshot (e.getLocalBounds(), true, .5f);
                }
        for (auto* q : e.getChildren())
            if (q->isVisible() && q->getY() < 90 && dynamic_cast<juce::Button*> (q) != nullptr)
            {
                dansLaBarre = dansLaBarre && q->getWidth() >= 24;
                for (auto* z : e.getChildren())
                    if (z != q && z->isVisible() && z->getY() < 80 && z->getHeight() < 40)
                        dansLaBarre = dansLaBarre && ! z->getBounds().intersects (q->getBounds());
            }
    }
    verifie (dansLaBarre, "interface : tous les boutons de la barre tiennent");
}

// ---------------------------------------------------------------- clics : la vraie souris, de la fenetre jusqu'au bouton
struct Souris
{
    explicit Souris (juce::Component& c) : racine (c) {}
    void evt (juce::Point<float> a, int touches)
    {
        temps += 40;
        juce::ModifierKeys::currentModifiers = juce::ModifierKeys (touches); // ce que fait la fenetre du systeme
        racine.getPeer()->handleMouseEvent (juce::MouseInputSource::InputSourceType::mouse, a, juce::ModifierKeys (touches), 0, 0, temps);
    }
    /** Un clic complet au milieu de x. Faux si autre chose le recouvre ou s'il est hors de l'ecran. */
    bool clic (juce::Component& x, int touches = 0, int bouton = juce::ModifierKeys::leftButtonModifier)
    {
        const auto a = racine.getLocalPoint (&x, x.getLocalBounds().toFloat().getCentre());
        auto* sous = racine.getComponentAt (a.toInt());
        if (sous == nullptr || ! (sous == &x || x.isParentOf (sous)))
            return false;
        evt (a, touches);
        temps += 1000; // jamais un double-clic
        evt (a, touches | bouton);
        evt (a, touches);
        return true;
    }
    void glisser (juce::Point<float> a, juce::Point<float> b, int touches = 0)
    {
        evt (a, touches);
        temps += 1000;
        evt (a, touches | juce::ModifierKeys::leftButtonModifier);
        for (int i = 1; i <= 12; ++i)
            evt (a + (b - a) * ((float) i / 12), touches | juce::ModifierKeys::leftButtonModifier);
        evt (b, touches);
    }
    juce::Component& racine;
    juce::int64 temps = 1000000;
};
template <typename T> void trouver (juce::Component& c, std::vector<T*>& o)
{
    for (auto* x : c.getChildren())
        if (x->isVisible())
        {
            if (auto* t = dynamic_cast<T*> (x))
                o.push_back (t);
            trouver (*x, o);
        }
}

void clics()
{
    auto p = std::make_unique<PluginProcessor>();
    p->setPlayConfigDetails (0, 2, 48000, 480);
    p->prepareToPlay (48000, 480);
    p->editorWidth = 2400;
    p->editorHeight = 1500;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto& e = static_cast<PluginEditor&> (*ed);
    e.addToDesktop (0);
    e.setTopLeftPosition (0, 0);
    e.setVisible (true);
    Souris s (e);
    p->changer ([] (Etat& z) { z = preset (0); });
    // chaque petit bouton : un clic change l'etat, un second le remet
    int essayes = 0, muets = 0;
    juce::StringArray rates_;
    for (const int rang : { 1, uidMaster })
        for (const int onglet : { 0, 1, 2 })
        {
            if (rang == uidMaster && onglet == 0)
                continue;
            p->vue.rang = rang;
            p->vue.onglet = onglet;
            p->vue.module = -1;
            e.actualiser();
            for (size_t i = 0;; ++i)
            {
                std::vector<vue::Discret*> b;
                trouver (e, b);
                if (i >= b.size())
                    break;
                if (b[i]->getName() == "Actions" || b[i]->getName() == "Automation")
                    continue; // un menu, une courbe : pas un aller-retour
                const auto nom = b[i]->getName() + " / " + b[i]->getTooltip();
                const auto a = versArbre (p->etat()).toXmlString();
                if (! s.clic (*b[i]))
                    continue;
                e.actualiser();
                const auto un = versArbre (p->etat()).toXmlString();
                b.clear();
                trouver (e, b);
                if (i < b.size())
                    s.clic (*b[i]);
                e.actualiser();
                ++essayes;
                if (a == un || versArbre (p->etat()).toXmlString().replace (" *\"", "\"") != a.replace (" *\"", "\""))
                {
                    ++muets;
                    rates_.addIfNotAlreadyThere (nom);
                }
            }
        }
    verifie (essayes > 60 && muets == 0, "clics : " + juce::String (essayes) + " boutons on/off, cadenas et fleches repondent" + (muets > 0 ? " SAUF " + rates_.joinIntoString (" ; ") : juce::String()));

    p->changer ([] (Etat& z) { z = preset (0); });
    p->vue.rang = 1;
    e.actualiser();
    const int uid = p->etat().lanes[0].uid;
    { // Alt + molette : cette lane seulement
        auto& d = e.lanes().rangee (uid)->dessin;
        const int h0 = e.lanes().rangee (uid)->getHeight(), h1 = e.lanes().rangee (uidMaster)->getHeight();
        juce::MouseWheelDetails m { 0, .25f, false, false, false };
        s.evt (e.getLocalPoint (&d, juce::Point<float> (300, 60)), juce::ModifierKeys::altModifier);
        e.getPeer()->handleMouseWheel (juce::MouseInputSource::InputSourceType::mouse, e.getLocalPoint (&d, juce::Point<float> (300, 60)), s.temps, m);
        verifie (e.lanes().rangee (uid)->getHeight() == h0 + 40 && e.lanes().rangee (uidMaster)->getHeight() == h1, "Alt + molette : la hauteur d'une seule lane (" + juce::String (h0) + " puis " + juce::String (e.lanes().rangee (uid)->getHeight()) + ")");
        Etat lu;
        depuisArbre (versArbre (p->etat()), lu);
        verifie (lu.lanes[0].hauteur == hauteurNormale + 40, "hauteur gardee dans le projet");
        // l'etat est remplace, memes lanes, autre hauteur : l'ecran suit
        p->changer ([] (Etat& z) { z.lanes[0].hauteur = hauteurNormale; });
        e.actualiser();
        verifie (e.lanes().rangee (uid)->getHeight() == h0, "hauteur changee ailleurs : l'ecran suit");
        // molette pendant un geste : ni hauteur, ni historique
        p->changer ([] (Etat& z) { z.lanes[0].v[pan] = .4f; });
        p->modifier ([] (Etat& z) { z.lanes[0].v[pan] = .7f; });
        auto& d2 = e.lanes().rangee (uid)->dessin;
        const auto a = e.getLocalPoint (&d2, juce::Point<float> (300, 60));
        s.evt (a, juce::ModifierKeys::altModifier);
        s.evt (a, juce::ModifierKeys::altModifier | juce::ModifierKeys::leftButtonModifier);
        e.getPeer()->handleMouseWheel (juce::MouseInputSource::InputSourceType::mouse, a, s.temps, m);
        const bool fixe = p->etat().lanes[0].hauteur == hauteurNormale;
        p->valider();
        p->annuler();
        verifie (fixe && juce::exactlyEqual (p->etat().lanes[0].v[pan], .4f), "molette pendant un geste : ignoree, annuler recule d'un seul pas");
        s.evt (a, 0);
        // changer une hauteur puis annuler : un clic sans effet garde Retablir
        p->changer ([] (Etat& z) { z.lanes[0].v[pan] = .8f; });
        p->montrer ([] (Etat& z) { z.lanes[0].hauteur = 300; });
        p->annuler();
        p->valider();
        verifie (p->peutRetablir() && p->etat().lanes[0].hauteur == 300, "hauteur, annuler, clic : Retablir reste possible");
        p->changer ([] (Etat& z) { z = preset (0); });
        e.actualiser();
    }
    { // Alt : le point ne colle pas a la grille
        p->vue.grille = 1;
        auto pas = [&] (int touche)
        {
            p->changer ([] (Etat& z) { z.lanes[0].courbes[vol] = { { -1, .2f, 0 }, { .3f, .5f, 0 }, { 1, .2f, 0 } }; z.lanes[0].act = vol; });
            e.actualiser();
            auto& d = e.lanes().rangee (uid)->dessin;
            const auto o = juce::Point<float> ((float) uDe (p->etat().centre, .3f) * (float) d.getWidth(), (float) d.getHeight() - 8 - .5f * (float) (d.getHeight() - 16));
            s.glisser (e.getLocalPoint (&d, o), e.getLocalPoint (&d, o + juce::Point<float> (60, 0)), touche);
            const double mes = (uDe (p->etat().centre, p->etat().lanes[0].courbes[vol][1].p) - p->etat().centre) * p->etat().mesures;
            return std::abs (mes - std::round (mes));
        };
        const double avec = pas (0), sans = pas (juce::ModifierKeys::altModifier);
        verifie (avec < 1e-3 && sans > .02, "Alt : le point quitte la grille (" + juce::String (avec, 4) + ", " + juce::String (sans, 4) + ")");
        p->vue.grille = .25f;
    }
    { // deux clics, ou un double-clic, au meme endroit : un seul point, meme si la grille l'a pose plus loin
        int faux = 0;
        for (const int x : { 560, 600, 640, 700, 900 })
            for (const bool vite : { false, true })
                for (const int y : { 30, -1 }) // -1 : sur le trait
                {
                    p->changer ([] (Etat& z) { z.lanes[0].courbes[vol] = { { -1, .1f, 0 }, { 0, .9f, 0 }, { 1, .1f, 0 } }; z.lanes[0].act = vol; });
                    e.actualiser();
                    auto& d = e.lanes().rangee (uid)->dessin;
                    const auto& q = p->etat().lanes[0].courbes[vol];
                    const float yy = y > 0 ? (float) y : (float) d.getHeight() - 8 - lire (q, pDe (p->etat().centre, (double) x / d.getWidth())) * (float) (d.getHeight() - 16);
                    const auto a = e.getLocalPoint (&d, juce::Point<float> ((float) x, yy));
                    s.temps += 3000;
                    for (int i = 0; i < 2; ++i)
                    {
                        s.temps += vite ? 0 : 3000;
                        s.evt (a, 0);
                        s.evt (a, juce::ModifierKeys::leftButtonModifier);
                        s.evt (a, 0);
                    }
                    const auto& k = p->etat().lanes[0].courbes[vol];
                    bool pile = k.size() > 4 || k.size() < 3;
                    for (size_t i = 1; i < k.size(); ++i)
                        pile = pile || juce::exactlyEqual (k[i].p, k[i - 1].p);
                    faux += pile ? 1 : 0;
                }
        verifie (faux == 0, "deux clics au meme endroit : jamais deux points empiles (" + juce::String (faux) + " faux sur 20)");
    }
    { // solo et muet ensemble : le solo l'emporte
        Etat z = preset (0);
        z.lanes[0].solo = true;
        z.lanes[0].on = false;
        const auto pl = fairePlan (z, p->banque);
        verifie (pl->audible[0] && ! pl->audible[1] && ! pl->audible[2], "solo et muet : le solo l'emporte");
    }
    { // Drive du filtre : gris en Clean, vivant ailleurs
        bool ok = true;
        for (int mode = 0; mode < 3; ++mode)
        {
            p->changer ([mode] (Etat& z) { z = preset (0); z.lanes[0].fx[fxFiltre] = true; z.lanes[0].ch[chFiltre] = mode; });
            p->vue.rang = uid;
            p->vue.onglet = 1;
            p->vue.module = -1;
            e.actualiser();
            std::vector<juce::Slider*> q;
            trouver (e.panneau(), q);
            int gris = 0;
            for (auto* x : q)
                gris += x->isEnabled() ? 0 : 1;
            ok = ok && gris == (mode == filtreClean ? 1 : 0);
        }
        verifie (ok, "Drive du filtre : gris en mode Clean seulement");
    }
    { // charge : le poids du patch suit ce qu'on lui demande, et la mesure en direct vit
        Atelier at;
        Etat leger = preset (0), lourd = preset (0);
        leger.mesures = lourd.mesures = 1;
        leger.lanes.resize (1);
        while (lourd.lanes.size() < 6)
        {
            lourd.lanes.push_back (lourd.lanes[1]);
            lourd.lanes.back().uid = lourd.uidLibre();
        }
        const double a = at.calculer (*fairePlan (leger, p->banque), 48000, 120, [] { return false; })->charge, z = at.calculer (*fairePlan (lourd, p->banque), 48000, 120, [] { return false; })->charge;
        juce::AudioBuffer<float> b (2, 480);
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, 60, 1.0f), 0);
        for (int i = 0; i < 100; ++i)
        {
            p->processBlock (b, m);
            m.clear();
        }
        verifie (a > 0 && z > a && p->chargeActuelle() > 0 && std::isfinite (p->chargeActuelle()), "charge : patch leger " + juce::String (a * 100, 1) + " %, lourd " + juce::String (z * 100, 1) + " %, en direct " + juce::String (p->chargeActuelle() * 100, 1) + " %");
    }
    { // aucun random ne touche a la duree ni a la ligne centrale
        bool fixe = true;
        for (int k = 0; k < nomsPresets().size(); ++k)
        {
            p->changer ([k] (Etat& z) { z = preset (k); });
            const int me = p->etat().mesures;
            const float ce = p->etat().centre;
            for (int i = 0; i < 40; ++i)
            {
                p->changer ([&] (Etat& z)
                {
                    z = i % 4 == 0 ? varier (z, 1, (juce::uint32) i * 7919) : i % 4 == 1 ? varierAutomations (z, 1, (juce::uint32) i * 104729, -1)
                      : i % 4 == 2 ? varierSources (z, (juce::uint32) i, p->banque.tous()) : varierModule (z, z.lanes[0].uid, (Module) (i / 4 % 5), 1, (juce::uint32) i, p->banque.tous());
                });
                fixe = fixe && p->etat().mesures == me && juce::exactlyEqual (p->etat().centre, ce) && std::abs (p->getParameters()[1]->getValue() - ce) < 1e-6f
                    && juce::roundToInt (p->getParameters()[0]->getValue() * 15) + 1 == me;
            }
        }
        verifie (fixe, "randoms a fond : duree et ligne centrale fixes, chez l'hote aussi");
    }
}

// ---------------------------------------------------------------- lane audio : le son, puis les gestes
juce::File fichier (const juce::String& nom, double secondes, const std::function<float (double)>& f, double sr = 48000)
{
    const auto o = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("transi-" + nom + ".wav");
    o.deleteFile();
    juce::AudioBuffer<float> b (2, (int) (secondes * sr));
    for (int i = 0; i < b.getNumSamples(); ++i)
        for (int c = 0; c < 2; ++c)
            b.setSample (c, i, f (i / sr));
    std::unique_ptr<juce::OutputStream> flux = o.createOutputStream();
    if (auto w = juce::WavAudioFormat().createWriterFor (flux, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24)))
        w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    return o;
}
/** Debut et fin du son, en secondes. */
std::pair<double, double> etendue (const juce::AudioBuffer<float>& b, double sr, float seuil = .02f)
{
    int a = -1, z = -1;
    for (int i = 0; i < b.getNumSamples(); ++i)
        if (std::abs (b.getSample (0, i)) > seuil)
        {
            a = a < 0 ? i : a;
            z = i;
        }
    return { a / sr, z / sr };
}
double frequence (const juce::AudioBuffer<float>& b, double sr, double de, double a)
{
    int n = 0, i0 = -1, i1 = -1;
    for (int i = (int) (de * sr); i < (int) (a * sr); ++i)
        if (b.getSample (0, i - 1) < 0 && b.getSample (0, i) >= 0)
        {
            i0 = i0 < 0 ? i : i0;
            i1 = i;
            ++n;
        }
    return n > 1 ? (n - 1) * sr / (i1 - i0) : 0;
}

void audio()
{
    std::printf ("lane audio\n");
    Banque banque;
    juce::String err;
    const auto sinus = banque.charger (fichier ("sinus", 1.0, [] (double t) { return .5f * (float) std::sin (juce::MathConstants<double>::twoPi * 1000 * t); }), err);
    const auto sinus44 = banque.charger (fichier ("sinus44", 1.0, [] (double t) { return .5f * (float) std::sin (juce::MathConstants<double>::twoPi * 1000 * t); }, 44100), err);
    // un grave qui monte : chaque instant se reconnait
    const auto montee = banque.charger (fichier ("montee", 1.0, [] (double t) { return .5f * (float) std::sin (juce::MathConstants<double>::twoPi * (200 * t + 300 * t * t)); }), err);
    verifie (sinus.isNotEmpty() && montee.isNotEmpty(), "fichiers de test charges");
    auto pose = [&] (const juce::String& id, double temps, float centre = .5f)
    {
        auto e = nu (Type::audio, 2, centre);
        e.lanes[0].smp.id = id;
        e.lanes[0].smp.temps = temps;
        return e;
    };
    auto en = [] (const RenduPtr& r) { return etendue (r->son, 48000); };
    auto pres = [] (double x, double y, double d = .003) { return std::abs (x - y) < d; };
    {
        const auto r = rendre (pose (sinus, -1), banque);
        const auto [a, z] = en (r);
        verifie (pres (a, 1.5) && pres (z, 2.5), "pose un temps avant la ligne : de " + juce::String (a, 4) + " a " + juce::String (z, 4) + " s");
        const auto [c, d] = en (rendre (pose (sinus, -1, .75f), banque));
        verifie (pres (c, 2.5) && pres (d, 3.5), "la ligne centrale bouge : il garde son temps d'ecart (" + juce::String (c, 4) + ")");
        const auto [g, h] = en (rendre (pose (sinus, -1), banque, 48000, 60));
        verifie (pres (g, 3) && pres (h, 4), "deux fois plus lent : meme place en temps, meme vitesse");
        const auto [k, l] = etendue (rendre (pose (sinus, -1), banque, 96000)->son, 96000);
        verifie (pres (k, 1.5) && pres (l, 2.5), "a 96 kHz : pareil");
        const auto q = rendre (pose (sinus44, -1), banque);
        verifie (pres (frequence (q->son, 48000, 1.6, 2.4), 1000, .5), "fichier a 44,1 kHz dans un projet a 48 : juste");
        const auto [m, n] = en (rendre (pose (sinus, -5), banque));
        verifie (m < .01 && pres (n, .5), "il deborde a gauche : on entend la fin, au bon moment (" + juce::String (n, 4) + ")");
        // au repos, le son est celui du fichier
        const auto s = banque.son (sinus);
        const auto x = rendre (pose (montee, 0), banque);
        const auto f = banque.son (montee);
        double hors = 0, tout = 0, pp = 0, ps = 0;
        for (int i = 1000; i < 47000; ++i)
        {
            pp += f->audio.getSample (0, i) * x->son.getSample (0, 96000 + i);
            ps += f->audio.getSample (0, i) * f->audio.getSample (0, i);
        }
        for (int i = 1000; i < 47000; ++i)
        {
            const double v = f->audio.getSample (0, i) * pp / ps, w = x->son.getSample (0, 96000 + i);
            hors += (w - v) * (w - v);
            tout += w * w;
        }
        verifie (hors < tout * 1e-7, "sans reglage, le son est celui du fichier (ecart " + juce::String (10 * std::log10 (hors / tout + 1e-12), 0) + " dB)");
    }
    for (const double demi : { -12.0, 7.0, 12.0 })
    {
        auto e = pose (sinus, -1);
        e.lanes[0].v[pitch] = norme (pitch, (float) demi);
        const auto r = rendre (e, banque);
        const auto [a, z] = en (r);
        const double f = frequence (r->son, 48000, 1.65, 2.35), vise = 1000 * std::exp2 (demi / 12);
        verifie (pres (a, 1.5) && pres (z, 2.5, .02) && std::abs (f / vise - 1) < .01, "pitch " + juce::String (demi, 0) + " dt : " + juce::String (f, 1) + " Hz, de " + juce::String (a, 4) + " a " + juce::String (z, 4) + " s");
    }
    for (const double d : { 150.0, -400.0 })
    {
        auto e = pose (sinus, -1);
        e.lanes[0].v[au_hz] = norme (au_hz, (float) d);
        const auto r = rendre (e, banque);
        const auto [a, z] = en (r);
        const double f = frequence (r->son, 48000, 1.65, 2.35);
        // l'autre bande laterale est-elle bien effacee ? L'enveloppe d'un seul sinus est plate.
        float bas = 1, haut = 0;
        for (int i = 80000; i < 110000; i += 480)
        {
            const float m = r->son.getMagnitude (0, i, 480);
            bas = juce::jmin (bas, m);
            haut = juce::jmax (haut, m);
        }
        verifie (pres (a, 1.5) && pres (z, 2.5) && std::abs (f - 1000 - d) < 1 && bas > haut * .98f, "decalage " + juce::String (d, 0) + " Hz : " + juce::String (f, 1) + " Hz, sur place, enveloppe plate");
    }
    { // un pitch dessine ne deplace rien : l'instant du milieu reste au milieu
        auto e = pose (montee, -1);
        e.lanes[0].courbes[pitch] = { { -1, norme (pitch, -7), 0 }, { 1, norme (pitch, 7), 0 } };
        const auto r = rendre (e, banque);
        const double f = frequence (r->son, 48000, 1.96, 2.04); // a t = 0,5 s du fichier : 200 + 600 * 0,5 = 500 Hz, pitch 0 a la ligne
        verifie (std::abs (f - 500) < 20, "pitch dessine : le milieu du sample reste a sa place (" + juce::String (f, 0) + " Hz pour 500)");
    }
    { // bords, boucle, fondus, coupe, envers
        auto e = pose (sinus, 0);
        auto& s = e.lanes[0].smp;
        const double S = 1.0;
        s = tirerBloc (s, S, 120, true, .25);
        verifie (pres (s.depart, .25, 1e-9) && pres (s.temps, .5, 1e-9), "bord gauche : le son qui reste ne bouge pas");
        s = tirerBloc (s, S, 120, false, -.25);
        const auto [a, z] = en (rendre (e, banque));
        verifie (pres (a, 2.25) && pres (z, 2.75), "deux bords coupes : de " + juce::String (a, 4) + " a " + juce::String (z, 4));
        verifie (pres (tirerBloc (s, S, 120, true, -9).depart, 0, 1e-9) && pres (tirerBloc (s, S, 120, false, 9).fin, 1, 1e-9) && Bloc (tirerBloc (s, S, 120, true, 9), S).longueur > .009, "bords tires trop loin : bornes");
        bouclerBloc (s, true);
        s = tirerBloc (s, S, 120, false, .3); // 1,3 s
        const auto r = rendre (e, banque);
        const auto [b, y] = en (r);
        verifie (pres (b, 2.25) && pres (y, 3.55) && pres (Bloc (s, S).tour, .5, 1e-9), "boucle : 2,6 tours, jusqu'a " + juce::String (y, 4));
        verifie (plusGrandSaut (r->son, 110000, 165000) < .1f, "boucle : raccords sans clic (" + juce::String (plusGrandSaut (r->son, 110000, 165000), 3) + ")");
        s.fondus = { .4, .2 };
        const auto f = rendre (e, banque);
        verifie (std::abs (maxi (f->son, 48000, 2.44, 2.46) / maxi (r->son, 48000, 2.44, 2.46) - .5f) < .03f && std::abs (maxi (f->son, 48000, 3.44, 3.46) / maxi (r->son, 48000, 3.44, 3.46) - .5f) < .05f, "fondus : la moitie du niveau a mi-chemin");

        // couper en deux puis jouer les deux = l'original, sauf un cheveu a la coupe. En boucle et a l'envers aussi.
        for (int cas = 0; cas < 4; ++cas)
        {
            auto o = pose (montee, -1);
            auto& q = o.lanes[0].smp;
            if (cas & 1)
            {
                bouclerBloc (q, true);
                q = tirerBloc (q, S, 120, false, -.4);
            }
            if (cas & 2)
                retournerBloc (q);
            auto deux = o;
            RefSample g, d;
            const bool oui = couperBloc (q, S, 120, .3, g, d);
            deux.lanes.push_back (deux.lanes[0]);
            deux.lanes[1].uid = 2;
            deux.lanes[0].smp = g;
            deux.lanes[1].smp = d;
            const auto u = rendre (o, banque), v = rendre (deux, banque);
            float loin = 0;
            for (int i = 0; i < u->son.getNumSamples() && i < v->son.getNumSamples(); ++i)
                if (std::abs (i - (int) (1.8 * 48000)) > 300)
                    loin = juce::jmax (loin, std::abs (u->son.getSample (0, i) - v->son.getSample (0, i)));
            verifie (oui && loin < .004f, "coupe en deux" + juce::String (cas & 1 ? ", en boucle" : "") + (cas & 2 ? ", a l'envers" : "") + " : le meme son (ecart " + juce::String (loin, 4) + ")");
        }
        auto t = pose (montee, -1).lanes[0].smp;
        bouclerBloc (t, true);
        t = tirerBloc (tirerBloc (t, S, 120, false, -.3), S, 120, true, .2);
        auto t2 = t;
        retournerBloc (t2);
        const Bloc p1 (t, S), p2 (t2, S);
        bool miroir = pres (p1.longueur, p2.longueur, 1e-9);
        for (double x = .01; x < p1.longueur - .01; x += .037)
            miroir = miroir && pres (p1.lu (x), 1 - p2.lu (p1.longueur - x), 1e-6);
        retournerBloc (t2);
        verifie (miroir && pres (t2.phase, t.phase, 1e-9) && pres (t2.depart, t.depart, 1e-9) && ! t2.envers, "envers : le meme bloc en miroir, et retour");
    }
    { // boucle d'un fichier entier, d'un debut, d'une fin : jamais de clic, et une boucle parfaite reste intacte
        const auto parfait = banque.charger (fichier ("parfait", .5, [] (double t) { return .5f * (float) std::cos (juce::MathConstants<double>::twoPi * 100 * t); }), err);
        const auto coupe = banque.charger (fichier ("coupe", .5, [] (double t) { return .5f * (float) std::sin (juce::MathConstants<double>::twoPi * 100.5 * t); }), err);
        bool ok = true;
        juce::String pire;
        for (const auto& id : { parfait, coupe })
            for (const auto& [de, a] : { std::pair<double, double> (0, 1), { .3, 1 }, { 0, .7 } })
                for (const double demi : { 0.0, 3.0, -3.0 })
                    for (const bool envers : { false, true })
                    {
                        auto e = pose (id, -4);
                        auto& s = e.lanes[0].smp;
                        bouclerBloc (s, true);
                        s.depart = de;
                        s.fin = a;
                        s.envers = envers;
                        s.tours = 3.5 / (.5 * (a - de));
                        e.lanes[0].v[pitch] = norme (pitch, (float) demi);
                        const auto r = rendre (e, banque);
                        const float normal = plusGrandSaut (r->son, 6000, 14000), pas = plusGrandSaut (r->son, 6000, 160000);
                        float bas = 1, haut = 0;
                        for (int i = 6000; i < 158000; i += 480)
                        {
                            bas = juce::jmin (bas, r->son.getMagnitude (0, i, 480));
                            haut = juce::jmax (haut, r->son.getMagnitude (0, i, 480));
                        }
                        const bool entier = id == parfait && a - de >= 1;
                        if (pas > normal * (entier ? 1.3f : 3.5f) || (entier && bas < haut * .85f))
                        {
                            ok = false;
                            pire << " [" << (id == parfait ? "parfait " : "coupe ") << de << "-" << a << " " << demi << (envers ? " envers" : "") << " : " << juce::String (pas, 4) << "/" << juce::String (normal, 4) << ", " << juce::String (bas, 2) << "-" << juce::String (haut, 2) << "]";
                        }
                    }
        verifie (ok, "boucle d'un fichier entier ou d'un bout : 36 cas sans clic" + pire);
    }
    { // pendant le son : deplacer le bloc, couper, tempo qui glisse. Jamais de clic.
        for (int cas = 0; cas < 3; ++cas)
        {
            auto e = pose (sinus, -3);
            bouclerBloc (e.lanes[0].smp, true);
            e.lanes[0].smp.tours = 4;
            if (cas == 1)
                e.lanes[0].v[pitch] = norme (pitch, 5);
            PlanPtr plan = fairePlan (e, banque);
            auto o = direct (e, banque, 48000, 120, 3.5, { 480 }, [&] (Moteur& m, int i)
            {
                if (i == 96000)
                {
                    auto z = e;
                    if (cas < 2)
                        z.lanes[0].smp.temps -= .77;
                    else
                        z.lanes[0].smp = tirerBloc (z.lanes[0].smp, 1, 120, true, .33);
                    m.publier (fairePlan (z, banque, plan.get()));
                }
            });
            const float avant = plusGrandSaut (o, 40000, 90000), pendant = plusGrandSaut (o, 95000, 110000);
            verifie (fini (o) && avant > .01f && pendant < avant * 1.6f, "bloc change pendant le son, cas " + juce::String (cas) + " : pas de clic (" + juce::String (pendant, 3) + " contre " + juce::String (avant, 3) + ")");
        }
        auto m = std::make_unique<Moteur>();
        const auto e = pose (sinus, -3);
        m->prepare (48000, fairePlan (e, banque));
        m->note();
        juce::AudioBuffer<float> o (2, 48000 * 2);
        o.clear();
        for (int i = 0; i < o.getNumSamples(); i += 480)
            m->rendre (Directs::de (e), 120 + i / 480 * .15, o.getWritePointer (0) + i, o.getWritePointer (1) + i, 480);
        const auto [a, z] = etendue (o, 48000);
        verifie (plusGrandSaut (o, 0, o.getNumSamples()) < .075f && pres (z - a, 1, .035) && pres (frequence (o, 48000, a + .1, z - .1), 1000, 15), "tempo qui accelere : le sample garde sa vitesse, sans clic (" + juce::String (z - a, 3) + " s)");
        const auto b1 = direct (e, banque, 48000, 120, 4, { 512 }), b2 = direct (e, banque, 48000, 120, 4, { 1, 37, 1024, 16, 333 });
        verifie (pareil (b1, b2), "independant de la taille de bloc");
    }
    { // sampler : point de depart
        auto e = nu (Type::sample, 2, .5f);
        e.lanes[0].smp.id = montee;
        e.lanes[0].smp.depart = .5;
        auto r = rendre (e, banque);
        const auto [a, z] = en (r);
        verifie (a < .02 && pres (z, .5, .02) && frequence (r->son, 48000, .05, .1) > 480, "sampler : la lecture part du milieu du sample, " + juce::String (frequence (r->son, 48000, .05, .1), 0) + " Hz");
        e.lanes[0].smp.fit = 1;
        const auto [b, y] = en (rendre (e, banque));
        verifie (b < .1 && y > 3.9, "sampler en Fit : la moitie choisie remplit la fenetre");
        e.lanes[0].smp.fit = 0;
        e.lanes[0].smp.envers = true;
        r = rendre (e, banque);
        verifie (frequence (r->son, 48000, .05, .1) < 500 && frequence (r->son, 48000, .3, .4) < 380, "sampler a l'envers : part du milieu vers le debut");
    }
    { // projet : tout revient, et sample <-> audio garde la place
        auto e = pose (montee, -1.25);
        auto& s = e.lanes[0].smp;
        bouclerBloc (s, true);
        s.tours = 3.21; s.phase = .3; s.depart = .11; s.fin = .77; s.fondus = { .12, .34 }; s.envers = true;
        Etat f;
        const bool ok = depuisArbre (juce::ValueTree::fromXml (versArbre (e).toXmlString()), f);
        verifie (ok && texte (e) == texte (f) && f.lanes[0].type == Type::audio && pres (f.lanes[0].smp.temps, -1.25, 1e-9), "projet : le bloc audio revient entier");
        auto l = e.lanes[0];
        changerType (e, l, Type::sample);
        const double u = uDe (e.centre, l.smp.debut);
        changerType (e, l, Type::audio);
        verifie (pres (u, .5 - 1.25 / 8, 1e-5) && pres (l.smp.temps, -1.25, 1e-4), "audio, sample, audio : meme place");
        // un projet de la 0.1.0 avec une courbe et un LFO dans la reverb
        auto v = preset (0);
        v.lanes[0].courbes[r_pre] = v.lanes[0].courbes[r_mix] = { { -1, 0, 0 }, { 1, 1, 0 } };
        v.lanes[0].lfo[0] = { true, 1, r_wid };
        v.lanes[0].lfo[1] = { true, 1, r_dec };
        v.lanes[0].act = r_pre;
        v.lanes[0].liens[dl_age] = { 0, 0, 1 };
        Etat w;
        depuisArbre (versArbre (v), w);
        const auto& k = w.lanes[0];
        verifie (! k.automatise (r_pre) && ! k.automatise (dl_age) && k.automatise (r_mix) && ! k.lfo[0].on && k.lfo[1].on && k.act != r_pre && juce::exactlyEqual (k.v[r_pre], v.lanes[0].v[r_pre]), "ancien projet : l'interieur du delai et de la reverb perd ses courbes, pas ses valeurs");
        int n = 0;
        for (int i = 0; i < nbIds; ++i)
            n += (fxDe (i) == fxDelai || fxDe (i) == fxReverb) && automatisable (i) ? 1 : 0;
        verifie (n == 8, "delai et reverb : huit reglages automatisables");
    }
    { // les randoms
        bool zero = true;
        for (juce::uint32 i = 1; i < 100; ++i)
        {
            const auto z = varierAutomations (varier (nu (Type::audio), 1, i * 7919), 1, i * 31).lanes[0];
            zero = zero && ! z.automatise (au_hz) && std::abs (vraie (au_hz, z.v[au_hz])) < .01f;
        }
        verifie (zero, "randoms : un decalage Hz a zero y reste");
        bool intact = true, res = true, interieur = true, seule = true;
        const float maxi30 = norme (f_res, 30) + 1e-5f;
        const auto tous = banque.tous();
        for (int i = 0; i < 240; ++i)
        {
            auto e = preset (i % nomsPresets().size());
            auto& l = e.lanes[0];
            e.chaque ([] (Lane& q) { q.fx[fxFiltre] = q.fx[fxDelai] = q.fx[fxReverb] = true; q.v[f_res] = .9f; });
            if (i % 3 == 1)
                e.lanes[1].courbes[f_res] = { { -1, .2f, 0 }, { 0, .95f, 0 }, { 1, .1f, 0 } };
            if (i % 3 == 2 && ! e.maitresses.empty())
                e.lanes[1].liens[f_res] = { 0, .1f, .95f };
            changerType (e, l, Type::audio);
            l.smp.temps = -1.5;
            l.smp.fondus = { .1, .2 };
            const auto a = varier (e, 1, (juce::uint32) i * 31 + 1), b = varierAutomations (a, 1, (juce::uint32) i * 17 + 3), c = varierSources (b, (juce::uint32) i + 5, tous);
            for (const auto* z : { &b, &c })
            {
                const auto &s = z->lanes[0].smp, &t = l.smp;
                intact = intact && s.id == t.id && juce::exactlyEqual (s.temps, t.temps) && s.fondus == t.fondus && juce::exactlyEqual (s.depart, t.depart) && juce::exactlyEqual (z->lanes[0].v[au_gain], l.v[au_gain]);
                z->chaque ([&] (const Lane& q)
                {
                    res = res && q.v[f_res] <= maxi30 && (! q.liens[f_res].actif() || (q.liens[f_res].a <= maxi30 && q.liens[f_res].b <= maxi30));
                    for (const auto& o : q.courbes[f_res])
                        res = res && o.y <= maxi30;
                    for (int j = 0; j < nbIds; ++j)
                        interieur = interieur && (automatisable (j) || ! q.automatise (j));
                });
            }
            const auto d = varier (varierSources (e, 9, tous, 2), 1, 7, 2);
            for (size_t j = 0; j < e.lanes.size(); ++j)
                seule = seule && ((laneVersArbre (d.lanes[j]).isEquivalentTo (laneVersArbre (e.lanes[j]))) == (e.lanes[j].uid != 2));
            seule = seule && laneVersArbre (d.master).isEquivalentTo (laneVersArbre (e.master));
        }
        verifie (intact, "randoms : le sample audio, sa place et ses fondus ne bougent jamais");
        verifie (res, "randoms : la resonance reste sous 30 %");
        verifie (interieur, "randoms : jamais de courbe dans le delai ni la reverb");
        verifie (seule, "random d'une lane : les autres ne bougent pas");
    }
    { // LFO du master
        auto e = nu();
        const auto a = rendre (e, banque);
        e.master.lfo[0] = { true, 3, m_in };
        e.master.v[l1_spd] = norme (l1_spd, 2);
        e.master.v[l1_amt] = 1;
        const auto b = rendre (e, banque);
        // carre a 2 Hz : fort, faible, un quart de seconde chacun
        const float f1 = maxi (b->son, 48000, .1, .2), f2 = maxi (b->son, 48000, .35, .45), f3 = maxi (b->son, 48000, .6, .7);
        verifie (f1 > f2 * 4 && std::abs (f3 / f1 - 1) < .05f && f1 <= maxi (a->son, 48000, .1, .2) * 1.01f, "LFO du master : l'entree bat (" + juce::String (dB (f1), 1) + ", " + juce::String (dB (f2), 1) + " dB)");
    }
}

void gestesAudio()
{
    auto p = std::make_unique<PluginProcessor>();
    p->setPlayConfigDetails (0, 2, 48000, 480);
    p->prepareToPlay (48000, 480);
    p->editorWidth = 1600;
    p->editorHeight = 1300;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
    auto& e = static_cast<PluginEditor&> (*ed);
    e.addToDesktop (0);
    e.setTopLeftPosition (0, 0);
    e.setVisible (true);
    Souris s (e);
    const auto f = fichier ("geste", 2.0, [] (double t) { return .5f * (float) std::sin (juce::MathConstants<double>::twoPi * 220 * t); });
    auto choisir = [&] (juce::PopupMenu m, const juce::String& debut)
    {
        for (juce::PopupMenu::MenuItemIterator i (m); i.next();)
            if (i.getItem().text.startsWith (debut) && i.getItem().isEnabled && i.getItem().action)
            {
                i.getItem().action();
                e.actualiser();
                return true;
            }
        return false;
    };
    p->changer ([] (Etat& z) { z = preset (0); z.lanes.resize (2); }); // 4 mesures, 120 : 8 s
    p->vue.grille = .25f;
    e.actualiser();
    const int uid = p->etat().lanes[0].uid;
    auto lane = [&] (int u) -> const Lane& { return *p->etat().lane (u); };

    // depot
    verifie (choisir (e.menuDepot (f, uid, .25), "Sampler") && lane (uid).type == Type::sample && lane (uid).smp.id.startsWith ("perso-"), "depot sur une lane, Sampler : elle devient sampler avec ce son");
    verifie (choisir (e.menuDepot (f, 0, .25), "Audio") && p->etat().lanes.size() == 3 && p->etat().lanes[2].type == Type::audio, "depot dans le vide, Audio : une lane de plus");
    const int au = p->etat().lanes[2].uid;
    auto debut = [&] (int u) { double a = 0, b = 0; e.contexte().bords (lane (u).smp, a, b); return a; };
    auto bout = [&] (int u) { double a = 0, b = 0; e.contexte().bords (lane (u).smp, a, b); return b; };
    verifie (std::abs (debut (au) - .25) < 1e-6 && std::abs (bout (au) - .5) < 1e-6 && p->vue.rang == au, "le sample est pose la ou on l'a lache");
    verifie (! e.isInterestedInFileDrag ({ "x.txt" }) && e.isInterestedInFileDrag ({ f.getFullPathName() }), "fichiers acceptes");

    auto dessin = [&] (int u) -> vue::Courbes& { return e.lanes().rangee (u)->dessin; };
    auto pt = [&] (int u, double place, float y) { auto& d = dessin (u); return e.getLocalPoint (&d, juce::Point<float> ((float) (place * d.getWidth()), y < 0 ? (float) d.getHeight() + y : y)); };
    p->montrer ([&] (Etat& z) { z.lanes[0].ouverte = z.lanes[1].ouverte = false; });
    e.actualiser();
    s.glisser (pt (au, .35, -20), pt (au, .4756, -20));
    e.actualiser();
    verifie (std::abs (debut (au) - .375) < 1e-6 && std::abs (bout (au) - .625) < 1e-6, "glisser le bloc : cale sur la grille (" + juce::String (debut (au), 4) + ")");
    p->annuler();
    e.actualiser();
    verifie (std::abs (debut (au) - .25) < 1e-6, "annuler : il revient, d'un seul pas");
    s.glisser (pt (au, .35, -20), pt (au, .4756, -20), juce::ModifierKeys::altModifier);
    e.actualiser();
    verifie (std::abs (debut (au) - .3756) < 2e-3 && std::abs (debut (au) - .375) > 1e-5, "Alt : sans la grille");
    s.glisser (pt (au, .8, 20), pt (au, .8 - (debut (au) - .25), 20), juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier);
    e.actualiser();
    verifie (std::abs (debut (au) - .25) < 1e-6 && lane (au).courbes[vol].empty(), "Ctrl + Maj + glisser dans les courbes : le sample bouge, aucun point pose");
    s.glisser (pt (au, .25, -14), pt (au, .3125, -14));
    e.actualiser();
    s.glisser (pt (au, .5, -14), pt (au, .4375, -14));
    e.actualiser();
    verifie (std::abs (debut (au) - .3125) < 1e-6 && std::abs (bout (au) - .4375) < 1e-6 && std::abs (lane (au).smp.depart - .25) < 1e-6 && std::abs (lane (au).smp.fin - .75) < 1e-6, "les deux bords coupent (" + juce::String (lane (au).smp.depart, 3) + " a " + juce::String (lane (au).smp.fin, 3) + ")");
    {
        const float y = dessin (au).getHeight() - dessin (au).hAudio() + 2 + 13 + 4;
        s.glisser (pt (au, .3125, y), pt (au, .35, y));
        e.actualiser();
        s.glisser (pt (au, .4375, y), pt (au, .4, y));
        e.actualiser();
        verifie (std::abs (lane (au).smp.fondus[0] - .3) < .02 && std::abs (lane (au).smp.fondus[1] - .3) < .02, "les coins font les fondus (" + juce::String (lane (au).smp.fondus[0], 3) + ", " + juce::String (lane (au).smp.fondus[1], 3) + " s)");
    }
    { // au clavier
        s.evt (pt (au, .375, -20), 0);
        e.keyPressed (juce::KeyPress ('e', juce::ModifierKeys::ctrlModifier, 0));
        e.actualiser();
        const auto& z = p->etat().lanes;
        verifie (z.size() == 4 && z[3].type == Type::audio && std::abs (bout (au) - .375) < 1e-3 && std::abs (debut (z[3].uid) - .375) < 1e-3 && std::abs (bout (z[3].uid) - .4375) < 1e-3 && z[3].smp.fondus[1] > .2 && z[3].smp.fondus[0] <= 0, "Ctrl + E : coupe sous la souris, la suite dans la lane du dessous");
        e.keyPressed (juce::KeyPress ('d', juce::ModifierKeys::ctrlModifier, 0));
        e.actualiser();
        verifie (p->etat().lanes.size() == 5 && std::abs (debut (p->etat().lanes[3].uid) - .375) < 1e-3, "Ctrl + D : repete juste apres");
        verifie (choisir (e.contexte().menuBloc (au, .33), "Boucler") && lane (au).smp.boucle && choisir (e.contexte().menuBloc (au, .33), juce::String::fromUTF8 ("À l'envers")) && lane (au).smp.envers
                     && choisir (e.contexte().menuBloc (au, .33), "Enlever") && lane (au).smp.fondus[0] <= 0 && choisir (e.contexte().menuBloc (au, .33), "Reprendre") && lane (au).smp.fin >= 1 && ! lane (au).smp.boucle, "menu du bloc : boucler, envers, fondus, entier");
        while (p->etat().lanes.size() < (size_t) Etat::maxLanes)
            p->changer ([] (Etat& x) { auto n = nouvelleLane (Type::synth, x.uidLibre()); x.lanes.push_back (n); });
        e.contexte().couper (au, debut (au) + .05);
        verifie (p->etat().lanes.size() == (size_t) Etat::maxLanes, "dix lanes : couper n'en ajoute pas une onzieme");
        p->changer ([] (Etat& x) { x.lanes.resize (3); });
        e.actualiser();
    }
    { // annuler en plein geste, puis laisser l'ecran se rafraichir : le geste est mort, retablir reste possible
        const double avant = lane (au).smp.temps;
        p->changer ([&] (Etat& z) { z.lane (au)->smp.fondus = { .1, .1 }; });
        e.actualiser();
        const auto a = pt (au, debut (au) + .02, -10);
        const int bouton = juce::ModifierKeys::leftButtonModifier;
        s.evt (a, 0);
        s.temps += 1000;
        s.evt (a, bouton);
        s.evt (a + juce::Point<float> (60, 0), bouton);
        p->annuler();
        e.contexte().perime(); // ce que fait le minuteur
        s.evt (a + juce::Point<float> (90, 0), bouton);
        s.evt (a + juce::Point<float> (90, 0), 0);
        verifie (lane (au).smp.fondus[0] <= 0 && juce::exactlyEqual (lane (au).smp.temps, avant) && p->peutRetablir(), "annuler pendant un geste : le geste s'arrete, Retablir reste");
        e.actualiser();
    }
    { // sampler dans la lane : Ctrl + Maj n'importe ou
        p->changer ([&] (Etat& z) { z.lanes[0].smp.debut = -1; z.lanes[0].ouverte = true; z.lanes[2].ouverte = false; z.lanes[0].smp.fit = 0; });
        e.actualiser();
        const auto avant = lane (uid).courbes[vol];
        s.glisser (pt (uid, .1, 40), pt (uid, .35, 40), juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier);
        e.actualiser();
        verifie (std::abs (uDe (p->etat().centre, lane (uid).smp.debut) - .25) < 1e-3 && lane (uid).courbes[vol] == avant, "sampler, Ctrl + Maj : le sample se deplace (" + juce::String (uDe (p->etat().centre, lane (uid).smp.debut), 3) + ")");
    }
    auto ecranDe = [&] () -> vue::Ecran*
    {
        std::vector<vue::Ecran*> q;
        trouver (e.panneau(), q);
        return q.empty() ? nullptr : q[0];
    };
    auto sur = [&] (float x, float y) { auto* q = ecranDe(); return e.getLocalPoint (q, juce::Point<float> (x * (float) q->getWidth(), y * (float) q->getHeight())); };
    {
        p->vue.rang = uid;
        p->vue.onglet = 0;
        p->vue.module = -1;
        e.actualiser();
        s.glisser (sur (.02f, .5f), sur (.4f, .5f));
        e.actualiser();
        verifie (std::abs (lane (uid).smp.depart - .4) < .01, "panneau : le depart du sample se regle sur sa forme d'onde (" + juce::String (lane (uid).smp.depart, 3) + ")");
        p->vue.rang = au;
        e.actualiser();
        s.glisser (sur (.98f, .5f), sur (.6f, .5f));
        e.actualiser();
        verifie (std::abs (lane (au).smp.envers ? 1 - lane (au).smp.depart - .6 : lane (au).smp.fin - .6) < .01, "panneau audio : le bord droit du morceau");
        p->changer ([&] (Etat& z) { changerType (z, *z.lane (uid), Type::grain); z.lane (uid)->v[gr_pos] = .2f; });
        p->vue.rang = uid;
        e.actualiser();
        s.glisser (sur (.2f, .5f), sur (.7f, .5f));
        e.actualiser();
        verifie (std::abs (lane (uid).v[gr_pos] - .7f) < .01f, "granulaire : la tete se prend a la souris (" + juce::String (lane (uid).v[gr_pos], 3) + ")");
        p->changer ([&] (Etat& z) { z.lane (uid)->courbes[gr_pos] = { { -1, .1f, 0 }, { 1, .3f, 0 } }; });
        e.actualiser();
        s.glisser (sur (.2f, .5f), sur (.6f, .5f));
        e.actualiser();
        const auto& c = lane (uid).courbes[gr_pos];
        verifie (c.size() == 2 && c[0].y > .4f && std::abs (c[1].y - c[0].y - .2f) < 1e-4f, "granulaire : une position dessinee suit la main sans se deformer");
        // EQ de la reverb
        p->vue.module = fxReverb;
        p->vue.onglet = 1;
        e.actualiser();
        const auto avant = lane (uid).v;
        const float w = (float) ecranDe()->getWidth();
        auto xHz = [&] (float h) { return (8 + (w - 16) * std::log (h / 20) / std::log (1000.0f)) / w; };
        s.glisser (sur (xHz (80), .5f), sur (xHz (300), .5f));
        e.actualiser();
        s.glisser (sur (xHz (14000), .5f), sur (xHz (5000), .5f));
        e.actualiser();
        const float lo = vraie (r_lo, lane (uid).v[r_lo]), hi = vraie (r_hi, lane (uid).v[r_hi]);
        verifie (std::abs (lo - 300) < 25 && std::abs (hi - 5000) < 400, "EQ de la reverb : les deux bords se tirent (" + juce::String (lo, 0) + ", " + juce::String (hi, 0) + " Hz)");
        s.glisser (sur (xHz (1200), .5f), sur (xHz (2400), .5f));
        e.actualiser();
        verifie (std::abs (vraie (r_lo, lane (uid).v[r_lo]) / lo - 2) < .1f && std::abs (vraie (r_hi, lane (uid).v[r_hi]) / hi - 2) < .1f, "EQ de la reverb : la bande entiere aussi");
        p->annuler();
        p->annuler();
        p->annuler();
        verifie (juce::exactlyEqual (lane (uid).v[r_lo], avant[r_lo]) && juce::exactlyEqual (lane (uid).v[r_hi], avant[r_hi]), "trois gestes, trois annulations");
        int vagues = 0;
        for (const int m : { (int) fxReverb, (int) fxDelai })
        {
            p->vue.module = m;
            p->vue.rang = uid;
            e.actualiser();
            std::vector<vue::Discret*> b;
            trouver (e.panneau(), b);
            for (auto* x : b)
                vagues += x->getName() == "Automation" ? 1 : 0;
        }
        verifie (vagues == 8, "modules ouverts : huit boutons d'automation, pas un de plus (" + juce::String (vagues) + ")");
        p->vue.rang = uidMaster;
        p->vue.module = -1;
        p->vue.onglet = 2;
        e.actualiser();
        std::vector<vue::Potard*> q;
        trouver (e.panneau(), q);
        verifie (q.size() == 4, "master, onglet Mouvement : deux LFO");
    }
    { // plier a la molette
        p->vue.rang = uid;
        p->changer ([&] (Etat& z) { z.lane (uid)->hauteur = hauteurMin + 30; z.lane (uid)->ouverte = true; });
        e.actualiser();
        auto cran = [&] (float d, juce::uint32 attente)
        {
            juce::Thread::sleep ((int) attente);
            const auto a = pt (uid, .5, 15);
            s.evt (a, juce::ModifierKeys::altModifier);
            e.getPeer()->handleMouseWheel (juce::MouseInputSource::InputSourceType::mouse, a, s.temps, { 0, d, false, false, false });
            e.actualiser();
        };
        cran (-.25f, 0);
        const bool mini = lane (uid).hauteur == hauteurMin && lane (uid).ouverte;
        cran (-.25f, 0);
        const bool pliee = ! lane (uid).ouverte && e.lanes().rangee (uid)->getHeight() == 32;
        cran (-.25f, 0);
        const bool reste = ! lane (uid).ouverte && lane (p->etat().lanes[1].uid).hauteur == hauteurNormale;
        cran (.25f, 0);
        const bool ouverte = lane (uid).ouverte && lane (uid).hauteur == hauteurMin;
        cran (.25f, 0);
        verifie (mini && pliee && reste && ouverte && lane (uid).hauteur == hauteurMin + 40, "Alt + molette : minimum, repliee, ouverte, plus grande");
        // repliee : la lane qui monte sous la souris ne prend pas la suite du geste
        p->montrer ([&] (Etat& z) { z.lane (uid)->hauteur = hauteurMin; z.lanes[1].ouverte = true; });
        e.actualiser();
        juce::Thread::sleep (450);
        const auto a = pt (uid, .5, 60);
        for (int i = 0; i < 4; ++i)
        {
            s.evt (a, juce::ModifierKeys::altModifier);
            e.getPeer()->handleMouseWheel (juce::MouseInputSource::InputSourceType::mouse, a, s.temps, { 0, -.25f, false, false, false });
            e.actualiser();
        }
        verifie (! lane (uid).ouverte && p->etat().lanes[1].hauteur == hauteurNormale, "la meme molette ne reduit pas la lane suivante");
        p->montrer ([&] (Etat& z) { z.lane (uid)->ouverte = true; z.lane (uid)->hauteur = hauteurNormale; });
        e.actualiser();
    }
    { // crayon
        s.evt (pt (uid, .5, 30), 0);
        const auto avant = dessin (uid).getMouseCursor();
        p->vue.crayon = true;
        s.evt (pt (uid, .52, 30), 0);
        const juce::SharedResourcePointer<vue::CurseurCrayon> c;
        verifie (dessin (uid).getMouseCursor() == c->curseur && avant != c->curseur, "mode crayon : le curseur est un crayon");
        p->vue.crayon = false;
        s.evt (pt (uid, .5, 30), 0);
        verifie (dessin (uid).getMouseCursor() == avant, "retour aux points : la croix");
    }
    { // de d'une lane
        const auto avant = p->etat();
        p->vue.rang = uid;
        const bool so = choisir (e.contexte().menuDe (uid), "Source");
        const bool change = lane (uid).smp.id != avant.lane (uid)->smp.id && lane (uid).courbes == avant.lane (uid)->courbes;
        const bool rien = ! choisir (e.contexte().menuDe (au), "Source") && ! choisir (e.contexte().menuDe (uidMaster), "Source");
        const auto milieu = p->etat();
        const bool to = choisir (e.contexte().menuDe (uid), "Tout") && lane (uid).v != milieu.lane (uid)->v && lane (uid).courbes != milieu.lane (uid)->courbes;
        const bool tranquille = laneVersArbre (lane (au)).isEquivalentTo (laneVersArbre (*avant.lane (au)));
        verifie (so && change && rien && to && tranquille, "clic droit sur le de : source, tout, et rien a la source d'une lane audio");
    }
}

// ---------------------------------------------------------------- captures : l'interface dans plusieurs etats
int captures (const juce::File& dossier, float echelle)
{
    dossier.createDirectory();
    auto p = std::make_unique<PluginProcessor>();
    p->setPlayConfigDetails (0, 2, 48000, 480);
    p->prepareToPlay (48000, 480);
    std::unique_ptr<juce::AudioProcessorEditor> ed;
    auto prendre = [&] (const char* nom, const std::function<void (Etat&)>& f, int rang, int onglet, int module, int l, int h, bool jeu = false, bool aide = false)
    {
        ecran ([&]
        {
            ed = nullptr;
            p->changer (f);
            p->vue.rang = rang;
            p->vue.onglet = onglet;
            p->vue.module = module;
        });
        attendre (*p);
        ecran ([&]
        {
            p->ecoute.donner (p->atelier.dernier());
            if (jeu)
            {
                p->ecoute.jouer (0, 1, p->etat().centre * .93);
                jouer (*p, .02, false);
            }
            p->editorWidth = l;
            p->editorHeight = h;
            ed.reset (p->createEditor());
        }, 150);
        ecran ([&]
        {
            if (aide)
                ed->keyPressed (juce::KeyPress ('?', {}, '?'));
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, echelle);
            const auto o = dossier.getChildFile (juce::String (nom) + ".png");
            o.deleteFile();
            juce::FileOutputStream s (o);
            juce::PNGImageFormat().writeImageToStream (img, s);
            p->ecoute.stopper();
            jouer (*p, .02, false);
        });
    };
    auto garde = [] (Etat&) {};
    scenario ([&]
    {
        prendre ("1-source", [] (Etat& e) { e = preset (0); }, 1, 0, -1, 1280, 820);
        prendre ("2-effets", [] (Etat& e) { e.lanes[0].verrou = true; e.lanes[1].on = false; e.lanes[2].verrous.set (gr_size); }, 1, 1, -1, 1280, 820);
        prendre ("3-reverb", garde, 1, 1, fxReverb, 1280, 820);
        prendre ("4-grains", [] (Etat& e) { e = preset (5); e.lanes[0].act = gr_dens; e.maitresses[0].ouverte = true; }, 1, 0, -1, 1280, 820, true);
        prendre ("5-sample", [] (Etat& e) { e = preset (4); e.lanes[0].act = f_lp; e.lanes[0].v[sm_scan] = norme (sm_scan, 1.4f); }, 1, 0, -1, 1280, 820, true);
        prendre ("6-delai", [] (Etat& e) { e = preset (2); }, 1, 1, fxDelai, 1280, 820);
        prendre ("7-mouvement", garde, 1, 2, -1, 1110, 640);
        prendre ("8-master", [] (Etat& e) { e = preset (0); e.lanes[0].ouverte = false; e.master.ouverte = true; }, 0, 1, -1, 1600, 1000);
        prendre ("9-aide", garde, 1, 0, -1, 1280, 820, false, true);
        prendre ("10-audio", [&] (Etat& e)
        {
            e = preset (0);
            e.lanes[2].ouverte = false;
            changerType (e, e.lanes[0], Type::audio);
            e.lanes[0].smp.id = "terrain-voiture-velo-2";
            e.lanes[0].smp.temps = -2;
            e.lanes[0].smp.fondus = { .5, 1.2 };
            e.lanes[0].hauteur = 230;
        }, 1, 0, -1, 1280, 820);
        prendre ("11-master-mouvement", [] (Etat& e) { e.master.lfo[0].on = true; }, 0, 2, -1, 1280, 820);
        ecran ([&] { ed = nullptr; });
    });
    return 0;
}
} // namespace

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI init;
    const juce::String q (argc > 1 ? argv[1] : "tout");
    if (q == "rendus" && argc > 2)
        return rendus (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
    if (q == "captures" && argc > 2)
        return captures (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]), argc > 3 ? (float) std::atof (argv[3]) : 1.0f);
    if (q == "modele" || q == "tout")
        modele();
    if (q == "moteur" || q == "tout")
        moteur();
    if (q == "raccords" || q == "tout")
        raccords();
    if (q == "plugin" || q == "tout")
        plugin();
    if (q == "clics" || q == "tout")
        clics();
    if (q == "audio" || q == "tout")
    {
        audio();
        gestesAudio();
    }
    if (q == "interface" || q == "tout")
        gestes();
    std::printf (rates == 0 ? "tout passe\n" : "%d echec(s)\n", rates);
    return rates == 0 ? 0 : 1;
}
