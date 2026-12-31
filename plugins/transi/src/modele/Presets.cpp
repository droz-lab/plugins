#include "Presets.h"
#include "Banque.h"
#include <TransiUsine.h>
#include <map>

// Presets d'usine. Valeurs en unites vraies (dB, Hz, ms...), comme elles se lisent dans l'interface.

namespace transi
{
namespace
{
struct Pt { float p, x, t = 0; };
struct Mesure { double duree, pic; };
/** Duree et moment le plus fort des sons d'usine, en secondes : de quoi les caler sur la ligne centrale. */
Mesure mesure (const juce::String& id)
{
    static const std::map<juce::String, Mesure> t {
        { "voix-patafora", { 9.9, 4.75 } }, { "voix-vocal-la-diese", { 5.52, 2.05 } }, { "voix-vocal-la", { 6.36, 3.15 } }, { "voix-vocal-re", { 6.76, 2.7 } },
        { "voix-vocal-re-bemol", { 3.14, .4 } }, { "voix-vocal-mi", { 7.75, 2.25 } }, { "voix-vocal-sol-1", { 6.56, 2.8 } }, { "voix-vocal-sol-2", { 6.01, 4.2 } },
        { "instru-hang-clara", { 4.67, 4.6 } }, { "instru-piano-home", { 9.9, .15 } }, { "instru-pizz-verb", { 3.86, .05 } }, { "instru-bouzouki", { 7.02, .05 } },
        { "instru-string-swell", { 4.08, 1.4 } }, { "sweep-atonal-1", { 8.12, 7.85 } }, { "sweep-atonal-2", { 9.0, 8.55 } }, { "sweep-fractal-riser", { 9.9, 7.2 } },
        { "sweep-ccb-transition", { 8.83, 1.75 } }, { "whoosh-long-12", { 8.7, 2.45 } }, { "whoosh-spectral-1", { 5.68, 2.25 } }, { "whoosh-audio-2-2", { 3.63, .7 } },
        { "whoosh-audio-2-4", { 4.97, 1.05 } }, { "cymbale-transition-1", { 4.5, 1.55 } }, { "cymbale-transition-2", { 6.12, 2.25 } }, { "cymbale-orchestral-crash-1", { 6.5, 2.6 } },
        { "tambourin-transition-1", { 6.43, 2.4 } }, { "tambourin-transition-2", { 6.35, 2.35 } }, { "perc-verb-1", { 5.94, 0 } }, { "perc-verb-2", { 6.85, 0 } },
        { "perc-verb-4", { 5.5, 0 } }, { "perc-verb-9", { 9.79, 0 } }, { "perc-verb-15", { 6.26, 0 } }, { "perc-verb-26", { 6.13, 0 } },
        { "synth-cymbale", { 2.500, 0 } }, { "synth-nappe", { 4.000, 0 } }, { "synth-vent", { 4.000, 0 } }, { "terrain-voiture-velo-1", { 8.464, 0 } }, { "terrain-voiture-velo-2", { 9.479, 0 } },
        { "terrain-voiture-velo-3", { 6.057, 0 } }, { "texture-grains", { 6.361, 0 } }, { "texture-metal", { 5.189, 0 } }, { "texture-plastique", { 5.733, 0 } }, { "texture-souffle-plastique", { 11.344, 0 } }
    };
    const auto it = t.find (id);
    jassert (it != t.end());
    return it != t.end() ? it->second : Mesure { 4, 0 };
}
struct Pose
{
    double v = 1, de = 0, a = 1, entree = 0, sortie = 0, tours = 0; // tours > 0 : en boucle
    float pitch = 0, gain = 0, hz = 0, pe = 0, ps = 0;
    bool warp = false, envers = false;
};
constexpr auto S = Type::synth;
constexpr auto A = Type::audio;
constexpr auto G = Type::grain;

struct Aide
{
    Etat e;
    Lane* l = nullptr;
    Aide (const char* nom, int mesures, float centre)
    {
        e.preset = juce::String::fromUTF8 (nom);
        e.mesures = mesures;
        e.centre = centre;
        e.master = nouvelleLane (Type::master, uidMaster);
        e.lanes.reserve (Etat::maxLanes);
    }
    Aide& lane (Type t)
    {
        e.lanes.push_back (nouvelleLane (t, (int) e.lanes.size() + 1));
        l = &e.lanes.back();
        l->mixte = t == S; // une recette peut meler onde et bruit : fini() les separe
        if (t == G)
            v ({ { gr_size, 120 }, { gr_dens, 25 }, { gr_spray, 20 } }); // les reglages de depart quand ces presets ont ete faits
        return *this;
    }
    Aide& master() { l = &e.master; return *this; }
    Aide& v (std::initializer_list<std::pair<int, float>> q) { for (auto [i, x] : q) l->v[(size_t) i] = norme (i, x); return *this; }
    Aide& ch (std::initializer_list<std::pair<int, int>> q) { for (auto [c, x] : q) l->ch[(size_t) c] = x; return *this; }
    /** Effets allumes, dans cet ordre, les autres derriere. */
    Aide& fx (std::initializer_list<int> q)
    {
        std::vector<int> o (q);
        for (int f : q)
            l->fx[(size_t) f] = true;
        for (int f : fxPossibles (l->type))
            if (! l->fx[(size_t) f])
                o.push_back (f);
        l->ordre = o;
        return *this;
    }
    Aide& c (int id, std::initializer_list<Pt> q) { for (auto& k : q) l->courbes[(size_t) id].push_back ({ k.p, norme (id, k.x), k.t }); return *this; }
    Aide& lien (int id, int m, float a, float b) { l->liens[(size_t) id] = { m, norme (id, a), norme (id, b) }; return *this; }
    /** Granulaire : le son dont viennent les grains. */
    Aide& son (const char* id) { l->smp.id = id; return *this; }
    /** Audio : un sample qui commence a tant de temps de la ligne centrale. Les longueurs sont celles entendues a 120 BPM. */
    Aide& pose (const char* id, double temps, const Pose& o = {})
    {
        RefSample s;
        s.id = id;
        s.num = (int) l->blocs.size() + 1;
        s.temps = temps;
        s.vitesse = o.v;
        s.warp = o.warp;
        s.envers = o.envers;
        s.boucle = o.tours > 0;
        s.tours = o.tours > 0 ? o.tours : 1;
        s.depart = o.de;
        s.fin = o.a;
        s.pitch = o.pitch;
        s.bande = std::abs (o.pitch) < 1.0e-6f; // faits avant la 0.5.0 : la duree ne suit pas
        s.gain = o.gain;
        s.hz = o.hz;
        s.fondus = { o.entree, o.sortie };
        s.pentes = { o.pe, o.ps };
        l->blocs.push_back (s);
        return *this;
    }
    /** Pareil, mais son moment le plus fort tombe la, au tempo de l'hote. */
    Aide& pic (const char* id, Pose o = {}, double temps = 0)
    {
        o.warp = true;
        return pose (id, temps - 2.0 * (mesure (id).pic - o.de * mesure (id).duree) / o.v, o);
    }
    /** Pareil, a l'envers : il finit la. */
    Aide& envers (const char* id, Pose o = {}, double temps = 0)
    {
        o.envers = o.warp = true;
        return pose (id, temps - 2.0 * (o.a - o.de) * mesure (id).duree / o.v, o);
    }
    /** Etire du debut de la fenetre a la ligne centrale, ou jusqu'au bout. */
    Aide& etire (const char* id, bool entier = false, Pose o = {})
    {
        const double temps = (entier ? 1.0 : (double) e.centre) * e.mesures * temps4;
        o.warp = true;
        o.v = mesure (id).duree * (o.a - o.de) / (temps * 0.5);
        return pose (id, -e.centre * e.mesures * temps4, o);
    }
    Aide& lfo (int j, int cible, int forme = 0, bool pre = false) { l->lfo[(size_t) j] = { true, forme, cible, pre }; return *this; }
    /** LFO cale sur le tempo. */
    Aide& cale (int j, int division) { l->ch[(size_t) (chLfo1Sync + j)] = 1; l->v[(size_t) (j == 0 ? l1_spd : l2_spd)] = normeDivision (division); return *this; }
    /** Une lane de bruit seul, ou d'onde seule. */
    Aide& bruit (int type, float niveau = 90, float couleur = 0) { return lane (Type::noise).v ({ { nz_lvl, niveau }, { nz_tone, couleur } }).ch ({ { chNoise, type } }); }
    Aide& onde (int table, int note, float position, float desaccord = 40, int voix = 5)
    {
        return lane (Type::synth).v ({ { nz_lvl, 0 }, { wt_lvl, 85 }, { wt_pos, position }, { wt_det, desaccord } }).ch ({ { chTable, table }, { chNote, note }, { chUni, voix } });
    }
    Aide& rev (float mix, float duree, float amorti = 5000) { return v ({ { r_mix, mix }, { r_dec, duree }, { r_damp, amorti } }); }
    Aide& echo (float ms, float retour, float mix, int mode = 1) { return v ({ { dl_time, ms }, { dl_fb, retour }, { dl_mix, mix } }).ch ({ { chDelai, mode } }); }
    Aide& pre() { l->passagePre = true; return *this; }
    // volumes types : cloche, montee coupee net, montee, chute, plat
    Aide& cloche (float haut, float t0 = .25f, float t1 = -.3f) { return c (vol, { { -1, -60, t0 }, { 0, haut, t1 }, { 1, -60 } }); }
    Aide& monte (float haut, float bas = -60, float t = .25f) { return c (vol, { { -1, bas, t }, { 0, haut }, { 0, -60 }, { 1, -60 } }); }
    Aide& chute (float haut, float avant = -60, float t = -.2f) { return c (vol, { { -1, avant, .4f }, { 0, haut, t }, { 1, -60 } }); }
    Aide& maitresse (std::initializer_list<Point> q) { e.maitresses.push_back ({ "M" + juce::String ((int) e.maitresses.size() + 1), q, false, false }); return *this; }
    Etat fini() { e.lanes.front().ouverte = true; separer (e); assainir (e); return e; }
};
Etat sweepAtonal()
{
    Aide a ("Sweep atonal", 5, 1.0f);
    a.maitresse ({ { -1, 0, .55f }, { 0, 1, 0 } });
    a.lane (S).v ({ { wt_lvl, 95 }, { wt_pos, 12 }, { wt_det, 60 }, { nz_lvl, 0 }, { r_mix, 25 }, { r_damp, 9000 } }).ch ({ { chTable, 1 }, { chNote, 53 } }).fx ({ fxReverb })
        .c (vol, { { -1, -10 }, { 0, 0 } }).c (wt_str, { { -1, -20 }, { 0, 60 } }).c (wt_shift, { { -1, 0, .4f }, { 0, 160 } }).lien (pitch, 0, 0, 40);
    a.lane (S).v ({ { wt_lvl, 90 }, { wt_pos, 10 }, { wt_det, 80 }, { nz_lvl, 0 }, { r_mix, 25 }, { r_damp, 9000 } }).ch ({ { chTable, 3 }, { chNote, 56 } }).fx ({ fxReverb })
        .c (vol, { { -1, -12 }, { 0, -1 } }).c (wt_str, { { -1, -30 }, { 0, 35 } }).lien (pitch, 0, -6, 28);
    a.lane (S).v ({ { wt_lvl, 90 }, { wt_pos, 60 }, { wt_det, 50 }, { nz_lvl, 60 }, { nz_tone, -60 }, { f_hp, 45 }, { d_drv, 40 }, { d_mix, 60 }, { d_tone, 900 } })
        .ch ({ { chNote, 31 }, { chNoise, 1 } }).fx ({ fxDisto, fxFiltre }).c (vol, { { -1, -60 }, { -.7f, -30 }, { -.55f, -14 }, { 0, -3 } })
        .c (f_lp, { { -1, 130 }, { -.06f, 260, .6f }, { 0, 6000 } });
    return a.fini();
}

Etat riserEchos()
{
    Aide a ("Riser à échos", 5, .7f);
    a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
    a.lane (A).pose ("synth-cymbale", -14).v ({ { r_mix, 12 }, { r_dec, 1.2f }, { dl_fb, 93 }, { dl_mix, 90 }, { dl_tone, -27 }, { dl_age, 10 } }).fx ({ fxDelai, fxReverb, fxFiltre })
        .c (vol, { { -1, 6 }, { -.985f, -4 }, { -.97f, -60 } }).c (dl_time, { { -1, 190 }, { -.35f, 70 }, { 0, 34 } }).c (pitch, { { -1, -10 }, { 0, 14 } })
        .c (out, { { -1, 0 }, { 0, -4 }, { 0, -60 }, { 1, -60 } }).lien (f_lp, 0, 900, 9000);
    a.lane (A).etire ("synth-nappe", false, { .envers = true }).v ({ { r_mix, 35 }, { r_dec, 2.4f }, { r_damp, 5000 }, { pitch, -5 } }).fx ({ fxFiltre, fxReverb })
        .c (vol, { { -1, -46 }, { 0, 2 }, { 0, -60 }, { 1, -60 } }).lien (f_lp, 0, 300, 7000);
    a.lane (S).v ({ { wt_lvl, 70 }, { wt_pos, 66 }, { wt_det, 60 }, { nz_lvl, 60 }, { nz_tone, -20 }, { d_drv, 35 }, { r_mix, 12 }, { f_hp, 90 } }).ch ({ { chNote, 33 } })
        .fx ({ fxFiltre, fxDisto, fxReverb }).c (vol, { { -1, -60 }, { -.6f, -36 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).c (pitch, { { -1, -5 }, { 0, 7 } }).lien (f_lp, 0, 200, 5000);
    return a.fini();
}

Etat downfall()
{
    Aide a ("Downfall", 4, .0625f);
    a.maitresse ({ { -1, .8f, 0 }, { 0, 1, -.4f }, { 1, 0, 0 } });
    a.lane (S).v ({ { wt_lvl, 85 }, { wt_pos, 66 }, { wt_det, 45 }, { nz_lvl, 0 }, { d_drv, 45 }, { r_mix, 30 } }).ch ({ { chNote, 45 } }).fx ({ fxDisto, fxFiltre, fxReverb })
        .c (vol, { { -1, -30 }, { 0, 0 }, { .7f, -10 }, { 1, -60 } }).lien (pitch, 0, -30, 19).lien (f_lp, 0, 90, 7000);
    a.lane (S).v ({ { wt_lvl, 0 }, { nz_lvl, 90 }, { r_mix, 40 }, { r_dec, 5 } }).ch ({ { chNoise, 4 } }).fx ({ fxFiltre, fxReverb })
        .c (vol, { { -1, -40 }, { 0, 0 }, { 1, -46 } }).lien (f_lp, 0, 200, 12000);
    a.lane (A).pose ("synth-cymbale", 0).v ({ { r_mix, 45 }, { r_dec, 6 }, { pitch, -9 } }).fx ({ fxReverb }).c (vol, { { -1, 0 }, { 0, 0 }, { 1, -30 } });
    return a.fini();
}

Etat voiture()
{
    Aide a ("Voiture qui passe", 2, .45f);
    a.maitresse ({ { -1, 0, .3f }, { 0, 1, -.3f }, { 1, 0, 0 } }).master().v ({ { m_in, 5 } });
    a.lane (A).etire ("terrain-voiture-velo-2", true).v ({ { passage, 90 }, { pass_w, .5f }, { f_hp, 60 }, { r_mix, 18 }, { r_dec, 2 } }).fx ({ fxFiltre, fxMulti, fxReverb })
        .c (vol, { { -1, -50 }, { -.5f, -18 }, { 0, 6 }, { .5f, -16 }, { 1, -60 } }).lien (f_lp, 0, 500, 14000);
    a.lane (S).v ({ { wt_lvl, 0 }, { nz_lvl, 90 }, { nz_tone, -20 }, { passage, 80 }, { pass_w, .35f }, { f_res, 25 } }).ch ({ { chNoise, 4 } }).fx ({ fxFiltre })
        .c (vol, { { -1, -60 }, { -.4f, -30 }, { 0, -4 }, { .4f, -28 }, { 1, -60 } }).lien (f_lp, 0, 250, 6000);
    a.lane (S).v ({ { wt_lvl, 80 }, { wt_pos, 40 }, { wt_det, 30 }, { nz_lvl, 0 }, { passage, 70 }, { d_drv, 30 } }).ch ({ { chNote, 28 } }).fx ({ fxDisto, fxFiltre })
        .c (vol, { { -1, -60 }, { -.5f, -34 }, { 0, -8 }, { .5f, -34 }, { 1, -60 } }).lien (f_lp, 0, 90, 900);
    return a.fini();
}

Etat plastique()
{
    Aide a ("Plastique aspiré", 4, .8f);
    a.maitresse ({ { -1, 0, .5f }, { 0, 1, 0 }, { 0, .2f, -.4f }, { 1, 0, 0 } });
    a.lane (G).son ("texture-plastique").v ({ { gr_spray, 25 }, { gr_wide, 90 }, { f_hp, 120 }, { dl_time, 120 }, { dl_fb, 55 }, { dl_mix, 30 }, { r_mix, 25 } }).fx ({ fxFiltre, fxDelai, fxReverb })
        .c (vol, { { -1, -60 }, { -.8f, -30 }, { 0, 4 }, { 0, -60 }, { 1, -60 } }).c (gr_size, { { -1, 320 }, { 0, 28 } }).c (gr_dens, { { -1, 12 }, { 0, 95 } })
        .c (gr_pos, { { -1, 8 }, { 1, 90 } }).c (pitch, { { -1, -12, .3f }, { 0, 12 } }).lien (f_lp, 0, 500, 15000);
    a.lane (A).etire ("texture-souffle-plastique").v ({ { r_mix, 45 }, { r_dec, 3 }, { f_hp, 90 } }).fx ({ fxFiltre, fxReverb })
        .c (vol, { { -1, -44 }, { 0, 3 }, { 0, -60 }, { 1, -60 } }).c (pan, { { -1, -40 }, { 0, 0 } }).lien (f_lp, 0, 300, 9000);
    a.lane (S).v ({ { wt_lvl, 70 }, { wt_pos, 50 }, { wt_det, 70 }, { nz_lvl, 45 }, { nz_tone, -30 }, { r_mix, 25 } }).ch ({ { chTable, 2 }, { chNote, 33 }, { chUni, 7 } }).fx ({ fxFiltre, fxReverb })
        .c (vol, { { -1, -60 }, { -.5f, -30 }, { 0, -6 }, { 0, -60 }, { 1, -60 } }).c (pitch, { { -1, -12, .4f }, { 0, 12 } }).lien (f_lp, 0, 150, 4500);
    return a.fini();
}

Etat metal()
{
    Aide a ("Métal qui monte", 4, .5f);
    a.maitresse ({ { -1, 0, .3f }, { 0, 1, -.5f }, { 1, 0, 0 } }).master().v ({ { m_in, 12 } });
    a.lane (G).son ("texture-metal").v ({ { gr_size, 140 }, { gr_spray, 40 }, { gr_wide, 100 }, { f_hp, 200 }, { r_mix, 50 }, { r_dec, 7 }, { r_size, 90 }, { r_damp, 9000 } }).fx ({ fxFiltre, fxReverb })
        .c (vol, { { -1, -60 }, { -.7f, -24 }, { 0, 6 }, { .25f, -10 }, { 1, -50 } }).c (gr_dens, { { -1, 6 }, { 0, 70 }, { 1, 10 } }).c (gr_pos, { { -1, 5 }, { 1, 80 } })
        .c (pitch, { { -1, -12 }, { 0, 7 }, { 1, -5 } }).lien (f_lp, 0, 800, 16000);
    a.lane (A).pose ("texture-metal", 0).v ({ { pitch, -12 }, { dl_time, 230 }, { dl_fb, 60 }, { dl_mix, 45 }, { r_mix, 35 }, { r_dec, 5 } }).ch ({ { chDelai, 1 } }).fx ({ fxDelai, fxReverb })
        .c (vol, { { -1, 0 }, { 0, 0 }, { 1, -36 } });
    a.lane (G).son ("texture-grains").v ({ { gr_size, 60 }, { gr_dens, 60 }, { gr_spray, 60 }, { f_hp, 400 }, { c_bits, 9 }, { c_rate, 12000 }, { c_mix, 35 }, { r_mix, 30 } }).fx ({ fxFiltre, fxCrush, fxReverb })
        .c (vol, { { -1, -60 }, { 0, -6 }, { 1, -60 } }).c (gr_pos, { { -1, 0 }, { 1, 100 } }).lien (f_lp, 0, 600, 12000);
    return a.fini();
}
}

/** Un preset fait dans le plugin, garde tel quel. */
static Etat lireUsine (const juce::String& fichier)
{
    for (int i = 0; i < TransiUsine::namedResourceListSize; ++i)
        if (fichier + ".transi" == TransiUsine::originalFilenames[i])
        {
            int taille = 0;
            const auto* d = TransiUsine::getNamedResource (TransiUsine::namedResourceList[i], taille);
            Etat e;
            if (const auto xml = juce::parseXML (juce::String::fromUTF8 (d, taille)); xml != nullptr && depuisArbre (juce::ValueTree::fromXml (*xml).getChildWithName ("TRANSI"), e))
            {
                convertirTon (e, Banque::cleUsine);
                return e;
            }
        }
    jassertfalse;
    Aide a ("Init", 4, .3125f);
    a.lane (Type::noise);
    return a.fini();
}

/** Enleve le debut de la transition : la ligne centrale vient vers la gauche, tout le reste s'entend pareil. */
static void rogner (Etat& e, double temps)
{
    const double total = e.mesures * temps4, avant = e.centre * total, reste = avant - temps;
    if (temps <= 0 || reste <= 0)
        return;
    const int moins = juce::jmin (e.mesures - 1, (int) (temps / temps4)); // les mesures entieres s'en vont
    e.mesures -= moins;
    const double neuf = e.mesures * temps4, apres = juce::jmin (1.0, (total - avant) / juce::jmax (1.0e-6, neuf - reste));
    e.centre = (float) (reste / neuf);
    e.depart = juce::jlimit (0.0, .995, (e.depart * total - temps) / neuf); // la note part du meme endroit
    const float p0 = (float) (temps / avant) - 1.0f;
    auto couper = [&] (Courbe& c)
    {
        if (c.empty())
            return;
        Courbe q { { -1, lire (c, p0), 0 } };
        for (size_t i = 0; i < c.size(); ++i)
        {
            const auto& a = c[i];
            if (a.p <= p0) // la pente du morceau qui reste
                q[0].t = i + 1 < c.size() && c[i + 1].p > p0 ? a.t * (c[i + 1].p - p0) / (c[i + 1].p - a.p) : 0.0f;
            else
                q.push_back ({ a.p <= 0 ? juce::jmin (0.0f, -a.p / p0) : a.p * (float) apres, a.y, a.t });
        }
        c = q;
    };
    for (auto& m : e.maitresses)
        couper (m.pts);
    e.chaque ([&] (Lane& l) { for (auto& c : l.courbes) couper (c); });
}

Etat presetInit() { return lireUsine ("init"); }

const juce::StringArray& categoriesPresets()
{
    static const juce::StringArray n { "Whoosh", "Sweep atonal", "Echo riser", "Downfall", "Tonal riser", "Vocal based", "Ear candy", "Instrument based", "Impact" };
    return n;
}

struct Fabrique { const char* nom; int categorie; double niveau, rogne; Etat (*faire)(); const char* fichier = nullptr; };
#include "PresetsUsine.h"

const std::vector<InfoPreset>& presetsUsine()
{
    static const std::vector<InfoPreset> n = []
    {
        std::vector<InfoPreset> v;
        for (const auto& f : fabriques())
            v.push_back ({ juce::String::fromUTF8 (f.nom), categoriesPresets()[f.categorie] });
        return v;
    }();
    return n;
}

const juce::StringArray& nomsPresets()
{
    static const juce::StringArray n = [] { juce::StringArray a; for (const auto& p : presetsUsine()) a.add (p.nom); return a; }();
    return n;
}

Etat preset (int i)
{
    const auto& f = fabriques();
    const auto k = (size_t) juce::jlimit (0, (int) f.size() - 1, i);
    auto e = f[k].faire != nullptr ? f[k].faire() : lireUsine (f[k].fichier);
    rogner (e, f[k].rogne);
    // tous au meme niveau d'ecoute
    auto monter = [&] (float& y) { y = norme (m_in, vraie (m_in, y) + (float) f[k].niveau); };
    monter (e.master.v[m_in]);
    for (auto& q : e.master.courbes[m_in])
        monter (q.y);
    return e;
}
} // namespace transi
