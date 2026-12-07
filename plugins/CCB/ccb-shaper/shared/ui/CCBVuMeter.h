#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace ccb
{

/** Grand vu-metre a aiguille, fenetre de verre rayee, retroeclairee au neon.

    Vraie balistique VU : l'aiguille est un systeme masse-ressort amorti
    (~300 ms pour atteindre la valeur, leger depassement de ~1 %), et sa
    deviation est proportionnelle a la tension, comme sur l'appareil.

    Trois sources : reduction de gain (aiguille au repos sur 0, part vers la
    gauche), niveau d'entree, niveau de sortie (0 VU = -18 dBFS RMS).
    Ne connait pas le DSP : il lit ses valeurs par des fonctions (atomiques
    cote processeur), donc aucun verrou avec le fil audio. */
class CCBVuMeter : public juce::Component, private juce::Timer
{
public:
    enum class Source { gainReduction = 0, input = 1, output = 2 };

    struct Feed
    {
        std::function<float()> grDb;      // dB positifs
        std::function<float()> inDb;      // dBFS RMS
        std::function<float()> outDb;     // dBFS RMS
        std::function<int()>   source;    // 0 GR, 1 IN, 2 OUT
        std::function<bool()>  lit;       // false = bypass : le retroeclairage baisse
    };

    explicit CCBVuMeter (Feed feed, juce::Colour accent);
    ~CCBVuMeter() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;

    /** Fait avancer la balistique (appele par le minuteur ; public pour les captures). */
    void advance (float seconds);

    static constexpr float referenceDbfs = -18.0f;  // 0 VU

private:
    void timerCallback() override;
    float targetDeflection() const;
    static float deflectionForVu (float vuDb);
    juce::Point<float> pivot() const;
    float angleFor (float deflection) const;

    Feed feed;
    juce::Colour accent;
    float pos = 0.0f, vel = 0.0f;     // deviation 0..1.08 et vitesse
    float flicker = 1.0f, flickerTarget = 1.0f;
    double lastTime = 0.0;
    juce::Random rng { 0x5eed };
    juce::Image scratches;            // rayures pre-calculees (graine fixe)
    juce::Rectangle<float> glass;
};

/** Petit historique defilant de la reduction de gain, facon oscilloscope
    a phosphore : on voit la compression respirer. */
class CCBGrHistory : public juce::Component, private juce::Timer
{
public:
    struct Feed
    {
        std::function<float()> grDb;
        std::function<float()> inDb;
    };

    CCBGrHistory (Feed feed, juce::Colour accent);
    ~CCBGrHistory() override;

    void paint (juce::Graphics&) override;
    void visibilityChanged() override;

    /** Ajoute un point (appele par le minuteur ; public pour les captures). */
    void push();

    static constexpr int numPoints = 240;     // ~4 s a 60 images/s
    static constexpr float rangeDb = 20.0f;

private:
    void timerCallback() override;

    Feed feed;
    juce::Colour accent;
    float gr[numPoints] {}, level[numPoints] {};
    int write = 0;
};

} // namespace ccb
