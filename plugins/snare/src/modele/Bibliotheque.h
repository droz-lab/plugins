// Droz Snare : bibliotheque de samples. Trois sources :
//   - "Usine Droz" : snares, claps et bruits de yoy (sons-usine/), embarques, ranges en Snares, Claps, Bruits ;
//   - "Usine" : Documents/Droz/Snare/Usine/ (deposer un fichier suffit, sans recompiler) ;
//   - les dossiers ajoutes par l'utilisateur.
// Favoris et dossiers sont gardes dans Documents/Droz/Snare/reglages.xml. Fil de l'interface seulement.
#pragma once

#include "modele/Banque.h"

#include <juce_data_structures/juce_data_structures.h>

namespace snare
{
struct Entree
{
    juce::String cle;        // identifiant stable : "usine:Big-snare.wav" ou chemin complet
    juce::String racine;     // "Usine Droz", "Usine", nom du dossier ajoute
    juce::String chemin;     // chemin relatif a la racine ("Rimshots/Snare 01.wav")
    juce::String nom;        // nom affiche, sans extension
    juce::File fichier;      // vide pour un son embarque
    int integre = -1;        // indice du son embarque
};

class Bibliotheque
{
public:
    Bibliotheque();

    static juce::File dossierDroz();       // Documents/Droz/Snare
    static juce::File dossierUsine();      // Documents/Droz/Snare/Usine
    static juce::File dossierPresets();    // Documents/Droz/Snare/Presets

    /** Relit les dossiers (5000 fichiers au plus). */
    void rafraichir();
    const juce::Array<Entree>& entrees() const { return liste; }
    juce::Array<Entree> filtrer (const juce::String& recherche, bool favorisSeuls) const;
    const Entree* trouver (const juce::String& cle) const;
    /** Entree voisine (meme dossier, ordre alphabetique), sens = +1 ou -1. */
    const Entree* voisine (const juce::String& cle, int sens) const;

    Chargement charger (const Entree& e, Decodeur& d) const;
    /** Sons embarques : la banque d'usine (ordre alphabetique des fichiers). */
    static Chargement chargerIntegre (int index, Decodeur& d);
    static int nbIntegres();
    static juce::String nomIntegre (int index);
    static juce::String cleIntegre (int index);  // "usine:<fichier>"
    static int indexIntegre (const juce::String& fichier); // -1 si absent

    bool estFavori (const juce::String& cle) const { return favoris.contains (cle); }
    void basculerFavori (const juce::String& cle);
    juce::StringArray dossiersUtilisateur() const { return dossiers; }
    void ajouterDossier (const juce::File& f);
    void retirerDossier (const juce::String& chemin);

private:
    void sauver() const;
    void scanner (const juce::File& racine, const juce::String& nomRacine);

    juce::Array<Entree> liste;
    juce::StringArray favoris, dossiers;
};
} // namespace snare
