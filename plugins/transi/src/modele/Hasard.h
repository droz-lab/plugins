#pragma once

// Les randoms de Droz Transi. Tous partent de l'etat actuel, sont semes (meme graine = meme tirage), n'allument et n'eteignent
// jamais rien, et sautent ce qui est verrouille : une lane, un reglage, un choix ou une courbe maitresse.

#include "Etat.h"

namespace transi
{
/** Hasard seme, le meme que dans la maquette. */
struct Alea
{
    juce::uint32 s;
    explicit Alea (juce::uint32 graine) : s (graine == 0 ? 1 : graine) {}
    float operator()() noexcept;
    int entier (int n) noexcept { return n <= 1 ? 0 : juce::jmin (n - 1, (int) ((*this)() * (float) n)); }
};

/** Au-dela de 100 %, les courbes deviennent sauvages : points en plus, deplaces dans le temps, tendances renversees, coupures,
    saccades. A 150 % l'ancienne forme peut disparaitre. Jusqu'a 100 %, rien de tout cela. */
constexpr float doseMax = 1.5f;

/** Tout varier. dose 0..1,5 : distance a l'etat actuel. Garde les samples, le type des lanes, la duree, le centre, l'entree du
    master et le mode des filtres ; chaque montee reste une montee, le sommet du volume reste a sa place. */
Etat varier (const Etat& e, float dose, juce::uint32 graine, int uid = -1); // uid : une seule lane, sans les courbes maitresses

/** Automations seulement : fait varier courbes et liens, en dessine de nouvelles, coherentes avec la ligne centrale. Aucun
    potard, effet ni son ne change. uid : une seule lane (-1 = toutes, courbes maitresses comprises). */
Etat varierAutomations (const Etat& e, float dose, juce::uint32 graine, int uid = -1);

/** Lie des reglages au hasard a la courbe maitresse m, dans tout le projet : a peu pres un par 10 % de dose, quinze au plus. Enleve
    d'abord ceux du tirage precedent. S'il ne reste rien d'autre de libre, ne
    change rien. Ne touche ni aux reglages verrouilles, ni a ceux qui ont deja une courbe ou un lien, ni aux niveaux. */
Etat lierAuHasard (const Etat& e, int m, float dose, juce::uint32 graine);
int nbLiensAuHasard (float dose) noexcept;
/** Ce qu'il reste a lier pour cette courbe, sans compter ses liens au hasard. */
int nbLibres (const Etat& e, int m);

/** Tonalite d'un son pour les tirages : 0 (do) a 11, -1 = il n'en a pas (un bruit), -2 = on ne la connait pas. */
using Cles = std::function<int (const juce::String& id)>;
/** Un son peut-il en remplacer un autre sans changer la tonalite ? */
constexpr bool vaAvec (int ancien, int neuf) noexcept { return neuf == -1 || (neuf >= 0 && neuf == ancien); }

/** La tonalite a respecter quand "son" est remplace dans cette lane : celle du son de depart, meme si un bruit a ete tire depuis. */
int cleAGarder (const Lane& l, const juce::String& son, const Cles& cle);

/** Sources : chaque lane prend une autre table, un autre bruit ou un autre sample. Rien d'autre ne bouge, et rien du tout
    dans une lane audio : la, le sample est pose a la main. */
Etat varierSources (const Etat& e, juce::uint32 graine, const juce::StringArray& sons, int uid = -1, const Cles& cle = {});

/** De d'un module de source : un autre son, et ses reglages libres bougent selon la dose. Jamais le niveau ni les courbes. */
enum class Module { onde, unisson, noise, grain };
Etat varierModule (const Etat& e, int uid, Module m, float dose, juce::uint32 graine, const juce::StringArray& sons, const Cles& cle = {});
/** Le module fait-il du bruit ? (niveau a zero : le de ne s'entendrait pas) */
bool moduleSonne (const Lane& l, Module m) noexcept;
bool moduleDe (Type t, Module m) noexcept;
} // namespace transi
