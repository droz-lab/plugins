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
    if (id == pitch)
    {
        valeur.cran = [] (double v) { return (double) norme (pitch, std::round (vraie (pitch, (float) v))); };
        valeur.unCran = norme (pitch, 1) - norme (pitch, 0);
    }
    valeur.onValueChange = [this]
    {
        ctx.p.modifier ([this] (Etat& x) { if (auto* l = x.lane (uid)) l->v[(size_t) id] = (float) valeur.getValue(); });
        if (id == out || id == m_in) // le fader de la lane suit
            ctx.suite();
    };
    valeur.onDragEnd = [this] { ctx.fini(); };
    cadenas.onClick = [this] { ctx.changerLane (uid, [this] (Lane& l) { l.verrous.flip ((size_t) id); l.verrousBouton.reset ((size_t) id); }); };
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
    valeur.setTooltip (mort ? id == pitch ? fr ("Pitch : un bruit calculé n'a pas de hauteur, sauf Digital. Il sert aussi si tu mets ton propre bruit.") : fr ("Drive : sans effet en mode Clean. Choisis Ladder ou Diode pour l'entendre.")
                            : transi::nomDe (id) + fr (". Glisser pour régler, double-clic : valeur par défaut. La valeur se tape au clavier.") + (id == pitch ? fr (" Par demi-tons, Maj : réglage fin.") : juce::String()));
    cadenas.setToggleState (l->verrous[(size_t) id], juce::dontSendNotification);
    cadenas.setTooltip (transi::nomDe (id) + (l->verrous[(size_t) id] ? fr (" : verrouillé, aucun random n'y touche") : fr (" : protéger des randoms")));
    vague.setToggleState (a, juce::dontSendNotification);
    vague.setTooltip (a ? fr ("Montrer sa courbe. Ctrl + clic ou clic droit : supprimer l'automation") : fr ("Créer sa courbe"));
    setTooltip (a ? transi::nomDe (id) + (l->liens[(size_t) id].actif() ? fr (" suit une courbe maîtresse") : juce::String (" suit sa courbe")) + (mort ? id == pitch ? fr (". Un bruit calculé n'a pas de hauteur, sauf Digital.") : fr (". Sans effet en mode Clean : choisis Ladder ou Diode.") : juce::String (". Clic : la montrer.")) : juce::String());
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

// ---------------------------------------------------------------- potard du sample
PotardBloc::PotardBloc (Contexte& contexte, int u, int n, Quoi q) : ctx (contexte), uid (u), num (n), quoi (q)
{
    const double a = q == Quoi::gain ? -36 : q == Quoi::pitch ? -48 : -1000, b = q == Quoi::gain ? 24 : q == Quoi::pitch ? 48 : 1000;
    valeur.setRange (a, b);
    valeur.setTextBoxStyle (juce::Slider::TextBoxBelow, false, Potard::largeur, 16);
    valeur.setDoubleClickReturnValue (true, 0);
    valeur.textFromValueFunction = [q] (double v)
    {
        return (v > .05 ? "+" : "") + juce::String (v, q == Quoi::hz ? 0 : 1) + (q == Quoi::gain ? " dB" : q == Quoi::pitch ? " dt" : " Hz");
    };
    valeur.valueFromTextFunction = [] (const juce::String& t) { return t.replaceCharacter (',', '.').getDoubleValue(); };
    valeur.setWantsKeyboardFocus (false);
    if (q == Quoi::pitch)
        valeur.cran = [] (double v) { return std::round (v); };
    valeur.setTooltip (q == Quoi::gain ? fr ("Gain de ce sample. Double-clic : 0 dB.") : q == Quoi::pitch ? fr ("Hauteur de ce sample, en plus du Pitch de la lane. Sans warp, sa durée suit. Par demi-tons, Maj : réglage fin. Double-clic : 0.")
                                                                                              : fr ("Décalage de ce sample en Hz, qui s'ajoute à celui de la lane. Double-clic : 0."));
    valeur.onValueChange = [this]
    {
        ctx.p.modifier ([this] (Etat& x)
        {
            auto* l = x.lane (uid);
            if (l != nullptr && quoi == Quoi::pitch && compte == ctx.compte())
                l->blocs = avant;
            auto* s = l != nullptr ? blocDe (*l, num) : nullptr;
            if (s == nullptr)
                return;
            if (quoi != Quoi::pitch)
            {
                (quoi == Quoi::gain ? s->gain : s->hz) = (float) valeur.getValue();
                return;
            }
            auto x1 = *s;
            pitcherBloc (x1, (float) valeur.getValue());
            poserBloc (*l, x1, Bouge::rien, ctx.p.banque.durees(), ctx.p.bpm());
        });
        if (quoi != Quoi::hz)
            ctx.suite(); // la waveform suit
    };
    valeur.onDragStart = [this]
    {
        if (const auto* l = ctx.lane (uid))
        {
            avant = l->blocs;
            compte = ctx.compte();
        }
    };
    valeur.onDragEnd = [this] { compte = -1; ctx.fini(); };
    addAndMakeVisible (valeur);
    synchroniser();
}
void PotardBloc::synchroniser()
{
    const auto* l = ctx.lane (uid);
    if (const auto* s = l != nullptr ? blocDe (*l, num) : nullptr; s != nullptr && ! valeur.isMouseButtonDown (true))
        valeur.setValue (lire (*s), juce::dontSendNotification);
    valeur.updateText();
}
void PotardBloc::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (25);
    r.removeFromBottom (19);
    valeur.setBounds (r);
}
void PotardBloc::paint (juce::Graphics& g)
{
    g.setColour (c::dim);
    g.setFont (droz::ui::caps (8.0f));
    g.drawFittedText (droz::ui::upper (quoi == Quoi::gain ? fr ("Gain") : quoi == Quoi::pitch ? fr ("Pitch") : fr ("Décalage")), 0, 13, getWidth(), 12, juce::Justification::centred, 1, 0.75f);
}

// ---------------------------------------------------------------- pre / post
PrePost::PrePost (bool pre, const juce::String& inutile, std::function<void (bool)> f) : estPre (pre), sert (inutile.isEmpty())
{
    for (auto* b : { &avant, &apres })
    {
        const bool celui = b == &avant;
        b->setToggleState (sert && celui == pre, juce::dontSendNotification);
        b->setEnabled (sert);
        b->setWantsKeyboardFocus (false);
        b->setTooltip (! sert ? inutile : celui ? fr ("Pré : le mouvement passe avant les effets. La reverb et le délai gardent la trace du son qui bouge.")
                                                : fr ("Post : le mouvement passe après les effets. Tout bouge ensemble, reverb et délai compris."));
        b->onClick = [f, celui] { f (celui); };
        addAndMakeVisible (*b);
    }
}
void PrePost::resized()
{
    avant.setBounds (12, 6, 76, 24);
    apres.setBounds (88, 6, 76, 24);
}
void PrePost::paint (juce::Graphics& g)
{
    // le petit schema : dans quel ordre le son traverse
    g.setFont (droz::ui::body (11.0f));
    const juce::Rectangle<float> a (12, 38, 66, 18), b (98, 38, 66, 18);
    for (const bool premier : { true, false })
    {
        const bool mouvement = premier == estPre;
        const auto r = premier ? a : b;
        const auto coul = ! sert ? c::line : mouvement ? c::accent : c::dim;
        g.setColour (coul);
        g.drawRoundedRectangle (r.reduced (.5f), m::corner, 1.0f);
        g.drawText (mouvement ? "Mouvement" : "Effets", r, juce::Justification::centred, false);
    }
    g.setColour (sert ? c::dim : c::line);
    g.drawLine (81, 47, 92, 47, 1.3f);
    juce::Path t;
    t.addTriangle (91, 43.5f, 91, 50.5f, 96, 47);
    g.fillPath (t);
}

// ---------------------------------------------------------------- ecran
Ecran::Ecran (Contexte& contexte, int i, Quoi q) : ctx (contexte), uid (i), quoi (q)
{
    setTooltip (q == Quoi::audio ? fr ("Le fichier entier. Glisser un bord : la part que joue le bloc. Double-clic : tout le fichier.")
                : q == Quoi::grain ? fr ("Glisser la tête : l'endroit du sample où les grains sont pris. Double-clic : valeur par défaut.")
                : q == Quoi::delai ? fr ("Les échos dans le temps") : fr ("EQ de la reverb : ce qui y entre. Glisser un bord ou la bande, Maj : plus fin, double-clic : valeur par défaut."));
}

const RefSample* Ecran::sample() const
{
    const auto* l = ctx.lane (uid);
    return l == nullptr ? nullptr : quoi == Quoi::audio ? ctx.blocChoisi (uid) : &l->smp;
}
float Ecran::part (double q) const { const auto* s = sample(); return (float) (s != nullptr && s->envers ? 1.0 - q : q) * (float) getWidth(); }

Ecran::Prise Ecran::prendre (juce::Point<float> s) const
{
    const auto* l = ctx.lane (uid);
    if (l == nullptr || quoi == Quoi::delai || (quoi != Quoi::reverb && (sample() == nullptr || ctx.p.banque.son (sample()->id) == nullptr)))
        return Prise::rien;
    if (quoi == Quoi::grain)
        return Prise::tete;
    if (quoi == Quoi::audio)
        return std::abs (s.x - part (sample()->depart)) <= std::abs (s.x - part (sample()->fin)) ? Prise::depart : Prise::fin;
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
    prise = e.mods.isPopupMenu() || defile (e.mods) ? Prise::rien : prendre (e.position);
    bouge = false;
    if (prise == Prise::rien)
        return;
    ctx.perime();
    compte = ctx.compte();
    avant = *ctx.lane (uid);
    num = quoi == Quoi::audio ? sample()->num : 0;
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
        auto* bloc = blocDe (*l, num);
        if (quoi == Quoi::audio && bloc == nullptr)
            return;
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
            case Prise::depart: case Prise::fin: // comme tirer le bord du bloc : le reste du son ne bouge pas
            {
                const auto* o = blocDe (avant, num);
                const auto son = o != nullptr ? ctx.p.banque.son (o->id) : nullptr;
                if (son == nullptr)
                    break;
                const bool gauche = prise == Prise::depart;
                const double lu = o->envers ? 1.0 - q : q, sec = son->secondes(), bpm = ctx.p.bpm();
                const auto blocs = avant.blocs;
                l->blocs = blocs;
                auto neuf = *o;
                if (o->boucle)
                    (gauche ? neuf.depart : neuf.fin) = gauche ? juce::jlimit (0.0, juce::jmax (0.0, o->fin - .002), lu) : juce::jlimit (juce::jmin (1.0, o->depart + .002), 1.0, lu);
                else
                    neuf = tirerBloc (*o, sec, bpm, gauche, (lu - (gauche ? o->depart : o->fin)) * sec / o->vitesseA (bpm));
                poserBloc (*l, neuf, gauche ? Bouge::gauche : Bouge::droite, ctx.p.banque.durees(), bpm);
                break;
            }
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
            if (const auto* o = blocDe (l, ctx.blocChoisi (uid) != nullptr ? ctx.blocChoisi (uid)->num : 0))
            {
                auto neuf = *o;
                neuf.depart = 0;
                neuf.fin = 1;
                poserBloc (l, neuf, Bouge::rien, ctx.p.banque.durees(), ctx.p.bpm());
            }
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
    const auto* ref = sample();
    const auto s = ref != nullptr ? ctx.p.banque.son (ref->id) : nullptr;
    if (s == nullptr)
    {
        g.setColour (c::dim);
        g.drawText (fr ("Son introuvable : choisis-en un, ou dépose-le ici."), getLocalBounds().reduced (10), juce::Justification::centred, true);
        return;
    }
    const bool gr = quoi == Quoi::grain;
    const Releve* rel = nullptr;
    const auto r = ctx.p.atelier.dernier();
    if (r != nullptr)
        if (const auto it = r->lanes.find (uid); it != r->lanes.end())
            rel = &it->second->releve;
    float te = gr ? val (gr_pos) / 100.0f : -1.0f;
    if (! gr) // la place lue en ce moment
    {
        const Bloc b (*ref, s->secondes(), ctx.p.bpm());
        if (const double t = (u - ctx.e().centre) * ctx.e().duree (ctx.p.bpm()) - ref->temps * 60 / ctx.p.bpm(); t >= 0 && t < b.longueur)
            te = (float) (ref->envers ? 1.0 - b.lu (t) / s->secondes() : b.lu (t) / s->secondes());
    }
    const auto coul = gr ? c::accent : teinte (l, couleurDe (Famille::source));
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
        const float a = part (ref->depart), b = part (ref->fin), g0 = juce::jmin (a, b), d0 = juce::jmax (a, b);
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
        const float sens = ref->envers ? -1.0f : 1.0f;
        poignee (a, sens);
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
    if (defile (e.mods))
        return;
    setMouseCursor (fx >= 0 && e.y < 28 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}
void Carte::mouseDrag (const juce::MouseEvent& e)
{
    if (fx < 0 || glisser == nullptr || defile (e.mods) || e.getMouseDownY() > 28 || (! portee && std::abs (e.getDistanceFromDragStartX()) < 5))
        return;
    portee = true;
    glisser (*this, e, false);
}
void Carte::mouseUp (const juce::MouseEvent& e)
{
    setMouseCursor (juce::MouseCursor::NormalCursor);
    if (std::exchange (portee, false))
        return glisser (*this, e, true);
    if (ouvrir != nullptr && ! e.mods.isPopupMenu() && ! defile (e.mods) && ! e.mouseWasDraggedSinceMouseDown() && zoneTitre().contains (e.getPosition()))
        ouvrir();
}

// ---------------------------------------------------------------- panneau
Detail::Detail (Contexte& contexte) : ctx (contexte)
{
    vue.setViewedComponent (&contenu, false);
    vue.setScrollBarThickness (8);
    addAndMakeVisible (vue);
    contenu.addMouseListener (this, true);
}

void Detail::mouseDown (const juce::MouseEvent& e)
{
    saisi = defile (e.mods) && e.eventComponent != this;
    depart = e.getScreenX();
    departVue = vue.getViewPositionX();
}
void Detail::mouseDrag (const juce::MouseEvent& e)
{
    if (saisi)
        vue.setViewPosition (juce::jmax (0, departVue - (e.getScreenX() - depart)), vue.getViewPositionY());
}

std::unique_ptr<Liste> Detail::liste (int uid, const juce::StringArray& noms, int v, const juce::String& bulle, std::function<void (Lane&, int)> f)
{
    auto b = std::make_unique<Liste>();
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
        ctx.changer ([&] (Etat& x) { x = varierModule (x, rang, q, (float) ctx.dose(), ctx.graine(), ctx.p.banque.tirables (sonsUtiles (x)), ctx.cles()); });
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
    if (l.type == Type::audio)
        return sourceAudio (l);
    carte ("Lane", { vol, pitch, pan, out });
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
    }
    else if (l.type == Type::noise)
    {
        auto& n = carte ("Noise", { nz_lvl, nz_tone });
        choixDuSon (n, fr ("Prendre un fichier comme bruit : il tourne en boucle, sans couture. On peut aussi le déposer ici."));
        if (l.perso.isEmpty())
            n.tete (cadenasChoix (chNoise, "Type de bruit"), 16);
        n.tete (de (Module::noise), 24);
    }
    else
    {
        auto ec = std::make_unique<Ecran> (ctx, rang, Ecran::Quoi::grain);
        ecran = ec.get();
        contenu.addAndMakeVisible (*ec);
        cartes.push_back (std::move (ec));
        auto& q = carte ("Granulaire", { gr_pos, gr_size, gr_dens, gr_spray, gr_rev, gr_wide });
        choixDuSon (q, fr ("Choisir un fichier audio. On peut aussi le déposer ici."));
        q.tete (cadenasChoix (vSample, "Son"), 16);
        q.tete (de (Module::grain), 24);
    }
}

std::unique_ptr<juce::Component> Detail::menuSons (const juce::String& id)
{
    auto b = std::make_unique<Liste>();
    const auto* l = ctx.lane (rang);
    const bool bruit = l->type == Type::noise;
    const auto calcules = bruit ? nomsChoix (chNoise) : juce::StringArray();
    const int n0 = calcules.size();
    if (bruit)
        b->addItemList (calcules, 1);
    const auto tous = ctx.samples();
    const auto chemin = ctx.p.banque.fichierDe (id);
    juce::String fam;
    int ici = bruit && id.isEmpty() ? l->ch[chNoise] + 1 : 0;
    for (int i = 0; i < (int) tous.size(); ++i)
    {
        const auto& s = tous[(size_t) i];
        if (s.famille != fam)
            b->addSectionHeading (fam = s.famille);
        b->addItem (s.nom, n0 + i + 1);
        if (id.isNotEmpty() && (s.id == id || (chemin.isNotEmpty() && s.fichier.getFullPathName() == chemin)))
            ici = n0 + i + 1;
    }
    b->setSelectedId (ici, juce::dontSendNotification);
    b->setTextWhenNothingSelected (id.isEmpty() ? fr ("Choisir un son") : fr ("À recharger"));
    b->setTooltip (bruit ? fr ("Le bruit : un bruit calculé, ou un sample qui tourne en boucle") : fr ("Le son lu : ceux d'usine, ton dossier, puis ceux que tu as chargés"));
    b->setWantsKeyboardFocus (false);
    b->onChange = [this, tous, n0, ici, u = rang, z = b.get()]
    {
        const int k = z->getSelectedId() - 1;
        if (k >= n0)
        {
            if (! ctx.remplacerSon (u, tous[(size_t) (k - n0)]))
                z->setSelectedId (ici, juce::dontSendNotification); // illisible : la liste reste sur le son de la lane
        }
        else if (k >= 0)
            ctx.changerLane (u, [k] (Lane& x) { x.perso = {}; x.ch[chNoise] = k; });
    };
    return b;
}

void Detail::choixDuSon (Carte& q, const juce::String& bulleCharger)
{
    q.tete (bouton ("<", fr ("Le son d'avant dans la bibliothèque"), false, [this] { ctx.parcourir (rang, -1); }), 24);
    q.tete (menuSons (ctx.sonDe (rang)), 176);
    q.tete (bouton (">", fr ("Le son d'après dans la bibliothèque"), false, [this] { ctx.parcourir (rang, 1); }), 24);
    q.tete (bouton ("Charger", bulleCharger, false, [this] { ctx.chargerSon (rang); }), largeurBouton ("Charger"));
}

/** Les reglages du sample choisi d'un cote, ceux de la lane de l'autre. */
void Detail::sourceAudio (const Lane&)
{
    const auto* s = ctx.blocChoisi (rang);
    if (s == nullptr)
    {
        auto& v = carte ("Sample", {});
        choixDuSon (v, fr ("Ajouter un fichier audio à la tête de lecture. On peut aussi le déposer dans la lane."));
    }
    else
    {
        auto ec = std::make_unique<Ecran> (ctx, rang, Ecran::Quoi::audio);
        ecran = ec.get();
        contenu.addAndMakeVisible (*ec);
        cartes.push_back (std::move (ec));
        auto& q = carte ("Sample", {});
        const int num = s->num;
        choixDuSon (q, fr ("Ajouter un fichier audio à la tête de lecture, dans cette lane. La liste et les flèches, elles, changent le sample choisi."));
        for (auto quoi : { PotardBloc::Quoi::gain, PotardBloc::Quoi::pitch, PotardBloc::Quoi::hz })
        {
            auto z = std::make_unique<PotardBloc> (ctx, rang, num, quoi);
            potardsBloc.push_back (z.get());
            q.corps (std::move (z), Potard::largeur);
        }
        struct Grille final : juce::Component
        {
            std::vector<std::unique_ptr<juce::Component>> b;
            void resized() override
            {
                for (int i = 0; i < (int) b.size(); ++i)
                    b[(size_t) i]->setBounds (8 + (i % 3) * 84, 1 + (i / 3) * 27, 80, 23);
            }
        };
        auto z = std::make_unique<Grille>();
        auto pose = [&] (const char* t, const char* bulle, bool on, std::function<void()> f)
        {
            z->b.push_back (bouton (fr (t), fr (bulle), on, std::move (f)));
            z->addAndMakeVisible (*z->b.back());
        };
        auto sur = [this, num] (std::function<void (RefSample&)> f) { return [this, num, f] { ctx.changerBloc (rang, num, f); }; };
        pose ("Warp", "Allumé : durée et hauteur sont séparées, et le sample suit le tempo. Éteint : comme une bande, pitcher change la durée et étirer change la hauteur.", s->warp, sur ([this] (RefSample& x) { warperBloc (x, ! x.warp, ctx.p.bpm()); }));
        pose ("Boucle", "Répéter le morceau. Tirer le bord droit du bloc ajoute des tours.", s->boucle, sur ([] (RefSample& x) { bouclerBloc (x, ! x.boucle); }));
        pose ("Envers", "Le même morceau à l'envers, à la même place (R)", s->envers, sur ([] (RefSample& x) { retournerBloc (x); }));
        pose ("Couper", "Couper à la tête de lecture (Ctrl + E)", false, [this] { ctx.couper (rang, ctx.vue.debut); });
        pose ("Dupliquer", "Répéter juste après, dans la même lane (Ctrl + D)", false, [this] { ctx.dupliquerSuite (rang); });
        pose ("Entier", "Reprendre tout le fichier, à sa vitesse d'origine", false, sur ([this] (RefSample& x) { bouclerBloc (x, false); x.depart = 0; x.fin = 1; x.vitesse = 1; x.tempo = ctx.p.bpm(); }));
        pose ("Sans fondu", "Enlever les deux fondus", false, sur ([] (RefSample& x) { x.fondus = { 0, 0 }; x.pentes = { 0, 0 }; }));
        pose ("Supprimer", "Enlever ce sample de la lane (Suppr)", false, [this, num] { ctx.supprimerBloc (rang, num); });
        q.corps (std::move (z), 262, 82);
    }
    carte ("Lane", { vol, pitch, au_hz, pan, out });
}

void Detail::cartePassage (const Lane& l)
{
    auto& q = carte ("Passage (Doppler)", { passage, pass_w });
    q.corps (std::make_unique<PrePost> (l.passagePre, juce::String(), [this] (bool pre) { ctx.changerLane (rang, [pre] (Lane& x) { x.passagePre = pre; }); }), PrePost::largeur, PrePost::hauteur);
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
        const bool sync = l.ch[(size_t) (chLfo1Sync + j)] == 1;
        for (const bool s : { false, true })
            q.tete (bouton (s ? "Sync" : "Hz", s ? fr ("Calé sur le tempo : la vitesse va de 4 mesures à 1/32") : fr ("Vitesse libre, en Hz"), sync == s, [this, j, s, bpm = ctx.p.bpm()]
            {
                ctx.changerLane (rang, [=] (Lane& x)
                {
                    auto& c0 = x.ch[(size_t) (chLfo1Sync + j)];
                    if (std::exchange (c0, s ? 1 : 0) == (s ? 1 : 0))
                        return;
                    // le potard garde a peu pres sa vitesse
                    const int id = j == 0 ? l1_spd : l2_spd;
                    auto traduire = [=] (float& y)
                    {
                        if (! s)
                        {
                            y = norme (id, (float) (bpm / (60.0 * divisions()[(size_t) divisionDe (y)].temps)));
                            return;
                        }
                        const double tour = bpm / (60.0 * juce::jmax (.001f, vraie (id, y)));
                        int mieux = 0;
                        for (int d = 0; d < (int) divisions().size(); ++d)
                            if (std::abs (std::log (divisions()[(size_t) d].temps / tour)) < std::abs (std::log (divisions()[(size_t) mieux].temps / tour)))
                                mieux = d;
                        y = normeDivision (mieux);
                    };
                    traduire (x.v[(size_t) id]);
                    for (auto* c : { &x.courbes[(size_t) id], &x.tirees[(size_t) id] })
                        for (auto& pt : *c)
                            traduire (pt.y);
                    traduire (x.liens[(size_t) id].a);
                    traduire (x.liens[(size_t) id].b);
                });
            }), largeurBouton (s ? "Sync" : "Hz") - 4);
        q.corps (std::make_unique<PrePost> (f.pre, deplacable (f.cible) ? juce::String() : fr ("Pré ou post ne compte que si le LFO fait bouger le Volume ou le Pan : ") + transi::nomDe (f.cible) + fr (" a déjà sa place dans la chaîne."),
                                            [this, j] (bool pre) { ctx.changerLane (rang, [=] (Lane& x) { x.lfo[(size_t) j].pre = pre; }); }), PrePost::largeur, PrePost::hauteur);
    }
    cartePassage (l);
    if (l.type == Type::master)
        carte ("Espace", { pan });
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
        if (f == fxDelai)
            segments (q, chDelaiSync, fr ("Temps libre ou calé sur le tempo"));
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
    potardsBloc.clear();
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
        const juce::StringArray infos { fr ("D'où vient le son, et ses réglages de base"), fr ("La chaîne d'effets, dans l'ordre"), ma ? fr ("Deux LFO, le Passage et le Pan") : fr ("Deux LFO et le Passage") };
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
            aide = fr ("Le son traverse de gauche à droite. Glisse un titre pour changer l'ordre, clique sur Délai ou Reverb pour les ouvrir. Clic molette ou Ctrl + Alt + glisser : faire défiler.");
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

bool Detail::recoit() const
{
    const auto* l = ctx.lane (ctx.vue.rang);
    return l != nullptr && (l->type == Type::grain || l->type == Type::noise) && ctx.vue.onglet == 0;
}
void Detail::recevoir (const Echantillon& s)
{
    viser (false);
    if (! recoit())
        return;
    ctx.oublierPoints();
    ctx.remplacerSon (ctx.vue.rang, s);
}
void Detail::paintOverChildren (juce::Graphics& g)
{
    if (! vise)
        return;
    g.setColour (c::accent);
    g.drawRect (vue.getBounds(), 2);
}

void Detail::synchroniser()
{
    for (auto* q : potards)
        q->synchroniser();
    for (auto* q : potardsBloc)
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
