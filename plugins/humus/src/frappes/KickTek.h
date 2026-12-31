// Le kick des musiques de teuf : une frappe et sa basse d'un seul tenant, passees ensemble dans deux saturations. C'est ce
// bloc, un par temps, qui tient lieu de ligne de basse en tribe, mentalcore et acidcore. Tout part d'un seul oscillateur
// dont la hauteur plonge ; ses « bosses » de volume (la frappe, la queue, le contretemps) attaquent la saturation, et c'est
// elle qui fabrique le timbre. C++ pur, sans JUCE. Les saveurs sont dans SaveursKick.h.
#pragma once

#include "drum-machine/src/moteur/Voix.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace humus
{
/** Une saveur. Les durees de la queue et du contretemps se comptent en temps : elles suivent le tempo. */
struct ReglagesKick
{
    // la hauteur
    float hertz = 50.0f;      // la note de la queue
    float plongeon = 36.0f;   // demi-tons au-dessus, au premier instant
    float chute = 0.012f;     // secondes
    float pente = 14.0f;      // demi-tons encore a descendre, plus lentement
    float glisse = 0.05f;     // secondes
    // le volume, avant les saturations
    float frappe = 0.06f;     // secondes : la chute de la frappe
    float queue = 0.5f;       // 0..1 : le niveau de la queue
    float entree = 0.0f;      // temps : quand la queue est a son plein (0 : tout de suite)
    float longueur = 0.8f;    // temps : quand elle s'eteint
    float rondeur = 0.5f;     // 0..1 : elle s'use peu a peu (0) ou tient puis coupe (1)
    // le contretemps : une note de basse sur la seconde moitie du temps, avec son propre filtre
    float contre = 0.0f;      // 0..1
    float contreNote = 0.0f;  // demi-tons par rapport a la queue
    float contreOuvert = 800.0f; // Hz a son depart ; il se referme ensuite vers `ferme`
    float contreChute = 0.08f;   // secondes
    // le timbre
    float forme = 0.0f;       // 0..1 : du sinus a une onde penchee, riche
    float pousse = 12.0f;     // dB dans la premiere saturation
    float biais = 0.0f;       // 0..1 : saturation de travers, harmoniques paires
    float bosse = 400.0f;     // Hz : ce que la seconde saturation va mordre
    float bosseDb = 0.0f;
    float ouvert = 9000.0f;   // Hz : le filtre pendant la frappe
    float ferme = 2500.0f;    // Hz : le filtre pendant la queue
    float fermeture = 0.05f;  // secondes de l'un a l'autre
    float ecrase = 6.0f;      // dB dans la seconde saturation
    float clic = 0.2f;        // 0..1
    float clicHertz = 4000.0f;
    float grain = 0.0f;       // 0..1 : du souffle dans la queue
    float sub = 0.0f;         // 0..1 : la note pure, ajoutee apres les saturations
    float gain = 0.0f;        // dB : pose par outils/tailler_kick.py, toutes les saveurs pesent pareil
};

class KickTek
{
public:
    void preparer (double frequence) noexcept
    {
        sr = static_cast<float> (frequence);
        for (auto& c : coups)
            c.actif = false;
    }

    /** Demarre un coup ; le precedent s'efface en 3 ms. `duree` : 1 = la longueur de la saveur. `clair` : octaves sur le filtre. */
    void jouer (const ReglagesKick& r, double bpm, float force, float demiTons, float duree, float clair) noexcept
    {
        toutCouper();
        // La place libre, sinon la plus eteinte : deux notes doublees a moins de 3 ms ne coupent pas net celle qui s'efface encore.
        size_t courant = 0;
        for (size_t i = 1; i < coups.size(); ++i)
            if (coups[courant].actif && (! coups[i].actif || coups[i].voile < coups[courant].voile))
                courant = i;
        auto& c = coups[courant];
        c = {};
        c.actif = true;
        c.r = r;
        c.temps = static_cast<float> (60.0 / bpm);
        c.fin = std::max (0.03f, r.longueur * duree) * c.temps;
        c.finContre = r.contre > 0.0f ? 0.96f * std::min (1.0f, duree) * c.temps : 0.0f; // plus sec : le contretemps s'en va aussi
        c.hertz = r.hertz * std::exp2 (demiTons / 12.0f);
        c.clair = std::exp2 (clair);
        c.g1 = ddm::dbGain (r.pousse);
        c.c1 = std::pow (c.g1, -0.5f);
        c.g2 = ddm::dbGain (r.ecrase);
        c.biais = 0.8f * r.biais;
        c.repos = std::tanh (c.biais);
        c.bosse = ddm::dbGain (r.bosseDb) - 1.0f;
        c.gain = ddm::dbGain (r.gain) * force * std::sqrt (std::max (0.0f, force)); // comme la Drum Machine : un peu plus que lineaire
        c.s1.amorcerTanh (c.biais);
        c.pic.regle (sr, r.bosse, 1.4f);
        c.haut.regle (sr, 26.0f, 0.7f);
        c.clic.regle (sr, r.clicHertz, 0.9f);
        c.dClic = std::exp (-1.0f / (0.0025f * sr));
        controler (c);
        c.a = c.aSuivant;
        c.inc = c.incSuivant;
    }

    void toutCouper() noexcept
    {
        for (auto& c : coups)
            couper (c, 0.003f);
    }

    bool sonne() const noexcept { return std::any_of (coups.begin(), coups.end(), [] (const Coup& c) { return c.actif; }); }

    /** Ajoute `nombre` echantillons, mono. */
    void ajouter (float* sortie, int nombre) noexcept
    {
        for (auto& c : coups)
            for (int i = 0; c.actif && i < nombre; ++i)
                sortie[i] += echantillon (c);
    }

private:
    static constexpr int pas = 16;

    struct Coup
    {
        bool actif = false;
        ReglagesKick r;
        float temps = 0.4f, fin = 0.3f, finContre = 0.0f, hertz = 50.0f, clair = 1.0f, gain = 1.0f;
        float g1 = 1.0f, c1 = 1.0f, g2 = 1.0f, biais = 0.0f, repos = 0.0f, bosse = 0.0f;
        std::int64_t age = 0;
        float phase = 0.0f, phaseSub = 0.0f, vClic = 1.0f, dClic = 0.9f;
        float a = 0.0f, aSuivant = 0.0f, inc = 0.0f, incSuivant = 0.0f, aSub = 0.0f;
        float voile = 1.0f, pasVoile = 0.0f;
        ddm::Satur s1, s2;
        ddm::Svf pic, bas1, haut, clic, souffle;
        std::uint32_t graine = 0x9E3779B9u; // le meme bruit a chaque coup : un kick de teuf est une boucle
    };

    void couper (Coup& c, float secondes) noexcept
    {
        if (c.actif)
            c.pasVoile = std::max (c.pasVoile, 1.0f / (secondes * sr));
    }

    static float bruit (Coup& c) noexcept
    {
        c.graine = c.graine * 1664525u + 1013904223u;
        return static_cast<float> (c.graine >> 8) * (1.0f / 8388608.0f) - 1.0f;
    }

    static float lisse (float x) noexcept
    {
        x = std::clamp (x, 0.0f, 1.0f);
        return x * x * (3.0f - 2.0f * x);
    }

    void controler (Coup& c) noexcept
    {
        const auto& r = c.r;
        const float t = static_cast<float> (c.age + pas) / sr;
        const float demiTons = r.plongeon * std::exp (-t / r.chute) + r.pente * std::exp (-t / r.glisse);
        const float tc = t - 0.5f * c.temps; // le temps depuis le contretemps
        const bool second = r.contre > 0.0f && tc > 0.0f;
        c.incSuivant = std::min (0.4f, c.hertz * std::exp2 ((demiTons + (second ? r.contreNote : 0.0f)) / 12.0f) / sr);

        const float part = std::min (1.0f, t / c.fin);
        const float usure = 1.0f - std::pow (part, std::exp2 (6.0f * r.rondeur - 2.0f)); // de quart de puissance a puissance seize
        const float entree = r.entree <= 0.01f ? 1.0f : lisse (t / (r.entree * c.temps));
        const float queue = r.queue * entree * usure * lisse ((c.fin - t) / 0.012f);
        const float contre = r.contre * lisse (tc / 0.005f) * lisse ((c.finContre - t) / 0.03f);
        c.aSuivant = std::max (std::exp (-t / r.frappe), std::max (queue, contre)) * lisse ((std::max (c.fin, c.finContre) - t) / 0.012f);
        c.aSub = std::max (queue, contre) * r.sub * lisse (t / 0.03f);

        const float k = std::exp (-t / r.fermeture);
        float coupure = r.ferme * std::pow (r.ouvert / r.ferme, k);
        if (second)
            coupure = std::max (coupure, r.ferme * std::pow (r.contreOuvert / r.ferme, std::exp (-tc / r.contreChute)));
        c.bas1.regle (sr, coupure * c.clair, 0.75f);
        if (r.grain > 0.0f)
            c.souffle.regle (sr, 900.0f * c.clair, 0.7f);
        if (c.aSuivant < 1.0e-4f && c.a < 1.0e-4f && c.vClic < 1.0e-4f)
            c.pasVoile = std::max (c.pasVoile, 1.0f / (0.02f * sr)); // les filtres finissent, puis silence exact
    }

    float echantillon (Coup& c) noexcept
    {
        const int rang = static_cast<int> (c.age % pas);
        if (rang == 0)
        {
            c.a = c.aSuivant;
            c.inc = c.incSuivant;
            controler (c);
        }
        const float w = static_cast<float> (rang) / static_cast<float> (pas);
        const float a = (c.a + (c.aSuivant - c.a) * w) * std::min (1.0f, static_cast<float> (c.age + 1) / (0.0005f * sr));
        c.phase += c.inc + (c.incSuivant - c.inc) * w;
        c.phase -= std::floor (c.phase);
        const float ph = 6.2831853f * c.phase;
        float x = std::sin (ph + 1.4f * c.r.forme * std::sin (ph)) * a;
        if (c.r.grain > 0.0f)
        {
            c.souffle.traite (bruit (c));
            x += c.souffle.bande * c.r.grain * a * 0.6f;
        }
        if (c.vClic > 1.0e-4f)
        {
            c.clic.traite (bruit (c));
            x += c.clic.bande * c.r.clic * c.vClic * 1.6f;
            c.vClic *= c.dClic;
        }
        x = (c.s1.tanh (x * c.g1 + c.biais) - c.repos) * c.c1;
        c.pic.traite (x);
        x += c.pic.bande * c.bosse;
        c.bas1.traite (x);
        x = c.s2.clip (c.bas1.bas * c.g2 * 0.7f);
        c.phaseSub += c.hertz / sr;
        c.phaseSub -= std::floor (c.phaseSub);
        x += c.aSub * std::sin (6.2831853f * c.phaseSub);
        c.haut.traite (x);
        x = c.haut.haut * c.gain * c.voile;
        if (c.pasVoile > 0.0f && (c.voile -= c.pasVoile) <= 0.0f)
            c.actif = false;
        ++c.age;
        return x;
    }

    float sr = 48000.0f;
    std::array<Coup, 4> coups {};
};
} // namespace humus
