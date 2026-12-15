// Animations de Patafill (ne prennent jamais la souris) :
//   confettis : a chaque coup joue, quelques confettis dans la couleur de sa lane partent du titre vers les cotes ;
//     ils sont dessines DERRIERE l'interface (Contenu::paint appelle dessinerParticules), ceux qui tombent meurent vite ;
//   le titre PATAFILL pulse a chaque coup, selon sa velocite (pulsation(), lue par Contenu::paint) ;
//   Generate et Random magiques : halo qui respire et etincelle qui fait le tour du bouton (par-dessus tout) ;
//     au clic, onde de choc et poussiere ; Generate balaie aussi le break de lumiere. Avec une selection sur le
//     break, le halo de Generate passe au bleu clair et scintille.
// Le break vivant (pastille qui saute, trainee de la tete de lecture) est dessine par VueBreak.
// Tout s'eteint avec l'interrupteur Animations (garde dans l'etat du plugin). Aleatoire seme : meme dessin a chaque fois.
#pragma once

#include "../PluginProcessor.h"
#include "Commun.h"

namespace pf::ui
{
class Animations final : public juce::Component, private juce::Timer
{
    static inline const juce::Colour or_ = pf::look::colours::accent, blanc_ = pf::look::colours::text, bleu_ = pf::look::colours::selection;

public:
    Animations (PluginProcessor& p) : proc (p)
    {
        setInterceptsMouseClicks (false, false);
        particules.reserve (maxParticules);
        startTimerHz (60);
    }

    std::function<juce::Rectangle<float>()> zoneGenerer, zoneBreak, zoneHasard;
    std::function<bool()> selectionActive;
    std::function<void()> repeindreTitre;
    float pulsation() const { return proc.animationsAllumees() ? pulse : 0.0f; }
    std::function<juce::Point<float>()> centreTitre;
    std::function<juce::Colour (int son)> couleurSon;

    /** Clic sur Generate : onde de choc, poussiere, balayage du break. */
    void declencherGenerate()
    {
        if (! proc.animationsAllumees() || ! zoneGenerer)
            return;
        choc = 0.0f;
        centreChoc = zoneGenerer().getCentre();
        couleurChoc = selectionActive && selectionActive() ? bleu_ : or_;
        balayage = 0.0f;
        poussiere (centreChoc, couleurChoc);
    }

    /** Clic sur Random (page FX) : meme magie que Generate, sans balayage. */
    void declencherHasard()
    {
        if (! proc.animationsAllumees() || ! zoneHasard)
            return;
        const auto z = zoneHasard();
        if (z.isEmpty())
            return;
        choc = 0.0f;
        centreChoc = z.getCentre();
        couleurChoc = or_;
        poussiere (centreChoc, or_);
    }

    /** Confettis et poussiere, derriere l'interface (appele par Contenu::paint, juste apres le fond). */
    void dessinerParticules (juce::Graphics& g) const
    {
        if (! proc.animationsAllumees())
            return;
        for (const auto& p : particules)
        {
            const float vie = 1.0f - p.age / p.duree;
            if (p.poussiere)
            {
                g.setColour (p.couleur.withAlpha (0.85f * vie));
                g.fillEllipse (p.x - p.taille, p.y - p.taille, 2.0f * p.taille, 2.0f * p.taille);
            }
            else
            {
                juce::Path r;
                r.addRectangle (-p.taille, -p.taille * 0.45f, 2.0f * p.taille, 0.9f * p.taille);
                r.applyTransform (juce::AffineTransform::rotation (p.angle).scaled (1.0f, 0.35f + 0.65f * std::abs (std::cos (p.angle * 1.7f))).translated (p.x, p.y));
                g.setColour (p.couleur.withAlpha (std::min (1.0f, 1.6f * vie)));
                g.fillPath (r);
            }
        }
    }

    void paint (juce::Graphics& g) override
    {
        if (! proc.animationsAllumees())
            return;
        // Halo qui respire autour de Generate (et de Random), et une etincelle qui en fait le tour.
        const bool bleu = selectionActive && selectionActive();
        if (zoneGenerer)
            halo (g, zoneGenerer(), bleu ? bleu_ : or_, bleu ? 0.65f + 0.35f * std::sin (temps * 19.0f) : 1.0f, 0.0f);
        if (zoneHasard)
        {
            const auto z = zoneHasard();
            if (! z.isEmpty())
                halo (g, z, or_, 1.0f, 0.5f);
        }
        // Onde de choc.
        if (choc >= 0.0f)
        {
            const float x = choc / dureeChoc;
            const float r = 20.0f + x * 260.0f;
            g.setColour (couleurChoc.withAlpha (0.55f * (1.0f - x)));
            g.drawEllipse (juce::Rectangle<float> (2.0f * r, 1.2f * r).withCentre (centreChoc), 2.5f * (1.0f - x) + 0.5f);
        }
        // Balayage de lumiere sur le nouveau break.
        if (balayage >= 0.0f && zoneBreak)
        {
            const auto z = zoneBreak();
            const float x = z.getX() + (balayage / dureeBalayage) * (z.getWidth() + 160.0f) - 80.0f;
            juce::ColourGradient gr (or_.withAlpha (0.0f), x - 80.0f, 0.0f, or_.withAlpha (0.0f), x + 80.0f, 0.0f, false);
            gr.addColour (0.5, blanc_.withAlpha (0.16f));
            g.setGradientFill (gr);
            juce::Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (z.toNearestInt());
            g.fillRect (juce::Rectangle<float> (x - 80.0f, z.getY(), 160.0f, z.getHeight()));
        }
    }

private:
    struct Particule
    {
        float x, y, vx, vy, age, duree;
        juce::Colour couleur;
        float taille, angle, rotation;
        bool poussiere;
    };
    static constexpr size_t maxParticules = 420;
    static constexpr float dureeChoc = 0.7f, dureeBalayage = 0.65f;

    void ajouter (const Particule& p)
    {
        if (particules.size() < maxParticules)
            particules.push_back (p);
    }

    void halo (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour teinte, float force, float dephasage) const
    {
        const float souffle = 0.5f + 0.5f * std::sin (temps * 2.2f + dephasage * 3.0f);
        for (int k = 4; k >= 1; --k)
        {
            g.setColour (teinte.withAlpha (force * (0.05f + 0.07f * souffle) / static_cast<float> (k)));
            g.fillRoundedRectangle (b.expanded (static_cast<float> (k) * (2.5f + 1.5f * souffle)), 6.0f + static_cast<float> (k) * 2.0f);
        }
        const float t = std::fmod (temps * 0.35f + dephasage, 1.0f);
        const auto e = pointSurBord (b.expanded (2.0f), t);
        for (int k = 0; k < 6; ++k)
        {
            const auto q = pointSurBord (b.expanded (2.0f), std::fmod (t - static_cast<float> (k) * 0.012f + 1.0f, 1.0f));
            const float r = 2.6f - static_cast<float> (k) * 0.35f;
            g.setColour (blanc_.interpolatedWith (teinte, static_cast<float> (k) / 6.0f).withAlpha (0.9f - static_cast<float> (k) * 0.14f));
            g.fillEllipse (q.x - r, q.y - r, 2.0f * r, 2.0f * r);
        }
        g.setColour (blanc_.withAlpha (0.25f));
        g.fillEllipse (e.x - 6.0f, e.y - 6.0f, 12.0f, 12.0f);
    }

    void poussiere (juce::Point<float> o, juce::Colour teinte)
    {
        for (int i = 0; i < 46; ++i)
        {
            const float a = alea.nextFloat() * juce::MathConstants<float>::twoPi, v = 60.0f + alea.nextFloat() * 220.0f;
            ajouter ({ o.x, o.y, std::cos (a) * v, std::sin (a) * v - 40.0f, 0.0f, 0.7f + alea.nextFloat() * 0.6f,
                       teinte.interpolatedWith (blanc_, alea.nextFloat() * 0.5f), 1.2f + alea.nextFloat() * 1.8f, 0.0f, 0.0f, true });
        }
    }

    static juce::Point<float> pointSurBord (juce::Rectangle<float> r, float t)
    {
        const float per = 2.0f * (r.getWidth() + r.getHeight());
        float d = t * per;
        if (d < r.getWidth()) return { r.getX() + d, r.getY() };
        d -= r.getWidth();
        if (d < r.getHeight()) return { r.getRight(), r.getY() + d };
        d -= r.getHeight();
        if (d < r.getWidth()) return { r.getRight() - d, r.getBottom() };
        d -= r.getWidth();
        return { r.getX(), r.getBottom() - d };
    }

    void timerCallback() override
    {
        const bool on = proc.animationsAllumees();
        if (! on)
        {
            if (etaitAllume)
            {
                particules.clear();
                choc = balayage = -1.0f;
                repaint();
            }
            etaitAllume = false;
            return;
        }
        etaitAllume = true;
        constexpr float dt = 1.0f / 60.0f;
        temps += dt;
        if (choc >= 0.0f && (choc += dt) > dureeChoc)
            choc = -1.0f;
        if (balayage >= 0.0f && (balayage += dt) > dureeBalayage)
            balayage = -1.0f;

        // Confettis : un coup vient de partir (la tete de lecture l'a passe depuis la derniere image).
        const double tic = proc.ticLecture();
        const auto& f = proc.fillCourant();
        if (tic >= 0.0 && ticVu >= 0.0 && tic > ticVu && centreTitre)
        {
            const auto o = centreTitre();
            for (int i = 0; i < f.nbCoups; ++i)
                if (f.coups[i].tic > ticVu && f.coups[i].tic <= tic)
                {
                    const auto& cp = f.coups[i];
                    const auto col = couleurSon ? couleurSon (cp.son) : or_;
                    pulse = std::max (pulse, juce::jlimit (0.15f, 1.0f, cp.velocite * f.accentA (cp.tic) * (cp.fantome ? 0.4f : 1.0f)));
                    for (int k = 0; k < 7; ++k)
                    {
                        // Vers les cotes, un peu vers le haut : ils s'ouvrent en eventail de part et d'autre du titre.
                        const float cote = (k % 2 == 0) ? -1.0f : 1.0f;
                        const float a = juce::MathConstants<float>::pi * (-0.12f + 0.3f * alea.nextFloat());
                        const float v = 160.0f + alea.nextFloat() * 260.0f;
                        ajouter ({ o.x + cote * (60.0f + alea.nextFloat() * 50.0f), o.y + (alea.nextFloat() - 0.5f) * 14.0f, cote * std::cos (a) * v,
                                   -std::sin (a) * v * 0.7f, 0.0f, 1.1f + alea.nextFloat() * 0.8f, col.brighter (alea.nextFloat() * 0.3f),
                                   3.0f + alea.nextFloat() * 2.5f, alea.nextFloat() * 6.0f, (alea.nextFloat() - 0.5f) * 14.0f, false });
                    }
                }
        }
        ticVu = tic < ticVu ? -1.0 : tic; // retour au debut (nouvelle note, boucle) : on repart
        if (tic >= 0.0 && ticVu < 0.0)
            ticVu = tic - 1.0e-6;

        if (pulse > 0.0f)
        {
            pulse = std::max (0.0f, pulse - dt * 4.5f); // ~0,2 s
            if (repeindreTitre)
                repeindreTitre();
        }
        for (auto& p : particules)
        {
            // Un confetti qui tombe vieillit vite : il disparait avant d'atteindre le bas de la fenetre.
            p.age += dt * (! p.poussiere && p.vy > 60.0f ? 2.6f : 1.0f);
            p.vy += (p.poussiere ? 120.0f : 260.0f) * dt; // gravite
            p.vx *= p.poussiere ? 0.97f : 0.985f;
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.angle += p.rotation * dt;
        }
        particules.erase (std::remove_if (particules.begin(), particules.end(), [] (const Particule& p) { return p.age >= p.duree; }), particules.end());

        if (! particules.empty() || choc >= 0.0f || balayage >= 0.0f || particulesAvant)
            repaint();
        else
        {
            if (zoneGenerer)
                repaint (zoneGenerer().expanded (24.0f).toNearestInt());
            if (zoneHasard && ! zoneHasard().isEmpty())
                repaint (zoneHasard().expanded (24.0f).toNearestInt());
        }
        particulesAvant = ! particules.empty() || choc >= 0.0f || balayage >= 0.0f;
    }

    PluginProcessor& proc;
    std::vector<Particule> particules;
    juce::Random alea { 1789 };
    float temps = 0.0f, choc = -1.0f, balayage = -1.0f, pulse = 0.0f;
    juce::Point<float> centreChoc;
    juce::Colour couleurChoc = or_;
    double ticVu = -1.0;
    bool etaitAllume = true, particulesAvant = false;
};
} // namespace pf::ui
