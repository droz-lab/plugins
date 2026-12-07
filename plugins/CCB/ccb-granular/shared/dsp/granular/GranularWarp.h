#pragma once

#include "GranularParams.h"
#include "GranularSample.h"
#include <vector>

namespace ccb::granular
{

/** Marqueur de warp : un endroit du sample (secondes) epingle sur un temps (noires). */
struct WarpMarker
{
    double src = 0.0;    // secondes dans le sample d'origine
    double beat = 0.0;   // position musicale, en temps
};

/** Correspondance temps musical <-> sample, lineaire par morceaux entre les marqueurs.
    Les marqueurs sont tries et strictement croissants dans les deux axes ;
    le premier est (0, 0) et le dernier est la fin du sample. */
class WarpMap
{
public:
    WarpMap() = default;
    explicit WarpMap (std::vector<WarpMarker> m) : markers (std::move (m)) {}

    double srcAtBeat (double beat) const noexcept;
    double beatAtSrc (double src) const noexcept;
    double totalBeats() const noexcept { return markers.empty() ? 0.0 : markers.back().beat; }
    const std::vector<WarpMarker>& get() const noexcept { return markers; }

    /** Marqueurs par defaut : debut et fin, au tempo donne. */
    static std::vector<WarpMarker> defaults (double lengthSeconds, double bpm);
    /** Remet de l'ordre : tri, doublons retires, debut et fin garantis. */
    static std::vector<WarpMarker> sanitise (std::vector<WarpMarker> m, double lengthSeconds);

private:
    std::vector<WarpMarker> markers;
};

/** Analyse d'un sample : transitoires (secondes) et tempo estime. */
struct WarpAnalysis
{
    std::vector<double> transients;
    double bpm = 120.0;
};

/** Detecte les attaques et estime le tempo (fil quelconque, pas le fil audio).
    Si le sample ressemble a une boucle, le tempo est ajuste pour tomber sur un
    nombre entier de temps. */
WarpAnalysis analyseSample (const SampleData& s);

/** Calcule la version "warpee" d'un sample : sa duree devient (dernier temps) a
    hostBpm, chaque marqueur tombe sur son temps. Hors temps reel (arriere-plan).
    Le resultat porte warpTempo = hostBpm. */
SampleData::Ptr renderWarp (const SampleData& source, const WarpMap& map, WarpMode mode, double hostBpm,
                            const std::vector<double>& transients);

} // namespace ccb::granular
