#pragma once

// Le moteur de Droz Transi. Une note lance la transition entiere ; elle avance sur sa propre horloge, au tempo lu en continu.
// Le son est calcule par morceaux de K echantillons comptes depuis la note : meme rendu quelle que soit la taille de bloc.
//   lane : source -> Volume -> effets dans l'ordre -> Passage -> Pan -> Sortie
//   master : somme -> Entree -> effets dans l'ordre -> Passage -> Pan -> limiteur
// En PRE, le Passage et les LFO de volume et de pan passent avant les effets ; en POST, apres.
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
    struct BlocPose { RefSample s; SonPtr son; };
    std::array<SonPtr, Etat::maxLanes> sons;                    // granulaire, et noise quand il a son propre bruit
    std::array<std::vector<BlocPose>, Etat::maxLanes> blocs;    // audio
    std::array<int, Etat::maxLanes> place {};      // voie qui joue la lane i (stable quand on change l'ordre)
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
    double reste = 0;                              // echantillons jusqu'a la fin de la fenetre
};

/** Ce que le rendu en arriere-plan note au passage, pour l'ecran. */
struct Releve
{
    std::vector<Grains::Naissance> grains;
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
    template <typename F> void avancer (const Etat& e, const Lane& l, float p, double dt, F&& fixe, double bpm) noexcept;
    /** Une note qui part du milieu de la fenetre : les LFO sont la ou ils en seraient. */
    template <typename F> void rattraper (const Etat& e, const Lane& l, const Instant& t, F&& fixe) noexcept;
    /** La valeur y (0..1) du reglage, bougee par les LFO qui le visent. */
    float sur (const Lane& l, int id, float y) const noexcept;
    /** Volume (ou entree) en post : le gain a appliquer apres les effets. Il ne fait que creuser. */
    float gainApres (const Lane& l) const noexcept;
    /** Pan en pre : le balancement a appliquer avant les effets, -1..1. */
    float panAvant (const Lane& l) const noexcept;

private:
    struct { double phase = 0; float tenue = 0; Rng rng; } o[2];
    float ajout[2] {};
};

/** Pan et Passage : gauche, droite, distance. Se place avant ou apres les effets. */
class Placeur
{
public:
    void lancer() noexcept { air[0] = air[1] = 0; neuf = true; }
    /** ec : ecart au centre en durees de passage ; dose et pan 0..1 et -1..1 ; gain en plus. */
    void traiter (float* l, float* r, int n, float dose, float ec, float pan, float gain, double sr) noexcept;
    /** Rien a faire : le son passe intact. */
    bool repos (float dose, float pan, float gain) const noexcept { return dose <= 0.0005f && std::abs (pan) < 1.0e-6f && juce::exactlyEqual (gain, 1.0f) && (neuf || (std::abs (gG - 1) < 1.0e-4f && std::abs (gD - 1) < 1.0e-4f)); }

private:
    float air[2] {}, gG = 1, gD = 1;
    bool neuf = true;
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
    void lire (const Plan& p, int i, const Directs& d, const Instant& t, bool depart = false) noexcept;
    void adapter (const Plan& p, int i, const Instant& t) noexcept;
    double sr = 44100.0;
    Valeurs v {};
    Effets fx;
    Onde onde;
    NoiseGen bruit;
    BruitPerso perso;
    Grains grains;
    /** Deux samples qui se fondent, plus deux qui finissent de s'eteindre apres une retouche. */
    struct Joueur
    {
        int num = 0; // bloc joue, 0 = libre
        LecteurBloc lecteur;
        DecaleurHz decaleur;
        float gain = 1;
        void liberer() noexcept { num = 0; lecteur.reset(); decaleur.reset(); }
    };
    std::array<Joueur, 4> joueurs;
    void jouerBlocs (const Plan& p, int i, const Instant& t, float* l, float* r) noexcept;
    Balanciers lfo;
    juce::uint64 structure = 0;
    int uid = -1;
    std::array<bool, nbFx> allumes {};
    Type type = Type::synth;
    float gVol = 0, gBruit = 0, gSolo = 0;
    Placeur avant, apres;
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
    void lire (const Plan& p, const Directs& d, const Instant& t, bool depart = false) noexcept;
    void limiter (float* l, float* r, int n) noexcept;
    double sr = 44100.0;
    Valeurs v {};
    Effets fx;
    Balanciers lfo;
    float gEntree = 0;
    Placeur avant, apres;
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
    void lancer (double de = 0) noexcept { debut = de; temps = 0; }
    Instant avancer (const Directs& d, double bpm, int n) noexcept;
    /** L'instant du depart, pour lancer les voies. */
    Instant zero (const Directs& d, double bpm, int n) const noexcept;
    double place() const noexcept { return debut; }

private:
    double sr = 44100.0, debut = 0, temps = 0;
};
/** Taille des morceaux : 64 echantillons a 44,1 et 48 kHz, la meme duree au-dela. */
int morceauPour (double sampleRate) noexcept;

/** Fin de queue : passee sous -72 dB, une reverb s'efface en une seconde au lieu de tourner pour rien. Un echo qui revient la rouvre. */
struct Extinction
{
    double bas = 0;
    float gain = 1;
    void passer (juce::AudioBuffer<float>& b, int K, double sr) noexcept
    {
        bas = b.getMagnitude (0, K) < 2.5e-4f ? bas + K / sr : 0.0;
        const float neuf = juce::jlimit (0.0f, 1.0f, gain + (float) (K / sr) * (bas > .3 ? -1.0f : bas > 0 ? 0.0f : 50.0f));
        if (gain < 1 || neuf < 1)
            b.applyGainRamp (0, K, gain, neuf);
        gain = neuf;
    }
};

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
    /** Le plus fort niveau d'une voie depuis la derniere lecture (maxLanes : la sortie). Pour l'ecran. */
    float niveau (int voie) noexcept { return niveaux[(size_t) voie].exchange (0.0f, std::memory_order_relaxed); }

private:
    void noter (int voie, float x) noexcept { auto& q = niveaux[(size_t) voie]; q.store (juce::jmax (q.load (std::memory_order_relaxed), x), std::memory_order_relaxed); }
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
    Extinction extinction;
    double apres = 0; // secondes depuis la fin de la fenetre
    std::atomic<double> vue { -1.0 };
    std::array<std::atomic<float>, Etat::maxLanes + 1> niveaux {};
};
} // namespace transi
