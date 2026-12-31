// Tests propres a Droz Transi. Parties : modele (courbes, randoms, projet), moteur (son), raccords, plugin (etat,
// notes, historique), interface, clics (vraie souris), audio (lane audio et gestes de la 0.2.0).
// Un argument de plus, "rendus <dossier>", ecrit chaque preset en WAV.

#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <cstdio>
#include <cstring>
#include <set>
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
Etat parNom (const char* n) { return preset (nomsPresets().indexOf (juce::String::fromUTF8 (n))); }
/** L'etat d'essai : trois lanes, un bruit, une onde et un granulaire, une courbe maitresse. Il ne depend d'aucun preset. */
Etat essai()
{
    Etat e;
    e.preset = "Essai";
    e.mesures = 4;
    e.centre = .3125f;
    e.master = nouvelleLane (Type::master, uidMaster);
    e.maitresses.resize (1);
    e.maitresses[0].nom = "M1";
    e.maitresses[0].pts = { { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } };
    e.lanes = { nouvelleLane (Type::noise, 1), nouvelleLane (Type::synth, 2), nouvelleLane (Type::grain, 3) };
    auto regle = [] (Lane& l, std::initializer_list<std::pair<int, float>> q) { for (const auto& [id, x] : q) l.v[(size_t) id] = norme (id, x); };
    struct P { float p, x, t = 0; };
    auto courbe = [] (Lane& l, int id, std::initializer_list<P> q) { for (const auto& k : q) l.courbes[(size_t) id].push_back ({ k.p, norme (id, k.x), k.t }); };
    auto &a = e.lanes[0], &b = e.lanes[1], &g = e.lanes[2];
    for (auto& l : e.lanes)
        l.fx[fxFiltre] = l.fx[fxReverb] = true;
    a.ouverte = true;
    a.ch[chNoise] = 1;
    regle (a, { { nz_lvl, 100 }, { nz_tone, -12 }, { r_mix, 40 }, { r_dec, 4 }, { r_damp, 3200 }, { f_res, 22 }, { f_hp, 210 } });
    courbe (a, vol, { { -1, -60 }, { -.85f, -36 }, { 0, 3 }, { .12f, -9 }, { 1, -44 } });
    courbe (a, pan, { { -1, -35 }, { 0, 0 }, { 1, 30 } });
    a.liens[f_lp] = { 0, norme (f_lp, 330), norme (f_lp, 3000) };
    regle (b, { { wt_lvl, 75 }, { wt_pos, 35 }, { wt_det, 45 }, { wt_str, 25 }, { r_mix, 55 }, { r_dec, 5 }, { r_damp, 2400 }, { l1_spd, 3.5f }, { l1_amt, 14 }, { f_hp, 170 } });
    b.ch[chNote] = 52;
    b.lfo[0].on = b.lfo[0].pre = true;
    courbe (b, vol, { { -1, -60 }, { -.7f, -40 }, { 0, -8 }, { 1, -50 } });
    courbe (b, pitch, { { -1, -5, .3f }, { 0, 3, -.3f }, { 1, -7 } });
    b.liens[f_lp] = { 0, norme (f_lp, 300), norme (f_lp, 1300) };
    g.smp.id = "synth-vent";
    regle (g, { { gr_size, 180 }, { gr_dens, 40 }, { gr_spray, 20 }, { r_mix, 50 }, { r_damp, 3000 }, { f_hp, 250 } });
    courbe (g, vol, { { -1, -60 }, { -.8f, -34 }, { 0, 0 }, { 1, -48 } });
    courbe (g, gr_pos, { { -1, 10 }, { 1, 85 } });
    g.liens[f_lp] = { 0, norme (f_lp, 300), norme (f_lp, 4200) };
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
        Etat e = presetInit();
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
        auto e = essai();
        e.lanes[0].verrou = true;
        const auto a = varier (e, 1, 3), b = varierAutomations (e, 1, 3);
        verifie (laneVersArbre (a.lanes[0]).isEquivalentTo (laneVersArbre (e.lanes[0])) && laneVersArbre (b.lanes[0]).isEquivalentTo (laneVersArbre (e.lanes[0])) && a.maitresses[0].pts == e.maitresses[0].pts,
                 "cadenas de lane : rien ne bouge, sa courbe maitresse non plus");
        e = essai();
        const auto c = varierAutomations (e, .5f, 9, 2);
        verifie (laneVersArbre (c.lanes[0]).isEquivalentTo (laneVersArbre (e.lanes[0])) && ! laneVersArbre (c.lanes[1]).isEquivalentTo (laneVersArbre (e.lanes[1])) && c.maitresses[0].pts == e.maitresses[0].pts,
                 "de d'une lane : elle seule change");
    }
    {
        auto e = essai();
        const float p0 = .3f;
        const float avant = valeur (e, e.lanes[0], f_lp, p0, 0);
        retirerMaitresse (e, 0);
        verifie (e.maitresses.empty() && std::abs (valeur (e, e.lanes[0], f_lp, p0, 0) - avant) < 1e-5f && ! e.lanes[0].liens[f_lp].actif(), "courbe maitresse retiree : le reglage garde son mouvement");
        e = varierAutomations (essai(), 1, 4);
        auto& l = e.lanes[0];
        const auto v = l.v;
        l.act = f_lp;
        retirerAutomations (l);
        bool vide = true;
        for (int i = 0; i < nbIds; ++i)
            vide = vide && ! l.automatise (i) && l.tirees[(size_t) i].empty();
        verifie (vide && l.v == v && l.act == vol && e.maitresses.size() == 1 && e.lanes[1].automatise (vol), "clic droit, tout reinitialiser : la lane perd ses automations, garde ses potards ; le reste ne bouge pas");
        e = essai();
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
        const auto e = essai();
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
        auto e = nu (Type::audio, 4);
        e.lanes[0].blocs = { RefSample() };
        e.lanes[0].blocs[0].id = "texture-metal";
        e.lanes[0].blocs[0].temps = -8; // au tout debut de la fenetre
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
        e.lanes[0].blocs[0].id = "disparu";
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
    Banque banque;
    for (const bool supprimer : { true, false })
    {
        Etat e = presetInit();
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
    Etat e = essai();
    e.master.courbes[m_in] = { { -1, .2f, 0 }, { 1, .8f, 0 } };
    const auto n = varierAutomations (e, 1.0f, 5, -1);
    verifie (n.master.courbes[m_in] == e.master.courbes[m_in], "random des automations : l'entree du master est gardee");
    // un plan neuf prime sur ce que l'hote affichait
    Etat f = essai();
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
    { // historique et parametres (une lane depliee ou non reste comme a l'ecran : ce n'est pas de l'historique)
        auto contenu = [&p] { auto e = p.etat(); e.chaque ([] (Lane& l) { l.ouverte = false; }); return texte (e); };
        const auto a = contenu();
        p.changer ([] (Etat& e) { e.chaque ([] (Lane& l) { retirerAutomations (l); }); });
        const auto b = contenu();
        p.changer ([] (Etat& e) { e = parNom ("Downfall"); });
        verifie (std::abs (p.getParameters()[1]->getValue() - .0625f) < 1e-5f, "charger un preset pousse les parametres de l'hote");
        p.annuler();
        const bool un = contenu() == b;
        p.annuler();
        verifie (un && contenu() == a && ! p.peutAnnuler(), "annuler deux fois, dont la remise a zero des automations");
        p.retablir();
        verifie (contenu() == b, "retablir");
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
        p.changer ([] (Etat& e) { e = essai(); });
        const bool net = p.etat().preset == "Essai";
        p.changer ([] (Etat& e) { e.lanes[0].v[pan] = .3f; });
        verifie (p.etat().preset == "Essai *", "preset retouche : marque, on peut le rechoisir");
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
        p.changer ([&id] (Etat& e) { changerType (e.lanes[0], Type::audio); e.lanes[0].blocs = { RefSample(), RefSample() }; e.lanes[0].blocs[0].num = 1; e.lanes[0].blocs[1].num = 2; e.lanes[0].blocs[1].temps = 9; e.lanes[0].blocs[1].id = id; });
        juce::MemoryBlock m;
        p.getStateInformation (m);
        PluginProcessor q;
        q.setStateInformation (m.getData(), (int) m.getSize());
        const auto x = p.banque.son (id), y = q.banque.son (id);
        verifie (id.isNotEmpty() && x != nullptr && y != nullptr && x->longueur() == y->longueur() && std::abs (x->audio.getSample (1, 777) - y->audio.getSample (1, 777)) < 1e-5f, "sample charge, garde dans le projet");
        verifie (p.banque.charger (juce::File::getCurrentWorkingDirectory().getChildFile ("absent.wav"), erreur).isEmpty() && erreur.isNotEmpty(), "fichier illisible : un message, pas de plantage");
    }
    { // rendu de fond et ecoute
        p.changer ([] (Etat& e) { e = essai(); });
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

int rendus (const juce::File& dossier, int part = 0, int parts = 1)
{
    dossier.createDirectory();
    Banque b;
    Atelier a;
    for (int i = part; i < nomsPresets().size(); i += parts)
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
    p->changer ([] (Etat& z) { z = essai(); });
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
    p->changer ([] (Etat& z) { z = essai(); auto& c = z.lanes[0].courbes[vol]; c.clear(); for (int i = 0; i < 40; ++i) c.push_back ({ -1 + (float) i / 20, i % 2 ? .3f : .6f, 0 }); });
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
        ed->setSize (k % 2 == 0 ? PluginEditor::largeurMin : 2400, k % 2 == 0 ? 640 : 1600);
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
                if (q->getWidth() < 24)
                    std::printf ("         trop etroit : %s\n", q->getBounds().toString().toRawUTF8());
                dansLaBarre = dansLaBarre && q->getWidth() >= 24;
                for (auto* z : e.getChildren())
                    if (z != q && z->isVisible() && z->getY() < 80 && z->getHeight() < 40)
                        if (z->getBounds().intersects (q->getBounds()))
                        {
                            dansLaBarre = false;
                            std::printf ("         %s sur %s\n", q->getBounds().toString().toRawUTF8(), z->getBounds().toString().toRawUTF8());
                        }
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
    p->changer ([] (Etat& z) { z = essai(); z.preset = {}; }); // sans nom : il prendrait la marque des retouches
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
                const auto nom = b[i]->getName() + " / " + b[i]->getTooltip() + " (lane " + juce::String (rang) + ", onglet " + juce::String (onglet) + ", " + b[i]->getScreenBounds().toString() + ")";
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

    p->changer ([] (Etat& z) { z = essai(); });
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
        p->changer ([] (Etat& z) { z = essai(); });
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
        Etat z = essai();
        z.lanes[0].solo = true;
        z.lanes[0].on = false;
        const auto pl = fairePlan (z, p->banque);
        verifie (pl->audible[0] && ! pl->audible[1] && ! pl->audible[2], "solo et muet : le solo l'emporte");
    }
    { // Drive du filtre : gris en Clean, vivant ailleurs
        bool ok = true;
        for (int mode = 0; mode < 3; ++mode)
        {
            p->changer ([mode] (Etat& z) { z = essai(); z.lanes[0].fx[fxFiltre] = true; z.lanes[0].ch[chFiltre] = mode; });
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
        Etat leger = essai(), lourd = essai();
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
        RefSample b;
        b.id = id;
        b.num = 1;
        b.temps = temps;
        e.lanes[0].blocs = { b };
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
        auto& s = e.lanes[0].blocs[0];
        const double S = 1.0;
        s = tirerBloc (s, S, 120, true, .25);
        verifie (pres (s.depart, .25, 1e-9) && pres (s.temps, .5, 1e-9), "bord gauche : le son qui reste ne bouge pas");
        s = tirerBloc (s, S, 120, false, -.25);
        const auto [a, z] = en (rendre (e, banque));
        verifie (pres (a, 2.25) && pres (z, 2.75), "deux bords coupes : de " + juce::String (a, 4) + " a " + juce::String (z, 4));
        verifie (pres (tirerBloc (s, S, 120, true, -9).depart, 0, 1e-9) && pres (tirerBloc (s, S, 120, false, 9).fin, 1, 1e-9) && Bloc (tirerBloc (s, S, 120, true, 9), S, 120).longueur > .009, "bords tires trop loin : bornes");
        bouclerBloc (s, true);
        s = tirerBloc (s, S, 120, false, .3); // 1,3 s
        const auto r = rendre (e, banque);
        const auto [b, y] = en (r);
        verifie (pres (b, 2.25) && pres (y, 3.55) && pres (Bloc (s, S, 120).tour, .5, 1e-9), "boucle : 2,6 tours, jusqu'a " + juce::String (y, 4));
        verifie (plusGrandSaut (r->son, 110000, 165000) < .1f, "boucle : raccords sans clic (" + juce::String (plusGrandSaut (r->son, 110000, 165000), 3) + ")");
        s.fondus = { .4, .2 };
        const auto f = rendre (e, banque);
        verifie (std::abs (maxi (f->son, 48000, 2.44, 2.46) / maxi (r->son, 48000, 2.44, 2.46) - .5f) < .03f && std::abs (maxi (f->son, 48000, 3.44, 3.46) / maxi (r->son, 48000, 3.44, 3.46) - .5f) < .05f, "fondus : la moitie du niveau a mi-chemin");

        // couper en deux puis jouer les deux = l'original, sauf un cheveu a la coupe. En boucle et a l'envers aussi.
        for (int cas = 0; cas < 4; ++cas)
        {
            auto o = pose (montee, -1);
            auto& q = o.lanes[0].blocs[0];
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
            d.num = 2;
            deux.lanes[0].blocs = { g, d };
            const auto u = rendre (o, banque), v = rendre (deux, banque);
            float loin = 0;
            for (int i = 0; i < u->son.getNumSamples() && i < v->son.getNumSamples(); ++i)
                if (std::abs (i - (int) (1.8 * 48000)) > 300)
                    loin = juce::jmax (loin, std::abs (u->son.getSample (0, i) - v->son.getSample (0, i)));
            verifie (oui && loin < .004f, "coupe en deux" + juce::String (cas & 1 ? ", en boucle" : "") + (cas & 2 ? ", a l'envers" : "") + " : le meme son (ecart " + juce::String (loin, 4) + ")");
        }
        auto t = pose (montee, -1).lanes[0].blocs[0];
        bouclerBloc (t, true);
        t = tirerBloc (tirerBloc (t, S, 120, false, -.3), S, 120, true, .2);
        auto t2 = t;
        retournerBloc (t2);
        const Bloc p1 (t, S, 120), p2 (t2, S, 120);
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
                        auto& s = e.lanes[0].blocs[0];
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
            bouclerBloc (e.lanes[0].blocs[0], true);
            e.lanes[0].blocs[0].tours = 4;
            if (cas == 1)
                e.lanes[0].v[pitch] = norme (pitch, 5);
            PlanPtr plan = fairePlan (e, banque);
            auto o = direct (e, banque, 48000, 120, 3.5, { 480 }, [&] (Moteur& m, int i)
            {
                if (i == 96000)
                {
                    auto z = e;
                    if (cas < 2)
                        z.lanes[0].blocs[0].temps -= .77;
                    else
                        z.lanes[0].blocs[0] = tirerBloc (z.lanes[0].blocs[0], 1, 120, true, .33);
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
    { // plusieurs samples, warp, etirement, defilement, fondus courbes, fondu enchaine
        const double S = 1.0;
        const auto durees = banque.durees();
        for (const bool warp : { false, true })
        {
            auto e = pose (sinus, -1);
            auto& b = e.lanes[0].blocs[0];
            warperBloc (b, warp, 120);
            b = etirerBloc (b, S, 120, false, .5);
            const auto r = rendre (e, banque);
            const auto [a, z] = en (r);
            const double f = frequence (r->son, 48000, 1.7, 2.7);
            verifie (pres (a, 1.5, .01) && pres (z, 3.0, .02) && std::abs (f / (warp ? 1000 : 1000 / 1.5) - 1) < .01, juce::String ("etirer ") + (warp ? "avec" : "sans") + " warp : " + juce::String (f, 0) + " Hz, de " + juce::String (a, 3) + " a " + juce::String (z, 3));
            const auto l = rendre (e, banque, 48000, 60);
            const auto [c, d] = en (l);
            const double g = frequence (l->son, 48000, 3.2, 4.2);
            verifie (pres (c, 3, .01) && pres (d - c, warp ? 3 : 1.5, .03) && std::abs (g / f - 1) < .01, juce::String ("tempo divise par deux, ") + (warp ? "warp : il suit, meme hauteur" : "sans warp : il garde sa vitesse") + " (" + juce::String (d - c, 3) + " s, " + juce::String (g, 0) + " Hz)");
        }
        {
            auto b = pose (sinus, 0).lanes[0].blocs[0];
            const auto g = etirerBloc (b, S, 120, true, .5);
            verifie (pres (g.temps, 1, 1e-9) && pres (Bloc (g, S, 120).longueur, .5, 1e-9), "etirer par la gauche : la fin ne bouge pas");
            verifie (Bloc (etirerBloc (b, S, 120, false, -99), S, 120).longueur > .009 && std::isfinite (etirerBloc (b, S, 120, false, 1e9).vitesse), "etirer trop loin : borne");
            b.depart = .2; b.fin = .5;
            const auto k = defilerBloc (b, S, 120, -.1), t = defilerBloc (b, S, 120, -9);
            verifie (pres (k.depart, .3, 1e-9) && pres (k.fin, .6, 1e-9) && pres (k.temps, b.temps, 1e-9) && pres (t.fin, 1, 1e-9) && pres (t.fin - t.depart, .3, 1e-9), "defiler : le contenu glisse, le bloc reste, le fichier borne");
            RefSample entier = pose (sinus, 0).lanes[0].blocs[0];
            verifie (defilerBloc (entier, S, 120, .3) == entier, "defiler un fichier entier : rien a montrer de plus");
        }
        {
            auto e = pose (sinus, -1);
            e.lanes[0].blocs[0].fondus = { .5, 0 };
            const float droit = maxi (rendre (e, banque)->son, 48000, 1.74, 1.76);
            e.lanes[0].blocs[0].pentes[0] = .8f;
            const float a = maxi (rendre (e, banque)->son, 48000, 1.74, 1.76);
            e.lanes[0].blocs[0].pentes[0] = -.8f;
            const float b = maxi (rendre (e, banque)->son, 48000, 1.74, 1.76);
            verifie (std::abs (a - droit) > droit * .3f && std::abs (b - droit) > droit * .3f && (a - droit) * (b - droit) < 0 && pres (courbeFondu (0, .8f), 0, 1e-6) && pres (courbeFondu (1, .8f), 1, 1e-6), "fondu courbe : s'entend, dans les deux sens (" + juce::String (b, 3) + " < " + juce::String (droit, 3) + " < " + juce::String (a, 3) + ")");
        }
        { // recouvrir
            auto l = pose (sinus, 0).lanes[0]; // 0 a 2 temps
            RefSample n;
            n.id = sinus;
            n.temps = .5;
            n.fin = .5; // 1 temps
            const int num = ajouterBloc (l, n, durees, 120);
            verifie (num > 0 && l.blocs.size() == 3 && pres (l.blocs[0].fin, .25, 1e-6) && pres (l.blocs[2].temps, 1.5, 1e-6) && pres (l.blocs[2].depart, .75, 1e-6), "poser au milieu d'un autre : il garde ses deux bouts");
            n.temps = -1;
            n.fin = 1;
            n.vitesse = .25;
            (void) ajouterBloc (l, n, durees, 120);
            verifie (l.blocs.size() == 1, "poser par-dessus tout : les autres partent");
            for (int i = 0; i < 100; ++i)
            {
                RefSample q;
                q.id = sinus;
                q.temps = 10 + i * 2;
                (void) ajouterBloc (l, q, durees, 120);
            }
            bool nums = true;
            for (size_t i = 0; i < l.blocs.size(); ++i)
                for (size_t j = 0; j < i; ++j)
                    nums = nums && l.blocs[i].num != l.blocs[j].num;
            verifie ((int) l.blocs.size() == maxBlocs && nums, "64 samples au plus, chacun son numero");
        }
        { // fondu enchaine : coupe au milieu puis croise, le son reste tenu
            auto e = pose (montee, -1);
            RefSample g, d;
            const bool coupe = couperBloc (e.lanes[0].blocs[0], S, 120, .5, g, d);
            d.num = 2;
            e.lanes[0].blocs = { g, d };
            const bool oui = croiser (e.lanes[0], 2, true, .2, durees, 120);
            double a0, z0;
            const auto& bl = e.lanes[0].blocs;
            const double fin1 = bl[0].temps * .5 + Bloc (bl[0], S, 120).longueur, deb2 = bl[1].temps * .5;
            const auto r = rendre (e, banque);
            std::tie (a0, z0) = en (r);
            verifie (coupe && oui && pres (fin1 - deb2, .2, 1e-6) && pres (bl[0].fondus[1], .2, 1e-6) && pres (bl[1].fondus[0], .2, 1e-6) && pres (a0, 1.5) && pres (z0, 2.5) && plusGrandSaut (r->son, 72000, 120000) < .05f, "fondu enchaine : 0,2 s partagees, sans clic");
            auto x = bl[0];
            x.gain = -3;
            auto l = e.lanes[0];
            poserBloc (l, x, Bouge::rien, durees, 120);
            verifie (l.blocs.size() == 2 && pres (l.blocs[1].temps, bl[1].temps, 1e-9), "changer le gain d'un des deux : le fondu enchaine reste");
            auto seul = pose (montee, -1).lanes[0];
            verifie (! croiser (seul, 1, true, .2, durees, 120), "pas de voisin : pas de fondu enchaine");
        }
        { // gain, pitch et Hz du sample s'ajoutent a la lane
            auto e = pose (sinus, -1);
            const float n0 = maxi (rendre (e, banque)->son, 48000, 1.8, 2.2);
            e.lanes[0].blocs[0].gain = -6;
            e.lanes[0].blocs[0].pitch = 5;
            e.lanes[0].v[pitch] = norme (pitch, 7);
            const auto r = rendre (e, banque);
            const double f = frequence (r->son, 48000, 1.55, 2.2);
            verifie (std::abs (dB (maxi (r->son, 48000, 1.8, 2.2) / n0) + 6) < .5f && std::abs (f - 2000) < 15, "gain -6 dB et pitch 5 + 7 demi-tons : " + juce::String (f, 0) + " Hz");
            e.lanes[0].blocs[0].pitch = 0;
            e.lanes[0].v[pitch] = norme (pitch, 0);
            e.lanes[0].blocs[0].hz = 100;
            e.lanes[0].v[au_hz] = norme (au_hz, 50);
            verifie (std::abs (frequence (rendre (e, banque)->son, 48000, 1.65, 2.35) - 1150) < 3, "decalage 100 + 50 Hz");
        }
        { // pitch du sample : une bande sans warp, la duree reste avec
            auto e = pose (sinus, -1); // 1,5 a 2,5 s
            pitcherBloc (e.lanes[0].blocs[0], 12);
            auto r = rendre (e, banque);
            const auto [a, z] = en (r);
            const double f = frequence (r->son, 48000, 1.6, 1.9);
            verifie (pres (a, 1.5, .01) && pres (z, 2.0, .02) && std::abs (f - 2000) < 5, "pitch +12 sans warp : deux fois plus court, " + juce::String (f, 0) + " Hz, de " + juce::String (a, 3) + " a " + juce::String (z, 3));
            auto k = etirerBloc (e.lanes[0].blocs[0], S, 120, false, .5);
            verifie (pres (Bloc (k, S, 120).longueur, 1, 1e-9) && pres (k.vitesse, .5, 1e-9), "etirer un sample pitche : la longueur voulue");
            warperBloc (e.lanes[0].blocs[0], true, 120);
            const bool longueur = pres (Bloc (e.lanes[0].blocs[0], S, 120).longueur, .5, 1e-9);
            pitcherBloc (e.lanes[0].blocs[0], -12);
            verifie (longueur && pres (Bloc (e.lanes[0].blocs[0], S, 120).longueur, .5, 1e-9), "warp : allumer garde la longueur, pitcher aussi");
            warperBloc (e.lanes[0].blocs[0], false, 120);
            verifie (pres (Bloc (e.lanes[0].blocs[0], S, 120).longueur, .5, 1e-9), "warp eteint : la longueur reste");
            // la lane et le Pitch general ne touchent pas a la duree
            auto g = pose (sinus, -1);
            g.lanes[0].v[pitch] = norme (pitch, 12);
            g.hauteur = 5;
            verifie (pres (en (rendre (g, banque)).second, 2.5, .02), "pitch de la lane et Pitch general : la duree ne bouge pas");
            // un projet d'avant garde son son
            auto v = pose (sinus, -1);
            v.lanes[0].blocs[0].pitch = 7;
            auto arbre = versArbre (v);
            std::function<void (juce::ValueTree)> vieillir = [&] (juce::ValueTree q) { q.removeProperty ("bande", nullptr); for (auto c : q) vieillir (c); };
            vieillir (arbre);
            Etat vieux;
            const bool lu = depuisArbre (arbre, vieux);
            const auto rv = rendre (vieux, banque);
            verifie (lu && ! vieux.lanes[0].blocs[0].bande && pres (en (rv).second, 2.5, .02) && std::abs (frequence (rv->son, 48000, 1.65, 2.35) - 1000 * std::exp2 (7 / 12.0)) < 8, "projet d'avant la 0.5.0 : un sample pitche garde sa duree et sa hauteur");
        }
        { // tonalite d'avant la 0.4.0 : convertie une fois, les sons tonals bougent, les autres non
            auto cle = [&] (const juce::String& id) { return banque.cleDe (id); };
            auto e = pose (sinus, -1);
            e.cle = 0;
            e.ton = 2;
            auto f = e;
            f.lanes[0].blocs[0].tonal = 1;
            convertirTon (e, cle);
            convertirTon (f, cle);
            const double sans = frequence (rendre (e, banque)->son, 48000, 1.65, 2.35), avec = frequence (rendre (f, banque)->son, 48000, 1.65, 2.35);
            convertirTon (f, cle);
            verifie (std::abs (sans - 1000) < 2 && std::abs (avec - 1000 * std::exp2 (2 / 12.0)) < 8 && f.ton == -1 && f.cle == -1 && std::abs (f.lanes[0].blocs[0].pitch - 2) < 1e-6f,
                     "ancienne tonalite do vers re : " + juce::String (avec, 0) + " Hz si le sample suivait, " + juce::String (sans, 0) + " sinon, une seule fois");
            auto y = nu();
            y.lanes[0].courbes[pitch] = { { -1, .5f, 0 }, { 1, .5f, 0 } };
            const double f0 = frequence (rendre (y, banque)->son, 48000, 1, 2);
            y.cle = 9;
            y.ton = 7;
            convertirTon (y, cle);
            verifie (std::abs (frequence (rendre (y, banque)->son, 48000, 1, 2) / f0 - std::exp2 (-2 / 12.0)) < .005, "ancienne tonalite : les synthes suivent, au plus court");
        }
        { // Pitch general : toutes les sources, et un preset enregistre le garde
            auto e = pose (sinus, -1);
            e.hauteur = 2.5f;
            const double f1 = frequence (rendre (e, banque)->son, 48000, 1.65, 2.35);
            figerHauteur (e);
            const double f2 = frequence (rendre (e, banque)->son, 48000, 1.65, 2.35);
            verifie (std::abs (f1 - 1000 * std::exp2 (2.5 / 12)) < 8 && std::abs (f1 - f2) < 1 && juce::exactlyEqual (e.hauteur, 0.0f), "Pitch +2,5 demi-tons : " + juce::String (f1, 0) + " Hz, le meme une fois passe dans la lane");
            auto y = nu();
            const double g0 = frequence (rendre (y, banque)->son, 48000, 1, 2);
            y.hauteur = -7;
            const double g1 = frequence (rendre (y, banque)->son, 48000, 1, 2);
            figerHauteur (y);
            verifie (std::abs (g1 / g0 - std::exp2 (-7 / 12.0)) < .005 && y.lanes[0].ch[chNote] == nu().lanes[0].ch[chNote] - 7 && std::abs (frequence (rendre (y, banque)->son, 48000, 1, 2) - g1) < .5, "Pitch sur un synthe : passe dans la note de base");
        }
        { // la note part du depart choisi
            auto e = essai();
            auto m0 = std::make_unique<Moteur>();
            e.depart = .3125;
            m0->prepare (48000, fairePlan (e, banque));
            m0->note();
            juce::AudioBuffer<float> o (2, 6 * 48000);
            o.clear();
            for (int i = 0; i + 512 <= o.getNumSamples(); i += 512)
                m0->rendre (Directs::de (e), 120, o.getWritePointer (0, i), o.getWritePointer (1, i), 512);
            const float debut1 = o.getMagnitude (0, 9600), total = o.getMagnitude (0, o.getNumSamples());
            auto e0 = e;
            e0.depart = 0;
            verifie (debut1 > total * .5f && fini (o) && pareil (rendre (e, banque)->son, rendre (e0, banque)->son), "depart a la ligne centrale : la note commence au plus fort (" + juce::String (dB (debut1 / total), 1) + " dB), le rendu entier ne change pas");
        }
        { // noise a soi : il tourne sans couture, a sa hauteur, et la couleur agit
            auto e = nu (Type::noise);
            e.lanes[0].perso = sinus; // une seconde, 1000 tours : la boucle tombe juste
            e.lanes[0].v[nz_lvl] = 1;
            const auto r = rendre (e, banque);
            const float plein = r->son.getMagnitude (0, 24000, 24000);
            float trou = 9;
            for (int i = 24000; i < 180000; i += 480)
                trou = juce::jmin (trou, r->son.getMagnitude (0, i, 480));
            verifie (plein > .05f && trou > plein * .68f && std::abs (frequence (r->son, 48000, 2.6, 3.4) - 1000) < 2, "noise a soi : en boucle sans trou (" + juce::String (dB (trou / plein), 1) + " dB)");
            e.lanes[0].v[pitch] = norme (pitch, 12);
            const double f = frequence (rendre (e, banque)->son, 48000, 1, 2);
            e.lanes[0].v[nz_tone] = 0;
            verifie (std::abs (f - 2000) < 5 && rendre (e, banque)->son.getMagnitude (0, 48000, 48000) < plein * .5f && sonsUtiles (e).contains (sinus), "noise a soi : le Pitch et la Couleur agissent, le son est garde dans le projet");
            e.lanes[0].perso = "perso-absent";
            verifie (rendre (e, banque)->son.getMagnitude (0, 96000) < 1e-6f, "noise introuvable : la lane se tait");
        }
        { // synthe d'avant la 0.4.0 : l'onde et le bruit se separent, le son reste
            auto e = nu();
            auto& l = e.lanes[0];
            l.mixte = true;
            l.v[nz_lvl] = .6f;
            l.v[pan] = .3f;
            l.courbes[vol] = { { -1, .2f, 0 }, { 0, .8f, 0 }, { 1, .3f, 0 } };
            l.courbes[nz_tone] = { { -1, .2f, 0 }, { 1, .5f, 0 } };
            const auto avant = rendre (e, banque);
            const auto arbre = juce::ValueTree::fromXml (versArbre (e).toXmlString());
            Etat f;
            const bool lu = depuisArbre (arbre, f);
            const auto apres = rendre (f, banque);
            float ecart = 0;
            for (int i = 0; i < avant->son.getNumSamples(); ++i)
                ecart = juce::jmax (ecart, std::abs (avant->son.getSample (0, i) - apres->son.getSample (0, i)));
            verifie (lu && f.lanes.size() == 2 && f.lanes[0].type == Type::synth && f.lanes[1].type == Type::noise && ! f.lanes[0].automatise (nz_tone) && f.lanes[1].automatise (nz_tone) && avant->son.getMagnitude (0, 96000) > .01f && ecart < 2e-4f,
                     "ancien synthe avec bruit : deux lanes, le meme son (ecart " + juce::String (dB (ecart), 0) + " dB)");
            for (int i = 2; i <= 10; ++i)
                e.lanes.push_back (nouvelleLane (Type::synth, i));
            verifie (depuisArbre (versArbre (e), f) && f.lanes.size() == 10 && f.lanes[0].mixte && depuisArbre (versArbre (f), f) && f.lanes[0].mixte && std::abs (f.lanes[0].v[nz_lvl] - .6f) < 1e-4f, "dix lanes : pas de place, elle garde son bruit");
        }
        { // LFO cale : le meme reglage devient une division
            auto e = nu();
            auto& l = e.lanes[0];
            l.lfo[0] = { true, 3, vol };
            l.ch[chLfo1Sync] = 1;
            l.v[l1_amt] = 1;
            l.v[l1_spd] = normeDivision (9); // 1/16 : 8 par seconde a 120
            auto coups = [&] (double bpm)
            {
                const auto r = rendre (e, banque, 48000, bpm);
                int n = 0;
                bool haut = false;
                for (int i = 48000; i + 240 <= 96000; i += 240)
                {
                    const float x = r->son.getMagnitude (0, i, 240);
                    const bool h = x > r->son.getMagnitude (0, 48000, 48000) * .5f;
                    n += h && ! haut ? 1 : 0;
                    haut = h;
                }
                return n;
            };
            const int a120 = coups (120), a60 = coups (60);
            verifie (divisionDe (normeDivision (9)) == 9 && juce::String (divisions()[9].nom) == "1/16" && std::abs (a120 - 8) <= 1 && std::abs (a60 - 4) <= 1, "LFO cale sur 1/16 : " + juce::String (a120) + " coups par seconde a 120, " + juce::String (a60) + " a 60");
        }
        { // 64 samples au plus, meme quand un geste en coupe un en deux
            auto e = pose (sinus, 0);
            auto& l = e.lanes[0];
            const auto modele = l.blocs[0];
            l.blocs.clear();
            const double pas = Bloc (modele, durees (modele.id), 120).longueur * 2;
            for (int i = 0; i < maxBlocs; ++i)
            {
                auto b = modele;
                b.num = i + 1;
                b.temps = i * pas;
                l.blocs.push_back (b);
            }
            for (int i = 0; i < 6; ++i)
            {
                auto b = *blocDe (l, 60 + (i % 2));
                const double sec = durees (b.id), t = (i * 5 + 2) * pas;
                b = tirerBloc (b, sec, 120, false, .2 - Bloc (b, sec, 120).longueur);
                b.temps = t + .1;
                poserBloc (l, b, Bouge::tout, durees, 120);
            }
            Etat f;
            const bool lu = depuisArbre (versArbre (e), f);
            verifie (lu && l.blocs.size() == (size_t) maxBlocs && f.lanes[0].blocs.size() == l.blocs.size(), "64 samples au plus : rien ne se perd a la relecture (" + juce::String ((int) l.blocs.size()) + ")");
            changerType (l, Type::synth);
            verifie (depuisArbre (versArbre (e), f), "relu en synthe");
            changerType (f.lanes[0], Type::audio);
            verifie (f.lanes[0].blocs.size() == (size_t) maxBlocs, "Audio, Synthe, projet rouvert, Audio : les samples reviennent");
        }
        { // pre et post
            for (const bool lfo : { false, true })
            {
                auto e = nu (Type::synth, 2, .5f);
                auto& l = e.lanes[0];
                l.fx[fxReverb] = true;
                l.v[r_mix] = .6f;
                if (lfo)
                {
                    l.lfo[0] = { true, 3, vol };
                    l.v[l1_amt] = 1;
                    l.v[l1_spd] = norme (l1_spd, 2);
                }
                else
                    l.v[passage] = 1;
                const auto post = rendre (e, banque);
                l.lfo[0].pre = l.passagePre = true;
                const auto pre = rendre (e, banque);
                l.fx[fxReverb] = false;
                const auto sec = rendre (e, banque);
                l.lfo[0].pre = l.passagePre = false;
                const auto sec2 = rendre (e, banque);
                float loin = 0;
                for (int i = 0; i < 190000; ++i)
                    loin = juce::jmax (loin, std::abs (sec->son.getSample (0, i) - sec2->son.getSample (0, i)));
                verifie (! pareil (pre->son, post->son) && fini (pre->son) && loin < .02f, juce::String (lfo ? "LFO" : "Passage") + " : pre et post different avec une reverb, pas sans effet (ecart " + juce::String (loin, 4) + ")");
            }
        }
    }
    { // projet : tout revient
        auto e = pose (montee, -1.25);
        auto& s = e.lanes[0].blocs[0];
        bouclerBloc (s, true);
        s.tours = 3.21; s.phase = .3; s.depart = .11; s.fin = .77; s.fondus = { .12, .34 }; s.pentes = { .5f, -.25f }; s.envers = s.warp = true;
        s.vitesse = .8; s.tempo = 133; s.gain = -4; s.pitch = 3.5f; s.hz = -20; s.tonal = 2;
        auto t = s;
        t.num = 7;
        t.temps = 9;
        t.bande = false;
        e.verrouPitch = true;
        e.lanes[0].verrous.set (pan);
        e.lanes[0].accord = { "synth-vent", 5 };
        verrouillerPitchs (e, true);
        e.lanes[0].blocs.push_back (t);
        e.lanes[0].couleur = 3;
        e.lanes[0].passagePre = e.lanes[0].lfo[1].pre = true;
        e.hauteur = 3.25f;
        e.depart = .25;
        e.maitresses = essai().maitresses;
        e.lanes[0].liens[f_lp] = { 0, .2f, .8f, true };
        e.lanes.push_back (nouvelleLane (Type::noise, 2));
        e.lanes[1].perso = "perso-x";
        Etat f;
        const bool ok = depuisArbre (juce::ValueTree::fromXml (versArbre (e).toXmlString()), f);
        verifie (ok && texte (e) == texte (f) && f.lanes[0].blocs == e.lanes[0].blocs && f.lanes[0].couleur == 3 && f.lanes[0].passagePre && f.lanes[0].lfo[1].pre && std::abs (f.hauteur - 3.25f) < 1e-5f && std::abs (f.depart - .25) < 1e-9 && f.lanes[0].liens[f_lp].hasard && f.lanes[1].perso == "perso-x", "projet : les samples, la teinte, pre/post, le Pitch, le depart et le noise reviennent");
    }
    { // un projet d'avant la 0.3.0 ne dit rien de pre ni post : il garde le chemin d'alors
        auto t = versArbre (essai());
        std::function<void (juce::ValueTree)> vieillir = [&] (juce::ValueTree x)
        {
            for (const char* k : { "lfoPre", "passagePre", "couleur" })
                x.removeProperty (k, nullptr);
            for (auto c : x)
                vieillir (c);
        };
        vieillir (t);
        t.removeProperty ("cle", nullptr);
        t.removeProperty ("ton", nullptr);
        Etat e;
        const bool lu = depuisArbre (t, e);
        bool pre = true;
        for (const auto& l : e.lanes)
            pre = pre && ! l.passagePre && l.lfo[0].pre == (l.lfo[0].cible == vol) && l.lfo[1].pre == (l.lfo[1].cible == vol);
        verifie (lu && pre && e.ton == -1 && pareil (rendre (e, banque)->son, rendre (essai(), banque)->son), "ancien projet : le meme son, a l'echantillon pres");
    }
    { // lanes Sample d'avant la 0.3.0 : elles deviennent Audio et sonnent a la meme place
        for (const int fit : { 0, 1, 2 })
            for (const bool envers : { false, true })
            {
                auto e = nu (Type::sample);
                e.lanes[0].smp.id = montee;
                e.lanes[0].smp.envers = envers;
                e.lanes[0].ancien = { -.5f, fit, false };
                convertirSamples (e, banque.durees());
                const auto r = rendre (e, banque);
                const auto [a, z] = en (r);
                verifie (e.lanes[0].type == Type::audio && e.lanes[0].blocs.size() == 1 && e.lanes[0].blocs[0].envers == envers && z > a && z <= 4.01 && (fit != 1 || z - a > 3.8) && (fit != 2 || pres (z, 2, .1)),
                         "ancienne lane Sample, Fit " + juce::String (fit) + (envers ? ", envers" : "") + " : Audio, de " + juce::String (a, 2) + " a " + juce::String (z, 2) + " s");
            }
    }
    {
        // un projet de la 0.1.0 avec une courbe et un LFO dans la reverb
        auto v = essai();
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
    { // lier au hasard : autant que la jauge le dit, en remplacant le tirage d'avant, sans toucher au reste
        bool compte = true, propre = true;
        for (int i = 0; i < 60; ++i)
        {
            auto e = tousDepuis (i);
            if (e.maitresses.empty())
                e.maitresses = essai().maitresses;
            e.chaque ([] (Lane& l) { l.verrou = false; for (auto& k : l.liens) if (k.hasard) k = {}; }); // un preset peut arriver avec les siens
            e.lanes[0].verrous.set (f_lp);
            e.lanes.back().verrou = e.lanes.size() > 2;
            const float a = .1f * (float) (1 + i % 15);
            const auto un = lierAuHasard (e, 0, a, (juce::uint32) i), deux = lierAuHasard (un, 0, a, (juce::uint32) i + 999);
            for (const auto* z : { &un, &deux })
            {
                int n = 0;
                z->chaque ([&] (const Lane& l)
                {
                    const auto* o = e.lane (l.uid);
                    for (int id = 0; id < nbIds; ++id)
                    {
                        const auto k = (size_t) id;
                        n += l.liens[k].hasard ? 1 : 0;
                        propre = propre && (l.liens[k].hasard ? ! o->automatise (id) && ! o->verrous[k] && ! o->verrou && sert (l, id) && ! juce::approximatelyEqual (l.liens[k].a, l.liens[k].b)
                                                              : l.liens[k] == o->liens[k]) && l.courbes[k] == o->courbes[k];
                    }
                });
                compte = compte && n >= 1 && n <= nbLiensAuHasard (a);
            }
            compte = compte && nbLiensAuHasard (a) == 1 + i % 15;
        }
        verifie (compte, "lier au hasard : un reglage par 10 %, quinze au plus, meme en relancant");
        verifie (propre, "lier au hasard : ni verrou, ni courbe, ni lien fait a la main ne bouge");
    }
    { // au-dela de 100 % : l'action se serre autour de la ligne centrale
        int proches = 0, total = 0;
        for (int i = 0; i < 300; ++i)
        {
            const auto e = varierAutomations (preset (i % nomsPresets().size()), doseMax, (juce::uint32) i * 13 + 1);
            for (const auto& l : e.lanes)
                for (const auto& c : l.courbes)
                    for (const auto& q : c)
                        if (std::abs (q.p) < .999f)
                        {
                            ++total;
                            proches += std::abs (q.p) < .3f ? 1 : 0;
                        }
        }
        verifie (proches > total * .55, "random sauvage : " + juce::String (100 * proches / juce::jmax (1, total)) + " % des points a moins d'un tiers de la ligne centrale");
    }
    { // spray : les randoms ne depassent pas 20 %
        bool ok = true;
        const float maxi = norme (gr_spray, 20) + 1e-5f;
        for (int i = 0; i < 200; ++i)
        {
            auto e = nu (Type::grain);
            const auto z = varierAutomations (varier (e, doseMax, (juce::uint32) i * 7 + 3), doseMax, (juce::uint32) i * 11 + 5).lanes[0];
            ok = ok && z.v[gr_spray] <= maxi;
            for (const auto& q : z.courbes[gr_spray])
                ok = ok && q.y <= maxi;
        }
        verifie (ok && texteDe (gr_size, defautDe (gr_size)).startsWith ("280") && std::abs (vraie (gr_dens, defautDe (gr_dens)) - 28) < .1f && std::abs (vraie (gr_spray, defautDe (gr_spray)) - 1) < .05f, "granulaire : 280 ms, 28 par seconde, spray 1 %, jamais plus de 20 % au hasard");
    }
    { // chaque preset sonne tout de suite, sans tonalite restante
        juce::String lents;
        bool propres = true;
        for (int i = 0; i < nomsPresets().size(); ++i)
        {
            const auto e = preset (i);
            propres = propres && e.ton == -1 && e.cle == -1 && juce::exactlyEqual (e.hauteur, 0.0f);
            for (const auto& l : e.lanes)
                propres = propres && ! l.mixte;
            const auto r = rendre (e, banque, 24000);
            const float seuil = r->son.getMagnitude (0, r->son.getNumSamples()) * .0178f; // -35 dB
            const int de = (int) (e.depart * r->duree * 24000); // la note part du depart du preset
            int k = de;
            while (k + 240 < r->son.getNumSamples() && r->son.getMagnitude (k, 240) < seuil)
                k += 240;
            k -= de;
            if (k > 24000 * .75)
                lents << nomsPresets()[i] << " " << juce::String (k / 24000.0, 2) << " s, ";
        }
        verifie (lents.isEmpty(), "aucun preset ne commence par du silence " + lents);
        verifie (propres && nomsPresets().size() == 61 && categoriesPresets().size() == 9, "61 presets, neuf categories");
    }
    { // verrouiller les pitchs
        const auto cle = [&] (const juce::String& id) { return banque.cleTirage (id); };
        bool fixe = true, accorde = true, bouge = false, comme = true;
        const auto tous = banque.tous();
        const std::vector<int> ids { pitch, au_hz, wt_str, wt_shift, passage, pass_w, dl_time, dl_off };
        for (int i = 0; i < 183; ++i)
        {
            auto e = preset (i % nomsPresets().size());
            e.lanes[0].verrous.set (pitch); // ferme a la main : il le reste
            auto x = e;
            verrouillerPitchs (x, true);
            const auto avant = x;
            for (int n = 0; n < 6; ++n)
            {
                x = varierSources (varierAutomations (varier (x, 1.5f, (juce::uint32) (i * 7 + n)), 1.5f, (juce::uint32) (i * 11 + n)), (juce::uint32) (i * 13 + n), tous, -1, cle);
                x = varierModule (x, x.lanes[0].uid, moduleDe (x.lanes[0].type, Module::grain) ? Module::grain : Module::onde, 1, (juce::uint32) (i + n), tous, cle);
                if (! x.maitresses.empty())
                    x = lierAuHasard (x, 0, 1.5f, (juce::uint32) (i + n));
                x.chaque ([&] (const Lane& l)
                {
                    const auto& o = *avant.lane (l.uid);
                    for (int id : ids)
                    {
                        const auto z = (size_t) id;
                        fixe = fixe && juce::exactlyEqual (l.v[z], o.v[z]) && l.courbes[z] == o.courbes[z] && l.liens[z] == o.liens[z];
                        if (l.liens[z].actif())
                            fixe = fixe && x.maitresses[(size_t) l.liens[z].m].pts == avant.maitresses[(size_t) l.liens[z].m].pts;
                    }
                    for (int j = 0; j < 2; ++j)
                        if (toucheAuPitch (l.lfo[(size_t) j].cible))
                            for (int id : { j == 0 ? l1_spd : l2_spd, j == 0 ? l1_amt : l2_amt })
                                fixe = fixe && juce::exactlyEqual (l.v[(size_t) id], o.v[(size_t) id]);
                    if (l.type == Type::grain)
                    {
                        const int k0 = cle (o.smp.id), k = cle (l.smp.id);
                        accorde = accorde && (k == -1 || k == k0);
                        bouge = bouge || l.smp.id != o.smp.id;
                    }
                });
            }
            verrouillerPitchs (x, false);
            comme = comme && ! x.verrouPitch;
            x.chaque ([&] (const Lane& l) { comme = comme && l.verrous == e.lane (l.uid)->verrous && l.verrousBouton.none(); });
        }
        verifie (fixe, "pitchs verrouilles : aucun random ne touche a la hauteur ni au temps des delais, courbes et LFO compris");
        verifie (accorde && bouge, "pitchs verrouilles : les sources changent, dans la meme tonalite ou sans tonalite");
        verifie (comme, "deverrouiller : seuls les cadenas du bouton se rouvrent");
        auto e = preset (0);
        e.lanes = { nouvelleLane (Type::grain, 1) };
        e.lanes[0].smp.id = "voix-patafora"; // do
        verrouillerPitchs (e, true);
        std::set<int> cles;
        for (juce::uint32 i = 1; i < 60; ++i)
        {
            e = varierSources (e, i, tous, -1, cle);
            cles.insert (cle (e.lanes[0].smp.id));
        }
        verifie (cles == std::set<int> { -1, 0 }, "un bruit tire en route ne fait pas oublier la tonalite");
        // projet rouvert : le son de depart, un fichier a soi, n'est plus la pour dire sa tonalite
        e.lanes[0].smp.id = "perso-a";
        const Cles avec = [&] (const juce::String& id) { return id == "perso-a" ? 0 : cle (id); }, sans = [&] (const juce::String& id) { return id == "perso-a" ? -2 : cle (id); };
        for (juce::uint32 i = 1; i < 40 && (i == 1 || cle (e.lanes[0].smp.id) != -1); ++i)
            e = varierSources (e, i, tous, -1, avec);
        const bool bruit = cle (e.lanes[0].smp.id) == -1 && depuisArbre (versArbre (e), e);
        cles.clear();
        for (juce::uint32 i = 1; i < 60; ++i)
        {
            e = varierSources (e, i, tous, -1, sans);
            cles.insert (cle (e.lanes[0].smp.id));
        }
        verifie (bruit && cles == std::set<int> { -1, 0 }, "projet rouvert : la tonalite de depart est toujours la");
    }
    { // lier au hasard quand il ne reste rien
        auto e = preset (0);
        e.maitresses = essai().maitresses;
        e.maitresses.resize (2, e.maitresses[0]);
        for (juce::uint32 i = 1; nbLibres (e, 0) > 0 && i < 40; ++i) // tout remplir
            e.chaque ([&] (Lane& l) { for (int id : reglagesDe (l.type)) if (automatisable (id) && ! l.automatise (id) && id != vol) l.liens[(size_t) id] = { 0, .2f, .7f, true }; });
        const auto s = lierAuHasard (e, 1, 1, 5), r = lierAuHasard (e, 0, 1, 6);
        verifie (nbLibres (e, 1) == 0 && versArbre (s).isEquivalentTo (versArbre (e)) && versArbre (r).isEquivalentTo (versArbre (e)), "lier au hasard, plus rien de libre : aucun lien ne bouge");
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
            if (e.lanes.size() < 2)
                e.lanes.push_back (nouvelleLane (Type::synth, 2));
            auto& l = e.lanes[0];
            e.chaque ([] (Lane& q) { q.verrou = false; q.fx[fxFiltre] = q.fx[fxDelai] = q.fx[fxReverb] = true; q.v[f_res] = .9f; });
            if (i % 3 == 1)
                e.lanes[1].courbes[f_res] = { { -1, .2f, 0 }, { 0, .95f, 0 }, { 1, .1f, 0 } };
            if (i % 3 == 2 && ! e.maitresses.empty())
                e.lanes[1].liens[f_res] = { 0, .1f, .95f };
            changerType (l, Type::audio);
            l.blocs = { RefSample(), RefSample() };
            l.blocs[0].num = 1;
            l.blocs[1].num = 2;
            l.blocs[0].temps = -1.5;
            l.blocs[0].fondus = { .1, .2 };
            l.blocs[1].temps = 6;
            const auto a = varier (e, 1.5f, (juce::uint32) i * 31 + 1), b = varierAutomations (a, 1.5f, (juce::uint32) i * 17 + 3), c = varierSources (b, (juce::uint32) i + 5, tous);
            for (const auto* z : { &b, &c })
            {
                intact = intact && z->lanes[0].blocs == l.blocs && juce::exactlyEqual (z->lanes[0].v[au_gain], l.v[au_gain]);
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
        verifie (intact, "randoms a 150 % : les samples audio ne bougent jamais");
        verifie (res, "randoms a 150 % : la resonance reste sous 30 %");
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
    p->changer ([] (Etat& z) { z = essai(); z.lanes.resize (2); }); // 4 mesures, 120 : 8 s
    p->vue.grille = .25f;
    e.actualiser();
    const int uid = p->etat().lanes[0].uid;
    auto lane = [&] (int u) -> const Lane& { return *p->etat().lane (u); };

    // depot
    const Echantillon son { {}, f, {}, {} };
    verifie (e.poser (son, uid, Type::grain, .25) && lane (uid).type == Type::grain && lane (uid).smp.id.startsWith ("perso-"), "Charger dans une lane granulaire : elle prend ce son");
    e.actualiser();
    auto lacher = [&] (int u, double place) // u = 0 : hors des lanes
    {
        auto& d = e.lanes().rangee (u > 0 ? u : uid)->dessin;
        auto q = e.getLocalPoint (&d, juce::Point<float> ((float) place * (float) d.getWidth(), 10)).toInt();
        if (u <= 0)
            q.y = 90; // sur la regle
        s.evt (q.toFloat(), 0); // plus de touche enfoncee
        e.filesDropped ({ f.getFullPathName() }, q.x, q.y);
        e.actualiser();
    };
    const auto visee = lane (uid);
    lacher (uid, .25);
    verifie (p->etat().lanes.size() == 3 && p->etat().lanes[2].type == Type::audio && lane (uid).type == Type::grain && lane (uid).smp.id == visee.smp.id, "depot sur une lane granulaire : une lane audio de plus, elle ne bouge pas");
    const int au = p->etat().lanes[2].uid;
    auto bl = [&] (size_t i) -> const RefSample& { static const RefSample rien; const auto& q = lane (au).blocs; return i < q.size() ? q[i] : rien; };
    auto debut = [&] (size_t i = 0) { double a = 0, b = 0; e.contexte().bords (bl (i), a, b); return a; };
    auto bout = [&] (size_t i = 0) { double a = 0, b = 0; e.contexte().bords (bl (i), a, b); return b; };
    auto nb = [&] { return lane (au).blocs.size(); };
    verifie (nb() == 1 && std::abs (debut() - .25) < 1e-6 && std::abs (bout() - .5) < 1e-6 && p->vue.rang == au, "le sample est pose la ou on l'a lache");
    verifie (! e.isInterestedInFileDrag ({ "x.txt" }) && e.isInterestedInFileDrag ({ f.getFullPathName() }) && e.isInterestedInFileDrag ({ "x.transi" }) && e.isInterestedInFileDrag ({ "x.transiauto" }), "fichiers acceptes");

    auto dessin = [&] (int u) -> vue::Courbes& { return e.lanes().rangee (u)->dessin; };
    auto pt = [&] (int u, double place, float y) { auto& d = dessin (u); return e.getLocalPoint (&d, juce::Point<float> ((float) (place * d.getWidth()), y < 0 ? (float) d.getHeight() + y : y)); };
    p->montrer ([&] (Etat& z) { z.lanes[0].ouverte = z.lanes[1].ouverte = false; });
    e.actualiser();
    using M = juce::ModifierKeys;
    const int ctrlMaj = M::ctrlModifier | M::shiftModifier;
    auto tire = [&] (double u0, float y0, double u1, float y1, int touches = 0) { s.glisser (pt (au, u0, y0), pt (au, u1, y1), touches); e.actualiser(); };
    constexpr float bandeau = 7, milieu = 70, haut = 20, bas = -4;
    tire (.35, bandeau, .4756, bandeau);
    verifie (std::abs (debut() - .375) < 1e-6 && std::abs (bout() - .625) < 1e-6, "le bandeau du nom deplace : cale sur la grille (" + juce::String (debut(), 4) + ")");
    p->annuler();
    e.actualiser();
    verifie (std::abs (debut() - .25) < 1e-6, "annuler : il revient, d'un seul pas");
    tire (.35, bandeau, .4756, bandeau, M::altModifier);
    verifie (std::abs (debut() - .3756) < 2e-3 && std::abs (debut() - .375) > 1e-5, "Alt : sans la grille");
    p->annuler();
    e.actualiser();
    s.evt (pt (au, .3127, milieu), 0);
    s.glisser (pt (au, .3127, milieu), pt (au, .3127, milieu));
    e.actualiser();
    verifie (std::abs (p->vue.debut - .3125) < 1e-6 && std::abs (debut() - .25) < 1e-6 && lane (au).courbes[vol].empty(), "clic dans la waveform : la tete de lecture vient la, rien d'autre");
    tire (.25, milieu, .3125, milieu);
    tire (.5, milieu, .4375, milieu);
    verifie (std::abs (debut() - .3125) < 1e-6 && std::abs (bout() - .4375) < 1e-6 && std::abs (bl (0).depart - .25) < 1e-6 && std::abs (bl (0).fin - .75) < 1e-6, "les deux bords coupent (" + juce::String (bl (0).depart, 3) + " a " + juce::String (bl (0).fin, 3) + ")");
    tire (.375, milieu, .375 - .03125, milieu, ctrlMaj);
    verifie (std::abs (debut() - .3125) < 1e-6 && std::abs (bout() - .4375) < 1e-6 && std::abs (bl (0).depart - .375) < .005 && std::abs (bl (0).fin - .875) < .005, "Ctrl + Maj + glisser : le contenu defile, le bloc reste (" + juce::String (bl (0).depart, 3) + ")");
    p->annuler();
    e.actualiser();
    { // fondus : longueur, courbe, coin du bas, etirement
        tire (.3125, haut, .35, haut);
        tire (.4375, haut, .4, haut);
        verifie (std::abs (bl (0).fondus[0] - .3) < .03 && std::abs (bl (0).fondus[1] - .3) < .03, "les coins du haut font les fondus (" + juce::String (bl (0).fondus[0], 3) + ", " + juce::String (bl (0).fondus[1], 3) + " s)");
        const float y = (15.0f + (float) dessin (au).getHeight()) / 2;
        const double mi = .3125 + bl (0).fondus[0] / 16;
        tire (mi, y, mi, y + 30, M::altModifier);
        const float pente = bl (0).pentes[0];
        verifie (std::abs (pente) > .2f && std::abs (bl (0).pentes[1]) < 1e-6f && std::abs (debut() - .3125) < 1e-6, "Alt sur la ligne du fondu : elle se courbe, seule (" + juce::String (pente, 2) + ")");
        const double finFondu = debut() * 8 + bl (0).fondus[0];
        tire (.3125 + .001, bas, .3125 + .02, bas, M::altModifier);
        verifie (debut() > .325 && std::abs (debut() * 8 + bl (0).fondus[0] - finFondu) < .01, "coin du bas : le bord avance, le haut du fondu ne bouge pas");
        p->annuler();
        p->annuler();
        e.actualiser();
        const double depart = bl (0).depart, fin = bl (0).fin;
        tire (.4375, milieu, .5, milieu, M::shiftModifier);
        verifie (std::abs (bout() - .5) < 1e-6 && std::abs (bl (0).depart - depart) < 1e-9 && std::abs (bl (0).fin - fin) < 1e-9 && std::abs (bl (0).vitesse - 2.0 / 3) < 1e-6, "Maj + bord : le meme morceau, etire (x" + juce::String (bl (0).vitesse, 3) + ")");
        p->annuler();
        e.actualiser();
    }
    { // au clavier
        e.contexte().poserTete (.375);
        e.keyPressed (juce::KeyPress ('e', M::ctrlModifier, 0));
        e.actualiser();
        verifie (p->etat().lanes.size() == 3 && nb() == 2 && std::abs (bout (0) - .375) < 1e-6 && std::abs (debut (1) - .375) < 1e-6 && std::abs (bout (1) - .4375) < 1e-6 && bl (1).fondus[1] > .2 && bl (1).fondus[0] <= 0 && p->vue.bloc == bl (1).num, "Ctrl + E : coupe a la tete de lecture, dans la meme lane");
        tire (.375 + .0003, haut, .375 - .02, haut, M::altModifier);
        verifie (nb() == 2 && bout (0) > debut (1) + .01 && bl (0).fondus[1] > .05 && bl (1).fondus[0] > .05, "coin du haut tire sur le voisin : fondu enchaine (" + juce::String ((bout (0) - debut (1)) * 8, 3) + " s)");
        p->annuler();
        e.actualiser();
        p->vue.bloc = bl (1).num;
        e.keyPressed (juce::KeyPress ('d', M::ctrlModifier, 0));
        e.actualiser();
        verifie (nb() == 3 && std::abs (debut (2) - .4375) < 1e-6 && p->etat().lanes.size() == 3, "Ctrl + D : repete juste apres, dans la meme lane");
        e.keyPressed (juce::KeyPress ('r', {}, 'r'));
        e.actualiser();
        verifie (bl (2).envers && ! bl (0).envers && ! bl (1).envers, "R : le sample choisi, et lui seul, a l'envers");
        e.keyPressed (juce::KeyPress (juce::KeyPress::deleteKey));
        e.actualiser();
        verifie (nb() == 2 && p->etat().lanes.size() == 3, "Suppr : le sample choisi part, la lane reste");
        const int n = bl (0).num;
        auto menu = [&] { return e.contexte().menuBloc (au, n, .34); };
        const bool m1 = choisir (menu(), "Boucle") && bl (0).boucle, m2 = choisir (menu(), juce::String::fromUTF8 ("À l'envers")) && bl (0).envers;
        const bool m3 = choisir (menu(), "Enlever") && bl (0).fondus[0] <= 0, m4 = choisir (menu(), "Warp") && bl (0).warp, m5 = choisir (menu(), "Couper ici") && nb() == 3;
        verifie (std::abs (bout (2) - .4375) < 1e-6, "boucler ne deborde pas sur le sample suivant");
        verifie (m1 && m2 && m3 && m4 && m5, "menu du sample : boucle, envers, fondus, warp, couper");
        p->changer ([&] (Etat& z) { auto& q = z.lane (au)->blocs; q.resize (1); q[0] = RefSample(); q[0].id = lane (uid).smp.id; q[0].num = 1; q[0].temps = (.25 - z.centre) * 16; });
        e.actualiser();
    }
    { // un sample depose sur la lane s'ajoute ; deplace sur un autre, il le coupe
        lacher (au, .625);
        verifie (nb() == 2 && std::abs (debut (1) - .625) < 1e-6 && std::abs (debut (0) - .25) < 1e-6, "depot sur une lane audio : le sample s'ajoute la (" + juce::String ((int) nb()) + ", " + juce::String (debut (1), 4) + ", " + juce::String (debut (0), 4) + ")");
        tire (.7, bandeau, .45, bandeau);
        verifie (nb() == 2 && std::abs (debut (1) - .375) < 1e-6 && std::abs (bout (0) - .375) < 1e-6, "deplace sur son voisin : il le recouvre");
        p->annuler();
        e.actualiser();
    }
    { // plus de mode : la courbe se touche sur son trait, le sample partout ailleurs
        const float yTrait = dessin (au).yPoint (lane (au).v[vol]);
        s.glisser (pt (au, .4, yTrait), pt (au, .4, yTrait));
        e.actualiser();
        const size_t pts = lane (au).courbes[vol].size();
        verifie (pts == 3 && nb() == 2, "clic sur le trait de la courbe : un point (" + juce::String ((int) pts) + ")");
        s.temps += 1000;
        const float y0 = lane (au).courbes[vol][1].y;
        tire (.4, yTrait, .4, yTrait + 30);
        verifie (lane (au).courbes[vol].size() == 3 && lane (au).courbes[vol][1].y < y0 - .1f && std::abs (debut() - .25) < 1e-6, "le point se tire, le sample ne bouge pas");
        p->changer ([&] (Etat& z) { z.lane (au)->courbes[vol].clear(); });
        e.actualiser();
        const int cmd = M::commandModifier;
        tire (.3, bandeau, .8, bandeau, cmd);
        verifie (nb() == 3 && std::abs (debut (0) - .25) < 1e-6 && std::abs (debut (2) - .75) < 1e-6 && bl (2).id == bl (0).id && p->vue.bloc == bl (2).num, "Ctrl + glisser : une copie, l'original reste");
        p->annuler();
        e.actualiser();
        tire (.3, milieu, .8, milieu, cmd);
        verifie (nb() == 3 && std::abs (debut (2) - .75) < 1e-6, "Ctrl + glisser la waveform : pareil");
        p->annuler();
        e.actualiser();
    }
    { // le panneau Source, la bibliotheque de samples et le de de la lane
        p->vue.debut = .8125;
        p->vue.rang = au;
        p->vue.bloc = bl (0).num;
        const auto id0 = bl (0).id;
        e.contexte().parcourir (au, 1);
        e.actualiser();
        const auto id1 = bl (0).id;
        e.contexte().parcourir (au, -1);
        e.actualiser();
        verifie (nb() == 2 && id1 != id0, "fleche : le sample choisi change, a la meme place");
        e.contexte().auHasard (au);
        e.actualiser();
        verifie (nb() == 2 && std::abs (debut() - .25) < 1e-6 && choisir (e.contexte().menuDe (au), "Sample au hasard"), "de de la lane, Sample au hasard");
        p->changer ([&] (Etat& z) { z.lane (au)->blocs.clear(); });
        e.contexte().remplacerSon (au, { "synth-vent", {}, {}, {} });
        e.actualiser();
        verifie (nb() == 1 && std::abs (debut() - .8125) < 1e-6, "lane vide, son choisi dans la liste : il se pose a la tete de lecture");
        p->vue.debut = 0;
        verifie (e.poser (son, au, Type::audio, 0) && nb() == 2, "Charger : un sample de plus dans la lane");
        const auto dossier = Bibliotheque::dossierSamples();
        dossier.createDirectory();
        { // un fichier illisible au milieu du dossier ne bloque pas les fleches
            const auto casse = dossier.getChildFile ("AAA.wav");
            casse.replaceWithText ("rien");
            p->banque.relireDossier();
            p->vue.bloc = bl (0).num;
            e.contexte().remplacerSon (au, { Banque::usine().back().id, {}, {}, {} });
            const auto dernier = e.contexte().sonDe (au);
            e.contexte().parcourir (au, 1);
            e.actualiser();
            verifie (e.contexte().sonDe (au) != dernier && ! e.contexte().remplacerSon (au, { {}, casse, {}, {} }), "fleche : un fichier illisible se saute");
            casse.deleteFile();
            p->banque.relireDossier();
        }
        { // depart deplace puis annule : Jouer et la note repartent du meme endroit
            p->vue.debut = .5;
            p->changer ([] (Etat& z) { z.depart = .5; });
            p->annuler();
            e.actualiser();
            verifie (juce::exactlyEqual (p->etat().depart, 0.0) && juce::exactlyEqual (p->vue.debut, 0.0), "annuler le depart : la tete de lecture revient aussi");
        }
        {
            PotardPitch q;
            q.setRange (-24, 24);
            q.setSize (80, 40);
            juce::MouseWheelDetails d;
            d.deltaX = 0;
            d.deltaY = .5f;
            d.isReversed = d.isSmooth = d.isInertial = false;
            q.mouseWheelMove (souris (q, {}, {}, 0, {}, false), d);
            const double un = q.getValue();
            q.mouseWheelMove (souris (q, {}, {}, 0, M::shiftModifier, false), d);
            verifie (std::abs (un - 1) < 1e-9 && std::abs (q.getValue() - 1.1) < 1e-9, "molette sur le Pitch : un demi-ton, un dixieme avec Maj");
        }
        f.copyFileTo (dossier.getChildFile ("A moi.wav"));
        auto& bib = e.bibliothequeSons();
        e.ouvrirSamples (true);
        bib.choisir ("Mon dossier");
        const bool vu = bib.montres.size() == 1 && bib.montres[0].nom == "A moi" && ! p->banque.cretes (bib.montres[0], true).empty();
        bib.ecouter (0);
        juce::AudioBuffer<float> o (2, 4800);
        o.clear();
        p->apercu.rendre (o.getWritePointer (0), o.getWritePointer (1), 4800, 48000);
        const bool entend = o.getMagnitude (0, 4800) > .1f && p->apercu.place() > 0;
        bib.ecouter (0);
        o.clear();
        p->apercu.rendre (o.getWritePointer (0), o.getWritePointer (1), 4800, 48000);
        verifie (vu && entend && p->apercu.place() < 0, "bibliotheque de samples : son dossier, la waveform, un clic fait entendre, un autre arrete");
        verifie (e.poser (bib.montres[0], 0, Type::noise, 0) && p->etat().lanes.back().type == Type::noise && p->etat().lanes.back().perso.startsWith ("perso-"), "une lane noise de plus, avec un sample : une lane avec son propre bruit");
        const int nz = p->etat().lanes.back().uid;
        const auto mien = lane (nz).perso;
        p->changer ([&] (Etat& z) { z = varierSources (z, 5, p->banque.tous(), nz); });
        verifie (lane (nz).perso == mien, "random des sources : son propre bruit reste");
        p->changer ([&] (Etat& z) { std::erase_if (z.lanes, [nz] (const Lane& l) { return l.uid == nz; }); });
        e.actualiser();
        s.glisser ({ 20, 600 }, { 20, 600 });
        e.actualiser();
        verifie (! bib.isVisible(), "un clic ailleurs ferme la bibliotheque");
        p->vue.debut = 0;
        const auto idf = lane (uid).smp.id;
        p->changer ([&] (Etat& z) { auto& q = z.lane (au)->blocs; q.resize (1); q[0] = RefSample(); q[0].id = idf; q[0].num = 1; q[0].temps = (.25 - z.centre) * 16; });
        e.actualiser();
    }
    { // 0.5.0 : bouts du bandeau, double-clic, pitch du sample, depot dans un module, choix du sample
        const auto garde = p->etat();
        const float coin = 4.0f / (float) dessin (au).getWidth();
        tire (.25 + coin, bandeau, .3125 + coin, bandeau);
        tire (.5 - coin, bandeau, .4375 - coin, bandeau);
        verifie (std::abs (debut() - .3125) < .002 && std::abs (bout() - .4375) < .002 && std::abs (bl (0).depart - .25) < .01, "bouts du bandeau : coupent comme le bord");
        p->changer ([&] (Etat& z) { z = garde; });
        p->vue.rang = uid;
        p->vue.onglet = 1;
        e.actualiser();
        auto deux = [&] (juce::Point<float> a) { s.evt (a, 0); s.temps += 1000; for (int i = 0; i < 2; ++i) { s.evt (a, M::leftButtonModifier); s.evt (a, 0); } e.actualiser(); };
        deux (pt (au, .35, bandeau));
        verifie (p->vue.rang == au && p->vue.onglet == 0 && p->vue.bloc == bl (0).num && std::abs (debut() - .25) < 1e-6, "double-clic sur un sample : sa Source en bas");
        p->vue.onglet = 2;
        e.actualiser();
        deux (pt (au, .35, milieu));
        verifie (p->vue.onglet == 0, "double-clic dans la waveform : pareil");
        std::vector<vue::PotardBloc*> pb;
        trouver (e.panneau(), pb);
        std::vector<vue::Bague*> bg;
        if (pb.size() == 3)
            trouver (*pb[1], bg);
        verifie (bg.size() == 1, "les trois potards du sample");
        if (bg.size() == 1)
        {
            const auto c0 = e.getLocalPoint (bg[0], bg[0]->getLocalBounds().toFloat().getCentre().translated (0, -8));
            s.glisser (c0, c0 + juce::Point<float> (0, -23));
            e.actualiser();
            const float v = bl (0).pitch;
            verifie (v > 1 && std::abs (v - std::round (v)) < 1e-5f && std::abs (debut() - .25) < 1e-6 && std::abs ((bout() - debut()) - .25 * std::exp2 (-v / 12.0)) < 1e-6, "potard Pitch du sample : demi-tons pleins (" + juce::String (v, 1) + "), le bloc raccourcit");
            s.glisser (c0, c0 + juce::Point<float> (0, -9), M::shiftModifier);
            e.actualiser();
            verifie (bl (0).pitch > v && bl (0).pitch < v + 1, "Maj : reglage fin (" + juce::String (bl (0).pitch, 2) + ")");
        }
        p->changer ([&] (Etat& z) { z = garde; });
        // aller et retour contre un voisin : rien ne se perd
        p->changer ([&] (Etat& z) { auto n = z.lane (au)->blocs[0]; n.num = 2; n.temps += 4; z.lane (au)->blocs.push_back (n); z.lane (au)->blocs[1].id = "voix-patafora"; });
        e.actualiser();
        const auto voisins = lane (au).blocs;
        bg.clear();
        pb.clear();
        p->vue.bloc = voisins[0].num;
        e.actualiser();
        trouver (e.panneau(), pb);
        if (pb.size() == 3)
            trouver (*pb[1], bg);
        if (bg.size() == 1)
        {
            const auto c0 = e.getLocalPoint (bg[0], bg[0]->getLocalBounds().toFloat().getCentre().translated (0, -8));
            s.evt (c0, 0);
            s.temps += 1000;
            s.evt (c0, M::leftButtonModifier);
            for (float y : { 8.0f, 30.0f, 50.0f, 20.0f })
                s.evt (c0 + juce::Point<float> (0, y), M::leftButtonModifier);
            const bool mange = lane (au).blocs[0].fin < .999 && std::abs (lane (au).blocs[1].depart) < 1e-9;
            s.evt (c0, M::leftButtonModifier);
            s.evt (c0, 0);
            e.actualiser();
            verifie (mange && lane (au).blocs.size() == 2 && std::abs (lane (au).blocs[0].fin - 1) < 1e-9 && std::abs (lane (au).blocs[1].depart) < 1e-9 && std::abs (lane (au).blocs[0].pitch) < 1e-5f, "pitcher vers le grave puis revenir : il s'arrete au voisin, puis retrouve sa fin (" + juce::String ((int) mange) + ", " + juce::String (lane (au).blocs[0].pitch, 3) + ", " + juce::String ((int) lane (au).blocs.size()) + ")");
            s.temps += 1000;
            s.evt (c0, M::leftButtonModifier);
            for (float y : { 8.0f, 30.0f, 50.0f })
                s.evt (c0 + juce::Point<float> (0, y), M::leftButtonModifier);
            s.evt (c0 + juce::Point<float> (0, 50), 0);
            const bool coupe = lane (au).blocs[0].fin < .999;
            bg[0]->setValue (0, juce::sendNotificationSync);
            e.actualiser();
            verifie (coupe && std::abs (lane (au).blocs[0].fin - 1) < 1e-9, "pitch du sample : geste fini, revenir a 0 rend la fin");
        }
        // audio vers granulaire : le sample choisi
        const auto choisi = lane (au).blocs[1];
        p->vue.rang = au;
        p->vue.bloc = choisi.num;
        p->montrer ([&] (Etat& z) { z.lane (au)->ouverte = true; });
        e.actualiser();
        std::vector<vue::Bouton*> bt;
        trouver (*e.lanes().rangee (au), bt);
        for (auto* b : bt)
            if (b->getButtonText() == nomType (Type::grain))
            {
                b->onClick();
                break;
            }
        e.actualiser();
        verifie (lane (au).type == Type::grain && lane (au).smp.id == choisi.id, "audio vers granulaire : le sample choisi");
        // lacher dans le module du bas
        const size_t lanes = p->etat().lanes.size();
        const auto bas2 = e.panneau().getBounds().getCentre();
        e.filesDropped ({ f.getFullPathName() }, bas2.x, bas2.y);
        e.actualiser();
        verifie (lane (au).type == Type::grain && lane (au).smp.id.startsWith ("perso-") && p->etat().lanes.size() == lanes, "depot dans le module granulaire : il prend ce son");
        // depuis la bibliotheque, a la souris, de bout en bout
        e.ouvrirSamples (true);
        auto& bib = e.bibliothequeSons();
        bib.choisir ("Tous");
        bib.cherche.setText ("Patafora", false);
        bib.cherche.onTextChange();
        e.actualiser();
        std::vector<vue::Discret*> croix;
        trouver (bib, croix);
        verifie (bib.montres.size() == 1 && croix.size() == 2, "recherche : sa croix apparait, a cote de celle qui ferme (" + juce::String ((int) bib.montres.size()) + ", " + juce::String ((int) croix.size()) + ")");
        std::vector<vue::Lignes*> li;
        trouver (bib, li);
        if (li.size() == 2)
        {
            // un seul glisser a la souris par passage : JUCE ne finit le sien qu'une fois la boucle de messages revenue
            e.ouvrirSamples (true);
            s.glisser (e.getLocalPoint (li[1], juce::Point<float> (40, 15)), pt (uid, .5, 10));
            e.actualiser();
            verifie (p->etat().lanes.size() == lanes + 1 && p->etat().lanes.back().type == Type::audio && lane (uid).smp.id == visee.smp.id, "glisser de la bibliotheque sur une lane granulaire : une lane audio de plus");
            bib.effacer (false);
            p->vue.rang = au;
            e.actualiser();
            const juce::DragAndDropTarget::SourceDetails d ("sample-transi", li[1], {});
            const bool veut = e.panneau().isInterestedInDragSource (d);
            e.panneau().itemDropped (d);
            e.actualiser();
            verifie (veut && lane (au).smp.id == "voix-patafora", "lache dans le module granulaire : " + lane (au).smp.id);
            p->vue.rang = uid;
            p->vue.onglet = 1;
            verifie (! e.panneau().isInterestedInDragSource (d), "onglet Effets : le panneau ne prend pas de son");
        }
        e.ouvrirSamples (true);
        for (auto* x : croix)
            if (x->getName().startsWith ("Effacer"))
                x->onClick();
        verifie (bib.isVisible() && bib.cherche.isEmpty() && bib.montres.size() > 40, "la croix de la recherche l'efface, la fenetre reste");
        e.ouvrirSamples (false);
        // le verrou des pitchs
        p->changer ([&] (Etat& z) { z = garde; z.lane (uid)->verrous.set (pitch); z.lane (uid)->verrous.reset (dl_time); });
        e.verrouiller (true);
        e.actualiser();
        e.poser (son, 0, Type::audio, .5);
        e.actualiser();
        const bool neuve = p->etat().lanes.back().verrous[pitch] && p->etat().lanes.back().verrous[dl_time], ferme = lane (uid).verrous[dl_time] && p->etat().master.verrous[dl_time];
        e.chargerPreset (e.navigateur().montres.empty() ? Bibliotheque().presets()[4] : e.navigateur().montres[0]);
        const bool reste = p->etat().verrouPitch && p->etat().lanes[0].verrous[pitch];
        p->changer ([&] (Etat& z) { const bool v = z.verrouPitch; z = garde; z.lane (uid)->verrous.set (pitch); verrouillerPitchs (z, v); });
        e.verrouiller (false);
        verifie (neuve && ferme && reste && lane (uid).verrous[pitch] && ! lane (uid).verrous[dl_time] && ! p->etat().verrouPitch, "Verrou : partout, lanes neuves et preset suivant compris ; un second clic rouvre, sauf ce qui etait ferme");
        // courbe maitresse : la croix delie, un message quand il ne reste rien
        p->changer ([&] (Etat& z)
        {
            z.maitresses = essai().maitresses;
            z.maitresses.resize (1);
            z.maitresses[0].ouverte = true;
            z.chaque ([] (Lane& l) { l.liens = {}; for (int i : reglagesDe (l.type)) if (automatisable (i) && i != vol) l.verrous.set ((size_t) i); });
            z.lane (uid)->liens[pan] = { 0, .1f, .9f };
            z.lane (uid)->v[pan] = .7f;
        });
        e.actualiser();
        auto* m1 = e.lanes().rangee (vue::Contexte::rangMaitresse (0));
        std::vector<vue::Puce*> puces;
        trouver (*m1, puces);
        verifie (puces.size() == 1 && puces[0]->croix, "courbe maitresse : la pastille a sa croix");
        bt.clear();
        trouver (*m1, bt);
        for (auto* b : bt)
            if (b->getButtonText() == "Lier au hasard")
                b->onClick();
        verifie (e.annonce().isVisible() && e.annonce().texte.startsWith ("Plus aucun") && lane (uid).liens[pan].actif(), "Lier au hasard sans rien de libre : un message, rien ne bouge");
        if (puces.size() == 1)
        {
            const auto a = e.getLocalPoint (puces[0], juce::Point<float> ((float) puces[0]->getWidth() - 8, 11));
            s.glisser (a, a);
            e.actualiser();
        }
        verifie (! lane (uid).automatise (pan) && std::abs (lane (uid).v[pan] - .7f) < 1e-6f, "la croix delie : le reglage reprend son potard");
        std::vector<JaugeDose*> jd;
        trouver (e, jd);
        verifie (jd.size() == 1 && juce::exactlyEqual (jd[0]->snapValue (1.05, juce::Slider::absoluteDrag), 1.0) && jd[0]->snapValue (1.1, juce::Slider::absoluteDrag) > 1.09 && jd[0]->snapValue (1.02, juce::Slider::notDragging) > 1.01, "jauge : colle un peu a 100 %");
        p->changer ([&] (Etat& z) { z = garde; });
        p->vue.debut = 0;
        p->vue.rang = au;
        p->vue.onglet = 0;
        p->montrer ([&] (Etat& z) { for (auto& l : z.lanes) l.ouverte = l.uid == au; });
        e.actualiser();
    }
    { // annuler en plein geste, puis laisser l'ecran se rafraichir : le geste est mort, retablir reste possible
        const double avant = bl (0).temps;
        p->changer ([&] (Etat& z) { z.lane (au)->blocs[0].fondus = { .1, .1 }; });
        e.actualiser();
        const auto a = pt (au, debut() + .02, bandeau);
        const int bouton = M::leftButtonModifier;
        s.evt (a, 0);
        s.temps += 1000;
        s.evt (a, bouton);
        s.evt (a + juce::Point<float> (60, 0), bouton);
        p->annuler();
        e.contexte().perime(); // ce que fait le minuteur
        s.evt (a + juce::Point<float> (90, 0), bouton);
        s.evt (a + juce::Point<float> (90, 0), 0);
        verifie (bl (0).fondus[0] <= 0 && juce::exactlyEqual (bl (0).temps, avant) && p->peutRetablir(), "annuler pendant un geste : le geste s'arrete, Retablir reste");
        e.actualiser();
    }
    { // fader, teinte, presets d'automation, pitch par demi-tons
        auto* r = e.lanes().rangee (au);
        std::vector<vue::Fader*> q;
        trouver (*r, q);
        verifie (q.size() == 1 && q[0]->isShowing(), "un fader sous les types d'une lane ouverte");
        if (! q.empty())
        {
            q[0]->setValue (norme (out, -6), juce::sendNotificationSync);
            e.contexte().fini();
            e.actualiser();
            verifie (std::abs (vraie (out, lane (au).v[out]) + 6) < .1f, "le fader regle la Sortie de la lane");
            p->annuler();
            e.actualiser();
            verifie (std::abs (q[0]->getValue() - lane (au).v[out]) < 1e-6, "annuler : le fader suit");
        }
        auto dansSous = [&] (juce::PopupMenu m, const juce::String& sous, const juce::String& nom)
        {
            for (juce::PopupMenu::MenuItemIterator i (m); i.next();)
                if (i.getItem().text == sous && i.getItem().subMenu != nullptr)
                    return choisir (*i.getItem().subMenu, nom);
            return false;
        };
        verifie (dansSous (e.contexte().menuLane (au), "Couleur", "Teinte 3") && lane (au).couleur == 2 && dansSous (e.contexte().menuLane (au), "Couleur", "Aucune") && lane (au).couleur == -1, "clic droit, Couleur : la lane prend une teinte, et la rend");
        p->changer ([&] (Etat& z) { z.lane (au)->courbes[au_hz] = { { -1, .2f, 0 }, { 1, .8f, 0 } }; });
        const auto garde = lane (au).courbes[au_hz];
        const auto& usine = automationsUsine();
        int poses = 0;
        for (const auto& a : usine)
        {
            auto l = lane (au);
            const auto avant = l;
            const int n = appliquer (l, a);
            poses += n > 0 ? 1 : 0;
            for (int i = 0; i < nbIds; ++i)
            {
                const bool contenu = std::any_of (a.courbes.begin(), a.courbes.end(), [i] (const auto& c) { return c.first == i; });
                if (! contenu && l.courbes[(size_t) i] != avant.courbes[(size_t) i])
                    poses = -1000;
                if (contenu && ! l.courbes[(size_t) i].empty() && fxDe (i) >= 0 && ! l.fx[(size_t) fxDe (i)])
                    poses = -2000;
            }
        }
        verifie (usine.size() == 10 && poses == 10, "dix presets d'automation : posent leurs courbes, allument leurs effets, ne touchent a rien d'autre (" + juce::String (poses) + ")");
        verifie (choisir (e.contexte().menuAutomations (au), usine[0].nom) && lane (au).courbes[au_hz] == garde, "menu Presets : le preset se pose, l'autre courbe reste");
        // en garder un, le relire
        e.contexte().menuAutomations (au);
        verifie (choisir (e.contexte().menuAutomations (au), "Enregistrer") && e.saisie().isVisible(), "Enregistrer : demande un nom");
        e.saisie().texte.setText ("Mon essai");
        e.saisie().valider();
        verifie (! e.saisie().isVisible() && Bibliotheque::automationsPerso().size() == 1, "range dans User");
        const auto mien = lane (au).courbes;
        p->changer ([&] (Etat& z) { retirerAutomations (*z.lane (au)); });
        verifie (choisir (e.contexte().menuAutomations (au), "Mon essai") && lane (au).courbes[au_hz] == mien[au_hz], "relu : les memes courbes");
        verifie (choisir (e.contexte().menuAutomations (au), "Enregistrer") && (e.saisie().texte.setText ("Mon essai"), e.saisie().valider(), e.saisie().isVisible()), "nom deja pris : refuse, la question reste");
        e.saisie().setVisible (false);
        Bibliotheque::fichierAutomation ("Mon essai").deleteFile();
        p->changer ([&] (Etat& z) { retirerAutomations (*z.lane (au)); auto& l = *z.lane (uid); l.ouverte = true; z.lane (au)->ouverte = false; l.act = pitch; l.courbes[pitch] = { { -1, norme (pitch, 0), 0 }, { 0, norme (pitch, 2.4f), 0 }, { 1, norme (pitch, 0), 0 } }; });
        e.actualiser();
        const float y0 = dessin (uid).yPoint (norme (pitch, 2.4f));
        s.glisser (pt (uid, p->etat().centre, y0), pt (uid, p->etat().centre, y0 - 21));
        e.actualiser();
        const float v = vraie (pitch, lane (uid).courbes[pitch][1].y);
        verifie (std::abs (v - std::round (v)) < .01f && v > 3, "point de pitch : demi-ton plein (" + juce::String (v, 2) + ")");
        const float y1 = dessin (uid).yPoint (lane (uid).courbes[pitch][1].y);
        bool fin = false;
        for (float d : { 5.0f, 6.0f, 7.0f }) // l'un des trois tombe entre deux demi-tons
        {
            s.glisser (pt (uid, p->etat().centre, y1), pt (uid, p->etat().centre, y1 - d), M::shiftModifier);
            const float z = vraie (pitch, lane (uid).courbes[pitch][1].y);
            fin = fin || std::abs (z - std::round (z)) > .05f;
            p->annuler();
        }
        verifie (fin, "Maj sur un point de pitch : reglage fin");
        p->changer ([&] (Etat& z) { retirerAutomations (*z.lane (uid)); });
        e.actualiser();
    }
    { // defiler la chaine d'effets
        p->vue.rang = uid;
        p->vue.onglet = 1;
        p->vue.module = -1;
        e.actualiser();
        e.setSize (PluginEditor::largeurMin, e.getHeight());
        e.actualiser();
        auto& d = e.panneau();
        const auto v0 = lane (uid).v;
        const auto ordre = lane (uid).ordre;
        const auto a = e.getLocalPoint (&d, juce::Point<float> ((float) d.getWidth() * .7f, (float) d.getHeight() * .6f));
        s.glisser (a, a - juce::Point<float> (200, 0), M::ctrlModifier | M::altModifier);
        e.actualiser();
        verifie (e.panneau().defilement().x > 150 && lane (uid).v == v0 && lane (uid).ordre == ordre, "Ctrl + Alt + glisser : la chaine defile, aucun reglage ne bouge (" + juce::String (e.panneau().defilement().x) + ")");
        e.setSize (1600, e.getHeight());
        e.actualiser();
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
        p->vue.rang = au;
        e.actualiser();
        s.glisser (sur (.98f, .5f), sur (.6f, .5f));
        e.actualiser();
        verifie (std::abs (bl (0).fin - .6) < .01 && std::abs (debut() - .25) < 1e-6, "panneau audio : le bord droit du morceau");
        s.glisser (sur (.02f, .5f), sur (.3f, .5f));
        e.actualiser();
        verifie (std::abs (bl (0).depart - .3) < .02 && std::abs (debut() - .25 - bl (0).depart / 4) < 1e-3, "panneau audio : le bord gauche avance, le reste du son ne bouge pas");
        std::vector<vue::PotardBloc*> pb;
        trouver (e.panneau(), pb);
        verifie (pb.size() == 3, "panneau audio : gain, pitch et decalage du sample");
        p->changer ([&] (Etat& z) { z.lane (uid)->v[gr_pos] = .2f; });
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
        verifie (q.size() == 7, "master, onglet Mouvement : deux LFO, le Passage et le Pan");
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
        p->montrer ([&] (Etat& z) { z.lanes[1].hauteur = hauteurNormale; });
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
    { // navigateur
        const auto garde = p->etat();
        auto& n = e.navigateur();
        n.relire();
        const auto cats = Bibliotheque::categories();
        std::set<juce::String> noms;
        bool dix = cats.size() == 10;
        const size_t attendus[] = { 9, 11, 8, 7, 7, 8, 4, 5, 2 };
        for (int c = 0; c < 9; ++c)
        {
            n.choisir (cats[c]);
            dix = dix && n.montres.size() == attendus[c];
            for (const auto& m : n.montres)
                noms.insert (m.nom);
        }
        verifie (dix && noms.size() == 61, "navigateur : neuf categories, 61 noms differents (" + juce::String ((int) noms.size()) + ")");
        n.choisir ("Whoosh");
        e.chargerPreset (n.montres[3]);
        e.actualiser();
        const auto un = p->etat().preset;
        n.voisin (1);
        const auto deux = p->etat().preset;
        n.voisin (-1);
        verifie (un == n.montres[3].nom && deux == n.montres[4].nom && p->etat().preset == un, "precedent et suivant : dans la liste choisie, sans marque de retouche (" + un + ", " + deux + ")");
        // le mien, avec un son a moi dedans
        p->changer ([&] (Etat& z) { z = garde; });
        n.nom.setText ("Essai: a/b", false);
        n.categorie.setText ("Ear candy", juce::dontSendNotification);
        n.enregistrer();
        e.actualiser();
        const auto* k = n.courant();
        const auto dossier = Bibliotheque::dossierPresets();
        verifie (k != nullptr && k->usine < 0 && k->categorie == "Ear candy" && k->fichier.existsAsFile() && k->fichier.isAChildOf (dossier) && ! p->etat().preset.endsWithChar ('*'), "enregistrer : un fichier a lui, dans sa categorie");
        if (k != nullptr)
        {
            Banque neuve;
            Etat z;
            const bool lu = Bibliotheque::lirePreset (k->fichier, neuve, z);
            bool sons = lu;
            z.chaque ([&] (const Lane& l) { for (const auto& b : l.blocs) sons = sons && neuve.son (b.id) != nullptr; if (l.type == Type::grain) sons = sons && neuve.son (l.smp.id) != nullptr; });
            const auto &b1 = z.lane (au)->blocs, &b2 = garde.lane (au)->blocs; // le texte arrondit la derniere decimale
            sons = sons && b1.size() == b2.size();
            for (size_t i = 0; sons && i < b1.size(); ++i)
                sons = b1[i].id == b2[i].id && b1[i].num == b2[i].num && std::abs (b1[i].temps - b2[i].temps) + std::abs (b1[i].depart - b2[i].depart) + std::abs (b1[i].fin - b2[i].fin) < 1e-12;
            verifie (sons && z.lanes.size() == garde.lanes.size(), "le fichier se relit ailleurs, avec ses samples");
            p->bibliotheque.etoiler (*k);
            n.relire();
            n.choisir ("Favoris");
            const bool etoile = n.montres.size() == 1;
            n.nom.setText ("Autre nom", false);
            n.categorie.setText ("User", juce::dontSendNotification);
            n.renommer();
            const auto* r = n.courant();
            verifie (etoile && r != nullptr && r->nom == "Autre nom" && r->categorie == "User" && n.montres.size() == 1, "etoile, puis renommer : l'etoile suit");
            // un preset recu : depose sur la fenetre
            const auto recu = juce::File::createTempFile (".transi");
            if (r != nullptr)
                r->fichier.copyFileTo (recu);
            const size_t avant = Bibliotheque().presets().size();
            e.filesDropped ({ recu.getFullPathName() }, 300, 300);
            e.actualiser();
            verifie (Bibliotheque().presets().size() == avant + 1 && ! p->etat().preset.endsWithChar ('*'), "preset depose sur la fenetre : range et charge");
            recu.replaceWithText ("n'importe quoi");
            const auto t = texte (p->etat());
            e.filesDropped ({ recu.getFullPathName() }, 300, 300);
            verifie (texte (p->etat()) == t && Bibliotheque().presets().size() == avant + 1, "fichier illisible : refuse, rien ne bouge");
            recu.deleteFile();
            // le Pitch general revient a zero, le depart suit le preset
            p->changer ([] (Etat& x) { x.hauteur = 5; x.depart = .4; });
            n.choisir ("Tonal riser");
            e.chargerPreset (n.montres[0]);
            verifie (juce::exactlyEqual (p->etat().hauteur, 0.0f) && juce::exactlyEqual (p->etat().depart, 0.0) && juce::exactlyEqual (p->vue.debut, 0.0), "Pitch general : revient a zero quand on change de preset");
        }
        { // deux presets du meme nom, fleches, noms
            const auto ecrire = [&] (const char* c) { const auto fic = Bibliotheque::fichierPour ("Riser", c); return Bibliotheque::ecrirePreset (fic, p->etat(), "Riser", c, p->banque) ? fic : juce::File(); };
            const auto premier = ecrire ("Whoosh"), dx = ecrire ("User");
            n.relire();
            p->vue.preset = {}; // projet rouvert : seul le nom est connu
            p->changer ([] (Etat& x) { x.preset = "Riser"; });
            n.supprimer();
            n.supprimer();
            verifie (n.courant() == nullptr && premier.existsAsFile() && dx.existsAsFile(), "deux presets du meme nom : aucun n'est supprime a la place de l'autre");
            n.choisir ("User");
            bool suit = true;
            for (size_t i = 0; i < n.montres.size() && n.nom.getText() != "Riser"; ++i)
            {
                n.voisin (1);
                suit = suit && n.courant() != nullptr && n.nom.getText() == n.courant()->nom && n.categorie.getText() == n.courant()->categorie;
            }
            verifie (suit && n.nom.getText() == "Riser" && n.categorie.getText() == "User" && n.courant() != nullptr && n.courant()->fichier == dx, "les fleches remplissent le nom et la categorie");
            n.nom.setText ("riser F#", false);
            n.categorie.setText ("Downfall", juce::dontSendNotification);
            n.renommer();
            const auto la = Bibliotheque::fichierPour ("riser F#", "Downfall");
            verifie (la.existsAsFile() && ! dx.exists() && la.getFileNameWithoutExtension() == "riser F#" && la.loadFileAsString().contains ("categorie=\"Downfall\""), "renommer : le diese reste, la categorie est dans le fichier");
            n.nom.setText ("Riser F#", false);
            n.renommer();
            verifie (Bibliotheque::fichierPour ("Riser F#", "Downfall").getParentDirectory().findChildFiles (juce::File::findFiles, false, "Riser F#*").size() == 1, "changer une majuscule renomme vraiment");
            verifie (Bibliotheque::nomDeFichier ("con") == "_con" && Bibliotheque::nomDeFichier ("Com1.x") == "_Com1.x" && Bibliotheque::nomDeFichier ("a\tb") == "ab" && Bibliotheque::nomDeFichier ("Contre") == "Contre", "noms interdits par Windows");
            const auto vide = juce::File::createTempFile (".transi");
            vide.replaceWithText ("<PRESET categorie=\"User\"/>");
            juce::String erreur;
            verifie (Bibliotheque::importer (vide, erreur) == juce::File() && erreur.isNotEmpty(), "preset vide : refuse");
            vide.deleteFile();
        }
        n.choisir ("Whoosh");
        e.chargerPreset (n.montres[0]);
        n.supprimer();
        n.renommer();
        verifie (Bibliotheque().presets().size() >= 61 && p->etat().preset == n.montres[0].nom, "un preset d'usine ne se supprime ni ne se renomme");
        Bibliotheque::dossierPresets().deleteRecursively();
        p->changer ([&] (Etat& z) { z = garde; });
        e.actualiser();
    }
    { // de d'une lane
        const auto avant = p->etat();
        p->vue.rang = uid;
        const bool so = choisir (e.contexte().menuDe (uid), "Source");
        const bool change = lane (uid).smp.id != avant.lane (uid)->smp.id && lane (uid).courbes == avant.lane (uid)->courbes;
        const bool rien = ! choisir (e.contexte().menuDe (au), "Source") && ! choisir (e.contexte().menuDe (uidMaster), "Source");
        const auto entre = p->etat();
        const bool to = choisir (e.contexte().menuDe (uid), "Tout") && lane (uid).v != entre.lane (uid)->v && lane (uid).courbes != entre.lane (uid)->courbes;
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
    auto prendre = [&] (const char* nom, const std::function<void (Etat&)>& f, int rang, int onglet, int module, int l, int h, bool jeu = false, bool aide = false, const std::function<void (PluginEditor&)>& apres = {})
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
            if (apres)
                apres (static_cast<PluginEditor&> (*ed));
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
        prendre ("1-source", [] (Etat& e) { e = essai(); }, 1, 0, -1, 1280, 820);
        prendre ("2-effets", [] (Etat& e) { e.lanes[0].verrou = true; e.lanes[1].on = false; e.lanes[2].verrous.set (gr_size); }, 1, 1, -1, 1280, 820);
        prendre ("3-reverb", garde, 1, 1, fxReverb, 1280, 820);
        prendre ("4-grains", [] (Etat& e) { e = parNom ("Plastique aspiré"); e.lanes[0].act = gr_dens; e.maitresses[0].ouverte = true; }, 1, 0, -1, 1280, 820, true);
        prendre ("5-sample", [] (Etat& e) { e = parNom ("Voiture qui passe"); e.lanes[0].act = f_lp; }, 1, 0, -1, 1280, 820, true);
        prendre ("6-delai", [] (Etat& e) { e = parNom ("Riser à échos"); }, 1, 1, fxDelai, 1280, 820);
        prendre ("7-mouvement", garde, 1, 2, -1, PluginEditor::largeurMin, 640);
        prendre ("8-master", [] (Etat& e) { e = essai(); e.lanes[0].ouverte = false; e.master.ouverte = true; }, 0, 1, -1, 1600, 1000);
        prendre ("9-aide", garde, 1, 0, -1, 1280, 820, false, true);
        prendre ("10-audio", [&] (Etat& e)
        {
            e = essai();
            e.lanes[2].ouverte = false;
            auto& l = e.lanes[0];
            changerType (l, Type::audio);
            l.blocs.clear();
            const auto d = p->banque.durees();
            RefSample s;
            s.id = "terrain-voiture-velo-2";
            s.temps = -2;
            s.fondus = { .5, 1.2 };
            s.pentes = { .6f, -.5f };
            (void) ajouterBloc (l, s, d, 120);
            s.id = "texture-metal";
            s.temps = -5;
            s.fin = .4;
            s.warp = true;
            (void) ajouterBloc (l, s, d, 120);
            e.lanes[0].hauteur = 230;
        }, 1, 0, -1, 1280, 820);
        prendre ("12-audio-automation", [&] (Etat& e) { e.lanes[0].couleur = 4; e.lanes[1].couleur = 1; }, 1, 2, -1, 1280, 820);
        prendre ("13-navigateur", [&] (Etat&) { p->vue.navigateur = true; }, 1, 1, -1, 1280, 820);
        prendre ("15-samples", [&] (Etat&) { p->vue.navigateur = false; p->vue.samples = true; }, 1, 1, -1, 1280, 820, false, false, [] (PluginEditor& x) { x.bibliothequeSons().cherche.setText ("voc", false); x.bibliothequeSons().cherche.onTextChange(); });
        prendre ("17-verrou-message", [&] (Etat& e)
        {
            p->vue.samples = false;
            for (auto& m : e.maitresses)
                m.ouverte = true;
            verrouillerPitchs (e, true);
            e.chaque ([] (Lane& l) { l.ouverte = false; for (int i : reglagesDe (l.type)) l.verrous.set ((size_t) i); });
        }, 1, 0, -1, 1280, 820, false, false, [] (PluginEditor& x)
        {
            std::vector<vue::Bouton*> b;
            trouver (x.lanes(), b);
            for (auto* q : b)
                if (q->getButtonText() == "Lier au hasard")
                {
                    q->onClick();
                    break;
                }
            x.actualiser();
        });
        prendre ("16-noise", [&] (Etat& e) { p->vue.samples = false; e = presetInit(); }, 2, 0, -1, 1280, 820);
        prendre ("14-etroit", [&] (Etat&) { p->vue.navigateur = p->vue.samples = false; p->poserDose (1.3f); }, 1, 0, -1, PluginEditor::largeurMin, 640);
        prendre ("11-master-mouvement", [] (Etat& e) { e.master.lfo[0].on = true; }, 0, 2, -1, 1280, 820);
        ecran ([&] { ed = nullptr; });
    });
    return 0;
}
} // namespace

int main (int argc, char** argv)
{
    // la bibliotheque des tests n'est jamais celle de la personne
    const auto donnees = juce::File::createTempFile ("transi");
    donnees.createDirectory();
   #if JUCE_WINDOWS
    _putenv_s ("DROZ_DONNEES", donnees.getFullPathName().toRawUTF8());
   #else
    setenv ("DROZ_DONNEES", donnees.getFullPathName().toRawUTF8(), 1);
   #endif
    struct Menage { juce::File f; ~Menage() { f.deleteRecursively(); } } menage { donnees };
    const juce::ScopedJuceInitialiser_GUI init;
    const juce::String q (argc > 1 ? argv[1] : "tout");
    if (q == "rendus" && argc > 2)
        return rendus (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]), argc > 4 ? std::atoi (argv[3]) : 0, argc > 4 ? std::atoi (argv[4]) : 1);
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
