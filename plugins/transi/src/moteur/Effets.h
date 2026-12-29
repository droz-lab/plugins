#pragma once

// Les effets d'une lane ou du master : les modules du CCB Rack de yoy, regles depuis les valeurs de Droz Transi. L'EQ a trois
// bandes est ecrit ici (celui du rack n'a pas d'etageres).

#include "../modele/Etat.h"
#include "Outils.h"
#include "dsp/CompProcessor.h"
#include "dsp/CrushProcessor.h"
#include "dsp/DelayProcessor.h"
#include "dsp/DistortionProcessor.h"
#include "dsp/FilterProcessor.h"
#include "dsp/MultibandProcessor.h"
#include "dsp/ReverbProcessor.h"

namespace transi
{
using Valeurs = std::array<float, nbIds>; // en unites vraies

class Effets
{
public:
    static constexpr int maxMorceau = 256;

    void prepare (double sampleRate);
    /** Cree et prepare les modules qui manquent pour cette lane. Jamais sur le fil audio. */
    void assurer (const Lane& l);
    /** Vide un module et le regle d'emblee sur ces valeurs. */
    void reset (int fx, const Lane& l, const Valeurs& v, double bpm, bool fenetre) noexcept;
    /** faux si le module n'est pas encore pret (il passe alors le son tel quel). */
    bool traiter (int fx, const Lane& l, const Valeurs& v, double bpm, bool fenetre, juce::AudioBuffer<float>& b) noexcept;
    /** Retard ajoute par cet effet, reglage compris. */
    int latence (int fx, const Lane& l) const noexcept;
    /** La plus grande latence possible d'une chaine de ce type. */
    int latenceMax (Type t) const noexcept;

private:
    struct Eq
    {
        double sr = 44100.0;
        float ic1[2][3] {}, ic2[2][3] {}, g[3] {}, fMid = 1000.0f;
        void reset() noexcept;
        void traiter (const Valeurs& v, juce::AudioBuffer<float>& b, bool net) noexcept;
        bool premier = true;
    };
    void regler (int fx, const Lane& l, const Valeurs& v, double bpm, bool fenetre) noexcept;
    template <typename M> struct Place
    {
        std::unique_ptr<M> possede;
        std::atomic<M*> pret { nullptr };
    };
    template <typename M> void creer (Place<M>& p);

    double sr = 44100.0;
    int latFiltre = 0, latDisto = 0, latComp = 0;
    Place<ccb::FilterProcessor> filtre;
    Place<ccb::CrushProcessor> crush;
    Place<ccb::DistortionProcessor> disto;
    Place<ccb::MultibandProcessor> multi;
    Place<ccb::DelayProcessor> delai;
    Place<ccb::ReverbProcessor> reverb;
    Place<ccb::CompProcessor> comp;
    Eq eq;
};
} // namespace transi
