#pragma once

#include "ui/CCBScreen.h"
#include <functional>
#include <vector>

namespace ccb
{

/** Ecran de CCB Tape : la fenetre d'une platine a bande.
    - deux bobines qui tournent (vitesse = Speed, irregularite = Wow et Flutter) ;
    - la forme d'onde de sortie s'imprime sur la bande a la tete de lecture et
      defile vers la bobine de droite : elle ondule avec le wow et rougeoie
      avec la saturation (Drive) ;
    - glisser horizontalement = Drive, verticalement = Wow. */
class TapeScreen : public CCBScreen
{
public:
    struct Source
    {
        std::function<float()> ips;          // 7.5 / 15 / 30
        std::function<float()> wowSignal;    // -1..1 (modulation instantanee du DSP)
        std::function<float()> wow;          // 0..1
        std::function<float()> flutter;      // 0..1
        std::function<float()> drive;        // 0..1
        std::function<bool()>  running;      // false = bypass
        std::function<int (float*, int)> readOutput;
        std::function<double()> hostRate;
    };

    TapeScreen (Source, juce::AudioProcessorValueTreeState&, const juce::String& driveID, const juce::String& wowID,
                juce::Colour accent);

    void advance (float seconds) override;
    void paint (juce::Graphics&) override;

private:
    struct Column { float lo = 0.0f, hi = 0.0f, wow = 0.0f, heat = 0.0f; };

    void drawReel (juce::Graphics&, juce::Point<float> c, float flangeR, float packR, float angle, bool lit) const;

    Source source;
    std::vector<float> pull;
    std::vector<Column> columns;      // anneau : la plus recente a la tete
    int newest = 0;
    float pending = 0.0f, accLo = 0.0f, accHi = 0.0f;
    int accCount = 0;
    float scroll = 0.0f;              // fraction de colonne deja defilee
    float angleL = 0.0f, angleR = 0.0f, motion = 1.0f, counter = 0.0f, clock = 0.0f;
    float lastWow = 0.0f;

    static constexpr int numColumns = 220;
};

} // namespace ccb
