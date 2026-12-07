#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <cmath>

namespace ccb::granular
{

/** Nombre de lanes (samples) de CCB Granular. */
constexpr int numLanes = 3;

/** Identifiants des parametres : STABLES A VIE, ne jamais les renommer.
    Globaux : prefixe "gran_". Lanes : prefixe "lane1_", "lane2_", "lane3_". */
namespace ids
{
    // --- Jeu -----------------------------------------------------------------
    inline constexpr const char* playMode  = "gran_playMode";   // Poly / Mono / Legato
    inline constexpr const char* voices    = "gran_voices";     // 1..16
    inline constexpr const char* glide     = "gran_glide";      // ms
    inline constexpr const char* master    = "gran_master";     // dB

    // --- Enveloppe AHDSR (courbes -1..+1, 0 = droite) ------------------------
    inline constexpr const char* envAttack  = "gran_envAttack";
    inline constexpr const char* envHold    = "gran_envHold";
    inline constexpr const char* envDecay   = "gran_envDecay";
    inline constexpr const char* envSustain = "gran_envSustain";
    inline constexpr const char* envRelease = "gran_envRelease";
    inline constexpr const char* envCurveA  = "gran_envCurveA";
    inline constexpr const char* envCurveD  = "gran_envCurveD";
    inline constexpr const char* envCurveR  = "gran_envCurveR";

    // --- Gamme (globale, pour l'alea quantifie) ------------------------------
    inline constexpr const char* scaleRoot = "gran_scaleRoot";  // Do..Si
    inline constexpr const char* scaleType = "gran_scaleType";  // liste, derniere = Perso
    inline constexpr const char* scaleMask = "gran_scaleMask";  // notes de la gamme Perso (12 bits)

    // --- Reglages d'une lane : suffixes, a combiner avec lane(i, suffix) -----
    inline constexpr const char* tuneSt  = "tuneSt";
    inline constexpr const char* tuneCt  = "tuneCt";
    inline constexpr const char* key     = "key";
    inline constexpr const char* volume  = "volume";
    inline constexpr const char* pan     = "pan";
    inline constexpr const char* mute    = "mute";
    inline constexpr const char* solo    = "solo";
    inline constexpr const char* position = "position";
    inline constexpr const char* scan    = "scan";
    inline constexpr const char* spray   = "spray";
    inline constexpr const char* size    = "size";
    inline constexpr const char* density = "density";
    inline constexpr const char* cloud   = "cloud";     // on = Nuage, off = Synchrone
    inline constexpr const char* window  = "window";
    inline constexpr const char* shape   = "shape";
    inline constexpr const char* pitch   = "pitch";
    inline constexpr const char* random  = "random";    // alea, en centiemes
    inline constexpr const char* quant   = "quant";     // Q : alea sur la gamme
    inline constexpr const char* octave  = "octave";    // -1..+1
    inline constexpr const char* reverse = "reverse";
    inline constexpr const char* spread  = "spread";
    inline constexpr const char* freeze  = "freeze";

    // v2 : synchro au tempo, zone de grains, grains colores
    inline constexpr const char* sync     = "sync";
    inline constexpr const char* sizeDiv  = "sizeDiv";    // taille en division (Sync)
    inline constexpr const char* densDiv  = "densDiv";    // un grain par division (Sync)
    inline constexpr const char* zoneStart = "zoneStart";
    inline constexpr const char* zoneEnd   = "zoneEnd";
    inline constexpr const char* colorDose = "colorDose";
    inline constexpr const char* colorInt  = "colorInt";
    inline constexpr const char* colorTape   = "colorTape";
    inline constexpr const char* colorCrush  = "colorCrush";
    inline constexpr const char* colorDrive  = "colorDrive";
    inline constexpr const char* colorFilter = "colorFilter";

    // v3 : warp
    inline constexpr const char* warp     = "warp";
    inline constexpr const char* warpMode = "warpMode";   // Beats / Tones / Texture / Complex
    inline constexpr const char* bpm      = "bpm";        // tempo d'origine du sample
    inline constexpr const char* grid     = "grid";       // sous-division de l'aimant

    // Retours du premier essai
    inline constexpr const char* lowCut  = "lowCut";      // filtre de lane : coupe-bas (Hz)
    inline constexpr const char* highCut = "highCut";     // filtre de lane : coupe-haut (Hz)
    inline constexpr const char* fold    = "fold";        // lane repliee (interface)
    inline constexpr const char* tonal   = "tonal";       // -1 = transitoires seules, 0 = original, +1 = tonal seul
    inline constexpr const char* trim    = "trim";        // volume du sample (dB)

    /** "lane2_size"... (lane de 0 a 2). */
    inline juce::String lane (int laneIndex, const char* suffix)
    {
        return "lane" + juce::String (laneIndex + 1) + "_" + suffix;
    }
}

enum class PlayMode { poly = 0, mono = 1, legato = 2 };
enum class WarpMode { beats = 0, tones = 1, texture = 2, complex = 3 };
enum class GrainColour { none = -1, tape = 0, crush = 1, drive = 2, filter = 3 };

/** Divisions de temps (Sync) : nom et duree en temps (noires). */
struct Division { const char* name; double beats; };
const std::array<Division, 10>& divisions();
/** Sous-divisions de la grille du warp (aimant). */
const std::array<Division, 8>& gridDivisions();
/** Scan synchronise : multiples de la vitesse du tempo. */
constexpr std::array<float, 6> syncScanMultiples { 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f };
/** Scan (reglage -1..+1) en Sync : multiple signe (0 = Arret). */
inline float syncScanMultiple (float v) noexcept
{
    constexpr float dead = 0.05f;
    const float a = std::abs (v);
    if (a < dead)
        return 0.0f;
    const int k = juce::jlimit (0, 5, (int) ((a - dead) / (1.0f - dead) * 6.0f));
    return std::copysign (syncScanMultiples[(size_t) k], v);
}

/** Position (0..1) ramenee dans la zone [z0, z1] (en bouclant). */
inline double wrapIntoZone (double x, double z0, double z1) noexcept
{
    const double w = juce::jmax (0.005, z1 - z0);
    const double u = (x - z0) / w;
    return z0 + (u - std::floor (u)) * w;
}
enum class Window { hann = 0, gauss = 1, triangle = 2, trapeze = 3, percu = 4 };
constexpr int numWindows = 5;
constexpr int maxVoices = 16;

//==============================================================================
// Courbes partagees entre le DSP et l'affichage

/** Segment d'enveloppe courbe : t (0..1) -> 0..1. c = -1..+1, 0 = droite.
    Meme formule que l'ecran de l'enveloppe (la poignee au milieu du segment
    est a la hauteur curve (0.5, c)). */
inline float envCurve (float t, float c) noexcept
{
    t = juce::jlimit (0.0f, 1.0f, t);
    return std::pow (t, std::exp2 (-3.0f * c));
}

/** Inverse a mi-segment : courbe c telle que envCurve (0.5, c) == fraction. */
inline float curveForMidpoint (float fraction) noexcept
{
    fraction = juce::jlimit (0.004f, 0.996f, fraction);
    const float e = std::log (fraction) / std::log (0.5f);
    return juce::jlimit (-1.0f, 1.0f, -std::log2 (e) / 3.0f);
}

/** Scan : reglage -1..+1 -> vitesse (multiple de la vitesse normale).
    Zone morte au centre (Arret), course quadratique (fine pres de zero), x4 en butee. */
inline float scanSpeed (float v) noexcept
{
    constexpr float dead = 0.05f;
    const float a = std::abs (v);
    if (a < dead)
        return 0.0f;
    const float u = (a - dead) / (1.0f - dead);
    return std::copysign (4.0f * u * u, v);
}

/** Octave : reglage -1..+1 -> probabilite (0..1) et sens (-1 / +1). */
inline float octaveProbability (float v) noexcept
{
    constexpr float dead = 0.05f;
    const float a = std::abs (v);
    return a < dead ? 0.0f : (a - dead) / (1.0f - dead);
}

//==============================================================================
// Gammes

struct ScaleDef { const char* name; int mask; };   // bit n = intervalle de n demi-tons

/** Liste affichee (le dernier, Perso, utilise scaleMask). */
const std::array<ScaleDef, 17>& scales();
inline int persoScaleIndex() { return (int) scales().size() - 1; }
juce::StringArray scaleNames();
juce::StringArray noteNames();   // Do, Do#, Re...

/** Masque effectif (12 bits, relatif a la tonique) pour un type et le masque Perso.
    La tonique est toujours comprise. */
int effectiveScaleMask (int scaleType, int persoMask) noexcept;

/** Note (MIDI, fractionnaire) arrondie a la note de la gamme la plus proche.
    root : 0 = Do ; mask : relatif a la tonique. */
float quantizeToScale (float midiNote, int root, int mask) noexcept;

//==============================================================================
/** Declare tous les parametres de CCB Granular (globaux + 3 lanes). */
void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

} // namespace ccb::granular
