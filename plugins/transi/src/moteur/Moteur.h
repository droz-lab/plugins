#pragma once

// Le moteur de Droz Transi. Une note lance la transition entiere ; elle avance sur sa propre horloge, au tempo lu en continu.
// Le son est calcule par morceaux de K echantillons comptes depuis la note : meme rendu quelle que soit la taille de bloc.
//   lane : source -> Volume -> effets dans l'ordre -> Passage -> Pan -> Sortie
//   master : somme -> Entree -> effets dans l'ordre -> limiteur
// Voie et Maitre servent aussi au rendu en arriere-plan (Atelier), avec leurs propres modules.

#include "Bruits.h"
#include "Effets.h"
#include "Sources.h"

namespace transi
{
/** Reglages que l'hote peut bouger pendant le son, lus a chaque morceau (0..1, sauf mesures). */
struct Directs
{
    int mesures = 4;
    float centre = 0.3f, entree = 0.8f;
    struct ParLane { float volume, hauteur, coupe, passe; };
    std::array<ParLane, Etat::maxLanes> lanes {};
    static Directs de (const Etat& e) noexcept;
};

/** Ce que le fil audio lit : un etat fige, avec ses sons. Fabrique par le fil message, jamais modifie ensuite. */
struct Plan
{
    Etat e;
    std::array<SonPtr, Etat::maxLanes> sons;
    std::array<int, Etat::maxLanes> place {};      // voie qui joue la lane i (stable quand on change l'ordre)
    std::array<double, Etat::maxLanes> total {};   // Fit : chemin de lecture sur toute la course, pour 1 s de fenetre
    std::array<juce::uint64, Etat::maxLanes + 1> structure {}; // change quand le son peut sauter (type, effets, sample...). Dernier : master
    std::array<bool, Etat::maxLanes> audible {};
    bool avecHote = false;
    Directs hote;      // ce que l'hote affichait quand le plan est ne : tant qu'il n'a pas bouge, l'etat a raison
    Directs accorder (const Directs& d) const noexcept;
};
using PlanPtr = std::shared_ptr<const Plan>;
/** precedent : pour garder a chaque lane la voie qu'elle avait. */
PlanPtr fairePlan (const Etat& e, Banque& banque, const Plan* precedent = nullptr, const Directs* hote = nullptr);

struct Instant
{
    double u = 0, temps = 0, duree = 1, bpm = 120; // u : place de la fin du morceau dans la fenetre (> 1 : apres)
    float p = 0, centre = 0;
    int n = 64;
    bool fenetre = true;
    double reste = 0, resteCentre = 0;             // echantillons jusqu'a la fin de la fenetre, jusqu'au centre
};

/** Ce que le rendu en arriere-plan note au passage, pour l'ecran. */
struct Releve
{
    std::vector<Grains::Naissance> grains;
    std::vector<float> lecture; // position dans le sample (0..1), une par morceau, -1 = rien
};

/** Retarde une voie pour l'aligner sur la plus en retard, et efface le saut quand la chaine d'effets change pendant le son. */
class Aligneur
{
public:
    void prepare (double sampleRate, int retardMaximal);
    void lancer (int nouveauRetard) noexcept;
    /** La chaine vient de changer : un module qui demarre se tait le temps de sa latence, on masque ce trou en fondu. */
    void changer (int nouveauRetard) noexcept;
    void traiter (juce::AudioBuffer<float>& b, int n) noexcept;
    /** Plus de son qui entre (lane supprimee ou muette) : la sortie retombe a zero en douceur. Faux : deja au silence. */
    bool chuter (juce::AudioBuffer<float>& b, int n) noexcept;
    int maximum() const noexcept { return retardMax; }

private:
    juce::AudioBuffer<float> anneau;
    int ecrit = 0, retardMax = 0, retard = 0, trou = 0;
    float dernier[2] {}, ecart[2] {}, coef = 0, gain = 1, pas = 0.01f;
    bool raccord = false, tombe = false;
};

/** Les deux LFO d'une lane ou du master. */
class Balanciers
{
public:
    void lancer (int graine) noexcept;
    /** fixe (id) : la valeur du reglage sans courbe. */
    template <typename F> void avancer (const Etat& e, const Lane& l, float p, double dt, F&& fixe) noexcept;
    /** La valeur y (0..1) du reglage, bougee par les LFO qui le visent. */
    float sur (const Lane& l, int id, float y) const noexcept;

private:
    struct { double phase = 0; float tenue = 0; Rng rng; } o[2];
    float ajout[2] {};
};

class Voie
{
public:
    void prepare (double sampleRate);
    void assurer (const Lane& l) { fx.assurer (l); }
    /** Debut d'une note. */
    void lancer (const Plan& p, int i, const Directs& d, const Instant& t) noexcept;
    /** Un morceau, ecrit dans b (stereo, t.n echantillons). */
    void rendre (const Plan& p, int i, const Directs& d, const Instant& t, juce::AudioBuffer<float>& b, Releve* releve = nullptr) noexcept;
    /** Muette, et son fondu est fini. */
    bool dort (const Plan& p, int i) const noexcept { return ! p.audible[(size_t) i] && gSolo <= 0.0f; }
    bool chuter (juce::AudioBuffer<float>& b, int n) noexcept { return aligne.chuter (b, n); }
    void taire() noexcept { aligne.lancer (0); }
    int latence() const noexcept { return aligne.maximum(); }
    const Valeurs& valeurs() const noexcept { return v; }

private:
    void lire (const Plan& p, int i, const Directs& d, const Instant& t) noexcept;
    void adapter (const Plan& p, int i, const Instant& t) noexcept;
    double sr = 44100.0;
    Valeurs v {};
    Effets fx;
    Onde onde;
    NoiseGen bruit;
    LecteurSample lecteur;
    Grains grains;
    LecteurBloc bloc;
    DecaleurHz decaleur;
    float gBloc = 1;
    Balanciers lfo;
    juce::uint64 structure = 0;
    int uid = -1;
    std::array<bool, nbFx> allumes {};
    Type type = Type::synth;
    float gVol = 0, gG = 0, gD = 0, gBruit = 0, gSolo = 0;
    float air[2] {};
    double fait = 0; // Fit : chemin deja parcouru
    Aligneur aligne;
};

class Maitre
{
public:
    void prepare (double sampleRate);
    void assurer (const Lane& l) { fx.assurer (l); }
    void lancer (const Plan& p, const Directs& d, const Instant& t) noexcept;
    /** b : la somme des lanes, remplacee par la sortie. */
    void rendre (const Plan& p, const Directs& d, const Instant& t, juce::AudioBuffer<float>& b) noexcept;
    int latence() const noexcept { return aligne.maximum() + anticipation; }

private:
    void lire (const Plan& p, const Directs& d, const Instant& t) noexcept;
    void limiter (float* l, float* r, int n) noexcept;
    double sr = 44100.0;
    Valeurs v {};
    Effets fx;
    Balanciers lfo;
    float gEntree = 0;
    juce::uint64 structure = 0;
    std::array<bool, nbFx> allumes {};
    Aligneur aligne;
    // limiteur : anticipation 2 ms, plafond -0,3 dB
    int anticipation = 88, ecritLim = 0;
    std::vector<float> ligne[2], besoin, lisse;
    double somme = 0;
    float env = 1, coefRetour = 0;
};

/** Le temps d'une transition : place dans la fenetre, tempo. Partage par le direct et le rendu. */
class Horloge
{
public:
    void prepare (double sampleRate) noexcept { sr = sampleRate; }
    void lancer() noexcept { debut = 0; temps = 0; }
    Instant avancer (const Directs& d, double bpm, int n) noexcept;
    /** L'instant zero, pour lancer les voies. */
    Instant zero (const Directs& d, double bpm, int n) const noexcept;
    double place() const noexcept { return debut; }

private:
    double sr = 44100.0, debut = 0, temps = 0;
};
/** Taille des morceaux : 64 echantillons a 44,1 et 48 kHz, la meme duree au-dela. */
int morceauPour (double sampleRate) noexcept;

class Moteur
{
public:
    /** Hors du son. */
    void prepare (double sampleRate, PlanPtr p);
    /** Fil message : prepare les modules qui manquent, puis donne le plan au fil audio. */
    void publier (PlanPtr p);
    int latence() const noexcept { return voies[0].latence() + maitre.latence(); }

    /** Fil audio. */
    void note() noexcept { demande = true; }
    void couper() noexcept { stop = true; }
    void rendre (const Directs& d, double bpm, float* l, float* r, int n) noexcept;
    /** Place dans la fenetre (0..1), -1 au repos. Pour l'ecran. */
    double place() const noexcept { return vue.load (std::memory_order_relaxed); }

private:
    void morceau (const Directs& d, double bpm, juce::AudioBuffer<float>& b) noexcept;
    void demarrer (const Directs& d, double bpm) noexcept;
    void preparerFondu (const Directs& d, double bpm) noexcept;

    double sr = 44100.0;
    int K = 64;
    juce::CriticalSection preparation; // prepare et publier, jamais le fil audio
    std::array<Voie, Etat::maxLanes> voies;
    Maitre maitre;
    Horloge horloge;
    PlanPtr actuel;
    juce::SpinLock echange;
    PlanPtr attente; // sous echange : le prochain plan, ou l'ancien rendu par le fil audio
    bool neuf = false;
    juce::AudioBuffer<float> file, tampon, fondu;
    int lus = 0, resteFondu = 0, calme = 0;
    bool joue = false, demande = false, stop = false;
    double apres = 0; // secondes depuis la fin de la fenetre
    std::atomic<double> vue { -1.0 };
};
} // namespace transi
