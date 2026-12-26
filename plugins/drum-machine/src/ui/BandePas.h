// Les pas de la piste choisie, sur la page Synthese : on les ecrit sans quitter le son.
#pragma once

#include "../Sequenceur.h"
#include "Outils.h"

namespace ddm::ui
{
class BandePas final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BandePas (Contexte& contexte) : c (contexte), seq (*contexte.p.seq)
    {
        setTooltip (fr ("Les pas de la piste, partie A et partie B. Clic : poser ou enlever. Glisser vers le haut ou le bas : la vélocité."));
    }

    void tic()
    {
        const auto r = seq.reglages();
        const int pas = seq.hostPlaying.load() ? seq.pasJoue.load() : -1;
        const int ou = pas >= 0 && dds::partieDe (r.forme, std::max (0, seq.mesureJouee.load()) % 4) == 'B' ? 1 : 0;
        if (c.piste != pisteVue || seq.versionEditionsUI() != versionVue || std::memcmp (&r, &reglagesVus, sizeof (r)) != 0)
        {
            pisteVue = c.piste;
            versionVue = seq.versionEditionsUI();
            reglagesVus = r;
            const auto q = seq.phraseActuelle (1u << pisteVue);
            nb = juce::jlimit (1, dds::maxPas, q.pas);
            for (int s = 0; s < dds::maxPas; ++s)
            {
                motif[0][(size_t) s] = q.a[pisteVue][s];
                motif[1][(size_t) s] = q.b[pisteVue][s];
            }
            repaint();
        }
        if (pas != pasVu || ou != partieVue)
        {
            pasVu = pas;
            partieVue = ou;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        droz::ui::drawPanel (g, getLocalBounds());
        const auto teinte = couleurGroupe (c.m.r, c.laPiste().groupe);
        const int temps = dds::pasParTemps (nb);
        for (int k = 0; k < 2; ++k)
        {
            const auto l = rangee (k);
            g.setColour (k == partieVue && pasVu >= 0 ? couleurs::text : couleurs::dim);
            g.setFont (droz::ui::caps (10.0f));
            g.drawText (k == 0 ? "A" : "B", 0, (int) l.getY(), (int) xCases, (int) l.getHeight(), juce::Justification::centred);
            for (int s = 0; s < nb; ++s)
            {
                const auto r = rCase (k, s);
                const auto& q = motif[(size_t) k][(size_t) s];
                g.setColour ((s / temps) % 2 == 0 ? couleurs::background : couleurs::line.withAlpha (0.35f));
                g.fillRoundedRectangle (r, 2.0f);
                g.setColour (couleurs::line);
                g.drawRoundedRectangle (r.reduced (0.5f), 2.0f, 1.0f);
                if (q.on)
                {
                    const float h = std::max (4.0f, r.getHeight() * (float) q.vel / 127.0f);
                    g.setColour (teinte.withMultipliedAlpha (0.45f + 0.55f * (float) q.prob / 100.0f));
                    g.fillRoundedRectangle (r.withTop (r.getBottom() - h), 2.0f);
                    if (q.roll > 1)
                    {
                        g.setColour (couleurs::surAccent);
                        g.setFont (droz::ui::body (10.0f));
                        g.drawText (juce::String (juce::CharPointer_UTF8 ("×")) + juce::String ((int) q.roll), r, juce::Justification::centredBottom);
                    }
                }
                if (k == partieVue && s == pasVu)
                {
                    g.setColour (couleurs::accent);
                    g.drawRoundedRectangle (r.reduced (0.5f), 2.0f, 1.5f);
                }
            }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        tenu = -1;
        for (int k = 0; k < 2; ++k)
            for (int s = 0; s < nb; ++s)
                if (rCase (k, s).expanded (1.0f, 2.0f).contains (e.position))
                {
                    partie = k;
                    tenu = s;
                }
        if (tenu < 0)
            return;
        depart = motif[(size_t) partie][(size_t) tenu];
        pose = ! depart.on;
        seq.debutGeste();
        if (pose)
        {
            depart = dds::note (100);
            ecrire (depart);
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (tenu < 0 || (! regle && std::abs (e.getDistanceFromDragStartY()) < 3))
            return;
        regle = true;
        auto q = depart;
        q.vel = (uint8_t) juce::jlimit (1, 127, (int) depart.vel - e.getDistanceFromDragStartY() * 2);
        ecrire (q);
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (tenu >= 0 && ! regle && ! pose)
            ecrire (dds::Pas {});
        regle = false;
        tenu = -1;
    }

private:
    static constexpr float xCases = 30.0f;
    juce::Rectangle<float> rangee (int k) const
    {
        const float h = ((float) getHeight() - 8.0f * 2.0f - 6.0f) * 0.5f;
        return { xCases, 8.0f + (float) k * (h + 6.0f), (float) getWidth() - xCases - 10.0f, h };
    }
    juce::Rectangle<float> rCase (int k, int s) const
    {
        const auto l = rangee (k);
        const float w = l.getWidth() / (float) nb;
        return { l.getX() + w * (float) s, l.getY(), w - 3.0f, l.getHeight() };
    }
    void ecrire (const dds::Pas& q)
    {
        seq.ecrirePas (partie, pisteVue, tenu, q);
        tic();
    }

    Contexte& c;
    SeqProcessor& seq;
    std::array<std::array<dds::Pas, dds::maxPas>, 2> motif {};
    dds::Reglages reglagesVus {};
    uint32_t versionVue = 0xffffffffu;
    int pisteVue = -1, nb = 16, pasVu = -1, partieVue = 0;
    int tenu = -1, partie = 0;
    bool pose = false, regle = false;
    dds::Pas depart;
};
} // namespace ddm::ui
