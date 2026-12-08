#include "Osc.h"

#include <cstring>

namespace
{
double maintenant() noexcept { return juce::Time::getMillisecondCounterHiRes(); }

// Ecriture d'un paquet OSC dans un tampon de taille fixe, sans allocation.
struct Paquet
{
    char* p;
    int taille, n = 0;
    bool ok = true;

    void octet (char c) noexcept
    {
        if (n < taille)
            p[n++] = c;
        else
            ok = false;
    }
    void chaine (const char* s, int max) noexcept // OSC-string : zero final, puis des zeros jusqu'a un multiple de 4
    {
        int i = 0;
        for (; i < max && s[i] != 0; ++i)
            octet (s[i]);
        octet (0);
        while ((n & 3) != 0)
            octet (0);
    }
    void entier (std::int32_t v) noexcept
    {
        const auto u = static_cast<std::uint32_t> (v);
        octet (static_cast<char> ((u >> 24) & 0xff));
        octet (static_cast<char> ((u >> 16) & 0xff));
        octet (static_cast<char> ((u >> 8) & 0xff));
        octet (static_cast<char> (u & 0xff));
    }
    void reel (float v) noexcept
    {
        std::uint32_t u = 0;
        std::memcpy (&u, &v, sizeof u);
        entier (static_cast<std::int32_t> (u));
    }
};
} // namespace

SortieOsc::SortieOsc() : juce::Thread ("Compost OSC") {}

SortieOsc::~SortieOsc()
{
    stopThread (2000);
}

const char* SortieOsc::nomDuCanal (int canal) noexcept
{
    switch (canal) // canaux de sortie des roles (PluginProcessor::canalDeLigne, export du moteur)
    {
        case 1: return "basse";
        case 2: return "accords";
        case 3: return "arpege";
        case 4: return "melodie";
        case 5: return "nappe";
        case 6: return "contrechant";
        case 10: return "batterie";
        default: return nullptr;
    }
}

void SortieOsc::pousser (const Evenement& e) noexcept
{
    if (fifo.getFreeSpace() < 1)
    {
        nbPerdus.fetch_add (1, std::memory_order_relaxed);
        return;
    }
    int debut1 = 0, taille1 = 0, debut2 = 0, taille2 = 0;
    fifo.prepareToWrite (1, debut1, taille1, debut2, taille2);
    file[taille1 > 0 ? debut1 : debut2] = e;
    fifo.finishedWrite (1);
}

void SortieOsc::pousserNotes (const juce::MidiBuffer& midi, double frequence, bool actif) noexcept
{
    if (! actif || midi.isEmpty())
        return;
    const double base = maintenant();
    const double msParEchantillon = 1000.0 / (frequence > 0.0 ? frequence : 48000.0);
    for (const auto meta : midi)
    {
        if (meta.numBytes != 3)
            continue;
        const int type = meta.data[0] & 0xf0, canal = (meta.data[0] & 0x0f) + 1;
        if ((type != 0x90 && type != 0x80) || nomDuCanal (canal) == nullptr)
            continue;
        Evenement e;
        e.date = base + meta.samplePosition * msParEchantillon;
        e.type = Type::note;
        e.a = static_cast<std::int16_t> (canal);
        e.b = static_cast<std::int16_t> (meta.data[1] & 0x7f);
        e.c = static_cast<std::int16_t> (type == 0x90 ? (meta.data[2] & 0x7f) : 0);
        pousser (e);
    }
}

void SortieOsc::pousserPosition (int echantillon, double frequence, int mesure, int temps, double bpm, bool actif) noexcept
{
    if (! actif)
        return;
    Evenement e;
    e.date = maintenant() + echantillon * 1000.0 / (frequence > 0.0 ? frequence : 48000.0);
    e.type = Type::position;
    e.a = static_cast<std::int16_t> (juce::jlimit (1, 32767, mesure));
    e.b = static_cast<std::int16_t> (juce::jlimit (1, 64, temps));
    e.f = static_cast<float> (bpm);
    pousser (e);
}

void SortieOsc::pousserAccord (int echantillon, double frequence, int kase, const char* chiffrage, const char* fonction,
                               float tension, bool actif) noexcept
{
    if (! actif)
        return;
    Evenement e;
    e.date = maintenant() + echantillon * 1000.0 / (frequence > 0.0 ? frequence : 48000.0);
    e.type = Type::accord;
    e.a = static_cast<std::int16_t> (juce::jlimit (1, 32767, kase));
    e.f = juce::jlimit (0.0f, 1.0f, tension);
    if (chiffrage != nullptr)
        for (int i = 0; i < textMax - 1 && chiffrage[i] != 0; ++i)
            e.texte[i] = chiffrage[i];
    if (fonction != nullptr)
        for (int i = 0; i < static_cast<int> (sizeof e.fonction) - 1 && fonction[i] != 0; ++i)
            e.fonction[i] = fonction[i];
    pousser (e);
}

void SortieOsc::pousserTransport (bool lecture, bool actif) noexcept
{
    if (! actif)
        return;
    Evenement e;
    e.date = maintenant();
    e.type = Type::transport;
    e.a = lecture ? 1 : 0;
    pousser (e);
}

bool SortieOsc::lireAdresse (const juce::String& texte, juce::String& h, int& p)
{
    const auto t = texte.removeCharacters (" \t\r\n");
    const int deuxPoints = t.lastIndexOfChar (':');
    if (deuxPoints <= 0 || deuxPoints == t.length() - 1)
        return false;
    const auto nom = t.substring (0, deuxPoints);
    const auto numero = t.substring (deuxPoints + 1);
    if (! numero.containsOnly ("0123456789") || numero.length() > 5 || nom.length() > 253)
        return false;
    const int n = numero.getIntValue();
    if (n < 1 || n > 65535)
        return false;
    h = nom;
    p = n;
    return true;
}

bool SortieOsc::choisir (const juce::String& texte)
{
    juce::String h;
    int p = 0;
    if (! lireAdresse (texte, h, p))
        return false;
    const juce::ScopedLock l (verrouAdresse);
    hote = h;
    port = p;
    return true;
}

juce::String SortieOsc::adresse() const
{
    const juce::ScopedLock l (verrouAdresse);
    return hote + ":" + juce::String (port);
}

void SortieOsc::suivre (bool actif)
{
    voulu.store (actif, std::memory_order_relaxed);
    if (actif && ! isThreadRunning())
        startThread (juce::Thread::Priority::high);
    else if (isThreadRunning())
        notify();
}

int SortieOsc::encoder (const Evenement& e, char* tampon, int taille) noexcept
{
    Paquet q { tampon, taille };
    switch (e.type)
    {
        case Type::transport:
            q.chaine ("/compost/transport", 64);
            q.chaine (",i", 8);
            q.entier (e.a);
            break;
        case Type::position:
            q.chaine ("/compost/position", 64);
            q.chaine (",iif", 8);
            q.entier (e.a);
            q.entier (e.b);
            q.reel (e.f);
            break;
        case Type::accord:
            q.chaine ("/compost/accord", 64);
            q.chaine (",ssfi", 8);
            q.chaine (e.texte, textMax);
            q.chaine (e.fonction, static_cast<int> (sizeof e.fonction));
            q.reel (e.f);
            q.entier (e.a);
            break;
        case Type::note:
        {
            const char* role = nomDuCanal (e.a);
            if (role == nullptr)
                return 0;
            char adresse[48] = "/compost/";
            std::strncat (adresse, role, 20);
            std::strncat (adresse, "/note", 8);
            q.chaine (adresse, static_cast<int> (sizeof adresse));
            q.chaine (",ii", 8);
            q.entier (e.b);
            q.entier (e.c);
            break;
        }
        case Type::essai:
            q.chaine ("/compost/essai", 64);
            q.chaine (",s", 8);
            q.chaine ("Compost", 16);
            break;
    }
    return q.ok ? q.n : 0;
}

void SortieOsc::run()
{
    char tampon[256];
    juce::String hoteVu;
    int portVu = 0;
    while (! threadShouldExit())
    {
        const bool actifVoulu = voulu.load (std::memory_order_relaxed);
        if (actifVoulu && prise == nullptr)
            prise = std::make_unique<juce::DatagramSocket> (false);
        else if (! actifVoulu && prise != nullptr)
            prise.reset();
        {
            const juce::ScopedLock l (verrouAdresse);
            hoteVu = hote;
            portVu = port;
        }
        etatVu = static_cast<int> (! actifVoulu ? Etat::coupe : (prise != nullptr && prise->getRawSocketHandle() >= 0 ? Etat::ouvert : Etat::adresseFausse));

        const auto envoyer = [&] (const Evenement& e)
        {
            const int n = encoder (e, tampon, static_cast<int> (sizeof tampon));
            if (n > 0 && prise != nullptr && prise->write (hoteVu, portVu, tampon, n) == n)
                nbEnvoyes.fetch_add (1, std::memory_order_relaxed);
        };

        if (essaiDemande.exchange (false) && actifVoulu)
        {
            Evenement e;
            e.type = Type::essai;
            envoyer (e);
        }

        // Les evenements dus partent a leur date (a une milliseconde pres) ; un evenement trop vieux (le fil n'avait pas
        // demarre) part quand meme : une lumiere en retard vaut mieux qu'une lumiere qui reste allumee.
        const double t = maintenant();
        while (fifo.getNumReady() > 0)
        {
            int debut1 = 0, taille1 = 0, debut2 = 0, taille2 = 0;
            fifo.prepareToRead (1, debut1, taille1, debut2, taille2);
            const auto& e = file[taille1 > 0 ? debut1 : debut2];
            if (e.date > t + 0.5 && e.date < t + 1000.0)
                break; // pas encore
            if (actifVoulu)
                envoyer (e);
            fifo.finishedRead (1);
        }

        const bool repos = ! actifVoulu && fifo.getNumReady() == 0;
        wait (repos ? 200 : 1);
    }
    prise.reset();
}
