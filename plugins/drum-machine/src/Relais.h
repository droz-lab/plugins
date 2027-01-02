// Un reglage du sequenceur, montre a l'hote par la Drum Machine : meme plage, meme texte, meme valeur. La valeur vit dans
// le sequenceur (et dans son etat) ; le relais ne garde rien.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace ddm
{
class Relais final : public juce::RangedAudioParameter, private juce::AudioProcessorParameter::Listener
{
public:
    explicit Relais (juce::RangedAudioParameter& s)
        : RangedAudioParameter (juce::ParameterID { "seq_" + s.paramID, 1 }, juce::String::fromUTF8 ("Séq : ") + nomIci (s),
                                juce::AudioProcessorParameterWithIDAttributes().withLabel (s.getLabel())),
          source (s)
    {
        source.addListener (this);
    }
    /** Avant que le sequenceur ne disparaisse : l'hote detruit ses reglages apres lui. */
    void detacher() { source.removeListener (this); }

    const juce::NormalisableRange<float>& getNormalisableRange() const override { return source.getNormalisableRange(); }
    float getValue() const override { return source.getValue(); }
    void setValue (float v) override
    {
        if (juce::exactlyEqual (v, source.getValue()))
            return;
        const bool avant = pose.exchange (true); // l'hote sait deja
        source.setValueNotifyingHost (v);
        pose = avant;
    }
    float getDefaultValue() const override { return source.getDefaultValue(); }
    int getNumSteps() const override { return source.getNumSteps(); }
    bool isDiscrete() const override { return source.isDiscrete(); }
    bool isBoolean() const override { return source.isBoolean(); }
    juce::String getText (float v, int n) const override { return source.getText (v, n); }
    float getValueForText (const juce::String& t) const override { return source.getValueForText (t); }

private:
    void parameterValueChanged (int, float v) override
    {
        if (! pose.load())
            sendValueChangedMessageToListeners (v);
    }
    void parameterGestureChanged (int, bool debut) override
    {
        if (debut)
            beginChangeGesture();
        else
            endChangeGesture();
    }

    /** Les noms de la Drum Machine, quand ils different de ceux du sequenceur seul. */
    static juce::String nomIci (const juce::RangedAudioParameter& s)
    {
        return s.paramID == "energie" ? juce::String ("Frappe") : s.paramID == "variation" ? juce::String ("Ornements")
             : s.paramID == "intensite_visee" ? juce::String::fromUTF8 ("Intensité de Varier") : s.getName (100);
    }
    juce::RangedAudioParameter& source;
    std::atomic<bool> pose { false };
};
} // namespace ddm
