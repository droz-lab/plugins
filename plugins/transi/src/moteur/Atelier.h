#pragma once

// Le rendu en arriere-plan : la transition entiere, queues comprises, recalculee apres chaque changement. Il sert au bouton
// Jouer (partir du milieu sonne comme si on avait joue depuis le debut), aux formes d'onde et au WAV a glisser.
// Une lane qui n'a pas change n'est pas recalculee.

#include "Moteur.h"
#include <map>

namespace transi
{
struct Rendu
{
    struct ParLane
    {
        std::vector<float> cretes; // sur la fenetre seulement, 0..1
        Releve releve;
        double charge = 0; // calcul / temps reel, sur la fenetre (1 = un coeur entier)
    };
    static constexpr int nbCretes = 700;
    juce::AudioBuffer<float> son; // stereo, latence retiree
    double sr = 44100.0, duree = 1.0, pasReleve = 0.001, bpm = 120.0; // duree : la fenetre, en secondes ; pasReleve : secondes par valeur de lecture
    std::map<int, std::shared_ptr<const ParLane>> lanes; // par uid
    std::vector<float> cretes;
    int numero = 0;
    double charge = 0; // ce que coute la transition jouee par une note : lanes entendues et master
    double secondes() const noexcept { return son.getNumSamples() / sr; }
};
using RenduPtr = std::shared_ptr<const Rendu>;

class Atelier : private juce::Thread
{
public:
    Atelier();
    ~Atelier() override;
    /** Fil message. Remplace la demande en cours. */
    void demander (PlanPtr p, double sampleRate, double bpm);
    RenduPtr dernier() const { const juce::ScopedLock sl (verrou); return rendu; }
    bool occupe() const noexcept { return enCours.load(); }
    /** Rendu direct, sur le fil qui appelle (tests, export). */
    RenduPtr calculer (const Plan& p, double sampleRate, double bpm, const std::function<bool()>& abandon);

    static bool ecrireWav (const Rendu& r, const juce::File& f);

private:
    void run() override;
    struct Cache { juce::String cle; juce::AudioBuffer<float> son; std::shared_ptr<const Rendu::ParLane> infos; };
    juce::CriticalSection verrou;
    PlanPtr demande;
    double srDemande = 0, bpmDemande = 120;
    int numero = 0;
    RenduPtr rendu;
    std::atomic<bool> enCours { false };
    // au fil de l'atelier
    std::map<int, Cache> cache;
    Voie voie;
    Maitre maitre;
    double srPret = 0;
};

/** Pre-ecoute d'un sample de la bibliotheque, tel quel. */
class Apercu
{
public:
    void jouer (SonPtr s, float gain);  // fil message. nul : arret
    /** Place lue (0..1), -1 a l'arret. */
    double place() const noexcept { return vue.load (std::memory_order_relaxed); }
    void rendre (float* l, float* r, int n, double sr) noexcept; // fil audio

private:
    juce::SpinLock echange;
    SonPtr attente, actuel; // attente : le prochain, ou l'ancien rendu par le fil audio
    float gAttente = 1, gActuel = 1, fondu = 0;
    std::atomic<bool> neuf { false };
    std::atomic<double> vue { -1.0 };
    double pos = 0;
};

/** Joue un rendu : tete de lecture, zone, boucle. Commandes du fil message, son sur le fil audio. */
class Ecoute
{
public:
    void donner (RenduPtr r);                       // fil message
    void jouer (double debut, double fin, double depart); // en part de fenetre (0..1) ; fin >= 1 : jusqu'au bout de la queue
    void stopper() noexcept { commander (false); }
    void boucler (bool b) noexcept { boucle = b; }
    bool joue() const noexcept { return (commande.load() & 1) != 0; }
    /** Seconde jouee, -1 a l'arret. */
    double temps() const noexcept { return vue.load(); }
    void rendre (float* l, float* r, int n) noexcept; // fil audio

private:
    void commander (bool lecture) noexcept;
    juce::SpinLock echange;
    RenduPtr attente, actuel, ancien;
    std::atomic<bool> neuf { false }, boucle { false };
    std::atomic<double> zoneA { 0.0 }, zoneB { 1.0 }, depart { 0.0 }, vue { -1.0 };
    std::atomic<int> commande { 0 }; // impaire : lecture. Chaque ordre en prend une nouvelle, le fil audio ne fait qu'eteindre la sienne
    int vu = 0;
    double pos = 0;
    float gain = 0, melange = 1;
};
} // namespace transi
