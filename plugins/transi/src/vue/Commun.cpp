#include "Commun.h"
#include "Courbes.h"

namespace transi::vue
{
juce::Colour couleurDe (Famille f)
{
    switch (f)
    {
        case Famille::niveau: return c::text;
        case Famille::pan: case Famille::eq: return c::track (1);
        case Famille::pitch: return c::hauteur;
        case Famille::source: case Famille::comp: return c::track (3);
        case Famille::filtre: return c::accent;
        case Famille::crush: return c::track (6);
        case Famille::disto: return c::evolution;
        case Famille::multibande: return c::track (2);
        case Famille::delai: return c::track (4);
        case Famille::reverb: return c::track (7);
        case Famille::lfo: return c::track (5);
    }
    return c::text;
}

juce::String nomDe (Famille f)
{
    switch (f)
    {
        case Famille::niveau: return "Niveau";
        case Famille::pan: return "Espace";
        case Famille::eq: return "EQ";
        case Famille::pitch: return "Pitch";
        case Famille::source: return "Source";
        case Famille::comp: return "Compression";
        case Famille::filtre: return "Filtre";
        case Famille::crush: return "Crush";
        case Famille::disto: return "Distorsion";
        case Famille::multibande: return "Multibande";
        case Famille::delai: return fr ("Délai");
        case Famille::reverb: return "Reverb";
        case Famille::lfo: return "Mouvement";
    }
    return {};
}

void dessinerCadenas (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour couleur, bool ferme)
{
    const float u = r.getHeight() / 14.0f, x = r.getCentreX(), y = r.getY();
    g.setColour (couleur);
    const juce::Rectangle<float> corps (x - 4.5f * u, y + 6.0f * u, 9.0f * u, 6.5f * u);
    if (ferme)
        g.fillRoundedRectangle (corps, u);
    else
        g.drawRoundedRectangle (corps, u, 1.2f);
    juce::Path anse;
    anse.startNewSubPath (x - 2.5f * u, y + 6.0f * u);
    anse.lineTo (x - 2.5f * u, y + 4.0f * u);
    anse.addCentredArc (x, y + 4.0f * u, 2.5f * u, 2.5f * u, 0, -juce::MathConstants<float>::halfPi, ferme ? juce::MathConstants<float>::halfPi : 0.9f);
    if (ferme)
        anse.lineTo (x + 2.5f * u, y + 6.0f * u);
    g.strokePath (anse, juce::PathStrokeType (1.2f));
}

int largeurTexte (const juce::Font& f, const juce::String& t) { return juce::GlyphArrangement::getStringWidthInt (f, t); }
int largeurBouton (const juce::String& t) { return largeurTexte (droz::ui::caps (10.0f), droz::ui::upper (t)) + 18; }

// ----------------------------------------------------------------
Discret::Discret (Dessin d, const juce::String& nom, const juce::String& bulle) : juce::Button (nom), dessin (d)
{
    setTooltip (bulle);
    setWantsKeyboardFocus (false);
}

void Discret::paintButton (juce::Graphics& g, bool survol, bool)
{
    const auto r = getLocalBounds().toFloat();
    const bool on = getToggleState();
    const float al = isEnabled() ? 1.0f : 0.35f;
    const auto gris = (survol ? c::text : c::dim).withMultipliedAlpha (al);
    const auto centre = r.getCentre();
    switch (dessin)
    {
        case Dessin::cadenas:
            dessinerCadenas (g, r.withSizeKeepingCentre (11, 12), on ? c::accent : gris.withMultipliedAlpha (survol ? 1.0f : 0.5f), on);
            break;
        case Dessin::fleche:
        {
            juce::Path q;
            q.addTriangle (-3.0f, -4.0f, -3.0f, 4.0f, 3.5f, 0.0f);
            g.setColour (gris);
            g.fillPath (q, juce::AffineTransform::rotation (on ? juce::MathConstants<float>::halfPi : 0.0f).translated (centre));
            break;
        }
        case Dessin::points:
            g.setColour (gris);
            for (int i = -1; i <= 1; ++i)
                g.fillEllipse (centre.x + 4.5f * (float) i - 1.3f, centre.y - 1.3f, 2.6f, 2.6f);
            break;
        case Dessin::pastille:
        {
            const auto q = r.withSizeKeepingCentre (11, 11);
            g.setColour (on ? c::accent.withMultipliedAlpha (al) : gris.withMultipliedAlpha (0.8f));
            if (on)
                g.fillEllipse (q);
            else
                g.drawEllipse (q.reduced (0.75f), 1.5f);
            break;
        }
        case Dessin::vague:
        {
            const auto cadre = r.reduced (0.5f);
            const auto coul = on ? couleur : gris;
            g.setColour (survol ? c::dim : on ? couleur : c::line);
            g.drawRoundedRectangle (cadre, m::corner, 1.0f);
            juce::Path q;
            q.startNewSubPath (centre.x - 8, centre.y + 2);
            q.cubicTo (centre.x - 5, centre.y - 7, centre.x - 2, centre.y - 4, centre.x, centre.y);
            q.cubicTo (centre.x + 2, centre.y + 4, centre.x + 5, centre.y + 7, centre.x + 8, centre.y - 2);
            g.setColour (coul);
            g.strokePath (q, juce::PathStrokeType (1.4f));
            break;
        }
        case Dessin::texte:
            g.setColour (on ? c::accent : gris);
            g.setFont (droz::ui::body (13.0f));
            g.drawText (getButtonText(), getLocalBounds(), juce::Justification::centred, true);
            break;
    }
}

// ---------------------------------------------------------------- contexte
bool Contexte::existe (int rang) const noexcept { return rang < 0 ? maitresse (rang) < (int) e().maitresses.size() : e().lane (rang) != nullptr; }

juce::String Contexte::nom (int rang) const
{
    if (! existe (rang))
        return {};
    return rang < 0 ? "Courbe " + e().maitresses[(size_t) maitresse (rang)].nom : nomLane (e(), *lane (rang));
}

const Courbe* Contexte::pts (int rang) const noexcept
{
    if (! existe (rang))
        return nullptr;
    if (rang < 0)
        return &e().maitresses[(size_t) maitresse (rang)].pts;
    const auto& l = *lane (rang);
    const auto& q = l.courbes[(size_t) l.act];
    return l.liens[(size_t) l.act].actif() || q.empty() ? nullptr : &q;
}

Courbe& Contexte::libre (Etat& e, int rang)
{
    if (rang < 0)
        return e.maitresses[(size_t) maitresse (rang)].pts;
    auto& l = *e.lane (rang);
    auto& q = l.courbes[(size_t) l.act];
    if (q.empty())
        q = { { -1, l.v[(size_t) l.act], 0 }, { 1, l.v[(size_t) l.act], 0 } };
    l.tirees[(size_t) l.act].clear(); // retouchee a la main : un random ne la remplace plus
    return q;
}

juce::Colour Contexte::couleur (int rang) const { return rang < 0 ? c::variation : couleurDe (lane (rang)->act); }

juce::String Contexte::texte (const Lane& l, int id, float y) const
{
    if ((id == dl_time && l.ch[chDelaiSync] == 1) || (id == r_pre && l.ch[chPreSync] == 1))
        return ccb::DelayProcessor::divisions()[(size_t) ccb::DelayProcessor::nearestDivision (juce::jmax (8.0f, vraie (id, y)), p.bpm())].name;
    return texteDe (id, y);
}
juce::String Contexte::ecrit (int rang, float y) const
{
    return rang < 0 ? juce::String (juce::roundToInt (y * 100.0f)) + " %" : texte (*lane (rang), lane (rang)->act, y);
}
float Contexte::lu (int rang, float pos) const
{
    if (rang < 0)
        return lire (e().maitresses[(size_t) maitresse (rang)].pts, pos);
    const auto& l = *lane (rang);
    return valeur (e(), l, l.act, pos, l.v[(size_t) l.act]);
}

juce::uint32 Contexte::graine() { return (juce::uint32) juce::Random::getSystemRandom().nextInt(); }

void Contexte::choisir (int rang)
{
    if (vue.rang == rang)
        return;
    vue.rang = rang;
    suite();
}

void Contexte::montrer (int uid, int id, bool creer)
{
    vue.rang = uid;
    oublierPoints();
    const auto* l = lane (uid);
    if (l == nullptr || ! automatisable (id))
        return;
    if (creer && ! l->automatise (id))
        changerLane (uid, [id] (Lane& x)
        {
            x.act = id;
            x.ouverte = true;
            x.courbes[(size_t) id] = { { -1, x.v[(size_t) id], 0 }, { 1, x.v[(size_t) id], 0 } };
            if (const int f = fxDe (id); f >= 0)
                x.fx[(size_t) f] = true;
        });
    else
    {
        p.montrer ([uid, id] (Etat& x) { auto& q = *x.lane (uid); q.act = id; q.ouverte = true; });
        suite();
    }
    if (montrerRang)
        montrerRang (uid);
}

void Contexte::retirer (int uid, int id)
{
    const auto* l = lane (uid);
    if (l == nullptr || ! l->automatise (id))
        return;
    oublierPoints();
    changerLane (uid, [id] (Lane& x) { retirerAutomation (x, id); });
    dire ("Automation de " + transi::nomDe (id) + fr (" supprimée. Annuler pour la retrouver."));
}

void Contexte::retirerTout (int uid)
{
    const auto* l = lane (uid);
    if (l == nullptr)
        return;
    int n = 0;
    for (int i : reglagesDe (l->type))
        n += l->automatise (i) ? 1 : 0;
    if (n == 0)
        return dire (nom (uid) + fr (" n'a pas d'automation."));
    oublierPoints();
    const auto qui = nom (uid);
    changerLane (uid, [] (Lane& x) { retirerAutomations (x); });
    dire (qui + fr (" : ") + (n == 1 ? fr ("1 automation retirée") : juce::String (n) + fr (" automations retirées")) + fr (". Annuler pour les retrouver."));
}

static void bornes (const Courbe* q, float& a, float& b)
{
    a = 1;
    b = 0;
    if (q != nullptr)
        for (const auto& x : *q)
        {
            a = juce::jmin (a, x.y);
            b = juce::jmax (b, x.y);
        }
}

static Maitresse nouvelleMaitresse (const Etat& e)
{
    Maitresse x;
    x.nom = "M" + juce::String ((int) e.maitresses.size() + 1);
    x.pts = { { -1, 0, .25f }, { 0, 1, -.3f }, { 1, 0, 0 } };
    x.ouverte = true;
    return x;
}

void Contexte::lier (int uid, int id, int k)
{
    if (lane (uid) == nullptr || ! automatisable (id)) // le menu est reste ouvert pendant que le projet changeait
        return;
    oublierPoints();
    changer ([=] (Etat& x)
    {
        auto& l = *x.lane (uid);
        const Courbe ex = l.liens[(size_t) id].actif() ? Courbe {} : l.courbes[(size_t) id];
        float a, b;
        bornes (ex.empty() ? nullptr : &ex, a, b);
        const bool forme = b - a > .05f;
        if (! forme)
        {
            const auto& q = reglage (id);
            a = q.auHasard() ? norme (id, q.r0) : 0.0f;
            b = q.auHasard() ? norme (id, q.r1) : 1.0f;
            if (id == vol)
            {
                a = 0;
                b = juce::jmax (l.v[vol], .5f);
            }
        }
        if (k >= (int) x.maitresses.size())
        {
            if ((int) x.maitresses.size() >= Etat::maxMaitresses)
                return;
            auto n = nouvelleMaitresse (x);
            if (forme)
            {
                n.pts = ex;
                for (auto& q : n.pts)
                    q.y = (q.y - a) / (b - a);
            }
            x.maitresses.push_back (n);
        }
        l.courbes[(size_t) id].clear();
        l.tirees[(size_t) id].clear();
        l.liens[(size_t) id] = { juce::jmin (k, (int) x.maitresses.size() - 1), a, b };
        l.act = id;
        if (const int f = fxDe (id); f >= 0)
            l.fx[(size_t) f] = true;
    });
}

void retirerLien (Etat& e, Lane& l, int id)
{
    auto& k = l.liens[(size_t) id];
    if (! k.actif())
        return;
    auto q = e.maitresses[(size_t) k.m].pts;
    for (auto& x : q)
        x.y = k.a + (k.b - k.a) * x.y;
    l.courbes[(size_t) id] = q;
    k = {};
}

void Contexte::delier (int uid, int id)
{
    if (lane (uid) == nullptr)
        return;
    oublierPoints();
    changer ([=] (Etat& x) { retirerLien (x, *x.lane (uid), id); });
}

void Contexte::poser (int rang, Courbe q)
{
    if (! existe (rang))
        return;
    oublierPoints();
    changer ([&] (Etat& x)
    {
        if (rang >= 0)
            x.lane (rang)->liens[(size_t) x.lane (rang)->act] = {};
        libre (x, rang) = std::move (q);
    });
}

// ---------------------------------------------------------------- menus
void Contexte::ouvrir (juce::PopupMenu menu, juce::Component* sous)
{
    auto o = juce::PopupMenu::Options().withParentComponent (&editeur).withDeletionCheck (editeur).withStandardItemHeight (24);
    menu.setLookAndFeel (&editeur.getLookAndFeel());
    if (sous != nullptr)
        o = o.withTargetComponent (sous);
    else
    {
        const auto q = juce::Desktop::getInstance().getMainMouseSource().getScreenPosition().toInt();
        o = o.withTargetScreenArea ({ q.x, q.y, 1, 1 });
    }
    menu.showMenuAsync (o);
}

static std::unique_ptr<juce::Drawable> pastille (juce::Colour coul)
{
    auto d = std::make_unique<juce::DrawablePath>();
    juce::Path q;
    q.addEllipse (0, 0, 8, 8);
    q.addRectangle (-4, -4, 0.01f, 0.01f); // marge : la pastille reste petite
    q.addRectangle (12, 12, 0.01f, 0.01f);
    d->setPath (q);
    d->setFill (coul);
    return d;
}

static void ligne (juce::PopupMenu& menu, const juce::String& t, std::function<void()> f, juce::Colour coul = {}, bool actif = true, bool coche = false)
{
    juce::PopupMenu::Item i (t);
    i.action = std::move (f);
    i.isEnabled = actif;
    i.isTicked = coche;
    if (! coul.isTransparent())
        i.image = pastille (coul);
    menu.addItem (std::move (i));
}

juce::PopupMenu Contexte::menuReglages (int uid, std::function<void (int)> f) const
{
    juce::PopupMenu menu, sous;
    const auto* l = lane (uid);
    if (l == nullptr)
        return menu;
    // un sous-menu par famille : la liste entiere fait jusqu'a 60 lignes
    std::vector<Famille> familles;
    for (int i : reglagesDe (l->type))
        if (automatisable (i) && std::find (familles.begin(), familles.end(), reglage (i).famille) == familles.end())
            familles.push_back (reglage (i).famille);
    for (auto fam : familles)
    {
        juce::PopupMenu s;
        for (int i : reglagesDe (l->type))
            if (automatisable (i) && reglage (i).famille == fam)
                ligne (s, transi::nomDe (i) + (l->liens[(size_t) i].actif() ? fr (" (lié)") : l->automatise (i) ? fr (" (dessiné)") : juce::String()), [f, i] { f (i); }, couleurDe (fam));
        s.setLookAndFeel (&editeur.getLookAndFeel());
        menu.addSubMenu (nomDe (fam), s, true, pastille (couleurDe (fam)));
    }
    return menu;
}

juce::PopupMenu Contexte::menuLier (int uid, int id)
{
    juce::PopupMenu menu;
    menu.addSectionHeader (transi::nomDe (id) + " suit");
    for (int k = 0; k < (int) e().maitresses.size(); ++k)
        ligne (menu, "Courbe " + e().maitresses[(size_t) k].nom, [=, this] { lier (uid, id, k); }, c::variation);
    if ((int) e().maitresses.size() < Etat::maxMaitresses)
        ligne (menu, fr ("Nouvelle courbe maîtresse"), [=, this] { lier (uid, id, Etat::maxMaitresses); });
    return menu;
}

juce::PopupMenu Contexte::menuFormes (int rang)
{
    juce::PopupMenu menu;
    if (! existe (rang))
        return menu;
    const auto* ex = pts (rang);
    float a, b;
    bornes (ex, a, b);
    if (! (b - a > .05f))
    {
        const bool v = rang >= 0 && (lane (rang)->act == vol || lane (rang)->act == out || lane (rang)->act == m_in);
        a = v || rang < 0 ? 0.0f : .15f;
        b = v ? norme (lane (rang)->act, 0) : rang < 0 ? 1.0f : .85f;
    }
    Courbe saccade;
    for (int i = 0; i < 8; ++i)
    {
        const float q = -1.0f + (float) i / 8.0f, h = a + (b - a) * (float) (i + 1) / 8.0f;
        for (const auto& x : { Point { q, h, 0 }, { q + .0625f, h, 0 }, { q + .0625f, a, 0 }, { q + .125f, a, 0 } })
            saccade.push_back (x);
    }
    saccade.push_back ({ 0, b, 0 });
    saccade.push_back ({ 1, a, 0 });
    const std::vector<std::pair<const char*, Courbe>> formes {
        { "Montée", { { -1, a, .25f }, { 0, b, 0 }, { 1, b, 0 } } },
        { "Chute", { { -1, b, 0 }, { 0, b, -.3f }, { 1, a, 0 } } },
        { "Montée puis chute", { { -1, a, .25f }, { 0, b, -.3f }, { 1, a, 0 } } },
        { "Montée, coupure nette", { { -1, a, .3f }, { 0, b, 0 }, { 0, a, 0 }, { 1, a, 0 } } },
        { "Creux au centre", { { -1, b, 0 }, { 0, a, 0 }, { 1, b, 0 } } },
        { "Saccade", saccade },
        { "Plat", { { -1, (a + b) * .5f, 0 }, { 1, (a + b) * .5f, 0 } } },
    };
    for (const auto& f : formes)
        ligne (menu, fr (f.first), [this, rang, q = f.second] { poser (rang, q); });
    if (ex != nullptr)
    {
        Courbe miroir, inverse = *ex;
        for (size_t i = ex->size(); i-- > 0;)
            miroir.push_back ({ -(*ex)[i].p, (*ex)[i].y, i > 0 ? -(*ex)[i - 1].t : 0.0f });
        for (auto& q : inverse)
            q.y = juce::jlimit (0.0f, 1.0f, a + b - q.y);
        menu.addSeparator();
        ligne (menu, fr ("Miroir (avant et après échangés)"), [this, rang, miroir] { poser (rang, miroir); });
        ligne (menu, fr ("Inverser (haut et bas échangés)"), [this, rang, inverse] { poser (rang, inverse); });
    }
    return menu;
}

// ---------------------------------------------------------------- lane audio
bool Contexte::bords (const RefSample& s, double& a, double& b) const
{
    const auto q = p.banque.son (s.id);
    if (q == nullptr)
        return false;
    a = e().centre + s.temps / (e().mesures * temps4);
    b = a + Bloc (s, q->secondes()).longueur / e().duree (p.bpm());
    return true;
}

void Contexte::ajouterApres (int uid, RefSample ici, RefSample apres, const juce::String& dit)
{
    if ((int) e().lanes.size() >= Etat::maxLanes)
        return dire (fr ("Déjà 10 lanes : supprimes-en une pour faire de la place."));
    oublierPoints();
    const int neuf = e().uidLibre();
    changer ([&] (Etat& x)
    {
        for (size_t i = 0; i < x.lanes.size(); ++i)
            if (x.lanes[i].uid == uid)
            {
                auto n = x.lanes[i]; // meme graine : ses LFO bougent comme dans la premiere
                x.lanes[i].smp = ici;
                n.uid = neuf;
                n.smp = apres;
                if (n.nom.isNotEmpty())
                    n.nom << " bis";
                x.lanes.insert (x.lanes.begin() + (int) i + 1, n);
                return;
            }
    });
    dire (dit);
}

double Contexte::placeCoupe (int uid, double u) const
{
    const auto* l = lane (uid);
    double a, b;
    if (l == nullptr || ! bords (l->smp, a, b))
        return u;
    const double q = grille (*this, u, juce::ModifierKeys::getCurrentModifiers().isAltDown());
    return q > a + 1.0e-6 && q < b - 1.0e-6 ? q : u;
}

void Contexte::couper (int uid, double u)
{
    const auto* l = lane (uid);
    double a, b;
    if (l == nullptr || l->type != Type::audio || ! bords (l->smp, a, b))
        return;
    RefSample g, d;
    if (! couperBloc (l->smp, p.banque.son (l->smp.id)->secondes(), p.bpm(), (u - a) * e().duree (p.bpm()), g, d))
        return dire (fr ("Rien à couper ici : place la souris ou la tête de lecture sur le sample."));
    ajouterApres (uid, g, d, fr ("Sample coupé : la suite est dans la lane du dessous, avec les mêmes effets."));
}

void Contexte::dupliquerSuite (int uid)
{
    const auto* l = lane (uid);
    double a, b;
    if (l == nullptr || l->type != Type::audio || ! bords (l->smp, a, b))
        return;
    if (b > .998)
        return dire (fr ("Plus de place après ce sample : il va jusqu'à la fin de la transition."));
    auto d = l->smp;
    d.temps = (b - e().centre) * e().mesures * temps4;
    ajouterApres (uid, l->smp, d, fr ("Sample répété juste après, dans la lane du dessous."));
}

juce::PopupMenu Contexte::menuBloc (int uid, double u)
{
    juce::PopupMenu menu;
    const auto* l = lane (uid);
    double a, b;
    if (l == nullptr || ! bords (l->smp, a, b))
        return menu;
    auto smp = [this, uid] (std::function<void (RefSample&)> f) { return [this, uid, f] { changerLane (uid, [&f] (Lane& x) { f (x.smp); }); }; };
    ligne (menu, "Couper en deux ici (Ctrl + E)", [this, uid, u] { couper (uid, u); }, {}, u > a && u < b);
    ligne (menu, fr ("Dupliquer à la suite (Ctrl + D)"), [this, uid] { dupliquerSuite (uid); });
    menu.addSeparator();
    ligne (menu, fr ("Boucler (tirer le bord droit pour l'allonger)"), smp ([] (RefSample& s) { bouclerBloc (s, ! s.boucle); }), {}, true, l->smp.boucle);
    ligne (menu, fr ("À l'envers"), smp ([] (RefSample& s) { retournerBloc (s); }), {}, true, l->smp.envers);
    menu.addSeparator();
    ligne (menu, "Enlever les fondus", smp ([] (RefSample& s) { s.fondus = { 0, 0 }; }), {}, l->smp.fondus[0] > 0 || l->smp.fondus[1] > 0);
    ligne (menu, "Reprendre le sample entier", smp ([] (RefSample& s) { bouclerBloc (s, false); s.depart = 0; s.fin = 1; }), {}, l->smp.boucle || l->smp.depart > 0 || l->smp.fin < 1);
    ligne (menu, fr ("Choisir un autre fichier..."), [this, uid] { chargerSon (uid); });
    return menu;
}

// ---------------------------------------------------------------- random d'une lane
void Contexte::tirer (int uid, Quoi q)
{
    const auto* l = lane (uid);
    if (l == nullptr || l->verrou)
        return;
    const float d = (float) dose();
    if (q != Quoi::source && d <= 0)
        return dire (fr ("La jauge du random est à 0 % : rien ne change."));
    oublierPoints();
    changer ([&] (Etat& x)
    {
        if (q != Quoi::automations)
            x = varierSources (x, graine(), p.banque.tous(), uid);
        if (q == Quoi::tout)
            x = varier (x, d, graine(), uid);
        if (q != Quoi::source)
            x = varierAutomations (x, d, graine(), uid);
    });
    dire ((q == Quoi::automations ? "Nouvelles automations dans " : q == Quoi::source ? "Nouvelle source dans " : fr ("Tout a varié dans ")) + nom (uid) + fr (". Rien d'autre ne bouge."));
}

juce::PopupMenu Contexte::menuDe (int uid)
{
    juce::PopupMenu menu;
    const auto* l = lane (uid);
    if (l == nullptr)
        return menu;
    const bool source = l->type != Type::master && l->type != Type::audio;
    menu.addSectionHeader ("Random de " + nom (uid));
    ligne (menu, "Automations", [this, uid] { tirer (uid, Quoi::automations); });
    ligne (menu, source ? juce::String ("Source") : l->type == Type::audio ? fr ("Source (jamais sur une lane audio)") : fr ("Source (le master n'en a pas)"), [this, uid] { tirer (uid, Quoi::source); }, {}, source);
    ligne (menu, "Tout", [this, uid] { tirer (uid, Quoi::tout); });
    return menu;
}

juce::PopupMenu Contexte::menuLane (int rang)
{
    juce::PopupMenu menu;
    if (! existe (rang))
        return menu;
    if (rang < 0)
    {
        const int k = maitresse (rang);
        ligne (menu, fr ("Supprimer (les réglages gardent leur forme)"), [this, k] { oublierPoints(); vue.rang = e().lanes[0].uid; changer ([k] (Etat& x) { retirerMaitresse (x, k); for (size_t i = 0; i < x.maitresses.size(); ++i) x.maitresses[i].nom = "M" + juce::String ((int) i + 1); }); });
        return menu;
    }
    const auto& l = *lane (rang);
    bool auto_ = false;
    for (int i : reglagesDe (l.type))
        auto_ = auto_ || l.automatise (i);
    ligne (menu, fr ("Réinitialiser toutes les automations"), [this, rang] { retirerTout (rang); }, {}, auto_);
    if (rang == uidMaster)
        return menu;
    menu.addSeparator();
    ligne (menu, "Renommer", [this, rang] { renommer (rang); });
    ligne (menu, "Dupliquer", [this, rang]
    {
        oublierPoints();
        const int uid = e().uidLibre();
        vue.rang = uid;
        changer ([=] (Etat& x)
        {
            for (size_t i = 0; i < x.lanes.size(); ++i)
                if (x.lanes[i].uid == rang)
                {
                    auto n = x.lanes[i];
                    n.uid = uid;
                    n.graine = uid;
                    n.solo = false;
                    if (n.nom.isNotEmpty())
                        n.nom << " bis";
                    x.lanes.insert (x.lanes.begin() + (int) i + 1, n);
                    return;
                }
        });
    }, {}, (int) e().lanes.size() < Etat::maxLanes);
    ligne (menu, "Supprimer", [this, rang]
    {
        oublierPoints();
        if (e().lanes.size() < 2)
            return;
        changer ([rang] (Etat& x) { x.lanes.erase (std::remove_if (x.lanes.begin(), x.lanes.end(), [rang] (const Lane& q) { return q.uid == rang; }), x.lanes.end()); });
    }, {}, e().lanes.size() > 1);
    return menu;
}
} // namespace transi::vue
