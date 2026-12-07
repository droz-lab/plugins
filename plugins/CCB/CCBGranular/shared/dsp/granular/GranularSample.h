#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <vector>

namespace ccb::granular
{

/** Un sample charge dans une lane : audio decode (1 ou 2 canaux), sa frequence
    d'origine, son nom et un resume de la forme d'onde pour l'affichage.
    Immuable une fois construit : le fil audio le lit sans verrou. */
struct SampleData : public juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<SampleData>;

    juce::AudioBuffer<float> audio;
    double sampleRate = 44100.0;
    juce::String name;          // nom du fichier
    juce::String path;          // chemin d'origine (peut ne plus exister)
    std::vector<float> peaks;   // numPeaks paires (min, max), canaux melanges
    /** Version warpee : tempo auquel elle a ete calculee (0 = sample d'origine). */
    double warpTempo = 0.0;

    static constexpr int numPeaks = 2048;

    int numFrames() const noexcept { return audio.getNumSamples(); }
    double lengthSeconds() const noexcept { return numFrames() / sampleRate; }

    /** Calcule le resume (peaks) a partir de l'audio. */
    void computePeaks();
};

struct SampleLayers;

/** Formats lisibles : WAV, AIFF, FLAC, Ogg et MP3. */
juce::AudioFormatManager& formatManager();

/** Extensions acceptees au glisser-deposer ("*.wav;*.aif;..."). */
juce::String supportedWildcard();
bool isSupportedFile (const juce::File&);

/** Longueur maximale chargee (au-dela, le sample est tronque). */
constexpr double maxSampleSeconds = 600.0;
/** Longueur maximale embarquee dans le projet (au-dela : seul le chemin est garde). */
constexpr double maxEmbeddedSeconds = 90.0;

/** Decode un fichier. nullptr si illisible. Fil quelconque (pas le fil audio). */
SampleData::Ptr loadSample (const juce::File& file, juce::String* error = nullptr);
/** Decode un sample embarque (FLAC) dans un projet. */
SampleData::Ptr loadEmbedded (const juce::MemoryBlock& flac, const juce::String& name, const juce::String& path);
/** Encode un sample en FLAC 24 bits pour l'embarquer dans le projet. */
bool encodeEmbedded (const SampleData& s, juce::MemoryBlock& out);

//==============================================================================
/** Les trois emplacements de samples, partages entre l'interface et le fil audio.

    Le fil audio lit get(i) (un pointeur atomique) en debut de bloc et ne le garde
    que le temps du bloc. Les samples remplaces restent en vie quelques secondes
    dans une corbeille, videe par collectGarbage() depuis le fil de l'interface :
    aucune liberation de memoire dans le fil audio. */
class SampleBank
{
public:
    SampleBank();
    ~SampleBank();

    /** Fil audio : sample courant d'une lane (ou nullptr). */
    const SampleData* get (int lane) const noexcept { return current[(size_t) lane].load (std::memory_order_acquire); }
    /** Fil audio : version warpee du sample courant (ou nullptr si pas encore calculee). */
    const SampleData* getWarped (int lane) const noexcept { return warped[(size_t) lane].load (std::memory_order_acquire); }
    /** Fil audio : couches tonal / transitoires (ou nullptr). Valables si layers->source est le sample joue. */
    const SampleLayers* getLayers (int lane) const noexcept { return layers[(size_t) lane].load (std::memory_order_acquire); }
    void setLayers (int lane, juce::ReferenceCountedObjectPtr<SampleLayers> l);
    juce::ReferenceCountedObjectPtr<SampleLayers> getSharedLayers (int lane) const;

    /** Fil interface / chargement : installe un sample (nullptr = vider la lane).
        La version warpee est effacee (elle sera recalculee). */
    void set (int lane, SampleData::Ptr sample);
    /** Installe la version warpee, si elle correspond toujours au sample courant. */
    void setWarped (int lane, SampleData::Ptr warpedSample, int forVersion);
    SampleData::Ptr getSharedWarped (int lane) const;
    /** Copie partagee du sample courant (interface, sauvegarde). */
    SampleData::Ptr getShared (int lane) const;

    /** Libere les samples remplaces depuis plus de 2 s (fil interface). */
    void collectGarbage();

    /** Incremente a chaque changement de sample (l'interface se redessine). */
    int getVersion (int lane) const noexcept { return versions[(size_t) lane].load(); }

private:
    struct Retired { juce::ReferenceCountedObjectPtr<juce::ReferenceCountedObject> object; juce::uint32 time; };

    template <typename P> void retire (P& slot)
    {
        if (slot != nullptr)
            retired.push_back ({ juce::ReferenceCountedObjectPtr<juce::ReferenceCountedObject> (slot.get()), juce::Time::getMillisecondCounter() });
        slot = nullptr;
    }
    std::array<std::atomic<SampleLayers*>, 3> layers {};
    std::array<juce::ReferenceCountedObjectPtr<SampleLayers>, 3> ownedLayers;

    std::array<std::atomic<SampleData*>, 3> current {}, warped {};
    std::array<SampleData::Ptr, 3> owned, ownedWarped;
    std::array<std::atomic<int>, 3> versions {};
    std::vector<Retired> retired;
    juce::CriticalSection lock;
};

} // namespace ccb::granular
