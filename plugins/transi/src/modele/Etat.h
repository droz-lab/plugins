#pragma once

// Le modele de Droz Transi : lanes, courbes, liens, cadenas. Des valeurs simples, copiees d'un bloc (annuler, moteur).
// Position d'un point de courbe : p dans [-1, 1]. -1 = debut, 0 = ligne centrale, 1 = fin. Deplacer le centre ou changer
// la duree etire donc les courbes tout seul. Valeur y dans [0, 1].

#include "Reglages.h"
#include <juce_data_structures/juce_data_structures.h>
#include <bitset>

namespace transi
{
struct Point
{
    float p = 0, y = 0, t = 0; // t : pente du segment qui part de ce point, -1..1
    bool operator== (const Point& o) const noexcept { return juce::exactlyEqual (p, o.p) && juce::exactlyEqual (y, o.y) && juce::exactlyEqual (t, o.t); }
};
using Courbe = std::vector<Point>;

/** Valeur d'une courbe en p. Deux points au meme p = coupure nette (le dernier gagne). */
float lire (const Courbe& c, float p) noexcept;

struct Lien
{
    int m = -1; // courbe maitresse, -1 = pas de lien
    float a = 0, b = 1;
    bool actif() const noexcept { return m >= 0; }
    bool operator== (const Lien& o) const noexcept { return m == o.m && juce::exactlyEqual (a, o.a) && juce::exactlyEqual (b, o.b); }
};

struct Lfo
{
    bool on = false;
    int forme = 0, cible = vol;
};

struct RefSample
{
    juce::String id { "synth-cymbale" };
    float debut = -1.0f; // position p du bloc (sans Fit)
    bool boucle = false, envers = false, tape = false;
    int fit = 0; // 0 non, 1 toute la fenetre, 2 jusqu'a la ligne centrale

    // Part du sample lue, de 0 a 1, dans le sens de la lecture (a l'envers, 0 est la fin du fichier). La lane sample n'a que depart.
    double depart = 0, fin = 1;
    // Lane audio
    double temps = 0;                       // debut du bloc, en temps depuis la ligne centrale
    double tours = 1, phase = 0;            // boucle : longueur du bloc en tours, et place dans le tour ou il commence (0..1)
    std::array<double, 2> fondus { 0, 0 };  // entree et sortie, en secondes
};

/** Le bloc d'une lane audio, en secondes. e : temps ecoule depuis son debut. */
struct Bloc
{
    Bloc (const RefSample& s, double secondes) noexcept;
    /** Place lue dans le sample, en secondes, dans le sens de la lecture. */
    double lu (double e) const noexcept;
    float gain (double e) const noexcept; // fondus
    double depart, tour, longueur, phase, entree, sortie;
    bool boucle;
};
constexpr double temps4 = 4.0; // temps par mesure
/** Le plus petit morceau de sample qu'un bloc peut garder, en secondes. */
constexpr double blocMin = 0.01;
/** Coupe le bloc a e secondes de son debut : a garde la gauche, b la droite. Faux si trop pres d'un bord. */
bool couperBloc (const RefSample& s, double secondes, double bpm, double e, RefSample& a, RefSample& b);
/** Tire le bord gauche ou droit de dt secondes (borne), sans que le reste du son bouge. */
RefSample tirerBloc (const RefSample& s, double secondes, double bpm, bool gauche, double dt);
/** Lecture a l'envers du meme morceau, a la meme place. */
void retournerBloc (RefSample& s);
void bouclerBloc (RefSample& s, bool oui);

/** Hauteur du dessin d'une lane ouverte, en pixels. */
constexpr int hauteurNormale = 168, hauteurMin = 70, hauteurMax = 600;

struct Lane
{
    int uid = 0;
    juce::String nom; // vide : "Lane" et sa place
    Type type = Type::synth;
    int graine = 1;
    bool on = true, solo = false, verrou = false, ouverte = false;
    std::bitset<nbIds> verrous;
    std::bitset<nbVerrousChoix> verrousChoix;
    std::array<float, nbIds> v {};
    std::array<Courbe, nbIds> courbes;
    std::array<Lien, nbIds> liens;
    std::array<Courbe, nbIds> tirees; // courbes nees d'un random, telles qu'il les a posees (pour les remplacer au suivant)
    int hauteur = hauteurNormale;     // du dessin, lane ouverte
    int act = vol;                    // reglage montre dans la lane ouverte
    std::vector<int> ordre;           // effets, dans l'ordre du son
    std::array<bool, nbFx> fx {};
    std::array<int, nbChoix> ch {};
    std::array<Lfo, 2> lfo;
    RefSample smp;

    bool automatise (int id) const noexcept { return ! courbes[(size_t) id].empty() || liens[(size_t) id].actif(); }
};

struct Maitresse
{
    juce::String nom;
    Courbe pts;
    bool verrou = false, ouverte = false;
    int hauteur = hauteurNormale;
};

struct Etat
{
    static constexpr int maxLanes = 10, maxMaitresses = 4, maxMesures = 16;
    int mesures = 4;
    float centre = 0.3125f; // 0..1 dans la fenetre
    std::vector<Maitresse> maitresses;
    std::vector<Lane> lanes;
    Lane master;
    juce::String preset;

    double duree (double bpm) const noexcept { return mesures * 240.0 / bpm; }
    /** Toutes les lanes, master compris. */
    template <typename F> void chaque (F&& f) { for (auto& l : lanes) f (l); f (master); }
    template <typename F> void chaque (F&& f) const { for (auto& l : lanes) f (l); f (master); }
    Lane* lane (int uid) noexcept;
    const Lane* lane (int uid) const noexcept { return const_cast<Etat*> (this)->lane (uid); }
    int uidLibre() const noexcept;
};
constexpr int uidMaster = 0;

/** Place dans la fenetre (0..1) <-> position p de courbe (-1..1). */
float pDe (float centre, double u) noexcept;
double uDe (float centre, float p) noexcept;

Lane nouvelleLane (Type t, int uid);
juce::String nomLane (const Etat& e, const Lane& l);

/** Valeur (0..1) d'un reglage en p, sans LFO : lien, sinon courbe, sinon la valeur donnee. */
inline float valeur (const Etat& e, const Lane& l, int id, float p, float fixe) noexcept
{
    const auto& k = l.liens[(size_t) id];
    if (k.actif() && k.m < (int) e.maitresses.size())
        return k.a + (k.b - k.a) * lire (e.maitresses[(size_t) k.m].pts, p);
    const auto& c = l.courbes[(size_t) id];
    return c.empty() ? fixe : lire (c, p);
}

/** Le Drive du filtre n'existe pas en mode Clean, qui est lineaire. */
constexpr int filtreClean = 2;
inline bool sansEffet (const Lane& l, int id) noexcept { return id == f_drv && l.ch[chFiltre] == filtreClean; }

/** Le reglage sert-il a quelque chose ici ? Sinon le hasard n'y touche pas : ce qui est eteint reste eteint. */
bool sert (const Lane& l, int id) noexcept;

// ---------------------------------------------------------------- gestes qui touchent a la structure
void retirerAutomation (Lane& l, int id);
void retirerAutomations (Lane& l);
/** Retire une courbe maitresse : les reglages lies gardent leur mouvement, en courbe a eux. */
void retirerMaitresse (Etat& e, int m);
/** Change le type d'une lane en gardant tout ce qui existe dans les deux. */
void changerType (Lane& l, Type t);
/** Pareil ; entre sample et audio, le son reste a la meme place dans la fenetre. */
void changerType (Etat& e, Lane& l, Type t);
/** Remet d'aplomb un etat (bornes, tailles, references) : a appeler apres une lecture. */
void assainir (Etat& e);

// ---------------------------------------------------------------- projet
juce::ValueTree versArbre (const Etat& e);
/** faux si l'arbre n'est pas lisible : e est alors intact. */
bool depuisArbre (const juce::ValueTree& t, Etat& e);
juce::ValueTree laneVersArbre (const Lane& l);
juce::String courbeVersTexte (const Courbe& c);
} // namespace transi
