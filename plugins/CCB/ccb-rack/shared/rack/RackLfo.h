#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "shaper/ShaperHost.h"
#include <atomic>

namespace ccb
{

/** Un LFO de CCB Rack : un CCB Shaper complet (grille a pas, formes, ratchets, swing,
    smooth, generateur par styles avec Chaos / Densite, verrous, annuler / retablir,
    8 slots) qui, au lieu de couper le volume, sort une valeur 0..1 calee sur le tempo
    de l'hote. Cette valeur module les potards qu'on lui affecte.

    Reglages (prefixe "lfo1_", "lfo2_", "lfo3_") : smooth, swing, slot, et le
    generateur (chaos, density, style, verrous). */
class RackLfo : public shaper::ShaperHost
{
public:
    static constexpr int numLfos = 3;

    explicit RackLfo (int index);

    static juce::String prefix (int index) { return "lfo" + juce::String (index + 1) + "_"; }
    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout&, int index);
    void attach (juce::AudioProcessorValueTreeState&);

    //==========================================================================
    // ShaperHost (fil de l'interface)
    shaper::PatternStore& getStore() override { return store; }
    shaper::ShaperEngine& getEngine() override { return engine; }
    const shaper::ParamIDs& getIDs() const override { return ids; }
    int getActiveSlot() const override;
    void setActiveSlot (int slot) override;
    void generate() override;

    int getIndex() const noexcept { return index; }

    //==========================================================================
    // Fil audio
    void prepare (double sampleRate, int maxBlock);
    /** Ecrit n valeurs de la courbe (0..1). */
    void render (float* dest, int n, const shaper::ShaperEngine::Transport&) noexcept;
    float getCurrentValue() const noexcept { return engine.getCurrentValue(); }

    //==========================================================================
    // Sauvegarde (patterns, snap)
    juce::ValueTree toTree() const;
    void fromTree (const juce::ValueTree&);
    /** Patterns de depart (slots vides) : LFO 1 = un Pluck, LFO 2 = un Euclide, LFO 3 = un sinus. */
    void resetPatterns();
    /** Pattern de depart de chaque LFO. */
    static shaper::Pattern defaultPattern (int index);
    /** Style du generateur au depart (suit le pattern de depart). */
    static int defaultStyle (int index);

    /** Le de : une forme au hasard dans la zone d'edition, sans ouvrir l'editeur. Tirage
        pondere (Gate, Pluck, Euclide plus souvent que Stutter, Broken, Glitch, Pompe) ; le
        style tire devient celui du generateur, et le LFO joue la zone d'edition. */
    void randomShape();
    /** Style tire par le de (pondere). Public pour les tests. */
    static shaper::Generator::Style pickDiceStyle (juce::Random&);

private:
    int index;
    shaper::ParamIDs ids;
    shaper::PatternStore store;
    shaper::ShaperEngine engine;
    juce::AudioProcessorValueTreeState* state = nullptr;
    std::atomic<float>* pSmooth = nullptr, *pSwing = nullptr, *pSlot = nullptr;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackLfo)
};

} // namespace ccb
