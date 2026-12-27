// Bouton DROP anime, commun a Cosmogony et au Drum Sequencer (demande de Zomban, 18/12/2026) : le meme bouton, la
// meme animation dans les deux plugins, pour qu'on lise l'etat du drop d'un coup d'oeil en live.
//
//   repos        : contour et texte orange, rien ne bouge.
//   arme         : le drop attend la prochaine mesure : contour qui clignote doucement.
//   montee       : le fond se remplit d'orange de gauche a droite (progression 0..1), des chevrons defilent de plus
//                  en plus vite et le contour bat de plus en plus serre.
//   respiration  : tout s'eteint (le vide avant l'impact), seul un fin contour blanc tremble.
//   impact       : eclair orange plein, une onde part du centre, puis l'eclat retombe en ~0,7 s.
//
// Couleurs : celles de droz::ui seulement (fond, texte, orange). Le bouton s'anime seul (minuterie interne, 30 im./s)
// et seulement quand il y a quelque chose a montrer : au repos, aucune minuterie ne tourne.
//
// Utilisation (fil de l'interface) :
//   droz::ui::BoutonDrop drop;            drop.onClick = [...];
//   drop.setEtat (droz::ui::BoutonDrop::Phase::montee, progression);   // a chaque tic de l'interface
#pragma once

#include "ui.h"

#include <cmath>

namespace droz::ui
{
class BoutonDrop : public juce::Button, private juce::Timer
{
public:
    /** Memes valeurs que droz::boson::PhaseDrop (0 a 3), plus « arme » : demande, attend la prochaine mesure. */
    enum class Phase : int { repos = 0, montee = 1, respiration = 2, impact = 3, arme = 4 };

    explicit BoutonDrop (const juce::String& texte = "Drop") : juce::Button (texte)
    {
        setButtonText (texte);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    ~BoutonDrop() override { stopTimer(); }

    /** Phase du drop et avancement de la montee (0..1). A appeler aussi souvent qu'on veut : ne repeint que si besoin. */
    void setEtat (Phase p, float progressionMontee = 0.0f)
    {
        progressionMontee = juce::jlimit (0.0f, 1.0f, std::isfinite (progressionMontee) ? progressionMontee : 0.0f);
        if (p == Phase::impact && phase != Phase::impact)
            eclat = 1.0f; // l'eclair part a l'entree dans l'impact
        const bool change = p != phase || std::abs (progressionMontee - progression) > 0.002f;
        phase = p;
        progression = progressionMontee;
        if (animer())
        {
            if (! isTimerRunning())
                startTimerHz (30);
        }
        else
        {
            stopTimer();
        }
        if (change)
            repaint();
    }

    /** Raccourci pour un entier 0..3 (droz::boson::PhaseDrop), avec ou sans drop arme. */
    void setEtat (int phaseBoson, float progressionMontee, bool armeEnAttente)
    {
        const auto p = phaseBoson >= 1 && phaseBoson <= 3 ? (Phase) phaseBoson : (armeEnAttente ? Phase::arme : Phase::repos);
        setEtat (p, progressionMontee);
    }

    Phase getPhase() const noexcept { return phase; }

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat().reduced (1.0f);
        const float coin = metrics::corner;
        const float t = (float) temps;
        auto texte = upper (getButtonText());
        auto couleurTexte = colours::accent;
        auto contour = colours::accent;
        float epaisseur = 1.5f;

        g.setColour (down ? colours::line : (over ? colours::line.withAlpha (0.6f) : colours::panel));
        g.fillRoundedRectangle (r, coin);

        switch (phase)
        {
            case Phase::repos:
                break;

            case Phase::arme:
            {
                const float a = 0.45f + 0.55f * (0.5f + 0.5f * std::sin (t * juce::MathConstants<float>::twoPi * 1.5f));
                contour = colours::accent.withAlpha (a);
                epaisseur = 2.0f;
                break;
            }

            case Phase::montee:
            {
                // remplissage
                g.saveState();
                g.reduceClipRegion (r.withWidth (r.getWidth() * progression).toNearestInt());
                g.setColour (colours::accent.withAlpha (0.35f + 0.45f * progression));
                g.fillRoundedRectangle (r, coin);
                g.restoreState();
                // chevrons qui defilent de plus en plus vite
                {
                    g.saveState();
                    g.reduceClipRegion (r.reduced (2.0f).toNearestInt());
                    const float pasX = 12.0f;
                    const float vitesse = 20.0f + 140.0f * progression; // pixels par seconde
                    const float decal = std::fmod (t * vitesse, pasX);
                    const float h = r.getHeight() * 0.28f, cy = r.getCentreY();
                    g.setColour (colours::text.withAlpha (0.10f + 0.20f * progression));
                    for (float x = r.getX() - pasX + decal; x < r.getRight(); x += pasX)
                    {
                        juce::Path p;
                        p.startNewSubPath (x, cy - h);
                        p.lineTo (x + h * 0.8f, cy);
                        p.lineTo (x, cy + h);
                        g.strokePath (p, juce::PathStrokeType (1.5f));
                    }
                    g.restoreState();
                }
                // contour qui bat de plus en plus vite (1 a 8 battements par seconde)
                const float freq = 1.0f + 7.0f * progression * progression;
                const float a = 0.5f + 0.5f * std::sin (t * juce::MathConstants<float>::twoPi * freq);
                contour = colours::accent.interpolatedWith (colours::text, 0.6f * a * progression);
                epaisseur = 1.5f + 1.5f * progression;
                couleurTexte = progression > 0.55f ? colours::background : colours::text;
                break;
            }

            case Phase::respiration:
            {
                g.setColour (colours::background);
                g.fillRoundedRectangle (r, coin);
                const float a = 0.35f + 0.65f * (0.5f + 0.5f * std::sin (t * juce::MathConstants<float>::twoPi * 10.0f));
                contour = colours::text.withAlpha (a);
                epaisseur = 1.0f;
                couleurTexte = colours::dim;
                break;
            }

            case Phase::impact:
            {
                const float e = juce::jmax (eclat, 0.18f); // l'impact dure au moins une mesure : un fond reste allume
                g.setColour (colours::accent.withAlpha (e));
                g.fillRoundedRectangle (r, coin);
                if (eclat > 0.0f)
                {
                    // onde qui part du centre
                    const float k = 1.0f - eclat;
                    const float rayon = k * r.getWidth() * 0.75f;
                    g.saveState();
                    g.reduceClipRegion (r.toNearestInt());
                    g.setColour (colours::text.withAlpha (eclat * 0.8f));
                    g.drawEllipse (juce::Rectangle<float> (rayon * 2.0f, rayon * 2.0f).withCentre (r.getCentre()), 1.0f + 3.0f * eclat);
                    g.restoreState();
                }
                contour = colours::text.withAlpha (0.4f + 0.6f * eclat);
                epaisseur = 2.0f;
                couleurTexte = e > 0.5f ? colours::background : colours::text;
                break;
            }
        }

        g.setColour (contour);
        g.drawRoundedRectangle (r, coin, epaisseur);
        g.setColour (couleurTexte);
        g.setFont (caps (12.0f));
        g.drawText (texte, getLocalBounds(), juce::Justification::centred, false);
    }

private:
    bool animer() const noexcept { return phase != Phase::repos || eclat > 0.0f; }

    void timerCallback() override
    {
        temps += 1.0 / 30.0;
        if (eclat > 0.0f)
            eclat = juce::jmax (0.0f, eclat - 1.0f / (30.0f * 0.7f));
        if (! animer())
            stopTimer();
        repaint();
    }

    Phase phase = Phase::repos;
    float progression = 0.0f, eclat = 0.0f;
    double temps = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoutonDrop)
};
} // namespace droz::ui
