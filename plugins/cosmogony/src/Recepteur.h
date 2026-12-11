// Recepteur OSC de Cosmogony (TouchOSC, Launchpad via passerelle, autres machines du reseau).
// Un fil a lui ecoute un port UDP (9100 par defaut) et transforme chaque message en commande ou en reglage.
// Jamais sur le fil audio : les commandes passent par la file sans verrou du processeur.
#pragma once

#include <juce_core/juce_core.h>
#include <droz/osc.h>

#include <functional>

class Recepteur final : private juce::Thread
{
public:
    /** Appelee sur le fil du recepteur pour chaque message lisible. */
    using Traitement = std::function<void (droz::osc::Lecteur&)>;

    explicit Recepteur (Traitement t) : juce::Thread ("Cosmogony OSC"), traitement (std::move (t)) {}
    ~Recepteur() override { arreter(); }

    /** Ouvre le port. Faux s'il est deja pris (un autre Cosmogony ecoute : il mene). */
    bool ecouter (int port)
    {
        arreter();
        socket = std::make_unique<juce::DatagramSocket> (false);
        if (! socket->bindToPort (port))
        {
            socket.reset();
            portOuvert = 0;
            return false;
        }
        portOuvert = port;
        startThread();
        return true;
    }

    void arreter()
    {
        signalThreadShouldExit();
        if (socket != nullptr)
            socket->shutdown();
        stopThread (1000);
        socket.reset();
        portOuvert = 0;
    }

    int port() const noexcept { return portOuvert; }
    uint32_t recus() const noexcept { return nbRecus.load(); }

private:
    void run() override
    {
        char tampon[droz::osc::tailleMax];
        while (! threadShouldExit() && socket != nullptr)
        {
            if (socket->waitUntilReady (true, 200) <= 0)
                continue;
            const int n = socket->read (tampon, (int) sizeof (tampon), false);
            if (n <= 0)
                continue;
            droz::osc::Lecteur l (tampon, n);
            if (! l.valide())
                continue; // paquet malforme ou bundle : ignore
            ++nbRecus;
            traitement (l);
        }
    }

    Traitement traitement;
    std::unique_ptr<juce::DatagramSocket> socket;
    std::atomic<int> portOuvert { 0 };
    std::atomic<uint32_t> nbRecus { 0 };
};
