// Droz Riff : la grille d'une sequence. Le noyau en orange, les ornements en cyan, ce qui vient de changer cercle d'ambre.
// Les deux grilles ont la meme echelle : on voit les deux boucles se decaler.
#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

class Grille final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Grille (PluginProcessor& p, int sequence);

    /** Le motif a dessiner et le nombre de pas de la vue (commun aux deux grilles). */
    void montrer (const riff::Riff& r, int pasVisibles);
    /** A chaque tic : la tete de lecture, la tonalite. */
    void suivre();

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    struct Cible { int note = -1; bool bord = false; };
    bool ecrite() const noexcept { return seq < motif.nb; }
    const riff::Voie& voie() const noexcept { return motif.v[(size_t) seq]; }
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().withTrimmedLeft (34.0f).reduced (1.0f); }
    float largeurPas() const { return zone().getWidth() / (float) vue; }
    float hauteurLigne() const { return zone().getHeight() / (float) (haut - bas + 1); }
    juce::Rectangle<float> place (int pas, int m, int duree) const;
    int pasA (float x) const { return (int) std::floor ((x - zone().getX()) / largeurPas()); }
    int hauteurA (float y) const { return haut - (int) std::floor ((y - zone().getY()) / hauteurLigne()); }
    int dansGamme (int m) const;
    Cible trouver (juce::Point<float>) const;
    void changer (int pas, const std::function<void (riff::Note&)>& f, bool debut);
    void menu (int pas);

    PluginProcessor& proc;
    const int seq;
    riff::Riff motif;
    int vue = 32, bas = 40, haut = 64;
    int pasLu = -1, tonique = 9, decalage = 0, mode = 1;
    bool calcul = false;

    enum class Geste { aucun, deplacer, allonger } geste = Geste::aucun;
    int pasNeuf = -1, prise = 0; // la note du premier clic ; ou la note est tenue
    int pasTenu = -1, hauteurTenue = 0, survol = -1;
    bool commence = false;
};
