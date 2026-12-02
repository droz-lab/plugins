#include "PortVirtuel.h"

namespace
{
double maintenant() noexcept { return juce::Time::getMillisecondCounterHiRes(); }

bool estNoteOn (const std::uint8_t* o, int taille) noexcept
{
    return taille == 3 && (o[0] & 0xf0) == 0x90 && o[2] > 0;
}
} // namespace

PortVirtuel::PortVirtuel() : juce::Thread ("Compost port MIDI virtuel") {}

PortVirtuel::~PortVirtuel()
{
    stopThread (2000); // run() eteint les notes et ferme le port en sortant
}

void PortVirtuel::pousser (const juce::MidiBuffer& midi, double frequence, bool actif) noexcept
{
    if (! actif || midi.isEmpty())
        return;
    const double base = maintenant();
    const double msParEchantillon = 1000.0 / (frequence > 0.0 ? frequence : 48000.0);
    for (const auto meta : midi)
    {
        if (meta.numBytes <= 0 || meta.numBytes > 3)
            continue; // pas de sysex : Compost n'en sort pas
        // Les dernieres places vont aux note-off (et autres messages) : une note attaquee sur le port aura sa fin.
        const bool attaque = estNoteOn (meta.data, meta.numBytes);
        if (fifo.getFreeSpace() < (attaque ? reserveNoteOff : 1))
        {
            nbPerdus.fetch_add (1, std::memory_order_relaxed);
            if (! attaque)
                perteNoteOff.store (true, std::memory_order_relaxed);
            continue;
        }
        int debut1 = 0, taille1 = 0, debut2 = 0, taille2 = 0;
        fifo.prepareToWrite (1, debut1, taille1, debut2, taille2);
        auto& e = file[taille1 > 0 ? debut1 : debut2];
        e.date = base + meta.samplePosition * msParEchantillon;
        e.taille = static_cast<std::uint8_t> (meta.numBytes);
        for (int i = 0; i < meta.numBytes; ++i)
            e.octets[i] = meta.data[i];
        fifo.finishedWrite (1);
    }
}

void PortVirtuel::choisir (const juce::String& nouveau)
{
    {
        const juce::ScopedLock l (verrouNom);
        if (nouveau == nom)
            return;
        nom = nouveau;
    }
    generation.fetch_add (1);
}

juce::String PortVirtuel::nomChoisi() const
{
    const juce::ScopedLock l (verrouNom);
    return nom;
}

void PortVirtuel::suivre (bool actif)
{
    voulu.store (actif, std::memory_order_relaxed);
    if (actif && ! isThreadRunning())
        startThread (juce::Thread::Priority::high);
    else if (isThreadRunning())
        notify(); // le fil au repos se reveille pour ouvrir ou fermer
}

juce::StringArray PortVirtuel::portsDisponibles()
{
    juce::StringArray noms;
    for (const auto& d : juce::MidiOutput::getAvailableDevices())
        noms.addIfNotAlreadyThere (d.name);
    return noms;
}

void PortVirtuel::envoyer (const std::uint8_t* octets, int taille)
{
    if (sortie == nullptr || taille < 1)
        return;
    const int canal = octets[0] & 0x0f;
    const int type = octets[0] & 0xf0;
    if (taille == 3 && (type == 0x90 || type == 0x80))
        allumees[canal][octets[1] & 0x7f] = estNoteOn (octets, taille);
    sortie->sendMessageNow (juce::MidiMessage (octets, taille));
}

void PortVirtuel::toutEteindre()
{
    for (int c = 0; c < 16; ++c)
        for (int h = 0; h < 128; ++h)
            if (allumees[c][h])
            {
                allumees[c][h] = false;
                if (sortie != nullptr)
                    sortie->sendMessageNow (juce::MidiMessage::noteOff (c + 1, h));
            }
}

void PortVirtuel::ouvrirOuFermer (bool actif)
{
    const auto fermer = [this]
    {
        toutEteindre();
        sortie.reset();
    };

    const std::uint32_t gen = generation.load();
    if (! actif)
    {
        if (sortie != nullptr)
            fermer();
        etatVu = static_cast<int> (Etat::coupe);
        generationOuverte = gen - 1; // a la reprise, on rouvre
        return;
    }
    if (sortie != nullptr && gen == generationOuverte)
        return;
    if (sortie != nullptr)
        fermer(); // un autre port est choisi

    if (gen == generationOuverte && maintenant() < prochainEssai)
        return; // port absent : on reessaie toutes les deux secondes (il peut apparaitre)
    generationOuverte = gen;
    const auto cherche = nomChoisi();
    if (cherche.isEmpty())
    {
        etatVu = static_cast<int> (Etat::sansPort);
        prochainEssai = maintenant() + 2000.0;
        return;
    }
    for (const auto& d : juce::MidiOutput::getAvailableDevices())
        if (d.name == cherche)
        {
            sortie = juce::MidiOutput::openDevice (d.identifier);
            break;
        }
    if (sortie != nullptr)
    {
        etatVu = static_cast<int> (Etat::ouvert);
    }
    else
    {
        etatVu = static_cast<int> (Etat::absent);
        prochainEssai = maintenant() + 2000.0;
    }
}

void PortVirtuel::run()
{
    while (! threadShouldExit())
    {
        ouvrirOuFermer (voulu.load (std::memory_order_relaxed));

        // Les evenements dus : envoyes a leur date (a une milliseconde pres). Un evenement trop vieux (le fil
        // n'avait pas encore demarre, ou le systeme l'a fait attendre) : sa note n'est plus attaquee, ses note-off
        // partent quand meme.
        const double t = maintenant();
        while (fifo.getNumReady() > 0)
        {
            int debut1 = 0, taille1 = 0, debut2 = 0, taille2 = 0;
            fifo.prepareToRead (1, debut1, taille1, debut2, taille2);
            const auto& e = file[taille1 > 0 ? debut1 : debut2];
            if (e.date > t + 0.5 && e.date < t + 1000.0)
                break; // pas encore
            if (! (estNoteOn (e.octets, e.taille) && e.date < t - 250.0))
                envoyer (e.octets, e.taille);
            fifo.finishedRead (1);
        }
        if (perteNoteOff.exchange (false))
            toutEteindre(); // file debordee : une fin de note a ete perdue, rien ne reste tenu

        // Au repos (coupe, rien a envoyer, port ferme) : on dort jusqu'a suivre() ; sinon, une milliseconde.
        const bool repos = ! voulu.load (std::memory_order_relaxed) && fifo.getNumReady() == 0 && sortie == nullptr;
        wait (repos ? 200 : 1);
    }
    toutEteindre();
    sortie.reset();
}
