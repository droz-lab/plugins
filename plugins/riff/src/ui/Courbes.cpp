#include "Pages.h"

namespace ui = droz::ui;
namespace dc = droz::courbes;
using namespace riff;
using textes::u;
using Ic = ui::BoutonIcone::Icone;

void dessinerCourbe (juce::Graphics& g, juce::Rectangle<float> z, const dc::Courbe& c, juce::Colour k, bool plein, float trait)
{
    juce::Path p;
    const int n = juce::jmax (2, (int) z.getWidth() * (plein ? 2 : 1));
    for (int i = 0; i <= n; ++i)
    {
        const float x = (float) i / (float) n;
        const juce::Point<float> q (z.getX() + x * z.getWidth(), z.getBottom() - c.valeur (juce::jmin (x, 0.99999f)) * z.getHeight());
        i == 0 ? p.startNewSubPath (q) : p.lineTo (q);
    }
    g.setColour (k);
    g.strokePath (p, juce::PathStrokeType (trait));
    if (plein)
    {
        p.lineTo (z.getBottomRight());
        p.lineTo (z.getBottomLeft());
        p.closeSubPath();
        g.setColour (k.withMultipliedAlpha (0.13f));
        g.fillPath (p);
    }
}

//======================================================================================================================
Course::Course (Partage& c) : ctx (c) { setTooltip (u ("Jusqu'où la courbe emmène ce réglage. Glisser un bout, ou le milieu pour déplacer le tout. Les bouts peuvent se croiser : la courbe s'inverse.")); }
void Course::montrer (int p)
{
    param = p;
    repaint();
}
void Course::paint (juce::Graphics& g)
{
    const int k = param >= 0 ? ctx.vue.mouv.lienDe (param) : -1;
    if (k < 0)
        return;
    const auto& l = ctx.vue.mouv.liens[k];
    const auto z = piste();
    const auto c = couleurCourbe (l.courbe);
    const float y = z.getCentreY(), a = z.getX() + l.bas * z.getWidth(), b = z.getX() + l.haut * z.getWidth();
    g.setColour (ui::colours::line);
    g.fillRect (z.getX(), y - 1, z.getWidth(), 2.0f);
    g.setColour (c);
    g.fillRect (juce::jmin (a, b), y - 1.5f, std::abs (b - a), 3.0f);
    ui::dessinerPoint (g, { a, y }, c, 0.6f, prise == 1, 11);
    ui::dessinerPoint (g, { b, y }, c, 1, prise == 2, 11);
    const auto& q = ctx.proc.parametre (param);
    g.setColour (ui::colours::text);
    g.setFont (ui::body (12.0f));
    g.drawText (q.getText (l.bas, 8) + u (" à ") + q.getText (l.haut, 8), getLocalBounds().removeFromRight (116), juce::Justification::centredLeft, true);
}
void Course::mouseDown (const juce::MouseEvent& e)
{
    const int k = param >= 0 ? ctx.vue.mouv.lienDe (param) : -1;
    if (k < 0)
        return;
    depart = ctx.vue.mouv.liens[k];
    const auto z = piste();
    de = (e.position.x - z.getX()) / z.getWidth();
    const float a = std::abs (de - depart.bas), b = std::abs (de - depart.haut), pres = 10 / z.getWidth();
    prise = juce::jmin (a, b) <= pres ? (a < b ? 1 : 2) : 3;
    ctx.proc.retenirGeste();
}
void Course::mouseDrag (const juce::MouseEvent& e)
{
    if (prise == 0)
        return;
    const auto z = piste();
    const float d = (e.position.x - z.getX()) / z.getWidth() - de;
    auto l = depart;
    if (prise != 2)
        l.bas = juce::jlimit (0.0f, 1.0f, l.bas + d);
    if (prise != 1)
        l.haut = juce::jlimit (0.0f, 1.0f, l.haut + d);
    ctx.proc.editerCourbes ([this, l] (Mouvements& m) {
        if (const int k = m.lienDe (param); k >= 0)
        {
            m.liens[k].bas = l.bas;
            m.liens[k].haut = l.haut;
        }
    }, false);
    ctx.changer();
}

//======================================================================================================================
VueCourbe::VueCourbe (Partage& c, bool g) : ctx (c), grande (g)
{
    if (g)
        setTooltip (u ("Glisser un point : le déplacer. Glisser la ligne : la courber. Double-clic : ajouter ou enlever un point. En gris, les notes du motif."));
    else
        setInterceptsMouseClicks (false, false);
}
void VueCourbe::suivre()
{
    const auto& x = ctx.vue.mouv.c[(size_t) courbe];
    const double p = ctx.proc.horlogeCourbes.load() / juce::jmax (1, (int) x.pas);
    if (const float t = (float) (p - std::floor (p)); std::abs (t - tete) > 0.002f)
    {
        tete = t;
        repaint();
    }
}
juce::Point<float> VueCourbe::place (const dc::Point& p) const
{
    const auto z = getLocalBounds().toFloat().reduced (1, 7);
    return { z.getX() + p.x * z.getWidth(), z.getBottom() - p.y * z.getHeight() };
}
int VueCourbe::trouver (juce::Point<float> q) const
{
    const auto& c = ctx.vue.mouv.c[(size_t) courbe].c;
    int m = -1;
    float d = 11;
    for (int i = 0; i < c.taille(); ++i)
        if (const float e = place (c.point (i)).getDistanceFrom (q); e < d)
        {
            d = e;
            m = i;
        }
    return m;
}
void VueCourbe::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (ui::colours::background);
    g.fillRoundedRectangle (r, ui::metrics::corner);
    const auto& x = ctx.vue.mouv.c[(size_t) courbe];
    if (x.on)
    {
        const auto z = r.reduced (1, 7);
        const int pas = juce::jmax (1, (int) x.pas);
        for (int p = 0; p <= pas; p += pas > 64 ? 4 : grande ? 1 : 4)
        {
            g.setColour (ui::colours::line.withAlpha (p % 16 == 0 ? 0.9f : p % 4 == 0 ? 0.4f : 0.13f));
            g.fillRect (z.getX() + z.getWidth() * (float) p / (float) pas, r.getY(), 1.0f, r.getHeight());
        }
        int seq = 0;
        for (const auto& l : ctx.vue.mouv.liens)
            if (l.courbe == courbe)
            {
                seq = l.param >= nbParSon && l.param < 2 * nbParSon ? 1 : 0;
                break;
            }
        if (seq < ctx.vue.riff.nb)
            dessinerMini (g, z, ctx.vue.riff.v[(size_t) seq], pas, 0.45f, true);
        const auto c = couleurCourbe (courbe).withAlpha (x.muette ? 0.35f : 1.0f);
        dessinerCourbe (g, z, x.c, c, true, grande ? 2.2f : 1.8f);
        if (grande && x.c.taille() <= 64)
            for (int i = 0; i < x.c.taille(); ++i)
            {
                const auto q = place (x.c.point (i));
                g.setColour (i == point ? c : ui::colours::background);
                g.fillEllipse (juce::Rectangle<float> (8, 8).withCentre (q));
                g.setColour (c);
                g.drawEllipse (juce::Rectangle<float> (8, 8).withCentre (q), 1.6f);
            }
        if (tete >= 0)
        {
            g.setColour (ui::colours::text.withAlpha (0.8f));
            g.fillRect (z.getX() + tete * z.getWidth(), r.getY(), 1.2f, r.getHeight());
        }
    }
    g.setColour (ui::colours::line);
    g.drawRoundedRectangle (r.reduced (0.5f), ui::metrics::corner, 1);
}
void VueCourbe::mouseDown (const juce::MouseEvent& e)
{
    const auto& x = ctx.vue.mouv.c[(size_t) courbe];
    if (! x.on || e.mods.isPopupMenu())
        return;
    point = trouver (e.position);
    segment = -1;
    debut = true;
    if (point >= 0 || x.c.taille() == 0)
        return;
    const float px = (e.position.x - 1) / ((float) getWidth() - 2);
    for (int i = 0; i < x.c.taille(); ++i)
        if (x.c.point (i).x <= px)
            segment = i;
    if (segment < 0)
        segment = x.c.taille() - 1;
    tension = x.c.point (segment).tension;
}
void VueCourbe::mouseDrag (const juce::MouseEvent& e)
{
    if ((point < 0 && segment < 0) || ! e.mouseWasDraggedSinceMouseDown())
        return;
    const auto z = getLocalBounds().toFloat().reduced (1, 7);
    const float X = (e.position.x - z.getX()) / z.getWidth(), Y = (z.getBottom() - e.position.y) / z.getHeight(), d = (float) e.getDistanceFromDragStartY() / 120;
    ctx.proc.editerCourbes ([&] (Mouvements& m) {
        auto& x = m.c[(size_t) courbe];
        x.dessinee = true;
        if (point >= 0 && point < x.c.taille())
        {
            auto& p = x.c.point (point);
            const float lo = point > 0 ? x.c.point (point - 1).x : 0, hi = point + 1 < x.c.taille() ? x.c.point (point + 1).x : 0.9999f;
            p.x = juce::jlimit (lo, juce::jmax (lo, hi), X);
            p.y = juce::jlimit (0.0f, 1.0f, Y);
        }
        else if (segment >= 0 && segment < x.c.taille())
        {
            auto& p = x.c.point (segment);
            if (p.type == dc::Segment::marche)
                p.type = dc::Segment::courbe;
            p.tension = juce::jlimit (-1.0f, 1.0f, tension + d);
        }
    }, std::exchange (debut, false));
    ctx.changer();
}
void VueCourbe::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto z = getLocalBounds().toFloat().reduced (1, 7);
    const int i = trouver (e.position);
    const float X = (e.position.x - z.getX()) / z.getWidth(), Y = (z.getBottom() - e.position.y) / z.getHeight();
    ctx.proc.editerCourbes ([&] (Mouvements& m) {
        auto& x = m.c[(size_t) courbe];
        if (! x.on)
            return;
        x.dessinee = true;
        if (i >= 0 && x.c.taille() > 1)
            x.c.retirer (i);
        else if (i < 0)
        {
            x.c.ajouter (X, Y);
            x.c.trier();
        }
    }, true);
    point = segment = -1;
    ctx.changer();
}

//======================================================================================================================
namespace
{
constexpr std::array<std::pair<int, const char*>, 9> longueurs { { { 4, "1 temps" }, { 8, "2 temps" }, { 16, "1 mesure" }, { 24, "1 mesure et demie" }, { 32, "2 mesures" }, { 48, "3 mesures" }, { 64, "4 mesures" }, { 96, "6 mesures" }, { 128, "8 mesures" } } };
}
CommandesCourbe::CommandesCourbe (Partage& c) : avant (u ("◂")), apres (u ("▸")), ctx (c)
{
    for (int i = 0; i < dc::nombreFamilles; ++i)
        famille.addItem (u (dc::nomFamille (i)), i + 1);
    for (const auto& [n, t] : longueurs)
        longueur.addItem (t, n);
    famille.setTooltip (u ("La famille de formes, celles de Biocycles."));
    longueur.setTooltip (u ("La durée d'un tour de la courbe. Une autre longueur que le motif : les deux se décalent."));
    varier.setButtonText ("Varier");
    varier.setTooltip (u ("La même famille, une autre forme."));
    avant.setTooltip (u ("La famille d'avant."));
    apres.setTooltip (u ("La famille d'après."));
    famille.onChange = [this] { aller (famille.getSelectedId() - 1); };
    avant.onClick = [this] { aller ((ctx.vue.mouv.c[(size_t) courbe].fam + dc::nombreFamilles - 1) % dc::nombreFamilles); };
    apres.onClick = [this] { aller ((ctx.vue.mouv.c[(size_t) courbe].fam + 1) % dc::nombreFamilles); };
    varier.onClick = [this] {
        const auto g = (uint32_t) juce::Random::getSystemRandom().nextInt();
        ctx.proc.editerCourbes ([&] (Mouvements& m) { if (auto& x = m.c[(size_t) courbe]; x.on) riff::varier (x, 0.5f, g); }, true);
        ctx.changer();
    };
    longueur.onChange = [this] {
        const int n = longueur.getSelectedId();
        if (n <= 0)
            return;
        ctx.proc.editerCourbes ([&] (Mouvements& m) { m.c[(size_t) courbe].pas = (uint8_t) n; }, true);
        ctx.changer();
    };
    for (auto* b : std::initializer_list<juce::Component*> { &avant, &famille, &apres, &varier, &longueur })
    {
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (b);
    }
}
void CommandesCourbe::aller (int f)
{
    if (f < 0)
        return;
    const auto g = (uint32_t) juce::Random::getSystemRandom().nextInt (1000);
    ctx.proc.editerCourbes ([&] (Mouvements& m) {
        auto& x = m.c[(size_t) courbe];
        if (! x.on)
            return;
        x.fam = (uint8_t) f;
        x.reg = dc::membre (f, (int) g % dc::membresParFamille);
        refaire (x);
    }, true);
    ctx.changer();
}
void CommandesCourbe::suivre()
{
    const auto& x = ctx.vue.mouv.c[(size_t) courbe];
    famille.setSelectedId (x.fam + 1, juce::dontSendNotification);
    if (longueur.indexOfItemId (x.pas) >= 0)
        longueur.setSelectedId (x.pas, juce::dontSendNotification);
    else
    {
        longueur.setSelectedId (0, juce::dontSendNotification);
        longueur.setText (juce::String (x.pas) + " pas", juce::dontSendNotification);
    }
}
void CommandesCourbe::resized()
{
    auto r = getLocalBounds();
    avant.setBounds (r.removeFromLeft (24));
    r.removeFromLeft (4);
    const bool large = getWidth() > 400;
    famille.setBounds (r.removeFromLeft (large ? 160 : 92));
    r.removeFromLeft (4);
    apres.setBounds (r.removeFromLeft (24));
    r.removeFromLeft (4);
    varier.setBounds (r.removeFromLeft (large ? 96 : 76));
    r.removeFromLeft (large ? 12 : 4);
    longueur.setBounds (r);
}

//======================================================================================================================
FenetreCourbe::FenetreCourbe (Partage& c) : ctx (c), vue (c, false), commandes (c), course (c)
{
    addAndMakeVisible (vue);
    addAndMakeVisible (commandes);
    addAndMakeVisible (course);
    muette.onClick = [this] {
        const int k = ctx.vue.mouv.lienDe (param);
        if (k >= 0)
            ctx.proc.editerCourbes ([c = ctx.vue.mouv.liens[k].courbe] (Mouvements& m) { m.c[c].muette = ! m.c[c].muette; }, true);
        ctx.changer();
    };
    muette.setTooltip (u ("La courbe ne pilote plus rien, le potard reprend la main."));
    retirer.onClick = [this] { ctx.proc.delier (param); fermer(); ctx.changer(); };
    retirer.setTooltip (u ("Ce réglage n'a plus de courbe."));
    ouvrirPage.onClick = [this] { fermer(); ctx.ouvrirCourbes(); };
    ouvrirPage.setTooltip (u ("La dessiner en grand, dans l'onglet Courbes."));
    for (auto* b : { &muette, &retirer, &ouvrirPage })
    {
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (b);
    }
    setSize (338, 220);
    vue.setBounds (14, 36, 310, 72);
    commandes.setBounds (14, 116, 310, 26);
    course.setBounds (14, 148, 310, 26);
    muette.setBounds (14, 182, 100, 26);
    retirer.setBounds (119, 182, 100, 26);
    ouvrirPage.setBounds (224, 182, 100, 26);
    setVisible (false);
}
FenetreCourbe::~FenetreCourbe() { juce::Desktop::getInstance().removeGlobalMouseListener (this); }
void FenetreCourbe::ouvrir (int p, juce::Component& cible)
{
    param = p;
    const auto r = getParentComponent()->getLocalArea (&cible, cible.getLocalBounds());
    const auto z = getParentComponent()->getLocalBounds().reduced (8, 30);
    const int x = r.getRight() + 6 + getWidth() < z.getRight() ? r.getRight() + 6 : r.getX() - 6 - getWidth();
    setTopLeftPosition (juce::jlimit (z.getX(), z.getRight() - getWidth(), x), juce::jlimit (z.getY(), z.getBottom() - getHeight(), r.getY() - 20));
    setVisible (true);
    toFront (false);
    juce::Desktop::getInstance().removeGlobalMouseListener (this);
    juce::Desktop::getInstance().addGlobalMouseListener (this);
    suivre (true);
}
void FenetreCourbe::fermer()
{
    juce::Desktop::getInstance().removeGlobalMouseListener (this);
    setVisible (false);
}
void FenetreCourbe::mouseDown (const juce::MouseEvent& e)
{
    // un clic dans un menu ouvert (autre fenetre du systeme) ne ferme pas
    if (e.eventComponent != nullptr && e.eventComponent->getTopLevelComponent() == getTopLevelComponent() && e.eventComponent != this && ! isParentOf (e.eventComponent))
        fermer();
}
void FenetreCourbe::suivre (bool neuf)
{
    if (! isVisible())
        return;
    const int k = ctx.vue.mouv.lienDe (param);
    if (k < 0)
    {
        fermer();
        return;
    }
    const int c = ctx.vue.mouv.liens[k].courbe;
    vue.courbe = commandes.courbe = c;
    vue.suivre();
    if (! neuf)
        return;
    commandes.suivre();
    course.montrer (param);
    muette.setToggleState (ctx.vue.mouv.c[(size_t) c].muette, juce::dontSendNotification);
    repaint();
}
void FenetreCourbe::paint (juce::Graphics& g)
{
    const int k = ctx.vue.mouv.lienDe (param);
    if (k < 0)
        return;
    const int c = ctx.vue.mouv.liens[k].courbe;
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (ui::colours::panel);
    g.fillRoundedRectangle (r, 5);
    g.setColour (couleurCourbe (c));
    g.drawRoundedRectangle (r, 5, 1.4f);
    g.setFont (ui::body (14.0f));
    g.drawText ("Courbe " + juce::String (c + 1), 14, 10, 70, 18, juce::Justification::centredLeft);
    g.setColour (ui::colours::text);
    g.drawText ("sur " + nomReglage (param), 84, 10, 240, 18, juce::Justification::centredLeft, true);
}

//======================================================================================================================
BarreCourbes::BarreCourbes (Partage& c) : ctx (c)
{
    setTooltip (u ("Glisser une courbe sur un potard pour qu'elle le fasse bouger. Clic : la régler. Double-clic : la dessiner en grand. Clic sur une case vide : une nouvelle courbe, sur le prochain potard touché."));
    assigner.setTooltip (u ("Allumé : chaque potard que tu touches se relie à la courbe choisie."));
    assigner.setWantsKeyboardFocus (false);
    assigner.onClick = [this] { ctx.assigne = ! ctx.assigne; ctx.changer(); };
    addAndMakeVisible (assigner);
    assigner.setBounds (1118, 8, 118, 32);
}
int BarreCourbes::a (juce::Point<int> p) const
{
    for (int i = 0; i < nbCourbes; ++i)
        if (place (i).contains (p))
            return i;
    return -1;
}
void BarreCourbes::suivre (bool neuf)
{
    assigner.setToggleState (ctx.assigne, juce::dontSendNotification);
    if (neuf)
        repaint();
}
void BarreCourbes::paint (juce::Graphics& g)
{
    ui::drawPanel (g, getLocalBounds());
    g.setColour (ui::colours::text);
    g.setFont (ui::policeLibelle (9.0f));
    g.drawText (ui::libelle ("Courbes"), 12, 8, 110, 14, juce::Justification::centredLeft);
    g.setColour (ui::colours::dim);
    g.setFont (ui::body (11.5f));
    g.drawText ("glisser sur un potard", 12, 24, 116, 14, juce::Justification::centredLeft);
    const auto& m = ctx.vue.mouv;
    for (int i = 0; i < nbCourbes; ++i)
    {
        const auto r = place (i).toFloat().reduced (0.5f);
        const auto& c = m.c[(size_t) i];
        const bool choisie = ctx.assigne && ctx.courbe == i;
        g.setColour (ui::colours::background);
        g.fillRoundedRectangle (r, ui::metrics::corner);
        g.setColour (choisie ? ui::colours::hauteur : c.on ? couleurCourbe (i).withAlpha (0.6f) : ui::colours::line.withAlpha (0.5f));
        g.drawRoundedRectangle (r, ui::metrics::corner, choisie ? 2.0f : 1.0f);
        if (! c.on)
        {
            g.setColour (ui::colours::dim);
            g.setFont (ui::body (14.0f));
            g.drawText ("+", r, juce::Justification::centred);
            continue;
        }
        const auto k = couleurCourbe (i).withAlpha (c.muette ? 0.35f : 1.0f);
        g.setColour (k);
        g.setFont (ui::body (13.0f));
        g.drawText (juce::String (i + 1), r.withWidth (18), juce::Justification::centred);
        dessinerCourbe (g, r.withTrimmedLeft (20).withTrimmedRight (6).withTrimmedTop (4).withHeight (13), c.c, k, false, 1.4f);
        juce::String t;
        for (const auto& l : m.liens)
            if (l.courbe == i && t.isEmpty())
                t = nomReglage (l.param);
        if (const int n = m.combien (i); n > 1)
            t << " +" << (n - 1);
        g.setColour (ui::colours::dim);
        g.setFont (ui::body (11.0f));
        g.drawText (t, r.withTrimmedLeft (20).withTrimmedRight (4).withTrimmedTop (19), juce::Justification::centredLeft, true);
    }
}
void BarreCourbes::mouseDown (const juce::MouseEvent& e)
{
    const int i = a (e.getPosition());
    if (i < 0)
        return;
    if (! ctx.vue.mouv.c[(size_t) i].on)
    {
        ctx.assigne = ! (ctx.assigne && ctx.courbe < 0);
        ctx.courbe = ctx.assigne ? -1 : 0;
    }
    else
        ctx.courbe = i;
    ctx.changer();
}
void BarreCourbes::mouseDrag (const juce::MouseEvent& e)
{
    const int i = a (e.getMouseDownPosition());
    if (i < 0 || ! ctx.vue.mouv.c[(size_t) i].on || e.getDistanceFromDragStart() < 6)
        return;
    if (auto* d = juce::DragAndDropContainer::findParentDragContainerFor (this); d != nullptr && ! d->isDragAndDropActive())
    {
        juce::Image im (juce::Image::ARGB, 90, 30, true);
        juce::Graphics g (im);
        dessinerCourbe (g, { 4, 4, 82, 22 }, ctx.vue.mouv.c[(size_t) i].c, couleurCourbe (i), false, 2);
        d->startDragging (i, this, juce::ScaledImage (im), true);
    }
}
void BarreCourbes::mouseUp (const juce::MouseEvent& e)
{
    const int i = a (e.getPosition());
    if (i < 0 || ctx.assigne || e.mouseWasDraggedSinceMouseDown() || ! ctx.vue.mouv.c[(size_t) i].on)
        return;
    if (e.getNumberOfClicks() > 1)
    {
        ctx.ouvrirCourbes();
        return;
    }
    for (const auto& l : ctx.vue.mouv.liens)
        if (l.courbe == i)
        {
            ctx.detail (l.param, *this);
            return;
        }
}

//======================================================================================================================
PageCourbes::PageCourbes (Partage& c) : Page (c)
{
    setInterceptsMouseClicks (true, true);
    icone (Ic::de, "Toutes", "Une autre forme pour chaque courbe, dans la même famille.", { 18, 168, 92, 28 }, [this] {
        auto& r = juce::Random::getSystemRandom();
        proc.editerCourbes ([&] (Mouvements& m) { for (auto& x : m.c) if (x.on) riff::varier (x, 0.5f, (uint32_t) r.nextInt()); }, true);
        ctx.changer();
    });
    bouton ("Tout couper", "Coupe toutes les courbes, ou les rallume.", { 114, 168, 130, 28 }, [this] {
        bool une = false;
        for (const auto& x : ctx.vue.mouv.c)
            une |= x.on && ! x.muette;
        proc.editerCourbes ([une] (Mouvements& m) { for (auto& x : m.c) x.muette = x.on && une; }, true);
        ctx.changer();
    });
    commandes = &garder (new CommandesCourbe (c), { 258, 168, 480, 28 });
    int x = 750;
    const auto outil = [this, &x] (const char* t, const char* b, int l, std::function<void (CourbeRiff&)> f) -> juce::TextButton& {
        auto& k = bouton (t, b, { x, 168, l, 28 }, [this, f = std::move (f)] { edite (f); });
        x += l + 4;
        return k;
    };
    outil ("Inverser", "Le haut devient le bas.", 84, [] (CourbeRiff& q) {
        for (int i = 0; i < q.c.taille(); ++i)
            q.c.point (i).y = 1 - q.c.point (i).y;
        q.dessinee = true;
    });
    outil (u ("÷2").toRawUTF8(), "Deux fois plus court.", 36, [] (CourbeRiff& q) { q.pas = (uint8_t) juce::jmax (2, q.pas / 2); });
    outil (u ("×2").toRawUTF8(), "Deux fois plus long.", 36, [] (CourbeRiff& q) { q.pas = (uint8_t) juce::jmin (128, q.pas * 2); });
    x += 8;
    muette = &outil ("Mute", "La courbe ne pilote plus rien.", 60, [] (CourbeRiff& q) { q.muette = ! q.muette; });
    evolue = &outil ("Évolue", "L'onglet Évolution peut la faire changer de forme.", 74, [] (CourbeRiff& q) { q.evolue = ! q.evolue; });
    x += 8;
    bouton ("Supprimer", "Retire la courbe et tous ses liens.", { x, 168, 1262 - x, 28 }, [this] {
        const int k = ctx.courbe;
        proc.editerCourbes ([k] (Mouvements& m) {
            for (int i = m.liens.n; --i >= 0;)
                if (m.liens[i].courbe == k)
                    m.liens.retirer (i);
            m.c[(size_t) k] = {};
        }, true);
        ctx.changer();
    });
    vue = &garder (new VueCourbe (c, true), { 258, 208, 1004, 340 });
    for (int i = 0; i < 4; ++i)
    {
        courses[(size_t) i] = &garder (new Course (c), { 430, 590 + i * 32, 360, 26 });
        croix[(size_t) i] = &bouton (u ("×").toRawUTF8(), "Ce réglage n'est plus piloté par la courbe.", { 794, 592 + i * 32, 24, 22 }, [this, i] { proc.delier (params[(size_t) i]); ctx.changer(); });
        auto* s = reglages[(size_t) i] = &garder (new ui::Curseur, { 1000, 590 + i * 32, 240, 24 });
        s->setRange (0, 1);
        s->setTooltip (u ("Ce réglage appartient à la famille de la courbe."));
        s->onDragStart = [this] { proc.retenirGeste(); };
        s->onValueChange = [this, i, s] {
            proc.editerCourbes ([&] (Mouvements& m) {
                if (auto& q = m.c[(size_t) ctx.courbe]; q.on)
                {
                    q.reg.v[(size_t) i] = (float) s->getValue();
                    refaire (q);
                }
            }, false);
            ctx.changer();
        };
    }
}
void PageCourbes::edite (const std::function<void (CourbeRiff&)>& f)
{
    proc.editerCourbes ([&] (Mouvements& m) { if (auto& q = m.c[(size_t) ctx.courbe]; q.on) f (q); }, true);
    ctx.changer();
}
void PageCourbes::suivre (bool neuf)
{
    const auto& m = ctx.vue.mouv;
    if (ctx.courbe < 0 || ! m.c[(size_t) ctx.courbe].on)
    {
        ctx.courbe = 0;
        for (int i = nbCourbes; --i >= 0;)
            if (m.c[(size_t) i].on)
                ctx.courbe = i;
    }
    vue->courbe = commandes->courbe = ctx.courbe;
    vue->suivre();
    if (! neuf)
        return;
    const auto& x = m.c[(size_t) ctx.courbe];
    vide = ! x.on;
    for (auto* p : pieces)
        p->setEnabled (! vide);
    commandes->suivre();
    muette->setToggleState (x.muette, juce::dontSendNotification);
    evolue->setToggleState (x.evolue, juce::dontSendNotification);
    params = { -1, -1, -1, -1 };
    size_t n = 0;
    for (const auto& l : m.liens)
        if (l.courbe == ctx.courbe && n < 4 && ! vide)
            params[n++] = l.param;
    for (size_t i = 0; i < 4; ++i)
    {
        courses[i]->montrer (params[i]);
        courses[i]->setVisible (params[i] >= 0);
        croix[i]->setVisible (params[i] >= 0);
        reglages[i]->setVisible (! vide);
        if (! reglages[i]->isMouseButtonDown())
            reglages[i]->setValue (x.reg.v[i], juce::dontSendNotification);
    }
    vue->repaint();
    repaint();
}
void PageCourbes::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < nbCourbes; ++i)
        if (ligne (i).contains (e.getPosition()) && ctx.vue.mouv.c[(size_t) i].on)
        {
            ctx.courbe = i;
            ctx.changer();
        }
}
void PageCourbes::paint (juce::Graphics& g)
{
    const auto& m = ctx.vue.mouv;
    for (int i = 0; i < nbCourbes; ++i)
    {
        const auto r = ligne (i).toFloat();
        const auto& c = m.c[(size_t) i];
        const auto k = couleurCourbe (i).withAlpha (c.muette ? 0.35f : 1.0f);
        g.setColour (ui::colours::panel.withAlpha (c.on ? 1.0f : 0.35f));
        g.fillRoundedRectangle (r, ui::metrics::corner);
        if (! c.on)
            continue;
        g.setColour (k);
        g.fillRect (r.withWidth (3));
        if (i == ctx.courbe)
            g.drawRoundedRectangle (r.reduced (0.5f), ui::metrics::corner, 1.4f);
        juce::StringArray t;
        for (const auto& l : m.liens)
            if (l.courbe == i)
                t.add (nomReglage (l.param));
        g.setColour (ui::colours::text);
        g.setFont (ui::body (13.0f));
        g.drawText (t.joinIntoString (", "), r.reduced (12, 5).withHeight (16), juce::Justification::centredLeft, true);
        dessinerCourbe (g, r.reduced (12, 0).withTop (r.getY() + 26).withTrimmedBottom (8), c.c, k, false, 1.5f);
    }
    ui::drawPanel (g, { 258, 560, 1004, 166 });
    if (vide)
    {
        g.setColour (ui::colours::text);
        g.setFont (ui::body (14.0f));
        g.drawFittedText (u ("Aucune courbe pour l'instant. Dans Son 1, Son 2 ou Effets, fais un clic droit sur un potard, ou clique sur Assigner puis touche un potard."), { 282, 590, 900, 60 }, juce::Justification::topLeft, 2);
        return;
    }
    titre (g, "Ce qu'elle pilote, et jusqu'où", 274, 570);
    const auto& x = m.c[(size_t) ctx.courbe];
    const auto& f = droz::courbes::infoFamille (x.fam);
    titre (g, x.dessinee ? "Dessinée à la main : un réglage la redessine" : "La famille", 860, 570, 390);
    g.setFont (ui::body (13.0f));
    for (int i = 0; i < 4; ++i)
    {
        g.setColour (ui::colours::text);
        if (params[(size_t) i] >= 0)
            g.drawText (nomReglage (params[(size_t) i]), 274, 590 + i * 32, 150, 26, juce::Justification::centredLeft, true);
        g.setColour (ui::colours::dim);
        g.drawText (u (f.reglages[i]), 860, 590 + i * 32, 136, 24, juce::Justification::centredLeft, true);
    }
}
