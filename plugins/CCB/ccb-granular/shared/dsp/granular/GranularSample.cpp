#include "GranularSample.h"
#include "GranularTonal.h"

namespace ccb::granular
{

void SampleData::computePeaks()
{
    peaks.assign ((size_t) numPeaks * 2, 0.0f);
    const int n = numFrames(), chans = audio.getNumChannels();
    if (n <= 0 || chans <= 0)
        return;

    for (int p = 0; p < numPeaks; ++p)
    {
        const int a = (int) ((int64_t) p * n / numPeaks);
        const int b = juce::jmax (a + 1, (int) ((int64_t) (p + 1) * n / numPeaks));
        float lo = 0.0f, hi = 0.0f;
        for (int c = 0; c < chans; ++c)
        {
            const auto r = juce::FloatVectorOperations::findMinAndMax (audio.getReadPointer (c, a), juce::jmin (b, n) - a);
            lo = juce::jmin (lo, r.getStart());
            hi = juce::jmax (hi, r.getEnd());
        }
        peaks[(size_t) p * 2] = lo;
        peaks[(size_t) p * 2 + 1] = hi;
    }
}

juce::AudioFormatManager& formatManager()
{
    // WAV, AIFF, FLAC, Ogg, MP3 (JUCE_USE_MP3AUDIOFORMAT), CoreAudio sur Mac
    static juce::AudioFormatManager manager;
    static const bool registered = [] { manager.registerBasicFormats(); return true; }();
    juce::ignoreUnused (registered);
    return manager;
}

juce::String supportedWildcard()
{
    return "*.wav;*.wave;*.aif;*.aiff;*.flac;*.ogg;*.mp3";
}

bool isSupportedFile (const juce::File& f)
{
    return f.hasFileExtension ("wav;wave;aif;aiff;flac;ogg;mp3");
}

namespace
{
    SampleData::Ptr readFrom (juce::AudioFormatReader& reader, const juce::String& name, const juce::String& path)
    {
        if (reader.sampleRate <= 0.0 || reader.lengthInSamples <= 0)
            return nullptr;

        const auto maxFrames = (juce::int64) (reader.sampleRate * maxSampleSeconds);
        const int frames = (int) juce::jmin (reader.lengthInSamples, maxFrames);
        const int chans = juce::jlimit (1, 2, (int) reader.numChannels);

        SampleData::Ptr s = new SampleData();
        s->audio.setSize (chans, frames);
        s->audio.clear();
        if (! reader.read (&s->audio, 0, frames, 0, true, chans > 1))
            return nullptr;
        s->sampleRate = reader.sampleRate;
        s->name = name;
        s->path = path;
        s->computePeaks();
        return s;
    }
}

SampleData::Ptr loadSample (const juce::File& file, juce::String* error)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager().createReaderFor (file));
    if (reader == nullptr)
    {
        if (error != nullptr)
            *error = "Format illisible : " + file.getFileName();
        return nullptr;
    }
    auto s = readFrom (*reader, file.getFileName(), file.getFullPathName());
    if (s == nullptr && error != nullptr)
        *error = "Fichier vide ou illisible : " + file.getFileName();
    return s;
}

SampleData::Ptr loadEmbedded (const juce::MemoryBlock& flac, const juce::String& name, const juce::String& path)
{
    juce::FlacAudioFormat format;
    std::unique_ptr<juce::AudioFormatReader> reader (
        format.createReaderFor (new juce::MemoryInputStream (flac, false), true));
    return reader != nullptr ? readFrom (*reader, name, path) : nullptr;
}

bool encodeEmbedded (const SampleData& s, juce::MemoryBlock& out)
{
    out.reset();
    if (s.lengthSeconds() > maxEmbeddedSeconds || s.numFrames() <= 0)
        return false;

    // FLAC n'accepte pas toutes les frequences : on garde l'originale si possible
    juce::FlacAudioFormat format;
    const auto rates = format.getPossibleSampleRates();
    if (! rates.contains ((int) s.sampleRate))
        return false;

    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream> (out, false);
    const auto opts = juce::AudioFormatWriterOptions()
                          .withSampleRate (s.sampleRate)
                          .withNumChannels (s.audio.getNumChannels())
                          .withBitsPerSample (24);
    auto writer = format.createWriterFor (stream, opts);
    if (writer == nullptr)
        return false;
    const bool ok = writer->writeFromAudioSampleBuffer (s.audio, 0, s.numFrames());
    writer.reset();   // termine l'ecriture dans out
    return ok;
}

//==============================================================================
SampleBank::SampleBank()
{
    for (auto& c : current) c.store (nullptr);
    for (auto& w : warped) w.store (nullptr);
    for (auto& l : layers) l.store (nullptr);
}

void SampleBank::setLayers (int lane, juce::ReferenceCountedObjectPtr<SampleLayers> l)
{
    const juce::ScopedLock sl (lock);
    layers[(size_t) lane].store (l.get(), std::memory_order_release);
    retire (ownedLayers[(size_t) lane]);
    ownedLayers[(size_t) lane] = l;
}

juce::ReferenceCountedObjectPtr<SampleLayers> SampleBank::getSharedLayers (int lane) const
{
    const juce::ScopedLock sl (lock);
    return ownedLayers[(size_t) lane];
}

void SampleBank::setWarped (int lane, SampleData::Ptr w, int forVersion)
{
    const juce::ScopedLock sl (lock);
    if (forVersion != versions[(size_t) lane].load())
        return;   // le sample a change entre-temps
    // Couches calculees sur l'ancienne version warpee : perimees
    if (ownedLayers[(size_t) lane] != nullptr && ownedLayers[(size_t) lane]->source != owned[(size_t) lane].get())
    {
        layers[(size_t) lane].store (nullptr, std::memory_order_release);
        retire (ownedLayers[(size_t) lane]);
    }
    warped[(size_t) lane].store (w.get(), std::memory_order_release);
    retire (ownedWarped[(size_t) lane]);
    ownedWarped[(size_t) lane] = w;
}

SampleData::Ptr SampleBank::getSharedWarped (int lane) const
{
    const juce::ScopedLock sl (lock);
    return ownedWarped[(size_t) lane];
}

SampleBank::~SampleBank() = default;

void SampleBank::set (int lane, SampleData::Ptr sample)
{
    const juce::ScopedLock sl (lock);
    warped[(size_t) lane].store (nullptr, std::memory_order_release);
    layers[(size_t) lane].store (nullptr, std::memory_order_release);
    current[(size_t) lane].store (sample.get(), std::memory_order_release);
    retire (ownedLayers[(size_t) lane]);
    retire (ownedWarped[(size_t) lane]);
    retire (owned[(size_t) lane]);
    owned[(size_t) lane] = sample;
    ++versions[(size_t) lane];
}

SampleData::Ptr SampleBank::getShared (int lane) const
{
    const juce::ScopedLock sl (lock);
    return owned[(size_t) lane];
}

void SampleBank::collectGarbage()
{
    const juce::ScopedLock sl (lock);
    const auto now = juce::Time::getMillisecondCounter();
    retired.erase (std::remove_if (retired.begin(), retired.end(),
                                   [now] (const Retired& r) { return now - r.time > 2000; }),
                   retired.end());
}

} // namespace ccb::granular
