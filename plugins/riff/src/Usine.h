// Droz Riff : ce qui est livre avec le plugin. Des sons, des chaines d'effets, et des presets complets (motif, sons, effets, et
// des courbes ou une evolution la ou elles servent). Tout est en texte court, avec les identifiants de la table : verifie par les tests.
#pragma once

#include "Ecriture.h"

namespace riff::usine
{
struct Son
{
    const char* nom;
    const char* texte; // « type=0 wave=0.1 ... », sans le prefixe de la sequence
};
const std::vector<Son>& sons();

struct Chaine
{
    const char* nom;
    const char* texte;
};
const std::vector<Chaine>& effets();

struct Preset
{
    const char* nom;
    const char* genre; // range les presets dans le menu
    const char* dit;
    Famille fam;
    uint32_t graine;
    const char* son1;
    const char* son2; // nullptr : la sequence 2 est eteinte
    const char* effets;
    const char* reglages;
    const char* courbes; // « famille,membre,pas[,e]:reglage,moins,plus:... » separees par des espaces ; e : elle evolue
    float gain = 0; // dB sur les deux sons, regle par `niveaux`
};
const std::vector<Preset>& presets();

int rangSon (const juce::String& nom);
int rangEffets (const juce::String& nom);
/** Les reglages d'un son d'usine, poses dans v pour cette sequence (le reste du son reprend son defaut). */
/** Un son ecrit en texte, sur une page blanche : ce qu'il ne dit pas reprend son depart. */
void lireSon (const juce::String& t, Valeurs& v, int seq);
void poserSon (Valeurs& v, int seq, int rang);
void poserEffets (Valeurs& v, int rang);
/** Tout le preset. v : au depart les reglages en cours, pour ce qu'un preset ne touche pas. */
void composer (const Preset& p, Valeurs& v, Riff& r, Mouvements& m);
/** Les courbes d'un texte d'usine, autour des valeurs de v. Renvoie faux si une est illisible. */
bool lireCourbes (const char* t, Mouvements& m);
} // namespace riff::usine
