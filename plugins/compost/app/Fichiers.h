#pragma once

// Etape BD (CHAINE-7.md) : ouvrir et enregistrer, dans l'application autonome, une grille texte (.txt) et une recette
// (.json). Sans fenetre (les tests l'appellent) : la barre de l'application et le glisser-deposer passent par ici.
// Fil de message.

#include "PluginProcessor.h"

namespace compost_app
{
enum class Genre
{
    grille,  // .txt : la grille texte en degres (etape BB, regle grille-texte)
    recette, // .json : la recette du moteur (savoir/FORMAT.md, "La recette")
    clip,    // .mid : un clip retouche dans Live, relu (etape BE, PluginProcessor::retoucherClip)
    inconnu
};

inline Genre genreDe (const juce::File& f)
{
    if (f.hasFileExtension ("txt"))
        return Genre::grille;
    if (f.hasFileExtension ("json"))
        return Genre::recette;
    if (f.hasFileExtension ("mid;midi"))
        return Genre::clip;
    return Genre::inconnu;
}

/** Ce que l'ouverture a donne : reussie ou non, un message a montrer (vide : rien a dire), et pour une recette son
    tempo et sa mesure (l'application les pose sur son transport). */
struct Ouverture
{
    bool ok = false;
    juce::String message;
    bool transport = false;
    int tempo = 120, num = 4, den = 4;
};

/** Ecrit la grille du cycle joue ou la recette du chef (selon l'extension), a cote puis a la place du fichier.
    "avertissement" (facultatif) : ce que le fichier ne garde pas (une recette n'a ni les durees ni les motifs propres a
    une case : la grille .txt garde les durees). */
inline bool enregistrer (PluginProcessor& p, const juce::File& cible, double tempo, int num, int den, juce::String& erreur,
                         juce::String* avertissement = nullptr)
{
    if (avertissement != nullptr)
        avertissement->clear();
    juce::String texte;
    switch (genreDe (cible))
    {
        case Genre::grille:
            if (juce::roundToInt (p.apvts.getRawParameterValue ("mode")->load()) != 0)
            {
                erreur = juce::String::fromUTF8 ("la grille s'enregistre depuis le chef");
                return false;
            }
            p.rafraichirTableAffichee(); // la derniere table du chef (la minuterie de l'editeur la releve aussi)
            texte = p.grilleTexte();
            if (texte.isEmpty())
            {
                erreur = juce::String::fromUTF8 ("pas encore de grille : le chef n'a pas fini de composer");
                return false;
            }
            texte << "\n";
            break;
        case Genre::recette:
            texte = p.recetteTexte (tempo, num, den, erreur);
            if (texte.isEmpty())
                return false;
            if (avertissement != nullptr)
            {
                const auto par = p.parCasesCourantes();
                const int n = juce::jlimit (0, compost_plugin::accordsMax, juce::roundToInt (p.apvts.getRawParameterValue ("accords")->load()));
                bool durees = false, motifs = false;
                for (int i = 0; i < n; ++i)
                {
                    durees = durees || par.duree[static_cast<size_t> (i)] != 0;
                    motifs = motifs || par.motif[static_cast<size_t> (i)] != 0;
                }
                if (durees || motifs)
                    *avertissement = juce::String::fromUTF8 ("Recette enregistrée, sans ")
                                     + (durees && motifs ? juce::String::fromUTF8 ("les durées ni les motifs propres à certaines cases")
                                        : durees         ? juce::String::fromUTF8 ("les durées propres à certaines cases")
                                                         : juce::String::fromUTF8 ("les motifs propres à certaines cases"))
                                     + juce::String::fromUTF8 (" : une recette ne les porte pas")
                                     + (durees ? juce::String::fromUTF8 (" (la grille .txt garde les durées).") : juce::String ("."));
            }
            break;
        case Genre::clip:
        case Genre::inconnu:
        default:
            erreur = juce::String::fromUTF8 ("enregistrer en .txt (grille) ou en .json (recette)");
            return false;
    }
    cible.getParentDirectory().createDirectory();
    juce::TemporaryFile temporaire (cible);
    if (! temporaire.getFile().replaceWithText (texte, false, false, "\n") || ! temporaire.overwriteTargetFileWithTemporary())
    {
        erreur = juce::String::fromUTF8 ("impossible d'écrire ") + cible.getFullPathName();
        return false;
    }
    erreur.clear();
    return true;
}

/** Ouvre une grille (.txt) ou une recette (.json) sur le chef. Rien ne change si elle ne se lit pas. */
inline Ouverture ouvrir (PluginProcessor& p, const juce::File& f)
{
    Ouverture o;
    const auto nom = f.getFileName();
    const auto genre = genreDe (f);
    if (genre == Genre::clip)
    {
        // Etape BE : ses notes vont a leur role (nom de piste, canaux ; sinon les accords) et la piece se refait autour.
        o.ok = p.retoucherClip (f, compost_plugin::partieAccords, o.message);
        return o;
    }
    if (genre == Genre::inconnu)
    {
        o.message = juce::String::fromUTF8 ("« ") + nom + juce::String::fromUTF8 (" » : Compost ouvre une grille (.txt) ou une recette (.json).");
        return o;
    }
    if (! f.existsAsFile() || f.getSize() > 1024 * 1024)
    {
        o.message = juce::String::fromUTF8 ("« ") + nom + juce::String::fromUTF8 (" » : fichier absent ou trop gros (1 Mo au plus).");
        return o;
    }
    auto texte = f.loadFileAsString(); // UTF-8, marque d'ordre retiree
    if (genre == Genre::grille)
    {
        texte = texte.trim().replace ("\r\n", "\n").replace ("\r", "\n");
        juce::String erreur;
        int position = 0;
        o.ok = p.appliquerGrille (texte, erreur, position);
        if (! o.ok)
            o.message = juce::String::fromUTF8 ("Grille « ") + nom + juce::String::fromUTF8 (" » : ") + erreur
                        + (position > 0 ? juce::String::fromUTF8 (" (caractère ") + juce::String (position) + ")" : juce::String());
        return o;
    }
    PluginProcessor::RecetteOuverte infos;
    juce::String erreur;
    o.ok = p.ouvrirRecette (texte, erreur, infos);
    if (! o.ok)
    {
        o.message = juce::String::fromUTF8 ("Recette « ") + nom + juce::String::fromUTF8 (" » : ") + erreur;
        return o;
    }
    o.transport = true;
    o.tempo = infos.tempo;
    o.num = infos.num;
    o.den = infos.den;
    if (! infos.nonRepris.isEmpty())
        o.message = juce::String::fromUTF8 ("Recette ouverte. Pas repris (le chef ne les porte pas) : ")
                    + infos.nonRepris.joinIntoString (" ; ") + ".";
    return o;
}
} // namespace compost_app
