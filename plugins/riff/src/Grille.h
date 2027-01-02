// Droz Riff : la grille d'une sequence. Le noyau en orange, les ornements en cyan, ce qui vient de changer cercle d'ambre.
// Les deux grilles ont la meme echelle : on voit les deux boucles se decaler.
#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <bitset>

/** L'outil en main et la grille touchee en dernier : communs aux deux grilles, comme la barre d'outils d'Orbiter. */
struct EditionGrille
{
    enum Outil { selection = 0, crayon, gomme, accent, nbOutils };
    Outil outil = crayon;
    int active = 0;
};

class Grille final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Grille (PluginProcessor& p, EditionGrille& e, int sequence);

    /** Le motif a dessiner et le nombre de pas de la vue (commun aux deux grilles). */
    void montrer (const riff::Riff& r, int pasVisibles);
    /** A chaque tic : la tete de lecture, la tonalite. */
    void suivre();
    // Sur la selection, ou sur toute la boucle quand rien n'est choisi (copier) ; rend vrai si quelque chose s'est passe
    void toutChoisir (bool oui = true);
    bool effacer();
    bool copier() const;
    bool coller();
    bool pousser (int pas, int degres);
    /** Le rectangle d'une note, pour le dessin, la souris et les tests. */
    juce::Rectangle<float> place (int pas, int m, int duree) const;
    bool choix() const noexcept { return choisies.any(); }
    /** Ou la partie liee a frappe a la derniere mesure, un bit par pas ; 0 : pas de lien, ou rien entendu. */
    uint32_t masque = 0;
    std::function<void()> touchee;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    struct Cible { int note = -1, voix = 0; bool bord = false; };
    using Choisies = std::bitset<riff::maxPas>;
    bool ecrite() const noexcept { return seq < motif.nb; }
    const riff::Voie& voie() const noexcept { return motif.v[(size_t) seq]; }
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().withTrimmedLeft (34.0f).reduced (1.0f); }
    float largeurPas() const { return zone().getWidth() / (float) vue; }
    float hauteurLigne() const { return zone().getHeight() / (float) (haut - bas + 1); }
    int pasA (float x) const { return (int) std::floor ((x - zone().getX()) / largeurPas()); }
    int hauteurA (float y) const { return haut - (int) std::floor ((y - zone().getY()) / hauteurLigne()); }
    int dansGamme (int m) const;
    Cible trouver (juce::Point<float>) const;
    void ecrire (const std::function<void (riff::Voie&)>& f);
    void enlever (const Cible&);
    void poser (riff::Voie& w, int pas, int hauteur) const;
    void menu (int pas);
    static void deplacer (riff::Voie& w, const riff::Voie& depart, Choisies& quoi, int pas, int degres, int ton);

    PluginProcessor& proc;
    EditionGrille& edition;
    const int seq;
    riff::Riff motif;
    int vue = 32, bas = 40, haut = 64;
    int pasLu = -1, tonique = 9, decalage = 0, mode = 1;
    bool calcul = false;

    enum class Geste { aucun, deplacer, allonger, lasso, gommer, accentuer } geste = Geste::aucun;
    riff::Voie depart;            // la boucle au debut du geste : chaque deplacement repart d'elle
    Choisies choisies, auDepart;
    juce::Point<float> ancre;
    juce::Rectangle<float> cadre; // le lasso
    int pasTenu = -1, hauteurTenue = 0, survol = -1, neuve = -1;
    bool commence = false, accentPose = true;
};
