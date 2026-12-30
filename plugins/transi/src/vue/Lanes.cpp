#include "Lanes.h"

namespace transi::vue
{
void Nombre::paint (juce::Graphics& g)
{
    g.setColour (c::text);
    g.setFont (droz::ui::body (13.0f));
    g.drawText (texte (lire()), getLocalBounds(), juce::Justification::centred, false);
    const float y = (float) getHeight() - 3.0f, tirets[] { 1.5f, 2.0f };
    g.setColour (c::dim);
    g.drawDashedLine ({ 4.0f, y, (float) getWidth() - 4.0f, y }, tirets, 2, 1.0f);
}
void Nombre::mouseDown (const juce::MouseEvent& e)
{
    depart = lire();
    bouge = false;
    juce::ignoreUnused (e);
}
void Nombre::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;
    bouge = true;
    ecrire (juce::jlimit (0.0f, 1.0f, depart - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1000.0f : 170.0f)));
    repaint();
}
void Nombre::mouseUp (const juce::MouseEvent&)
{
    if (std::exchange (bouge, false))
        fini();
}
void Nombre::mouseDoubleClick (const juce::MouseEvent&)
{
    ecrire (defaut);
    fini();
}

// ----------------------------------------------------------------
int Puce::largeur() const { return largeurTexte (droz::ui::body (13.0f), texte) + 24 + (verrouillee ? 14 : 0) + (croix ? 18 : 4); }
void Puce::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const bool survol = isMouseOver (true);
    g.setColour (active ? couleur : survol ? c::dim : c::line);
    g.drawRoundedRectangle (r.reduced (.5f), m::corner, 1.0f);
    const auto d = r.removeFromLeft (20).withSizeKeepingCentre (8, 8);
    g.setColour (couleur);
    if (liee)
        g.drawEllipse (d.reduced (.75f), 1.5f);
    else
        g.fillEllipse (d);
    if (croix)
    {
        const auto x = r.removeFromRight (18).getCentre();
        const bool vif = survol && getMouseXYRelative().x > getWidth() - 20;
        g.setColour (vif ? c::text : c::dim);
        g.drawLine (x.x - 3, x.y - 3, x.x + 3, x.y + 3, 1.3f);
        g.drawLine (x.x - 3, x.y + 3, x.x + 3, x.y - 3, 1.3f);
    }
    if (verrouillee)
        dessinerCadenas (g, r.removeFromRight (14).withSizeKeepingCentre (10, 11), c::accent, true);
    g.setColour (active || survol ? c::text : c::dim);
    g.setFont (droz::ui::body (13.0f));
    g.drawText (texte, r, juce::Justification::centredLeft, false);
}
void Puce::mouseUp (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || ! getLocalBounds().contains (e.getPosition()))
        return;
    if (croix && (e.x > getWidth() - 20 || e.mods.isCtrlDown() || e.mods.isCommandDown()))
        retirer();
    else
        choisir();
}

// ---------------------------------------------------------------- fader
Fader::Fader (Contexte& contexte, int i) : SansClicDroit<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight), ctx (contexte), uid (i), id (i == uidMaster ? (int) m_in : (int) out)
{
    setRange (0, 1);
    setTextBoxStyle (juce::Slider::TextBoxRight, false, 62, 20);
    textFromValueFunction = [this] (double v)
    {
        const auto* l = ctx.lane (uid);
        return l != nullptr && l->automatise (id) ? juce::String ("courbe") : texteDe (id, (float) v);
    };
    valueFromTextFunction = [this] (const juce::String& t) { return (double) normeDepuisTexte (id, t); };
    setDoubleClickReturnValue (true, norme (id, 0));
    setWantsKeyboardFocus (false);
    setSliderSnapsToMousePosition (false);
    onValueChange = [this] { ctx.p.modifier ([this] (Etat& x) { if (auto* l = x.lane (uid)) l->v[(size_t) id] = (float) getValue(); }); ctx.suite(); };
    onDragEnd = [this] { ctx.fini(); };
    synchroniser();
}
void Fader::synchroniser()
{
    const auto* l = ctx.lane (uid);
    if (l == nullptr)
        return;
    const bool a = l->automatise (id);
    if (! isMouseButtonDown())
        setValue (l->v[(size_t) id], juce::dontSendNotification);
    setEnabled (! a);
    setTooltip (a ? transi::nomDe (id) + fr (" suit une courbe : elle se règle dans le dessin.")
                  : (uid == uidMaster ? fr ("Volume : l'Entrée du master") : fr ("Volume de la lane, après ses effets (Sortie)")) + fr (". Double-clic : 0 dB."));
    updateText();
}

float Fader::xNiveau() const { return niveau < .001f ? 0.0f : (float) getPositionOfValue (juce::jlimit (0.0f, 1.0f, norme (id, juce::Decibels::gainToDecibels (niveau)))); }
void Fader::mesurer()
{
    const float x = xNiveau();
    niveau = juce::jmax (ctx.p.niveau (uid), niveau * .87f);
    if (std::abs (xNiveau() - x) >= .5f)
        repaint();
}
void Fader::paint (juce::Graphics& g)
{
    juce::Slider::paint (g);
    const float x0 = (float) getPositionOfValue (0), x = xNiveau(), zero = (float) getPositionOfValue (norme (id, 0)), y = (float) getHeight() - 4;
    if (x <= x0)
        return;
    g.setColour (c::evolution);
    g.fillRect (x0, y, juce::jmin (x, zero) - x0, 3.0f);
    if (x > zero) // au-dessus de 0 dB
    {
        g.setColour (c::accent);
        g.fillRect (zero, y, x - zero, 3.0f);
    }
}

// ---------------------------------------------------------------- une ligne
Rangee::Rangee (Contexte& contexte, ListeLanes& l0, int r) : rang (r), dessin (contexte, r, r < 0 ? contexte.e().maitresses[(size_t) Contexte::maitresse (r)].ouverte : contexte.lane (r)->ouverte), ctx (contexte), liste (l0)
{
    const auto* l = ctx.lane (rang);
    const bool ouvre = ouverte(), verrou = l != nullptr ? l->verrou : ctx.e().maitresses[(size_t) Contexte::maitresse (rang)].verrou;
    addAndMakeVisible (dessin);
    fleche = std::make_unique<Discret> (Discret::Dessin::fleche, "Replier", ouvre ? "Replier" : "Ouvrir");
    fleche->setToggleState (ouvre, juce::dontSendNotification);
    fleche->onClick = [this] { plier(); };
    addAndMakeVisible (*fleche);
    if (rang > 0)
        setTooltip (fr ("Glisser pour déplacer la lane. Double-clic sur le nom : renommer. Alt + molette : sa hauteur, jusqu'à la replier. Clic droit : réinitialiser ses automations, dupliquer, supprimer."));

    auto bouton = [this] (const juce::String& t, const juce::String& bulle, bool on, std::function<void()> f)
    {
        auto b = std::make_unique<Bouton> (t);
        b->setTooltip (bulle);
        b->setToggleState (on, juce::dontSendNotification);
        b->onClick = std::move (f);
        b->setWantsKeyboardFocus (false);
        return b;
    };
    auto ajoute = [this] (juce::OwnedArray<juce::Component>& o, std::unique_ptr<juce::Component> x, int largeur)
    {
        x->setSize (largeur, 22);
        addAndMakeVisible (*x);
        o.add (x.release());
    };
    if (rang > 0)
    {
        ajoute (tete, bouton ("M", l->on ? "Couper la lane" : fr ("Lane coupée : elle ne coûte rien"), ! l->on, [this] { ctx.changerLane (rang, [] (Lane& x) { x.on = ! x.on; }); }), 22);
        ajoute (tete, bouton ("S", fr ("Solo : seules les lanes en solo s'entendent, même coupées par M"), l->solo, [this] { ctx.changerLane (rang, [] (Lane& x) { x.solo = ! x.solo; }); }), 22);
    }
    {
        auto b = std::make_unique<Discret> (Discret::Dessin::cadenas, "Cadenas", verrou ? fr ("Verrouillé : aucun random n'y touche") : fr ("Protéger des randoms"));
        b->setToggleState (verrou, juce::dontSendNotification);
        b->onClick = [this]
        {
            if (ctx.existe (rang))
                ctx.changer ([this] (Etat& x) { bool& v = rang < 0 ? x.maitresses[(size_t) Contexte::maitresse (rang)].verrou : x.lane (rang)->verrou; v = ! v; });
        };
        ajoute (tete, std::move (b), 18);
    }
    if (l != nullptr)
    {
        auto b = std::make_unique<DeLane>();
        b->setTooltip (fr ("Random des automations de cette lane seulement. Clic droit : automations, source ou tout."));
        b->setEnabled (! verrou);
        b->setWantsKeyboardFocus (false);
        b->onClick = [this] { ctx.tirer (rang, Contexte::Quoi::automations); };
        ajoute (tete, std::move (b), 24);
    }
    {
        auto b = std::make_unique<Discret> (Discret::Dessin::points, "Actions", fr ("Autres actions (aussi au clic droit) : réinitialiser les automations, dupliquer, supprimer"));
        b->onClick = [this, q = b.get()] { ctx.ouvrir (ctx.menuLane (rang), q); };
        ajoute (tete, std::move (b), 20);
    }

    if (ouvre)
    {
        if (rang > 0)
            for (auto t : typesDeLane)
            {
                types.push_back (bouton (nomType (t), "Source de la lane", l->type == t, [this, t] { ctx.oublierPoints(); ctx.vue.onglet = 0; ctx.vue.module = -1; const auto* s = ctx.blocChoisi (rang); ctx.changerLane (rang, [t, num = s != nullptr ? s->num : 0] (Lane& x) { changerType (x, t, num); }); }));
                addAndMakeVisible (*types.back());
            }
        if (l != nullptr)
        {
            fader = std::make_unique<Fader> (ctx, rang);
            addAndMakeVisible (*fader);
            const auto id = l->act;
            const auto lien = l->liens[(size_t) id];
            for (int i : reglagesDe (l->type))
                if (l->automatise (i) || i == id)
                {
                    auto q = std::make_unique<Puce>();
                    q->texte = transi::nomDe (i);
                    q->couleur = couleurDe (i);
                    q->liee = l->liens[(size_t) i].actif();
                    q->active = i == id;
                    q->verrouillee = l->verrous[(size_t) i];
                    q->croix = l->automatise (i);
                    q->setTooltip (q->liee ? "Suit " + ctx.e().maitresses[(size_t) l->liens[(size_t) i].m].nom : q->croix ? fr ("Courbe dessinée. Croix ou Ctrl + clic : la supprimer") : fr ("Pas encore de courbe : clique dans le dessin"));
                    q->choisir = [this, i] { ctx.montrer (rang, i, false); };
                    q->retirer = [this, i] { ctx.retirer (rang, i); };
                    const int lg = q->largeur();
                    ajoute (puces, std::move (q), lg);
                }
            auto b = bouton ("+ Automation", fr ("Automatiser un autre réglage"), false, {});
            b->onClick = [this, q = b.get()] { ctx.ouvrir (ctx.menuReglages (rang, [&x = ctx, r1 = rang] (int i) { x.montrer (r1, i, true); }), q); };
            ajoute (puces, std::move (b), largeurBouton ("+ Automation"));
            if (lien.actif())
            {
                for (int bout = 0; bout < 2; ++bout)
                {
                    auto n = std::make_unique<Nombre>();
                    n->setTooltip (bout == 0 ? fr ("Valeur quand la courbe maîtresse est en bas. Glisser") : fr ("Valeur quand la courbe maîtresse est en haut. Glisser"));
                    n->defaut = (float) bout;
                    n->lire = [this, id, bout] { const auto* z = ctx.lane (rang); return z == nullptr ? 0.0f : bout == 0 ? z->liens[(size_t) id].a : z->liens[(size_t) id].b; };
                    n->ecrire = [this, id, bout] (float v) { ctx.p.modifier ([&] (Etat& x) { if (auto* z = x.lane (rang)) { auto& k = z->liens[(size_t) id]; (bout == 0 ? k.a : k.b) = v; k.hasard = false; } }); dessin.repaint(); };
                    n->fini = [this] { ctx.fini(); };
                    n->texte = [this, id, bout] (float v) { const auto* z = ctx.lane (rang); return z == nullptr ? juce::String() : (bout == 0 ? fr ("de ") : fr ("à ")) + ctx.texte (*z, id, v); };
                    ajoute (puces, std::move (n), 96);
                }
                ajoute (puces, bouton ("Inverser", fr ("Échanger le minimum et le maximum"), false, [this, id] { ctx.changerLane (rang, [id] (Lane& x) { auto& k = x.liens[(size_t) id]; std::swap (k.a, k.b); k.hasard = false; }); }), largeurBouton ("Inverser"));
                ajoute (puces, bouton (fr ("Délier"), "Garder la forme en courbe libre", false, [this, id] { ctx.delier (rang, id); }), largeurBouton (fr ("Délier")));
            }
            else
            {
                auto k = bouton ("Lier", fr ("Suivre une courbe maîtresse"), false, {});
                k->onClick = [this, id, q = k.get()] { ctx.ouvrir (ctx.menuLier (rang, id), q); };
                ajoute (puces, std::move (k), largeurBouton ("Lier"));
            }
        }
        else
        {
            const int mi = Contexte::maitresse (rang);
            ctx.e().chaque ([&] (const Lane& x)
            {
                for (int i : reglagesDe (x.type))
                    if (x.liens[(size_t) i].m == mi)
                    {
                        auto q = std::make_unique<Puce>();
                        q->texte = nomLane (ctx.e(), x) + " : " + transi::nomDe (i);
                        q->couleur = couleurDe (i);
                        q->liee = true;
                        q->setTooltip (fr ("Aller à ce réglage. Croix ou Ctrl + clic : le délier, il reprend la valeur de son potard"));
                        q->retirer = [this, u = x.uid, i] { ctx.retirer (u, i); };
                        q->choisir = [this, u = x.uid, i] { ctx.montrer (u, i, false); };
                        const int lg = q->largeur();
                        ajoute (puces, std::move (q), lg);
                    }
            });
            auto b = bouton (fr ("+ Lier un réglage"), fr ("Faire suivre cette courbe par un réglage"), false, {});
            b->onClick = [this, mi, q = b.get()]
            {
                juce::PopupMenu menu;
                ctx.e().chaque ([&] (const Lane& x)
                {
                    menu.addSubMenu (nomLane (ctx.e(), x), ctx.menuReglages (x.uid, [&k = ctx, u = x.uid, mi] (int i) { k.lier (u, i, mi); }));
                });
                ctx.ouvrir (menu, q);
            };
            ajoute (puces, std::move (b), largeurBouton (fr ("+ Lier un réglage")));
            auto h = bouton ("Lier au hasard", fr ("Des réglages pris au hasard dans tout le projet suivent cette courbe : la jauge du random dit combien, 1 par 10 %, 15 au plus. Recliquer remplace ceux du tirage d'avant. Ce que tu as lié, dessiné ou verrouillé ne bouge pas."), false, {});
            h->onClick = [this, mi, q = h.get()]
            {
                if (ctx.dose() <= 0)
                    return ctx.annoncer (*q, fr ("La jauge du random est à 0 % : rien ne change."));
                const int libres = nbLibres (ctx.e(), mi);
                ctx.oublierPoints();
                ctx.changer ([&] (Etat& x) { x = lierAuHasard (x, mi, (float) ctx.dose(), ctx.graine()); });
                int n = 0;
                ctx.e().chaque ([&] (const Lane& x) { for (const auto& k : x.liens) n += k.m == mi && k.hasard ? 1 : 0; });
                if (libres == 0)
                    return ctx.annoncer (*q, fr ("Plus aucun réglage de libre : tous sont déjà liés, dessinés ou verrouillés. Rien n'a bougé. Délie quelques réglages (leur croix), ou ajoute une lane ou un effet."));
                if (n < nbLiensAuHasard ((float) ctx.dose()))
                    return ctx.annoncer (*q, fr (n > 1 ? "Il ne restait que " : "Il ne restait qu'") + juce::String (n) + fr (n > 1 ? " réglages de libres : ils suivent cette courbe." : " réglage de libre : il suit cette courbe."));
                ctx.dire (juce::String (n) + fr (n > 1 ? " réglages liés au hasard." : " réglage lié au hasard."));
            };
            ajoute (puces, std::move (h), largeurBouton ("Lier au hasard"));
        }
        if (l == nullptr || ! l->liens[(size_t) l->act].actif())
        {
            auto f = bouton ("Formes", fr ("Montée, chute, saccade, miroir..."), false, {});
            f->onClick = [this, q = f.get()] { ctx.ouvrir (ctx.menuFormes (rang), q); };
            ajoute (puces, std::move (f), largeurBouton ("Formes"));
        }
        if (l != nullptr)
        {
            auto f = bouton ("Presets", fr ("Poser plusieurs courbes d'un coup, calées sur la ligne centrale. Seuls les réglages du preset sont remplacés. Enregistre aussi les tiennes."), false, {});
            f->onClick = [this, q = f.get()] { ctx.ouvrir (ctx.menuAutomations (rang), q); };
            ajoute (puces, std::move (f), largeurBouton ("Presets"));
        }
    }
    // Un clic droit n'importe ou sur la lane ouvre son menu ; le dessin ouvert a le sien, plus complet
    addMouseListener (&oreille, true);
}

// L'etat peut changer sous la fenetre (annuler, projet recharge) : jusqu'a la reconstruction, une lane disparue ne repond plus.
bool Rangee::ouverte() const { return ! ctx.existe (rang) ? false : rang < 0 ? ctx.e().maitresses[(size_t) Contexte::maitresse (rang)].ouverte : ctx.lane (rang)->ouverte; }

void Rangee::plier()
{
    if (! ctx.existe (rang))
        return;
    ctx.p.montrer ([this] (Etat& x) { bool& o = rang < 0 ? x.maitresses[(size_t) Contexte::maitresse (rang)].ouverte : x.lane (rang)->ouverte; o = ! o; });
    ctx.vue.rang = rang;
    ctx.suite();
}

int Rangee::ranger (int largeur, bool poser)
{
    int x = largeurTete + 7, y = 5;
    for (auto* q : puces)
    {
        if (x + q->getWidth() > largeur - 6 && x > largeurTete + 7)
        {
            x = largeurTete + 7;
            y += 26;
        }
        if (poser)
            q->setTopLeftPosition (x, y);
        x += q->getWidth() + 5;
    }
    return y + 26;
}
int Rangee::hauteurPour (int largeur) { return ouverte() ? ranger (largeur, false) + (rang < 0 ? ctx.e().maitresses[(size_t) Contexte::maitresse (rang)].hauteur : ctx.lane (rang)->hauteur) : 32; }

void Rangee::resized()
{
    auto t = getLocalBounds().removeFromLeft (largeurTete).reduced (6, 5).withHeight (22);
    fleche->setBounds (t.removeFromLeft (18));
    int lg = 0;
    for (auto* q : tete)
        lg += q->getWidth() + 2;
    auto d = t.removeFromRight (lg);
    for (auto* q : tete)
    {
        q->setTopLeftPosition (d.getX() + 2, d.getY());
        d.removeFromLeft (q->getWidth() + 2);
    }
    zoneNom = t.withTrimmedLeft (4);
    int xt = 8;
    for (auto& b : types)
    {
        const int l = largeurBouton (b->getButtonText()) - 5; // les quatre tiennent dans la tete
        b->setBounds (xt, 34, l, 22);
        xt += l + 2;
    }
    if (fader != nullptr)
        fader->setBounds (8, types.empty() ? 36 : 62, largeurTete - 18, 20);
    auto z = getLocalBounds().withTrimmedLeft (largeurTete + 1);
    dessin.setBounds (ouverte() ? z.withTrimmedTop (ranger (getWidth(), true)) : z);
}

void Rangee::paint (juce::Graphics& g)
{
    const auto* l = ctx.lane (rang);
    if (! ctx.existe (rang))
        return;
    const bool choisie = ctx.vue.rang == rang;
    g.setColour (c::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), m::corner);
    if (choisie || rang < 0)
    {
        g.setColour (choisie ? c::accent : c::variation);
        g.fillRect (0, 0, 2, getHeight());
    }
    g.setColour (c::background);
    g.fillRect (largeurTete, 0, 1, getHeight());
    const float al = l != nullptr && ! l->on && ! l->solo ? .4f : 1.0f;
    const auto f = droz::ui::body (14.0f);
    const auto n = ctx.nom (rang);
    int liens = 0;
    if (l == nullptr)
        ctx.e().chaque ([&] (const Lane& x) { for (const auto& k : x.liens) liens += k.m == Contexte::maitresse (rang) ? 1 : 0; });
    const auto sous = l == nullptr ? juce::String (liens) + (liens > 1 ? fr (" liés") : fr (" lié")) : rang == uidMaster ? juce::String ("effets") : nomType (l->type);
    auto place = zoneNom;
    if (l != nullptr && l->couleur >= 0)
    {
        g.setColour (teinte (*l, c::dim).withMultipliedAlpha (al));
        g.fillEllipse (place.removeFromLeft (8).toFloat().withSizeKeepingCentre (8, 8));
        place.removeFromLeft (5);
    }
    g.setFont (f);
    g.setColour ((rang < 0 ? c::variation : c::text).withMultipliedAlpha (al));
    g.drawText (n, place, juce::Justification::centredLeft, true);
    const int lg = largeurTexte (f, n) + 7;
    if (place.getWidth() - lg > 24)
    {
        g.setFont (droz::ui::body (12.0f));
        g.setColour (c::dim.withMultipliedAlpha (al));
        g.drawText (sous, place.withTrimmedLeft (lg), juce::Justification::centredLeft, true);
    }
}

/** La lane ou l'on travaille : un fin lisere clair, en plus du trait orange. */
void Rangee::paintOverChildren (juce::Graphics& g)
{
    if (ctx.vue.rang != rang)
        return;
    g.setColour (c::text.withMultipliedAlpha (.35f));
    g.drawRect (getLocalBounds().withTrimmedLeft (2), 1);
}

void Rangee::mouseDown (const juce::MouseEvent& e)
{
    if (! ctx.existe (rang))
        return;
    if (e.mods.isPopupMenu())
    {
        if (dynamic_cast<DeLane*> (e.eventComponent) != nullptr)
        {
            if (e.eventComponent->isEnabled())
                ctx.ouvrir (ctx.menuDe (rang), e.eventComponent);
        }
        else if (e.eventComponent != &dessin || ! ouverte())
        {
            ctx.choisir (rang);
            ctx.ouvrir (ctx.menuLane (rang));
        }
        return;
    }
    if (e.eventComponent == this)
        ctx.choisir (rang);
}
void Rangee::mouseDrag (const juce::MouseEvent& e)
{
    if (e.eventComponent != this || rang <= 0 || e.mods.isPopupMenu() || e.getMouseDownX() > largeurTete)
        return;
    if (std::abs (e.getDistanceFromDragStartY()) > 5)
        porte = true;
    if (porte)
    {
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        liste.viser (rang, e.getEventRelativeTo (&liste).y);
    }
}
void Rangee::mouseUp (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;
    if (std::exchange (porte, false))
    {
        setMouseCursor (juce::MouseCursor::NormalCursor);
        liste.poser (rang);
    }
    else if (e.eventComponent == &dessin && ! ouverte())
        plier();
}
void Rangee::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.eventComponent == this && rang > 0 && zoneNom.contains (e.getPosition()))
        renommer();
}

void Rangee::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d)
{
    if (! e.mods.isAltDown())
        return Component::mouseWheelMove (e, d); // la pile defile
    if (d.isInertial || e.mods.isAnyMouseButtonDown())
        return; // l'elan d'un defilement, ou un geste en cours : on n'y touche pas
    const float sens = d.isReversed ? -1.0f : 1.0f;
    const auto maintenant = juce::Time::getMillisecondCounter();
    auto* qui = this;
    if (maintenant - liste.dateMolette < 400)
        if (auto* q = liste.rangee (liste.molette))
            qui = q;
    liste.molette = qui->rang;
    liste.dateMolette = maintenant;
    qui->grandir (sens * (std::abs (d.deltaY) > std::abs (d.deltaX) ? d.deltaY : d.deltaX) * 160.0f);
}

void Rangee::grandir (float d)
{
    if (! ctx.existe (rang))
        return;
    constexpr float seuil = 12.0f; // un vrai cran de molette, pas un frolement du pave tactile
    if (d * cran < 0)
        cran = 0;
    cran += d;
    const int hauteur = rang < 0 ? ctx.e().maitresses[(size_t) Contexte::maitresse (rang)].hauteur : ctx.lane (rang)->hauteur;
    if (! ouverte() || (hauteur <= hauteurMin && cran < 0))
    {
        if (ouverte() ? cran <= -seuil : cran >= seuil)
        {
            cran = 0;
            plier();
        }
        return;
    }
    const int pas = (int) cran;
    cran -= (float) pas;
    if (pas == 0)
        return;
    ctx.p.montrer ([&] (Etat& x)
    {
        int& h = rang < 0 ? x.maitresses[(size_t) Contexte::maitresse (rang)].hauteur : x.lane (rang)->hauteur;
        h = juce::jlimit (hauteurMin, hauteurMax, h + pas);
    });
    liste.ranger (liste.getWidth());
}

void Rangee::renommer()
{
    if (rang <= 0 || ! ctx.existe (rang))
        return;
    nom = std::make_unique<juce::TextEditor>();
    nom->setFont (droz::ui::body (13.0f));
    nom->setText (ctx.nom (rang), false);
    nom->setInputRestrictions (24);
    nom->setBounds (zoneNom.expanded (2, 0));
    nom->setTooltip ("Vide : son nom suit sa place");
    addAndMakeVisible (*nom);
    nom->selectAll();
    nom->grabKeyboardFocus();
    auto finir = [this] (bool garder)
    {
        if (nom == nullptr)
            return;
        auto vieux = std::shared_ptr<juce::TextEditor> (std::move (nom));
        const auto t = vieux->getText().trim();
        vieux->setVisible (false);
        juce::MessageManager::callAsync ([vieux] {}); // detruit apres son propre evenement
        if (garder)
            ctx.changer ([&] (Etat& x)
            {
                if (x.lane (rang) == nullptr)
                    return;
                auto& l = *x.lane (rang);
                l.nom = {};
                if (t != nomLane (x, l))
                    l.nom = t;
            });
        repaint();
    };
    nom->onReturnKey = [finir] { finir (true); };
    nom->onFocusLost = [finir] { finir (true); };
    nom->onEscapeKey = [finir] { finir (false); };
}

// ---------------------------------------------------------------- la pile
ListeLanes::ListeLanes (Contexte& contexte) : ctx (contexte), maitresse (fr ("+ Courbe maîtresse"))
{
    nouvelle.setTooltip (fr ("Ajouter une lane (10 au plus)"));
    maitresse.setTooltip (fr ("Une courbe que plusieurs réglages suivent, chacun avec son minimum, son maximum et son sens (4 au plus)"));
    replier.setTooltip ("Refermer toutes les lanes");
    for (auto* b : { &nouvelle, &maitresse, &replier })
    {
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (b);
    }
    nouvelle.onClick = [this]
    {
        juce::PopupMenu menu;
        for (auto t : typesDeLane)
            menu.addItem (nomType (t), [&x = ctx, t]
            {
                const int uid = x.e().uidLibre();
                x.oublierPoints();
                x.vue.onglet = 0;
                x.vue.module = -1;
                x.changer ([&] (Etat& e)
                {
                    if ((int) e.lanes.size() >= Etat::maxLanes)
                        return;
                    auto l = nouvelleLane (t, uid);
                    l.ouverte = true;
                    l.fx[fxFiltre] = true;
                    if (t == Type::audio)
                        l.blocs.clear(); // vide : on y depose ses sons
                    else
                        l.courbes[vol] = { { -1, 0, 0 }, { 0, norme (vol, 0), 0 }, { 1, 0, 0 } };
                    e.lanes.push_back (l);
                });
                x.vue.rang = uid;
                x.montrerRang (uid);
            });
        ctx.ouvrir (menu, &nouvelle);
    };
    maitresse.onClick = [this]
    {
        ctx.oublierPoints();
        ctx.changer ([] (Etat& e)
        {
            Maitresse x;
            x.nom = "M" + juce::String ((int) e.maitresses.size() + 1);
            x.pts = { { -1, 0, .25f }, { 0, 1, -.3f }, { 1, 0, 0 } };
            x.ouverte = true;
            if ((int) e.maitresses.size() < Etat::maxMaitresses)
                e.maitresses.push_back (x);
        });
        ctx.vue.rang = Contexte::rangMaitresse ((int) ctx.e().maitresses.size() - 1);
        ctx.montrerRang (ctx.vue.rang);
    };
    replier.onClick = [this]
    {
        ctx.p.montrer ([] (Etat& e) { e.chaque ([] (Lane& l) { l.ouverte = false; }); for (auto& x : e.maitresses) x.ouverte = false; });
        ctx.suite();
    };
}

void ListeLanes::construire()
{
    rangees.clear();
    std::vector<int> ordre;
    for (int i = 0; i < (int) ctx.e().maitresses.size(); ++i)
        ordre.push_back (Contexte::rangMaitresse (i));
    for (const auto& l : ctx.e().lanes)
        ordre.push_back (l.uid);
    ordre.push_back (uidMaster);
    for (int r : ordre)
    {
        rangees.push_back (std::make_unique<Rangee> (ctx, *this, r));
        addAndMakeVisible (*rangees.back());
    }
    nouvelle.setEnabled ((int) ctx.e().lanes.size() < Etat::maxLanes);
    maitresse.setEnabled ((int) ctx.e().maitresses.size() < Etat::maxMaitresses);
}

void ListeLanes::ranger (int largeur)
{
    int y = 0;
    for (auto& r : rangees)
    {
        const int h = r->hauteurPour (largeur);
        r->setBounds (0, y, largeur, h);
        y += h + 4;
    }
    int x = 0;
    for (auto* b : { &nouvelle, &maitresse, &replier })
    {
        const int lg = largeurBouton (b->getButtonText()) + 6;
        b->setBounds (x, y + 2, lg, m::row);
        x += lg + 6;
    }
    setSize (largeur, y + m::row + 6);
}

Rangee* ListeLanes::rangee (int rang) const
{
    for (auto& r : rangees)
        if (r->rang == rang)
            return r.get();
    return nullptr;
}
Rangee* ListeLanes::rangeeEn (juce::Point<int> p) const
{
    for (auto& r : rangees)
        if (r->getBounds().contains (p))
            return r.get();
    return nullptr;
}
void ListeLanes::bougerTete (double u)
{
    for (auto& r : rangees)
        r->dessin.bougerTete (u);
}

void ListeLanes::curseurs()
{
    for (auto& r : rangees)
        r->dessin.curseur (juce::ModifierKeys::getCurrentModifiers());
}

void ListeLanes::viser (int rang, int y)
{
    juce::ignoreUnused (rang);
    int k = 0;
    for (const auto& l : ctx.e().lanes)
        if (const auto* r = rangee (l.uid); r != nullptr && y > r->getBounds().getCentreY())
            ++k;
    if (auto* v = findParentComponentOfClass<juce::Viewport>()) // pres d'un bord, la pile defile
    {
        const int yv = y - v->getViewPositionY();
        if (yv < 24)
            v->setViewPosition (0, juce::jmax (0, v->getViewPositionY() - 10));
        else if (yv > v->getHeight() - 24)
            v->setViewPosition (0, v->getViewPositionY() + 10);
    }
    if (k != cible)
    {
        cible = k;
        repaint();
    }
}
void ListeLanes::poser (int rang)
{
    const int k = std::exchange (cible, -1);
    repaint();
    if (k < 0)
        return;
    ctx.changer ([&] (Etat& e)
    {
        int de = 0;
        while (de < (int) e.lanes.size() && e.lanes[(size_t) de].uid != rang)
            ++de;
        if (de >= (int) e.lanes.size())
            return;
        auto l = e.lanes[(size_t) de];
        e.lanes.erase (e.lanes.begin() + de);
        e.lanes.insert (e.lanes.begin() + juce::jlimit (0, (int) e.lanes.size(), k > de ? k - 1 : k), l);
    });
}

void ListeLanes::paintOverChildren (juce::Graphics& g)
{
    if (cible >= 0)
    {
        const auto& ls = ctx.e().lanes;
        const auto* r = rangee (cible < (int) ls.size() ? ls[(size_t) cible].uid : uidMaster);
        if (r != nullptr)
        {
            g.setColour (c::accent);
            g.fillRect (0, juce::jmax (0, r->getY() - 3), getWidth(), 2);
        }
    }
    if (const auto* r = rangee (depot))
    {
        g.setColour (c::accent);
        g.drawRect (r->getBounds(), 2);
        const auto z = r->dessin.getBounds() + r->getPosition();
        g.fillRect (z.getX() + (int) (depotU * z.getWidth()), z.getY(), 2, z.getHeight());
    }
    else if (depot == rangVide)
    {
        const auto z = getLocalBounds().removeFromBottom (m::row + 6).withTrimmedLeft (maitresse.getRight() + 130);
        g.setColour (c::accent);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (fr ("Lâche ici : une nouvelle lane avec ce son"), z, juce::Justification::centredLeft, true);
        g.fillRect (0, z.getY() - 1, getWidth(), 2);
    }
}
} // namespace transi::vue
