#pragma once

#include <juce_audio_devices/juce_audio_devices.h>

#include <atomic>
#include <cstdint>

/** Option "port MIDI virtuel" (etape J, cadrage du catalogue section 6, option D ; reponse 7c de Fx).

    Le fil audio recopie ce qu'il sort (basse canal 1, accords canal 2) dans une file sans verrou ni allocation ; un fil
    a part l'envoie sur un port MIDI du systeme (sous Windows, un bouclage de Windows MIDI Services, cree avant : JUCE ne
    cree pas de port virtuel sous Windows). Dans Live, une piste par role ecoute ce port sur son canal : Live filtre les
    canaux d'un port externe, pas ceux d'une piste interne.

    Ouverture, fermeture et envoi : jamais sur le fil audio. Coupe par defaut ; sans port choisi ou port absent, rien
    n'est ouvert et rien ne casse. A la fermeture (option coupee, autre port, instance detruite), chaque note encore
    allumee sur le port recoit son note-off. */
class PortVirtuel final : private juce::Thread
{
public:
    PortVirtuel();
    ~PortVirtuel() override;

    // Fil audio. "actif" : le reglage port_virtuel (et pas d'export hors temps reel). Recopie les evenements de "midi" (3 octets au plus), dates a
    // l'instant du bloc plus leur decalage. File pleine : l'evenement est perdu et compte (perdus()).
    void pousser (const juce::MidiBuffer& midi, double frequence, bool actif) noexcept;

    // Fil de message : le port voulu, par son nom (vide : aucun). "suivre" (minuterie, 20 fois par seconde) donne le
    // reglage au fil d'envoi meme quand l'hote n'appelle plus processBlock, et lance ce fil au premier besoin.
    void choisir (const juce::String& nom);
    juce::String nomChoisi() const;
    void suivre (bool actif);

    enum class Etat { coupe, sansPort, absent, ouvert };
    Etat etat() const noexcept { return static_cast<Etat> (etatVu.load()); }
    std::uint32_t perdus() const noexcept { return nbPerdus.load(); }
    int enAttente() const noexcept { return fifo.getNumReady(); } // tests

    // Les ports de sortie MIDI du systeme (fil de message).
    static juce::StringArray portsDisponibles();

private:
    void run() override;
    void ouvrirOuFermer (bool actif);
    void toutEteindre();
    void envoyer (const std::uint8_t* octets, int taille);

    struct Evenement
    {
        double date = 0.0; // millisecondes, Time::getMillisecondCounterHiRes
        std::uint8_t octets[3] {};
        std::uint8_t taille = 0;
    };
    static constexpr int capacite = 4096; // AbstractFifo : 4095 evenements au plus
    juce::AbstractFifo fifo { capacite };
    Evenement file[capacite];

    std::atomic<bool> voulu { false };     // le reglage, donne par suivre()
    std::atomic<int> etatVu { 0 };
    std::atomic<std::uint32_t> nbPerdus { 0 };
    std::atomic<std::uint32_t> generation { 0 }; // monte quand le nom choisi change
    std::atomic<bool> perteNoteOff { false };    // un note-off n'a pas tenu dans la file : tout eteindre
    static constexpr int reserveNoteOff = 256;    // places gardees aux note-off quand la file se remplit

    juce::CriticalSection verrouNom; // fil de message et fil d'envoi, jamais le fil audio
    juce::String nom;

    // Fil d'envoi seulement.
    std::unique_ptr<juce::MidiOutput> sortie;
    std::uint32_t generationOuverte = 0;
    double prochainEssai = 0.0;
    bool allumees[16][128] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PortVirtuel)
};
