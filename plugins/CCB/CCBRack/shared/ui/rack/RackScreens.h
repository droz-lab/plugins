#pragma once

#include "RackScreen.h"
#include "RackSpectrum.h"

namespace ccb
{

/** Ecrans miniatures des tranches de CCB Rack. Tous ne connaissent que l'APVTS
    du rack et (pour les mesures) la brique DSP correspondante. */

/** Filter : spectre de la sortie en fond, courbe HP + LP, deux points
    (frequence / resonance ; molette ou Alt + haut / bas = pente). */
class FilterMiniScreen : public RackScreen
{
public:
    FilterMiniScreen (juce::AudioProcessorValueTreeState&, FilterProcessor&, std::function<double()> hostRate);
    void refresh() override { spectrum.update(); repaint(); }
protected:
    void paintContent (juce::Graphics&, juce::Rectangle<float>) override;
private:
    juce::AudioProcessorValueTreeState& state;
    RackSpectrum spectrum;
};

/** Comp : courbe entree -> sortie, point du coude (gauche / droite = Threshold), point au
    bout de la courbe (haut / bas = Ratio), niveau qui glisse sur la courbe, barre de reduction. */
class CompMiniScreen : public RackScreen
{
public:
    CompMiniScreen (juce::AudioProcessorValueTreeState&, const CompProcessor&);
    void refresh() override;
protected:
    juce::Rectangle<float> plotArea() const override;
    void paintContent (juce::Graphics&, juce::Rectangle<float>) override;
    void paintHandles (juce::Graphics&, juce::Rectangle<float>) override;
    /** Poignees posees sur la courbe : coude (seuil, seuil) et bout (0 dB, sortie). */
    juce::Point<float> handlePosition (int, juce::Rectangle<float>) const override;
private:
    juce::AudioProcessorValueTreeState& state;
    const CompProcessor& comp;
    float grShown = 0.0f, levelShown = -100.0f;
};

/** Crush : pad Rate (gauche / droite) / Bits (haut / bas), marches d'escalier. */
class CrushMiniScreen : public RackScreen
{
public:
    CrushMiniScreen (juce::AudioProcessorValueTreeState&);
protected:
    void paintContent (juce::Graphics&, juce::Rectangle<float>) override;
private:
    juce::AudioProcessorValueTreeState& state;
};

/** Delay : les echos (temps / feedback), une poignee sur le premier echo. */
class DelayMiniScreen : public RackScreen
{
public:
    DelayMiniScreen (juce::AudioProcessorValueTreeState&, const DelayProcessor&);
    void refresh() override;
protected:
    void paintContent (juce::Graphics&, juce::Rectangle<float>) override;
private:
    void updateAxis();
    juce::AudioProcessorValueTreeState& state;
    const DelayProcessor& delay;
    bool synced = true;
};

/** Reverb : la queue (Decay en largeur, Size en hauteur). */
class ReverbMiniScreen : public RackScreen
{
public:
    ReverbMiniScreen (juce::AudioProcessorValueTreeState&, const ReverbProcessor&);
protected:
    void paintContent (juce::Graphics&, juce::Rectangle<float>) override;
private:
    juce::AudioProcessorValueTreeState& state;
    const ReverbProcessor& reverb;
};

//==============================================================================
// Afficheurs des tranches etroites (pas de poignee : potards en dessous)

/** Distortion : courbe de transfert du mode courant. */
class DistortionMiniScreen : public RackScreen
{
public:
    DistortionMiniScreen (juce::AudioProcessorValueTreeState&);
protected:
    void paintContent (juce::Graphics&, juce::Rectangle<float>) override;
private:
    juce::AudioProcessorValueTreeState& state;
};

/** Tape : la bande qui ondule (wow / flutter) et le niveau. */
class TapeMiniScreen : public RackScreen
{
public:
    TapeMiniScreen (juce::AudioProcessorValueTreeState&, const TapeProcessor&, const RackEngine&);
    void refresh() override;
protected:
    void paintContent (juce::Graphics&, juce::Rectangle<float>) override;
private:
    juce::AudioProcessorValueTreeState& state;
    const TapeProcessor& tape;
    const RackEngine& engine;
    float phase = 0.0f, level = 0.0f;
    std::array<float, 48> trail {};
};

/** Noise : enveloppe du signal et niveau du bruit, en deux barres. */
class NoiseMiniScreen : public RackScreen
{
public:
    NoiseMiniScreen (juce::AudioProcessorValueTreeState&, const NoiseProcessor&);
    void refresh() override;
protected:
    void paintContent (juce::Graphics&, juce::Rectangle<float>) override;
private:
    juce::AudioProcessorValueTreeState& state;
    const NoiseProcessor& noise;
    float env = 0.0f, nz = 0.0f;
};

//==============================================================================
/** EQ : spectre en fond, courbe, 4 poignees (coupe-bas, cloche 1, cloche 2, coupe-haut).
    Molette ou Alt + haut / bas : Q des cloches, pente des coupes. */
class EqScreen : public RackScreen
{
public:
    EqScreen (juce::AudioProcessorValueTreeState&, const juce::String& prefix, ScopeTap& tap, std::function<double()> hostRate);
    void refresh() override { spectrum.update(); repaint(); }
protected:
    void paintContent (juce::Graphics&, juce::Rectangle<float>) override;
private:
    juce::AudioProcessorValueTreeState& state;
    EqProcessor::IDs ids;
    RackSpectrum spectrum;
};

/** Pad XY : quatre coins Warm / Vintage / Clean / Thin, un point. */
class XyPadScreen : public RackScreen
{
public:
    XyPadScreen (juce::AudioProcessorValueTreeState&, bool large);
protected:
    juce::Rectangle<float> plotArea() const override;
    void paintContent (juce::Graphics&, juce::Rectangle<float>) override;
private:
    juce::AudioProcessorValueTreeState& state;
    bool large;
};

} // namespace ccb
