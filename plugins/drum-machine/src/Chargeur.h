// Lit et pese les samples en arriere-plan : la carte ne se fige jamais. Seul le dernier demande compte, les autres
// s'oublient ; ceux qu'on survole sont prepares d'avance. Les derniers lus restent prets.
#pragma once

#include "Dossiers.h"
#include "Modele.h"

#include <juce_events/juce_events.h>

#include <list>

namespace ddm
{
class Chargeur : private juce::Thread, private juce::AsyncUpdater
{
public:
    Chargeur() : juce::Thread ("Droz Drum Machine : lecture") {}
    ~Chargeur() override { stopThread (-1); cancelPendingUpdate(); } // jamais de force

    /** Le sample demande par vouloir() est pret, ou illisible (audio nullptr). Fil des messages. */
    std::function<void (const EchantillonPtr&, const SamplePret&)> pret;

    /** Deja pret ? Fil des messages. nullptr sinon. */
    std::shared_ptr<const SamplePret> trouver (const juce::String& chemin)
    {
        std::shared_ptr<const SamplePret> r;
        {
            const juce::ScopedLock l (verrou);
            const auto i = std::find_if (gardes.begin(), gardes.end(), [&chemin] (const auto& q) { return q->chemin == chemin; });
            if (i == gardes.end())
                return nullptr;
            r = *i;
            gardes.splice (gardes.begin(), gardes, i);
        }
        if (r->ajour()) // le disque, hors du verrou
            return r;
        const juce::ScopedLock l (verrou);
        gardes.remove (r);
        return nullptr;
    }
    /** Le lire des que possible. Remplace la demande d'avant. */
    void vouloir (EchantillonPtr s) { poser (demande, std::move (s)); }
    /** Le preparer si rien d'autre n'attend. */
    void prevoir (EchantillonPtr s) { poser (prevu, std::move (s)); }
    void oublier()
    {
        const juce::ScopedLock l (verrou);
        demande = prevu = nullptr;
        fini = {};
    }
    /** Rend tout de suite un sample deja pret (l'horloge de l'interface l'appelle aussi). */
    void livrer() { handleUpdateNowIfNeeded(); }
    static SampleChoisi choix (const Echantillon& s) { return { juce::File (s.chemin), s.nom, s.famille, s.e }; }

private:
    void poser (EchantillonPtr& ou, EchantillonPtr s)
    {
        {
            const juce::ScopedLock l (verrou);
            ou = std::move (s);
        }
        if (! isThreadRunning())
            startThread (juce::Thread::Priority::normal);
        notify();
    }

    void run() override
    {
        while (! threadShouldExit())
        {
            EchantillonPtr s;
            bool voulu = false;
            {
                const juce::ScopedLock l (verrou);
                voulu = demande != nullptr;
                s = std::exchange (voulu ? demande : prevu, nullptr);
            }
            if (s == nullptr)
            {
                wait (-1);
                continue;
            }
            auto r = trouver (s->chemin);
            if (r == nullptr)
            {
                r = std::make_shared<const SamplePret> (preparerSample (choix (*s)));
                const juce::ScopedLock l (verrou);
                if (r->audio != nullptr)
                    gardes.push_front (r);
                size_t octets = 0;
                for (auto i = gardes.begin(); i != gardes.end();)
                {
                    octets += (size_t) (*i)->audio->audio.getNumSamples() * (size_t) (*i)->audio->audio.getNumChannels() * sizeof (float);
                    i = octets > tailleMax && i != gardes.begin() ? gardes.erase (i) : std::next (i);
                }
            }
            if (voulu)
            {
                {
                    const juce::ScopedLock l (verrou);
                    fini = { s, r };
                }
                triggerAsyncUpdate();
            }
        }
    }

    void handleAsyncUpdate() override
    {
        std::pair<EchantillonPtr, std::shared_ptr<const SamplePret>> f;
        {
            const juce::ScopedLock l (verrou);
            if (demande != nullptr) // on vise deja un autre son
                return;
            f = std::exchange (fini, {});
        }
        if (f.first != nullptr && pret)
            pret (f.first, *f.second);
    }

    static constexpr size_t tailleMax = 48u << 20; // 48 Mo de samples prets
    juce::CriticalSection verrou;
    EchantillonPtr demande, prevu;
    std::pair<EchantillonPtr, std::shared_ptr<const SamplePret>> fini;
    std::list<std::shared_ptr<const SamplePret>> gardes; // le plus recent d'abord
};
} // namespace ddm
