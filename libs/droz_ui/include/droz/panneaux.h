// Panneaux a onglets des plugins Droz (24/12, demande de Zomban pour le Drum Sequencer, Orbiter et Cosmogony) :
// une fenetre en bas et une fenetre a droite. Chacune montre la page (le « mode ») qu'on choisit dans son en-tete,
// et chacune se replie. Une page n'est jamais dans les deux fenetres a la fois : la choisir d'un cote l'echange
// avec celle de l'autre cote.
//
//  - Disposition : quelle page dans quelle fenetre, et ce qui est replie. A garder dans l'etat du plugin
//    (ecrire() / lire()), pour retrouver ses fenetres comme on les a laissees.
//  - EnteteOnglets : l'en-tete d'une fenetre. Assez de place : les onglets cote a cote. Sinon : le nom de la page
//    avec un menu. A droite, le bouton qui replie. Repliee a droite, la fenetre devient une bande verticale
//    (chevron et nom de la page) ; repliee en bas, il ne reste que l'en-tete.
//
// Le plugin garde ses pages (ses composants) et les place dans le rectangle de la fenetre qui les montre :
// la bibliotheque ne fait que l'en-tete et le choix. Couleurs de droz::ui::colours seulement.
#pragma once

#include <droz/ui.h>

namespace droz::ui
{
/** Quelle page montre chaque fenetre, et ce qui est replie. */
struct Disposition
{
    int bas = 0, droite = 1;
    bool basReplie = false, droiteReplie = false;

    /** Montre `page` dans la fenetre de droite (aDroite) ou du bas. Si l'autre fenetre la montrait deja,
        elle prend la page que celle-ci quitte. */
    void choisir (bool aDroite, int page)
    {
        int& ici = aDroite ? droite : bas;
        int& autre = aDroite ? bas : droite;
        if (autre == page)
            autre = ici;
        ici = page;
    }

    bool replie (bool aDroite) const { return aDroite ? droiteReplie : basReplie; }
    void replier (bool aDroite, bool r) { (aDroite ? droiteReplie : basReplie) = r; }
    int page (bool aDroite) const { return aDroite ? droite : bas; }

    /** Texte court pour l'etat du plugin, ex. « b=0;d=4;rb=0;rd=1 ». */
    juce::String ecrire() const
    {
        return "b=" + juce::String (bas) + ";d=" + juce::String (droite) + ";rb=" + juce::String ((int) basReplie)
               + ";rd=" + juce::String ((int) droiteReplie);
    }

    /** Lecture tolerante : ce qui manque ou sort des pages garde sa valeur. Deux fenetres sur la meme page :
        celle de droite passe a une autre. */
    void lire (const juce::String& t, int nbPages)
    {
        for (const auto& morceau : juce::StringArray::fromTokens (t, ";", {}))
        {
            const auto cle = morceau.upToFirstOccurrenceOf ("=", false, false).trim();
            const auto valeur = morceau.fromFirstOccurrenceOf ("=", false, false).trim();
            if (valeur.isEmpty() || ! valeur.containsOnly ("0123456789"))
                continue; // illisible : on garde la valeur actuelle
            const int v = valeur.getIntValue();
            if (cle == "b" && v >= 0 && v < nbPages) bas = v;
            else if (cle == "d" && v >= 0 && v < nbPages) droite = v;
            else if (cle == "rb") basReplie = v != 0;
            else if (cle == "rd") droiteReplie = v != 0;
        }
        const int n = juce::jmax (1, nbPages);
        bas = juce::jlimit (0, n - 1, bas);
        droite = juce::jlimit (0, n - 1, droite);
        if (n > 1 && bas == droite)
            droite = (bas + 1) % n;
    }
};

/** L'en-tete d'une fenetre a onglets (bas ou droite). Dessine seul, sans composant enfant. */
class EnteteOnglets : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit EnteteOnglets (bool fenetreDeDroite) : aDroite (fenetreDeDroite) { setRepaintsOnMouseActivity (true); }

    /** Les pages, dans l'ordre, et une aide d'une ligne pour chacune. */
    void setPages (const juce::StringArray& lesNoms, const juce::StringArray& lesAides = {})
    {
        noms = lesNoms;
        aides = lesAides;
        repaint();
    }

    /** La page montree ici, celle que montre l'autre fenetre (marquee d'un point), et si cette fenetre est repliee. */
    void setEtat (int pageIci, int pageAutre, bool estReplie)
    {
        page = pageIci;
        autre = pageAutre;
        replie = estReplie;
        repaint();
    }

    /** Hauteur de l'en-tete (fenetre du bas, ou haut de la fenetre de droite). */
    static constexpr int hauteur = 24;
    /** Largeur de la bande quand la fenetre de droite est repliee. */
    static constexpr int largeurRepliee = 28;

    std::function<void (int)> onChoix;   // une page a ete choisie ici
    std::function<void (bool)> onReplie; // replier (true) ou deplier (false)

    /** Facultatif (24/12, Zomban : « comme les tiroirs de Biocycles ») : un petit dessin, anime ou non, devant le nom
        de chaque page. t = secondes ; le plugin avance `temps` depuis sa minuterie et appelle repaint(). */
    std::function<void (juce::Graphics&, juce::Rectangle<float> zone, int page, juce::Colour encre, double t)> dessinerIcone;
    double temps = 0.0;

    void paint (juce::Graphics& g) override
    {
        const auto souris = getMouseXYRelative();
        const bool survol = isMouseOver();
        const auto rr = boutonReplier();
        // le bouton qui replie : un chevron qui montre ou part la fenetre
        g.setColour (survol && rr.contains (souris) ? colours::text : colours::dim);
        dessinerChevron (g, rr.toFloat().withSizeKeepingCentre (10.0f, 10.0f));

        if (aDroite && replie)
        {
            // bande verticale : le nom de la page, tourne
            if (page >= 0 && page < noms.size())
            {
                g.saveState();
                const auto c = getLocalBounds().toFloat().getCentre();
                g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, c.x, c.y));
                g.setFont (caps (11.0f));
                g.setColour (colours::dim);
                const int L = getHeight();
                g.drawText (upper (noms[page]), juce::Rectangle<float> (c.x - L * 0.5f + 20.0f, c.y - 10.0f, (float) L - 40.0f, 20.0f).toNearestInt(),
                            juce::Justification::centredRight);
                g.restoreState();
            }
            return;
        }

        g.setFont (caps (11.0f));
        if (enMenu())
        {
            const auto r = zoneMenu();
            const bool sur = survol && r.contains (souris);
            g.setColour (colours::accent);
            g.fillRoundedRectangle (r.toFloat(), metrics::corner);
            g.setColour (juce::Colour (0xff111111));
            const auto nom = page >= 0 && page < noms.size() ? upper (noms[page]) : juce::String();
            auto zt = r.reduced (8, 0).withTrimmedRight (14);
            if (dessinerIcone && page >= 0)
            {
                dessinerIcone (g, zt.removeFromLeft (18).toFloat().withSizeKeepingCentre (16.0f, 14.0f), page, juce::Colour (0xff111111), temps);
                zt.removeFromLeft (4);
            }
            g.setColour (juce::Colour (0xff111111));
            g.drawText (nom, zt, juce::Justification::centredLeft);
            juce::Path t;
            const float x = (float) r.getRight() - 14.0f, y = (float) r.getCentreY();
            t.addTriangle (x - 4.0f, y - 2.0f, x + 4.0f, y - 2.0f, x, y + 3.0f);
            g.fillPath (t);
            if (sur)
            {
                g.setColour (colours::text.withAlpha (0.6f));
                g.drawRoundedRectangle (r.toFloat().reduced (0.5f), metrics::corner, 1.0f);
            }
            return;
        }
        for (int k = 0; k < noms.size(); ++k)
        {
            const auto r = zoneOnglet (k);
            const bool on = k == page, sur = survol && r.contains (souris);
            if (on)
            {
                g.setColour (colours::accent);
                g.fillRoundedRectangle (r.toFloat(), metrics::corner);
            }
            else
            {
                g.setColour (sur ? colours::dim : colours::line);
                g.drawRoundedRectangle (r.toFloat().reduced (0.5f), metrics::corner, 1.0f);
            }
            const auto encre = on ? juce::Colour (0xff111111) : (sur ? colours::text : colours::dim);
            auto zt = r.reduced (4, 0);
            if (dessinerIcone)
            {
                // le dessin et le nom, centres ensemble
                g.setFont (caps (11.0f));
                const int lt = juce::jmin (zt.getWidth() - 22, juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), upper (noms[k])));
                const int x0 = zt.getCentreX() - (lt + 22) / 2;
                // anime seulement sur la page montree ou au survol : le reste reste calme
                dessinerIcone (g, juce::Rectangle<float> ((float) x0, (float) zt.getY(), 16.0f, (float) zt.getHeight()).withSizeKeepingCentre (16.0f, 12.0f), k,
                               on ? encre : (sur ? colours::accent : encre), on || sur ? temps : 0.0);
                zt = { x0 + 22, zt.getY(), lt + 2, zt.getHeight() };
            }
            g.setColour (encre);
            g.drawFittedText (upper (noms[k]), zt, juce::Justification::centred, 1);
            if (k == autre && ! on)
            {
                // cette page est dans l'autre fenetre : un petit point
                g.setColour (colours::dim);
                g.fillEllipse ((float) r.getRight() - 7.0f, (float) r.getY() + 3.0f, 4.0f, 4.0f);
            }
        }
    }

    void mouseMove (const juce::MouseEvent&) override { repaint(); } // le survol suit la souris d'un onglet a l'autre

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! e.mouseWasClicked())
            return;
        const auto p = e.getPosition();
        if (boutonReplier().contains (p) || (aDroite && replie))
        {
            if (onReplie)
                onReplie (! replie);
            return;
        }
        if (enMenu())
        {
            if (! zoneMenu().contains (p))
                return;
            juce::PopupMenu m;
            for (int k = 0; k < noms.size(); ++k)
                m.addItem (k + 1, noms[k] + (k == autre ? juce::String::fromUTF8 ("  (l'autre fenêtre)") : juce::String()), true, k == page);
            juce::Component::SafePointer<EnteteOnglets> moi (this);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (zoneMenu())),
                             [moi] (int r) {
                                 if (moi != nullptr && r > 0 && moi->onChoix)
                                     moi->onChoix (r - 1);
                             });
            return;
        }
        for (int k = 0; k < noms.size(); ++k)
            if (zoneOnglet (k).contains (p))
            {
                if (onChoix)
                    onChoix (k);
                return;
            }
    }

    juce::String getTooltip() override
    {
        const auto p = getMouseXYRelative();
        if (boutonReplier().contains (p) || (aDroite && replie))
            return replie ? juce::String::fromUTF8 ("Déplier cette fenêtre.") : juce::String::fromUTF8 ("Replier cette fenêtre (la grille prend la place).");
        if (enMenu())
            return juce::String::fromUTF8 ("Choisir ce que montre cette fenêtre.");
        for (int k = 0; k < noms.size(); ++k)
            if (zoneOnglet (k).contains (p))
                return k < aides.size() ? aides[k] : noms[k];
        return {};
    }

    /** Pour les tests : la zone cliquable de l'onglet k (vide en mode menu). */
    juce::Rectangle<int> zoneOnglet (int k) const
    {
        if (enMenu() || k < 0 || k >= noms.size())
            return {};
        const auto zone = getLocalBounds().withTrimmedRight (largeurBouton + 4);
        const int w = juce::jmin (dessinerIcone ? largeurOngletMax + 24 : largeurOngletMax, (zone.getWidth() - (noms.size() - 1) * 4) / juce::jmax (1, noms.size()));
        const int x0 = zone.getRight() - noms.size() * w - (noms.size() - 1) * 4; // onglets cales a droite, pres du chevron
        return { x0 + k * (w + 4), 0, w, juce::jmin (getHeight(), hauteur) };
    }

    juce::Rectangle<int> boutonReplier() const
    {
        if (aDroite && replie)
            return { 0, 0, getWidth(), hauteur };
        return { getWidth() - largeurBouton, 0, largeurBouton, juce::jmin (getHeight(), hauteur) };
    }

    /** Vrai quand les onglets ne tiennent pas cote a cote : un menu les remplace. */
    bool enMenu() const
    {
        const int place = getWidth() - largeurBouton - 4;
        return noms.size() > 0 && place < noms.size() * largeurOngletMin + (noms.size() - 1) * 4;
    }

private:
    static constexpr int largeurBouton = 24, largeurOngletMin = 76, largeurOngletMax = 112;
    bool aDroite;
    juce::StringArray noms, aides;
    int page = 0, autre = -1;
    bool replie = false;

    juce::Rectangle<int> zoneMenu() const { return getLocalBounds().withTrimmedRight (largeurBouton + 4).withHeight (juce::jmin (getHeight(), hauteur)); }

    void dessinerChevron (juce::Graphics& g, juce::Rectangle<float> r) const
    {
        // bas : replier = vers le bas, deplier = vers le haut ; droite : replier = vers la droite, deplier = vers la gauche
        juce::Path p;
        const auto c = r.getCentre();
        const float d = r.getWidth() * 0.35f;
        if (aDroite)
        {
            const float s = replie ? -1.0f : 1.0f;
            p.startNewSubPath (c.x - d * s, c.y - d * 1.4f);
            p.lineTo (c.x + d * s, c.y);
            p.lineTo (c.x - d * s, c.y + d * 1.4f);
        }
        else
        {
            const float s = replie ? -1.0f : 1.0f;
            p.startNewSubPath (c.x - d * 1.4f, c.y - d * s);
            p.lineTo (c.x, c.y + d * s);
            p.lineTo (c.x + d * 1.4f, c.y - d * s);
        }
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};
} // namespace droz::ui
