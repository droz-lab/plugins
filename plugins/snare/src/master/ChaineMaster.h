// Droz Snare : chaine FX (onglet FX), reprise de la chaine master de Patafill (yoy). Separee du moteur : elle depend
// de JUCE et des modules du CCB Rack.
// Gain d'entree, puis 9 modules dans l'ordre choisi (transient shaper, EQ 4 bandes CCB, compresseur de bus,
// OTT multibande CCB, saturation, reverb CCB, tilt, Haas, clipper), puis volume de sortie et limiteur a
// anticipation (seuil, plafond). Latence constante : celle du limiteur (1,5 ms), annoncee a l'hote.
// Les modules sont neutres au depart (allumes, sauf OTT et clipper qui colorent meme au neutre) ; l'interface
// allume un module des qu'on touche un de ses reglages.
#pragma once

#include "master/Dynamique.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <util/ScopeTap.h>

#include <droz/dsp.h>

#include <atomic>
#include <cstdint>
#include <memory>

namespace ccb
{
class EqProcessor;
class MultibandProcessor;
class ReverbProcessor;
} // namespace ccb

namespace snare
{
namespace fx
{
/** Modules deplacables (le gain d'entree reste en tete, la sortie et le limiteur a la fin). */
enum class Module : std::uint8_t { transient = 0, eq, comp, ott, sat, reverb, haas, clipper, tilt };
inline constexpr int nbModules = 9;

/** Ordre de la chaine, 4 bits par module (nibble i = module a la place i). */
using Ordre = std::uint64_t;
inline constexpr Ordre faireOrdre (const int (&m)[nbModules]) noexcept
{
    Ordre o = 0;
    for (int i = 0; i < nbModules; ++i)
        o |= static_cast<Ordre> (m[i]) << (4 * i);
    return o;
}
/** Comme Patafill : transient, EQ, comp, OTT, saturation, reverb, tilt, Haas, clipper. */
inline constexpr Ordre ordreDefaut = faireOrdre ({ 0, 1, 2, 3, 4, 5, 8, 6, 7 });
inline int moduleA (Ordre ordre, int place) noexcept { return static_cast<int> ((ordre >> (4 * place)) & 0xFu); }
inline bool ordreValide (Ordre ordre) noexcept
{
    int vu = 0;
    for (int i = 0; i < nbModules; ++i)
    {
        const int m = moduleA (ordre, i);
        if (m >= nbModules || (vu & (1 << m)) != 0)
            return false;
        vu |= 1 << m;
    }
    return (ordre >> (4 * nbModules)) == 0;
}

/** Mesures publiees par le fil audio pour les ecrans (cretes en dB, gardees jusqu'a la lecture). */
struct Mesures
{
    std::atomic<float> compEntree { -100.0f }, compReduction { 0.0f };
    std::atomic<float> satEntree { -100.0f }, satSortie { -100.0f };
    std::atomic<float> clipEntree { -100.0f }, limEntree { -100.0f }, limReduction { 0.0f }, sortie { -100.0f };
    std::atomic<float> ottBandes[3] { { 0.0f }, { 0.0f }, { 0.0f } };
    ccb::ScopeTap spectre { 1 << 14 }; // signal apres l'EQ

    /** Lit une crete et la remet au plancher (l'interface lit ~30 fois par seconde). */
    static float prendre (std::atomic<float>& a, float plancher) noexcept { return a.exchange (plancher); }
    static void garder (std::atomic<float>& a, float v) noexcept
    {
        float x = a.load (std::memory_order_relaxed);
        while (v > x && ! a.compare_exchange_weak (x, v, std::memory_order_relaxed))
        {
        }
    }
};
} // namespace fx

/** Reglages de la chaine, lus a chaque bloc (parametres fx_ de l'hote ; l'ordre vient de l'etat). */
struct ReglagesMaster
{
    fx::Ordre ordre = fx::ordreDefaut;
    float entreeDb = 0.0f;
    bool tsOn = true;
    float tsAttaque = 0.0f, tsMaintien = 0.0f;   // -1..1
    bool eqOn = true;
    float eqCoupeBas = 20.0f, eqB1Freq = 200.0f, eqB1Gain = 0.0f, eqB2Freq = 5000.0f, eqB2Gain = 0.0f, eqCoupeHaut = 20000.0f;
    float eqB1Q = 0.8f, eqB2Q = 0.8f;
    bool eqPenteBas = false, eqPenteHaut = false;
    bool compOn = true;
    float compSeuil = -18.0f, compRatio = 1.0f, compAttaque = 10.0f, compRelache = 120.0f, compGain = 0.0f, compGenou = 6.0f;
    bool ottOn = false;
    float ottMix = 0.0f, ottProfondeur = 0.8f, ottTemps = 0.3f, ottEntree = 0.0f, ottSortie = 0.0f; // 0..1, dB
    bool satOn = true;
    float satDrive = 0.0f, satMix = 0.5f;        // dB, 0..1
    bool revOn = true;
    float revDuree = 0.6f, revTaille = 0.5f, revMix = 0.0f, revPredelai = 10.0f, revLargeur = 1.0f, revAmorti = 6500.0f;
    // EQ de la reverb (signal mouille seulement), meme EQ que le module EQ ; a plat au depart
    bool revEqOn = true;
    float revEqCoupeBas = 20.0f, revEqB1Freq = 400.0f, revEqB1Gain = 0.0f, revEqB1Q = 0.8f, revEqB2Freq = 4000.0f,
          revEqB2Gain = 0.0f, revEqB2Q = 0.8f, revEqCoupeHaut = 20000.0f;
    bool revEqPenteBas = false, revEqPenteHaut = false;
    bool haasOn = true;
    float haasRetard = 0.0f;                     // ms, -20..20
    bool clipOn = false;
    float clipEntree = 0.0f, clipSeuil = 0.0f, clipGenou = 0.0f; // dB, dB, 0..1
    bool tiltOn = true;
    float tiltPente = 0.0f;                      // dB, -6..6
    bool limOn = true;
    float limPlafond = -0.3f, limSeuil = 0.0f;
    float sortieDb = 0.0f;
};

class ChaineMaster
{
public:
    ChaineMaster();
    ~ChaineMaster();

    void prepare (double sampleRate, int maxBlock);
    void reset();
    /** Traite L et R sur place. Jamais d'allocation. Sortie bornee et finie (limiteur et securite). */
    void traiter (float* L, float* R, int n, const ReglagesMaster& r) noexcept;
    /** Tout a l'etat cible, memoires videes (debut d'un rendu hors ligne : l'export sonne comme le coup joue). */
    void caler (const ReglagesMaster& r) noexcept;
    /** Mesures pour l'interface (nul : pas de mesure, rendu hors ligne). */
    void mesurer (fx::Mesures* m) noexcept { mesures = m; }
    int latence() const noexcept { return limiteur.latence(); }

    float reductionDb() const noexcept { return reduction.load (std::memory_order_relaxed); }

private:
    struct Lisse
    {
        droz::Smoother s;
        void prepare (double sr, float ms, float v) { s.reset (sr, ms); s.snap (v); }
        float next (float cible) noexcept { s.setTarget (cible); return s.next(); }
        void snap (float v) noexcept { s.snap (v); }
    };

    void bloc (float* g, float* d, int n, const ReglagesMaster& r) noexcept;
    void module (int m, float* g, float* d, int n, const ReglagesMaster& r, juce::AudioBuffer<float>& vue) noexcept;
    void reglerModules (const ReglagesMaster& r) noexcept;

    double sr = 48000.0;
    int maxBloc = 256;

    fx::TransientShaper shaper;
    std::unique_ptr<ccb::EqProcessor> eq;
    fx::Compresseur comp;
    std::unique_ptr<ccb::MultibandProcessor> ott;
    fx::Saturation sat;
    std::unique_ptr<ccb::ReverbProcessor> reverb;
    std::unique_ptr<ccb::EqProcessor> eqRev;     // EQ du signal mouille de la reverb
    juce::AudioBuffer<float> mouille;            // la reverb tourne 100 % mouillee ici ; le melange est fait apres l'EQ
    bool reverbAReprendre = false;               // reverb eteinte puis rallumee : memoire videe avant de reprendre
    fx::Clipper clipper;
    fx::Haas haas;
    fx::Tilt tilt;
    fx::Limiteur limiteur;

    Lisse onRev, mixRev;
    Lisse onTs, onComp, onSat, onClip, onHaas, onTilt, penteTilt, tsA, tsM, compGain, satDrive, satMix, clipEntree,
        clipSeuil, clipGenou, entree, sortie, plafond, seuilLim;
    fx::Mesures* mesures = nullptr;
    std::atomic<float> reduction { 0.0f };
};
} // namespace snare
