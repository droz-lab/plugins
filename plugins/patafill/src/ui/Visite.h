// Visite guidee de Patafill : quelques bulles montrees a la premiere ouverture (puis par le bouton « ? »).
// Chaque etape eclaire une zone de la fenetre (le reste s'assombrit) et l'explique en deux ou trois phrases.
// Vue une fois : notee dans les reglages de l'utilisateur (Droz/Patafill/patafill.settings), pas dans le projet.
#pragma once

#include "Commun.h"
#include "Patafora.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace pf::ui
{
class Visite final : public juce::Component
{
public:
    struct Etape
    {
        int page = -1; // page a montrer (0 = Pool, 1 = Fill, 2 = FX), -1 = ne change pas
        std::function<juce::Rectangle<int>()> zone; // zone eclairee ; vide = aucune (bulle au centre)
        juce::String titre, texte;
    };

    Visite()
    {
        for (auto* b : { &suivant, &precedent, &passer })
        {
            addAndMakeVisible (*b);
            b->setWantsKeyboardFocus (false);
        }
        suivant.onClick = [this] { aller (index + 1); };
        precedent.onClick = [this] { aller (index - 1); };
        passer.onClick = [this] { finir(); };
        setWantsKeyboardFocus (true);
    }

    std::vector<Etape> etapes;
    std::function<void (int)> montrerPage;

    /** Vrai si la visite n'a jamais ete vue par cet utilisateur. */
    static bool premiereFois() { return ! reglages().getBoolValue ("visite_vue", false); }

    void demarrer()
    {
        if (etapes.empty())
            return;
        setVisible (true);
        toFront (true);
        aller (0);
    }

    void paint (juce::Graphics& g) override
    {
        juce::Path ombre;
        ombre.addRectangle (getLocalBounds().toFloat());
        if (! cible.isEmpty())
        {
            ombre.addRoundedRectangle (cible.toFloat().expanded (6.0f), 8.0f);
            ombre.setUsingNonZeroWinding (false);
        }
        g.setColour (pf::look::colours::background.darker (0.6f).withAlpha (0.72f));
        g.fillPath (ombre);
        if (! cible.isEmpty())
        {
            g.setColour (pf::look::colours::accent.withAlpha (0.25f));
            g.drawRoundedRectangle (cible.toFloat().expanded (8.0f), 9.0f, 5.0f);
            g.setColour (pf::look::colours::accent);
            g.drawRoundedRectangle (cible.toFloat().expanded (6.0f), 8.0f, 1.6f);
        }
        // Bulle.
        const auto b = bulle.toFloat();
        g.setColour (pf::look::colours::background.withAlpha (0.97f));
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (pf::look::colours::accent);
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.3f);
        auto in = bulle.reduced (16, 12);
        const auto& e = etapes[static_cast<size_t> (index)];
        g.setFont (pf::look::grand (15.0f));
        g.drawText (e.titre, in.removeFromTop (22), juce::Justification::centredLeft);
        g.setColour (pf::look::colours::dim);
        g.setFont (pf::look::body (10.0f));
        g.drawText (juce::String (index + 1) + " / " + juce::String (static_cast<int> (etapes.size())), bulle.reduced (16, 12).removeFromTop (22),
                    juce::Justification::centredRight);
        in.removeFromTop (6);
        texte (e.texte, static_cast<float> (in.getWidth())).draw (g, in.withTrimmedBottom (34).toFloat());
    }

    void resized() override { placer(); }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey)
            finir();
        else if (k == juce::KeyPress::rightKey || k == juce::KeyPress::returnKey || k == juce::KeyPress::spaceKey)
            aller (index + 1);
        else if (k == juce::KeyPress::leftKey)
            aller (index - 1);
        return true;
    }

private:
    static juce::PropertiesFile& reglages()
    {
        static juce::PropertiesFile f ([] {
            juce::PropertiesFile::Options o;
            o.applicationName = "patafill";
            o.filenameSuffix = ".settings";
            o.folderName = "Droz/Patafill";
            o.osxLibrarySubFolder = "Application Support";
            return o;
        }());
        return f;
    }

    static juce::TextLayout texte (const juce::String& t, float largeur)
    {
        juce::AttributedString a;
        a.append (t, pf::look::body (13.0f), pf::look::colours::text);
        a.setLineSpacing (3.0f);
        juce::TextLayout l;
        l.createLayout (a, largeur);
        return l;
    }

    void aller (int i)
    {
        if (i >= static_cast<int> (etapes.size()))
        {
            finir();
            return;
        }
        index = std::max (0, i);
        const auto& e = etapes[static_cast<size_t> (index)];
        if (e.page >= 0 && montrerPage)
            montrerPage (e.page);
        cible = e.zone ? e.zone() : juce::Rectangle<int>();
        precedent.setVisible (index > 0);
        suivant.setButtonText (index + 1 == static_cast<int> (etapes.size()) ? u8 ("Terminer") : u8 ("Suivant"));
        placer();
        grabKeyboardFocus();
        repaint();
    }

    void placer()
    {
        if (etapes.empty() || index >= static_cast<int> (etapes.size()))
            return;
        constexpr int lb = 430;
        const int ht = static_cast<int> (std::ceil (texte (etapes[static_cast<size_t> (index)].texte, lb - 32.0f).getHeight()));
        const int hb = 12 + 22 + 6 + ht + 14 + 34;
        const auto ecran = getLocalBounds().reduced (16);
        juce::Rectangle<int> b (lb, hb);
        if (cible.isEmpty())
            b = b.withCentre (ecran.getCentre());
        else if (cible.getBottom() + 20 + hb <= ecran.getBottom())
            b = b.withPosition (cible.getCentreX() - lb / 2, cible.getBottom() + 20);
        else if (cible.getY() - 20 - hb >= ecran.getY())
            b = b.withPosition (cible.getCentreX() - lb / 2, cible.getY() - 20 - hb);
        else if (cible.getRight() + 20 + lb <= ecran.getRight())
            b = b.withPosition (cible.getRight() + 20, cible.getCentreY() - hb / 2);
        else
            b = b.withPosition (cible.getX() - 20 - lb, cible.getCentreY() - hb / 2);
        bulle = b.constrainedWithin (ecran);
        auto bas = bulle.reduced (16, 12).removeFromBottom (26);
        suivant.setBounds (bas.removeFromRight (104));
        bas.removeFromRight (8);
        precedent.setBounds (bas.removeFromRight (104));
        passer.setBounds (bas.removeFromLeft (120));
    }

    void finir()
    {
        reglages().setValue ("visite_vue", true);
        reglages().saveIfNeeded();
        setVisible (false);
        if (montrerPage)
            montrerPage (1);
    }

    juce::TextButton suivant { u8 ("Suivant") }, precedent { u8 ("Précédent") }, passer { u8 ("Passer la visite") };
    int index = 0;
    juce::Rectangle<int> cible, bulle;
};
} // namespace pf::ui
