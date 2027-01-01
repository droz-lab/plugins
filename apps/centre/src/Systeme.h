// Ce qui depend du systeme : lancer un installeur (Windows) ou ouvrir un zip (Mac), savoir si un fichier est
// tenu par un autre programme, dossier VST3 par defaut. Tout le reste de l'appli est portable.
#pragma once

#include <juce_core/juce_core.h>

namespace centre::systeme
{
/** Dossier VST3 propose au premier lancement : celui retenu par les installeurs Droz, sinon celui du systeme. */
juce::File dossierVst3ParDefaut();

/** Lance un programme et attend sa fin. Sous Windows : passe par l'interpreteur de commandes du systeme,
    qui affiche la demande de droits si le programme en a besoin. Renvoie son code de sortie, -1 s'il n'a pas
    pu etre lance (raison dans `erreur`). */
int lancerEtAttendre (const juce::File& programme, const juce::StringArray& arguments, bool enAdmin, juce::String& erreur);

#if ! JUCE_WINDOWS
/** Ouvre un zip dans un dossier, avec l'outil du systeme (ditto sur Mac : liens, droits et signature intacts). */
bool deballer (const juce::File& zip, const juce::File& vers, juce::String& erreur);

/** La User Library du Live utilise en dernier, lue dans ses preferences ; sinon celle par defaut. Vide sans Live. */
juce::File userLibrary();
#endif

/** Programmes qui tiennent ce fichier (un DAW qui a charge le plugin). Vide : le fichier est libre. */
juce::StringArray quiUtilise (const juce::File& fichier);

/** Pour l'essai automatique : charge le fichier comme le ferait un DAW, jusqu'a relacher(). */
void* tenir (const juce::File& fichier);
void relacher (void* prise);
} // namespace centre::systeme
