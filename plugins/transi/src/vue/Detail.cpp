#include "Detail.h"
#include "Courbes.h"

namespace transi::vue
{
// ---------------------------------------------------------------- potard
Potard::Potard (Contexte& contexte, int u, int i)
    : ctx (contexte), uid (u), id (i), cadenas (Discret::Dessin::cadenas, "Cadenas", {}), vague (Discret::Dessin::vague, "Automation", {})
{
    valeur.setRange (0, 1);
    valeur.setTextBoxStyle (juce::Slider::TextBoxBelow, false, largeur, 16);
    valeur.setDoubleClickReturnValue (true, defautDe (id));
    valeur.textFromValueFunction = [this] (double y) { const auto* l = ctx.lane (uid); return l != nullptr ? ctx.texte (*l, id, (float) y) : juce::String(); };
    valeur.valueFromTextFunction = [this] (const juce::String& t) { return (double) normeDepuisTexte (id, t); };
    valeur.setWantsKeyboardFocus (false);
    valeur.onValueChange = [this] { ctx.p.modifier ([this] (Etat& x) { if (auto* l = x.lane (uid)) l->v[(size_t) id] = (float) valeur.getValue(); }); };
    valeur.onDragEnd = [this] { ctx.fini(); };
    cadenas.onClick = [this] { ctx.changerLane (uid, [this] (Lane& l) { l.verrous.flip ((size_t) id); }); };
    vague.couleur = couleurDe (id);
    vague.action = [this] (const juce::ModifierKeys& k)
    {
        if (k.isPopupMenu() || k.isCtrlDown() || k.isCommandDown())
            ctx.retirer (uid, id);
        else
            ctx.montrer (uid, id, true);
    };
    addAndMakeVisible (valeur);
    addAndMakeVisible (cadenas);
    addChildComponent (vague);
    vague.setVisible (automatisable (id)); // l'interieur du delai et de la reverb se regle sans courbe
    synchroniser();
}

void Potard::synchroniser()
{
    const auto* l = ctx.lane (uid);
    if (l == nullptr)
        return;
    const bool a = l->automatise (id);
    if (! valeur.isMouseButtonDown (true))
        valeur.setValue (l->v[(size_t) id], juce::dontSendNotification);
    valeur.updateText();
    valeur.setVisible (! a);
    const bool mort = sansEffet (*l, id);
    valeur.setEnabled (! mort);
    valeur.setTooltip (mort ? fr ("Drive : sans effet en mode Clean. Choisis Ladder ou Diode pour l'entendre.")
                            : transi::nomDe (id) + fr (". Glisser pour régler, double-clic : valeur par défaut. La valeur se tape au clavier."));
    cadenas.setToggleState (l->verrous[(size_t) id], juce::dontSendNotification);
    cadenas.setTooltip (transi::nomDe (id) + (l->verrous[(size_t) id] ? fr (" : verrouillé, aucun random n'y touche") : fr (" : protéger des randoms")));
    vague.setToggleState (a, juce::dontSendNotification);
    vague.setTooltip (a ? fr ("Montrer sa courbe. Ctrl + clic ou clic droit : supprimer l'automation") : fr ("Créer sa courbe"));
    setTooltip (a ? transi::nomDe (id) + (l->liens[(size_t) id].actif() ? fr (" suit une courbe maîtresse") : juce::String (" suit sa courbe")) + (mort ? fr (". Sans effet en mode Clean : choisis Ladder ou Diode.") : juce::String (". Clic : la montrer.")) : juce::String());
    repaint();
}

void Potard::resized()
{
    auto r = getLocalBounds();
    cadenas.setBounds (r.removeFromTop (13).withSizeKeepingCentre (26, 13));
    r.removeFromTop (12);
    vague.setBounds (r.removeFromBottom (17).withSizeKeepingCentre (30, 16));
    r.removeFromBottom (2);
    valeur.setBounds (r);
}

void Potard::paint (juce::Graphics& g)
{
    const auto* l = ctx.lane (uid);
    if (l == nullptr)
        return;
    g.setColour (c::dim);
    g.setFont (droz::ui::caps (8.0f));
    g.drawFittedText (droz::ui::upper (courtDe (id)), 0, 13, getWidth(), 12, juce::Justification::centred, 1, 0.75f);
    if (! l->automatise (id))
        return;
    const auto r = valeur.getBounds().withTrimmedBottom (16).toFloat().reduced (8);
    const float ray = juce::jmin (r.getWidth(), r.getHeight()) * .5f, k = juce::MathConstants<float>::pi;
    const auto o = r.getCentre();
    juce::Path arc, v;
    arc.addCentredArc (o.x, o.y, ray, ray, 0, -.8f * k, .8f * k, true);
    g.setColour (c::line);
    g.strokePath (arc, juce::PathStrokeType (m::stroke));
    v.startNewSubPath (o.x - 10, o.y + 3);
    v.cubicTo (o.x - 6, o.y - 9, o.x - 3, o.y - 7, o.x, o.y);
    v.cubicTo (o.x + 3, o.y + 7, o.x + 6, o.y + 9, o.x + 10, o.y - 3);
    g.setColour (couleurDe (id).withMultipliedAlpha (sansEffet (*l, id) ? .35f : 1.0f));
    g.strokePath (v, juce::PathStrokeType (m::stroke));
    g.setColour (c::text);
    g.setFont (droz::ui::body (12.0f));
    const auto& q = l->liens[(size_t) id];
    g.drawText (q.actif() ? "suit " + ctx.e().maitresses[(size_t) q.m].nom : juce::String ("courbe"), valeur.getBounds().removeFromBottom (16), juce::Justification::centred, false);
}
void Potard::mouseUp (const juce::MouseEvent& e)
{
    if (const auto* l = ctx.lane (uid); l != nullptr && l->automatise (id) && ! e.mods.isPopupMenu() && valeur.getBounds().contains (e.getPosition()))
        ctx.montrer (uid, id, false);
}

// ---------------------------------------------------------------- ecran
Ecran::Ecran (Contexte& contexte, int i, Quoi q) : ctx (contexte), uid (i), quoi (q)
{
    setTooltip (q == Quoi::sample ? fr ("Ton sample. Glisser : là où la lecture commence. Double-clic : depuis le début.")
                : q == Quoi::audio ? fr ("Le fichier entier. Glisser un bord : la part que joue le bloc. Double-clic : tout le fichier.")
                : q == Quoi::grain ? fr ("Glisser la tête : l'endroit du sample où les grains sont pris. Double-clic : valeur par défaut.")
                : q == Quoi::delai ? fr ("Les échos dans le temps") : fr ("EQ de la reverb : ce qui y entre. Glisser un bord ou la bande, Maj : plus fin, double-clic : valeur par défaut."));
}

float Ecran::part (double q) const { return (float) (ctx.lane (uid)->smp.envers ? 1.0 - q : q) * (float) getWidth(); }

Ecran::Prise Ecran::prendre (juce::Point<float> s) const
{
    const auto* l = ctx.lane (uid);
    if (l == nullptr || quoi == Quoi::delai || (quoi != Quoi::reverb && ctx.p.banque.son (l->smp.id) == nullptr))
        return Prise::rien;
    if (quoi == Quoi::grain)
        return Prise::tete;
    if (quoi == Quoi::sample)
        return Prise::depart;
    if (quoi == Quoi::audio)
        return std::abs (s.x - part (l->smp.depart)) <= std::abs (s.x - part (l->smp.fin)) ? Prise::depart : Prise::fin;
    const float a = xHz (vraie (r_lo, l->v[r_lo])), b = xHz (vraie (r_hi, l->v[r_hi]));
    if (juce::jmin (std::abs (s.x - a), std::abs (s.x - b)) < 9)
        return std::abs (s.x - a) < std::abs (s.x - b) ? Prise::bas : Prise::haut;
    return s.x > a && s.x < b ? Prise::bande : Prise::rien;
}

void Ecran::mouseMove (const juce::MouseEvent& e)
{
    const auto k = prendre (e.position);
    setMouseCursor (k == Prise::rien ? juce::MouseCursor::NormalCursor : k == Prise::bande ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::LeftRightResizeCursor);
}

void Ecran::mouseDown (const juce::MouseEvent& e)
{
    prise = e.mods.isPopupMenu() ? Prise::rien : prendre (e.position);
    bouge = false;
    if (prise == Prise::rien)
        return;
    ctx.perime();
    compte = ctx.compte();
    avant = *ctx.lane (uid);
    if (prise == Prise::tete && avant.liens[gr_pos].actif())
    {
        prise = Prise::rien;
        ctx.dire (fr ("La position suit la courbe ") + ctx.e().maitresses[(size_t) avant.liens[gr_pos].m].nom + fr (" : délie-la pour la bouger ici."));
    }
}

void Ecran::mouseDrag (const juce::MouseEvent& e)
{
    if (ctx.lane (uid) == nullptr || ctx.compte() != compte) // annule ou projet recharge pendant le geste
        prise = Prise::rien;
    if (prise == Prise::rien || (! bouge && std::abs (e.getDistanceFromDragStartX()) < 2))
        return;
    bouge = true;
    const float w = (float) juce::jmax (1, getWidth());
    const double q = juce::jlimit (0.0, 1.0, (double) e.position.x / w);
    ctx.p.modifier ([&] (Etat& x)
    {
        auto* l = x.lane (uid);
        if (l == nullptr)
            return;
        auto& s = l->smp;
        const double lu = s.envers ? 1.0 - q : q;
        switch (prise)
        {
            case Prise::tete:
                if (avant.courbes[gr_pos].empty())
                    l->v[gr_pos] = (float) q;
                else // la position est dessinee : toute la courbe suit la main
                {
                    const float p = pDe (x.centre, juce::jlimit (0.0, 1.0, u)), d = (float) q - lire (avant.courbes[gr_pos], p);
                    l->courbes[gr_pos] = avant.courbes[gr_pos];
                    for (auto& o : l->courbes[gr_pos])
                        o.y = juce::jlimit (0.0f, 1.0f, o.y + d);
                    l->tirees[gr_pos].clear();
                }
                break;
            case Prise::depart: s.depart = juce::jlimit (0.0, quoi == Quoi::audio ? juce::jmax (0.0, s.fin - .002) : .995, lu); break;
            case Prise::fin: s.fin = juce::jlimit (juce::jmin (1.0, s.depart + .002), 1.0, lu); break;
            case Prise::bas: case Prise::haut: case Prise::bande:
            {
                const float k = std::pow (1000.0f, (float) e.getDistanceFromDragStartX() * (e.mods.isShiftDown() ? .2f : 1.0f) / eq().getWidth());
                const float lo = vraie (r_lo, avant.v[r_lo]), hi = vraie (r_hi, avant.v[r_hi]);
                constexpr float ecart = 1.25f; // comme dans CCB Rack
                if (prise != Prise::haut)
                    l->v[r_lo] = norme (r_lo, prise == Prise::bas ? juce::jmin (lo * k, hi / ecart) : lo * k);
                if (prise != Prise::bas)
                    l->v[r_hi] = norme (r_hi, prise == Prise::haut ? juce::jmax (hi * k, lo * ecart) : hi * k);
                break;
            }
            case Prise::rien: break;
        }
    });
    if (auto* d = findParentComponentOfClass<Detail>())
        d->synchroniser();
    repaint();
}

void Ecran::mouseUp (const juce::MouseEvent&)
{
    if (std::exchange (prise, Prise::rien) != Prise::rien && std::exchange (bouge, false) && ctx.compte() == compte)
        ctx.fini();
}

void Ecran::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto k = prendre (e.position);
    prise = Prise::rien;
    if (k == Prise::rien)
        return;
    ctx.changerLane (uid, [&] (Lane& l)
    {
        if (k == Prise::tete && ! l.automatise (gr_pos))
            l.v[gr_pos] = defautDe (gr_pos);
        if (k == Prise::depart || k == Prise::fin)
        {
            l.smp.depart = 0;
            l.smp.fin = 1;
        }
        if (k == Prise::bas || k == Prise::bande)
            l.v[r_lo] = defautDe (r_lo);
        if (k == Prise::haut || k == Prise::bande)
            l.v[r_hi] = defautDe (r_hi);
    });
}
float Ecran::val (int id) const
{
    const auto& l = *ctx.lane (uid);
    return vraie (id, valeur (ctx.e(), l, id, pDe (ctx.e().centre, juce::jlimit (0.0, 1.0, u)), l.v[(size_t) id]));
}
void Ecran::paint (juce::Graphics& g)
{
    g.setColour (c::background);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), m::corner);
    if (ctx.lane (uid) == nullptr)
        return;
    u = teteDe (ctx.p);
    if (u < 0) // au repos : la ou est posee la tete de lecture, sinon juste avant la bascule
        u = ctx.vue.debut > 0 ? ctx.vue.debut : ctx.e().centre * .98;
    g.setFont (droz::ui::body (11.0f));
    if (quoi == Quoi::delai)
        peindreDelai (g);
    else if (quoi == Quoi::reverb)
        peindreReverb (g);
    else
        peindreSample (g);
}

void Ecran::peindreSample (juce::Graphics& g)
{
    const auto& l = *ctx.lane (uid);
    const float w = (float) getWidth(), h = (float) getHeight(), my = h * .5f;
    const auto s = ctx.p.banque.son (l.smp.id);
    if (s == nullptr)
    {
        g.setColour (c::dim);
        g.drawText (fr ("Son introuvable : choisis-en un, ou dépose un fichier sur la lane."), getLocalBounds().reduced (10), juce::Justification::centred, true);
        return;
    }
    const bool gr = quoi == Quoi::grain;
    const Releve* rel = nullptr;
    const auto r = ctx.p.atelier.dernier();
    if (r != nullptr)
        if (const auto it = r->lanes.find (uid); it != r->lanes.end())
            rel = &it->second->releve;
    float te = gr ? val (gr_pos) / 100.0f : -1.0f;
    if (! gr && rel != nullptr)
        if (const auto i = (size_t) (u * r->duree / r->pasReleve); i < rel->lecture.size())
            te = rel->lecture[i];
    const auto coul = gr ? c::accent : couleurDe (Famille::source);
    for (float x = 0; x < w; x += 2)
    {
        const float a = juce::jmax (.5f, s->cretes[(size_t) juce::jlimit (0, (int) s->cretes.size() - 1, (int) (x / w * (float) s->cretes.size()))] * my * .82f), d = te < 0 ? 1.0f : x / w - te;
        g.setColour (coul.withMultipliedAlpha (gr ? .2f + .4f * std::exp (-d * d * 144) : .65f));
        g.fillRect (x, my - a, 1.4f, a * 2);
    }
    if (gr)
    {
        const float sp = val (gr_spray) / 200.0f;
        g.setColour (c::accent.withMultipliedAlpha (.1f));
        g.fillRect ((te - sp) * w, 0.0f, sp * 2 * w, h);
        if (rel != nullptr)
        {
            const float t = (float) (u * r->duree);
            // les grains vivants : nes avant t, pas encore finis (ils sont ranges par naissance, 1 s au plus)
            const auto& gn = rel->grains;
            auto it = std::upper_bound (gn.begin(), gn.end(), t, [] (float v, const Grains::Naissance& n) { return v < n.t; });
            while (it != gn.begin())
            {
                --it;
                if (it->t < t - 1.01f)
                    break;
                const float age = t - it->t;
                if (age >= it->duree)
                    continue;
                const float e = .5f - .5f * std::cos (juce::MathConstants<float>::twoPi * age / it->duree), x = (it->x + it->vitesse * age) * w, y = my + it->pan * h * .3f, R = juce::jlimit (10.0f, 40.0f, it->duree * 70);
                for (int k = 3; k >= 1; --k) // lueur en trois disques : pas de degrade dans l'habillage
                {
                    g.setColour (c::accent.withMultipliedAlpha (.16f * e));
                    const float q = R * (float) k / 3.0f;
                    g.fillEllipse (x - q, y - q, 2 * q, 2 * q);
                }
                g.setColour (c::text.withMultipliedAlpha (.9f * e));
                g.fillEllipse (x - 1.6f, y - 1.6f, 3.2f, 3.2f);
            }
        }
    }
    if (! gr) // ce qui n'est pas lu s'assombrit
    {
        const float a = part (l.smp.depart), b = part (quoi == Quoi::audio ? l.smp.fin : 1.0), g0 = juce::jmin (a, b), d0 = juce::jmax (a, b);
        g.setColour (c::background.withMultipliedAlpha (.7f));
        g.fillRect (0.0f, 0.0f, g0, h);
        g.fillRect (d0, 0.0f, w - d0, h);
        auto poignee = [&] (float x, float sens)
        {
            x = juce::jlimit (0.0f, w - 2, x - 1);
            g.setColour (c::accent);
            g.fillRect (x, 0.0f, 2.0f, h);
            juce::Path t;
            t.addTriangle (x + 1, h, x + 1, h - 12, x + 1 + 9 * sens, h);
            g.fillPath (t);
        };
        const float sens = l.smp.envers ? -1.0f : 1.0f;
        poignee (a, sens);
        if (quoi == Quoi::audio)
            poignee (b, -sens);
    }
    if (te >= 0)
    {
        g.setColour (c::text);
        g.fillRect (juce::jlimit (0.0f, w - (gr ? 2.0f : 1.0f), te * w), 0.0f, gr ? 2.0f : 1.0f, h);
    }
    g.setColour (c::dim);
    g.drawText (s->nom, getLocalBounds().reduced (8, 4).removeFromTop (12), juce::Justification::centredLeft, true);
}

void Ecran::peindreDelai (juce::Graphics& g)
{
    const auto& l = *ctx.lane (uid);
    const float w = (float) getWidth(), h = (float) getHeight(), my = h * .5f;
    const bool sync = l.ch[chDelaiSync] == 1;
    float ms = val (dl_time);
    if (sync)
        ms = (float) ccb::DelayProcessor::divisionMs (ccb::DelayProcessor::nearestDivision (ms, ctx.p.bpm()), ctx.p.bpm());
    const float fb = val (dl_fb) / 100, of = 1 + val (dl_off) / 100, age = val (dl_age), tot = juce::jmax (1200.0f, ms * 8);
    const int mode = l.ch[chDelai];
    auto X = [&] (float q) { return 10 + q / tot * (w - 20); };
    g.setColour (c::line);
    g.fillRect (0.0f, my, w, 1.0f);
    g.setColour (c::text);
    g.fillRect (10.0f, my - 44, 2.0f, 88.0f);
    for (int n = 1; n < 60; ++n)
    {
        const float a = 44 * std::pow (fb, (float) (n - 1)), x = ms * (float) n;
        if (a < 1 || x * .5f > tot)
            break;
        g.setColour (couleurDe (Famille::delai).withMultipliedAlpha (juce::jlimit (.3f, 1.0f, 1 - (float) n * age / 1400)));
        const bool gauche = mode != 1 || (n % 2 == 1) == (l.ch[chPingPong] == 0), droite = mode != 1 || ! gauche;
        if (gauche && X (x) < w)
            g.fillRect (X (x), my - a, 3.0f, a);
        if (const float xd = X (x * (mode == 1 ? 1 : of)); droite && xd < w)
            g.fillRect (xd, my, 3.0f, a);
    }
    g.setColour (c::dim);
    g.drawText (mode == 2 ? "M" : "G", 3, 3, 12, 12, juce::Justification::centredLeft, false);
    g.drawText (mode == 2 ? "S" : "D", 3, getHeight() - 15, 12, 12, juce::Justification::centredLeft, false);
    g.drawText ((sync ? ctx.texte (l, dl_time, norme (dl_time, val (dl_time))) + "   " : juce::String()) + juce::String (juce::roundToInt (ms)) + " ms", getLocalBounds().reduced (8, 4).removeFromTop (12), juce::Justification::centredRight, false);
}

/** L'EQ de la reverb (Focus), comme dans CCB Rack : la bande eclairee est ce qui entre dans la reverb. */
void Ecran::peindreReverb (juce::Graphics& g)
{
    const auto& l = *ctx.lane (uid);
    const auto r = eq();
    const float lo = vraie (r_lo, l.v[r_lo]), hi = vraie (r_hi, l.v[r_hi]);
    auto Y = [&r] (float dB) { return r.getY() + juce::jlimit (0.0f, 1.0f, (3.0f - dB) / 39.0f) * r.getHeight(); };
    for (float f : { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f })
    {
        const float x = xHz (f);
        g.setColour (c::line.withMultipliedAlpha (.6f));
        g.fillRect (x, r.getY(), 1.0f, r.getHeight());
        g.setColour (c::dim);
        if (f < 15000)
            g.drawText (f >= 1000 ? juce::String ((int) (f / 1000)) + "k" : juce::String ((int) f), juce::Rectangle<float> (x - 15, r.getBottom() + 2, 30, 13), juce::Justification::centred, false);
    }
    for (float d : { 0.0f, -12.0f, -24.0f })
    {
        g.setColour (c::line.withMultipliedAlpha (d > -1 ? .9f : .4f));
        g.fillRect (r.getX(), Y (d), r.getWidth(), 1.0f);
    }
    const auto coul = couleurDe (Famille::reverb).withMultipliedAlpha (l.fx[fxReverb] ? 1.0f : .45f);
    juce::Path t;
    for (float x = r.getX(); x <= r.getRight(); x += 2)
    {
        const float y = Y (ccb::ReverbProcessor::focusResponseDb (hzEn (x), lo, hi));
        x <= r.getX() ? t.startNewSubPath (x, y) : t.lineTo (x, y);
    }
    auto plein = t;
    plein.lineTo (t.getCurrentPosition().x, r.getBottom());
    plein.lineTo (r.getBottomLeft());
    plein.closeSubPath();
    g.setColour (coul.withMultipliedAlpha (.25f));
    g.fillPath (plein);
    g.setColour (coul);
    g.strokePath (t, juce::PathStrokeType (1.8f));
    for (const float f : { lo, hi })
    {
        const auto p = juce::Rectangle<float> (11, 11).withCentre ({ xHz (f), Y (ccb::ReverbProcessor::focusResponseDb (f, lo, hi)) });
        g.setColour (coul.withMultipliedAlpha (.35f));
        g.fillRect (p.getCentreX() - .5f, r.getY(), 1.0f, r.getHeight());
        g.setColour (c::background);
        g.fillEllipse (p);
        g.setColour (c::text);
        g.drawEllipse (p, 1.6f);
    }
    g.setColour (c::text);
    g.drawText (texteDe (r_lo, l.v[r_lo]) + fr ("  à  ") + texteDe (r_hi, l.v[r_hi]), getLocalBounds().reduced (8, 3).removeFromTop (13), juce::Justification::centredRight, false);
    g.setColour (c::dim);
    g.drawText ("EQ", getLocalBounds().reduced (8, 3).removeFromTop (13), juce::Justification::centredLeft, false);
}

// ---------------------------------------------------------------- carte
void Carte::tete (std::unique_ptr<juce::Component> x, int l, bool avantTitre)
{
    addAndMakeVisible (*x);
    (avantTitre ? avant : apres).push_back ({ std::move (x), l, 22 });
}
void Carte::corps (std::unique_ptr<juce::Component> x, int l, int h)
{
    addAndMakeVisible (*x);
    dedans.push_back ({ std::move (x), l, h });
}
int Carte::largeurTitre() const { return largeurTexte (droz::ui::caps (9.0f), droz::ui::upper (nom)) + 6; }
int Carte::largeur() const
{
    int t = 18 + largeurTitre() + (fx >= 0 ? 14 : 0), b = 18;
    for (auto& q : avant)
        t += q.l + 4;
    for (auto& q : apres)
        t += q.l + 4;
    for (auto& q : dedans)
        b += q.l;
    return juce::jmax (t, b);
}
juce::Rectangle<int> Carte::zoneTitre() const
{
    int x = 9 + (fx >= 0 ? 14 : 0);
    for (auto& q : avant)
        x += q.l + 4;
    return { x, 6, largeurTitre(), 22 };
}
void Carte::resized()
{
    int x = 9 + (fx >= 0 ? 14 : 0);
    for (auto& q : avant)
    {
        q.x->setBounds (x, 6, q.l, 22);
        x += q.l + 4;
    }
    x += largeurTitre();
    for (auto& q : apres)
    {
        q.x->setBounds (x, 6, q.l, 22);
        x += q.l + 4;
    }
    x = 9;
    for (auto& q : dedans)
    {
        q.x->setBounds (x, 30 + (Potard::hauteur - q.h) / 2, q.l, q.h);
        q.x->setAlpha (eteinte ? .4f : 1.0f);
        x += q.l;
    }
}
void Carte::paint (juce::Graphics& g)
{
    g.setColour (portee ? c::line : c::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), m::corner);
    if (fx >= 0)
    {
        g.setColour (c::dim);
        for (int i = 0; i < 2; ++i)
            for (int j = 0; j < 3; ++j)
                g.fillEllipse (10.0f + 4 * (float) i, 12.0f + 4 * (float) j, 2.0f, 2.0f);
    }
    const auto t = zoneTitre();
    g.setColour (ouvrir != nullptr ? c::text : c::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (droz::ui::upper (nom), t, juce::Justification::centredLeft, false);
    if (ouvrir != nullptr)
        g.fillRect (t.getX(), t.getBottom() - 5, t.getWidth() - 7, 1);
}
void Carte::mouseDown (const juce::MouseEvent& e)
{
    setMouseCursor (fx >= 0 && e.y < 28 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}
void Carte::mouseDrag (const juce::MouseEvent& e)
{
    if (fx < 0 || glisser == nullptr || e.getMouseDownY() > 28 || (! portee && std::abs (e.getDistanceFromDragStartX()) < 5))
        return;
    portee = true;
    glisser (*this, e, false);
}
void Carte::mouseUp (const juce::MouseEvent& e)
{
    setMouseCursor (juce::MouseCursor::NormalCursor);
    if (std::exchange (portee, false))
        return glisser (*this, e, true);
    if (ouvrir != nullptr && ! e.mods.isPopupMenu() && zoneTitre().contains (e.getPosition()))
        ouvrir();
}

// ---------------------------------------------------------------- panneau
Detail::Detail (Contexte& contexte) : ctx (contexte)
{
    vue.setViewedComponent (&contenu, false);
    vue.setScrollBarThickness (8);
    addAndMakeVisible (vue);
}

std::unique_ptr<juce::ComboBox> Detail::liste (int uid, const juce::StringArray& noms, int v, const juce::String& bulle, std::function<void (Lane&, int)> f)
{
    auto b = std::make_unique<juce::ComboBox>();
    for (int i = 0; i < noms.size(); ++i)
        b->addItem (noms[i], i + 1);
    b->setSelectedId (v + 1, juce::dontSendNotification);
    b->setTooltip (bulle);
    b->setWantsKeyboardFocus (false);
    b->onChange = [this, uid, f, q = b.get()]
    {
        if (const int k = q->getSelectedId() - 1; k >= 0)
            ctx.changerLane (uid, [&] (Lane& l) { f (l, k); });
    };
    return b;
}
std::unique_ptr<juce::Component> Detail::bouton (const juce::String& t, const juce::String& bulle, bool on, std::function<void()> f)
{
    auto b = std::make_unique<Bouton> (t);
    b->setTooltip (bulle);
    b->setToggleState (on, juce::dontSendNotification);
    b->setWantsKeyboardFocus (false);
    b->onClick = std::move (f);
    return b;
}
void Detail::segments (Carte& q, int choix, const juce::String& bulle)
{
    const auto& noms = nomsChoix (choix);
    for (int i = 0; i < noms.size(); ++i)
        q.tete (bouton (noms[i], bulle, ctx.lane (rang)->ch[(size_t) choix] == i, [this, choix, i] { ctx.changerLane (rang, [=] (Lane& l) { l.ch[(size_t) choix] = i; }); }), largeurBouton (noms[i]) - 4);
}
std::unique_ptr<juce::Component> Detail::cadenasChoix (int choix, const juce::String& nom)
{
    const bool on = ctx.lane (rang)->verrousChoix[(size_t) choix];
    auto b = std::make_unique<Discret> (Discret::Dessin::cadenas, "Cadenas", nom + (on ? fr (" : verrouillé, aucun random n'y touche") : fr (" : protéger des randoms")));
    b->setToggleState (on, juce::dontSendNotification);
    b->onClick = [this, choix] { ctx.changerLane (rang, [choix] (Lane& l) { l.verrousChoix.flip ((size_t) choix); }); };
    return b;
}
std::unique_ptr<juce::Component> Detail::de (Module q)
{
    auto b = std::make_unique<BoutonDe>();
    b->setTooltip (fr ("Un autre son dans ce module ; ses réglages bougent selon la jauge"));
    b->setEnabled (! ctx.lane (rang)->verrou);
    b->setWantsKeyboardFocus (false);
    b->onClick = [this, q]
    {
        if (ctx.lane (rang) == nullptr)
            return;
        if (! moduleSonne (*ctx.lane (rang), q))
            return ctx.dire (fr ("Ce module est à zéro : monte son niveau pour l'entendre changer."));
        ctx.oublierPoints();
        ctx.changer ([&] (Etat& x) { x = varierModule (x, rang, q, (float) ctx.dose(), ctx.graine(), ctx.p.banque.tous()); });
    };
    return b;
}
Carte& Detail::carte (const juce::String& nom, const std::vector<int>& ids)
{
    auto q = std::make_unique<Carte> (nom);
    for (int i : ids)
    {
        auto z = std::make_unique<Potard> (ctx, rang, i);
        potards.push_back (z.get());
        q->corps (std::move (z), Potard::largeur);
    }
    auto& r = *q;
    contenu.addAndMakeVisible (r);
    cartes.push_back (std::move (q));
    return r;
}

void Detail::source (const Lane& l)
{
    carte ("Lane", l.type == Type::audio ? std::vector<int> { vol, pitch, au_hz, pan, out } : std::vector<int> { vol, pitch, pan, out });
    if (l.type == Type::synth)
    {
        auto& o = carte ("Wavetable", { wt_lvl, wt_pos, wt_str, wt_shift });
        o.tete (liste (rang, nomsChoix (chTable), l.ch[chTable], "Table d'onde", [] (Lane& x, int k) { x.ch[chTable] = k; }), 112);
        o.tete (cadenasChoix (chTable, "Table"), 16);
        static const juce::StringArray notes = []
        {
            juce::StringArray n;
            const char* d[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            for (int i = 12; i <= 96; ++i)
                n.add (d[i % 12] + juce::String (i / 12 - 2));
            return n;
        }();
        o.tete (liste (rang, notes, juce::jlimit (0, 84, l.ch[chNote] - 12), "Note de base", [] (Lane& x, int k) { x.ch[chNote] = k + 12; }), 60);
        o.tete (de (Module::onde), 24);
        auto& u = carte ("Unisson", { wt_det, wt_bld, wt_spr });
        juce::StringArray voix;
        for (int i = 1; i <= 16; ++i)
            voix.add (juce::String (i) + " voix");
        u.tete (liste (rang, voix, l.ch[chUni] - 1, "Nombre de voix", [] (Lane& x, int k) { x.ch[chUni] = k + 1; }), 78);
        u.tete (cadenasChoix (chUni, "Voix"), 16);
        u.tete (de (Module::unisson), 24);
        auto& n = carte ("Noise", { nz_lvl, nz_tone });
        n.tete (liste (rang, nomsChoix (chNoise), l.ch[chNoise], "Type de bruit", [] (Lane& x, int k) { x.ch[chNoise] = k; }), 82);
        n.tete (cadenasChoix (chNoise, "Type de bruit"), 16);
        n.tete (de (Module::noise), 24);
    }
    else
    {
        const bool gr = l.type == Type::grain, au = l.type == Type::audio;
        auto ec = std::make_unique<Ecran> (ctx, rang, gr ? Ecran::Quoi::grain : au ? Ecran::Quoi::audio : Ecran::Quoi::sample);
        ecran = ec.get();
        contenu.addAndMakeVisible (*ec);
        cartes.push_back (std::move (ec));
        auto& q = gr ? carte ("Granulaire", { gr_pos, gr_size, gr_dens, gr_spray, gr_rev, gr_wide }) : au ? carte ("Audio", { au_gain }) : carte ("Sample", { sm_scan });
        auto b = std::make_unique<juce::ComboBox>();
        const auto ids = ctx.p.banque.tous();
        juce::String fam;
        for (const auto& s : Banque::usine())
        {
            if (s.famille != fam)
                b->addSectionHeading (fam = s.famille);
            b->addItem (s.nom, ids.indexOf (s.id) + 1);
        }
        if (const auto charges = ctx.p.banque.charges(); ! charges.empty())
        {
            b->addSectionHeading (fr ("Chargés"));
            for (const auto& s : charges)
                b->addItem (s.nom, ids.indexOf (s.id) + 1);
        }
        b->setSelectedId (ids.indexOf (l.smp.id) + 1, juce::dontSendNotification);
        b->setTextWhenNothingSelected (fr ("À recharger"));
        b->setTooltip ("Son de la lane");
        b->setWantsKeyboardFocus (false);
        b->onChange = [this, ids, z = b.get()] { if (const int k = z->getSelectedId() - 1; k >= 0) ctx.changerLane (rang, [&] (Lane& x) { x.smp.id = ids[k]; }); };
        q.tete (std::move (b), 150);
        q.tete (bouton ("Charger", fr ("Choisir un fichier audio. On peut aussi le déposer sur la lane."), false, [this] { ctx.chargerSon (rang); }), largeurBouton ("Charger"));
        if (! au) // aucun random ne touche au sample d'une lane audio
        {
            q.tete (cadenasChoix (vSample, "Son"), 16);
            q.tete (de (gr ? Module::grain : Module::sample), 24);
        }
        if (! gr)
        {
            auto grille = std::make_unique<Carte> (juce::String());
            struct Grille final : juce::Component
            {
                std::vector<std::unique_ptr<juce::Component>> b;
                void resized() override
                {
                    for (int i = 0; i < (int) b.size(); ++i)
                        b[(size_t) i]->setBounds (8 + (i % 3) * 84, 12 + (i / 3) * 30, 80, 24);
                }
            };
            auto z = std::make_unique<Grille>();
            auto ajoute = [&] (const char* t, const char* bulle, bool on, std::function<void (RefSample&)> f)
            {
                z->b.push_back (bouton (fr (t), fr (bulle), on, [this, f] { ctx.changerLane (rang, [&] (Lane& x) { f (x.smp); }); }));
                z->addAndMakeVisible (*z->b.back());
            };
            if (au)
            {
                ajoute ("Boucle", "Répéter le morceau. Tirer le bord droit du bloc ajoute des tours.", l.smp.boucle, [] (RefSample& s) { bouclerBloc (s, ! s.boucle); });
                ajoute ("Envers", "Le même morceau à l'envers, à la même place", l.smp.envers, [] (RefSample& s) { retournerBloc (s); });
                ajoute ("Sans fondu", "Enlever les deux fondus", false, [] (RefSample& s) { s.fondus = { 0, 0 }; });
                ajoute ("Entier", "Reprendre tout le fichier", false, [] (RefSample& s) { bouclerBloc (s, false); s.depart = 0; s.fin = 1; });
                for (const bool couper : { true, false })
                {
                    z->b.push_back (bouton (couper ? "Couper" : "Dupliquer", couper ? fr ("Couper à la tête de lecture : la suite va dans une nouvelle lane (Ctrl + E)") : fr ("Répéter juste après, dans une nouvelle lane (Ctrl + D)"), false,
                                            [this, couper] { if (couper) ctx.couper (rang, ctx.vue.debut); else ctx.dupliquerSuite (rang); }));
                    z->addAndMakeVisible (*z->b.back());
                }
            }
            else
            {
                ajoute ("Fit", "Étire le sample sur toute la transition", l.smp.fit == 1, [] (RefSample& s) { s.fit = s.fit == 1 ? 0 : 1; });
                ajoute ("Fit 1/2", "Étire le sample du début à la ligne centrale", l.smp.fit == 2, [] (RefSample& s) { s.fit = s.fit == 2 ? 0 : 2; });
                ajoute ("Boucle", "Répéter le sample", l.smp.boucle, [] (RefSample& s) { s.boucle = ! s.boucle; });
                ajoute ("Envers", "Lecture à l'envers", l.smp.envers, [] (RefSample& s) { s.envers = ! s.envers; });
                ajoute ("Tape", "Ralentir fait descendre la hauteur, comme une bande", l.smp.tape, [] (RefSample& s) { s.tape = ! s.tape; });
            }
            q.corps (std::move (z), 262, 78);
        }
    }
    carte ("Passage (Doppler)", { passage, pass_w });
}

void Detail::mouvement (const Lane& l)
{
    for (int j = 0; j < 2; ++j)
    {
        const auto& f = l.lfo[(size_t) j];
        auto& q = carte ("LFO " + juce::String (j + 1), j == 0 ? std::vector<int> { l1_spd, l1_amt } : std::vector<int> { l2_spd, l2_amt });
        q.eteinte = ! f.on;
        auto b = std::make_unique<Discret> (Discret::Dessin::pastille, "Allumer", fr ("Allumer ou éteindre"));
        b->setToggleState (f.on, juce::dontSendNotification);
        b->onClick = [this, j] { ctx.changerLane (rang, [j] (Lane& x) { x.lfo[(size_t) j].on = ! x.lfo[(size_t) j].on; }); };
        q.tete (std::move (b), 16, true);
        q.tete (liste (rang, nomsFormes(), f.forme, "Forme", [j] (Lane& x, int k) { x.lfo[(size_t) j].forme = k; }), 92);
        q.tete (cadenasChoix (j == 0 ? vForme1 : vForme2, "Forme"), 16);
        std::vector<int> ids;
        juce::StringArray noms;
        int ici = 0;
        for (int i : reglagesDe (l.type))
            if (reglage (i).famille != Famille::lfo && i != pass_w && automatisable (i))
            {
                if (i == f.cible)
                    ici = (int) ids.size();
                ids.push_back (i);
                noms.add (nomDe (reglage (i).famille) + " : " + transi::nomDe (i));
            }
        q.tete (liste (rang, noms, ici, "Ce que le LFO fait bouger", [j, ids] (Lane& x, int k) { x.lfo[(size_t) j].cible = ids[(size_t) k]; }), 210);
    }
    if (l.type != Type::master)
        carte ("Passage (Doppler)", { passage, pass_w });
}

void Detail::effets (const Lane& l)
{
    if (l.type == Type::master)
        carte (fr ("Entrée (fixe)"), { m_in });
    for (int f : l.ordre)
    {
        const auto& i = infoFx (f);
        auto& q = carte (fr (i.nom), i.carte);
        q.fx = f;
        q.eteinte = ! l.fx[(size_t) f];
        q.glisser = [this] (Carte& x, const juce::MouseEvent& e, bool fini) { glisserFx (x, e, fini); };
        auto b = std::make_unique<Discret> (Discret::Dessin::pastille, "Allumer", fr ("Allumer ou éteindre. Le cadre se glisse par son titre pour changer l'ordre."));
        b->setToggleState (l.fx[(size_t) f], juce::dontSendNotification);
        b->onClick = [this, f] { ctx.changerLane (rang, [f] (Lane& x) { x.fx[(size_t) f] = ! x.fx[(size_t) f]; }); };
        q.tete (std::move (b), 16, true);
        if (f == fxDelai || f == fxReverb)
            q.ouvrir = [this, f] { ctx.vue.module = f; ctx.vue.onglet = 1; ctx.suite(); };
        if (i.mode >= 0)
        {
            q.tete (liste (rang, nomsChoix (i.mode), l.ch[(size_t) i.mode], "Mode", [k = i.mode] (Lane& x, int v) { x.ch[(size_t) k] = v; }), f == fxDelai ? 96 : 84);
            if (f != fxFiltre)
                q.tete (cadenasChoix (i.mode, "Mode"), 16);
        }
    }
}

void Detail::module (const Lane& l, int f)
{
    auto ec = std::make_unique<Ecran> (ctx, rang, f == fxDelai ? Ecran::Quoi::delai : Ecran::Quoi::reverb);
    ecran = ec.get();
    contenu.addAndMakeVisible (*ec);
    cartes.push_back (std::move (ec));
    if (f == fxDelai)
    {
        auto& a = carte (fr ("Échos"), { dl_time, dl_fb, dl_mix });
        segments (a, chDelai, "Routage gauche et droite");
        a.tete (cadenasChoix (chDelai, "Mode"), 16);
        segments (carte ("Bande", { dl_tone, dl_age }), chDelaiTemps, fr ("Changement de temps : la hauteur glisse (Tape) ou fondu propre (Jump)"));
        segments (carte ("Temps", { dl_off }), chDelaiSync, fr ("Temps libre ou calé sur le tempo"));
        auto& s = carte (fr ("Stéréo"), { l.ch[chDelai] == 2 ? dl_foc : dl_wid });
        if (l.ch[chDelai] == 1)
            segments (s, chPingPong, fr ("Côté du premier écho"));
        carte ("Dynamique", { dl_duck });
        return;
    }
    segments (carte ("Espace", { r_dec, r_size, r_pre, r_diff, r_er }), chPreSync, fr ("Pre-delay libre ou calé sur le tempo"));
    auto& t = carte (fr ("Tonalité"), { r_lo, r_hi, r_damp, r_bass });
    segments (t, chReverb, fr ("Caractère"));
    t.tete (cadenasChoix (chReverb, fr ("Caractère")), 16);
    carte ("Mouvement", { r_mod, r_rate, r_wid });
    carte ("Dynamique", { r_duck, r_drel, r_frz });
    carte ("Sortie", { r_mix });
}

void Detail::construire()
{
    const auto pos = vue.getViewPosition();
    onglets.clear();
    largeurs.clear();
    potards.clear();
    ecran = nullptr;
    cartes.clear();
    rang = ctx.vue.rang;
    titre = ctx.nom (rang);
    aide = {};
    auto onglet = [this] (std::unique_ptr<juce::Component> b, int lg)
    {
        addAndMakeVisible (*b);
        onglets.push_back (std::move (b));
        largeurs.push_back (lg);
    };
    const auto* l = ctx.lane (rang);
    int nouvelleCle = rang * 100;
    if (l == nullptr)
        aide = fr ("Une seule courbe à dessiner, plusieurs réglages qui la suivent. Chaque réglage lié garde son minimum, son maximum et son sens : règle-les dans sa lane, à côté de son nom.");
    else
    {
        const bool ma = l->type == Type::master;
        const int o = ma ? juce::jmax (1, ctx.vue.onglet) : ctx.vue.onglet; // le master n'a pas de source
        const juce::StringArray noms { "Source", "Effets", "Mouvement" };
        const juce::StringArray infos { fr ("D'où vient le son, et ses réglages de base"), fr ("La chaîne d'effets, dans l'ordre"), ma ? fr ("Deux LFO") : fr ("Deux LFO et le Passage") };
        for (int i = 0; i < 3; ++i)
            if (! ma || i > 0)
                onglet (bouton (noms[i], infos[i], i == o, [this, i] { ctx.vue.onglet = i; ctx.vue.module = -1; ctx.suite(); }), largeurBouton (noms[i]));
        const int f = o == 1 && (ctx.vue.module == fxDelai || ctx.vue.module == fxReverb) ? ctx.vue.module : -1;
        nouvelleCle += o * 10 + f;
        if (f >= 0)
        {
            onglet (bouton (fr ("Tous les effets"), fr ("Revenir à la chaîne d'effets"), false, [this] { ctx.vue.module = -1; ctx.suite(); }), largeurBouton ("Tous les effets"));
            const auto t = fr (infoFx (f).nom) + (l->fx[(size_t) f] ? fr (" allumé") : fr (" éteint")) + (f == fxReverb ? "e" : "");
            onglet (bouton (t, fr ("Allumer ou éteindre"), l->fx[(size_t) f], [this, f] { ctx.changerLane (rang, [f] (Lane& x) { x.fx[(size_t) f] = ! x.fx[(size_t) f]; }); }), largeurBouton (t));
            module (*l, f);
        }
        else if (o == 1)
        {
            effets (*l);
            aide = fr ("Le son traverse de gauche à droite. Glisse un titre pour changer l'ordre, clique sur Délai ou Reverb pour ouvrir le module entier.");
        }
        else if (o == 0)
            source (*l);
        else
            mouvement (*l);
    }
    sendLookAndFeelChange(); // les controles tout neufs prennent l'habillage (zones de texte des potards)
    resized();
    vue.setViewPosition (cle == nouvelleCle ? pos : juce::Point<int>());
    cle = nouvelleCle;
    repaint();
}

void Detail::synchroniser()
{
    for (auto* q : potards)
        q->synchroniser();
    if (ecran != nullptr)
        ecran->repaint();
}
void Detail::animer()
{
    if (ecran != nullptr)
        ecran->repaint();
}

int Detail::ranger (int largeur, bool poser)
{
    const bool plier = ctx.vue.module >= 0 && ctx.vue.onglet == 1; // un module entier passe a la ligne plutot que de defiler
    int x = 0, y = 0, bout = 0;
    for (auto& q : cartes)
    {
        auto* k = dynamic_cast<Carte*> (q.get());
        const int l = k != nullptr ? k->largeur() : 330;
        if (plier && x > 0 && x + l > largeur)
        {
            x = 0;
            y += Carte::hauteur + 6;
        }
        if (poser)
        {
            q->setBounds (x, y, l, Carte::hauteur);
            if (k != nullptr)
                k->resized();
        }
        x += l + 6;
        bout = juce::jmax (bout, x - 6);
    }
    if (poser)
        contenu.setSize (juce::jmax (1, bout), y + Carte::hauteur);
    return y + Carte::hauteur;
}
int Detail::hauteurPour (int largeur) { return 37 + ranger (largeur - 2 * m::margin, false) + 12; }

void Detail::resized()
{
    int x = m::margin + largeurTexte (droz::ui::body (15.0f), titre) + 14;
    for (size_t i = 0; i < onglets.size(); ++i)
    {
        onglets[i]->setBounds (x, 7, largeurs[i], m::row);
        x += largeurs[i] + 4;
    }
    vue.setBounds (getLocalBounds().withTrimmedTop (37).reduced (m::margin, 0).withTrimmedBottom (2));
    ranger (vue.getWidth(), true);
}
void Detail::paint (juce::Graphics& g)
{
    g.setColour (c::line);
    g.fillRect (0, 0, getWidth(), 1);
    g.setColour (c::text);
    g.setFont (droz::ui::body (15.0f));
    g.drawText (titre, m::margin, 7, getWidth(), m::row, juce::Justification::centredLeft, false);
    g.setColour (c::dim);
    g.setFont (droz::ui::body (13.0f));
    if (onglets.empty())
        g.drawFittedText (aide, getLocalBounds().withTrimmedTop (44).reduced (m::margin, 0).withWidth (560).withHeight (60), juce::Justification::topLeft, 3);
    else
        g.drawText (aide, getLocalBounds().withHeight (m::row).translated (0, 7).withTrimmedLeft (onglets.back()->getRight() + 14).withTrimmedRight (m::margin), juce::Justification::centredLeft, true);
}

void Detail::glisserFx (Carte& q, const juce::MouseEvent& e, bool fini)
{
    const int x = e.getEventRelativeTo (&contenu).x;
    auto ici = std::find_if (cartes.begin(), cartes.end(), [&q] (const auto& z) { return z.get() == &q; });
    for (auto it = cartes.begin(); it != cartes.end(); ++it)
    {
        const auto* z = dynamic_cast<Carte*> (it->get());
        if (z == nullptr || z == &q || z->fx < 0)
            continue;
        const auto r = z->getBounds();
        if (x < r.getX() || x > r.getRight())
            continue;
        if (it < ici && x < r.getX() + q.getWidth()) // seulement si la carte portee reste sous la souris
            std::rotate (it, ici, ici + 1);
        else if (it > ici && x > r.getRight() - q.getWidth())
            std::rotate (ici, ici + 1, it + 1);
        else
            continue;
        ranger (vue.getWidth(), true);
        break;
    }
    q.repaint();
    if (! fini)
        return;
    std::vector<int> o;
    for (const auto& z : cartes)
        if (const auto* k = dynamic_cast<const Carte*> (z.get()); k != nullptr && k->fx >= 0)
            o.push_back (k->fx);
    ctx.changerLane (rang, [&] (Lane& l) { if (o.size() == l.ordre.size()) l.ordre = o; });
}
} // namespace transi::vue
