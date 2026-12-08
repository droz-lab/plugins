#include "VueGrille.h"

#include "../moteur/Generateur.h"

namespace pf::ui
{
namespace c = pf::look::colours;

VueGrille::VueGrille (PluginProcessor& p, Selection& s) : proc (p), selection (s)
{
    setTooltip (u8 ("Grille du fill. Clic sur une case vide : ajoute un coup. Clic sur un coup : le choisir ; glisser "
                    "vers le haut ou le bas : sa vélocité. Double-clic : le retirer. Clic droit : son, ratchet. "
                    "En bas : courbe d'accents, à redessiner à la souris."));
}

bool VueGrille::editable() const { return ! proc.params.verrou(); }

juce::Rectangle<float> VueGrille::zoneCoups() const
{
    auto r = getLocalBounds().toFloat().reduced (8.0f, 8.0f);
    r.removeFromBottom (hauteurAccents + 8.0f);
    r.removeFromLeft (largeurEtiquettes);
    return r;
}

juce::Rectangle<float> VueGrille::zoneAccents() const
{
    auto r = getLocalBounds().toFloat().reduced (8.0f, 8.0f);
    r = r.removeFromBottom (hauteurAccents);
    r.removeFromLeft (largeurEtiquettes);
    return r;
}

int VueGrille::ligneDe (const Fill& f, int i) const
{
    const int s = f.coups[i].son;
    if (s < 0 || s >= proc.pool().nb())
        return -1;
    return static_cast<int> (proc.pool().son (s).tag);
}

juce::Rectangle<float> VueGrille::rectCoup (const Fill& f, int i) const
{
    const auto z = zoneCoups();
    const float h = z.getHeight() / nbTags;
    const int ligne = ligneDe (f, i);
    if (ligne < 0 || f.tics <= 0)
        return {};
    const auto& c = f.coups[i];
    const float x = z.getX() + z.getWidth() * static_cast<float> (c.tic) / static_cast<float> (f.tics);
    const float w = std::max (4.0f, z.getWidth() * static_cast<float> (c.duree) / static_cast<float> (f.tics) - 2.0f);
    return { x + 1.0f, z.getY() + h * static_cast<float> (ligne) + 3.0f, w, h - 6.0f };
}

int VueGrille::coupSous (juce::Point<float> p) const
{
    const auto& f = proc.fillCourant();
    for (int i = f.nbCoups - 1; i >= 0; --i)
        if (rectCoup (f, i).contains (p))
            return i;
    return -1;
}

void VueGrille::draw (juce::Graphics& g, juce::Rectangle<float>, double)
{
    const Fill& f = edition != nullptr ? *edition : proc.fillCourant();
    const auto z = zoneCoups();
    const auto za = zoneAccents();
    const float h = z.getHeight() / nbTags;
    const int tps = 4 * ticsParNoire / std::max (1, proc.signatureDen());
    const int mesure = tps * std::max (1, proc.signatureNum());

    // Etiquettes des lignes.
    for (int t = 0; t < nbTags; ++t)
    {
        const auto ligne = juce::Rectangle<float> (z.getX() - largeurEtiquettes, z.getY() + h * static_cast<float> (t), largeurEtiquettes, h);
        g.setColour (couleurTag (static_cast<Tag> (t)));
        g.fillEllipse (ligne.withWidth (8.0f).withSizeKeepingCentre (6.0f, 6.0f).translated (4.0f, 0.0f));
        g.setColour (c::dim);
        g.setFont (pf::look::caps (9.0f));
        g.drawText (pf::look::upper (u8 (nomTag (static_cast<Tag> (t)))), ligne.withTrimmedLeft (16.0f), juce::Justification::centredLeft);
        if (t > 0)
        {
            g.setColour (c::line.withAlpha (0.5f));
            g.drawHorizontalLine (static_cast<int> (ligne.getY()), z.getX(), z.getRight());
        }
    }
    g.setColour (c::dim);
    g.setFont (pf::look::caps (9.0f));
    g.drawText ("ACCENTS", za.withX (za.getX() - largeurEtiquettes).withWidth (largeurEtiquettes).withTrimmedLeft (16.0f), juce::Justification::centredLeft);

    // Cases, temps, mesures.
    if (f.tics > 0 && f.caseTics > 0)
        for (int tic = 0; tic <= f.tics; tic += f.caseTics)
        {
            const float x = z.getX() + z.getWidth() * static_cast<float> (tic) / static_cast<float> (f.tics);
            const bool m = tic % mesure == 0, temps = tic % tps == 0;
            g.setColour (m ? c::dim.withAlpha (0.8f) : (temps ? c::line : c::line.withAlpha (0.45f)));
            g.fillRect (juce::Rectangle<float> (x - (m ? 1.0f : 0.5f), z.getY(), m ? 2.0f : 1.0f, za.getBottom() - z.getY()));
        }

    // Coups : couleur de leur tag (opacite = velocite x accent), cyan lumineux quand ils jouent.
    const double tete = proc.ticLecture();
    for (int i = 0; i < f.nbCoups; ++i)
    {
        auto r = rectCoup (f, i);
        if (r.isEmpty())
            continue;
        const auto& coup = f.coups[i];
        const float v = juce::jlimit (0.0f, 1.0f, coup.velocite * f.accentA (coup.tic));
        if (coup.fantome)
            r = r.withSizeKeepingCentre (r.getWidth(), r.getHeight() * 0.55f);
        const bool joue = tete >= coup.tic && tete < coup.tic + coup.duree;
        const auto couleur = joue ? c::jeu : couleurTag (static_cast<Tag> (std::max (0, ligneDe (f, i)))).withAlpha (0.3f + 0.7f * v);
        if (joue)
        {
            g.setColour (c::jeu.withAlpha (0.25f));
            g.fillRoundedRectangle (r.expanded (3.0f), 4.0f);
        }
        const int n = std::max (1, static_cast<int> (coup.ratchet));
        const float largeur = r.getWidth() / static_cast<float> (n);
        g.setColour (couleur);
        for (int k = 0; k < n; ++k)
            g.fillRoundedRectangle (juce::Rectangle<float> (r.getX() + largeur * static_cast<float> (k), r.getY(), std::max (2.0f, largeur - (n > 1 ? 2.0f : 0.0f)), r.getHeight()), 2.0f);
        // Hauteur de velocite : un trait sombre la ou s'arrete la velocite.
        g.setColour (c::panel.withAlpha (0.6f));
        g.fillRect (r.withHeight (r.getHeight() * (1.0f - v)));
        if (i == selection.coup)
        {
            g.setColour (c::accent);
            g.drawRoundedRectangle (r.expanded (1.5f), 2.0f, 1.5f);
        }
    }

    // Courbe d'accents.
    if (f.nbAccents > 0)
    {
        const float w = za.getWidth() / static_cast<float> (f.nbAccents);
        for (int i = 0; i < f.nbAccents; ++i)
        {
            const float a = f.accents[i];
            const auto barre = juce::Rectangle<float> (za.getX() + w * static_cast<float> (i) + 1.0f, za.getBottom() - a * za.getHeight(), std::max (1.0f, w - 2.0f), a * za.getHeight());
            g.setColour (c::line);
            g.fillRect (barre);
        }
        juce::Path p;
        for (int i = 0; i < f.nbAccents; ++i)
        {
            const float x = za.getX() + w * (static_cast<float> (i) + 0.5f);
            const float y = za.getBottom() - f.accents[i] * za.getHeight();
            if (i == 0)
                p.startNewSubPath (x, y);
            else
                p.lineTo (x, y);
        }
        pf::look::traitLumineux (g, p, c::accent, 1.6f);
    }

    // Tete de lecture.
    if (tete >= 0.0 && f.tics > 0)
    {
        const float x = z.getX() + z.getWidth() * static_cast<float> (tete / f.tics);
        if (x <= z.getRight())
        {
            g.setColour (c::jeu.withAlpha (0.18f));
            g.fillRect (juce::Rectangle<float> (x - 4.0f, z.getY(), 8.0f, za.getBottom() - z.getY()));
            g.setColour (c::jeu);
            g.fillRect (juce::Rectangle<float> (x - 1.0f, z.getY(), 2.0f, za.getBottom() - z.getY()));
        }
    }

    if (f.nbCoups == 0)
    {
        g.setColour (c::dim);
        g.setFont (pf::look::body (13.0f));
        g.drawText (u8 ("Fill vide : ajoute des sons au pool, puis Generate (ou une note MIDI)."), z, juce::Justification::centred);
    }
    if (! editable())
    {
        g.setColour (c::dim);
        g.setFont (pf::look::caps (9.0f));
        g.drawText (u8 ("FIGÉ (LOCK)"), z.withHeight (14.0f), juce::Justification::centredRight);
    }
}

void VueGrille::dessinerAccents (const juce::MouseEvent& e)
{
    if (edition == nullptr || edition->nbAccents <= 0)
        return;
    const auto za = zoneAccents();
    const int i = juce::jlimit (0, edition->nbAccents - 1, static_cast<int> ((e.position.x - za.getX()) / za.getWidth() * static_cast<float> (edition->nbAccents)));
    edition->accents[i] = juce::jlimit (0.05f, 1.0f, (za.getBottom() - e.position.y) / za.getHeight());
    proc.definirFill (*edition, false);
}

void VueGrille::mouseDown (const juce::MouseEvent& e)
{
    if (! editable())
        return;
    edition = std::make_unique<Fill> (proc.fillCourant());
    auto& f = *edition;

    if (zoneAccents().expanded (0.0f, 4.0f).contains (e.position))
    {
        enAccents = true;
        dessinerAccents (e);
        return;
    }
    const int i = coupSous (e.position);
    if (i >= 0)
    {
        selection.coup = i;
        selection.choisirSon (f.coups[i].son);
        if (e.mods.isPopupMenu())
        {
            edition.reset();
            menuCoup (i);
            return;
        }
        coupGlisse = i;
        yDepart = e.position.y;
        velDepart = f.coups[i].velocite;
        return;
    }

    // Case vide : un coup du tag de la ligne (le son choisi s'il a ce tag, sinon tire selon les poids).
    const auto z = zoneCoups();
    if (! z.contains (e.position) || f.tics <= 0 || f.nbCoups >= maxCoups)
    {
        edition.reset();
        return;
    }
    const int ligne = juce::jlimit (0, nbTags - 1, static_cast<int> ((e.position.y - z.getY()) / (z.getHeight() / nbTags)));
    const int pas = std::max (1, f.caseTics);
    const int tic = juce::jlimit (0, f.tics - pas, static_cast<int> ((e.position.x - z.getX()) / z.getWidth() * static_cast<float> (f.tics)) / pas * pas);
    int son = -1;
    if (selection.son >= 0 && selection.son < proc.pool().nb() && static_cast<int> (proc.pool().son (selection.son).tag) == ligne
        && proc.pool().son (selection.son).genre != Genre::boucle)
        son = selection.son;
    if (son < 0)
        for (int k = 0; k < proc.pool().nb() && son < 0; ++k)
            if (static_cast<int> (proc.pool().son (k).tag) == ligne && proc.pool().son (k).genre != Genre::boucle && ! proc.pool().son (k).exclu)
                son = k;
    if (son < 0)
    {
        edition.reset();
        return;
    }
    Coup c;
    c.tic = static_cast<std::int16_t> (tic);
    c.duree = static_cast<std::int16_t> (pas);
    c.son = static_cast<std::uint8_t> (son);
    c.velocite = 0.8f;
    tirerReglages (c, proc.pool().son (son).reglages, f.seed * 31u + static_cast<std::uint32_t> (tic * 131 + son));
    f.coups[f.nbCoups++] = c;
    trierCoups (f);
    for (int k = 0; k < f.nbCoups; ++k)
        if (f.coups[k].tic == tic && f.coups[k].son == son)
            selection.coup = k;
    proc.definirFill (f, true);
    proc.ecouterSon (son);
    edition.reset();
    if (fillModifie)
        fillModifie();
}

void VueGrille::mouseDrag (const juce::MouseEvent& e)
{
    if (edition == nullptr)
        return;
    if (enAccents)
    {
        dessinerAccents (e);
        return;
    }
    if (coupGlisse >= 0 && coupGlisse < edition->nbCoups)
    {
        edition->coups[coupGlisse].velocite = juce::jlimit (0.05f, 1.0f, velDepart + (yDepart - e.position.y) / 120.0f);
        proc.definirFill (*edition, false);
    }
}

void VueGrille::mouseUp (const juce::MouseEvent& e)
{
    if (edition != nullptr && (enAccents || (coupGlisse >= 0 && e.getDistanceFromDragStart() > 2)))
    {
        proc.definirFill (*edition, true);
        if (fillModifie)
            fillModifie();
    }
    edition.reset();
    enAccents = false;
    coupGlisse = -1;
}

void VueGrille::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! editable())
        return;
    const int i = coupSous (e.position);
    if (i < 0)
        return;
    auto f = std::make_unique<Fill> (proc.fillCourant());
    for (int k = i; k + 1 < f->nbCoups; ++k)
        f->coups[k] = f->coups[k + 1];
    --f->nbCoups;
    selection.coup = -1;
    proc.definirFill (*f, true);
    if (fillModifie)
        fillModifie();
}

void VueGrille::menuCoup (int i)
{
    juce::PopupMenu menu, sons, ratchets;
    for (int k = 0; k < proc.pool().nb(); ++k)
        if (proc.pool().son (k).genre != Genre::boucle)
            sons.addItem (100 + k, proc.pool().son (k).nom + "  (" + u8 (nomTag (proc.pool().son (k).tag)) + ")", true, proc.fillCourant().coups[i].son == k);
    for (int r = 1; r <= 4; ++r)
        ratchets.addItem (10 + r, r == 1 ? u8 ("Aucun") : juce::String (r) + " coups", true, proc.fillCourant().coups[i].ratchet == r);
    menu.addSubMenu ("Son", sons);
    menu.addSubMenu ("Ratchet", ratchets);
    menu.addItem (1, u8 ("Écouter ce son"));
    menu.addItem (2, "Retirer le coup");
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, i] (int choix) {
        if (choix <= 0 || i >= proc.fillCourant().nbCoups)
            return;
        auto f = std::make_unique<Fill> (proc.fillCourant());
        auto& c = f->coups[i];
        if (choix == 1)
        {
            proc.ecouterSon (c.son);
            return;
        }
        if (choix == 2)
        {
            for (int k = i; k + 1 < f->nbCoups; ++k)
                f->coups[k] = f->coups[k + 1];
            --f->nbCoups;
            selection.coup = -1;
        }
        else if (choix >= 11 && choix <= 14)
            c.ratchet = static_cast<std::uint8_t> (choix - 10);
        else if (choix >= 100 && choix - 100 < proc.pool().nb())
        {
            c.son = static_cast<std::uint8_t> (choix - 100);
            tirerReglages (c, proc.pool().son (c.son).reglages, f->seed * 31u + static_cast<std::uint32_t> (c.tic * 131 + c.son));
            selection.choisirSon (c.son);
        }
        proc.definirFill (*f, true);
        if (fillModifie)
            fillModifie();
    });
}
} // namespace pf::ui
