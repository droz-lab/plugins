#include "PluginEditor.h"

using namespace transi;
using namespace transi::vue;

// ---------------------------------------------------------------- regle
Regle::Regle (Contexte& contexte) : ctx (contexte)
{
    setTooltip (fr ("Clic : tête de lecture. Glisser : zone à écouter. Double-clic : tout. Triangle orange : la ligne centrale, à glisser."));
}
bool Regle::surCentre (juce::Point<float> s) const { return s.y < 18 && std::abs (s.x - juce::jlimit (7.0f, (float) getWidth() - 7, ctx.e().centre * (float) getWidth())) < 12; }

void Regle::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();
    if (const auto r = ctx.p.atelier.dernier())
        dessinerOnde (g, r->cretes, getLocalBounds().toFloat(), c::dim, .55f);
    dessinerFond (g, ctx, w, h, false);
    g.setFont (droz::ui::body (11.0f));
    g.setColour (c::dim);
    const float b = (float) ctx.e().mesures, c0 = ctx.e().centre * b;
    const int pas = b > 8 ? 2 : 1;
    for (int i = (int) std::ceil (-c0); c0 + (float) i <= b + .01f; ++i)
        if (i != 0 && i % pas == 0)
            g.drawText ((i > 0 ? "+" : "") + juce::String (i), juce::roundToInt ((c0 + (float) i) / b * w) + 4, 1, 30, 12, juce::Justification::centredLeft, false);
    const float x = juce::jlimit (7.0f, w - 7, ctx.e().centre * w), z = juce::jlimit (0.0f, w - 9, (float) ctx.vue.debut * w);
    juce::Path t, d;
    t.addTriangle (x - 7, 0, x + 7, 0, x, 11);
    g.setColour (c::accent);
    g.fillPath (t);
    d.addTriangle (z, h - 12, z + 9, h - 6, z, h);
    g.setColour (c::text);
    g.fillPath (d);
    if (tete >= 0 && tete <= 1)
        g.fillRect ((float) tete * w, 0.0f, 1.0f, h);
}
void Regle::mouseMove (const juce::MouseEvent& e) { setMouseCursor (surCentre (e.position) ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::PointingHandCursor); }
void Regle::mouseDown (const juce::MouseEvent& e)
{
    geste = e.mods.isPopupMenu() ? Geste::aucun : surCentre (e.position) ? Geste::centre : Geste::tete;
    depart = juce::jlimit (0.0, 1.0, (double) e.position.x / getWidth());
}
void Regle::mouseDrag (const juce::MouseEvent& e)
{
    const double u = juce::jlimit (0.0, 1.0, (double) e.position.x / getWidth());
    if (geste == Geste::centre)
    {
        const double quart = 4.0 * ctx.e().mesures, v = sansGrille (e.mods) ? u : juce::jlimit (0.0, 1.0, std::round (u * quart) / quart);
        ctx.p.modifier ([v] (Etat& x) { x.centre = (float) v; });
        getParentComponent()->repaint();
        return;
    }
    if (geste == Geste::tete && std::abs (e.getDistanceFromDragStartX()) > 5)
        geste = Geste::zone;
    if (geste != Geste::zone)
        return;
    const double a = aimant (ctx, depart, sansGrille (e.mods)), b = aimant (ctx, u, sansGrille (e.mods));
    if (std::abs (b - a) > .005)
    {
        ctx.vue.debut = juce::jmin (a, b);
        ctx.vue.fin = juce::jmax (a, b);
        getParentComponent()->repaint();
    }
}
void Regle::mouseUp (const juce::MouseEvent&)
{
    const auto g = std::exchange (geste, Geste::aucun);
    if (g == Geste::centre)
        return ctx.fini();
    if (g == Geste::aucun)
        return;
    if (g == Geste::tete)
    {
        ctx.vue.debut = juce::jmin (depart, .995);
        ctx.vue.fin = 1;
        if (std::abs (depart - ctx.e().centre) * getWidth() < 6 && ctx.e().centre < .99f)
            ctx.vue.debut = ctx.e().centre;
    }
    ctx.dire (g == Geste::zone ? fr ("Zone choisie : Jouer lit cette partie, Boucle la répète. Double-clic sur la règle pour tout reprendre.")
                               : fr ("Tête de lecture posée : Jouer part d'ici."));
    zoneChangee();
}
void Regle::mouseDoubleClick (const juce::MouseEvent&)
{
    geste = Geste::aucun;
    ctx.vue.debut = 0;
    ctx.vue.fin = 1;
    zoneChangee();
}

// ---------------------------------------------------------------- charge
Jauge::Jauge()
{
    setTooltip (fr ("Patch : la part d'un cœur du processeur que demande cette transition jouée par une note MIDI ; à partir de 70 %, elle risque de craquer. C'est une estimation, plutôt haute. "
                    "CPU : ce que le plugin prend en ce moment. Le bouton Jouer lit un son déjà calculé, il ne coûte presque rien."));
}
void Jauge::montrer (int nouveauPatch, int nouveauCpu)
{
    if (nouveauPatch == patch && nouveauCpu == cpu)
        return;
    patch = nouveauPatch;
    cpu = nouveauCpu;
    repaint();
}
void Jauge::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    auto un = [&] (const juce::String& nom, int v, int lg)
    {
        auto z = r.removeFromRight (lg);
        g.setColour (v >= 70 ? c::accent : c::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (v < 0 ? juce::String ("...") : juce::String (v) + " %", z.removeFromRight (42), juce::Justification::centredRight, false);
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (nom, z, juce::Justification::centredRight, false);
    };
    un ("CPU", cpu, 76);
    un ("PATCH", patch, 96);
}

// ---------------------------------------------------------------- aide
void PageAide::paint (juce::Graphics& g)
{
    g.fillAll (c::background.withAlpha (.92f));
    auto r = droz::ui::drawPanel (g, getLocalBounds().withSizeKeepingCentre (juce::jmin (getWidth() - 32, 860), juce::jmin (getHeight() - 16, 560)), "Les gestes");
    static const std::vector<std::pair<const char*, const char*>> lignes {
        { "Une note MIDI", "n'importe laquelle, lance la transition entière. Une nouvelle note la relance." },
        { "Clic dans une lane", "ajoute un point. Glisser dans le vide : sélection au rectangle." },
        { "Glisser un point", "le déplace, avec toute la sélection. Alt : sans la grille." },
        { "Double-clic sur un point", "le supprime (ou Suppr pour la sélection)." },
        { "Glisser la ligne", "monte ou descend le segment." },
        { "Alt", "clic : un point sans la grille. Glisser entre deux points : courbe le segment." },
        { "Deux points à la verticale", "coupure nette : amène un point contre son voisin." },
        { "Crayon (B)", "dessin à main levée. Maj : en marches, calées sur la grille. V revient aux points." },
        { "Règle du haut", "un clic pose la tête de lecture, glisser choisit une zone, double-clic revient à tout." },
        { "Glisser une lane", "par sa tête, change l'ordre. Double-clic sur son nom : renommer. Alt + molette : sa hauteur, jusqu'à la replier." },
        { "Clic droit sur une lane", "réinitialiser toutes ses automations, dupliquer, supprimer. Dans le dessin : formes et liens." },
        { "Bouton courbe", "sous un potard : crée ou montre sa courbe. Ctrl + clic ou clic droit : la supprime." },
        { "Potard", "glisser pour régler, double-clic : valeur par défaut, la valeur se tape au clavier." },
        { "Cadenas", "sur une lane, un réglage, un choix ou une courbe maîtresse : aucun random n'y touche." },
        { "Dés", "module : un autre son. Lane : ses automations ; clic droit : automations, source ou tout." },
        { "Fichier audio", "à déposer : Sampler ou Audio. Dans le vide : nouvelle lane. WAV : glisser le bouton vers ta piste." },
        { "Lane audio", "bloc : glisser. Bords : couper. Coins du haut : fondus. Clic droit : couper en deux, boucler, envers." },
        { "Ctrl + Maj + glisser", "déplace le sample depuis n'importe où dans la lane. Ctrl E : couper en deux. Ctrl D : dupliquer." },
        { "Ctrl C, V, A, Z", "copier, coller à la souris, tout prendre, annuler. Espace reste à l'hôte." },
    };
    const int h = juce::jmin (29, r.getHeight() / (int) lignes.size());
    for (const auto& l : lignes)
    {
        auto z = r.removeFromTop (h);
        g.setFont (droz::ui::body (14.0f));
        g.setColour (c::text);
        g.drawText (fr (l.first), z.removeFromLeft (190), juce::Justification::centredLeft, true);
        g.setColour (c::dim);
        g.drawText (fr (l.second), z, juce::Justification::centredLeft, true);
    }
}

// ---------------------------------------------------------------- fenetre
PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processor (p), ctx (p, *this), doseLiee (p.parametreDose(), dose), regle (ctx), liste (ctx), detail (ctx)
{
    ctx.suite = [this] { triggerAsyncUpdate(); };
    ctx.dire = [this] (const juce::String& t) { dire (t); };
    ctx.montrerRang = [this] (int r) { aMontrer = r; triggerAsyncUpdate(); };
    ctx.renommer = [this] (int r) { aRenommer = r; triggerAsyncUpdate(); };
    ctx.chargerSon = [this] (int uid)
    {
        choix = std::make_unique<juce::FileChooser> ("Choisir un son", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, uid] (const juce::FileChooser& q)
        {
            if (q.getResult().existsAsFile())
                charger (q.getResult(), uid);
        });
    };
    barre();
    for (auto* x : std::initializer_list<juce::Component*> { &retour, &bJouer, &bBoucle, &duree, &points, &crayon, &grille, &dose, &de, &bAutomations, &bSources, &presets, &annuler, &retablir, &wav, &aide, &regle, &pile, &detail })
    {
        x->setWantsKeyboardFocus (false);
        addAndMakeVisible (x);
    }
    pile.setViewedComponent (&liste, false);
    pile.setScrollBarsShown (true, false);
    pile.setScrollBarThickness (8);
    addAndMakeVisible (jauge);
    addChildComponent (page);
    regle.zoneChangee = [this]
    {
        repaint();
        if (processor.ecoute.joue())
            processor.ecoute.jouer (ctx.vue.debut, ctx.vue.fin, ctx.vue.debut);
    };
    setWantsKeyboardFocus (true);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (docs/PIEGES.md)
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (largeurMin, 640, 2400, 1600);
    setSize (width, height);
    ready = true;
    actualiser();
    startTimerHz (30);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    cancelPendingUpdate();
    setLookAndFeel (nullptr);
}

void PluginEditor::barre()
{
    retour.setButtonText ("|<");
    retour.setTooltip (fr ("Tête de lecture au début, toute la fenêtre"));
    retour.onClick = [this] { ctx.vue.debut = 0; ctx.vue.fin = 1; regle.zoneChangee(); };
    bJouer.setTooltip (fr ("Écouter depuis la tête de lecture. Une note MIDI, elle, joue toujours la transition entière."));
    bJouer.onClick = [this] { jouer(); };
    bBoucle.setTooltip (fr ("Rejouer sans fin, ou en boucle dans la zone choisie sur la règle"));
    bBoucle.onClick = [this]
    {
        ctx.vue.boucle = ! ctx.vue.boucle;
        processor.ecoute.boucler (ctx.vue.boucle);
        bBoucle.setToggleState (ctx.vue.boucle, juce::dontSendNotification);
    };
    bBoucle.setToggleState (ctx.vue.boucle, juce::dontSendNotification);
    for (int i = 1; i <= Etat::maxMesures; ++i)
        duree.addItem (juce::String (i) + (i > 1 ? " mesures" : " mesure"), i);
    duree.setTooltip (fr ("Durée de la transition, au tempo de l'hôte. Les courbes s'étirent avec."));
    duree.onChange = [this] { ctx.changer ([this] (Etat& e) { e.mesures = juce::jlimit (1, Etat::maxMesures, duree.getSelectedId()); }); };

    points.setTooltip ("Points (V)");
    points.onClick = [this] { outil (false); };
    crayon.setTooltip (fr ("Crayon à main levée (B). Maj : en marches"));
    crayon.onClick = [this] { outil (true); };
    int i = 1;
    for (const auto* t : { "Sans grille", "1 mesure", "1/2", "1/4", "1/8", "1/16" })
        grille.addItem (t, i++);
    static constexpr float pas[] { 0, 1, .5f, .25f, .125f, .0625f };
    for (int k = 0; k < 6; ++k)
        if (juce::approximatelyEqual (pas[k], ctx.vue.grille))
            grille.setSelectedId (k + 1, juce::dontSendNotification);
    grille.setTooltip ("Aimant de la grille");
    grille.onChange = [this] { ctx.vue.grille = pas[juce::jlimit (0, 5, grille.getSelectedId() - 1)]; };

    dose.setTooltip (fr ("Jusqu'où le tirage s'éloigne de l'état actuel. Double-clic : 25 %"));
    dose.setDoubleClickReturnValue (true, .25);
    dose.onValueChange = [this] { repaint (zDoseTexte); };
    auto nul = [this] { if (ctx.dose() > 0) return false; dire (fr ("La jauge du random est à 0 % : rien ne change.")); return true; };
    de.setTooltip (fr ("Varie tout, réglages et courbes, autour de l'état actuel. N'allume et n'éteint rien."));
    de.onClick = [this, nul]
    {
        if (nul())
            return;
        ctx.oublierPoints();
        ctx.changer ([this] (Etat& e) { e = varier (e, (float) ctx.dose(), ctx.graine()); });
        dire (fr ("Variation tirée. Les effets éteints et tout ce qui est verrouillé n'ont pas bougé."));
    };
    bAutomations.setTooltip (fr ("Ne touche qu'aux automations : varie celles qui existent et en dessine de nouvelles"));
    bAutomations.onClick = [this, nul]
    {
        if (nul())
            return;
        ctx.oublierPoints();
        ctx.changer ([this] (Etat& e) { e = varierAutomations (e, (float) ctx.dose(), ctx.graine()); });
        dire (fr ("Automations tirées. Aucun potard, effet ni son n'a changé."));
    };
    bSources.setTooltip (fr ("Chaque lane prend un autre son : table d'onde, bruit ou sample. Réglages et courbes ne bougent pas."));
    bSources.onClick = [this]
    {
        ctx.changer ([this] (Etat& e) { e = varierSources (e, ctx.graine(), processor.banque.tous()); });
        dire (fr ("Nouvelles sources. Réglages, courbes et sources verrouillées n'ont pas bougé."));
    };

    presets.addItemList (nomsPresets(), 1);
    presets.setTextWhenNothingSelected ("Preset");
    presets.setTooltip ("Presets d'usine");
    presets.onChange = [this]
    {
        const int k = presets.getSelectedId() - 1;
        if (k < 0)
            return;
        ctx.oublierPoints();
        ctx.changer ([k] (Etat& e) { e = preset (k); });
        ctx.vue.rang = ctx.e().lanes[0].uid;
        ctx.vue.module = -1;
    };
    annuler.setTooltip ("Annuler (Ctrl+Z)");
    annuler.onClick = [this] { ctx.oublierPoints(); processor.annuler(); triggerAsyncUpdate(); };
    retablir.setTooltip (fr ("Rétablir (Ctrl+Maj+Z)"));
    retablir.onClick = [this] { ctx.oublierPoints(); processor.retablir(); triggerAsyncUpdate(); };
    wav.setTooltip (fr ("Glisser vers une piste pour y poser la transition. Clic : enregistrer où tu veux."));
    wav.glisser = [this]
    {
        const auto f = ecrireWav();
        if (f != juce::File())
            performExternalDragDropOfFiles ({ f.getFullPathName() }, false, &wav);
    };
    wav.onClick = [this]
    {
        const auto r = processor.atelier.dernier();
        if (r == nullptr || processor.atelier.occupe())
            return dire (fr ("Le son se calcule encore : réessaie dans un instant."));
        choix = std::make_unique<juce::FileChooser> ("Enregistrer la transition", juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Transi.wav"), "*.wav");
        choix->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this, r] (const juce::FileChooser& q)
        {
            if (q.getResult() != juce::File())
                dire (Atelier::ecrireWav (*r, q.getResult().withFileExtension ("wav")) ? fr ("WAV enregistré.") : fr ("Écriture impossible à cet endroit."));
        });
    };
    aide.setTooltip ("Tous les gestes (?)");
    aide.onClick = [this] { page.setVisible (true); page.toFront (false); };
}

/** Le rendu dans un fichier qui reste : l'hote garde le lien vers lui apres un glisser. */
juce::File PluginEditor::ecrireWav()
{
    const auto r = processor.atelier.dernier();
    if (r == nullptr || processor.atelier.occupe())
    {
        dire (fr ("Le son se calcule encore : réessaie dans un instant."));
        return {};
    }
    const auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Droz Transi");
    d.createDirectory();
    const auto f = d.getNonexistentChildFile ("Transi " + juce::String (juce::roundToInt (r->bpm)) + " BPM", ".wav", false);
    if (Atelier::ecrireWav (*r, f))
        return f;
    dire (fr ("Écriture impossible dans ") + d.getFullPathName());
    return {};
}

void PluginEditor::outil (bool q)
{
    ctx.vue.crayon = q;
    liste.curseurs();
    triggerAsyncUpdate();
}

void PluginEditor::jouer()
{
    auto& e = processor.ecoute;
    if (e.joue() || enAttente)
    {
        enAttente = false;
        e.stopper();
    }
    else if (processor.atelier.dernier() == nullptr)
    {
        enAttente = true;
        if (processor.frequenceActuelle() <= 0)
            dire (fr ("Pas encore de son : l'hôte n'a pas démarré l'audio."));
    }
    else
    {
        e.boucler (ctx.vue.boucle);
        e.jouer (ctx.vue.debut, ctx.vue.fin, ctx.vue.debut);
    }
}

void PluginEditor::dire (const juce::String& t)
{
    message = t;
    finMessage = juce::Time::getMillisecondCounter() + 6000;
    repaint (getLocalBounds().removeFromBottom (m::footer));
}

// ---------------------------------------------------------------- accord entre l'etat et l'ecran
juce::String PluginEditor::signatureLanes() const
{
    juce::String s;
    const auto& e = processor.etat();
    for (const auto& q : e.maitresses)
        s << q.nom << (int) q.verrou << (int) q.ouverte << '/';
    e.chaque ([&] (const Lane& l)
    {
        s << l.uid << ',' << l.nom << ',' << (int) l.type << (int) l.on << (int) l.solo << (int) l.verrou << (int) l.ouverte << ',' << l.act << ':';
        for (int i : reglagesDe (l.type))
            if (l.automatise (i) || (i == l.act && l.ouverte))
                s << i << (l.verrous[(size_t) i] ? "v" : "") << 'm' << l.liens[(size_t) i].m << (l.courbes[(size_t) i].empty() ? "" : "c") << ' ';
        s << '/';
    });
    return s;
}
juce::String PluginEditor::signatureDetail() const
{
    juce::String s;
    s << ctx.vue.rang << ',' << ctx.vue.onglet << ',' << ctx.vue.module << ',' << ctx.nom (ctx.vue.rang) << ',' << processor.banque.charges().size() << ':';
    if (const auto* l = ctx.lane (ctx.vue.rang))
    {
        s << (int) l->type << (int) l->verrou << l->smp.id << l->smp.fit << (int) l->smp.boucle << (int) l->smp.envers << (int) l->smp.tape << juce::String (l->verrousChoix.to_string());
        for (int f : l->ordre)
            s << ' ' << f << (int) l->fx[(size_t) f];
        for (int k : l->ch)
            s << '.' << k;
        for (const auto& f : l->lfo)
            s << '~' << (int) f.on << f.forme << f.cible;
    }
    return s;
}

void PluginEditor::handleAsyncUpdate()
{
    if (! ctx.existe (ctx.vue.rang))
        ctx.vue.rang = processor.etat().lanes[0].uid;
    const auto& e = processor.etat();
    if (const auto s = signatureLanes(); s != sLanes)
    {
        sLanes = s;
        liste.construire();
        liste.bougerTete (tete);
    }
    liste.ranger (juce::jmax (100, pile.getWidth() - 10)); // les hauteurs ont pu changer sans que rien d'autre ne bouge
    if (const auto s = signatureDetail(); s != sDetail)
    {
        sDetail = s;
        detail.construire();
        resized();
    }
    else
        detail.synchroniser();
    duree.setSelectedId (e.mesures, juce::dontSendNotification);
    presets.setTextWhenNothingSelected (e.preset.isEmpty() ? "Preset" : e.preset); // "Nom *" : retouche, on peut le rechoisir
    presets.setSelectedId (nomsPresets().indexOf (e.preset) + 1, juce::dontSendNotification);
    points.setToggleState (! ctx.vue.crayon, juce::dontSendNotification);
    crayon.setToggleState (ctx.vue.crayon, juce::dontSendNotification);
    annuler.setEnabled (processor.peutAnnuler());
    retablir.setEnabled (processor.peutRetablir());
    if (const auto* r = liste.rangee (std::exchange (aMontrer, -100)))
    {
        const int y = pile.getViewPositionY(), h = pile.getHeight();
        if (r->getY() < y || r->getHeight() > h)
            pile.setViewPosition (0, r->getY());
        else if (r->getBottom() > y + h)
            pile.setViewPosition (0, r->getBottom() - h);
    }
    if (auto* r = liste.rangee (std::exchange (aRenommer, -100)))
        r->renommer();
    repaint();
}

void PluginEditor::timerCallback()
{
    if (processor.version() != version)
    {
        version = processor.version();
        ctx.perime();
        triggerAsyncUpdate();
    }
    const auto r = processor.atelier.dernier();
    const bool occupe = processor.atelier.occupe();
    if (r != nullptr && r->numero != rendu)
    {
        rendu = r->numero;
        repaint();
        if (std::exchange (enAttente, false))
            jouer();
    }
    if (++tours % 8 == 0) // quatre fois par seconde : lisible
    {
        const auto maintenant = juce::Time::getMillisecondCounter();
        if (const auto b = processor.blocs(); std::exchange (blocsVus, b) != b)
            dateBlocs = maintenant;
        const bool tourne = maintenant - dateBlocs < 600;
        jauge.montrer (r != nullptr ? juce::roundToInt (r->charge * 100) : -1, tourne ? juce::roundToInt (processor.chargeActuelle() * 100) : 0);
    }
    if (occupe != calcul || std::abs (processor.bpm() - tempo) > .005)
    {
        calcul = occupe;
        tempo = processor.bpm();
        repaint (zInfos);
        repaint (getLocalBounds().removeFromBottom (m::footer));
    }
    if (const double t = teteDe (processor); ! juce::exactlyEqual (t, tete))
    {
        tete = regle.tete = t;
        regle.repaint();
        liste.bougerTete (t);
        detail.animer();
    }
    if (const bool j = processor.ecoute.joue() || enAttente; j != jouait || bJouer.getButtonText().isEmpty())
    {
        jouait = j;
        bJouer.setButtonText (j ? "Stop" : "Jouer");
        bJouer.setToggleState (j, juce::dontSendNotification);
    }
    if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > finMessage)
    {
        message = {};
        repaint (getLocalBounds().removeFromBottom (m::footer));
    }
}

// ----------------------------------------------------------------
void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (c::background);
    droz::ui::drawHeader (g, getLocalBounds(), "Transi", JucePlugin_VersionString);
    const auto& e = processor.etat();
    const auto pied = message.isNotEmpty() ? message
                                           : juce::String (e.lanes.size()) + (e.lanes.size() > 1 ? " lanes" : " lane") + " sur 10    " + juce::String (processor.bpm(), 1) + " BPM, "
                                                 + juce::String (e.duree (processor.bpm()), 1) + " s    "
                                                 + (ctx.vue.crayon ? fr ("crayon : dessine dans la lane, Maj pour des marches") : fr ("clic : un point, glisser : sélection, Alt + glisser : courber"));
    droz::ui::drawFooter (g, getLocalBounds().withRight (jauge.getX()), pied); // le reste du pied : la jauge
    g.setColour (c::line);
    g.fillRect (jauge.getX(), getHeight() - m::footer, getWidth() - jauge.getX(), 1);
    g.setColour (c::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (fr ("DURÉE"), zLabels[0], juce::Justification::centredLeft, false);
    g.drawText ("RANDOM", zLabels[1], juce::Justification::centredLeft, false);
    g.setFont (droz::ui::body (13.0f));
    g.setColour (c::text);
    g.drawText (juce::String (juce::roundToInt (ctx.dose() * 100)) + " %", zDoseTexte, juce::Justification::centredLeft, false);
    {
        // un fil relie la jauge aux deux randoms qu'elle dose, comme dans CCB Rack
        const float y = (float) dose.getBottom() + 4.5f, x0 = (float) dose.getBounds().getCentreX(), x1 = (float) de.getBounds().getCentreX(), x2 = (float) bAutomations.getBounds().getCentreX(),
                    haut = (float) de.getBottom() + 1.0f;
        juce::Path f;
        f.startNewSubPath (x0, (float) dose.getBottom() - 4.0f);
        f.lineTo (x0, y);
        f.lineTo (x2, y);
        f.lineTo (x2, haut);
        f.startNewSubPath (x1, y);
        f.lineTo (x1, haut);
        g.setColour (c::accent.withMultipliedAlpha (.8f));
        g.strokePath (f, juce::PathStrokeType (1.3f));
        for (const auto& p : { juce::Point<float> (x0, (float) dose.getBottom() - 4.0f), { x1, haut }, { x2, haut } })
            g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (p));
    }
    auto z = zInfos;
    g.setColour (c::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("LIGNE CENTRALE", z.removeFromTop (18), juce::Justification::centredLeft, false);
    auto nb = [] (float x) { auto t = juce::String (x, 2); return t.trimCharactersAtEnd ("0").trimCharactersAtEnd (".").isEmpty() ? juce::String ("0") : t.trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); };
    const float av = e.centre * (float) e.mesures;
    g.setColour (c::text);
    g.setFont (droz::ui::body (14.0f));
    g.drawText (nb (av) + " avant, " + nb ((float) e.mesures - av) + fr (" après"), z.removeFromTop (20), juce::Justification::centredLeft, false);
    if (calcul)
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText ("calcul du son...", z.removeFromTop (16), juce::Justification::centredLeft, false);
    }
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    auto r = getLocalBounds();
    page.setBounds (r);
    jauge.setBounds (getWidth() - m::margin - 6 - 176, getHeight() - m::footer, 176, m::footer);
    r.removeFromTop (m::header);
    r.removeFromBottom (m::footer);

    // premiere ligne : ecoute, duree, outils, random ; a droite preset, annuler, retablir, WAV, aide.
    // A la largeur minimale tout tient sans les titres ; la place en plus va aux titres, puis au preset et aux ecarts.
    auto b = r.removeFromTop (m::row + 16).reduced (m::margin, 8);
    int libre = getWidth() - largeurMin;
    auto donner = [&libre] (int n) { const bool oui = libre >= n; libre -= oui ? n : 0; return oui; };
    const bool titres = donner (52 + 62);
    const int plus = juce::jlimit (0, 60, libre / 2), espace = 6 + juce::jlimit (0, 14, (libre - plus) / 6);
    auto pose = [&b] (juce::Component& q, int l, int apres = 4) { q.setBounds (b.removeFromLeft (l)); b.removeFromLeft (apres); };
    auto d = [&b] (juce::Component& q, int l, int apres = 4) { q.setBounds (b.removeFromRight (l)); b.removeFromRight (apres); };
    d (aide, 26);
    d (wav, 48);
    d (retablir, 26);
    d (annuler, 26);
    d (presets, 118 + plus);
    pose (retour, 30);
    pose (bJouer, 62);
    pose (bBoucle, 70, espace);
    zLabels[0] = b.removeFromLeft (titres ? 52 : 0);
    pose (duree, 96, espace);
    pose (points, 28);
    pose (crayon, 28);
    pose (grille, 76, espace);
    zLabels[1] = b.removeFromLeft (titres ? 62 : 0);
    pose (dose, 54, 4);
    zDoseTexte = b.removeFromLeft (38);
    pose (de, 114);
    pose (bAutomations, 100);
    pose (bSources, 72);

    auto h = r.removeFromTop (62).reduced (m::margin, 0);
    zInfos = h.removeFromLeft (Rangee::largeurTete + 1).withTrimmedTop (4);
    regle.setBounds (h.withTrimmedRight (10));
    r.removeFromTop (4);
    const int bas = juce::jmin (detail.hauteurPour (getWidth()), juce::jmax (120, r.getHeight() - 150));
    detail.setBounds (r.removeFromBottom (bas));
    pile.setBounds (r.withTrimmedLeft (m::margin).withTrimmedRight (m::margin).withTrimmedBottom (4));
    liste.ranger (juce::jmax (100, pile.getWidth() - 10));
}

// ---------------------------------------------------------------- fichiers
Rangee* PluginEditor::sous (int x, int y) const
{
    const auto q = pile.getBounds().contains (x, y) ? liste.rangeeEn (liste.getLocalPoint (this, juce::Point<int> (x, y))) : nullptr;
    return q != nullptr && q->rang > 0 ? q : nullptr;
}
bool PluginEditor::isInterestedInFileDrag (const juce::StringArray& f)
{
    return f.size() > 0 && juce::File (f[0]).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg");
}
double PluginEditor::placeDepot (int x) const { return juce::jmin (.995, aimant (ctx, (double) (x - regle.getX()) / juce::jmax (1, regle.getWidth()), juce::ModifierKeys::getCurrentModifiers().isAltDown())); }
void PluginEditor::fileDragMove (const juce::StringArray&, int x, int y)
{
    const auto* q = sous (x, y);
    liste.depot = q != nullptr ? q->rang : ListeLanes::rangVide;
    liste.depotU = placeDepot (x);
    liste.repaint();
}
void PluginEditor::fileDragExit (const juce::StringArray&)
{
    liste.depot = -100;
    liste.repaint();
}
void PluginEditor::filesDropped (const juce::StringArray& f, int x, int y)
{
    fileDragExit (f);
    const auto* q = sous (x, y);
    const int uid = q != nullptr ? q->rang : 0;
    if (uid == 0 && (int) ctx.e().lanes.size() >= Etat::maxLanes)
        return dire (fr ("Déjà 10 lanes : dépose le son sur l'une d'elles."));
    ctx.ouvrir (menuDepot (juce::File (f[0]), uid, placeDepot (x)));
}

juce::PopupMenu PluginEditor::menuDepot (const juce::File& f, int uid, double u)
{
    juce::PopupMenu menu;
    menu.addSectionHeader (uid > 0 ? ctx.nom (uid) + " devient" : juce::String ("Nouvelle lane"));
    menu.addItem ("Sampler", [this, f, uid] { charger (f, uid, Type::sample, 0); });
    menu.addItem (fr ("Audio (posé là, comme dans un arrangement)"), [this, f, uid, u] { charger (f, uid, Type::audio, u); });
    if (const auto* l = ctx.lane (uid); uid > 0 && l != nullptr && l->type == Type::grain)
        menu.addItem ("Rester granulaire", [this, f, uid] { charger (f, uid, Type::grain, 0); });
    return menu;
}

/** uid 0 : dans une nouvelle lane. u : place du sample dans la fenetre, pour une lane audio. */
void PluginEditor::charger (const juce::File& f, int uid, Type t, double u)
{
    juce::String erreur;
    const auto id = processor.banque.charger (f, erreur);
    if (id.isEmpty() || (uid > 0 && ctx.lane (uid) == nullptr) || (uid <= 0 && (int) ctx.e().lanes.size() >= Etat::maxLanes))
        return dire (erreur);
    const int ici = uid > 0 ? uid : ctx.e().uidLibre();
    ctx.oublierPoints();
    ctx.vue.onglet = 0;
    ctx.vue.module = -1;
    ctx.changer ([&] (Etat& e)
    {
        if (uid <= 0)
        {
            auto n = nouvelleLane (t, ici);
            n.ouverte = true;
            e.lanes.push_back (n);
        }
        auto& l = *e.lane (ici);
        changerType (l, t);
        l.smp.id = id;
        l.smp.depart = 0;
        l.smp.fin = 1;
        if (t == Type::audio)
        {
            l.smp.temps = (u - e.centre) * e.mesures * temps4;
            l.smp.boucle = l.smp.envers = false;
            l.smp.tours = 1;
            l.smp.phase = 0;
            l.smp.fondus = { 0, 0 };
        }
    });
    ctx.vue.rang = ici;
    if (uid <= 0)
        ctx.montrerRang (ici);
    dire (erreur.isNotEmpty() ? erreur : processor.banque.nomDe (id) + fr (" chargé, et gardé dans le projet."));
}
/** Bouton Charger : la lane garde son type et, en audio, sa place. */
void PluginEditor::charger (const juce::File& f, int uid)
{
    const auto* l = ctx.lane (uid);
    if (uid <= 0 || l == nullptr)
        return;
    charger (f, uid, l->type == Type::synth ? Type::sample : l->type, ctx.e().centre + l->smp.temps / (ctx.e().mesures * temps4));
}

// ---------------------------------------------------------------- clavier
bool PluginEditor::keyPressed (const juce::KeyPress& k)
{
    const auto mod = k.getModifiers();
    const bool cmd = mod.isCommandDown() || mod.isCtrlDown();
    const int t = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) k.getKeyCode());
    ctx.perime();
    const int rang = ctx.vue.rang;
    const auto* q = ctx.pts (rang);
    const bool choisis = q != nullptr && ctx.rangPoints == rang && ! ctx.points.empty() && *ctx.points.rbegin() < (int) q->size();
    if (k == juce::KeyPress::escapeKey)
    {
        page.setVisible (false);
        ctx.points.clear();
        repaint();
        return true;
    }
    if (cmd && t == 'z')
    {
        (mod.isShiftDown() ? retablir : annuler).triggerClick();
        return true;
    }
    if (cmd && t == 'y')
    {
        retablir.triggerClick();
        return true;
    }
    if (cmd && (t == 'e' || t == 'd'))
        if (const auto* l = ctx.lane (rang); l != nullptr && l->type == Type::audio)
        {
            const auto* r = liste.rangee (rang);
            if (t == 'd')
                ctx.dupliquerSuite (rang);
            else
                ctx.couper (rang, r != nullptr && r->ouverte() && r->dessin.survolee() ? ctx.placeCoupe (rang, r->dessin.survol()) : ctx.vue.debut);
            return true;
        }
    if (cmd && t == 'a' && q != nullptr)
    {
        ctx.rangPoints = rang;
        ctx.points.clear();
        for (int i = 0; i < (int) q->size(); ++i)
            ctx.points.insert (i);
        repaint();
        return true;
    }
    if (cmd && t == 'c' && choisis)
    {
        pressePapiers.clear();
        const float c0 = ctx.e().centre;
        const double a = uDe (c0, (*q)[(size_t) *ctx.points.begin()].p);
        for (int i : ctx.points)
        {
            const auto& o = (*q)[(size_t) i];
            pressePapiers.push_back ({ (float) (uDe (c0, o.p) - a), o.y, o.t });
        }
        dire (juce::String (pressePapiers.size()) + (pressePapiers.size() > 1 ? fr (" points copiés") : fr (" point copié")) + fr (". Ctrl+V colle à la souris, même dans une autre lane."));
        return true;
    }
    if (cmd && t == 'v' && ! pressePapiers.empty())
    {
        Rangee* ou = nullptr;
        ctx.e().chaque ([&] (const Lane& l) { if (auto* r = liste.rangee (l.uid); r != nullptr && r->ouverte() && (r->dessin.survolee() || (ou == nullptr && l.uid == rang))) ou = r; });
        for (int i = 0; i < (int) ctx.e().maitresses.size(); ++i)
            if (auto* r = liste.rangee (Contexte::rangMaitresse (i)); r != nullptr && r->ouverte() && (r->dessin.survolee() || (ou == nullptr && r->rang == rang)))
                ou = r;
        if (ou != nullptr)
            ou->dessin.coller (pressePapiers);
        return true;
    }
    if ((k.isKeyCode (juce::KeyPress::deleteKey) || k.isKeyCode (juce::KeyPress::backspaceKey)) && choisis)
    {
        const auto enlever = ctx.points;
        ctx.oublierPoints();
        ctx.changer ([&] (Etat& e)
        {
            auto& z = Contexte::libre (e, rang);
            Courbe n;
            for (int i = 0; i < (int) z.size(); ++i)
                if (enlever.count (i) == 0)
                    n.push_back (z[(size_t) i]);
            if (n.empty())
                n.push_back ({ -1, z[0].y, 0 });
            z = n;
        });
        return true;
    }
    if (! cmd && ! mod.isAltDown())
    {
        if (t == 'b')
        {
            outil (! ctx.vue.crayon);
            return true;
        }
        if (t == 'v')
        {
            outil (false);
            return true;
        }
        if (k.getTextCharacter() == '?')
        {
            page.setVisible (! page.isVisible());
            page.toFront (false);
            return true;
        }
    }
    return false; // le reste va a l'hote, Espace compris
}
