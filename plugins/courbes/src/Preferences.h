#pragma once

// v1.0 : reglages de Courbes gardes sur ce poste, pour toutes les instances (panneau Reglages, cle a molette).
// Fichier "Droz/DrozCourbes.settings", le meme que les dossiers VST3 ajoutes a la main.

#include <juce_data_structures/juce_data_structures.h>

namespace preferences
{
inline std::unique_ptr<juce::PropertiesFile> fichier()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "DrozCourbes";
    o.filenameSuffix = ".settings";
    o.folderName = "Droz";
    o.osxLibrarySubFolder = "Application Support";
    return std::make_unique<juce::PropertiesFile> (o);
}

inline juce::var lire (const char* cle, const juce::var& defaut)
{
    auto f = fichier();
    return f->containsKey (cle) ? juce::var (f->getValue (cle)) : defaut;
}

inline bool lireBool (const char* cle, bool defaut) { return fichier()->getBoolValue (cle, defaut); }
inline int lireInt (const char* cle, int defaut) { return fichier()->getIntValue (cle, defaut); }

inline void ecrire (const char* cle, const juce::var& valeur)
{
    auto f = fichier();
    f->setValue (cle, valeur);
    f->saveIfNeeded();
}

/** Remet les reglages d'usine (garde les dossiers VST3 ajoutes et le tuto deja vu). */
inline void valeursUsine()
{
    auto f = fichier();
    for (auto* cle : { "specimens", "taille", "infobulles", "dossier", "export_format", "export_generations", "canal_defaut", "premier_cc" })
        f->removeValue (cle);
    f->saveIfNeeded();
}

// Affichage
inline bool specimens() { return lireBool ("specimens", true); }
inline int taille() { return juce::jlimit (60, 200, lireInt ("taille", 100)); } // % de 1400 x 1000
inline bool infobulles() { return lireBool ("infobulles", true); }

// Fichiers : un seul dossier pour les courbes, les ensembles et les exports.
inline juce::File dossierParDefaut()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Droz").getChildFile ("Droz Courbes");
}
inline juce::File dossier()
{
    const auto chemin = fichier()->getValue ("dossier");
    if (chemin.isNotEmpty() && juce::File::isAbsolutePath (chemin))
        return juce::File (chemin);
    return dossierParDefaut();
}
inline juce::File dossierEnsembles() { return dossier().getChildFile ("Ensembles"); }
inline juce::File dossierExports() { return dossier().getChildFile ("Exports"); }
inline juce::File fichierMesCourbes() { return dossier().getChildFile ("mes-courbes.xml"); }

// Export
inline int exportFormat() { return juce::jlimit (0, 1, lireInt ("export_format", 0)); } // 0 un clip, 1 un clip par courbe
inline int exportGenerations() { return juce::jlimit (1, 64, lireInt ("export_generations", 8)); }

// Sortie MIDI des nouvelles courbes
inline int canalDefaut() { return juce::jlimit (1, 16, lireInt ("canal_defaut", 1)); }
inline int premierCc() { return juce::jlimit (0, 120, lireInt ("premier_cc", 20)); }

// Tuto de premier lancement
inline bool tutoVu() { return lireBool ("tuto_vu", false); }
} // namespace preferences
