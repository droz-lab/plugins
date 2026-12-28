#include "Bandes.h"

namespace ddm::ui
{
void dessinerEtoile (juce::Graphics& g, juce::Rectangle<float> r, bool pleine, juce::Colour c)
{
    juce::Path p;
    p.addStar (r.getCentre(), 5, r.getWidth() * 0.22f, r.getWidth() * 0.5f);
    g.setColour (c);
    if (pleine) g.fillPath (p);
    else        g.strokePath (p, juce::PathStrokeType (1.0f));
}

juce::Colour teinteMachine (Machine m)
{
    return droz::reperes::son (m <= Machine::kickFantome ? droz::kit::gKick : m <= Machine::clap ? droz::kit::gSnare : m <= Machine::grains ? droz::kit::gHats
                            : m == Machine::cymbale ? droz::kit::gCymbales : m <= Machine::lame ? droz::kit::gPercs1 : droz::kit::gPercs2);
}

//==============================================================================
BandePistes::BandePistes (Contexte& contexte) : c (contexte)
{
    setTooltip (fr ("Les pistes : les principales en haut, les secondaires dessous. Clic : la choisir et l'écouter. Glisse un son dessus pour le poser ; sur une case vide, il ajoute une piste."));
}

juce::Rectangle<int> BandePistes::rCase (int k) const
{
    const int l = (getWidth() - 7 * 4) / 8, h = (getHeight() - 4) / 2;
    return { (k % 8) * (l + 4), (k / 8) * (h + 4), l, h };
}

int BandePistes::caseSous (juce::Point<int> p) const
{
    for (int k = 0; k < nbPistes; ++k)
        if (rCase (k).expanded (2).contains (p))
            return k;
    return -1;
}

void BandePistes::tic()
{
    const auto cases = c.m.cases();
    for (int k = 0; k < nbPistes; ++k)
        if (const int i = cases[(size_t) k]; i >= 0)
        {
            const auto f = c.p.moteur.vues.frappes[(size_t) i].load();
            auto& e = eclats[(size_t) i];
            if (f != frappes[(size_t) i])
                e = 1.0f;
            else if (e > 0.0f)
                e = e > 0.05f ? e * 0.75f : 0.0f;
            else
                continue;
            frappes[(size_t) i] = f;
            repaint (rCase (k).withWidth (6));
        }
}

void BandePistes::paint (juce::Graphics& g)
{
    const auto cases = c.m.cases();
    for (int k = 0; k < nbPistes; ++k)
    {
        const auto r = rCase (k);
        if (! g.clipRegionIntersects (r))
            continue;
        const int i = cases[(size_t) k];
        const auto f = r.toFloat().reduced (0.5f);
        if (i < 0)
        {
            g.setColour (k == visee ? couleurs::accent : couleurs::line);
            g.drawRoundedRectangle (f, droz::ui::metrics::corner, 1.0f);
            g.setColour (couleurs::dim);
            g.setFont (droz::ui::body (13.0f));
            g.drawText ("+", r, juce::Justification::centred);
            continue;
        }
        const auto& p = c.m.r.pistes[(size_t) i];
        g.setColour (couleurs::panel);
        g.fillRoundedRectangle (f, droz::ui::metrics::corner);
        if (i == c.piste || k == visee)
        {
            g.setColour (couleurs::accent.withAlpha (k == visee ? 0.25f : 0.0f));
            g.fillRoundedRectangle (f, droz::ui::metrics::corner);
            g.setColour (couleurs::accent);
            g.drawRoundedRectangle (f.reduced (0.5f), droz::ui::metrics::corner, 1.5f);
        }
        g.setColour (couleurGroupe (c.m.r, p.groupe).interpolatedWith (couleurs::text, eclats[(size_t) i]));
        g.fillRect (r.getX() + 3, r.getY() + 5, 3, r.getHeight() - 10);
        const auto t = r.withTrimmedLeft (11).withTrimmedRight (3);
        g.setColour (couleurs::text);
        g.setFont (droz::ui::body (11.5f));
        g.drawText (fr (droz::kit::info (p.son).nom), t.withHeight (17), juce::Justification::centredLeft, true);
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (10.0f));
        g.drawText (c.m.nom (i), t.withTrimmedTop (15).withHeight (13), juce::Justification::centredLeft, true);
    }
}

void BandePistes::mouseUp (const juce::MouseEvent& e)
{
    const int k = caseSous (e.getPosition());
    if (k < 0 || ! e.mouseWasClicked())
        return;
    if (const int i = c.m.cases()[(size_t) k]; i >= 0 && onPiste)
        onPiste (i);
}

//==============================================================================
BandeFil::BandeFil (Contexte& contexte) : c (contexte)
{
    addAndMakeVisible (titre);
    titre.setTexte ("Derniers sons");
    titre.setTooltip (fr ("Flèches (ou touches gauche et droite) : le son d'avant, le son d'après. Clic : vider la bande."));
    titre.onNom = [this] { menu(); };
    setTooltip (fr ("Tout ce que tu essaies arrive ici, le plus récent d'abord. Clic : le réécouter sur la piste. Glisser : le poser sur une autre piste. Rond à droite : l'épingler. Clic droit : favori, retirer. Molette : plus loin. Tout s'efface en fermant le plugin."));
}

std::vector<int> BandeFil::ordre() const
{
    std::vector<int> v;
    const auto& t = c.p.fil.tous();
    for (const bool epingles : { true, false })
        for (int i = 0; i < (int) t.size(); ++i)
            if (t[(size_t) i].epingle == epingles)
                v.push_back (i);
    return v;
}

juce::Rectangle<int> BandeFil::pastille (int rang) const
{
    const int l = (getWidth() - gauche - (colonnes - 1) * 4) / colonnes, h = (getHeight() - 4) / 2;
    return { gauche + (rang % colonnes) * (l + 4), (rang / colonnes) * (h + 4), l, h };
}

int BandeFil::sous (juce::Point<int> p) const
{
    const auto o = ordre();
    for (int r = 0; r < 2 * colonnes && r + defile * colonnes < (int) o.size(); ++r)
        if (pastille (r).contains (p))
            return o[(size_t) (r + defile * colonnes)];
    return -1;
}

void BandeFil::tic()
{
    if (const auto v = c.p.fil.version(); v != vue)
    {
        vue = v;
        const auto o = ordre();
        const auto cle = c.p.fil.ici() >= 0 ? c.p.fil.tous()[(size_t) c.p.fil.ici()].cle : juce::String();
        if (cle != cleVue && cle.isNotEmpty()) // un autre son : l'amener en vue
            if (const int r = (int) (std::find (o.begin(), o.end(), c.p.fil.ici()) - o.begin()) / colonnes; r < defile || r > defile + 1)
                defile = std::max (0, r - (r > defile ? 1 : 0));
        cleVue = cle;
        defile = std::min (defile, std::max (0, ((int) o.size() + colonnes - 1) / colonnes - 2));
        repaint();
    }
}

void BandeFil::resized() { titre.setBounds (0, 0, gauche - 8, (getHeight() - 4) / 2); }

void BandeFil::paint (juce::Graphics& g)
{
    const auto& t = c.p.fil.tous();
    const auto o = ordre();
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::body (10.0f));
    const int lignes = ((int) o.size() + colonnes - 1) / colonnes;
    g.drawText (o.empty() ? juce::String() : juce::String ((int) o.size()) + (lignes > 2 ? fr (" · molette") : juce::String()), 0, getHeight() / 2 + 2, gauche - 8, getHeight() / 2 - 2, juce::Justification::centred);
    if (o.empty())
    {
        g.setFont (droz::ui::body (12.0f));
        g.drawText (fr ("Promène-toi : chaque son essayé arrive ici, pour le retrouver ou le glisser sur une piste."), getLocalBounds().withTrimmedLeft (gauche), juce::Justification::centredLeft);
        return;
    }
    for (int r = 0; r < 2 * colonnes && r + defile * colonnes < (int) o.size(); ++r)
    {
        const int i = o[(size_t) (r + defile * colonnes)];
        const auto& p = t[(size_t) i];
        const auto b = pastille (r);
        g.setColour (couleurs::panel);
        g.fillRoundedRectangle (b.toFloat(), droz::ui::metrics::corner);
        if (i == c.p.fil.ici() || i == survol)
        {
            g.setColour (i == c.p.fil.ici() ? couleurs::accent : couleurs::dim);
            g.drawRoundedRectangle (b.toFloat().reduced (0.75f), droz::ui::metrics::corner, i == c.p.fil.ici() ? 1.5f : 1.0f);
        }
        g.setColour (teinteMachine (p.machine));
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ (float) b.getX() + 9.0f, (float) b.getCentreY() }));
        const bool aime = favori && favori (p);
        g.setColour (couleurs::text);
        g.setFont (droz::ui::body (11.0f));
        g.drawText (p.nom, b.withTrimmedLeft (16).withTrimmedRight (aime ? 30 : 18), juce::Justification::centredLeft, true);
        if (aime)
            dessinerEtoile (g, juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ (float) b.getRight() - 22.0f, (float) b.getCentreY() }), true, couleurs::accent);
        if (p.epingle || i == survol)
        {
            const auto rond = juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ (float) b.getRight() - 9.0f, (float) b.getCentreY() });
            g.setColour (p.epingle ? couleurs::variation : couleurs::dim);
            if (p.epingle) g.fillEllipse (rond);
            else           g.drawEllipse (rond, 1.0f);
        }
    }
}

void BandeFil::mouseDown (const juce::MouseEvent& e)
{
    const int i = sous (e.getPosition());
    tenu = i >= 0 ? c.p.fil.tous()[(size_t) i] : Passage();
    glisse = false;
}

void BandeFil::mouseDrag (const juce::MouseEvent& e)
{
    if (tenu.vide() || e.mods.isPopupMenu() || (! glisse && e.getDistanceFromDragStart() < 6))
        return;
    glisse = true;
    if (onPorter)
        onPorter (tenu, e, false);
}

void BandeFil::mouseUp (const juce::MouseEvent& e)
{
    const auto p = std::exchange (tenu, {});
    if (glisse)
    {
        glisse = false;
        if (onPorter)
            onPorter (p, e, true);
        return;
    }
    const int i = c.p.fil.trouver (p.cle); // la bande a pu bouger depuis l'appui
    if (p.vide() || i < 0)
        return;
    if (! e.mods.isPopupMenu())
    {
        const int l = pastille (0).getWidth() + 4;
        if ((e.x - gauche) % l > l - 4 - 17)
        {
            c.p.fil.epingler (i);
            repaint();
        }
        else if (onJouer)
            onJouer (i);
        return;
    }
    juce::PopupMenu m;
    m.addSectionHeader (p.nom);
    m.addItem (1, fr ("Épingler"), true, p.epingle);
    m.addItem (2, "Favori", true, favori && favori (p));
    m.addItem (3, "Retirer de la bande");
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [this, p, garde = juce::Component::SafePointer<BandeFil> (this)] (int r) {
        if (garde == nullptr || r == 0)
            return;
        auto& f = c.p.fil;
        if (r == 1) f.epingler (f.trouver (p.cle));
        if (r == 2 && onAimer) onAimer (p);
        if (r == 3) f.retirer (f.trouver (p.cle));
    });
}

void BandeFil::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    reste -= (std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : w.deltaX) * 4.0f;
    const int pas = (int) reste;
    if (pas == 0)
        return;
    reste -= (float) pas;
    const int lignes = ((int) c.p.fil.tous().size() + colonnes - 1) / colonnes;
    defile = juce::jlimit (0, std::max (0, lignes - 2), defile + pas);
    survol = -1;
    repaint();
}

void BandeFil::menu()
{
    juce::PopupMenu m;
    m.addItem (1, fr ("Vider, sauf les sons épinglés"), ! c.p.fil.tous().empty());
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (titre), [this, garde = juce::Component::SafePointer<BandeFil> (this)] (int r) {
        if (garde != nullptr && r == 1)
            c.p.fil.vider();
    });
}
} // namespace ddm::ui
