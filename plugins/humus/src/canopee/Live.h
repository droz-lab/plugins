// Ce que Canopee entend du live, par Boson (libs/droz_live), tel qu'il est : les coups de kick et les montees de Cosmogony.
// Sans Boson, tout marche. Compost passe devant : tant qu'il joue, le reste ne compte pas.
#pragma once

#include "Canopee.h"

#include <droz/boson.h>

namespace canopee
{
class Live
{
public:
    /** Qui a donne le dernier coup : numeros stables, l'ecran les nomme. */
    enum Kick : int { personne, compost, drumSequencer, autre };

    /** Seulement ce qui se joue a partir de maintenant. */
    void preparer (const droz::boson::Lien& boson) noexcept
    {
        curseur = boson.teteActuelle();
        depuisCompost = 1.0e9;
        ouverture = 0.0f;
    }

    /** Une fois par bloc, apres `effets.transport`. `compostLa` : le plugin sait deja que Compost est la. `maintenantMs` :
        l'horloge du meneur, juce::Time::getMillisecondCounter() + 1. */
    void ecouter (const droz::boson::Lien& boson, Canopee& effets, double secondes, bool compostLa, bool enLecture, double noires, std::uint64_t maintenantMs) noexcept
    {
        namespace bo = droz::boson;
        depuisCompost = std::min (1.0e9, depuisCompost + secondes);
        bo::Evenement ev;
        for (int i = 0; i < bo::tailleAnneau && boson.recevoir (curseur, ev); ++i)
        {
            if (ev.type != bo::TypeEvenement::frappe || ev.note != 36 || ev.valeur == 0)
                continue;
            const bool deCompost = ev.source == bo::Source::compost;
            if (deCompost)
                depuisCompost = 0.0;
            else if (depuisCompost < silence)
                continue;
            effets.kick (ev.positionNoires);
            dernier = deCompost ? compost : ev.source == bo::Source::drumSequencer ? drumSequencer : autre;
        }

        // Pendant l'Inflation de Cosmogony, les queues s'ouvrent peu a peu ; elles reviennent a l'impact.
        ouverture = 0.0f; // la dose est lissee dans le moteur d'effets
        if (! compostLa && depuisCompost > silence && enLecture && boson.meneurVivant (maintenantMs) && boson.lire (etat)
            && (etat.drop == bo::PhaseDrop::montee || etat.drop == bo::PhaseDrop::respiration))
        {
            const double reste = etat.mesureImpact - noires, longueur = 4.0 * std::max (1, static_cast<int> (etat.monteeMesures));
            if (reste > 0.0)
                ouverture = std::clamp (static_cast<float> (1.0 - reste / longueur), 0.0f, 1.0f);
        }
    }

    float ouvertureDesQueues() const noexcept { return ouverture; }
    Kick source() const noexcept { return dernier; }

private:
    static constexpr double silence = 8.0; // secondes sans kick de Compost : il ne joue plus
    std::uint32_t curseur = 0;
    droz::boson::Etat etat {};
    double depuisCompost = 1.0e9;
    float ouverture = 0.0f;
    Kick dernier = personne;
};
} // namespace canopee
