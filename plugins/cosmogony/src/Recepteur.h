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
    using Traitement = std::function<void (droz::osc::Lecteur&, const juce::String& ip)>;
    /** Appelee ~30 fois par seconde : envoie les retours aux tablettes connues (Tablette.h). */
    using Retour = std::function<void (juce::DatagramSocket&, int port)>;

    /** Appelee ~30 fois par seconde, tablette ou pas : messages vers la machine locale (script Bitwig du tempo). */
    using Local = std::function<void (juce::DatagramSocket&)>;

    Recepteur (Traitement t, Retour r, Local lo = {})
        : juce::Thread ("Cosmogony OSC"), traitement (std::move (t)), retour (std::move (r)), local (std::move (lo)) {}

    /** Port ou la tablette ecoute les retours (TouchOSC : "receive port"). */
    static constexpr int portRetour = 9101;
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
        stopThread (-1); // jamais de force : un fil tue garderait ses verrous dans l'hote
        socket.reset();
        portOuvert = 0;
    }

    int port() const noexcept { return portOuvert; }
    uint32_t recus() const noexcept { return nbRecus.load(); }

private:
    void run() override
    {
        char tampon[droz::osc::tailleMax];
        uint32_t dernierRetour = 0;
        while (! threadShouldExit() && socket != nullptr)
        {
            const uint32_t maintenant = juce::Time::getMillisecondCounter();
            if (maintenant - dernierRetour >= 33)
            {
                dernierRetour = maintenant;
                retour (*socket, portRetour);
                if (local)
                    local (*socket);
            }
            if (socket->waitUntilReady (true, 15) <= 0)
                continue;
            juce::String ip;
            int portSource = 0;
            const int n = socket->read (tampon, (int) sizeof (tampon), false, ip, portSource);
            if (n <= 0)
                continue;
            droz::osc::Lecteur l (tampon, n);
            if (! l.valide())
                continue; // paquet malforme ou bundle : ignore
            ++nbRecus;
            traitement (l, ip);
        }
    }

    Traitement traitement;
    Retour retour;
    Local local;
    std::unique_ptr<juce::DatagramSocket> socket;
    std::atomic<int> portOuvert { 0 };
    std::atomic<uint32_t> nbRecus { 0 };
};
