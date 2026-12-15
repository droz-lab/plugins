#include "Controles.h"

namespace pf::ui
{
namespace c = pf::look::colours;

namespace
{
juce::String nombre (float v, int decimales)
{
    return juce::String (v, decimales).replace (".", ",");
}
} // namespace

//==============================================================================
MiniPotard::MiniPotard (const Def& d) : def (d), plage (d.mini, d.maxi)
{
    if (d.centre > 0.0f)
        plage.setSkewForCentre (d.centre);
    base = d.defaut;
    juce::String aide = u8 (d.aide) + u8 ("\nGlisser : valeur. Double-clic : ") + texte (d, d.defaut) + ".";
    if (d.hasard != Hasard::aucun)
        aide << u8 ("\nClic droit glissé (ou Alt + glisser) : plage de hasard, tirée à chaque génération. Alt + double-clic : sans hasard.");
    setTooltip (aide);
    setRepaintsOnMouseActivity (true);
}

juce::String MiniPotard::texte (const Def& d, float v)
{
    const juce::String u = u8 (d.unite);
    if (u == "Hz" && std::abs (v) >= 1000.0f)
        return nombre (v / 1000.0f, 1) + " kHz";
    if (u == "ms" && std::abs (v) >= 1000.0f)
        return nombre (v / 1000.0f, 2) + " s";
    juce::String t = nombre (v, d.decimales);
    if ((u == "st" || u == "dB" || u == "%") && d.mini < 0.0f && v > 0.0f)
        t = "+" + t;
    return u.isEmpty() ? t : t + " " + u;
}

void MiniPotard::definir (float b, float h)
{
    if (enCours())
        return; // la souris a la main : on n'ecrase pas ce qu'elle regle
    if (std::abs (b - base) < 1.0e-6f && std::abs (h - hasard) < 1.0e-6f)
        return;
    base = b;
    hasard = h;
    repaint();
}

void MiniPotard::bornesHasard (float& lo, float& hi) const
{
    lo = hi = base;
    switch (def.hasard)
    {
        case Hasard::absolu: lo = base - hasard * def.hasardFacteur; hi = base + hasard * def.hasardFacteur; break;
        case Hasard::octaves: lo = base * std::exp2 (-hasard); hi = base * std::exp2 (hasard); break;
        case Hasard::proportion: lo = base * (1.0f - hasard); hi = base * (1.0f + hasard); break;
        case Hasard::aucun: break;
    }
}

void MiniPotard::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const float d = std::min (r.getWidth(), r.getHeight() - 9.0f) - 2.0f;
    const auto zone = juce::Rectangle<float> (d, d).withCentre ({ r.getCentreX(), r.getY() + 2.0f + d * 0.5f });
    const auto ctr = zone.getCentre();
    const float rayon = d * 0.5f - 3.0f;
    const float debut = -2.4f, fin = 2.4f;
    auto angle = [&] (float n) { return debut + n * (fin - debut); };
    const float a = angle (norm (base));

    // Plage de hasard : anneau exterieur, translucide.
    if (hasard > 0.0f && def.hasard != Hasard::aucun)
    {
        float lo, hi;
        bornesHasard (lo, hi);
        juce::Path anneau;
        anneau.addCentredArc (ctr.x, ctr.y, rayon + 3.5f, rayon + 3.5f, 0.0f, angle (norm (lo)), angle (norm (hi)), true);
        g.setColour (teinte.withAlpha (0.45f));
        g.strokePath (anneau, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }
    juce::Path piste;
    piste.addCentredArc (ctr.x, ctr.y, rayon, rayon, 0.0f, debut, fin, true);
    g.setColour (c::line);
    g.strokePath (piste, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // Arc de valeur depuis le neutre (0 pour les reglages bipolaires, le minimum sinon).
    const float neutre = def.mini < 0.0f && def.maxi > 0.0f ? norm (0.0f) : 0.0f;
    juce::Path valeur;
    valeur.addCentredArc (ctr.x, ctr.y, rayon, rayon, 0.0f, angle (std::min (neutre, norm (base))), angle (std::max (neutre, norm (base))), true);
    g.setColour (teinte);
    g.strokePath (valeur, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const juce::Point<float> bout (ctr.x + (rayon - 1.0f) * std::sin (a), ctr.y - (rayon - 1.0f) * std::cos (a));
    g.setColour (c::text);
    g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (bout));

    // Libelle, ou valeur au survol et pendant le reglage.
    const auto bas = r.withTop (r.getBottom() - 10.0f);
    if (isMouseOverOrDragging())
    {
        g.setColour (glisse == Mode::hasard ? teinte : c::text);
        g.setFont (pf::look::body (9.5f));
        juce::String t = glisse == Mode::hasard ? u8 ("± ") + nombre (hasard, def.hasard == Hasard::octaves ? 2 : def.decimales) : texte (def, base);
        g.drawText (t, bas.expanded (6.0f, 0.0f), juce::Justification::centred, false);
    }
    else if (montrerLibelle)
    {
        g.setColour (c::dim);
        g.setFont (pf::look::caps (7.5f));
        g.drawText (pf::look::upper (u8 (def.libelle)), bas.expanded (6.0f, 0.0f), juce::Justification::centred, false);
    }
}

void MiniPotard::mouseDown (const juce::MouseEvent& e)
{
    const bool h = (e.mods.isPopupMenu() || e.mods.isAltDown()) && def.hasard != Hasard::aucun;
    glisse = h ? Mode::hasard : Mode::base;
    normDepart = norm (base);
    hasardDepart = hasard;
    repaint();
}

void MiniPotard::mouseDrag (const juce::MouseEvent& e)
{
    const float dy = static_cast<float> (-e.getDistanceFromDragStartY());
    const float finesse = e.mods.isShiftDown() ? 0.2f : 1.0f;
    if (glisse == Mode::base)
        base = plage.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, normDepart + dy / 160.0f * finesse));
    else if (glisse == Mode::hasard)
        hasard = juce::jlimit (0.0f, def.hasardMax, hasardDepart + dy / 160.0f * def.hasardMax * finesse);
    else
        return;
    if (plage.interval > 0.0f)
        base = plage.snapToLegalValue (base);
    if (change)
        change (base, hasard);
    repaint();
}

void MiniPotard::mouseUp (const juce::MouseEvent&)
{
    glisse = Mode::rien;
    repaint();
}

void MiniPotard::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isAltDown() || e.mods.isPopupMenu())
        hasard = 0.0f;
    else
        base = def.defaut;
    glisse = Mode::rien;
    if (change)
        change (base, hasard);
    repaint();
}

//==============================================================================
VueEnveloppe::VueEnveloppe()
{
    plages[0] = { 0.0f, bornes::envAMax };
    plages[0].setSkewForCentre (20.0f);
    plages[1] = { bornes::envDMin, bornes::envDMax };
    plages[1].setSkewForCentre (300.0f);
    plages[2] = { bornes::envRMin, bornes::envRMax };
    plages[2].setSkewForCentre (150.0f);
    majAide();
}

void VueEnveloppe::definir (const ReglagesSon& r)
{
    if (enCours())
        return;
    const float b[3] = { r.envA.base, r.envD.base, r.envR.base };
    const float h[3] = { r.envA.alea, r.envD.alea, r.envR.alea };
    bool pareil = std::abs (r.envS.base - maintien) < 1.0e-6f && std::abs (r.envS.alea - hasardMaintien) < 1.0e-6f;
    maintien = juce::jlimit (0.0f, 1.0f, r.envS.base);
    hasardMaintien = r.envS.alea;
    for (int i = 0; i < 3; ++i)
        pareil = pareil && std::abs (b[i] - bases[i]) < 1.0e-6f && std::abs (h[i] - hasards[i]) < 1.0e-6f;
    if (pareil)
        return;
    for (int i = 0; i < 3; ++i)
    {
        bases[i] = b[i];
        hasards[i] = h[i];
    }
    majAide();
    repaint();
}

void VueEnveloppe::majAide()
{
    auto ms = [] (float v) { return v >= 1000.0f ? nombre (v / 1000.0f, 2) + " s" : nombre (v, v < 10.0f ? 1 : 0) + " ms"; };
    juce::String t = u8 ("Enveloppe de volume. Attaque ") + ms (bases[0]) + u8 (", decay ") + ms (bases[1])
                     + (bases[1] >= bornes::envDMax ? u8 (" (son entier)") : juce::String()) + u8 (", maintien ")
                     + juce::String (juce::roundToInt (maintien * 100.0f)) + u8 (" %, release ") + ms (bases[2]) + ".";
    t << u8 ("\nGlisser un point : le déplacer. Le 2e point descend aussi : niveau de maintien (en bas = forme pointue).\n"
             "Clic droit glissé (ou Alt) : sa plage de hasard. Double-clic : valeurs par défaut.");
    setTooltip (t);
}

float VueEnveloppe::xDe (int p, float v) const
{
    // Trois zones : attaque (20 %), decay (40 %), release (40 %).
    const float w = static_cast<float> (getWidth()) - 8.0f;
    const float departs[3] = { 0.0f, 0.2f, 0.6f }, largeurs[3] = { 0.2f, 0.4f, 0.4f };
    return 4.0f + w * (departs[p] + largeurs[p] * plages[p].convertTo0to1 (juce::jlimit (plages[p].start, plages[p].end, v)));
}

void VueEnveloppe::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.0f, 4.0f);
    const float haut = r.getY() + 2.0f, bas = r.getBottom() - 2.0f;
    const float xA = xDe (0, bases[0]), xD = xDe (1, bases[1]), xR = xDe (2, bases[2]);

    // Plages de hasard : bandes verticales autour des points.
    auto bande = [&] (int p, float lo, float hi) {
        const float x0 = xDe (p, lo), x1 = xDe (p, hi);
        if (x1 - x0 > 1.0f)
        {
            g.setColour (teinte.withAlpha (0.18f));
            g.fillRect (juce::Rectangle<float> (x0, haut, x1 - x0, bas - haut));
        }
    };
    bande (0, bases[0] - hasards[0] * bornes::envAMax * 0.5f, bases[0] + hasards[0] * bornes::envAMax * 0.5f);
    bande (1, bases[1] * (1.0f - hasards[1]), bases[1] * (1.0f + hasards[1]));
    bande (2, bases[2] * (1.0f - hasards[2]), bases[2] * (1.0f + hasards[2]));

    // Attaque, decay vers le niveau de maintien, release.
    const float yS = bas - (bas - haut) * maintien;
    juce::Path p;
    p.startNewSubPath (4.0f, bas);
    p.lineTo (xA, haut);
    const float x0 = std::max (xA, xD);
    for (int i = 1; i <= 16; ++i)
    {
        const float t = static_cast<float> (i) / 16.0f;
        const float env = maintien + (1.0f - maintien) * std::exp (-4.6f * t) * (1.0f - t);
        p.lineTo (xA + (x0 - xA) * t, bas - (bas - haut) * env);
    }
    for (int i = 1; i <= 16; ++i)
    {
        const float t = static_cast<float> (i) / 16.0f;
        p.lineTo (x0 + (xR - x0) * t, yS + (bas - yS) * (1.0f - std::pow (1.0f - t, 3.0f)));
    }
    juce::Path plein (p);
    plein.lineTo (xR, bas);
    plein.closeSubPath();
    g.setColour (teinte.withAlpha (0.10f));
    g.fillPath (plein);
    g.setColour (teinte);
    g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (isMouseOverOrDragging())
    {
        const float xs[3] = { xA, x0, xR }, ys[3] = { haut, yS, bas };
        for (int i = 0; i < 3; ++i)
        {
            g.setColour (i == point ? c::text : teinte);
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ xs[i], ys[i] }));
        }
    }
}

void VueEnveloppe::mouseDown (const juce::MouseEvent& e)
{
    const float x = static_cast<float> (e.x);
    const float xs[3] = { xDe (0, bases[0]), std::max (xDe (0, bases[0]), xDe (1, bases[1])), xDe (2, bases[2]) };
    point = 0;
    for (int i = 1; i < 3; ++i)
        if (std::abs (xs[i] - x) <= std::abs (xs[point] - x))
            point = i;
    modeHasard = e.mods.isPopupMenu() || e.mods.isAltDown();
    departBase = plages[point].convertTo0to1 (juce::jlimit (plages[point].start, plages[point].end, bases[point]));
    departHasard = hasards[point];
    departMaintien = maintien;
    repaint();
}

void VueEnveloppe::mouseDrag (const juce::MouseEvent& e)
{
    if (point < 0)
        return;
    const float largeurs[3] = { 0.2f, 0.4f, 0.4f };
    const float zone = std::max (10.0f, (static_cast<float> (getWidth()) - 8.0f) * largeurs[point]);
    float dx = static_cast<float> (e.getDistanceFromDragStartX()) - static_cast<float> (e.getDistanceFromDragStartY());
    if (point == 1 && ! modeHasard)
    {
        // 2e point : gauche / droite = decay, haut / bas = niveau de maintien.
        dx = static_cast<float> (e.getDistanceFromDragStartX());
        const float h = std::max (8.0f, static_cast<float> (getHeight()) - 12.0f);
        const float s2 = juce::jlimit (0.0f, 1.0f, departMaintien - static_cast<float> (e.getDistanceFromDragStartY()) / h);
        if (std::abs (s2 - maintien) > 1.0e-6f)
        {
            maintien = s2;
            if (change)
                change (3, maintien, hasardMaintien);
        }
    }
    if (modeHasard)
        hasards[point] = juce::jlimit (0.0f, 1.0f, departHasard + dx / 120.0f);
    else
        bases[point] = plages[point].convertFrom0to1 (juce::jlimit (0.0f, 1.0f, departBase + dx / zone));
    if (change)
        change (point, bases[point], hasards[point]);
    majAide();
    repaint();
}

void VueEnveloppe::mouseUp (const juce::MouseEvent&)
{
    point = -1;
    repaint();
}

void VueEnveloppe::mouseDoubleClick (const juce::MouseEvent& e)
{
    const float defauts[3] = { 0.0f, bornes::envDMax, 60.0f };
    point = -1;
    for (int i = 0; i < 3; ++i)
    {
        if (e.mods.isAltDown() || e.mods.isPopupMenu())
            hasards[i] = 0.0f;
        else
            bases[i] = defauts[i];
        if (change)
            change (i, bases[i], hasards[i]);
    }
    if (e.mods.isAltDown() || e.mods.isPopupMenu())
        hasardMaintien = 0.0f;
    else
        maintien = 1.0f;
    if (change)
        change (3, maintien, hasardMaintien);
    majAide();
    repaint();
}

//==============================================================================
FiltreMini::FiltreMini()
{
    setTooltip (u8 ("Filtre du son : tire le nœud de gauche (coupe-bas) ou de droite (coupe-haut).\n"
                    "Clic droit glissé (ou Alt) sur un nœud : plage de hasard en octaves, tirée à chaque génération.\n"
                    "Double-clic : grand ouvert. Alt + double-clic : sans hasard."));
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor);
}

void FiltreMini::definir (const Plage& bas, const Plage& haut)
{
    if (enCours())
        return;
    p[0] = bas;
    p[1] = haut;
    repaint();
}

float FiltreMini::xDe (float hz) const
{
    return 4.0f + static_cast<float> (getWidth() - 8) * std::log (juce::jlimit (20.0f, 20000.0f, hz) / 20.0f) / std::log (1000.0f);
}

float FiltreMini::hzDe (float x) const
{
    return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, (x - 4.0f) / static_cast<float> (getWidth() - 8)));
}

int FiltreMini::noeudProche (float x) const
{
    const float lx = xDe (p[0].base), hx = xDe (p[1].base);
    const float dl = std::abs (x - lx), dh = std::abs (x - hx);
    if (std::min (dl, dh) > 14.0f)
        return x < (lx + hx) * 0.5f ? 0 : 1;
    if (std::abs (dl - dh) < 0.5f) // noeuds confondus : le cote de la souris decide
        return x < lx ? 0 : 1;
    return dl < dh ? 0 : 1;
}

void FiltreMini::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (c::background.withAlpha (0.75f));
    g.fillRoundedRectangle (b, 4.0f);
    const float top = 5.0f, bottom = b.getHeight() - 3.0f;

    // Plages de hasard : bandes translucides autour des noeuds.
    for (int n = 0; n < 2; ++n)
        if (p[n].alea > 0.0f)
        {
            const float x0 = xDe (p[n].base * std::exp2 (-p[n].alea)), x1 = xDe (p[n].base * std::exp2 (p[n].alea));
            g.setColour (teinte.withAlpha (0.16f));
            g.fillRect (juce::Rectangle<float> (x0, top, std::max (1.0f, x1 - x0), bottom - top));
        }

    // Courbe : coupe-bas et coupe-haut 12 dB/oct, ecrasee sur ~ 30 dB.
    juce::Path courbe;
    for (int x = 2; x <= getWidth() - 2; ++x)
    {
        const float f = hzDe (static_cast<float> (x));
        float db = 0.0f;
        if (p[0].base > 22.0f)
            db -= 10.0f * std::log10 (1.0f + std::pow (f / p[0].base, -4.0f));
        if (p[1].base < 19500.0f)
            db -= 10.0f * std::log10 (1.0f + std::pow (p[1].base / f, -4.0f));
        const float y = juce::jlimit (top, bottom, top + (-db / 30.0f) * (bottom - top));
        if (x == 2)
            courbe.startNewSubPath (static_cast<float> (x), y);
        else
            courbe.lineTo (static_cast<float> (x), y);
    }
    auto plein = courbe;
    plein.lineTo (static_cast<float> (getWidth()) - 2.0f, bottom);
    plein.lineTo (2.0f, bottom);
    plein.closeSubPath();
    g.setColour (teinte.withAlpha (0.12f));
    g.fillPath (plein);
    pf::look::traitLumineux (g, courbe, teinte, 1.3f);

    for (int n = 0; n < 2; ++n)
    {
        const float x = xDe (p[n].base);
        const bool on = survol == n || noeud == n;
        g.setColour (on ? teinte : c::background);
        g.fillEllipse (x - 4.0f, top - 2.0f, 8.0f, 8.0f);
        g.setColour (teinte);
        g.drawEllipse (x - 4.0f, top - 2.0f, 8.0f, 8.0f, 1.2f);
    }

    const int montre = noeud >= 0 ? noeud : survol;
    if (montre >= 0)
    {
        g.setFont (pf::look::body (9.5f));
        g.setColour (c::text);
        const float f = p[montre].base;
        juce::String t = (montre == 0 ? "LC " : "HC ") + (f >= 1000.0f ? nombre (f / 1000.0f, 1) + " kHz" : nombre (f, 0) + " Hz");
        if (modeHasard && noeud >= 0)
            t = u8 ("± ") + nombre (p[montre].alea, 2) + " oct";
        g.drawText (t, b.reduced (4.0f, 1.0f), montre == 0 ? juce::Justification::bottomRight : juce::Justification::bottomLeft);
    }
    g.setColour (survol >= 0 ? teinte.withAlpha (0.6f) : c::line);
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);
}

void FiltreMini::mouseMove (const juce::MouseEvent& e)
{
    survol = noeudProche (e.position.x);
    repaint();
}

void FiltreMini::mouseDown (const juce::MouseEvent& e)
{
    noeud = noeudProche (e.position.x);
    modeHasard = e.mods.isPopupMenu() || e.mods.isAltDown();
    departX = e.position.x;
    departHasard = p[noeud].alea;
    if (! modeHasard)
        mouseDrag (e);
}

void FiltreMini::mouseDrag (const juce::MouseEvent& e)
{
    if (noeud < 0)
        return;
    auto& q = p[noeud];
    if (modeHasard)
    {
        const float d = (static_cast<float> (-e.getDistanceFromDragStartY()) + std::abs (e.position.x - departX)) / 120.0f;
        q.alea = juce::jlimit (0.0f, bornes::coupureAleaMax, departHasard + d * bornes::coupureAleaMax * (e.mods.isShiftDown() ? 0.2f : 1.0f));
    }
    else
    {
        float hz = hzDe (e.position.x);
        hz = noeud == 0 ? std::min (hz, p[1].base) : std::max (hz, p[0].base);
        q.base = hz;
    }
    if (change)
        change (noeud, q.base, q.alea);
    repaint();
}

void FiltreMini::mouseUp (const juce::MouseEvent&)
{
    noeud = -1;
    modeHasard = false;
    repaint();
}

void FiltreMini::mouseDoubleClick (const juce::MouseEvent& e)
{
    for (int n = 0; n < 2; ++n)
    {
        if (e.mods.isAltDown())
            p[n].alea = 0.0f;
        else
            p[n].base = n == 0 ? 20.0f : 20000.0f;
        if (change)
            change (n, p[n].base, p[n].alea);
    }
    repaint();
}
} // namespace pf::ui
