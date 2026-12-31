#pragma once
// Banc d'essai : le vrai AudioProcessor et le vrai AudioProcessorValueTreeState de JUCE, sans la partie fenetre.
// Les rattachements aux potards (Slider, ComboBox, Button) existent de nom seulement : aucune fenetre ne s'ouvre ici.
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>
#include <juce_data_structures/juce_data_structures.h>

namespace juce
{
class Slider {};
class ComboBox {};
class Button {};
template <typename Controle>
struct RattachementVide
{
    RattachementVide (RangedAudioParameter&, Controle&, UndoManager* = nullptr) {}
};
using SliderParameterAttachment = RattachementVide<Slider>;
using ComboBoxParameterAttachment = RattachementVide<ComboBox>;
using ButtonParameterAttachment = RattachementVide<Button>;

class AudioProcessorEditor
{
public:
    virtual ~AudioProcessorEditor() = default;
};
}
#include <juce_audio_processors/utilities/juce_AudioProcessorValueTreeState.h>
