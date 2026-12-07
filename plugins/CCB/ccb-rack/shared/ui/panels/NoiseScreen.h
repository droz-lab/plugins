#pragma once

#include "ui/CCBScreen.h"
#include "ui/CCBComponents.h"
#include "ui/CCBValueReadout.h"
#include "ui/CCBNoiseScope.h"
#include "ui/CCBNoiseIcon.h"
#include "dsp/NoiseProcessor.h"

namespace ccb
{

/** Ecran de CCB Noise.
    En fond : l'oscilloscope defilant (enveloppe du signal, niveau du bruit) avec
    la ligne de Threshold a deplacer.
    Par-dessus : les deux slots A et B en grandes cartes :
      - fleches / molette / clic sur l'icone : type de bruit ;
      - glisser verticalement sur la carte : niveau (Maj = fin, double-clic = defaut) ;
      - petit interrupteur en haut a droite : marche / arret du slot ;
      - bouton REGLAGES (ou clic sur la carte) : ouvre les reglages detailles
        (Texture, Age, HP, LP, Width, Env Follow) dans un petit panneau flottant. */
class NoiseScreen : public CCBScreen
{
public:
    NoiseScreen (juce::AudioProcessorValueTreeState&, const NoiseProcessor&, juce::Colour accent);
    ~NoiseScreen() override;

    void advance (float seconds) override;
    void paint (juce::Graphics&) override;
    void resized() override;

    /** Ouvre / ferme le panneau detaille d'un slot (-1 = aucun). Public pour les captures. */
    void showDetails (int slot);
    int getOpenDetails() const noexcept { return openDetails; }
    /** Captures sans boucle de messages : fait avancer l'oscilloscope (il a sa propre horloge). */
    void stepScope() { scope.pollNow(); scope.pollNow(); }

private:
    struct Card;
    struct Details;

    juce::AudioProcessorValueTreeState& state;
    const NoiseProcessor& noise;
    CCBNoiseScope scope;
    std::unique_ptr<Card> cards[2];
    std::unique_ptr<Details> details[2];
    int openDetails = -1;
};

} // namespace ccb
