#include "vue/Tuiles.h"

namespace snare::vue
{
using namespace droz::ui;

TuileLayer::TuileLayer (Contexte& c, int index) : ctx (c), k (index)
{
    const auto pre = prefixe (k);
    auto& s = ctx.m.apvts;
    volume.setTooltip (fr ("Volume de ") + nomLayer (k) + fr (". Double-clic : 0 dB."));
    volAtt = std::make_unique<SliderAtt> (s, pre + "vol", volume);
    mute.relier (s, pre + "mute");
    solo.relier (s, pre + "solo");
    // bulle de valeur : "-3,2 dB" sur le volume, "G 30 %" sur le pan
    survolReglage.f = [this] { repaint(); };
    volume.addMouseListener (&survolReglage, false);
    volume.onValueChange = [this] { repaint(); };
    addAndMakeVisible (volume);
    addAndMakeVisible (mute.bouton);
    addAndMakeVisible (solo.bouton);
    addAndMakeVisible (verrou);
    addAndMakeVisible (de);
    if (k < nbSamples)
    {
        // pan en tout petit potard, a cote du volume (SYNTH : mono, pas de pan)
        pan.setTooltip (fr ("Pan de ") + nomLayer (k) + fr (" : gauche, droite. Double-clic : au centre."));
        panAtt = std::make_unique<SliderAtt> (s, pre + "pan", pan);
        pan.setDoubleClickReturnValue (true, 0.0);
        pan.addMouseListener (&survolReglage, false);
        pan.onValueChange = [this] { repaint(); };
        addAndMakeVisible (pan);
        for (auto* b : { &prec, &suiv })
            addAndMakeVisible (*b);
        prec.onClick = [this] {
            ctx.choisir (k);
            ctx.m.sampleVoisin (k, -1);
            if (geste)
                geste();
        };
        suiv.onClick = [this] {
            ctx.choisir (k);
            ctx.m.sampleVoisin (k, 1);
            if (geste)
                geste();
        };
    }
    verrou.onClick = [this] {
        ctx.m.modifier ([this] (EtatUi& x) { x.verrouLayer[k] = ! x.verrouLayer[k]; }, true);
    };
    de.onClick = [this] {
        ctx.choisir (k);
        ctx.m.tirerLayer (k);
        if (geste)
            geste();
    };
    setTooltip (k < nbSamples
                    ? fr ("Clic : choisir ce layer. Rond de couleur : allumer / éteindre. Clic sur le nom du son : "
                          "en choisir un autre (flèches : le voisin). Déposer un fichier : le charger. Glisser sur une autre tuile : "
                          "échanger ; avec Ctrl : dupliquer. Clic sur la forme d'onde : écouter ce layer seul, sans FX. Clic droit : "
                          "vider, réglages par défaut. Suppr : vider. Touches 1 à 7 : choisir.")
                    : fr ("SYNTH : le sinus et ses harmoniques. Clic : le choisir. Rond de couleur : allumer / éteindre. Clic sur la "
                          "forme d'onde : l'écouter seul, sans FX (même coupé). Clic droit : réglages par défaut. Touche 7."));
    if (k < nbSamples)
        setTooltip (getTooltip() + fr ("\nUn * après le rôle : Parts est éteint, le layer joue en entier (son rôle est gardé)."));
    majEtat();
}

void TuileLayer::majEtat()
{
    verrou.setToggleState (ctx.m.etat().verrouLayer[k], juce::dontSendNotification);
    repaint();
}

void TuileLayer::resized()
{
    // en-tete : nom a gauche, cadenas et de a droite. En bas : volume, M et S.
    auto r = getLocalBounds().reduced (8, 6);
    auto tete = r.removeFromTop (18);
    de.setBounds (tete.removeFromRight (18));
    verrou.setBounds (tete.removeFromRight (18));
    if (k < nbSamples)
    {
        // fleches du son voisin, dans l'en-tete : la ligne du nom garde toute sa largeur
        tete.removeFromRight (4);
        suiv.setBounds (tete.removeFromRight (16));
        prec.setBounds (tete.removeFromRight (16));
    }
    pastille = juce::Rectangle<int> (r.getX() - 4, r.getY() - 18, 16, 18);
    r.removeFromTop (2);
    zoneNom = r.removeFromTop (16);
    zoneNom = zoneNom.withTrimmedRight (58); // le role garde sa place a droite
    zoneOnde = r.withTrimmedBottom (22);
    auto bas = r.removeFromBottom (20);
    solo.bouton.setBounds (bas.removeFromRight (26));
    bas.removeFromRight (3);
    mute.bouton.setBounds (bas.removeFromRight (26));
    bas.removeFromRight (2);
    if (k < nbSamples)
        pan.setBounds (bas.removeFromRight (30).withSizeKeepingCentre (32, 32));
    bas.removeFromRight (2);
    volume.setBounds (bas);
}

void TuileLayer::survoler (bool oui)
{
    const int v = oui ? k : (ctx.survol == k ? -1 : ctx.survol);
    if (v != ctx.survol)
    {
        ctx.survol = v;
        if (ctx.majOndes)
            ctx.majOndes();
    }
}

void TuileLayer::mouseEnter (const juce::MouseEvent&) { survoler (true); }
void TuileLayer::mouseExit (const juce::MouseEvent&) { survoler (isMouseOver (true)); }
void TuileLayer::mouseMove (const juce::MouseEvent& e)
{
    const bool onde = zoneOnde.contains (e.getPosition()) && (k == idxSynth || ctx.m.etat().l[k].ech != nullptr);
    setMouseCursor (onde || pastille.contains (e.getPosition()) || (k < nbSamples && zoneNom.contains (e.getPosition()))
                        ? juce::MouseCursor::PointingHandCursor
                        : juce::MouseCursor::NormalCursor);
}

void TuileLayer::menuSons()
{
    // la Bibliotheque, rangee par source puis par dossier ; un clic charge le son dans ce layer
    const auto& liste = ctx.m.bibliotheque.entrees();
    const auto& actuelle = ctx.m.etat().l[k].source;
    juce::PopupMenu menu;
    juce::StringArray racines;
    for (const auto& e : liste)
        racines.addIfNotAlreadyThere (e.racine);
    for (const auto& rac : racines)
    {
        juce::PopupMenu sousRacine;
        juce::StringArray dossiers;
        for (const auto& e : liste)
            if (e.racine == rac)
                dossiers.addIfNotAlreadyThere (e.chemin.upToLastOccurrenceOf ("/", false, false));
        for (const auto& d : dossiers)
        {
            juce::PopupMenu sousDossier;
            bool contient = false;
            for (int i = 0; i < liste.size(); ++i)
            {
                const auto& e = liste.getReference (i);
                if (e.racine == rac && e.chemin.upToLastOccurrenceOf ("/", false, false) == d)
                {
                    sousDossier.addItem (i + 1, e.nom, true, e.cle == actuelle);
                    contient = contient || e.cle == actuelle;
                }
            }
            if (d.isEmpty())
                sousRacine.addSubMenu (fr ("(racine)"), sousDossier, true, nullptr, contient);
            else
                sousRacine.addSubMenu (d, sousDossier, true, nullptr, contient);
        }
        menu.addSubMenu (rac, sousRacine);
    }
    if (liste.isEmpty())
        menu.addItem (-1, fr ("Bibliothèque vide"), false);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                        [sur = juce::Component::SafePointer<TuileLayer> (this)] (int r) {
                            // fenetre fermee pendant que le menu etait ouvert : la tuile n'existe plus
                            if (r <= 0 || sur == nullptr)
                                return;
                            auto& t = *sur;
                            const auto& l = t.ctx.m.bibliotheque.entrees();
                            if (r > l.size())
                                return;
                            t.ctx.choisir (t.k);
                            t.ctx.m.chargerEntree (t.k, l.getReference (r - 1));
                            if (t.geste)
                                t.geste();
                        });
}

void TuileLayer::paint (juce::Graphics& g)
{
    const bool sel = ctx.layer == k;
    const auto z = getLocalBounds().toFloat();
    g.setColour (colours::panel);
    g.fillRoundedRectangle (z, metrics::corner);
    g.setColour (sel ? couleurLayer (k) : colours::line);
    g.drawRoundedRectangle (z.reduced (0.5f), metrics::corner, sel ? 2.0f : 1.0f);

    auto r = getLocalBounds().reduced (8, 6);
    auto tete = r.removeFromTop (18);
    // pastille de couleur du layer (meme couleur que son trait dans le visuel) : c'est aussi son On / Off.
    // Eteint : rond gris, vide.
    const bool on = ctx.m.param (prefixe (k) + "on") > 0.5f;
    const auto rond = tete.removeFromLeft (10).withSizeKeepingCentre (10, 10).toFloat();
    if (on)
    {
        g.setColour (couleurLayer (k));
        g.fillEllipse (rond);
    }
    else
    {
        g.setColour (colours::dim);
        g.drawEllipse (rond.reduced (0.75f), 1.5f);
    }
    tete.removeFromLeft (6);
    g.setColour (on ? colours::text : colours::dim);
    g.setFont (caps (10.0f));
    g.drawText (nomLayer (k), tete, juce::Justification::centredLeft);

    r.removeFromTop (2);
    auto nomZ = r.removeFromTop (16);
    // role a droite de la ligne du nom
    g.setColour (colours::dim);
    g.setFont (caps (9.0f));
    juce::String roleTexte = "SINUS";
    if (k < nbSamples)
    {
        const auto role = static_cast<Role> ((int) ctx.m.param (prefixe (k) + "role"));
        const bool parts = ctx.m.param ("prt_on") > 0.5f;
        roleTexte = upper (nomRole (role)) + (parts || role == Role::libre ? juce::String() : juce::String ("*"));
    }
    const int wr = juce::GlyphArrangement::getStringWidthInt (caps (9.0f), roleTexte) + 4;
    g.drawText (roleTexte, nomZ.removeFromRight (wr), juce::Justification::centredRight);
    juce::String nom;
    if (k < nbSamples)
    {
        const auto& u = ctx.m.etat().l[k];
        nom = u.ech != nullptr ? juce::String::fromUTF8 (u.ech->nom.c_str()).upToLastOccurrenceOf (".", false, false) : fr ("vide : déposez un son");
        if (nom.isEmpty() && u.ech != nullptr)
            nom = juce::String::fromUTF8 (u.ech->nom.c_str());
    }
    else
        nom = texteHz (ctx.m.etat().l[idxSynth].env[1].n > 0 ? ctx.m.etat().l[idxSynth].env[1].p[0].v : 0.0f) + fr (" →");
    g.setColour (colours::text.withAlpha (on ? 1.0f : 0.5f));
    g.setFont (body (12.0f));
    g.drawText (nom, nomZ, juce::Justification::centredLeft, true);

    // mini forme d'onde : son trait dans l'apercu ; allumee pendant l'ecoute du layer seul
    r.removeFromBottom (22);
    const bool ecoute = juce::Time::getMillisecondCounterHiRes() < finEcoute;
    if (auto a = ctx.m.apercu(); a != nullptr && ! a->traces[k].empty() && r.getHeight() > 6)
    {
        VueTemps v;
        v.t0 = 0.0f;
        v.t1 = 400.0f;
        g.setColour (ecoute ? couleurLayer (k).brighter (0.4f) : couleurLayer (k).withAlpha (sel ? 0.9f : 0.55f));
        g.fillPath (formeOnde (a->traces[k], a->sr, v, r.toFloat(), 1.5f));
    }
    if (ecoute)
    {
        g.setColour (colours::accent);
        g.drawRoundedRectangle (r.toFloat().expanded (2.0f, 1.0f), 3.0f, 1.0f);
    }
}

void TuileLayer::paintOverChildren (juce::Graphics& g)
{
    if (survolDepot)
    {
        g.setColour (colours::accent);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), metrics::corner, 2.0f);
    }
    if (survolDepot && glisseLayer)
    {
        // ce que le lacher va faire, et le "+" orange pres du curseur tant que Ctrl est tenu
        const auto z = zoneOnde.toFloat();
        g.setColour (colours::panel.withAlpha (0.85f));
        g.fillRoundedRectangle (z, 3.0f);
        g.setColour (colours::accent);
        g.setFont (caps (10.0f));
        g.drawText (ctrlVu ? fr ("+ DUPLIQUER ICI") : fr ("⇄ ÉCHANGER"), zoneOnde, juce::Justification::centred);
        if (ctrlVu)
        {
            const auto c = posGlisse.toFloat() + juce::Point<float> (14.0f, 14.0f);
            const auto rond = juce::Rectangle<float> (16.0f, 16.0f).withCentre (c);
            g.setColour (colours::accent);
            g.fillEllipse (rond);
            g.setColour (colours::background);
            g.fillRect (juce::Rectangle<float> (8.0f, 2.0f).withCentre (c));
            g.fillRect (juce::Rectangle<float> (2.0f, 8.0f).withCentre (c));
        }
    }
    // bulle de valeur du volume ou du pan
    auto bulle = [&g, this] (const juce::Slider& sl, const juce::String& t, float x) {
        g.setFont (body (11.0f));
        const float w = (float) juce::GlyphArrangement::getStringWidthInt (body (11.0f), t) + 12.0f;
        auto b = juce::Rectangle<float> (w, 17.0f).withCentre ({ x, (float) sl.getY() - 11.0f });
        b = b.withX (juce::jlimit (2.0f, (float) getWidth() - w - 2.0f, b.getX()));
        g.setColour (colours::background);
        g.fillRoundedRectangle (b, 3.0f);
        g.setColour (colours::accent);
        g.drawRoundedRectangle (b.reduced (0.5f), 3.0f, 1.0f);
        g.setColour (colours::text);
        g.drawText (t, b, juce::Justification::centred);
    };
    if (volume.isMouseOverOrDragging())
    {
        const double v = volume.getValue();
        const auto t = v <= volume.getMinimum() + 1.0e-3 ? fr ("silence")
                                                          : (v > 0.0 ? "+" : "") + juce::String (v, 1).replaceCharacter ('.', ',') + " dB";
        const float x = (float) volume.getX() + (float) volume.getPositionOfValue (v);
        bulle (volume, t, x);
    }
    else if (k < nbSamples && pan.isMouseOverOrDragging())
    {
        const int v = juce::roundToInt (pan.getValue());
        const auto t = v == 0 ? fr ("centre") : (v < 0 ? "G " : "D ") + juce::String (std::abs (v)) + " %";
        bulle (pan, t, (float) pan.getBounds().getCentreX());
    }
}

void TuileLayer::ecouter()
{
    const double d = ctx.m.ecouterLayer (k);
    if (d <= 0.0)
        return;
    finEcoute = juce::Time::getMillisecondCounterHiRes() + d * 1000.0;
    startTimerHz (30);
    repaint();
}

void TuileLayer::timerCallback()
{
    // fin de l'ecoute, et Ctrl presse ou lache pendant qu'une tuile glissee passe ici
    const bool ctrl = juce::ModifierKeys::getCurrentModifiersRealtime().isCommandDown()
                      || juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
    if (glisseLayer && ctrl != ctrlVu)
    {
        ctrlVu = ctrl;
        repaint();
    }
    if (finEcoute > 0.0 && juce::Time::getMillisecondCounterHiRes() >= finEcoute)
    {
        finEcoute = 0.0;
        repaint();
    }
    if (finEcoute == 0.0 && ! glisseLayer)
        stopTimer();
}

void TuileLayer::itemDragEnter (const SourceDetails& d)
{
    glisseLayer = d.description.toString().startsWith ("layer:");
    posGlisse = d.localPosition;
    ctrlVu = juce::ModifierKeys::getCurrentModifiersRealtime().isCommandDown()
             || juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
    if (glisseLayer)
        startTimerHz (30);
    setSurvol (true);
}

void TuileLayer::itemDragMove (const SourceDetails& d)
{
    if (glisseLayer && d.localPosition != posGlisse)
    {
        posGlisse = d.localPosition;
        repaint();
    }
}

void TuileLayer::itemDragExit (const SourceDetails&)
{
    glisseLayer = false;
    setSurvol (false);
}

void TuileLayer::menuClicDroit()
{
    juce::PopupMenu menu;
    if (k < nbSamples)
    {
        const bool vide = ctx.m.etat().l[k].ech == nullptr, verrouille = ctx.m.etat().verrouLayer[k];
        juce::String t = fr ("Vider ") + nomLayer (k);
        if (vide)
            t << fr ("  (déjà vide)");
        else if (verrouille)
            t << fr ("  (verrouillé : ouvrez le cadenas)");
        menu.addItem (1, t, ! vide && ! verrouille);
    }
    menu.addItem (2, fr ("Réglages par défaut (le son reste)"), k >= nbSamples || ! ctx.m.etat().verrouLayer[k]);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                        [sur = juce::Component::SafePointer<TuileLayer> (this)] (int r) {
                            // fenetre fermee pendant que le menu etait ouvert : la tuile n'existe plus
                            if (sur == nullptr || r <= 0)
                                return;
                            auto& t = *sur;
                            t.ctx.choisir (t.k);
                            if (r == 1)
                            {
                                // comme Suppr, et ses reglages repartent de zero : un seul Annuler
                                t.ctx.m.reglagesParDefaut (t.k, true);
                            }
                            else if (r == 2)
                                t.ctx.m.reglagesParDefaut (t.k);
                            if (t.geste)
                                t.geste();
                        });
}

void TuileLayer::mouseDown (const juce::MouseEvent& ev)
{
    glisse = false;
    if (ev.mods.isPopupMenu())
    {
        ctx.choisir (k);
        menuClicDroit();
        return;
    }
    if (pastille.contains (ev.getPosition()))
    {
        // On / Off du layer
        const auto id = prefixe (k) + "on";
        ctx.m.toucher();
        ctx.m.setParam (id, ctx.m.param (id) > 0.5f ? 0.0f : 1.0f);
        ctx.m.valider();
        repaint();
        if (ctx.majOndes)
            ctx.majOndes();
        if (geste)
            geste();
        return;
    }
    ctx.choisir (k);
}

void TuileLayer::mouseUp (const juce::MouseEvent& ev)
{
    // menu des sons au relachement, et seulement sans glisser (glisser depuis le nom echange les tuiles)
    if (k < nbSamples && ! glisse && zoneNom.contains (ev.getPosition()) && zoneNom.contains (ev.getMouseDownPosition())
        && ! ev.mods.isPopupMenu() && ev.getDistanceFromDragStart() < 8)
        menuSons();
    else if (! glisse && ! ev.mods.isPopupMenu() && ev.getDistanceFromDragStart() < 8 && zoneOnde.contains (ev.getPosition())
             && zoneOnde.contains (ev.getMouseDownPosition()))
        ecouter();
}

void TuileLayer::mouseDrag (const juce::MouseEvent& e)
{
    if (glisse || k >= nbSamples || e.getDistanceFromDragStart() < 8)
        return;
    glisse = true;
    if (auto* dd = juce::DragAndDropContainer::findParentDragContainerFor (this))
    {
        juce::Image img (juce::Image::ARGB, getWidth(), getHeight(), true);
        {
            juce::Graphics g (img);
            paintEntireComponent (g, false);
        }
        img.multiplyAllAlphas (0.6f);
        dd->startDragging ("layer:" + juce::String (k), this, juce::ScaledImage (img), true);
    }
}

void TuileLayer::filesDropped (const juce::StringArray& f, int, int)
{
    setSurvol (false);
    if (! f.isEmpty() && ctx.deposer)
        ctx.deposer (f[0], k, Role::libre, false);
}

bool TuileLayer::isInterestedInDragSource (const SourceDetails& d)
{
    if (k >= nbSamples)
        return false;
    const auto s = d.description.toString();
    return s.startsWith ("biblio:") || s == "export" || (s.startsWith ("layer:") && s.fromFirstOccurrenceOf (":", false, false).getIntValue() != k);
}

void TuileLayer::itemDropped (const SourceDetails& d)
{
    glisseLayer = false;
    setSurvol (false);
    const auto s = d.description.toString();
    if (s.startsWith ("layer:"))
    {
        const int depuis = s.fromFirstOccurrenceOf (":", false, false).getIntValue();
        if (juce::ModifierKeys::currentModifiers.isCommandDown() || juce::ModifierKeys::currentModifiers.isCtrlDown())
        {
            ctx.m.dupliquer (depuis, k);
            ctx.m.dire (nomLayer (depuis) + fr (" dupliqué dans ") + nomLayer (k));
        }
        else
        {
            ctx.m.echanger (depuis, k);
            ctx.m.dire (nomLayer (depuis) + fr (" et ") + nomLayer (k) + fr (" échangés"));
        }
        ctx.choisir (k);
        return;
    }
    if (ctx.deposer)
        ctx.deposer (s, k, Role::libre, false);
}

//==============================================================================
TuileExport::TuileExport (Contexte& c) : ctx (c)
{
    setTooltip (fr ("Glisser vers Ableton : le coup en WAV 24 bits, effets et queue compris, sans silence au début, "
                    "à la fréquence du projet. Glisser sur un layer : le rééchantillonner. Clic : enregistrer sous."));
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

void TuileExport::paint (juce::Graphics& g)
{
    const auto z = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (survolSouris ? colours::line : colours::panel);
    g.fillRoundedRectangle (z, metrics::corner);
    g.setColour (glisse ? colours::accent : colours::dim);
    g.drawRoundedRectangle (z, metrics::corner, 1.0f);
    // petite forme d'onde du resultat
    auto r = getLocalBounds().reduced (6, 3);
    auto onde = r.removeFromLeft (34).toFloat();
    if (auto a = ctx.m.apercu(); a != nullptr && ! a->mix.empty())
    {
        VueTemps v;
        v.t1 = 300.0f;
        g.setColour (colours::text.withAlpha (0.7f));
        g.fillPath (formeOnde (a->mix, a->sr, v, onde));
    }
    r.removeFromLeft (6);
    g.setColour (colours::text);
    g.setFont (caps (10.0f));
    g.drawText ("EXPORT WAV", r, juce::Justification::centredLeft, true);
}

void TuileExport::mouseDown (const juce::MouseEvent&) { glisse = false; }

void TuileExport::mouseDrag (const juce::MouseEvent& e)
{
    if (glisse || e.getDistanceFromDragStart() < 6)
        return;
    glisse = true;
    repaint();
    auto* dd = juce::DragAndDropContainer::findParentDragContainerFor (this);
    if (dd == nullptr)
        return;
    // dans la fenetre : on peut le deposer sur une tuile (reechantillonner) ; en sortant : vers Ableton
    juce::Image img (juce::Image::ARGB, getWidth(), getHeight(), true);
    {
        juce::Graphics g (img);
        paintEntireComponent (g, false);
    }
    img.multiplyAllAlphas (0.7f);
    dd->startDragging ("export", this, juce::ScaledImage (img), true);
}

void TuileExport::mouseUp (const juce::MouseEvent&)
{
    if (glisse)
    {
        glisse = false;
        repaint();
        return;
    }
    choix = std::make_unique<juce::FileChooser> (fr ("Enregistrer le coup"),
                                                 juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (ctx.m.nomExport()),
                                                 "*.wav");
    choix->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                        [sur = juce::Component::SafePointer<TuileExport> (this)] (const juce::FileChooser& fc) {
                            // fenetre fermee pendant le choix : la tuile n'existe plus
                            const auto f = fc.getResult();
                            if (sur == nullptr || f == juce::File())
                                return;
                            juce::String raison;
                            if (sur->ctx.m.ecrireExportDans (f.withFileExtension ("wav"), &raison))
                                sur->ctx.m.dire (fr ("Coup enregistré : ") + f.getFileName());
                            else
                                sur->ctx.m.dire (fr ("Impossible d'enregistrer : ") + raison);
                        });
}
} // namespace snare::vue
