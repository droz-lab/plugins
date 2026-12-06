#pragma once

#include "core/ShaperEngine.h"
#include "core/PatternStore.h"
#include "core/Generator.h"

namespace shaper
{

/** Identifiants des reglages d'une instance de Shaper (prefixe propre a chaque instance :
    "shp_" pour le plugin CCB Shaper, "lfo1_", "lfo2_"... pour les LFO de CCB Rack).
    Un identifiant vide = reglage absent dans cet hote. */
struct ParamIDs
{
    juce::String smooth, swing, slot, chaos, density, style, lockRhythm, lockLevel, lockShape, lockRatchet;
    static ParamIDs forPrefix (const juce::String& p)
    {
        return { p + "smooth", p + "swing", p + "slot", p + "chaos", p + "density", p + "style",
                 p + "lockRhythm", p + "lockLevel", p + "lockShape", p + "lockRatchet" };
    }
};

/** Ce dont l'interface du Shaper (grille, ecran, slots) a besoin de son hote :
    le plugin CCB Shaper, ou un LFO de CCB Rack. Fil de l'interface. */
class ShaperHost
{
public:
    virtual ~ShaperHost() = default;

    virtual PatternStore& getStore() = 0;
    virtual ShaperEngine& getEngine() = 0;
    virtual const ParamIDs& getIDs() const = 0;

    /** Ce qu'on entend / ce qui module : 0 = zone d'edition, 1..8 = slots. */
    virtual int getActiveSlot() const = 0;
    virtual void setActiveSlot (int slot) = 0;

    /** Genere un nouveau pattern dans la zone d'edition (annulable). */
    virtual void generate() = 0;

    /** Snap de la grille. */
    bool snap = true;
    /** Couleur de l'editeur (CCB Rack : celle du LFO). Transparente = rose de CCB Shaper. */
    juce::Colour accent;
};

} // namespace shaper
