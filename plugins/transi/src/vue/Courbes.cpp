#include "Courbes.h"

namespace transi::vue
{
double teteDe (const PluginProcessor& p) noexcept
{
    if (const double u = p.placeNote(); u >= 0)
        return u;
    const double t = p.ecoute.temps();
    return t >= 0 ? t / p.etat().duree (p.bpm()) : -1.0;
}

double grille (const Contexte& x, double u, bool sansGrille)
{
    const double c0 = x.e().centre;
    if (! sansGrille && x.vue.grille > 0)
    {
        const double pas = x.vue.grille / x.e().mesures;
        u = c0 + std::round ((u - c0) / pas) * pas;
    }
    return std::abs (u - c0) < 1.0e-7 ? c0 : u;
}
double aimant (const Contexte& x, double u, bool sansGrille) { return juce::jlimit (0.0, 1.0, grille (x, u, sansGrille)); }

CurseurCrayon::CurseurCrayon()
{
    constexpr int cote = 24, echelle = 2;
    juce::Image i (juce::Image::ARGB, cote * echelle, cote * echelle, true, juce::SoftwareImageType());
    {
        juce::Graphics g (i);
        g.addTransform (juce::AffineTransform::scale ((float) echelle));
        const juce::Rectangle<float> r (0, 0, (float) cote, (float) cote);
        for (int x = -1; x <= 1; ++x) // un lisere sombre : il se voit aussi sur une courbe claire
            for (int y = -1; y <= 1; ++y)
                droz::ui::dessinerCrayon (g, r.translated ((float) x, (float) y), c::background);
        droz::ui::dessinerCrayon (g, r, c::text);
    }
    curseur = juce::MouseCursor (juce::ScaledImage (i, echelle), { 4, 20 }); // la mine
}

juce::String ecartTexte (const Contexte& x, double u)
{
    const double t = (u - x.e().centre) * x.e().mesures;
    return (t >= -0.004 ? "+" : "") + juce::String (std::abs (t) < 0.004 ? 0.0 : t, 2) + " mes.";
}

void dessinerOnde (juce::Graphics& g, const std::vector<float>& a, juce::Rectangle<float> r, juce::Colour coul, float alpha)
{
    if (a.empty() || r.isEmpty())
        return;
    const float my = r.getCentreY(), mh = r.getHeight() * 0.46f, pas = r.getWidth() / (float) a.size();
    juce::Path q;
    q.preallocateSpace ((int) a.size() * 6 + 8);
    q.startNewSubPath (r.getX(), my);
    auto y = [&] (size_t i) { return std::pow (juce::jlimit (0.0f, 1.0f, a[i]), 0.6f) * mh; };
    for (size_t i = 0; i < a.size(); ++i)
        q.lineTo (r.getX() + pas * (float) i, my - y (i));
    for (size_t i = a.size(); i-- > 0;)
        q.lineTo (r.getX() + pas * (float) i, my + y (i));
    q.closeSubPath();
    g.setColour (coul.withMultipliedAlpha (alpha));
    g.fillPath (q);
}

void dessinerFond (juce::Graphics& g, const Contexte& x, float w, float h, bool discret)
{
    const auto& e = x.e();
    const float b = (float) e.mesures, pas = b <= 4 ? .25f : b <= 8 ? .5f : 1.0f, c0 = e.centre * b;
    for (int i = (int) std::ceil (-c0 / pas - 1.0e-4f); c0 + (float) i * pas <= b + 1.0e-4f; ++i)
    {
        const bool entiere = std::abs (std::remainder ((float) i * pas, 1.0f)) < 1.0e-4f;
        g.setColour (c::line.withMultipliedAlpha (entiere ? 1.0f : 0.45f));
        g.fillRect (std::round ((c0 + (float) i * pas) / b * w), 0.0f, 1.0f, h);
    }
    g.setColour (c::accent.withMultipliedAlpha (discret ? .75f : 1.0f));
    g.fillRect (juce::jlimit (0.0f, w - 2, std::round (e.centre * w) - 1), 0.0f, 2.0f, h);
    const auto& v = x.vue;
    const float a = (float) v.debut * w, z = (float) v.fin * w;
    if (v.fin < 1)
    {
        g.setColour (c::background.withMultipliedAlpha (.55f));
        g.fillRect (0.0f, 0.0f, a, h);
        g.fillRect (z, 0.0f, w - z, h);
    }
    g.setColour (c::dim);
    if (v.debut > 0 || v.fin < 1)
        g.fillRect (juce::jmin (w - 1, a), 0.0f, 1.0f, h);
    if (v.fin < 1)
        g.fillRect (z, 0.0f, 1.0f, h);
}

// ----------------------------------------------------------------
Courbes::Courbes (Contexte& contexte, int r, bool g) : rang (r), ctx (contexte), grand (g)
{
    setMouseCursor (g ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::PointingHandCursor);
    setOpaque (true);
}

float Courbes::pEn (double u) const noexcept
{
    const double c0 = ctx.e().centre;
    return std::abs (u - c0) < 1.0e-7 ? 0.0f : juce::jlimit (-1.0f, 1.0f, pDe (ctx.e().centre, u));
}

int Courbes::proche (const Courbe& q, juce::Point<float> s) const
{
    int b = -1;
    float d = 10.0f;
    for (int i = 0; i < (int) q.size(); ++i)
        if (! cache (q[(size_t) i].p))
            if (const float k = s.getDistanceFrom ({ xDe (q[(size_t) i].p), yDe (q[(size_t) i].y) }); k <= d)
            {
                d = k;
                b = i;
            }
    return b;
}

int Courbes::segmentEn (const Courbe& q, float p)
{
    int i = (int) q.size() - 1;
    while (i >= 0 && q[(size_t) i].p > p)
        --i;
    return i >= 0 && i < (int) q.size() - 1 ? i : -1;
}

bool Courbes::bloc (float& a, float& b) const
{
    const auto* l = ctx.lane (rang);
    if (l == nullptr || l->type != Type::sample)
        return false;
    const auto s = ctx.p.banque.son (l->smp.id);
    if (s == nullptr)
        return false;
    const double D = ctx.e().duree (ctx.p.bpm());
    a = l->smp.fit != 0 ? 0.0f : (float) uDe (ctx.e().centre, l->smp.debut);
    b = l->smp.fit == 1 ? 1.0f : l->smp.fit == 2 ? ctx.e().centre : l->smp.boucle ? 1.0f : juce::jmin (1.0f, a + (float) (s->secondes() / D));
    if (const auto r = ctx.p.atelier.dernier(); r != nullptr && l->smp.fit == 0 && ! l->smp.boucle)
        if (const auto it = r->lanes.find (rang); it != r->lanes.end()) // la vraie fin, scan compris
        {
            int n0 = -1, n1 = -1, i = 0;
            for (float x : it->second->releve.lecture)
            {
                if (x >= 0)
                {
                    n0 = n0 < 0 ? i : n0;
                    n1 = i;
                }
                ++i;
            }
            if (n0 >= 0)
                b = juce::jlimit (a, 1.0f, a + (float) ((n1 - n0 + 1) * r->pasReleve / r->duree));
        }
    return b > a;
}

/** Une courbe. Dessinee : trait exact par ses points (les coupures nettes sont verticales). Liee : tirets. Aucune : pointille. */
void Courbes::trait (juce::Graphics& g, int id, float epais, float alpha) const
{
    const auto& e = ctx.e();
    const auto* l = ctx.lane (rang);
    const Courbe* q = nullptr;
    Lien lien;
    if (rang < 0)
        q = &e.maitresses[(size_t) Contexte::maitresse (rang)].pts;
    else if (lien = l->liens[(size_t) id]; lien.actif())
        q = &e.maitresses[(size_t) lien.m].pts;
    else if (! l->courbes[(size_t) id].empty())
        q = &l->courbes[(size_t) id];
    const auto coul = rang < 0 ? c::variation : couleurDe (id);
    auto val = [&] (float y) { return lien.actif() ? lien.a + (lien.b - lien.a) * y : y; };
    juce::Path t;
    if (q == nullptr)
    {
        const float y = yDe (l->v[(size_t) id]);
        const float tirets[] { 2, 4 };
        g.setColour (coul.withMultipliedAlpha (alpha * .6f));
        g.drawDashedLine ({ 0, y, w(), y }, tirets, 2, epais);
        return;
    }
    bool pose = false;
    const Point* av = nullptr;
    for (const auto& a : *q)
    {
        if (cache (a.p))
            continue;
        const float x = xDe (a.p), y = yDe (val (a.y));
        if (! pose)
        {
            t.startNewSubPath (0, y);
            pose = true;
        }
        else if (av != nullptr)
        {
            // en position de courbe, pas en temps : le segment peut traverser la ligne centrale
            const float x0 = xDe (av->p);
            const Courbe deux { *av, a };
            for (float z = x0 + 2; z < x - .5f; z += 2)
                t.lineTo (z, yDe (val (lire (deux, juce::jlimit (av->p, a.p, pDe (e.centre, z / w()))))));
        }
        t.lineTo (x, y);
        av = &a;
    }
    if (! pose)
        return;
    t.lineTo (w(), t.getCurrentPosition().y);
    g.setColour (coul.withMultipliedAlpha (alpha));
    const juce::PathStrokeType s (epais, juce::PathStrokeType::curved);
    if (lien.actif())
    {
        juce::Path d;
        const float tirets[] { 6, 4 };
        s.createDashedStroke (d, t, tirets, 2);
        g.fillPath (d);
    }
    else
        g.strokePath (t, s);
}

void Courbes::paint (juce::Graphics& g)
{
    g.fillAll (c::panel);
    if (! ctx.existe (rang))
        return;
    const auto* l = ctx.lane (rang);
    const auto r = ctx.p.atelier.dernier();
    const auto zone = getLocalBounds().toFloat().withHeight (hc());
    const bool eteint = l != nullptr && ! l->on && ! l->solo;
    if (eteint)
        g.setOpacity (.35f);
    if (r != nullptr && rang >= 0)
    {
        if (rang == uidMaster)
            dessinerOnde (g, r->cretes, zone, c::dim, .2f);
        else if (const auto it = r->lanes.find (rang); it != r->lanes.end())
            dessinerOnde (g, it->second->cretes, zone, c::dim, .22f);
    }
    dessinerFond (g, ctx, w(), h(), true);
    const float al = eteint ? .35f : 1.0f;
    if (l != nullptr)
        for (int i : reglagesDe (l->type))
            if (l->automatise (i) && ! (grand && i == l->act))
                trait (g, i, 1.2f, al * (grand ? .32f : .85f));
    if (grand || rang < 0)
        trait (g, l != nullptr ? l->act : 0, grand ? 2.0f : 1.5f, al);

    if (grand)
    {
        const auto coul = ctx.couleur (rang).withMultipliedAlpha (al);
        float a, b;
        if (l != nullptr && l->type == Type::audio)
            peindreAudio (g, al);
        if (bloc (a, b)) // le sample, etire comme il est lu
        {
            const juce::Rectangle<float> q ((a + blocDt) * w(), h() - hBloc, juce::jmax (6.0f, (b - a) * w()), hBloc);
            const auto src = couleurDe (Famille::source).withMultipliedAlpha (al);
            juce::Graphics::ScopedSaveState garde (g);
            g.reduceClipRegion (q.toNearestInt());
            g.setColour (src.withMultipliedAlpha (.28f));
            g.fillRect (q);
            const auto s = ctx.p.banque.son (l->smp.id);
            g.setColour (src.withMultipliedAlpha (.8f));
            const std::vector<float>* lu = nullptr;
            if (r != nullptr)
                if (const auto it = r->lanes.find (rang); it != r->lanes.end())
                    lu = &it->second->releve.lecture;
            if (s != nullptr && lu != nullptr)
                for (float z = 0; z < q.getWidth(); z += 2)
                {
                    const auto k = (size_t) ((a + z / w()) * r->duree / r->pasReleve);
                    if (k < lu->size() && (*lu)[k] >= 0)
                    {
                        const float y = s->cretes[(size_t) juce::jlimit (0, (int) s->cretes.size() - 1, (int) ((*lu)[k] * (float) s->cretes.size()))] * (hBloc * .5f - 2);
                        g.fillRect (q.getX() + z, q.getCentreY() - y, 1.4f, juce::jmax (1.0f, y * 2));
                    }
                }
            g.setColour (src);
            g.fillRect (q.withWidth (2));
            g.setColour (c::text.withMultipliedAlpha (al));
            g.setFont (droz::ui::body (11.0f));
            if (s != nullptr)
                g.drawText (s->nom, q.reduced (6, 1).withHeight (12), juce::Justification::centredLeft, false);
        }
        if (const auto* q = ctx.pts (rang))
            for (int i = 0; i < (int) q->size(); ++i)
                if (const auto& o = (*q)[(size_t) i]; ! cache (o.p))
                {
                    const bool s = ctx.rangPoints == rang && ctx.points.count (i) > 0;
                    const float d = s ? 10.0f : 8.0f;
                    const auto k = juce::Rectangle<float> (d, d).withCentre ({ juce::jlimit (5.0f, w() - 5, xDe (o.p)), yDe (o.y) });
                    g.setColour (s ? coul : c::panel);
                    g.fillEllipse (k);
                    g.setColour (coul);
                    g.drawEllipse (k, 1.6f);
                }
        if (geste == Geste::crayon && trace.size() > 1)
        {
            juce::Path t;
            t.startNewSubPath (trace[0]);
            for (auto z : trace)
                t.lineTo (z);
            g.setColour (coul);
            g.strokePath (t, juce::PathStrokeType (2.0f));
        }
        if (geste == Geste::rectangle)
        {
            const auto k = juce::Rectangle<float> (depart, souris);
            juce::Path t, d;
            t.addRectangle (k);
            const float tirets[] { 3, 3 };
            juce::PathStrokeType (1.0f).createDashedStroke (d, t, tirets, 2);
            g.setColour (c::text);
            g.fillPath (d);
        }
        else if (souris.x >= 0 && ! surSample (geste) && souris.y < hc())
        {
            const double u = souris.x / w();
            float p = pEn (u), y = ctx.lu (rang, p);
            double uu = u;
            if (geste == Geste::points && ctx.pts (rang) != nullptr && prise >= 0 && prise < (int) ctx.pts (rang)->size())
            {
                const auto& o = (*ctx.pts (rang))[(size_t) prise];
                y = o.y;
                uu = uDe (ctx.e().centre, o.p);
            }
            const auto t = ctx.ecrit (rang, y) + "    " + ecartTexte (ctx, uu);
            const auto f = droz::ui::body (12.0f);
            const float lg = (float) largeurTexte (f, t) + 12;
            const juce::Rectangle<float> k (juce::jlimit (0.0f, juce::jmax (0.0f, w() - lg), souris.x + 12), juce::jlimit (0.0f, hc() - 18, souris.y - 26), lg, 18);
            g.setColour (c::background.withMultipliedAlpha (.88f));
            g.fillRoundedRectangle (k, m::corner);
            g.setColour (c::text);
            g.setFont (f);
            g.drawText (t, k, juce::Justification::centred, false);
        }
    }
    if (tete >= 0 && tete <= 1)
    {
        g.setColour (c::text);
        g.fillRect ((float) tete * w(), 0.0f, 1.0f, h());
    }
}

void Courbes::bougerTete (double u)
{
    auto bande = [this] (double x) { if (x >= 0 && x <= 1) repaint ((int) (x * getWidth()) - 2, 0, 5, getHeight()); };
    if (juce::approximatelyEqual (u, tete))
        return;
    bande (tete);
    tete = u;
    bande (tete);
}

// ---------------------------------------------------------------- gestes
void Courbes::mouseMove (const juce::MouseEvent& e)
{
    if (! grand)
        return;
    souris = e.position;
    curseur (e.mods);
    repaint();
}

void Courbes::curseur (const juce::ModifierKeys& k)
{
    if (! grand || ! survolee() || geste != Geste::aucun || ! ctx.existe (rang))
        return;
    const auto* l = ctx.lane (rang);
    const auto* q = ctx.pts (rang);
    const auto g = prendre (souris);
    if (l != nullptr && (l->type == Type::sample || l->type == Type::audio) && porte (k))
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    else if (souris.y >= hc())
        setMouseCursor (g == Geste::bordG || g == Geste::bordD ? juce::MouseCursor::LeftRightResizeCursor : g == Geste::fonduE || g == Geste::fonduS ? juce::MouseCursor::PointingHandCursor
                        : g == Geste::bloc ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    else if (ctx.vue.crayon)
        setMouseCursor (crayon->curseur);
    else
        setMouseCursor (k.isAltDown() && q != nullptr && proche (*q, souris) < 0 && segmentEn (*q, pEn (souris.x / w())) >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::CrosshairCursor);
}

// ---------------------------------------------------------------- sample audio
float Courbes::hAudio() const noexcept
{
    const auto* l = ctx.lane (rang);
    return grand && l != nullptr && l->type == Type::audio ? juce::jlimit (30.0f, 200.0f, std::round (h() * .46f)) : 0.0f;
}

bool Courbes::cadre (const RefSample& s, juce::Rectangle<float>& r) const
{
    double a, b;
    if (! ctx.bords (s, a, b))
        return false;
    r = { (float) (a * w()), hc() + 2, juce::jmax (3.0f, (float) ((b - a) * w())), hAudio() - 3 };
    return true;
}

Courbes::Geste Courbes::prendre (juce::Point<float> s) const
{
    const auto* l = ctx.lane (rang);
    juce::Rectangle<float> r;
    if (l == nullptr || l->type != Type::audio || s.y < hc() || ! cadre (l->smp, r) || s.x < r.getX() - 6 || s.x > r.getRight() + 6)
        return Geste::aucun;
    const float bord = juce::jmin (6.0f, r.getWidth() * .25f), k = (float) (w() / ctx.e().duree (ctx.p.bpm()));
    const Bloc b (l->smp, ctx.p.banque.son (l->smp.id)->secondes());
    const float y = r.getY() + hTitre + 4;
    if (std::abs (s.y - y) <= 8 && r.getWidth() > 24)
    {
        const float dE = std::abs (s.x - (r.getX() + (float) b.entree * k)), dS = std::abs (s.x - (r.getRight() - (float) b.sortie * k));
        if (juce::jmin (dE, dS) <= 8)
            return dE <= dS ? Geste::fonduE : Geste::fonduS;
    }
    if (s.x <= r.getX() + bord)
        return Geste::bordG;
    if (s.x >= r.getRight() - bord)
        return Geste::bordD;
    return Geste::bloc;
}

void Courbes::peindreAudio (juce::Graphics& g, float al)
{
    const auto& l = *ctx.lane (rang);
    const auto& s = essai != nullptr ? *essai : l.smp;
    const auto son = ctx.p.banque.son (s.id);
    juce::Rectangle<float> r;
    g.setColour (c::background.withMultipliedAlpha (.45f));
    g.fillRect (0.0f, hc(), w(), h() - hc());
    g.setFont (droz::ui::body (11.0f));
    if (! cadre (s, r))
    {
        g.setColour (c::dim);
        g.drawText (fr ("Son introuvable : dépose un fichier audio ici."), juce::Rectangle<float> (0, hc(), w(), h() - hc()), juce::Justification::centred, true);
        return;
    }
    const auto src = couleurDe (Famille::source).withMultipliedAlpha (al);
    const Bloc b (s, son->secondes());
    const double parPixel = ctx.e().duree (ctx.p.bpm()) / w();
    const auto corps = r.withTrimmedTop (hTitre);
    {
        juce::Graphics::ScopedSaveState garde (g);
        g.reduceClipRegion (juce::Rectangle<float> (0, hc(), w(), h() - hc()).toNearestInt());
        g.setColour (src.withMultipliedAlpha (.22f));
        g.fillRect (corps);
        g.setColour (src.withMultipliedAlpha (.75f));
        g.fillRect (r.withHeight (hTitre));
        const float gain = juce::Decibels::decibelsToGain (vraie (au_gain, l.v[au_gain])), my = corps.getCentreY(), mh = corps.getHeight() * .5f - 2;
        g.setColour (src.withMultipliedAlpha (.85f));
        for (float x = juce::jmax (0.0f, std::floor (r.getX())); x < juce::jmin (w(), r.getRight()); x += 1.0f)
        {
            const double t = (x + .5f - r.getX()) * parPixel;
            if (t < 0 || t >= b.longueur)
                continue;
            double d = b.lu (t) / son->secondes(), f = juce::jmin (d + parPixel / son->secondes(), 1.0);
            if (s.envers)
                d = 1 - std::exchange (f, 1 - d);
            const float y = juce::jmin (1.0f, son->crete (d, f) * gain * b.gain (t)) * mh;
            g.fillRect (x, my - y, 1.0f, juce::jmax (1.0f, y * 2));
        }
        if (b.boucle)
        {
            g.setColour (c::background.withMultipliedAlpha (.8f));
            for (double t = b.tour - b.phase; t < b.longueur && b.tour > parPixel * 4; t += b.tour)
                g.fillRect (r.getX() + (float) (t / parPixel), corps.getY(), 1.0f, corps.getHeight());
        }
        g.setColour (c::text.withMultipliedAlpha (al));
        const float xe = r.getX() + (float) (b.entree / parPixel), xs = r.getRight() - (float) (b.sortie / parPixel);
        if (b.entree > 0)
            g.drawLine (r.getX(), corps.getBottom(), xe, corps.getY(), 1.3f);
        if (b.sortie > 0)
            g.drawLine (xs, corps.getY(), r.getRight(), corps.getBottom(), 1.3f);
        if (r.getWidth() > 24)
            for (const float x : { xe, xs })
            {
                const auto p = juce::Rectangle<float> (7, 7).withCentre ({ juce::jlimit (r.getX() + 4, r.getRight() - 4, x), corps.getY() + 4 });
                g.setColour (c::panel);
                g.fillRect (p);
                g.setColour (c::text.withMultipliedAlpha (al));
                g.drawRect (p, 1.3f);
            }
        g.setColour (c::background);
        g.drawText (son->nom + (s.envers ? fr (" (envers)") : juce::String()), r.withHeight (hTitre).withLeft (juce::jmax (0.0f, r.getX())).reduced (5, 0), juce::Justification::centredLeft, true);
        g.setColour (c::accent.withMultipliedAlpha (.75f)); // la ligne centrale reste devant
        g.fillRect (juce::jlimit (0.0f, w() - 2, std::round (ctx.e().centre * w()) - 1), hc(), 2.0f, h() - hc());
    }
    if (essai == nullptr || ! bouge)
        return;
    double u0 = 0, u1 = 0;
    (void) ctx.bords (s, u0, u1);
    const auto t = geste == Geste::fonduE || geste == Geste::fonduS ? "fondu " + juce::String (juce::roundToInt (s.fondus[geste == Geste::fonduE ? 0 : 1] * 1000)) + " ms"
                                                                    : (geste == Geste::bordD ? "fin " : fr ("début ")) + ecartTexte (ctx, geste == Geste::bordD ? u1 : u0);
    const auto f = droz::ui::body (12.0f);
    const float lg = (float) largeurTexte (f, t) + 12;
    const juce::Rectangle<float> k (juce::jlimit (0.0f, juce::jmax (0.0f, w() - lg), souris.x + 12), hc() - 20, lg, 18);
    g.setColour (c::background.withMultipliedAlpha (.88f));
    g.fillRoundedRectangle (k, m::corner);
    g.setColour (c::text);
    g.setFont (f);
    g.drawText (t, k, juce::Justification::centred, false);
}

void Courbes::mouseExit (const juce::MouseEvent&)
{
    if (geste == Geste::aucun)
        souris = { -1, -1 };
    repaint();
}

void Courbes::mouseDown (const juce::MouseEvent& e)
{
    geste = Geste::aucun;
    essai = nullptr;
    blocDt = 0;
    compte = ctx.compte();
    ctx.perime();
    if (! ctx.existe (rang))
        return;
    enPorte = grand && rang > 0 && porte (e.mods) && (ctx.lane (rang)->type == Type::sample || ctx.lane (rang)->type == Type::audio);
    if (e.mods.isPopupMenu() && ! enPorte) // sur Mac, Ctrl + clic vaut un clic droit
    {
        if (grand && prendre (e.position) != Geste::aucun)
        {
            ctx.choisir (rang);
            ctx.ouvrir (ctx.menuBloc (rang, ctx.placeCoupe (rang, e.position.x / w())));
        }
        else if (grand)
            menu (e.position);
        return; // repliee : la lane ouvre son menu
    }
    ctx.choisir (rang);
    if (! grand)
        return;
    if (ctx.rangPoints != rang)
    {
        ctx.points.clear();
        ctx.rangPoints = rang;
    }
    depart = souris = e.position;
    bouge = false;
    const auto* l = ctx.lane (rang);
    const auto* q = ctx.pts (rang);
    if (l != nullptr && l->type == Type::audio && (enPorte || depart.y >= hc()))
    {
        geste = enPorte ? Geste::bloc : prendre (depart);
        double d, f;
        if (geste == Geste::aucun || ! ctx.bords (l->smp, d, f))
        {
            geste = Geste::aucun;
            return;
        }
        avantSmp = l->smp;
        essai = std::make_unique<RefSample> (l->smp);
        return;
    }
    const int pt = q != nullptr && ! enPorte ? proche (*q, depart) : -1;
    float a, b;
    if (enPorte && ! bloc (a, b))
        return ctx.dire (fr ("Son introuvable : dépose un fichier sur la lane."));
    if (enPorte || (pt < 0 && depart.y > h() - hBloc && bloc (a, b) && depart.x >= a * w() - 4 && depart.x <= b * w() + 4))
    {
        if (l->smp.fit != 0)
            return ctx.dire (fr ("Le sample est en Fit : enlève Fit pour le déplacer."));
        geste = Geste::bloc;
        blocA = a;
        return;
    }
    if (l != nullptr && l->liens[(size_t) l->act].actif())
    {
        const auto mn = ctx.e().maitresses[(size_t) l->liens[(size_t) l->act].m].nom;
        return ctx.dire (transi::nomDe (l->act) + " suit la courbe " + mn + " : dessine dans " + mn + fr (", règle son minimum et son maximum ici, ou clique Délier."));
    }
    avant = q != nullptr ? *q : Courbe {};
    if (ctx.vue.crayon)
    {
        geste = Geste::crayon;
        trace = { depart };
        return;
    }
    if (pt >= 0)
    {
        if (e.mods.isShiftDown())
        {
            if (! ctx.points.erase (pt))
                ctx.points.insert (pt);
            return repaint();
        }
        if (ctx.points.count (pt) == 0)
            ctx.points = { pt };
        choisis = ctx.points;
        prise = pt;
        geste = Geste::points;
        lo = -10;
        hi = 10;
        const float c0 = ctx.e().centre;
        for (int i : choisis) // les points voisins font barriere
        {
            double g0 = 0, g1 = 1;
            const double u = uDe (c0, avant[(size_t) i].p);
            for (int j = i - 1; j >= 0; --j)
                if (choisis.count (j) == 0)
                {
                    g0 = uDe (c0, avant[(size_t) j].p);
                    break;
                }
            for (int j = i + 1; j < (int) avant.size(); ++j)
                if (choisis.count (j) == 0)
                {
                    g1 = uDe (c0, avant[(size_t) j].p);
                    break;
                }
            lo = juce::jmax (lo, g0 - u);
            hi = juce::jmin (hi, g1 - u);
        }
        return repaint();
    }
    const float p = pEn (depart.x / w());
    const int i = q != nullptr ? segmentEn (*q, p) : -1;
    if (e.mods.isAltDown() && i >= 0 && ! juce::exactlyEqual ((*q)[(size_t) i].y, (*q)[(size_t) i + 1].y))
    {
        geste = Geste::pente;
        prise = i;
        return;
    }
    if (i >= 0 && std::abs (depart.y - yDe (ctx.lu (rang, p))) < 8)
    {
        geste = Geste::segment;
        prise = i;
        return;
    }
    geste = Geste::attend;
    choisis = e.mods.isShiftDown() ? ctx.points : std::set<int> {};
}

void Courbes::mouseDrag (const juce::MouseEvent& e)
{
    ctx.perime();
    if (geste != Geste::aucun && (ctx.compte() != compte || ! ctx.existe (rang))) // Ctrl+Z ou projet recharge pendant le geste
    {
        geste = Geste::aucun;
        essai = nullptr;
        blocDt = 0;
        repaint();
    }
    if (geste == Geste::aucun)
        return;
    const auto d = e.position - depart;
    souris = { juce::jlimit (0.0f, w(), e.position.x), juce::jlimit (0.0f, h(), e.position.y) };
    if (d.getDistanceFromOrigin() > 3)
        bouge = true;
    if (geste == Geste::crayon)
    {
        trace.push_back ({ souris.x, juce::jlimit (haut, hc() - haut, souris.y) });
        return repaint();
    }
    if (! bouge)
        return;
    const float dy = -d.y / (hc() - 2 * haut);
    const bool libre = enPorte ? e.mods.isAltDown() : sansGrille (e.mods); // Maj fait deja partie de Ctrl + Maj
    if (essai != nullptr)
    {
        const auto son = ctx.p.banque.son (avantSmp.id);
        double a, b;
        if (son == nullptr || ! ctx.bords (avantSmp, a, b))
            return;
        const double duree = ctx.e().duree (ctx.p.bpm()), S = son->secondes(), bpm = ctx.p.bpm(), dt = d.x / w();
        const Bloc k (avantSmp, S);
        *essai = avantSmp;
        if (geste == Geste::bloc)
        {
            const double u = juce::jlimit (juce::jmin (a, .002 - (b - a)), juce::jmax (a, .998), grille (ctx, a + dt, libre));
            essai->temps = avantSmp.temps + (u - a) * ctx.e().mesures * temps4;
        }
        else if (geste == Geste::bordG)
            *essai = tirerBloc (avantSmp, S, bpm, true, (grille (ctx, a + dt, libre) - a) * duree);
        else if (geste == Geste::bordD)
            *essai = tirerBloc (avantSmp, S, bpm, false, (grille (ctx, b + dt, libre) - b) * duree);
        else if (geste == Geste::fonduE)
            essai->fondus = { juce::jlimit (0.0, k.longueur - k.sortie, k.entree + dt * duree), k.sortie };
        else
            essai->fondus = { k.entree, juce::jlimit (0.0, k.longueur - k.entree, k.sortie - dt * duree) };
        return repaint();
    }
    switch (geste)
    {
        case Geste::bloc:
            blocDt = (float) (aimant (ctx, juce::jlimit (0.0, .995, (double) (blocA + d.x / w())), libre) - blocA);
            break;
        case Geste::attend:
            geste = Geste::rectangle;
            [[fallthrough]];
        case Geste::rectangle:
        {
            ctx.points = choisis;
            const auto k = juce::Rectangle<float> (depart, souris);
            if (const auto* q = ctx.pts (rang))
                for (int i = 0; i < (int) q->size(); ++i)
                    if (const auto& o = (*q)[(size_t) i]; ! cache (o.p) && k.expanded (.5f).contains (xDe (o.p), yDe (o.y)))
                        ctx.points.insert (i);
            break;
        }
        case Geste::points:
        {
            const float c0 = ctx.e().centre;
            const double u0 = uDe (c0, avant[(size_t) prise].p);
            const double dt = std::abs (d.x) < 3 ? 0.0 : juce::jlimit (lo, juce::jmax (lo, hi), aimant (ctx, u0 + d.x / w(), sansGrille (e.mods)) - u0);
            float bas = 1, sommet = 0;
            for (int i : choisis)
            {
                bas = juce::jmin (bas, avant[(size_t) i].y);
                sommet = juce::jmax (sommet, avant[(size_t) i].y);
            }
            const float v = juce::jlimit (-bas, 1 - sommet, dy);
            ctx.p.modifier ([&] (Etat& x)
            {
                auto& q = Contexte::libre (x, rang);
                if (q.size() != avant.size())
                    return;
                for (int i : choisis)
                {
                    const auto& o = avant[(size_t) i];
                    q[(size_t) i].y = o.y + v;
                    q[(size_t) i].p = std::abs (dt) < 1.0e-9 ? o.p : pEn (uDe (c0, o.p) + dt);
                }
                for (size_t i = 1; i < q.size(); ++i) // arrondis : l'ordre reste
                    q[i].p = juce::jmax (q[i].p, q[i - 1].p);
            });
            break;
        }
        case Geste::segment:
        {
            const float a = avant[(size_t) prise].y, b = avant[(size_t) prise + 1].y, v = juce::jlimit (-juce::jmin (a, b), 1 - juce::jmax (a, b), dy);
            ctx.p.modifier ([&] (Etat& x)
            {
                auto& q = Contexte::libre (x, rang);
                if (q.size() != avant.size())
                    return;
                q[(size_t) prise].y = a + v;
                q[(size_t) prise + 1].y = b + v;
            });
            break;
        }
        case Geste::pente:
        {
            const auto &a = avant[(size_t) prise], &b = avant[(size_t) prise + 1];
            ctx.p.modifier ([&] (Etat& x) { if (auto& q = Contexte::libre (x, rang); q.size() == avant.size()) q[(size_t) prise].t = juce::jlimit (-1.0f, 1.0f, a.t + d.y / 70.0f * (b.y > a.y ? 1.0f : -1.0f)); });
            break;
        }
        case Geste::aucun: case Geste::crayon: case Geste::bordG: case Geste::bordD: case Geste::fonduE: case Geste::fonduS: break;
    }
    repaint();
}

void Courbes::mouseUp (const juce::MouseEvent& e)
{
    const auto g = std::exchange (geste, Geste::aucun);
    const auto pose = std::move (essai);
    const float dt = std::exchange (blocDt, 0.0f);
    ctx.perime();
    if (ctx.compte() != compte || g == Geste::aucun || ! ctx.existe (rang))
        return repaint();
    if (pose != nullptr)
    {
        if (bouge)
            ctx.changerLane (rang, [&] (Lane& l) { if (l.type == Type::audio) l.smp = *pose; });
    }
    else if (g == Geste::crayon)
        finirCrayon (e.mods.isShiftDown() && ctx.vue.grille > 0);
    else if (g == Geste::bloc)
    {
        if (bouge)
            ctx.changerLane (rang, [&] (Lane& l) { l.smp.debut = pEn (blocA + dt); });
    }
    else if (g == Geste::attend || ((g == Geste::segment || g == Geste::pente) && ! bouge)) // Alt + clic : un point sans grille
    {
        const float y = g == Geste::segment ? yDe (ctx.lu (rang, pEn (depart.x / w()))) : depart.y;
        ajouter ({ depart.x, y }, sansGrille (e.mods), g == Geste::segment);
    }
    else if (g != Geste::rectangle && bouge)
        ctx.fini();
    repaint();
}

void Courbes::mouseDoubleClick (const juce::MouseEvent& e)
{
    // le premier clic a pu poser ce point : un double-clic sur un point deja la l'enleve
    ctx.perime();
    const auto* q = ctx.pts (rang);
    if (grand && ! e.mods.isAnyModifierKeyDown())
        if (const auto s = prendre (e.position); s == Geste::fonduE || s == Geste::fonduS)
        {
            geste = Geste::aucun;
            essai = nullptr;
            return ctx.changerLane (rang, [s] (Lane& l) { l.smp.fondus[s == Geste::fonduE ? 0 : 1] = 0; });
        }
    if (! grand || e.position.y >= hc() || ctx.vue.crayon || e.mods.isAnyModifierKeyDown() || q == nullptr)
        return;
    geste = Geste::aucun;
    const int i = proche (*q, e.position);
    if (i < 0 || (i == ctx.ajoute && juce::Time::getMillisecondCounter() - ctx.dateAjout < 700))
        return;
    ctx.oublierPoints();
    ctx.changer ([&] (Etat& x)
    {
        auto& k = Contexte::libre (x, rang);
        if (k.size() > 1)
            k.erase (k.begin() + i);
    });
}

void Courbes::ajouter (juce::Point<float> s, bool libre, bool surTrait)
{
    const float p = pEn (aimant (ctx, s.x / w(), libre)), y = valeurEn (s.y);
    const auto dernier = std::exchange (dernierClic, depart);
    if (const auto* q = ctx.pts (rang))
        for (int i = 0; i < (int) q->size(); ++i)
            // La grille a pu poser le point loin de la souris : un second clic au meme endroit le reprend, il n'en empile pas un
            // autre. Loin du trait, plus haut ou plus bas, c'est une coupure nette, voulue.
            if (const auto& o = (*q)[(size_t) i]; std::abs (o.p - p) < 1.0e-6f
                && (surTrait || std::abs (yDe (o.y) - yDe (y)) <= 12.0f || (i == ctx.ajoute && ctx.rangPoints == rang && depart.getDistanceFrom (dernier) < 6.0f)))
            {
                ctx.rangPoints = rang;
                ctx.points = { i };
                return;
            }
    int place = 0;
    ctx.changer ([&] (Etat& x)
    {
        auto& q = Contexte::libre (x, rang);
        place = (int) (std::upper_bound (q.begin(), q.end(), p, [] (float v, const Point& o) { return v < o.p; }) - q.begin());
        q.insert (q.begin() + place, { p, y, place > 0 ? q[(size_t) place - 1].t : 0.0f });
    });
    ctx.ajoute = place;
    ctx.dateAjout = juce::Time::getMillisecondCounter();
    ctx.rangPoints = rang;
    ctx.points = { place };
}

/** Garde les points utiles d'un trace (Douglas-Peucker). */
static void simplifier (const std::vector<juce::Point<float>>& o, size_t a, size_t b, float seuil, std::vector<juce::Point<float>>& r)
{
    float d = 0;
    size_t k = a;
    for (size_t i = a + 1; i < b; ++i)
    {
        const float t = (o[i].x - o[a].x) / juce::jmax (1.0e-6f, o[b].x - o[a].x);
        if (const float e = std::abs (o[i].y - (o[a].y + (o[b].y - o[a].y) * t)); e > d)
        {
            d = e;
            k = i;
        }
    }
    if (d < seuil || k == a)
        return r.push_back (o[b]);
    simplifier (o, a, k, seuil, r);
    simplifier (o, k, b, seuil, r);
}

void Courbes::finirCrayon (bool marches)
{
    const int lg = getWidth();
    std::vector<float> v ((size_t) lg + 1, -1.0f);
    for (size_t i = 0; i < trace.size(); ++i)
    {
        const auto a = trace[i > 0 ? i - 1 : 0], b = trace[i];
        const int x0 = juce::jlimit (0, lg, juce::roundToInt (a.x)), x1 = juce::jlimit (0, lg, juce::roundToInt (b.x)), s = x1 >= x0 ? 1 : -1;
        for (int z = x0;; z += s)
        {
            v[(size_t) z] = x0 == x1 ? b.y : a.y + (b.y - a.y) * (float) (z - x0) / (float) (x1 - x0);
            if (z == x1)
                break;
        }
    }
    int i0 = 0, i1 = lg;
    while (i0 < lg && v[(size_t) i0] < 0)
        ++i0;
    while (i1 > i0 && v[(size_t) i1] < 0)
        --i1;
    trace.clear();
    const float cx = ctx.e().centre * w();
    Courbe neuf;
    if (marches)
    {
        const double pas = ctx.vue.grille / ctx.e().mesures, c0 = ctx.e().centre;
        for (int n = (int) std::floor ((i0 / (double) w() - c0) / pas + 1.0e-6); c0 + n * pas < juce::jmax (i0 + 1, i1) / (double) w(); ++n)
        {
            const double a = juce::jmax (0.0, c0 + n * pas), z = juce::jmin (1.0, c0 + (n + 1) * pas);
            if ((z - a) * w() <= 1)
                continue;
            const float y = valeurEn (v[(size_t) juce::jlimit (i0, i1, juce::roundToInt ((a + z) * .5 * w()))]);
            neuf.push_back ({ pEn (a), y, 0 });
            neuf.push_back ({ pEn (z), y, 0 });
        }
    }
    else
    {
        const int ic = juce::roundToInt (cx);
        std::vector<juce::Point<float>> o, r;
        for (int z = i0; z <= i1; ++z)
            o.push_back ({ (float) z, v[(size_t) z] });
        r.push_back (o[0]);
        if (i0 < ic && i1 > ic) // un point pile sur la ligne centrale
        {
            simplifier (o, 0, (size_t) (ic - i0), 2.2f, r);
            simplifier (o, (size_t) (ic - i0), o.size() - 1, 2.2f, r);
        }
        else if (o.size() > 1)
            simplifier (o, 0, o.size() - 1, 2.2f, r);
        for (auto z : r)
            neuf.push_back ({ juce::roundToInt (z.x) == ic ? 0.0f : pEn (z.x / w()), valeurEn (z.y), 0 });
    }
    if (neuf.empty())
        return;
    ctx.oublierPoints();
    ctx.changer ([&] (Etat& x)
    {
        auto& q = Contexte::libre (x, rang);
        Courbe n;
        for (const auto& o : q)
            if (o.p < neuf.front().p - 1.0e-6f)
                n.push_back (o);
        if (! n.empty())
            n.back().t = 0;
        n.insert (n.end(), neuf.begin(), neuf.end());
        for (const auto& o : q)
            if (o.p > neuf.back().p + 1.0e-6f)
                n.push_back (o);
        q = n;
    });
}

void Courbes::coller (const Courbe& q)
{
    if (q.empty() || ! ctx.existe (rang))
        return;
    if (const auto* l = ctx.lane (rang); l != nullptr && l->liens[(size_t) l->act].actif())
        return;
    const double a = survolee() ? aimant (ctx, souris.x / w(), false) : 0.0;
    Courbe n;
    for (const auto& o : q)
        if (const double u = a + o.p; u <= 1 + 1.0e-6)
            n.push_back ({ pEn (juce::jmin (1.0, u)), o.y, o.t });
    if (n.empty())
        return;
    int de = 0;
    ctx.changer ([&] (Etat& x)
    {
        auto& c0 = Contexte::libre (x, rang);
        Courbe r;
        for (const auto& o : c0)
            if (o.p < n.front().p)
                r.push_back (o);
        de = (int) r.size();
        r.insert (r.end(), n.begin(), n.end());
        for (const auto& o : c0)
            if (o.p > n.back().p)
                r.push_back (o);
        c0 = r;
    });
    ctx.rangPoints = rang;
    ctx.points.clear();
    for (int i = 0; i < (int) n.size(); ++i)
        ctx.points.insert (de + i);
}

// Les actions gardent le contexte, pas ce composant : la lane peut etre reconstruite pendant que le menu est ouvert.
void Courbes::menu (juce::Point<float> s)
{
    ctx.choisir (rang);
    juce::PopupMenu q;
    const auto* l = ctx.lane (rang);
    const auto* k = ctx.pts (rang);
    const int pt = k != nullptr ? proche (*k, s) : -1, i = k != nullptr ? segmentEn (*k, pEn (s.x / w())) : -1;
    if (pt >= 0 && k->size() > 1)
        q.addItem ("Supprimer le point", [&ctx = ctx, rang = rang, pt] { if (! ctx.existe (rang)) return; ctx.oublierPoints(); ctx.changer ([&] (Etat& x) { auto& z = Contexte::libre (x, rang); if (pt < (int) z.size()) z.erase (z.begin() + pt); }); });
    else if (i >= 0 && std::abs ((*k)[(size_t) i].t) > 1.0e-3f)
        q.addItem ("Segment droit", [&ctx = ctx, rang = rang, i] { if (! ctx.existe (rang)) return; ctx.changer ([&] (Etat& x) { auto& z = Contexte::libre (x, rang); if (i < (int) z.size()) z[(size_t) i].t = 0; }); });
    const bool lie = l != nullptr && l->liens[(size_t) l->act].actif();
    if (lie)
        q.addItem (fr ("Délier (garder la forme)"), [&ctx = ctx, rang = rang, id = l->act] { ctx.delier (rang, id); });
    else
        q.addSubMenu ("Formes", ctx.menuFormes (rang));
    if (l != nullptr)
    {
        q.addSubMenu (fr ("Lier à une courbe maîtresse"), ctx.menuLier (rang, l->act));
        q.addSeparator();
        q.addItem ("Supprimer l'automation de " + transi::nomDe (l->act), l->automatise (l->act), false, [&ctx = ctx, rang = rang, id = l->act] { ctx.retirer (rang, id); });
        q.addItem (fr ("Réinitialiser toutes les automations de ") + ctx.nom (rang), [&ctx = ctx, rang = rang] { ctx.retirerTout (rang); });
    }
    ctx.ouvrir (q);
}
} // namespace transi::vue
