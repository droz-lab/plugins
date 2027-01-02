// L'ecran de Droz Snare (YoY) par-dessus la Drum Machine, pour une piste de snare ou de clap.
#pragma once

#include "Outils.h"

namespace ddm::ui
{
class EcranSnare final : public juce::Component
{
public:
    explicit EcranSnare (Contexte& contexte);
    ~EcranSnare() override { fermer(); }
    void ouvrir (int piste);
    void fermer();
    /** L'horloge de l'interface : rend le coup quand la main s'arrete, suit un annuler ou un changement de kit. */
    void tic();
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    int pisteOuverte() const { return piste; }
    yoy::Snare* snare() { return s.get(); } // tests

private:
    bool suivre();
    void poser(); // le son du moment prend la piste
    Contexte& c;
    std::unique_ptr<yoy::Snare> s;
    std::unique_ptr<juce::Component> ecran; // detruit avant s
    juce::TextButton retour { "Fermer" };
    int piste = -1;
    uint32_t vue = 0, posee = 0, revision = 0;
    juce::uint32 change = 0;
    juce::String nom;  // celui que la snare a donne a la piste
    juce::String etat; // celui que porte la piste
};
} // namespace ddm::ui
