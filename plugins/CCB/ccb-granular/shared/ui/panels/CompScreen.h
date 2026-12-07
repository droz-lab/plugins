#pragma once

#include "ui/CCBScreen.h"
#include "ui/CCBComponents.h"
#include "ui/CCBVuMeter.h"
#include "dsp/CompProcessor.h"

namespace ccb
{

/** Ecran de CCB Comp.
    A gauche : le grand vu-metre a aiguille (GR / IN / OUT).
    A droite : la courbe de transfert entree -> sortie, interactive :
      - le point de seuil se glisse horizontalement = Threshold ;
      - la partie au-dessus du seuil se glisse verticalement = Ratio
        (cranté 4 / 8 / 12 / 20 en FET) ;
      - un point lumineux montre le niveau courant sur la courbe ;
      - l'historique de la reduction de gain defile en fond. */
class CompScreen : public CCBScreen
{
public:
    CompScreen (juce::AudioProcessorValueTreeState&, const CompProcessor&, const juce::String& meterSourceID,
                juce::Colour accent);

    void advance (float seconds) override;
    /** Captures sans boucle de messages : fait avancer aussi le vu-metre et l'historique. */
    void stepMeters (float seconds) { vu.advance (seconds); history.push(); history.push(); }
    void paint (juce::Graphics&) override;
    void resized() override;

    /** Courbe statique affichee (dB in -> dB out), d'apres les reglages. Publique pour les tests. */
    static float staticOut (int mode, float inDb, float thrDb, float ratio, float kneeDb, bool allButtons);

private:
    struct Curve : public juce::Component, public juce::SettableTooltipClient
    {
        explicit Curve (CompScreen& o) : owner (o) {}
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override { hover = Target::none; repaint(); }

        enum class Target { none, threshold, ratio };
        Target hitTest (juce::Point<float>) const;
        juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced (36.0f, 18.0f).withTrimmedTop (6.0f); }
        float dbToX (float db) const;
        float dbToY (float db) const;

        CompScreen& owner;
        Target hover = Target::none, dragging = Target::none;
        juce::Point<float> last;
        float accum = 0.0f;
    };

    float param (const char* id) const;
    void setRatioFromDrag (float norm);

    juce::AudioProcessorValueTreeState& state;
    const CompProcessor& comp;
    CCBVuMeter vu;
    CCBChoice meterSource;
    CCBGrHistory history;
    Curve curve;
    float levelDb = -80.0f;

    static constexpr float minDb = -60.0f, maxDb = 6.0f;
};

} // namespace ccb
