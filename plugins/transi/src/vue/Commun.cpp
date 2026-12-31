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
        case Dessin::croix:
            g.setColour (gris);
            g.drawLine (centre.x - 5, centre.y - 5, centre.x + 5, centre.y + 5, 1.6f);
            g.drawLine (centre.x - 5, centre.y + 5, centre.x + 5, centre.y - 5, 1.6f);
            break;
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
    if ((id == l1_spd && l.ch[chLfo1Sync] == 1) || (id == l2_spd && l.ch[chLfo2Sync] == 1))
        return fr (divisions()[(size_t) divisionDe (y)].nom);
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

juce::Colour teinte (const Lane& l, juce::Colour sinon) { return l.couleur >= 0 ? c::track (l.couleur) : sinon; }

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

static std::unique_ptr<juce::Drawable> pastille (juce::Colour coul, bool creuse = false)
{
    auto d = std::make_unique<juce::DrawablePath>();
    juce::Path q;
    q.addEllipse (0, 0, 8, 8);
    q.addRectangle (-4, -4, 0.01f, 0.01f); // marge : la pastille reste petite
    q.addRectangle (12, 12, 0.01f, 0.01f);
    d->setPath (q);
    if (creuse)
    {
        d->setFill (juce::Colours::transparentBlack);
        d->setStrokeFill (coul);
        d->setStrokeType (juce::PathStrokeType (1.6f));
    }
    else
        d->setFill (coul);
    return d;
}

static void ligne (juce::PopupMenu& menu, const juce::String& t, std::function<void()> f, juce::Colour coul = {}, bool actif = true, bool coche = false, bool creuse = false)
{
    juce::PopupMenu::Item i (t);
    i.action = std::move (f);
    i.isEnabled = actif;
    i.isTicked = coche;
    if (! coul.isTransparent())
        i.image = pastille (coul, creuse);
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
        // pastille pleine : deja une courbe ; creuse : il suit une courbe maitresse ; aucune : libre
        juce::PopupMenu s;
        int dessines = 0, lies = 0;
        for (int i : reglagesDe (l->type))
            if (automatisable (i) && reglage (i).famille == fam)
            {
                const bool lie = l->liens[(size_t) i].actif(), a = l->automatise (i);
                lies += lie ? 1 : 0;
                dessines += a && ! lie ? 1 : 0;
                ligne (s, transi::nomDe (i), [f, i] { f (i); }, a ? couleurDe (fam) : juce::Colour(), true, false, lie);
            }
        s.setLookAndFeel (&editeur.getLookAndFeel());
        const int n = dessines + lies;
        menu.addSubMenu (nomDe (fam) + (n > 0 ? "  (" + juce::String (n) + ")" : juce::String()), s, true, pastille (couleurDe (fam).withMultipliedAlpha (n > 0 ? 1.0f : .3f), dessines == 0 && lies > 0));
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

// ---------------------------------------------------------------- presets d'automation
void Contexte::poserAutomations (int uid, const Automation& a)
{
    if (lane (uid) == nullptr)
        return;
    oublierPoints();
    int n = 0;
    changerLane (uid, [&] (Lane& l) { n = appliquer (l, a); });
    dire (n == 0 ? fr ("Rien à poser ici : cette lane n'a pas ces réglages.") : a.nom + fr (" : ") + juce::String (n) + fr (n > 1 ? " courbes posées. Les autres automations n'ont pas bougé." : " courbe posée. Les autres automations n'ont pas bougé."));
}

juce::PopupMenu Contexte::menuAutomations (int uid)
{
    juce::PopupMenu menu;
    const auto* l = lane (uid);
    if (l == nullptr)
        return menu;
    menu.addSectionHeader ("Usine");
    for (const auto& a : automationsUsine())
        ligne (menu, a.nom, [this, uid, &a] { poserAutomations (uid, a); });
    menu.addSectionHeader ("User");
    const auto persos = Bibliotheque::automationsPerso();
    juce::PopupMenu renommage, suppression;
    for (const auto& f : persos)
    {
        const auto n = f.getFileNameWithoutExtension();
        ligne (menu, n, [this, uid, f]
        {
            Automation a;
            if (Bibliotheque::lireAutomation (f, a))
                poserAutomations (uid, a);
            else
                dire (fr ("Fichier illisible : ") + f.getFileName());
        });
        ligne (renommage, n, [this, f, n]
        {
            demanderNom ("Renommer", n, [this, f] (const juce::String& neuf)
            {
                const auto cible = Bibliotheque::fichierAutomation (neuf);
                if (cible.exists() && cible != f)
                    return fr ("Ce nom est déjà pris.");
                if (! f.moveFileTo (cible))
                    return fr ("Écriture impossible.");
                dire (fr ("Renommé."));
                return juce::String();
            });
        });
        ligne (suppression, n, [this, f, n] { dire (f.moveToTrash() ? n + fr (" est à la corbeille.") : fr ("Suppression impossible.")); });
    }
    bool a = false;
    for (int i : reglagesDe (l->type))
        a = a || (l->automatise (i) && automatisable (i));
    ligne (menu, fr ("Enregistrer les automations de cette lane..."), [this, uid]
    {
        demanderNom ("Enregistrer les automations", {}, [this, uid] (const juce::String& nom)
        {
            const auto* q = lane (uid);
            const auto f = Bibliotheque::fichierAutomation (nom);
            if (q == nullptr)
                return fr ("Cette lane n'existe plus.");
            if (f.exists())
                return fr ("Ce nom est déjà pris.");
            if (! Bibliotheque::ecrireAutomation (f, automationsDe (e(), *q, nom)))
                return fr ("Écriture impossible dans ") + f.getParentDirectory().getFullPathName();
            dire (nom + fr (" enregistré dans User."));
            return juce::String();
        });
    }, {}, a);
    for (auto* m : { &renommage, &suppression })
        m->setLookAndFeel (&editeur.getLookAndFeel());
    menu.addSubMenu ("Renommer", renommage, ! persos.empty());
    menu.addSubMenu ("Supprimer", suppression, ! persos.empty());
    ligne (menu, "Ouvrir le dossier User", [] { const auto d = Bibliotheque::dossierAutomations(); d.createDirectory(); d.startAsProcess(); });
    return menu;
}

// ---------------------------------------------------------------- lane audio
bool Contexte::bords (const RefSample& s, double& a, double& b) const
{
    const auto q = p.banque.son (s.id);
    if (q == nullptr)
        return false;
    a = e().centre + s.temps / (e().mesures * temps4);
    b = a + Bloc (s, q->secondes(), p.bpm()).longueur / e().duree (p.bpm());
    return true;
}

const RefSample* Contexte::blocChoisi (int uid) const noexcept
{
    const auto* l = lane (uid);
    if (l == nullptr || l->type != Type::audio || l->blocs.empty())
        return nullptr;
    const auto* s = vue.rang == uid ? blocDe (*l, vue.bloc) : nullptr;
    return s != nullptr ? s : &l->blocs.front();
}

void Contexte::choisirBloc (int uid, int num)
{
    choisir (uid);
    if (std::exchange (vue.bloc, num) != num)
        suite();
}

void Contexte::ouvrirSource (int uid, int num)
{
    choisir (uid);
    vue.bloc = num;
    vue.onglet = 0;
    vue.module = -1;
    suite();
}

int Contexte::blocEn (int uid, double u) const
{
    const auto* l = lane (uid);
    if (l == nullptr)
        return 0;
    double a, b;
    auto dedans = [&] (const RefSample& s) { return bords (s, a, b) && u > a && u < b; };
    if (const auto* s = blocChoisi (uid); s != nullptr && dedans (*s))
        return s->num;
    for (const auto& s : l->blocs)
        if (dedans (s))
            return s.num;
    return 0;
}

void Contexte::couper (int uid, double u)
{
    const auto* l = lane (uid);
    if (l == nullptr || l->type != Type::audio)
        return;
    const auto* s = blocDe (*l, blocEn (uid, u));
    double a, b;
    RefSample g, d;
    if (s == nullptr || ! bords (*s, a, b) || ! couperBloc (*s, p.banque.son (s->id)->secondes(), p.bpm(), (u - a) * e().duree (p.bpm()), g, d))
        return dire (fr ("Rien à couper ici : pose la tête de lecture sur un sample."));
    if ((int) l->blocs.size() >= maxBlocs)
        return dire (fr ("Cette lane est pleine : 64 samples."));
    d.num = numLibre (*l);
    changerLane (uid, [&, num = s->num] (Lane& x)
    {
        if (auto* q = blocDe (x, num))
        {
            *q = g;
            x.blocs.push_back (d);
            rangerBlocs (x);
        }
    });
    vue.rang = uid;
    vue.bloc = d.num;
    dire (fr ("Sample coupé en deux."));
}

void Contexte::dupliquerSuite (int uid)
{
    const auto* s = blocChoisi (uid);
    double a, b;
    if (s == nullptr || ! bords (*s, a, b))
        return;
    if (b > .998)
        return dire (fr ("Plus de place après ce sample : il va jusqu'à la fin de la transition."));
    if ((int) lane (uid)->blocs.size() >= maxBlocs)
        return dire (fr ("Cette lane est pleine : 64 samples."));
    auto d = *s;
    d.temps = (b - e().centre) * e().mesures * temps4;
    int num = 0;
    changerLane (uid, [&] (Lane& x) { num = ajouterBloc (x, d, p.banque.durees(), p.bpm()); });
    vue.rang = uid;
    vue.bloc = num;
    dire (fr ("Sample répété juste après."));
}

void Contexte::supprimerBloc (int uid, int num)
{
    changerLane (uid, [num] (Lane& x) { std::erase_if (x.blocs, [num] (const RefSample& s) { return s.num == num; }); });
}

juce::String Contexte::sonDe (int uid) const
{
    const auto* l = lane (uid);
    if (l == nullptr)
        return {};
    if (l->type == Type::audio)
        return blocChoisi (uid) != nullptr ? blocChoisi (uid)->id : juce::String();
    return l->type == Type::grain ? l->smp.id : l->type == Type::noise ? l->perso : juce::String();
}

bool Contexte::remplacerSon (int uid, const Echantillon& s)
{
    juce::String erreur;
    const auto id = p.banque.prendre (s, erreur);
    const auto* l = lane (uid);
    if (id.isEmpty() || l == nullptr)
    {
        dire (erreur);
        return false;
    }
    if (l->type == Type::audio)
    {
        const auto* b = blocChoisi (uid);
        if (b == nullptr)
            return poserSon (s, uid, Type::audio, vue.debut);
        changerBloc (uid, b->num, [&] (RefSample& x) { x.id = id; });
    }
    else
        changerLane (uid, [&] (Lane& x) { (x.type == Type::noise ? x.perso : x.smp.id) = id; });
    dire (erreur.isNotEmpty() ? erreur : p.banque.nomDe (id));
    return true;
}

void Contexte::parcourir (int uid, int d)
{
    const auto* l = lane (uid);
    if (l == nullptr)
        return;
    const auto id = sonDe (uid);
    if (l->type == Type::noise && id.isEmpty())
    {
        const int n = nomsChoix (chNoise).size();
        return changerLane (uid, [=] (Lane& x) { x.ch[chNoise] = (x.ch[chNoise] + d + n) % n; });
    }
    const auto tous = samples();
    const auto chemin = p.banque.fichierDe (id);
    int k = d > 0 ? -1 : (int) tous.size();
    for (int i = 0; i < (int) tous.size(); ++i)
        if (id.isNotEmpty() && (tous[(size_t) i].id == id || (chemin.isNotEmpty() && tous[(size_t) i].fichier.getFullPathName() == chemin)))
            k = i;
    const int n = (int) tous.size();
    for (int essais = 0; essais < juce::jmin (n, 20); ++essais) // un fichier illisible se saute
        if (k = (k + d + n) % n; remplacerSon (uid, tous[(size_t) k]))
            return;
}

void Contexte::auHasard (int uid)
{
    const auto* l = lane (uid);
    if (l == nullptr)
        return;
    auto tous = samples();
    const auto id = sonDe (uid);
    // pitchs verrouilles : la meme tonalite, ou aucune
    const bool garde = e().verrouPitch && id.isNotEmpty();
    const int cle = garde ? cleAGarder (*l, id, cles()) : -1;
    std::erase_if (tous, [&] (const auto& s) { return (id.isNotEmpty() && s.id == id) || (garde && ! vaAvec (cle, p.banque.cleTirage (s))); });
    for (int essais = 0; essais < 20 && ! tous.empty(); ++essais) // un fichier illisible se saute
    {
        const auto i = (std::ptrdiff_t) (graine() % (juce::uint32) tous.size());
        if (remplacerSon (uid, tous[(size_t) i]))
        {
            if (garde)
                p.montrer ([&] (Etat& x) { if (auto* z = x.lane (uid)) z->accord = { sonDe (uid), cle }; });
            return;
        }
        tous.erase (tous.begin() + i);
    }
    if (tous.empty())
        dire (fr ("Aucun autre sample possible."));
}

juce::PopupMenu Contexte::menuBloc (int uid, int num, double u)
{
    juce::PopupMenu menu;
    const auto* l = lane (uid);
    const auto* s = l != nullptr ? blocDe (*l, num) : nullptr;
    double a, b;
    if (s == nullptr || ! bords (*s, a, b))
        return menu;
    auto sur = [this, uid, num] (std::function<void (RefSample&)> f) { return [this, uid, num, f] { changerBloc (uid, num, f); }; };
    const double bpm = p.bpm();
    ligne (menu, "Couper ici (Ctrl + E)", [this, uid, u] { couper (uid, u); }, {}, u > a && u < b);
    ligne (menu, fr ("Dupliquer à la suite (Ctrl + D)"), [this, uid] { dupliquerSuite (uid); });
    ligne (menu, "Supprimer (Suppr)", [this, uid, num] { supprimerBloc (uid, num); });
    menu.addSeparator();
    ligne (menu, fr ("À l'envers (R)"), sur ([] (RefSample& x) { retournerBloc (x); }), {}, true, s->envers);
    ligne (menu, "Boucle", sur ([] (RefSample& x) { bouclerBloc (x, ! x.boucle); }), {}, true, s->boucle);
    ligne (menu, fr ("Warp : la durée ne dépend plus du pitch, et suit le tempo"), sur ([bpm] (RefSample& x) { warperBloc (x, ! x.warp, bpm); }), {}, true, s->warp);
    ligne (menu, fr ("Vitesse d'origine"), sur ([bpm] (RefSample& x) { x.vitesse = 1; x.tempo = bpm; }), {}, std::abs (s->vitesseA (bpm) / s->etire() - 1) > 1.0e-4);
    menu.addSeparator();
    ligne (menu, "Enlever les fondus", sur ([] (RefSample& x) { x.fondus = { 0, 0 }; x.pentes = { 0, 0 }; }), {}, s->fondus[0] > 0 || s->fondus[1] > 0);
    ligne (menu, "Reprendre le fichier entier", sur ([] (RefSample& x) { bouclerBloc (x, false); x.depart = 0; x.fin = 1; }), {}, s->boucle || s->depart > 0 || s->fin < 1);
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
            x = varierSources (x, graine(), p.banque.tirables (sonsUtiles (x)), uid, cles());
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
    ligne (menu, source ? juce::String ("Source") : l->type == Type::audio ? fr ("Source (pas sur une lane audio : Sample au hasard)") : fr ("Source (le master n'en a pas)"), [this, uid] { tirer (uid, Quoi::source); }, {}, source);
    ligne (menu, "Tout", [this, uid] { tirer (uid, Quoi::tout); });
    if (l->type == Type::audio)
        ligne (menu, "Sample au hasard", [this, uid] { auHasard (uid); });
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
    juce::PopupMenu teintes;
    teintes.setLookAndFeel (&editeur.getLookAndFeel());
    static const char* noms[nbCouleurs] { "Teinte 1", "Teinte 2", "Teinte 3", "Teinte 4", "Teinte 5", "Teinte 6", "Teinte 7", "Teinte 8" };
    ligne (teintes, "Aucune", [this, rang] { changerLane (rang, [] (Lane& x) { x.couleur = -1; }); }, {}, true, l.couleur < 0);
    for (int i = 0; i < nbCouleurs; ++i)
        ligne (teintes, noms[i], [this, rang, i] { changerLane (rang, [i] (Lane& x) { x.couleur = i; }); }, c::track (i), true, false);
    menu.addSubMenu ("Couleur", teintes, true, l.couleur >= 0 ? pastille (c::track (l.couleur)) : nullptr);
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
