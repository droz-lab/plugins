#include "VuePool.h"

#include "../moteur/KitUsine.h"

namespace pf::ui
{
namespace c = pf::look::colours;

namespace
{
/** Forme d'onde d'une region : min / max par colonne de pixels (melange des canaux). */
void calculerMinMax (const juce::AudioBuffer<float>& a, int debut, int fin, int n, std::vector<float>& mi, std::vector<float>& ma)
{
    mi.assign (static_cast<size_t> (std::max (1, n)), 0.0f);
    ma.assign (mi.size(), 0.0f);
    fin = std::min (fin, a.getNumSamples());
    if (fin <= debut || n <= 0)
        return;
    float crete = 1.0e-6f;
    for (int x = 0; x < n; ++x)
    {
        const int d = debut + static_cast<int> (static_cast<juce::int64> (fin - debut) * x / n);
        const int f = std::max (d + 1, debut + static_cast<int> (static_cast<juce::int64> (fin - debut) * (x + 1) / n));
        float lo = 0.0f, hi = 0.0f;
        for (int i = d; i < std::min (f, fin); ++i)
        {
            float v = 0.0f;
            for (int ch = 0; ch < a.getNumChannels(); ++ch)
                v += a.getSample (ch, i);
            v /= static_cast<float> (std::max (1, a.getNumChannels()));
            lo = std::min (lo, v);
            hi = std::max (hi, v);
        }
        mi[static_cast<size_t> (x)] = lo;
        ma[static_cast<size_t> (x)] = hi;
        crete = std::max ({ crete, -lo, hi });
    }
    for (size_t x = 0; x < mi.size(); ++x)
    {
        mi[x] /= crete;
        ma[x] /= crete;
    }
}

/** Poids d'un son : barre horizontale a tirer (0 % = jamais tire). */
class BarrePoids final : public juce::Component, public juce::SettableTooltipClient
{
public:
    BarrePoids()
    {
        setTooltip (u8 ("Poids : probabilité d'être tiré à la génération. Glisser de gauche à droite (0 % = jamais). Double-clic : 100 %."));
        setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    }
    float valeur = 1.0f;
    juce::Colour teinte { c::accent };
    std::function<void (float)> change;

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f, 3.0f);
        g.setColour (c::line.withAlpha (0.6f));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (teinte.withAlpha (0.75f));
        g.fillRoundedRectangle (r.withWidth (std::max (2.0f, r.getWidth() * valeur)), 3.0f);
        g.setColour (c::text);
        g.setFont (pf::look::caps (8.0f));
        g.drawText ("POIDS " + juce::String (juce::roundToInt (valeur * 100.0f)) + " %", r.reduced (5.0f, 0.0f), juce::Justification::centredLeft);
    }
    void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        valeur = juce::jlimit (0.0f, 1.0f, e.position.x / static_cast<float> (std::max (1, getWidth())));
        valeur = std::round (valeur * 20.0f) / 20.0f;
        if (change)
            change (valeur);
        repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        valeur = 0.5f;
        if (change)
            change (valeur);
        repaint();
    }
};
} // namespace

//==============================================================================
/** Une carte du pool : nom, tag, forme d'onde (clic = ecoute), type, poids, exclusion, coupes, retrait. */
class CarteSon final : public juce::Component, public juce::SettableTooltipClient
{
public:
    const int index;

    CarteSon (PluginProcessor& p, Selection& s, VuePool& v, int i) : index (i), proc (p), selection (s), vue (v)
    {
        for (auto t : types)
            tag.addItem (u8 (nomTag (t)), static_cast<int> (t) + 1);
        tag.setTooltip (u8 ("Tag du son : son rôle dans le fill (détecté à l'import, modifiable)."));
        tag.onChange = [this] {
            const int t = tag.getSelectedId() - 1;
            if (t >= 0)
                proc.modifierSon (index, [t] (Son& x) { x.tag = static_cast<Tag> (t); }, false);
        };
        genre.addItem ("One-shot", 1);
        genre.addItem ("Boucle", 2);
        genre.addItem ("Tranche", 3);
        genre.setItemEnabled (3, false);
        genre.setTooltip (u8 ("One-shot ou boucle (détecté à l'import). Une boucle est découpée en tranches sur ses attaques."));
        genre.onChange = [this] {
            const int g = genre.getSelectedId();
            if (g == 1 || g == 2)
                proc.changerGenre (index, g == 2 ? Genre::boucle : Genre::oneShot);
        };
        exclu.setTooltip (u8 ("Exclu : le son reste dans le pool mais n'est jamais tiré."));
        exclu.onClick = [this] {
            const bool e = exclu.getToggleState();
            proc.modifierSon (index, [e] (Son& x) { x.exclu = e; }, false);
        };
        poids.change = [this] (float nv) { proc.modifierSon (index, [nv] (Son& x) { x.poids = nv; }, false); };
        {
            // Icone ciseaux : deux anneaux et deux lames croisees.
            juce::Path icone;
            icone.addEllipse (0.0f, 10.0f, 5.0f, 5.0f);
            icone.addEllipse (9.0f, 10.0f, 5.0f, 5.0f);
            icone.startNewSubPath (4.0f, 10.5f);
            icone.lineTo (11.0f, 0.0f);
            icone.startNewSubPath (10.0f, 10.5f);
            icone.lineTo (3.0f, 0.0f);
            ciseaux.setShape (icone, false, true, false);
            ciseaux.setOutline (c::dim, 1.2f);
        }
        ciseaux.setTooltip (u8 ("Ouvrir la boucle pour régler ses coupes (chaque tranche devient un son)."));
        ciseaux.onClick = [this] { vue.ouvrirOnde (index); };
        suppr.setTooltip (u8 ("Retirer ce son du pool (une boucle part avec ses tranches)."));
        suppr.onClick = [this] {
            proc.supprimerSon (index);
            selection.son = -1;
            selection.prevenir();
        };
        for (auto* comp : std::initializer_list<juce::Component*> { &tag, &genre, &exclu, &poids, &ciseaux, &suppr })
            addAndMakeVisible (comp);
        setTooltip (u8 ("Clic sur la forme d'onde : écouter le son. La glisser : le son en WAV, à déposer dans l'arrangement.\n"
                        "Glisser un bord de l'onde : raccourcir le son (one-shot). Les petites poignées en haut : fondus d'entrée et de sortie.\n"
                        "Double-clic sur un bord ou une poignée : remise à zéro."));
        mettreAJour();
    }

    void mettreAJour()
    {
        const auto& s = proc.pool().son (index);
        nom = s.nom;
        genreSon = static_cast<int> (s.genre);
        tagSon = s.tag;
        tag.setSelectedId (static_cast<int> (s.tag) + 1, juce::dontSendNotification);
        genre.setSelectedId (static_cast<int> (s.genre) + 1, juce::dontSendNotification);
        genre.setEnabled (s.genre != Genre::tranche);
        exclu.setToggleState (s.exclu, juce::dontSendNotification);
        ciseaux.setVisible (s.genre == Genre::boucle);
        poids.valeur = s.poids;
        poids.teinte = couleurTag (s.tag);
        poids.repaint();
        exclus = s.exclu;
        debut = s.debut;
        fin = s.fin;
        fonduE = s.fonduDebut;
        fonduS = s.fonduFin;
        calculer();
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const bool choisi = selection.son == index;
        const auto teinte = couleurTag (tagSon);
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (c::panel);
        g.fillRoundedRectangle (r, pf::look::metrics::corner);
        g.setColour (choisi ? c::accent : teinte.withAlpha (0.35f));
        g.drawRoundedRectangle (r, pf::look::metrics::corner, choisi ? 1.6f : 1.0f);

        // En-tete : triangle d'ecoute, nom, pastille "dans le fill".
        auto jeu = juce::Rectangle<float> (10.0f, 9.0f, 8.0f, 10.0f);
        juce::Path tri;
        tri.addTriangle (jeu.getX(), jeu.getY(), jeu.getX(), jeu.getBottom(), jeu.getRight(), jeu.getCentreY());
        g.setColour (teinte);
        g.fillPath (tri);
        g.setColour (exclus ? c::dim : c::text);
        g.setFont (pf::look::body (13.0f));
        const juce::String prefixe = genreSon == static_cast<int> (Genre::tranche) ? u8 ("· ") : juce::String();
        g.drawText (prefixe + nom, juce::Rectangle<int> (24, 4, tag.getX() - 42, 20), juce::Justification::centredLeft, true);
        if (dansFill)
        {
            g.setColour (c::jeu);
            g.fillEllipse (static_cast<float> (tag.getX()) - 13.0f, 11.0f, 7.0f, 7.0f);
        }

        // Forme d'onde : min / max, dans la couleur du tag.
        const auto zo = zoneOnde().toFloat();
        g.setColour (c::background.withAlpha (0.55f));
        g.fillRoundedRectangle (zo, 4.0f);
        const float milieu = zo.getCentreY(), demi = zo.getHeight() * 0.46f;
        juce::Path forme;
        const auto n = mi.size();
        for (size_t x = 0; x < n; ++x)
            forme.addRectangle (zo.getX() + static_cast<float> (x), milieu - ma[x] * demi, 1.0f, std::max (1.0f, (ma[x] - mi[x]) * demi));
        g.setColour (teinte.withAlpha (exclus ? 0.3f : 0.9f));
        g.fillPath (forme);
        // Coupes d'une boucle.
        g.setColour (c::text.withAlpha (0.55f));
        for (float x : coupesX)
            g.fillRect (zo.getX() + x, zo.getY() + 2.0f, 1.0f, zo.getHeight() - 4.0f);
        // Region jouee (one-shot : le reste du fichier est voile), bords et fondus.
        const float xd = xDe (debut), xf = xDe (fin);
        g.setColour (c::panel.withAlpha (0.75f));
        g.fillRect (juce::Rectangle<float> (zo.getX(), zo.getY(), xd - zo.getX(), zo.getHeight()));
        g.fillRect (juce::Rectangle<float> (xf, zo.getY(), zo.getRight() - xf, zo.getHeight()));
        if (rogner())
        {
            for (int k = 0; k < 2; ++k)
            {
                g.setColour (geste == k + 1 ? c::text : teinte.withAlpha (0.8f));
                g.fillRect ((k == 0 ? xd : xf) - 1.0f, zo.getY(), 2.0f, zo.getHeight());
            }
        }
        if (genreSon != static_cast<int> (Genre::boucle))
        {
            const float xfe = xDe (debut + echDe (fonduE)), xfs = xDe (fin - echDe (fonduS));
            juce::Path p;
            p.startNewSubPath (xd, zo.getBottom() - 2.0f);
            p.lineTo (xfe, zo.getY() + 4.0f);
            p.lineTo (xfs, zo.getY() + 4.0f);
            p.lineTo (xf, zo.getBottom() - 2.0f);
            g.setColour (c::text.withAlpha (0.55f));
            g.strokePath (p, juce::PathStrokeType (1.0f));
            for (int k = 0; k < 2; ++k)
            {
                const auto pg = poignee (k);
                g.setColour (geste == 3 + k ? c::text : c::background);
                g.fillRect (pg);
                g.setColour (c::text);
                g.drawRect (pg, 1.0f);
            }
        }
        g.setColour (c::dim);
        g.setFont (pf::look::body (9.5f));
        g.drawText (juce::String (duree, 2).replace (".", ",") + " s", zo.reduced (4.0f, 2.0f), juce::Justification::bottomRight);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (6, 4);
        auto haut = r.removeFromTop (20);
        suppr.setBounds (haut.removeFromRight (20));
        haut.removeFromRight (18);
        tag.setBounds (haut.removeFromRight (84).withSizeKeepingCentre (84, 20));
        auto bas = r.removeFromBottom (20);
        genre.setBounds (bas.removeFromLeft (92));
        bas.removeFromLeft (6);
        exclu.setBounds (bas.removeFromRight (60));
        bas.removeFromRight (6);
        poids.setBounds (bas);
        ciseaux.setBounds (zoneOnde().removeFromTop (20).removeFromRight (22).reduced (3));
        calculer();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        selection.choisirSon (index);
        exporte = false;
        geste = gesteSous (e.position);
        repaint();
        if (geste == 0 && (zoneOnde().contains (e.getPosition()) || e.y < 24))
            proc.ecouterSon (index);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (geste == 0)
        {
            // Glisser la forme d'onde (hors poignees) : le son en WAV, a deposer dans l'arrangement.
            if (! exporte && zoneOnde().contains (e.getMouseDownPosition()) && e.getDistanceFromDragStart() >= 6)
            {
                exporte = true;
                const auto fichier = proc.exporterSon (index);
                if (fichier.existsAsFile())
                    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ fichier.getFullPathName() }, false, this);
            }
            return;
        }
        const int ech = echDeX (e.position.x);
        const int mini = std::max (1, static_cast<int> (0.005 * sr)); // 5 ms au moins
        if (geste == 1)
            debut = juce::jlimit (0, fin - mini, ech);
        else if (geste == 2)
            fin = juce::jlimit (debut + mini, longueurSource, ech);
        else
        {
            const double ms = 1000.0 * std::max (0, geste == 3 ? ech - debut : fin - ech) / sr;
            const float borne = static_cast<float> (500.0 * (fin - debut) / sr); // la moitie de la region
            (geste == 3 ? fonduE : fonduS) = juce::jlimit (0.0f, borne, static_cast<float> (ms));
        }
        calculer();
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (geste != 0)
            appliquerRegion();
        geste = 0;
        repaint();
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const int g = gesteSous (e.position);
        setMouseCursor (g == 1 || g == 2 ? juce::MouseCursor::LeftRightResizeCursor
                                         : (g >= 3 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor));
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int g = gesteSous (e.position);
        if (g != 0)
        {
            if (g == 1)
                debut = 0;
            else if (g == 2)
                fin = longueurSource;
            else
                (g == 3 ? fonduE : fonduS) = 0.0f;
            appliquerRegion();
            return;
        }
        if (zoneOnde().contains (e.getPosition()) && genreSon == static_cast<int> (Genre::boucle))
            vue.ouvrirOnde (index);
    }

    void marquer (bool f)
    {
        if (f != dansFill)
        {
            dansFill = f;
            repaint();
        }
    }

private:
    juce::Rectangle<int> zoneOnde() const { return getLocalBounds().reduced (6, 0).withTrimmedTop (28).withTrimmedBottom (30); }

    // Un one-shot montre tout son fichier (pour pouvoir rallonger) ; une boucle ou une tranche, sa region.
    bool rogner() const { return genreSon == static_cast<int> (Genre::oneShot) && longueurSource > 0; }
    int vueDebut() const { return rogner() ? 0 : debut; }
    int vueFin() const { return rogner() ? longueurSource : fin; }
    float xDe (int ech) const
    {
        const auto zo = zoneOnde().toFloat();
        return zo.getX() + zo.getWidth() * static_cast<float> (ech - vueDebut()) / static_cast<float> (std::max (1, vueFin() - vueDebut()));
    }
    int echDeX (float x) const
    {
        const auto zo = zoneOnde().toFloat();
        return vueDebut() + juce::roundToInt ((x - zo.getX()) / std::max (1.0f, zo.getWidth()) * static_cast<float> (vueFin() - vueDebut()));
    }
    int echDe (float ms) const { return std::min ((fin - debut) / 2, static_cast<int> (ms * 0.001 * sr)); }
    juce::Rectangle<float> poignee (int k) const
    {
        const auto zo = zoneOnde().toFloat();
        const float x = k == 0 ? xDe (debut + echDe (fonduE)) : xDe (fin - echDe (fonduS));
        return { x - 4.0f, zo.getY() + 1.0f, 8.0f, 7.0f };
    }
    /** 1 : bord gauche, 2 : bord droit, 3 : fondu d'entree, 4 : fondu de sortie, 0 : rien. */
    int gesteSous (juce::Point<float> p) const
    {
        if (! zoneOnde().toFloat().expanded (3.0f, 2.0f).contains (p) || longueurSource <= 0)
            return 0;
        if (genreSon != static_cast<int> (Genre::boucle))
            for (int k = 0; k < 2; ++k)
                if (poignee (k).expanded (3.0f).contains (p))
                    return 3 + k;
        if (rogner())
        {
            if (std::abs (p.x - xDe (debut)) < 5.0f)
                return 1;
            if (std::abs (p.x - xDe (fin)) < 5.0f)
                return 2;
        }
        return 0;
    }
    void appliquerRegion()
    {
        const int d = debut, f = fin;
        const float fe = fonduE, fs = fonduS;
        const bool r = rogner();
        proc.modifierSon (index, [d, f, fe, fs, r] (Son& x) {
            if (r)
            {
                x.debut = d;
                x.fin = f;
            }
            x.fonduDebut = fe;
            x.fonduFin = fs;
        }, false);
    }

    void calculer()
    {
        const auto& s = proc.pool().son (index);
        const auto* src = proc.pool().source (s.source);
        const int n = std::max (1, zoneOnde().getWidth());
        coupesX.clear();
        duree = 0.0;
        if (src == nullptr || src->audio == nullptr)
        {
            longueurSource = 0;
            mi.assign (static_cast<size_t> (n), 0.0f);
            ma = mi;
            return;
        }
        longueurSource = src->audio->getNumSamples();
        sr = std::max (1.0, src->sr);
        calculerMinMax (*src->audio, vueDebut(), vueFin(), n, mi, ma);
        duree = static_cast<double> (fin - debut) / sr;
        if (s.genre == Genre::boucle && s.fin > s.debut)
            for (int cp : s.coupes)
                coupesX.push_back (static_cast<float> (static_cast<double> (cp) / (s.fin - s.debut) * n));
    }

    PluginProcessor& proc;
    Selection& selection;
    VuePool& vue;
    juce::String nom;
    int genreSon = 0;
    Tag tagSon = Tag::perc;
    bool exclus = false, dansFill = false;
    double duree = 0.0, sr = 48000.0;
    int debut = 0, fin = 0, longueurSource = 0, geste = 0;
    float fonduE = 0.0f, fonduS = 0.0f;
    std::vector<float> mi, ma, coupesX;
    bool exporte = false;
    juce::ComboBox tag, genre;
    juce::ToggleButton exclu { "Exclu" };
    BarrePoids poids;
    juce::TextButton suppr { "X" };
    juce::ShapeButton ciseaux { "coupes", c::dim, c::accent, c::text };
};

//==============================================================================
VueOnde::VueOnde (PluginProcessor& p, Selection& s) : proc (p), selection (s)
{
    sensibilite.setRange (0.0, 100.0, 1.0);
    sensibilite.setValue (50.0, juce::dontSendNotification);
    sensibilite.setDoubleClickReturnValue (true, 50.0);
    sensibilite.setTooltip (u8 ("Sensibilité de la découpe : à droite, le moindre coup devient une tranche. Les coupes suivent en direct ; au lâcher, la boucle est redécoupée. Double-clic : 50 %."));
    redecouper.setTooltip (u8 ("Redécoupe la boucle sur ses transitoires avec cette sensibilité (remplace les coupes à la main)."));
    redecouper.onClick = [this] {
        if (index >= 0)
            proc.redecouper (index, static_cast<float> (sensibilite.getValue() * 0.01));
    };
    // En direct : glisser la sensibilite montre les coupes qu'elle donnerait ; au lacher, la boucle est redecoupee.
    sensibilite.onValueChange = [this] {
        if (index < 0 || genre != static_cast<int> (Genre::boucle))
            return;
        coupes = proc.coupesPour (index, static_cast<float> (sensibilite.getValue() * 0.01));
        apercu = true;
        repaint();
    };
    sensibilite.onDragEnd = [this] {
        if (index >= 0 && apercu)
            proc.redecouper (index, static_cast<float> (sensibilite.getValue() * 0.01));
        apercu = false;
    };
    addAndMakeVisible (sensibilite);
    addAndMakeVisible (redecouper);
    setTooltip (u8 ("Boucle : glisser une coupe pour la déplacer, double-clic pour en ajouter une, clic droit pour la supprimer."));
    fermer.setTooltip (u8 ("Revenir au tableau des sons."));
    addAndMakeVisible (fermer);
}

juce::Rectangle<int> VueOnde::zoneOnde() const
{
    auto r = getLocalBounds().reduced (pf::look::metrics::gap);
    r.removeFromTop (18);
    r.removeFromBottom (32);
    return r;
}

void VueOnde::calculerOnde()
{
    mini.clear();
    maxi.clear();
    if (index < 0 || index >= proc.pool().nb())
        return;
    const auto& s = proc.pool().son (index);
    const auto* src = proc.pool().source (s.source);
    if (src == nullptr || src->audio == nullptr)
        return;
    const int largeur = std::max (1, zoneOnde().getWidth());
    mini.assign (static_cast<size_t> (largeur), 0.0f);
    maxi.assign (static_cast<size_t> (largeur), 0.0f);
    const auto& a = *src->audio;
    for (int x = 0; x < largeur; ++x)
    {
        const int d = s.debut + static_cast<int> (static_cast<juce::int64> (longueur) * x / largeur);
        const int f = std::max (d + 1, s.debut + static_cast<int> (static_cast<juce::int64> (longueur) * (x + 1) / largeur));
        float lo = 0.0f, hi = 0.0f;
        for (int i = d; i < std::min (f, a.getNumSamples()); ++i)
            for (int ch = 0; ch < a.getNumChannels(); ++ch)
            {
                lo = std::min (lo, a.getSample (ch, i));
                hi = std::max (hi, a.getSample (ch, i));
            }
        mini[static_cast<size_t> (x)] = lo;
        maxi[static_cast<size_t> (x)] = hi;
    }
}

void VueOnde::rafraichir()
{
    index = selection.son;
    if (index >= proc.pool().nb())
        index = -1;
    if (index >= 0)
    {
        const auto& s = proc.pool().son (index);
        nom = s.nom;
        longueur = std::max (1, s.fin - s.debut);
        genre = static_cast<int> (s.genre);
        if (glisse < 0 && ! apercu)
            coupes = s.coupes;
        sensibilite.setValue (s.sensibilite * 100.0, juce::dontSendNotification);
    }
    const bool boucle = index >= 0 && genre == static_cast<int> (Genre::boucle);
    sensibilite.setVisible (boucle);
    redecouper.setVisible (boucle);
    calculerOnde();
    repaint();
}

float VueOnde::xDe (int echantillon) const
{
    const auto z = zoneOnde().toFloat();
    return z.getX() + z.getWidth() * static_cast<float> (echantillon) / static_cast<float> (std::max (1, longueur));
}

int VueOnde::echantillonDe (float x) const
{
    const auto z = zoneOnde().toFloat();
    return juce::jlimit (0, longueur, static_cast<int> ((x - z.getX()) / std::max (1.0f, z.getWidth()) * static_cast<float> (longueur)));
}

int VueOnde::coupeProche (float x) const
{
    for (size_t k = 1; k < coupes.size(); ++k) // la coupe 0 (debut) ne bouge pas
        if (std::abs (xDe (coupes[k]) - x) < 5.0f)
            return static_cast<int> (k);
    return -1;
}

void VueOnde::paint (juce::Graphics& g)
{
    // Fond opaque : le tableau est dessous.
    g.setColour (c::panelOpaque);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), pf::look::metrics::corner);
    auto inner = pf::look::drawPanel (g, getLocalBounds(), index >= 0 ? u8 ("Coupes de la boucle · ") + nom : u8 ("Coupes de la boucle"));
    juce::ignoreUnused (inner);
    const auto z = zoneOnde();
    if (index < 0 || mini.empty())
    {
        g.setColour (c::dim);
        g.setFont (pf::look::body (13.0f));
        g.drawText (u8 ("Choisis un son du pool pour voir sa forme d'onde."), z, juce::Justification::centred);
        return;
    }
    const float milieu = z.toFloat().getCentreY(), demi = z.toFloat().getHeight() * 0.48f;
    g.setColour (c::text.withAlpha (0.75f));
    for (size_t x = 0; x < mini.size(); ++x)
    {
        const float px = static_cast<float> (z.getX()) + static_cast<float> (x);
        g.drawVerticalLine (static_cast<int> (px), milieu - maxi[x] * demi, milieu - mini[x] * demi + 1.0f);
    }
    if (genre == static_cast<int> (Genre::boucle))
    {
        for (size_t k = 0; k < coupes.size(); ++k)
        {
            const float x = xDe (coupes[k]);
            g.setColour (static_cast<int> (k) == glisse ? c::accent : (apercu ? c::selection : c::dim));
            g.fillRect (juce::Rectangle<float> (x - 1.0f, static_cast<float> (z.getY()), 2.0f, static_cast<float> (z.getHeight())));
            g.setFont (pf::look::body (11.0f));
            g.drawText (juce::String (static_cast<int> (k) + 1), juce::Rectangle<float> (x + 3.0f, static_cast<float> (z.getY()), 24.0f, 12.0f),
                        juce::Justification::centredLeft);
        }
        g.setColour (c::dim);
        g.setFont (pf::look::body (11.0f));
        g.drawText (u8 ("Sensibilité"), getLocalBounds().reduced (pf::look::metrics::gap).removeFromBottom (24).removeFromLeft (70),
                    juce::Justification::centredLeft);
        g.drawText (juce::String (static_cast<int> (coupes.size())) + u8 (" coupes (les tranches identiques à plus de 95 % ne comptent qu'une fois)"),
                    zoneOnde().withHeight (14).translated (0, -16), juce::Justification::centredRight);
    }
    else
    {
        g.setColour (c::dim);
        g.setFont (pf::look::body (11.0f));
        const juce::String t = genre == static_cast<int> (Genre::tranche) ? u8 ("Tranche d'une boucle : ses coupes se règlent sur la boucle.")
                                                                          : u8 ("One-shot : joué en entier. Passe-le en boucle pour le découper.");
        g.drawText (t, getLocalBounds().reduced (pf::look::metrics::gap).removeFromBottom (24), juce::Justification::centredLeft);
    }
}

void VueOnde::resized()
{
    auto bas = getLocalBounds().reduced (pf::look::metrics::gap).removeFromBottom (24);
    bas.removeFromLeft (74);
    redecouper.setBounds (bas.removeFromRight (110));
    fermer.setBounds (getLocalBounds().reduced (pf::look::metrics::gap).removeFromTop (20).removeFromRight (80));
    bas.removeFromRight (10);
    sensibilite.setBounds (bas);
    calculerOnde();
}

void VueOnde::mouseDown (const juce::MouseEvent& e)
{
    if (genre != static_cast<int> (Genre::boucle) || index < 0 || ! zoneOnde().expanded (0, 4).contains (e.getPosition()))
        return;
    const int k = coupeProche (static_cast<float> (e.x));
    if (e.mods.isPopupMenu() || e.mods.isAltDown())
    {
        if (k > 0)
        {
            coupes.erase (coupes.begin() + k);
            proc.appliquerCoupes (index, coupes);
        }
        return;
    }
    glisse = k;
    modifie = false;
    repaint();
}

void VueOnde::mouseDrag (const juce::MouseEvent& e)
{
    if (glisse <= 0 || glisse >= static_cast<int> (coupes.size()))
        return;
    const int bas = coupes[static_cast<size_t> (glisse - 1)] + 64;
    const int haut = glisse + 1 < static_cast<int> (coupes.size()) ? coupes[static_cast<size_t> (glisse + 1)] - 64 : longueur - 64;
    coupes[static_cast<size_t> (glisse)] = juce::jlimit (bas, std::max (bas, haut), echantillonDe (static_cast<float> (e.x)));
    modifie = true;
    repaint();
}

void VueOnde::mouseUp (const juce::MouseEvent&)
{
    if (glisse > 0 && modifie)
        proc.appliquerCoupes (index, coupes);
    glisse = -1;
    repaint();
}

void VueOnde::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (genre != static_cast<int> (Genre::boucle) || index < 0 || ! zoneOnde().contains (e.getPosition()))
        return;
    if (coupeProche (static_cast<float> (e.x)) >= 0)
        return;
    coupes.push_back (echantillonDe (static_cast<float> (e.x)));
    proc.appliquerCoupes (index, coupes);
}

//==============================================================================
// Le kit d'usine n'a pas de son Misc : une colonne par type, sauf Misc (le dernier).
constexpr int colonnesUsine = nbTypes - 1;

//==============================================================================
ExplorateurUsine::ExplorateurUsine (PluginProcessor& p) : proc (p)
{
    int compte[colonnesUsine] {};
    for (int i = 0; i < nbSonsUsine; ++i)
    {
        int t = 0;
        while (t < colonnesUsine - 1 && types[t] != sansCymbale (sonUsine (i).tag))
            ++t;
        colonne.push_back (t);
        rang.push_back (compte[t]++);
    }
    fermer.setTooltip (u8 ("Fermer l'explorateur."));
    tout.setTooltip (u8 ("Remettre tout le kit d'usine dans le pool (dans la limite de 128 sons)."));
    tout.onClick = [this] {
        proc.ajouterKitUsine();
        repaint();
    };
    choisis.assign (static_cast<size_t> (nbSonsUsine), false);
    ajouterChoix.setTooltip (u8 ("Ajouter au pool tous les sons sélectionnés (clic sur un nom, Maj + clic : une plage, Ctrl + clic : un de plus)."));
    ajouterChoix.onClick = [this] {
        int n = 0;
        bool plein = false;
        for (int i = 0; i < nbSonsUsine; ++i)
            if (choisis[static_cast<size_t> (i)] && ! proc.aSonUsine (i))
            {
                if (proc.ajouterSonUsine (i))
                    ++n;
                else
                    plein = true;
            }
        std::fill (choisis.begin(), choisis.end(), false);
        majBouton();
        if (message)
            message (plein ? u8 ("Pool plein (128 sons au plus) : ") + juce::String (n) + u8 (" son(s) ajouté(s).")
                           : juce::String (n) + u8 (" son(s) ajouté(s) au pool."));
        repaint();
    };
    addAndMakeVisible (fermer);
    addAndMakeVisible (tout);
    addChildComponent (ajouterChoix);
}

void ExplorateurUsine::majBouton()
{
    const int n = static_cast<int> (std::count (choisis.begin(), choisis.end(), true));
    ajouterChoix.setButtonText (n > 0 ? u8 ("Ajouter la sélection (") + juce::String (n) + ")" : u8 ("Ajouter la sélection"));
    ajouterChoix.setVisible (n > 0);
}

juce::Rectangle<int> ExplorateurUsine::ligne (int i) const
{
    const auto z = getLocalBounds().reduced (12).withTrimmedTop (56);
    const int lc = z.getWidth() / colonnesUsine;
    return { z.getX() + colonne[static_cast<size_t> (i)] * lc + 2, z.getY() + rang[static_cast<size_t> (i)] * 24, lc - 8, 22 };
}

int ExplorateurUsine::sous (juce::Point<int> p) const
{
    for (int i = 0; i < nbSonsUsine; ++i)
        if (ligne (i).contains (p))
            return i;
    return -1;
}

void ExplorateurUsine::resized()
{
    auto h = getLocalBounds().reduced (12).removeFromTop (22);
    fermer.setBounds (h.removeFromRight (80));
    h.removeFromRight (8);
    tout.setBounds (h.removeFromRight (110));
    h.removeFromRight (8);
    ajouterChoix.setBounds (h.removeFromRight (190));
}

void ExplorateurUsine::paint (juce::Graphics& g)
{
    g.setColour (c::background);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), pf::look::metrics::corner);
    g.setColour (c::accent.withAlpha (0.6f));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), pf::look::metrics::corner, 1.2f);
    const auto z = getLocalBounds().reduced (12);
    g.setColour (c::accent);
    g.setFont (pf::look::grand (12.0f));
    g.drawText (u8 ("KIT D'USINE"), z.withHeight (22), juce::Justification::centredLeft);
    g.setColour (c::dim);
    g.setFont (pf::look::body (11.0f));
    g.drawText (u8 ("clic : écouter et choisir  ·  Maj + clic : une plage  ·  Ctrl + clic : un de plus  ·  + : ajouter  ·  coché : déjà dans le pool"), z.withHeight (22).withTrimmedLeft (110),
                juce::Justification::centredLeft);
    const int lc = z.getWidth() / colonnesUsine;
    for (int t = 0; t < colonnesUsine; ++t)
    {
        g.setColour (couleurTag (types[t]));
        g.setFont (pf::look::caps (9.5f));
        g.drawText (pf::look::upper (u8 (nomTag (types[t]))), z.getX() + t * lc + 2, z.getY() + 32, lc - 8, 16, juce::Justification::centredLeft);
    }
    for (int i = 0; i < nbSonsUsine; ++i)
    {
        const auto r = ligne (i);
        const bool la = proc.aSonUsine (i);
        const auto teinte = couleurTag (sonUsine (i).tag);
        g.setColour (choisis[static_cast<size_t> (i)] ? c::selection.withAlpha (0.28f) : (i == survol ? teinte.withAlpha (0.18f) : c::panel));
        g.fillRoundedRectangle (r.toFloat(), 3.0f);
        if (choisis[static_cast<size_t> (i)])
        {
            g.setColour (c::selection);
            g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 3.0f, 1.0f);
        }
        auto jeu = r.toFloat().removeFromLeft (20.0f).withSizeKeepingCentre (7.0f, 9.0f);
        juce::Path tri;
        tri.addTriangle (jeu.getX(), jeu.getY(), jeu.getX(), jeu.getBottom(), jeu.getRight(), jeu.getCentreY());
        g.setColour (teinte);
        g.fillPath (tri);
        g.setColour (la ? c::dim : c::text);
        g.setFont (pf::look::body (11.5f));
        g.drawText (u8 (sonUsine (i).nom), r.withTrimmedLeft (22).withTrimmedRight (22), juce::Justification::centredLeft, true);
        const auto bp = r.toFloat().removeFromRight (20.0f).reduced (3.0f);
        g.setColour (la ? c::dim : teinte);
        if (la)
        {
            juce::Path coche;
            coche.startNewSubPath (bp.getX() + 1.0f, bp.getCentreY());
            coche.lineTo (bp.getCentreX() - 1.0f, bp.getBottom() - 2.0f);
            coche.lineTo (bp.getRight(), bp.getY() + 1.0f);
            g.strokePath (coche, juce::PathStrokeType (1.5f));
        }
        else
        {
            g.fillRect (bp.withSizeKeepingCentre (bp.getWidth(), 1.6f));
            g.fillRect (bp.withSizeKeepingCentre (1.6f, bp.getHeight()));
        }
    }
}

void ExplorateurUsine::mouseMove (const juce::MouseEvent& e)
{
    const int s = sous (e.getPosition());
    if (s != survol)
    {
        survol = s;
        repaint();
    }
}

void ExplorateurUsine::mouseDown (const juce::MouseEvent& e)
{
    const int i = sous (e.getPosition());
    if (i < 0)
        return;
    const auto r = ligne (i);
    if (e.x >= r.getRight() - 22)
    {
        if (proc.aSonUsine (i))
            return;
        if (! proc.ajouterSonUsine (i) && message)
            message (u8 ("Pool plein (128 sons au plus)."));
        else if (message)
            message (u8 (sonUsine (i).nom) + u8 (" ajouté au pool."));
        repaint();
        return;
    }
    proc.ecouterUsine (i);
    // Selection, comme dans un explorateur de fichiers.
    if (e.mods.isShiftDown() && ancre >= 0)
    {
        // Plage dans la colonne (comme on la voit) ; d'une colonne a l'autre, dans l'ordre du kit.
        const auto ci = static_cast<size_t> (i), ca = static_cast<size_t> (ancre);
        for (int k = 0; k < nbSonsUsine; ++k)
        {
            const auto ck = static_cast<size_t> (k);
            const bool dedans = colonne[ca] == colonne[ci]
                                    ? colonne[ck] == colonne[ci] && rang[ck] >= std::min (rang[ca], rang[ci]) && rang[ck] <= std::max (rang[ca], rang[ci])
                                    : k >= std::min (ancre, i) && k <= std::max (ancre, i);
            if (dedans)
                choisis[ck] = true;
        }
    }
    else if (e.mods.isCommandDown() || e.mods.isCtrlDown())
    {
        choisis[static_cast<size_t> (i)] = ! choisis[static_cast<size_t> (i)];
        ancre = i;
    }
    else
    {
        const bool seul = choisis[static_cast<size_t> (i)] && std::count (choisis.begin(), choisis.end(), true) == 1;
        std::fill (choisis.begin(), choisis.end(), false);
        choisis[static_cast<size_t> (i)] = ! seul;
        ancre = i;
    }
    majBouton();
    repaint();
}

//==============================================================================
VuePool::VuePool (PluginProcessor& p, Selection& s) : proc (p), selection (s), onde (p, s), explorateur (p)
{
    defilement.setViewedComponent (&liste, false);
    defilement.setScrollBarsShown (true, false);
    defilement.setScrollBarThickness (6);
    addAndMakeVisible (defilement);
    addChildComponent (onde);
    onde.fermer.onClick = [this] { onde.setVisible (false); };
    ajouter.setTooltip (u8 ("Ajouter des fichiers WAV, AIFF, FLAC ou MP3 (ou les glisser sur la page)."));
    ajouter.onClick = [this] {
        choix = std::make_unique<juce::FileChooser> (u8 ("Ajouter des sons"), juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3");
        choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::canSelectMultipleItems,
                            [this] (const juce::FileChooser& fc) {
                                juce::StringArray chemins;
                                for (const auto& f : fc.getResults())
                                    chemins.add (f.getFullPathName());
                                if (! chemins.isEmpty())
                                    filesDropped (chemins, 0, 0);
                            });
    };
    vider.setTooltip (u8 ("Retirer tous les sons du pool."));
    vider.onClick = [this] {
        proc.viderPool();
        selection.son = -1;
        selection.prevenir();
    };
    usine.setTooltip (u8 ("Explorateur du kit d'usine : écouter ses sons par catégorie et les remettre dans le pool."));
    usine.onClick = [this] {
        explorateur.setVisible (! explorateur.isVisible());
        explorateur.toFront (false);
        explorateur.repaint();
    };
    addChildComponent (explorateur);
    explorateur.fermer.onClick = [this] { explorateur.setVisible (false); };
    explorateur.message = [this] (const juce::String& t) { if (message) message (t); };
    for (auto tg : types)
    {
        const int t = static_cast<int> (tg);
        auto* b = filtres.add (new juce::ToggleButton (u8 (nomTag (tg))));
        b->setToggleState ((proc.typesGeneration() >> t & 1) != 0, juce::dontSendNotification);
        montre[t] = b->getToggleState();
        b->setTooltip (u8 ("Ce type dans la génération : décoché, ses sons restent dans le pool mais aucun fill ne les tire, "
                           "et ses cartes sont masquées. Au moins un type reste coché.\nCtrl, Shift ou Alt + clic : ce type seul."));
        b->onClick = [this, t, b] {
            auto m = proc.typesGeneration();
            m = b->getToggleState() ? static_cast<std::uint8_t> (m | (1 << t)) : static_cast<std::uint8_t> (m & ~(1 << t));
            // Ctrl, Shift ou Alt + clic : ce type seul (les autres se decochent).
            const auto mods = juce::ModifierKeys::currentModifiers;
            if (mods.isCtrlDown() || mods.isCommandDown() || mods.isShiftDown() || mods.isAltDown())
            {
                m = static_cast<std::uint8_t> (1 << t);
                proc.typesGeneration (m);
                reconstruire();
                if (message)
                    message (u8 ("Seulement : ") + u8 (nomTag (static_cast<Tag> (t))));
                return;
            }
            if ((m & ~(1 << static_cast<int> (Tag::cymbale)) & tousLesTypes) == 0)
            {
                b->setToggleState (true, juce::dontSendNotification);
                if (message)
                    message (u8 ("Au moins un type reste coché."));
                return;
            }
            proc.typesGeneration (m);
            montre[t] = b->getToggleState();
            resized();
        };
        addAndMakeVisible (b);
    }
    addAndMakeVisible (ajouter);
    addAndMakeVisible (vider);
    addAndMakeVisible (usine);
    mono.setTooltip (u8 ("Mono : un coup coupe le son précédent (aucun chevauchement : les basses de deux kicks ne s'empilent pas). "
                         "Le son coupé s'éteint en fondu court, sans clic. Pratique pour les boucles mélodiques."));
    attacheMono = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ids::mono, mono);
    addAndMakeVisible (mono);
    fondus.message = [this] (const juce::String& t) { if (message) message (t); };
    addAndMakeVisible (fondus);
    selection.ecouteurs.push_back ([this] {
        for (auto& l : cartes)
            l->repaint();
        onde.rafraichir();
    });
    reconstruire();
}

VuePool::~VuePool() = default;

void VuePool::reconstruire()
{
    const auto m = proc.typesGeneration();
    for (int k = 0; k < filtres.size() && k < nbTypes; ++k)
    {
        const int t = static_cast<int> (types[k]);
        montre[t] = (m >> t & 1) != 0;
        filtres[k]->setToggleState (montre[t], juce::dontSendNotification);
    }
    cartes.clear();
    for (int i = 0; i < proc.pool().nb(); ++i)
    {
        cartes.push_back (std::make_unique<CarteSon> (proc, selection, *this, i));
        liste.addAndMakeVisible (*cartes.back());
    }
    liste.sendLookAndFeelChange(); // les zones de texte des nouvelles cartes reprennent l'habillage (docs/PIEGES.md)
    resized();
}

void VuePool::rafraichir()
{
    fondus.rafraichir();
    if (static_cast<int> (cartes.size()) == proc.pool().nb())
        for (auto& l : cartes)
            l->mettreAJour();
    else
        reconstruire();
    explorateur.repaint();
    if (onde.isVisible())
    {
        onde.rafraichir();
        if (selection.son < 0 || selection.son >= proc.pool().nb() || proc.pool().son (selection.son).genre != Genre::boucle)
            onde.setVisible (false);
    }
    repaint();
}

void VuePool::marquerFill (const std::vector<bool>& dansFill)
{
    for (auto& l : cartes)
        l->marquer (l->index < static_cast<int> (dansFill.size()) && dansFill[static_cast<size_t> (l->index)]);
}

void VuePool::ouvrirOnde (int index)
{
    selection.choisirSon (index);
    onde.rafraichir();
    onde.setVisible (true);
    onde.toFront (false);
}

void VuePool::montrerSon (int index)
{
    if (index < 0 || index >= static_cast<int> (cartes.size()))
        return;
    const auto r = cartes[static_cast<size_t> (index)]->getBounds();
    const int y = defilement.getViewPositionY(), h = defilement.getViewHeight();
    if (r.getY() < y)
        defilement.setViewPosition (0, r.getY());
    else if (r.getBottom() > y + h)
        defilement.setViewPosition (0, r.getBottom() - h);
}

//==============================================================================
TemoinFondus::TemoinFondus (PluginProcessor& p) : proc (p)
{
    setTooltip (u8 ("Fade All : glisse la poignée de gauche (fondu d'entrée, jusqu'à 50 ms) ou de droite (fondu de sortie, "
                    "jusqu'à 200 ms) : au lâcher, tous les sons du pool prennent ces fondus. Contre les clics des tranches "
                    "mélodiques. Double-clic : aucun fondu."));
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
    rafraichir();
}

void TemoinFondus::rafraichir()
{
    if (prise >= 0)
        return;
    entree = proc.pool().fadeTousDebut;
    sortie = proc.pool().fadeTousFin;
    repaint();
}

void TemoinFondus::paint (juce::Graphics& g)
{
    const auto z = zone();
    g.setColour (c::accent);
    g.setFont (pf::look::grand (11.0f));
    g.drawText ("FADE ALL", getLocalBounds().withWidth (64).withTrimmedBottom (16), juce::Justification::centredLeft);
    g.setColour (c::dim);
    g.setFont (pf::look::body (10.0f));
    g.drawText ("In " + juce::String (juce::roundToInt (entree)) + " ms", getLocalBounds().withWidth (64).withTrimmedTop (22).withHeight (13),
                juce::Justification::centredLeft);
    g.drawText ("Out " + juce::String (juce::roundToInt (sortie)) + " ms", getLocalBounds().withWidth (64).withTrimmedTop (35).withHeight (13),
                juce::Justification::centredLeft);
    g.setColour (c::background.withAlpha (0.6f));
    g.fillRoundedRectangle (z, 4.0f);
    // Fausse forme d'onde : une attaque et une longue chute, avec ses fondus appliques.
    const float xe = xEntree(), xs = xSortie();
    juce::Path onde;
    const int n = static_cast<int> (z.getWidth());
    const float cy = z.getCentreY(), h = z.getHeight() * 0.42f;
    juce::Random r (7);
    for (int i = 0; i <= n; ++i)
    {
        const float x = z.getX() + static_cast<float> (i);
        const float u = static_cast<float> (i) / static_cast<float> (n);
        // Une note qui sonne puis s'eteint : oscillation lente sous une enveloppe qui chute.
        float a = (0.12f + 0.88f * std::exp (-3.2f * u)) * (0.55f + 0.45f * std::abs (std::sin (u * 70.0f))) * (0.92f + 0.08f * r.nextFloat());
        if (x < xe)
            a *= (x - z.getX()) / std::max (1.0f, xe - z.getX());
        if (x > xs)
            a *= (z.getRight() - x) / std::max (1.0f, z.getRight() - xs);
        onde.addRectangle (x, cy - a * h, 1.0f, std::max (0.5f, 2.0f * a * h));
    }
    g.setColour (c::jeu.withAlpha (0.55f));
    g.fillPath (onde);
    // Lignes de fondu et poignees.
    g.setColour (c::accent.withAlpha (0.8f));
    g.drawLine (z.getX(), z.getBottom(), xe, z.getY(), 1.2f);
    g.drawLine (xs, z.getY(), z.getRight(), z.getBottom(), 1.2f);
    for (float x : { xe, xs })
    {
        g.setColour (c::accent);
        g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ x, z.getY() + 1.0f }));
    }
    g.setColour (c::line);
    g.drawRoundedRectangle (z, 4.0f, 1.0f);
}

void TemoinFondus::mouseDown (const juce::MouseEvent& e)
{
    prise = std::abs (e.position.x - xEntree()) <= std::abs (e.position.x - xSortie()) ? 0 : 1;
    mouseDrag (e);
}

void TemoinFondus::mouseDrag (const juce::MouseEvent& e)
{
    const auto z = zone();
    if (prise == 0)
        entree = juce::jlimit (0.0f, 50.0f, (e.position.x - z.getX()) / (z.getWidth() * 0.3f) * 50.0f);
    else if (prise == 1)
        sortie = juce::jlimit (0.0f, 200.0f, (z.getRight() - e.position.x) / (z.getWidth() * 0.6f) * 200.0f);
    repaint();
}

void TemoinFondus::mouseUp (const juce::MouseEvent&)
{
    if (prise >= 0)
        appliquer();
    prise = -1;
}

void TemoinFondus::mouseDoubleClick (const juce::MouseEvent&)
{
    entree = sortie = 0.0f;
    appliquer();
}

void TemoinFondus::appliquer()
{
    entree = std::round (entree);
    sortie = std::round (sortie);
    proc.fondusPourTous (entree, sortie);
    if (message)
        message (u8 ("Fade All : tous les sons ont un fondu d'entrée de ") + juce::String (juce::roundToInt (entree)) + u8 (" ms et de sortie de ")
                 + juce::String (juce::roundToInt (sortie)) + " ms.");
    repaint();
}

void VuePool::paint (juce::Graphics& g)
{
    pf::look::drawPanel (g, getLocalBounds(), "Pool");
    const auto& pool = proc.pool();
    g.setColour (c::dim);
    g.setFont (pf::look::body (11.0f));
    const auto info = juce::String (pool.nb()) + " / 128 sons  ·  " + juce::String (pool.secondesTotal(), 1).replace (".", ",")
                      + " / 120 s  " + u8 ("·  glisse des WAV, AIFF, FLAC, MP3 n'importe où sur la page  ·  pastille cyan : son joué par le fill");
    g.drawText (info, getLocalBounds().reduced (pf::look::metrics::gap).removeFromTop (14).withTrimmedLeft (56), juce::Justification::centredLeft);
    if (pool.nb() == 0)
    {
        g.setColour (c::dim);
        g.setFont (pf::look::body (13.0f));
        g.drawText (u8 ("Pool vide : glisse des sons ici, ou remets le kit d'usine."), defilement.getBounds(), juce::Justification::centred);
    }
    if (survol)
    {
        g.setColour (c::accent);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), pf::look::metrics::corner, pf::look::metrics::stroke);
    }
}

void VuePool::resized()
{
    auto inner = getLocalBounds().reduced (pf::look::metrics::gap);
    // Boutons en haut a droite, ecrits gros (Federo) : on les voit en arrivant sur la page.
    auto haut = inner.removeFromTop (26);
    usine.setBounds (haut.removeFromRight (128));
    haut.removeFromRight (8);
    vider.setBounds (haut.removeFromRight (84));
    haut.removeFromRight (8);
    ajouter.setBounds (haut.removeFromRight (104));
    inner.removeFromTop (8);
    auto rangee = inner.removeFromTop (52);
    fondus.setBounds (rangee.removeFromRight (360));
    rangee.removeFromRight (16);
    mono.setBounds (rangee.removeFromRight (80).withSizeKeepingCentre (80, 22));
    auto cases = rangee.withSizeKeepingCentre (rangee.getWidth(), 22);
    for (auto* b : filtres)
    {
        b->setBounds (cases.removeFromLeft (104));
        cases.removeFromLeft (4);
    }
    inner.removeFromTop (6);
    defilement.setBounds (inner);
    onde.setBounds (getLocalBounds().reduced (4).withTrimmedTop (22));
    explorateur.setBounds (getLocalBounds().reduced (4).withTrimmedTop (22));
    constexpr int colonnes = 4, ecart = 10, hCarte = 150;
    const int largeur = inner.getWidth() - 10;
    const int lc = (largeur - (colonnes - 1) * ecart) / colonnes;
    int k = 0;
    for (auto& carte : cartes)
    {
        const bool vu = carte->index >= proc.pool().nb() || montre[static_cast<int> (proc.pool().son (carte->index).tag) % nbTags];
        carte->setVisible (vu);
        if (! vu)
            continue;
        carte->setBounds ((k % colonnes) * (lc + ecart), (k / colonnes) * (hCarte + ecart), lc, hCarte);
        ++k;
    }
    const int rangees = (k + colonnes - 1) / colonnes;
    liste.setSize (largeur, std::max (inner.getHeight(), rangees * (hCarte + ecart)));
}

bool VuePool::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3"))
            return true;
    return false;
}

void VuePool::filesDropped (const juce::StringArray& files, int, int)
{
    survol = false;
    juce::StringArray sons;
    for (const auto& f : files)
        if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3"))
            sons.add (f);
    const auto erreur = proc.ajouterFichiers (sons);
    if (message)
        message (erreur.isEmpty() ? juce::String (sons.size()) + u8 (" fichier(s) ajouté(s) au pool, analysés et tagués.") : erreur);
    rafraichir();
}
} // namespace pf::ui
