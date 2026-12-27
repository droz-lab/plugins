// Chaine master de Patafill, ordre fixe :
// transient shaper -> EQ 4 bandes (CCB Rack) -> compresseur de bus -> OTT (multibande CCB Rack) -> saturation
// -> reverb (CCB Rack) -> clipper (soft / hard) -> volume de sortie -> limiteur (seuil, plafond) -> securite.
// Mesures pour l'interface (niveaux, reductions, spectre apres l'EQ) : atomiques et file sans verrou.
// Les reglages continus sont lisses ; chaque module s'allume et s'eteint par un fondu.
#pragma once

#include "Dynamique.h"

#include <dsp/EqProcessor.h>
#include <dsp/MultibandProcessor.h>
#include <dsp/ReverbProcessor.h>

#include <droz/dsp.h>
#include <util/ScopeTap.h>

#include <atomic>
#include <cstdint>

#include <juce_audio_basics/juce_audio_basics.h>

namespace pf
{
/** Modules deplacables de la chaine (le gain d'entree reste en tete, la sortie et le limiteur a la fin). */
enum class Module : std::uint8_t { transient = 0, eq, comp, ott, sat, reverb, haas, clipper, hauteur, tilt };
inline constexpr int nbModules = 10;

/** Ordre de la chaine, 4 bits par module (nibble i = module a la place i). La hauteur part en tete, le tilt suit
    la reverb. */
using Ordre = std::uint64_t;
inline constexpr Ordre ordreDefaut = 0x7695432108ull;
inline int moduleA (Ordre ordre, int place) noexcept { return static_cast<int> ((ordre >> (4 * place)) & 0xFu); }
/** Vrai si l'ordre contient les `n` premiers modules une fois chacun (et rien au-dela). */
inline bool ordreValideN (Ordre ordre, int n) noexcept
{
    int vu = 0;
    for (int i = 0; i < n; ++i)
    {
        const int m = moduleA (ordre, i);
        if (m >= n || (vu & (1 << m)) != 0)
            return false;
        vu |= 1 << m;
    }
    return (ordre >> (4 * n)) == 0;
}
inline bool ordreValide (Ordre ordre) noexcept { return ordreValideN (ordre, nbModules); }
/** Ordre lu dans un etat. Anciens ordres : a 8 modules (sans la hauteur), la hauteur passe en tete ; a 9 (sans le
    tilt), le tilt se place juste apres la reverb. */
inline Ordre ordreDepuisEtat (std::int64_t v) noexcept
{
    auto o = static_cast<Ordre> (v);
    if (ordreValide (o))
        return o;
    if (o != 0 && ordreValideN (o, 8))
        o = (o << 4) | static_cast<Ordre> (Module::hauteur);
    if (o != 0 && ordreValideN (o, 9))
    {
        Ordre r = 0;
        int place = 0;
        for (int i = 0; i < 9; ++i)
        {
            const int m = moduleA (o, i);
            r |= static_cast<Ordre> (m) << (4 * place++);
            if (m == static_cast<int> (Module::reverb))
                r |= static_cast<Ordre> (Module::tilt) << (4 * place++);
        }
        return r;
    }
    return ordreDefaut;
}

struct ReglagesMaster
{
    Ordre ordre = ordreDefaut;
    float entreeDb = 0.0f;
    bool tsOn = true;
    float tsAttaque = 0.0f, tsMaintien = 0.0f;
    bool eqOn = true;
    float eqCoupeBas = 20.0f, eqB1Freq = 120.0f, eqB1Gain = 0.0f, eqB2Freq = 4000.0f, eqB2Gain = 0.0f, eqCoupeHaut = 20000.0f;
    float eqB1Q = 0.8f, eqB2Q = 0.8f;
    bool eqPenteBas = false, eqPenteHaut = false;
    bool compOn = true;
    float compSeuil = -18.0f, compRatio = 1.0f, compAttaque = 10.0f, compRelache = 120.0f, compGain = 0.0f, compGenou = 6.0f;
    bool ottOn = true;
    float ottMix = 0.0f, ottProfondeur = 0.8f, ottTemps = 0.3f, ottEntree = 0.0f, ottSortie = 0.0f;
    bool satOn = true;
    float satDrive = 0.0f, satMix = 0.5f;
    bool revOn = true;
    float revDuree = 0.6f, revTaille = 0.5f, revMix = 0.0f, revPredelai = 10.0f, revLargeur = 1.0f, revAmorti = 6500.0f;
    bool haasOn = true;
    float haasRetard = 0.0f;
    bool clipOn = true;
    float clipEntree = 0.0f, clipSeuil = 0.0f, clipGenou = 0.0f;
    bool limOn = true;
    float limPlafond = -0.3f, limSeuil = 0.0f;
    bool tiltOn = true;
    float tiltPente = 0.0f; // dB, -6..6 : > 0 plus brillant (aigus montes, graves baisses autour de 800 Hz)
    bool pitchOn = true;
    int pitchMode = 0; // toujours 0 (frequency shifter) : le pitch shifter est retire (vague 3), le parametre reste
    float pitchFreq = 0.0f, pitchDemi = 0.0f, pitchMix = 1.0f;
    float sortieDb = 0.0f;
};

/** Mesures publiees par le fil audio pour les ecrans des effets (cretes en dB, maintenues jusqu'a la lecture). */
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

class Master
{
public:
    Master();

    void prepare (double sampleRate, int maxBlock);
    void reset();
    /** Traite g et d (n echantillons) en place. */
    void process (float* g, float* d, int n, const ReglagesMaster& r) noexcept;
    /** Mesures pour l'interface (nul : pas de mesure, rendu hors ligne). */
    void mesurer (Mesures* m) noexcept { mesures = m; }
    int latence() const noexcept { return limiteur.latence(); }

    float reductionComp() const noexcept { return comp.reductionDb(); }
    float lireReductionLimiteur() noexcept { return limiteur.lireReduction(); }

private:
    struct Lisse
    {
        droz::Smoother s;
        void prepare (double sr, float ms, float v) { s.reset (sr, ms); s.snap (v); }
        float next (float cible) noexcept { s.setTarget (cible); return s.next(); }
    };

    double sr = 48000.0;
    int maxBloc = 512;

    void module (int m, float* g, float* d, int n, const ReglagesMaster& r, juce::AudioBuffer<float>& vue) noexcept;

    TransientShaper shaper;
    ccb::EqProcessor eq { "eq_" };
    Compresseur comp;
    ccb::MultibandProcessor ott;
    Saturation sat;
    ccb::ReverbProcessor reverb;
    Clipper clipper;
    Haas haas;
    Hauteur hauteur;
    Tilt tilt;
    Limiteur limiteur;

    Lisse onTs, onComp, onSat, onClip, onHaas, mouilleHauteur, pitchHz, onTilt, penteTilt, pitchDemi, tsA, tsM, compGain, satDrive, satMix, clipEntree, clipSeuil, clipGenou, entree,
        sortie, plafond, seuilLim;
    Mesures* mesures = nullptr;
    int modeHauteur = 0;
};
} // namespace pf
