// Un choix sans liste deroulante : des boutons cote a cote, relies a un parametre a choix. Regle ecrite :
// docs/HABILLAGE.md, « Tout sur un ecran ». Demande par Fx le 30/12/2026 pour Humus et Compost : le moins possible de
// changements de page et de listes, tout ce qui se regle se voit.
//  - placerBoutons : chaque bouton large comme son nom, le reste de la place partage entre eux.
//  - Boutons : la rangee complete, reliee au parametre (clic, automation et rappel d'etat la tiennent a jour).
#pragma once

#include <droz/ui.h>

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>
#include <numeric>

namespace droz::ui
{
/** Place des boutons cote a cote dans la zone, 4 pixels entre deux. */
inline void placerBoutons (const juce::Array<juce::TextButton*>& boutons, juce::Rectangle<int> zone)
{
    if (boutons.isEmpty())
        return;
    constexpr int ecart = 4;
    const auto police = policeLibelle (10.0f);
    juce::Array<int> largeurs;
    for (auto* b : boutons)
        largeurs.add (juce::GlyphArrangement::getStringWidthInt (police, libelle (b->getButtonText())));
    const int total = std::accumulate (largeurs.begin(), largeurs.end(), 0);
    const int libre = zone.getWidth() - ecart * (boutons.size() - 1) - total;
    int x = zone.getX();
    for (int i = 0; i < boutons.size(); ++i)
    {
        const int l = i == boutons.size() - 1 ? zone.getRight() - x : juce::jmax (8, largeurs[i] + libre / boutons.size());
        boutons[i]->setBounds (x, zone.getY(), l, zone.getHeight());
        x += l + ecart;
    }
}

/** Un choix entre deux a cinq valeurs : des `juce::TextButton` cote a cote, l'allume en `colours::choix`, relies a un parametre a
    choix. `valeurs` donne, pour chaque bouton, le rang du choix dans le parametre : l'ordre montre peut differer de
    celui du parametre, et un nom de bouton peut etre plus court que le choix (l'info-bulle dit le reste).
    `bulles` : une par bouton, ou une seule pour tous. Hauteur conseillee : metrics::row. */
class Boutons final : public juce::Component
{
public:
    Boutons (juce::RangedAudioParameter& p, const juce::StringArray& noms, const juce::Array<int>& rangs, const juce::StringArray& bulles)
        : parametre (p),
          valeurs (rangs),
          lien (p, [this] (float v) { montrer (juce::jlimit (0, juce::jmax (0, parametre.getNumSteps() - 1), juce::roundToInt (v))); })
    {
        for (int i = 0; i < noms.size(); ++i)
        {
            auto* bouton = boutons.add (new juce::TextButton (noms[i]));
            if (! bulles.isEmpty())
                bouton->setTooltip (bulles[juce::jmin (i, bulles.size() - 1)]);
            bouton->onClick = [this, i] { lien.setValueAsCompleteGesture ((float) valeurs[i]); };
            addAndMakeVisible (bouton);
        }
        lien.sendInitialUpdate();
    }

    void resized() override
    {
        juce::Array<juce::TextButton*> liste;
        for (auto* b : boutons)
            liste.add (b);
        placerBoutons (liste, getLocalBounds());
    }

    /** Le rang du choix en cours dans le parametre. */
    int valeur() const noexcept { return courante; }

    /** Appele sur le fil de l'interface quand le choix change, avec son rang (pour estomper ce qui n'a plus cours). */
    std::function<void (int)> quandChange;

private:
    void montrer (int rang)
    {
        for (int i = 0; i < boutons.size(); ++i)
            boutons[i]->setToggleState (valeurs[i] == rang, juce::dontSendNotification);
        if (rang != courante)
        {
            courante = rang;
            if (quandChange)
                quandChange (rang);
        }
    }

    juce::RangedAudioParameter& parametre;
    juce::Array<int> valeurs;
    juce::OwnedArray<juce::TextButton> boutons;
    int courante = -1;
    juce::ParameterAttachment lien; // declare en dernier : son rappel touche aux boutons

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Boutons)
};
} // namespace droz::ui
