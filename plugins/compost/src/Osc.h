#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>
#include <cstdint>

/** Sortie OSC vers VJ et lumiere (etape BG, CHAINE-7.md, palier 6).

    Ce que Compost joue part aussi en messages OSC (UDP) vers une adresse et un port reglables, coupes par defaut :
      /compost/transport  i   1 a la lecture, 0 a l'arret
      /compost/position   iif mesure (1...), temps (1...), tempo (BPM) ; a chaque temps
      /compost/accord     ssfi chiffrage ("V7"), fonction ("T", "S", "D", "Tx", vide), tension (0 a 1), case du cycle (1...)
      /compost/<role>/note ii hauteur MIDI, velocite (0 : fin de la note) ; role = basse, accords, arpege, melodie, nappe,
                              contrechant, batterie (hauteur = numero General MIDI)
      /compost/essai      s   "Compost" (bouton Essai des Preferences)
    Documentation des adresses : plugins/compost/docs/OSC.md.

    Le fil audio ne fait que recopier des evenements de taille fixe dans une file sans verrou ni allocation ; un fil a
    part les met en paquets OSC et les envoie, a leur date (decalage dans le bloc compris). Aucun envoi, aucune chaine,
    aucun reseau dans processBlock. File pleine : l'evenement est perdu et compte. */
class SortieOsc final : private juce::Thread
{
public:
    SortieOsc();
    ~SortieOsc() override;

    static constexpr int textMax = 32; // octets, zero final compris (chiffrage de la table : chiffrageMax)
    enum class Type : std::uint8_t { transport, position, accord, note, essai };
    struct Evenement
    {
        double date = 0.0; // millisecondes, Time::getMillisecondCounterHiRes
        Type type = Type::note;
        std::int16_t a = 0, b = 0, c = 0; // transport : a ; position : mesure, temps ; accord : case ; note : canal, hauteur, velocite
        float f = 0.0f;                   // position : tempo ; accord : tension
        char texte[textMax] {};           // accord : chiffrage
        char fonction[8] {};              // accord : fonction
    };

    // Fil audio, sans allocation. "actif" : le reglage (et pas d'export hors temps reel). "echantillon" date l'evenement
    // dans le bloc, a la frequence "frequence".
    void pousserNotes (const juce::MidiBuffer& midi, double frequence, bool actif) noexcept;
    void pousserPosition (int echantillon, double frequence, int mesure, int temps, double bpm, bool actif) noexcept;
    void pousserAccord (int echantillon, double frequence, int kase, const char* chiffrage, const char* fonction, float tension,
                        bool actif) noexcept;
    void pousserTransport (bool lecture, bool actif) noexcept;
    // Au debut de chaque bloc (fil audio) : les dates de ce bloc ne passent pas avant celles du bloc d'avant (un hote qui
    // calcule ses blocs plus vite que le temps reel, un export : l'ordre reste celui de la musique).
    void debutBloc() noexcept { plancher = dateMax; }

    // Fil de message. "adresse" : "hote:port" (127.0.0.1:9000 par defaut). Rend faux si elle ne se lit pas (rien ne change).
    bool choisir (const juce::String& adresse);
    juce::String adresse() const;
    // Le reglage (20 fois par seconde, minuterie du processeur) : lance le fil au premier besoin.
    void suivre (bool actif);
    // Bouton Essai : un message /compost/essai part tout de suite (meme a l'arret), si la sortie est allumee.
    void essai() noexcept { essaiDemande.store (true); notify(); }

    enum class Etat { coupe, adresseFausse, ouvert }; // adresseFausse : nom introuvable, ou envoi refuse par le systeme
    Etat etat() const noexcept { return static_cast<Etat> (etatVu.load()); }
    std::uint32_t envoyes() const noexcept { return nbEnvoyes.load(); }
    std::uint32_t perdus() const noexcept { return nbPerdus.load(); }
    bool actif() const noexcept { return voulu.load (std::memory_order_relaxed); }

    // Lecture "hote:port" (hote non vide, port 1 a 65535 ; espaces ignores). Fil de message.
    static bool lireAdresse (const juce::String& texte, juce::String& hote, int& port);
    // L'adresse IPv4 d'un hote ("192.168.1.20", "localhost", un nom) : la prise JUCE est en IPv4, un nom resolu en IPv6
    // d'abord (localhost sur Mac et Windows) ne recevrait rien. Vide si introuvable. Fil d'envoi (peut attendre le DNS).
    static juce::String resoudreIPv4 (const juce::String& hote);
    // Le paquet OSC d'un evenement (OSC 1.0 : adresse, etiquette de types, arguments en gros-boutiste, tout aligne sur 4
    // octets). Rend sa taille, 0 si le tampon est trop petit. Fil d'envoi et tests.
    static int encoder (const Evenement&, char* tampon, int taille) noexcept;
    static const char* nomDuCanal (int canal) noexcept; // "basse"... ; nullptr si le canal n'est pas celui d'un role

    static constexpr const char* adresseDefaut = "127.0.0.1:9000";

private:
    void run() override;
    void pousser (const Evenement&) noexcept;

    static constexpr int capacite = 2048; // file et attente : 2047 evenements au plus (environ 130 Ko chacune)
    juce::AbstractFifo fifo { capacite };
    Evenement file[capacite];

    double plancher = 0.0, dateMax = 0.0; // fil audio seulement
    std::atomic<bool> voulu { false };
    std::atomic<bool> essaiDemande { false };
    std::atomic<int> etatVu { 0 };
    std::atomic<std::uint32_t> nbEnvoyes { 0 }, nbPerdus { 0 };

    juce::CriticalSection verrouAdresse; // fil de message et fil d'envoi, jamais le fil audio
    juce::String hote { "127.0.0.1" };
    int port = 9000;

    std::unique_ptr<juce::DatagramSocket> prise; // fil d'envoi seulement
    // Fil d'envoi seulement. Les evenements sortis de la file attendent ici, envoyes par date croissante (dans un bloc,
    // le fil audio les pousse par sorte : accords, temps, notes). Notes allumees envoyees (canal, hauteur) et lecture
    // annoncee : a la coupure, leur fin part (une lumiere ne reste pas allumee).
    Evenement attente[capacite];
    int nbAttente = 0;
    std::uint64_t allumees[16][2] {};
    bool lectureAnnoncee = false, actifAvant = false;
    juce::String ipResolue, hoteResolu;
    double prochaineResolution = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SortieOsc)
};
