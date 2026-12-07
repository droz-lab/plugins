#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <functional>
#include <map>
#include <mutex>

namespace ccb
{

/** Ou une brique DSP lit ses parametres (dans attach()).

    Par defaut : directement dans l'AudioProcessorValueTreeState de l'hote. CCB Rack
    installe une redirection pendant l'attache : les briques lisent alors des valeurs
    "relais" que le rack met a jour par petits blocs (valeur du potard + modulation des
    LFO). Rien n'est ecrit dans les parametres de l'hote : pas d'automation parasite.
    Utilise seulement depuis le fil de l'interface, au moment de l'attache. */
class ParamSource
{
public:
    using Redirect = std::function<std::atomic<float>* (const juce::String&)>;

    static std::atomic<float>* get (juce::AudioProcessorValueTreeState& state, const juce::String& id)
    {
        {
            const std::lock_guard<std::mutex> lock (mutex());
            auto it = redirects().find (&state);
            if (it != redirects().end())
                if (auto* p = it->second (id))
                    return p;
        }
        return state.getRawParameterValue (id);
    }

    static void setRedirect (juce::AudioProcessorValueTreeState& state, Redirect r)
    {
        const std::lock_guard<std::mutex> lock (mutex());
        redirects()[&state] = std::move (r);
    }

    static void clearRedirect (juce::AudioProcessorValueTreeState& state)
    {
        const std::lock_guard<std::mutex> lock (mutex());
        redirects().erase (&state);
    }

private:
    static std::mutex& mutex() { static std::mutex m; return m; }
    static std::map<juce::AudioProcessorValueTreeState*, Redirect>& redirects()
    {
        static std::map<juce::AudioProcessorValueTreeState*, Redirect> r;
        return r;
    }
};

/** Raccourci pour les briques. */
inline std::atomic<float>* rawParam (juce::AudioProcessorValueTreeState& state, const juce::String& id)
{
    return ParamSource::get (state, id);
}

} // namespace ccb
