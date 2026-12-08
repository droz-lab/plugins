// Ecriture d'audio (WAV, FLAC) avec l'interface de JUCE 9 (AudioFormatWriterOptions).
#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

namespace pf
{
inline bool ecrireAudio (juce::AudioFormat& format, std::unique_ptr<juce::OutputStream> flux, const juce::AudioBuffer<float>& a,
                         double sr, int bits)
{
    if (flux == nullptr)
        return false;
    const auto options = juce::AudioFormatWriterOptions {}.withSampleRate (sr).withNumChannels (a.getNumChannels()).withBitsPerSample (bits);
    auto w = format.createWriterFor (flux, options);
    return w != nullptr && w->writeFromAudioSampleBuffer (a, 0, a.getNumSamples());
}
} // namespace pf
