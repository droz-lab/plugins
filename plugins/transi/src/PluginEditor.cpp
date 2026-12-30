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

// ---------------------------------------------------------------- dose
void JaugeDose::paint (juce::Graphics& g)
{
    juce::Slider::paint (g);
    const float x = (float) getPositionOfValue (1.0), z = (float) getPositionOfValue (doseMax), y = (float) getHeight() * .5f;
    g.setColour (c::evolution.withMultipliedAlpha (getValue() > 1.0 ? 1.0f : .55f)); // au-dela de 100 %
    g.fillRect (x, y + 6, z - x, 2.0f);
    g.fillRect (x - .5f, y - 6, 1.0f, 14.0f);
}

// ---------------------------------------------------------------- aide
void PageAide::paint (juce::Graphics& g)
{
    g.fillAll (c::background.withAlpha (.92f));
    auto r = droz::ui::drawPanel (g, getLocalBounds().withSizeKeepingCentre (juce::jmin (getWidth() - 32, 960), juce::jmin (getHeight() - 16, 640)), "Les gestes");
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
        { "Fichier audio", "à déposer : Audio ou Granulaire. Dans le vide : nouvelle lane. WAV : glisser le bouton vers ta piste." },
        { "A", "sur les lanes audio : les samples devant (bords, fondus), ou les automations devant." },
        { "Bandeau du nom", "déplace le sample. Clic dans la waveform (mode Audio) : tête de lecture. Ctrl + E y coupe, Ctrl + D duplique, R : à l'envers." },
        { "Bords d'un sample", "couper. Maj : étirer. Coin du haut : fondu, tiré sur le voisin : fondu enchaîné. Coin du bas : bord et fondu ensemble." },
        { "Alt sur un fondu", "le courbe. Alt + double-clic : droit." },
        { "Ctrl + Maj + glisser", "fait défiler le contenu d'un sample, sans bouger le bloc." },
        { "Maj sur un pitch", "potard ou point de courbe : par demi-tons pleins." },
        { "Presets", "une lane : plusieurs courbes d'un coup. Un fichier .transi se dépose sur la fenêtre." },
        { "Chaîne d'effets", "clic molette, ou Ctrl + Alt + glisser : la fait défiler." },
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
    : AudioProcessorEditor (&p), processor (p), ctx (p, *this), regle (ctx), liste (ctx), detail (ctx), biblio (ctx)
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
    ctx.poserTete = [this] (double u)
    {
        ctx.vue.debut = juce::jmin (u, .995);
        ctx.vue.fin = 1;
        regle.zoneChangee();
    };
    ctx.demanderNom = [this] (const juce::String& t, const juce::String& depart, std::function<juce::String (const juce::String&)> f) { nommer.demander (t, depart, std::move (f)); };
    biblio.charger = [this] (const Bibliotheque::Fiche& f) { chargerPreset (f); };
    biblio.exporter = [this] { exporter(); };
    barre();
    for (auto* x : std::initializer_list<juce::Component*> { &retour, &bJouer, &bBoucle, &duree, &points, &crayon, &samples, &grille, &ton, &dose, &de, &bAutomations, &bSources, &rayons, &avant, &nomPreset, &apres, &annuler, &retablir, &wav, &aide, &regle, &pile, &detail })
    {
        x->setWantsKeyboardFocus (false);
        addAndMakeVisible (x);
    }
    pile.setViewedComponent (&liste, false);
    pile.setScrollBarsShown (true, false);
    pile.setScrollBarThickness (8);
    addAndMakeVisible (jauge);
    addChildComponent (biblio);
    addChildComponent (page);
    addChildComponent (nommer);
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
    biblio.setVisible (ctx.vue.navigateur);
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
    samples.touche = "A";
    samples.setTooltip (fr ("Lanes audio : les samples devant (bords, fondus, coupe), ou les automations devant (A)"));
    samples.onClick = [this] { ctx.modeAudio (! ctx.vue.audio); };
    int i = 1;
    for (const auto* t : { "Sans grille", "1 mesure", "1/2", "1/4", "1/8", "1/16" })
        grille.addItem (t, i++);
    static constexpr float pas[] { 0, 1, .5f, .25f, .125f, .0625f };
    for (int k = 0; k < 6; ++k)
        if (juce::approximatelyEqual (pas[k], ctx.vue.grille))
            grille.setSelectedId (k + 1, juce::dontSendNotification);
    grille.setTooltip ("Aimant de la grille");
    grille.onChange = [this] { ctx.vue.grille = pas[juce::jlimit (0, 5, grille.getSelectedId() - 1)]; };

    dose.setRange (0, doseMax);
    dose.setTooltip (fr ("Jusqu'où le tirage s'éloigne de l'état actuel. Au-delà du trait de 100 % : courbes sauvages, points en plus, tendances inversées, coupures. Double-clic : 25 %"));
    dose.setDoubleClickReturnValue (true, .25);
    dose.setValue (processor.dose(), juce::dontSendNotification);
    dose.onDragStart = [this] { processor.gesteDose (true); };
    dose.onDragEnd = [this] { processor.gesteDose (false); };
    dose.onValueChange = [this] { processor.poserDose ((float) dose.getValue()); repaint (zDoseTexte); };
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

    rayons.setTooltip (fr ("Les presets : catégories, étoiles, recherche, et les tiens"));
    nomPreset.setTooltip (fr ("Le preset en cours. Clic : ouvrir les presets"));
    for (auto* b : std::initializer_list<juce::Button*> { &rayons, &nomPreset })
        b->onClick = [this] { ouvrirNavigateur (! biblio.isVisible()); };
    avant.setTooltip (fr ("Preset précédent, dans la liste choisie"));
    avant.onClick = [this] { biblio.voisin (-1); };
    apres.setTooltip ("Preset suivant, dans la liste choisie");
    apres.onClick = [this] { biblio.voisin (1); };
    ton.addItem ("D'origine", 1);
    int n = 2;
    for (const auto* t : { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" })
        ton.addItem (t, n++);
    ton.setTooltip (fr ("Tonalité : transpose d'un coup les synthés et les sons qui ont une hauteur. Elle reste quand tu changes de preset. Les bruits et percussions ne bougent pas."));
    ton.onChange = [this]
    {
        auto e = ctx.e();
        e.ton = ton.getSelectedId() - 2;
        processor.remplacer (std::move (e));
        ctx.suite();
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

void PluginEditor::ouvrirNavigateur (bool oui)
{
    ctx.vue.navigateur = oui;
    biblio.setVisible (oui);
    if (oui)
        biblio.toFront (false);
    triggerAsyncUpdate();
}

bool PluginEditor::chargerPreset (const Bibliotheque::Fiche& f)
{
    auto e = ctx.e();
    if (! Bibliotheque::ouvrir (f, processor.banque, e))
    {
        dire (fr ("Preset illisible : ") + f.nom);
        return false;
    }
    ctx.oublierPoints();
    ctx.vue.preset = f.cle();
    ctx.vue.rang = e.lanes[0].uid;
    ctx.vue.module = -1;
    ctx.vue.bloc = 0;
    processor.remplacer (std::move (e));
    biblio.charge (f);
    ctx.suite();
    return true;
}

void PluginEditor::exporter()
{
    const auto n = ctx.e().preset.upToLastOccurrenceOf (" *", false, false);
    choix = std::make_unique<juce::FileChooser> ("Exporter le preset", juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile ((n.isEmpty() ? juce::String ("Transi") : Bibliotheque::nomDeFichier (n)) + Bibliotheque::extPreset),
                                                 juce::String ("*") + Bibliotheque::extPreset);
    choix->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& q)
    {
        if (q.getResult() == juce::File())
            return;
        auto f = q.getResult();
        if (! f.hasFileExtension (Bibliotheque::extPreset)) // ajoutee ici : la boite n'a pas pu avertir d'un remplacement
            f = f.getSiblingFile (f.getFileName() + Bibliotheque::extPreset).getNonexistentSibling();
        dire (Bibliotheque::ecrirePreset (f, ctx.e(), f.getFileNameWithoutExtension(), biblio.categorie.getText(), processor.banque) ? fr ("Preset exporté, avec ses samples.") : fr ("Écriture impossible à cet endroit."));
    });
}

/** Un fichier de preset depose sur la fenetre : range, puis charge. */
void PluginEditor::recevoir (const juce::File& f)
{
    juce::String erreur;
    const auto r = Bibliotheque::importer (f, erreur);
    if (erreur.isNotEmpty())
        return dire (erreur);
    if (r.hasFileExtension (Bibliotheque::extAutomation))
        return dire (r.getFileNameWithoutExtension() + fr (" rangé dans User : bouton Presets d'une lane."));
    biblio.relire();
    if (chargerPreset ({ r.getFileNameWithoutExtension(), r.getParentDirectory().getFileName(), -1, r }))
        dire (r.getFileNameWithoutExtension() + fr (" rangé dans ") + r.getParentDirectory().getFileName() + ".");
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
        s << l.uid << ',' << l.nom << ',' << (int) l.type << (int) l.on << (int) l.solo << (int) l.verrou << (int) l.ouverte << ',' << l.act << ',' << l.couleur << ':';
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
        s << (int) l->type << (int) l->verrou << l->smp.id << (int) l->passagePre << juce::String (l->verrousChoix.to_string());
        for (int f : l->ordre)
            s << ' ' << f << (int) l->fx[(size_t) f];
        for (int k : l->ch)
            s << '.' << k;
        for (const auto& f : l->lfo)
            s << '~' << (int) f.on << f.forme << f.cible << (int) f.pre;
        if (const auto* q = ctx.blocChoisi (l->uid))
            s << '#' << q->num << q->id << (int) q->boucle << (int) q->envers << (int) q->warp;
        s << l->couleur;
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
    liste.synchroniser();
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
    nomPreset.setButtonText (e.preset.isEmpty() ? "Preset" : e.preset);
    ton.setSelectedId (e.ton + 2, juce::dontSendNotification);
    rayons.setToggleState (biblio.isVisible(), juce::dontSendNotification);
    samples.setToggleState (ctx.vue.audio, juce::dontSendNotification);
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
    if (! dose.isMouseButtonDown() && std::abs (dose.getValue() - processor.dose()) > 1.0e-4)
    {
        dose.setValue (processor.dose(), juce::dontSendNotification);
        repaint (zDoseTexte);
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
                                                 + (ctx.vue.crayon ? fr ("crayon : dessine dans la lane, Maj pour des marches") : ctx.vue.audio && ctx.blocChoisi (ctx.vue.rang) != nullptr ? fr ("bandeau : déplacer, bord : couper, Maj + bord : étirer, coin : fondu, A : automations") : fr ("clic : un point, glisser : sélection, Alt + glisser : courber"));
    droz::ui::drawFooter (g, getLocalBounds().withRight (jauge.getX()), pied); // le reste du pied : la jauge
    g.setColour (c::line);
    g.fillRect (jauge.getX(), getHeight() - m::footer, getWidth() - jauge.getX(), 1);
    g.setColour (c::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (fr ("DURÉE"), zLabels[0], juce::Justification::centredLeft, false);
    g.drawText ("RANDOM", zLabels[1], juce::Justification::centredLeft, false);
    g.setFont (droz::ui::body (13.0f));
    g.setColour (ctx.dose() > 1 ? c::evolution : c::text);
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
    g.drawText (fr ("TONALITÉ"), zTon, juce::Justification::centredLeft, false);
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
    nommer.setBounds (r);
    jauge.setBounds (getWidth() - m::margin - 6 - 176, getHeight() - m::footer, 176, m::footer);
    r.removeFromTop (m::header);
    r.removeFromBottom (m::footer);

    // premiere ligne : ecoute, duree, outils, random ; a droite preset, annuler, retablir, WAV, aide.
    // A la largeur minimale tout tient sans les titres ; la place en plus va aux titres, puis au preset et aux ecarts.
    auto b = r.removeFromTop (m::row + 16).reduced (m::margin, 8);
    int libre = getWidth() - largeurMin;
    auto donner = [&libre] (int n) { const bool oui = libre >= n; libre -= oui ? n : 0; return oui; };
    const bool titres = donner (52 + 62);
    const int plus = juce::jlimit (0, 60, libre / 2), espace = 6 + juce::jlimit (0, 14, (libre - plus) / 12);
    auto pose = [&b] (juce::Component& q, int l, int ecart = 4) { q.setBounds (b.removeFromLeft (l)); b.removeFromLeft (ecart); };
    auto d = [&b] (juce::Component& q, int l, int ecart = 4) { q.setBounds (b.removeFromRight (l)); b.removeFromRight (ecart); };
    d (aide, 26);
    d (wav, 48);
    d (retablir, 26);
    d (annuler, 26);
    d (apres, 24);
    d (nomPreset, 112 + plus, 2);
    d (avant, 24, 2);
    d (rayons, 26, 2);
    pose (retour, 30);
    pose (bJouer, 62);
    pose (bBoucle, 70, espace);
    zLabels[0] = b.removeFromLeft (titres ? 52 : 0);
    pose (duree, 96, espace);
    pose (points, 28);
    pose (crayon, 28);
    pose (samples, 28);
    pose (grille, 76, espace);
    zLabels[1] = b.removeFromLeft (titres ? 62 : 0);
    pose (dose, 74 + juce::jlimit (0, 60, (libre - plus) / 3), 4);
    zDoseTexte = b.removeFromLeft (38);
    pose (de, 114);
    pose (bAutomations, 100);
    pose (bSources, 72);

    auto h = r.removeFromTop (62).reduced (m::margin, 0);
    zInfos = h.removeFromLeft (Rangee::largeurTete + 1).withTrimmedTop (4);
    regle.setBounds (h.withTrimmedRight (10));
    zTon = zInfos.withTrimmedLeft (152).removeFromTop (18);
    ton.setBounds (zInfos.withTrimmedLeft (152).withTrimmedRight (10).withTrimmedTop (19).withHeight (m::row));
    biblio.setBounds (juce::Rectangle<int> (Navigateur::largeur, juce::jmin (Navigateur::hauteur, getHeight() - m::header - m::footer - 56)).withPosition (getWidth() - m::margin - Navigateur::largeur, m::header + m::row + 18));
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
    return f.size() > 0 && juce::File (f[0]).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg;transi;transiauto");
}
double PluginEditor::placeDepot (int x) const { return juce::jmin (.995, aimant (ctx, (double) (x - regle.getX()) / juce::jmax (1, regle.getWidth()), juce::ModifierKeys::getCurrentModifiers().isAltDown())); }
void PluginEditor::fileDragMove (const juce::StringArray& f, int x, int y)
{
    if (f.size() > 0 && juce::File (f[0]).hasFileExtension ("transi;transiauto"))
        return;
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
    if (juce::File (f[0]).hasFileExtension ("transi;transiauto"))
    {
        for (const auto& un : f)
            if (juce::File (un).hasFileExtension ("transi;transiauto"))
                recevoir (juce::File (un));
        return;
    }
    const auto* q = sous (x, y);
    const int uid = q != nullptr ? q->rang : 0;
    if (uid == 0 && (int) ctx.e().lanes.size() >= Etat::maxLanes)
        return dire (fr ("Déjà 10 lanes : dépose le son sur l'une d'elles."));
    ctx.ouvrir (menuDepot (juce::File (f[0]), uid, placeDepot (x)));
}

juce::PopupMenu PluginEditor::menuDepot (const juce::File& f, int uid, double u)
{
    juce::PopupMenu menu;
    const auto* l = ctx.lane (uid);
    const bool audio = l != nullptr && l->type == Type::audio;
    menu.addSectionHeader (uid <= 0 ? juce::String ("Nouvelle lane") : audio ? ctx.nom (uid) : ctx.nom (uid) + " devient");
    menu.addItem (audio ? fr ("Audio : ajouter ici") : juce::String ("Audio"), [this, f, uid, u] { charger (f, uid, Type::audio, u); });
    menu.addItem ("Granulaire", [this, f, uid] { charger (f, uid, Type::grain, 0); });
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
    int num = 0;
    ctx.changer ([&] (Etat& e)
    {
        if (uid <= 0)
        {
            auto n = nouvelleLane (t, ici);
            n.ouverte = true;
            e.lanes.push_back (n);
        }
        auto& l = *e.lane (ici);
        const bool deja = uid > 0 && l.type == Type::audio;
        changerType (l, t);
        l.smp = { id };
        if (t != Type::audio)
            return;
        if (! deja)
            l.blocs.clear();
        l.ouverte = true;
        RefSample s;
        s.id = id;
        s.temps = (u - e.centre) * e.mesures * temps4;
        s.tempo = processor.bpm();
        num = ajouterBloc (l, s, processor.banque.durees(), processor.bpm());
    });
    ctx.vue.rang = ici;
    ctx.vue.bloc = num;
    if (uid <= 0)
        ctx.montrerRang (ici);
    if (t == Type::audio)
        ctx.modeAudio (true);
    dire (erreur.isNotEmpty() ? erreur : t == Type::audio && num == 0 ? fr ("Cette lane est pleine : 64 samples.") : processor.banque.nomDe (id) + fr (" chargé, et gardé dans le projet."));
}
/** Bouton Charger : la lane garde son type. En audio, le sample choisi change de son sans bouger ; lane vide : il se pose au debut. */
void PluginEditor::charger (const juce::File& f, int uid)
{
    const auto* l = ctx.lane (uid);
    if (uid <= 0 || l == nullptr)
        return;
    if (const auto* s = ctx.blocChoisi (uid))
    {
        juce::String erreur;
        const auto id = processor.banque.charger (f, erreur);
        if (id.isNotEmpty())
            ctx.changerBloc (uid, s->num, [&] (RefSample& x) { x.id = id; });
        return dire (erreur.isNotEmpty() ? erreur : processor.banque.nomDe (id) + fr (" chargé, et gardé dans le projet."));
    }
    charger (f, uid, l->type == Type::synth ? Type::audio : l->type, 0);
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
    const bool choisis = q != nullptr && ! (ctx.vue.audio && ctx.blocChoisi (rang) != nullptr) && ctx.rangPoints == rang && ! ctx.points.empty() && *ctx.points.rbegin() < (int) q->size();
    if (k == juce::KeyPress::escapeKey)
    {
        page.setVisible (false);
        ouvrirNavigateur (false);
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
            t == 'd' ? ctx.dupliquerSuite (rang) : ctx.couper (rang, ctx.vue.debut); // la tete de lecture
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
    if (k.isKeyCode (juce::KeyPress::deleteKey) || k.isKeyCode (juce::KeyPress::backspaceKey))
        if (const auto* s = ctx.blocChoisi (rang); s != nullptr && ctx.vue.audio)
        {
            ctx.supprimerBloc (rang, s->num);
            return true;
        }
    if (! cmd && ! mod.isAltDown())
    {
        if (t == 'a')
        {
            ctx.modeAudio (! ctx.vue.audio);
            return true;
        }
        if (t == 'r')
            if (const auto* s = ctx.blocChoisi (rang))
            {
                ctx.changerBloc (rang, s->num, [] (RefSample& x) { retournerBloc (x); });
                return true;
            }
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
