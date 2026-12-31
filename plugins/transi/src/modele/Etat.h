#pragma once

// Le modele de Droz Transi : lanes, courbes, liens, cadenas. Des valeurs simples, copiees d'un bloc (annuler, moteur).
// Position d'un point de courbe : p dans [-1, 1]. -1 = debut, 0 = ligne centrale, 1 = fin. Deplacer le centre ou changer
// la duree etire donc les courbes tout seul. Valeur y dans [0, 1].

#include "Reglages.h"
#include <juce_data_structures/juce_data_structures.h>
#include <bitset>
#include <cmath>
#include <functional>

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
    bool hasard = false; // pose par "Lier au hasard" : le tirage suivant l'enleve
    bool actif() const noexcept { return m >= 0; }
    bool operator== (const Lien& o) const noexcept { return m == o.m && hasard == o.hasard && juce::exactlyEqual (a, o.a) && juce::exactlyEqual (b, o.b); }
};

struct Lfo
{
    bool on = false;
    int forme = 0, cible = vol;
    bool pre = false; // cible volume, pan ou entree : le mouvement passe avant les effets, sinon apres
};
/** Pre et post ne changent le son que la ou le mouvement peut etre place avant ou apres les effets. */
constexpr bool deplacable (int cible) noexcept { return cible == vol || cible == pan || cible == m_in; }

/** Un sample pose dans une lane audio. Le granulaire n'en lit que l'identifiant. */
struct RefSample
{
    juce::String id { "synth-cymbale" };
    int num = 0;                            // identite du bloc dans sa lane
    bool boucle = false, envers = false;
    double depart = 0, fin = 1;             // part du sample lue, de 0 a 1, dans le sens de la lecture (a l'envers, 0 est la fin du fichier)
    double temps = 0;                       // debut du bloc, en temps depuis la ligne centrale
    double tours = 1, phase = 0;            // boucle : longueur du bloc en tours, et place dans le tour ou il commence (0..1)
    std::array<double, 2> fondus { 0, 0 };  // entree et sortie, en secondes (au tempo de reference si warpe)
    std::array<float, 2> pentes { 0, 0 };   // courbure des fondus, -1..1, 0 = droite
    bool warp = false;                      // l'etirement garde la hauteur, et le bloc suit le tempo
    double vitesse = 1, tempo = 120;        // secondes de sample par seconde ; si warpe, vrai a ce tempo-la
    float gain = 0, pitch = 0, hz = 0;      // dB, demi-tons, Hz : s'ajoutent a ceux de la lane
    bool bande = true;                      // sans warp, le pitch change aussi la duree, comme une bande. Faux : projet d'avant la 0.5.0
    int tonal = 0;                          // avant la 0.4.0 : suivait la tonalite generale (0 selon le son, 1 oui, 2 non)

    /** Ce que le pitch du sample ajoute a sa vitesse de lecture. */
    double etire() const noexcept { return bande && ! warp ? std::exp2 (pitch / 12.0) : 1.0; }
    /** La hauteur a donner en plus de cette vitesse, en demi-tons. */
    float hauteur() const noexcept { return bande && ! warp ? 0.0f : pitch; }
    double vitesseA (double bpm) const noexcept { return warp ? vitesse * bpm / tempo : vitesse * etire(); }
    double fonduA (int k, double bpm) const noexcept { return warp ? fondus[(size_t) k] * tempo / bpm : fondus[(size_t) k]; }
    /** Prend ce tempo comme reference, sans rien changer a ce qu'on entend a ce tempo. */
    void auTempo (double bpm) noexcept;
};
bool operator== (const RefSample& a, const RefSample& b) noexcept;

/** Un bloc a un tempo donne, en secondes. e : temps ecoule depuis son debut. depart, tour et phase comptent dans le sample. */
struct Bloc
{
    Bloc (const RefSample& s, double secondes, double bpm) noexcept;
    /** Chemin parcouru dans le sample depuis le debut du morceau, tours replies. */
    double chemin (double e) const noexcept;
    /** Place lue dans le sample, en secondes, dans le sens de la lecture. */
    double lu (double e) const noexcept { return depart + chemin (e); }
    float gain (double e) const noexcept; // fondus
    double vitesse, depart, tour, longueur, phase, entree, sortie;
    std::array<float, 2> pentes;
    bool boucle, warp;
};
constexpr double temps4 = 4.0; // temps par mesure
/** Le plus petit bloc, en secondes. */
constexpr double blocMin = 0.01;
constexpr double vitesseMin = 0.05, vitesseMax = 20.0;
/** Un fondu courbe : x de 0 (silence) a 1. */
float courbeFondu (double x, float pente) noexcept;
/** Coupe le bloc a e secondes de son debut : a garde la gauche, b la droite. Faux si trop pres d'un bord. */
bool couperBloc (const RefSample& s, double secondes, double bpm, double e, RefSample& a, RefSample& b);
/** Tire le bord gauche ou droit de dt secondes (borne), sans que le reste du son bouge. */
RefSample tirerBloc (const RefSample& s, double secondes, double bpm, bool gauche, double dt);
/** Maj + bord : le meme morceau, plus long ou plus court. */
RefSample etirerBloc (const RefSample& s, double secondes, double bpm, bool gauche, double dt);
/** Fait defiler le contenu de dt secondes dans le bloc, qui ne bouge pas. */
RefSample defilerBloc (const RefSample& s, double secondes, double bpm, double dt);
/** Lecture a l'envers du meme morceau, a la meme place. */
void retournerBloc (RefSample& s);
void bouclerBloc (RefSample& s, bool oui);
/** Allume ou eteint le warp ; au tempo donne, la longueur reste la meme. */
void warperBloc (RefSample& s, bool oui, double bpm);
/** Le pitch du sample. Sans warp, la duree suit ; le debut ne bouge pas. */
inline void pitcherBloc (RefSample& s, float demiTons) noexcept { s.pitch = demiTons; s.bande = true; }

constexpr int nbCouleurs = 8; // teintes de lane
/** Hauteur du dessin d'une lane ouverte, en pixels. */
constexpr int hauteurNormale = 168, hauteurMin = 70, hauteurMax = 600;

/** Ce que savait faire la lane Sample, retiree en 0.3.0 : garde le temps de la convertir. */
struct AncienSample
{
    float debut = -1.0f;
    int fit = 0; // 0 non, 1 toute la fenetre, 2 jusqu'a la ligne centrale
    bool tape = false;
};

struct Lane
{
    int uid = 0;
    juce::String nom; // vide : "Lane" et sa place
    Type type = Type::synth;
    int graine = 1;
    bool on = true, solo = false, verrou = false, ouverte = false;
    std::bitset<nbIds> verrous;
    struct Accord { juce::String tire; int cle = -1; } accord; // tirages, pitchs verrouilles : le dernier son tire, et la tonalite du son de depart
    std::bitset<nbIds> verrousBouton;   // ceux que "Verrouiller les pitchs" a fermes, et rouvrira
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
    RefSample smp;                    // granulaire : son sample
    std::vector<RefSample> blocs;     // audio : ses samples, dans l'ordre du temps
    juce::String perso;               // noise : son propre bruit, un sample qui tourne ; vide = un bruit calcule
    bool mixte = false;               // synthe d'avant la 0.4.0 qui garde son noise, faute de place pour une lane de plus
    AncienSample ancien;
    bool passagePre = false;          // le Passage avant les effets
    int couleur = -1;                 // teinte Droz, -1 = aucune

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
    float hauteur = 0; // Pitch general, en demi-tons : s'ajoute a toutes les sources
    bool verrouPitch = false; // "Verrouiller les pitchs" est allume
    double depart = 0; // d'ou une note MIDI lit la transition, 0..1 dans la fenetre
    int cle = -1, ton = -1; // avant la 0.4.0 : tonalite du patch et tonalite voulue. Lues, converties, jamais ecrites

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

constexpr int filtreClean = 2, bruitDigital = 3;
constexpr float hauteurMaxi = 24; // Pitch general, en demi-tons
/** Le Drive du filtre n'existe pas en mode Clean, qui est lineaire. Un bruit calcule n'a pas de hauteur, sauf le digital. */
inline bool sansEffet (const Lane& l, int id) noexcept
{
    return (id == f_drv && l.ch[chFiltre] == filtreClean) || (id == pitch && l.type == Type::noise && l.perso.isEmpty() && l.ch[chNoise] != bruitDigital);
}
/** Les reglages qui sonnent et qui s'ecrivent : ceux du type, et le noise d'une lane mixte. */
const std::vector<int>& reglagesSon (const Lane& l);
/** La lane fait-elle du bruit (Noise, ou synthe mixte) ? */
inline bool aDuBruit (const Lane& l) noexcept { return l.type == Type::noise || l.mixte; }

/** Le reglage sert-il a quelque chose ici ? Sinon le hasard n'y touche pas : ce qui est eteint reste eteint. */
bool sert (const Lane& l, int id) noexcept;

// ---------------------------------------------------------------- gestes qui touchent a la structure
void retirerAutomation (Lane& l, int id);
void retirerAutomations (Lane& l);
/** Retire une courbe maitresse : les reglages lies gardent leur mouvement, en courbe a eux. */
void retirerMaitresse (Etat& e, int m);
/** Les synthes d'avant la 0.4.0 (mixte) deviennent Synth, Noise, ou les deux : la lane de noise s'ajoute alors a la fin, pour que les
    places suivies par l'hote ne bougent pas. Sans place libre, la lane reste mixte. */
void separer (Etat& e);
/** Monte ou descend une lane de dt demi-tons : la note de base d'un synthe, sinon son Pitch (potard, courbe et lien). */
void transposer (Lane& l, float dt);
/** Le Pitch general passe dans les lanes et revient a zero, sans rien changer au son. */
void figerHauteur (Etat& e);
/** La tonalite d'avant la 0.4.0 passe dans les lanes. cleDe : tonalite d'un son, -1 = aucune. */
void convertirTon (Etat& e, const std::function<int (const juce::String&)>& cleDe);
/** Change le type d'une lane en gardant tout ce qui existe dans les deux. num : le sample que prend un granulaire (sinon le premier). */
void changerType (Lane& l, Type t, int num = 0);
/** Ce qui change la hauteur : pitch, decalage, Doppler, partiels, temps du delai. */
constexpr bool toucheAuPitch (int id) noexcept { return id == pitch || id == au_hz || id == wt_str || id == wt_shift || id == passage || id == pass_w || id == dl_time || id == dl_off; }
/** Ferme tous ces cadenas, ou rouvre ceux que ce bouton avait fermes. */
void verrouillerPitchs (Lane& l, bool oui);
void verrouillerPitchs (Etat& e, bool oui);
// ---------------------------------------------------------------- lanes audio
/** Duree d'un son en secondes, 0 si inconnu. */
using Durees = std::function<double (const juce::String& id)>;
constexpr int maxBlocs = 64;
/** Debut d'un bloc et sa longueur, en temps. */
double longueurEnTemps (const RefSample& s, double secondes, double bpm) noexcept;
RefSample* blocDe (Lane& l, int num) noexcept;
const RefSample* blocDe (const Lane& l, int num) noexcept;
int numLibre (const Lane& l) noexcept;
/** Ajoute un bloc (numero neuf rendu, 0 si la lane est pleine). Il recouvre ce qu'il y a dessous. */
int ajouterBloc (Lane& l, RefSample s, const Durees& durees, double bpm);
/** Le bloc num l'emporte : ce qui se trouve sous lui est coupe ou retire. */
void recouvrir (Lane& l, int num, const Durees& durees, double bpm, const std::function<bool (int num)>& laisser = {});
/** Remplace un bloc par sa version retouchee, et recouvre ce qu'il gagne (rien : il s'arrete au voisin). Un fondu enchaine d'un cote qui n'a pas bouge reste. */
enum class Bouge { gauche, droite, tout, rien };
void poserBloc (Lane& l, const RefSample& neuf, Bouge quoi, const Durees& durees, double bpm);
/** Fondu enchaine : le bloc num deborde de dt secondes sur son voisin (gauche ou droite), les deux fondus couvrent le recouvrement.
    Faux s'il n'y a pas de voisin colle. */
bool croiser (Lane& l, int num, bool gauche, double dt, const Durees& durees, double bpm);
void rangerBlocs (Lane& l);
/** Les lanes Sample d'avant la 0.3.0 deviennent des lanes Audio, au plus proche. A appeler quand les sons du projet sont la. */
void convertirSamples (Etat& e, const Durees& durees);
/** Remet d'aplomb un etat (bornes, tailles, references) : a appeler apres une lecture. */
void assainir (Etat& e);

// ---------------------------------------------------------------- projet
/** Les sons dont l'etat a besoin, lanes audio en sommeil comprises. */
juce::StringArray sonsUtiles (const Etat& e);
juce::ValueTree versArbre (const Etat& e);
/** faux si l'arbre n'est pas lisible : e est alors intact. */
bool depuisArbre (const juce::ValueTree& t, Etat& e);
juce::ValueTree laneVersArbre (const Lane& l);
Courbe courbeDepuisTexte (const juce::String& s);
juce::String courbeVersTexte (const Courbe& c);
} // namespace transi
