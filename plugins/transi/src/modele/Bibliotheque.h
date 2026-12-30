#pragma once

// Les presets et les presets d'automation : ceux d'usine (dans le code) et ceux de la personne, un fichier chacun, dans
// Documents/Droz/Transi. Fil message seulement.

#include "Banque.h"
#include "Presets.h"

namespace transi
{
// ---------------------------------------------------------------- presets d'automation
/** Plusieurs courbes a poser d'un coup dans une lane. Elles sont en places de courbe : calees sur la ligne centrale et la duree. */
struct Automation
{
    juce::String nom;
    std::vector<std::pair<int, Courbe>> courbes;
};
const std::vector<Automation>& automationsUsine();
/** Remplace les reglages que le preset contient, et eux seuls. Allume leurs effets. Rend le nombre de courbes posees. */
int appliquer (Lane& l, const Automation& a);
/** Toutes les automations d'une lane ; celles qui suivent une courbe maitresse deviennent des courbes a elles. */
Automation automationsDe (const Etat& e, const Lane& l, const juce::String& nom);

// ---------------------------------------------------------------- fichiers
class Bibliotheque
{
public:
    static constexpr const char* extPreset = ".transi";
    static constexpr const char* extAutomation = ".transiauto";
    /** Documents/Droz/Transi, ou le dossier DROZ_DONNEES s'il est donne (tests). */
    static juce::File racine();
    static juce::File dossierPresets() { return racine().getChildFile ("Presets"); }
    /** Le dossier de samples de la personne : le sien, ou Samples a cote des presets. */
    static juce::File dossierSamples();
    static void choisirDossierSamples (const juce::File& d);
    static juce::File dossierAutomations() { return racine().getChildFile ("Automations").getChildFile ("User"); }
    /** Les categories d'usine, puis User. */
    static juce::StringArray categories();

    struct Fiche
    {
        juce::String nom, categorie;
        int usine = -1;       // numero du preset d'usine, -1 = un fichier
        juce::File fichier;
        juce::String cle() const { return usine >= 0 ? "usine:" + nom : "perso:" + categorie + "/" + nom; }
        bool operator== (const Fiche& o) const { return cle() == o.cle(); }
    };
    /** Usine d'abord, puis fichiers, ranges par categorie et par nom. */
    std::vector<Fiche> presets() const;
    bool etoile (const Fiche& f) const { return etoiles.contains (f.cle()); }
    void etoiler (const Fiche& f);
    void relire(); // les etoiles, sur le disque

    /** Charge un preset. Faux si le fichier n'est pas lisible : e est alors intact. */
    static bool ouvrir (const Fiche& f, Banque& banque, Etat& e);
    static bool lirePreset (const juce::File& f, Banque& banque, Etat& e);
    static bool ecrirePreset (const juce::File& f, const Etat& e, const juce::String& nom, const juce::String& categorie, const Banque& banque);
    /** Le fichier d'un preset de ce nom. Le nom y est debarrasse de ce qu'un disque refuse. */
    static juce::File fichierPour (const juce::String& nom, const juce::String& categorie);
    /** Renomme ou change de categorie. Vide si tout va bien, sinon le message. */
    juce::String deplacer (const Fiche& f, const juce::String& nom, const juce::String& categorie);
    /** A la corbeille. */
    juce::String supprimer (const Fiche& f);
    /** Range un fichier recu dans la bibliotheque. */
    static juce::File importer (const juce::File& f, juce::String& erreur);

    static std::vector<juce::File> automationsPerso();
    static bool lireAutomation (const juce::File& f, Automation& a);
    static bool ecrireAutomation (const juce::File& f, const Automation& a);
    static juce::File fichierAutomation (const juce::String& nom);
    static juce::String nomDeFichier (const juce::String& nom);

private:
    void garder() const;
    juce::StringArray etoiles;
};
} // namespace transi
