// Tests du plugin entier : commandes MIDI, OSC (UDP local), etat (snapshots, bus, geste). ctest : cosmogony_plugin.
#include "PluginProcessor.h"

#include <cstdio>

namespace
{
int echecs = 0;
void verifier (bool ok, const char* nom)
{
    std::printf ("  %s  %s\n", ok ? "OK   " : "ECHEC", nom);
    if (! ok)
        ++echecs;
}

void blocs (PluginProcessor& p, int n, juce::MidiBuffer* midi = nullptr)
{
    juce::AudioBuffer<float> b (2, 512);
    juce::MidiBuffer vide;
    for (int i = 0; i < n; ++i)
    {
        p.processBlock (b, (i == 0 && midi != nullptr) ? *midi : vide);
        juce::Thread::sleep (1);
    }
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Plugin Cosmogony\n");

    PluginProcessor p;
    p.prepareToPlay (48000.0, 512);
    blocs (p, 2);

    { // Note 36 = drop (transport arrete : la montee part tout de suite)
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), 0);
        blocs (p, 1, &m);
        verifier (p.phaseDrop.load() != 0, "note 36 : drop lance");
        juce::MidiBuffer a;
        a.addEvent (juce::MidiMessage::noteOn (1, 37, (juce::uint8) 100), 0);
        blocs (p, 1, &a);
        verifier (p.phaseDrop.load() == 0, "note 37 : drop annule");
    }
    { // Snapshot garde depuis l'interface puis rappele par note 50 (case 3)
        p.envoyer ({ PluginProcessor::Ordre::sauverSnapshot, 2 });
        blocs (p, 2);
        verifier ((p.snapshotsPleins.load() >> 2) & 1u, "snapshot 3 garde");
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, 50, (juce::uint8) 100), 0);
        blocs (p, 1, &m);
        verifier (p.snapshotCourant.load() == 2, "note 50 : snapshot 3 rappele");
    }
    { // OSC
        if (p.portOsc() > 0)
        {
            juce::DatagramSocket s;
            droz::osc::Message drop ("/cosmo/drop");
            drop.f (1.0f);
            s.write ("127.0.0.1", p.portOsc(), drop.donnees(), drop.tailleOctets());
            droz::osc::Message bus ("/cosmo/bus/2");
            bus.f (0.25f);
            s.write ("127.0.0.1", p.portOsc(), bus.donnees(), bus.tailleOctets());
            for (int i = 0; i < 100 && p.messagesOsc() < 2; ++i)
                juce::Thread::sleep (10);
            blocs (p, 2);
            verifier (p.phaseDrop.load() != 0, "OSC /cosmo/drop");
            verifier (p.busVerrou[1].load() && std::abs (p.busValeur[1].load() - 0.25f) < 1e-6f, "OSC /cosmo/bus/2 0.25 : bus verrouille");

            // Retours vers la tablette (port 9101 de la machine qui a parle)
            juce::DatagramSocket tablette;
            if (tablette.bindToPort (Recepteur::portRetour))
            {
                droz::osc::Message coucou ("/cosmo/rien");
                tablette.write ("127.0.0.1", p.portOsc(), coucou.donnees(), coucou.tailleOctets());
                bool vu = false;
                char tampon[droz::osc::tailleMax];
                for (int i = 0; i < 100 && ! vu; ++i)
                {
                    if (tablette.waitUntilReady (true, 20) <= 0)
                        continue;
                    const int n = tablette.read (tampon, (int) sizeof (tampon), false);
                    droz::osc::Lecteur l (tampon, n);
                    vu = l.estAdresse ("/cosmo/etat/drop") && l.entier() != 0;
                }
                verifier (vu, "retour OSC /cosmo/etat/drop vers la tablette");
            }
        }
        else
            std::printf ("  (port OSC %d pris sur cette machine : tests OSC sautes)\n", PluginProcessor::portOscDefaut);
    }
    { // Etat : snapshots, bus et verrous retrouves dans une autre instance
        p.envoyer ({ PluginProcessor::Ordre::verrouBus, 5, 1, 0, 0.8f });
        blocs (p, 2);
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        PluginProcessor q;
        q.prepareToPlay (48000.0, 512);
        q.setStateInformation (etat.getData(), (int) etat.getSize());
        blocs (q, 2);
        verifier ((q.snapshotsPleins.load() >> 2) & 1u, "etat : snapshot 3 retrouve");
        verifier (q.busVerrou[5].load() && std::abs (q.busValeur[5].load() - 0.8f) < 1e-4f, "etat : verrou du bus 6 retrouve");
    }

    std::printf ("%s\n", echecs == 0 ? "cosmogony plugin : tout passe" : "cosmogony plugin : ECHEC");
    return echecs == 0 ? 0 : 1;
}
