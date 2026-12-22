#pragma once

// 0.14.4 (22/12) : plantage chez Zomban (Bitwig, Windows) que le code seul n'explique pas : un Biocycles neuf fait
// monter le processeur a 100 % puis epuise la memoire dans juce::Path::lineTo. Ce journal dit OU : a un plantage
// dans le plugin, et quand le fil de l'interface ne repond plus depuis 4 s, la pile d'appels (module + decalage) est
// ecrite dans Documents/Droz/Journal/plantage.txt. Rien n'est fait hors de Windows.

namespace diagnostic
{
/** Pose le gardien (une fois par processus, compte les instances). */
void installer();
/** A la destruction du processeur. */
void retirer();
/** Appele par la minuterie de l'interface : le fil de l'interface est vivant. */
void battement();
/** L'interface se ferme : plus de battement attendu. */
void interfaceFermee();
/** Une ligne dans plantage.txt (fil quelconque). */
void noter (const char* texte);

/** Membre du processeur : pose le gardien a la creation, le retire a la destruction. */
struct Gardien
{
    Gardien() { installer(); }
    ~Gardien() { retirer(); }
};
} // namespace diagnostic
