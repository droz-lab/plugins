// Droz Snare : bibliotheque de samples. Trois sources :
//   - "Sons de test" : 8 sons fabriques par synthese, embarques dans le plugin (outils/sons_test.py) ;
//   - "Usine Droz" : snares et bruits de yoy (sons-usine/), embarques, ranges en "Snares" et "Bruits" ;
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
    juce::String cle;        // identifiant stable : "test:Test-1-Seche.wav" ou chemin complet
    juce::String racine;     // "Sons de test", "Usine", nom du dossier ajoute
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
    /** Sons embarques : d'abord les sons de test (0 a nbTests() - 1), puis la banque d'usine. */
    static Chargement chargerIntegre (int index, Decodeur& d);
    static int nbIntegres();
    static int nbTests();
    static juce::String nomIntegre (int index);
    static juce::String cleIntegre (int index);  // "test:<fichier>" ou "usine:<fichier>"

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
