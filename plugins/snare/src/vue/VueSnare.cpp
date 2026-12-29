#include "vue/VueSnare.h"

namespace snare::vue
{
using namespace droz::ui;

namespace
{
double maintenant() { return juce::Time::getMillisecondCounterHiRes(); }
const char* nomsOnglets[] { "Son", "Volume", "Pitch", "Filtre", "FX", "Master env" };
const char* nomsPages[] { "Layer", "Jeu", "Bibliothèque" };
} // namespace

VueSnare::VueSnare (ModeleSnare& modele)
    : m (modele), ctx (modele), explorateur (ctx), exportWav (ctx), visuel (ctx), details (ctx), pageLayer (ctx), pageFx (ctx), pageJeu (ctx),
      pageBiblio (ctx)
{
    ctx.choisir = [this] (int k) { choisirLayer (k); };
    ctx.deposer = [this] (const juce::String& q, int l, Role r, bool p) { deposer (q, l, r, p); };
    ctx.majOndes = [this] {
        ondes.setToggleState (! ctx.sommeCachee, juce::dontSendNotification);
        for (int k = 0; k < nbLayers; ++k)
            if (traces[k] != nullptr)
            {
                traces[k]->setToggleState (! ctx.traceCachee[k], juce::dontSendNotification);
                // layer coupe ou eteint : sa trace n'est pas montree, son bouton s'estompe
                const bool joue = m.param (prefixe (k) + "on") > 0.5f && m.param (prefixe (k) + "mute") < 0.5f;
                traces[k]->setAlpha (joue ? 1.0f : 0.4f);
            }
        for (auto& t : tuiles)
            if (t != nullptr)
                t->repaint();
        visuel.repaint();
    };

    // barre du haut
    addAndMakeVisible (presetPrec);
    addAndMakeVisible (presetSuiv);
    presetPrec.onClick = [this] { m.presetSuivant (-1); };
    presetSuiv.onClick = [this] { m.presetSuivant (1); };
    presets.setTooltip (fr ("Presets : clic pour l'explorateur (Snare, Heavy snare, Clap, Rim, et les vôtres dans "
                            "Documents/Droz/Snare/Presets). Un preset garde ses samples. * : modifié depuis le chargement."));
    presets.ouvrir = [this] { basculerExplorateur(); };
    addAndMakeVisible (presets);
    explorateur.fermer = [this] { explorateur.setVisible (false); };
    addChildComponent (explorateur);
    nomPreset.setFont (body (13.0f));
    nomPreset.setTooltip (fr ("Nom du preset. Entrée : valider. Échap : annuler."));
    nomPreset.onReturnKey = [this] {
        const auto t = nomPreset.getText();
        nomPreset.setVisible (false);
        if (! renommage)
            return sauverDans (t);
        if (m.renommerPreset (t))
            majEtat();
        else
            m.dire (fr ("Nom de preset invalide, ou fichier impossible à écrire"));
    };
    nomPreset.onEscapeKey = [this] { nomPreset.setVisible (false); };
    nomPreset.onFocusLost = [this] { nomPreset.setVisible (false); };
    addChildComponent (nomPreset);
    menu.setTooltip (fr ("Enregistrer, renommer ou supprimer le preset."));
    menu.onClick = [this] { menuPreset(); };
    annuler.setTooltip (fr ("Annule le dernier geste (Ctrl+Z)."));
    annuler.onClick = [this] { m.annuler(); };
    retablir.setTooltip (fr ("Rétablit ce qui a été annulé (Ctrl+Maj+Z)."));
    retablir.onClick = [this] { m.retablir(); };
    ab.setTooltip (fr ("Deux versions à comparer : passe de A à B et inversement (la première fois, B part de A)."));
    ab.onClick = [this] { m.basculerAB(); };
    parts.relier (m.apvts, "prt_on");
    parts.bouton.onClick = [this] {
        if (! parts.bouton.getToggleState())
            return;
        ctx.m.preparerParts();
        ecouteSiAuto();
    };
    deGlobal.onClick = [this] {
        m.tirerTout();
        ecouteSiAuto();
    };
    aligner.setTooltip (fr ("Aligne la phase de tous les layers sur la référence (le plus fort dans le grave, ou celle "
                            "choisie dans la page Jeu). Petits décalages et polarité ; rien si c'est déjà aligné."));
    aligner.onClick = [this] {
        m.toucher();
        m.aligner (-1);
        ecouteSiAuto();
    };
    ecouter.setTooltip (fr ("Joue le coup (comme une note MIDI à pleine vélocité)."));
    ecouter.onClick = [this] { m.hote().ecouter(); };
    auto_.setClickingTogglesState (true);
    auto_.setTooltip (fr ("Écoute auto : rejoue le coup à la fin de chaque geste (relâcher un potard, un point, un sample)."));
    auto_.onClick = [this] {
        const bool on = auto_.getToggleState();
        m.modifier ([on] (EtatUi& x) { x.ecouteAuto = on; }, true);
    };
    for (auto* c : std::initializer_list<juce::Component*> { &menu, &annuler, &retablir, &ab, &parts.bouton, &deGlobal, &aligner, &ecouter, &auto_, &exportWav })
        addAndMakeVisible (*c);

    // onglets du visuel et outils de l'editeur
    const char* aidesOnglets[] { "Forme d'onde du coup et de chaque layer, zones et fondus.", "Enveloppe de volume du layer choisi.",
                                 "Enveloppe de pitch du layer choisi (SYNTH : en Hz et en notes).",
                                 "Enveloppe du filtre du layer choisi (elle s'ajoute au potard Filtre).",
                                 "Chaîne d'effets sur le coup entier (reprise de Patafill) : un écran par module, à attraper.",
                                 "Master env : le volume du coup entier, tous layers ensemble, avant les FX. Dessinez une longueur "
                                 "précise : le Hasard ne la touche jamais, le coup reste tight." };
    for (int i = 0; i < 6; ++i)
    {
        onglets[i].setButtonText (fr (nomsOnglets[i]));
        onglets[i].setRadioGroupId (11);
        onglets[i].setClickingTogglesState (true);
        onglets[i].setTooltip (fr (aidesOnglets[i]));
        onglets[i].onClick = [this, i] {
            if (onglets[i].getToggleState())
                montrerOnglet (i);
        };
        addAndMakeVisible (onglets[i]);
    }
    onglets[0].setToggleState (true, juce::dontSendNotification);
    formes.setTooltip (fr ("Formes de départ pour cette enveloppe."));
    formes.onClick = [this] {
        juce::PopupMenu p;
        const auto noms = visuel.nomsFormes();
        for (int i = 0; i < noms.size(); ++i)
            p.addItem (i + 1, noms[i]);
        p.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&formes), [this, sur = juce::Component::SafePointer<juce::Component> (this)] (int r) {
            // fenetre fermee pendant que le menu etait ouvert (docs/PIEGES.md) : plus rien a toucher
            if (sur == nullptr)
                return;
            if (r > 0)
                visuel.appliquerForme (r - 1);
        });
    };
    copier.setTooltip (fr ("Copie cette enveloppe."));
    copier.onClick = [this] { visuel.copier(); };
    coller.setTooltip (fr ("Colle l'enveloppe copiée (même type : volume, pitch ou filtre)."));
    coller.onClick = [this] { visuel.coller(); };
    aimant.setClickingTogglesState (true);
    aimant.setToggleState (true, juce::dontSendNotification);
    aimant.setTooltip (fr ("Aimant : les points de pitch tombent sur les demi-tons."));
    aimant.onClick = [this] { visuel.aimant = aimant.getToggleState(); };
    logB.setClickingTogglesState (true);
    logB.setToggleState (true, juce::dontSendNotification);
    logB.setTooltip (fr ("Échelle du pitch de SYNTH : logarithmique (comme l'oreille) ou linéaire."));
    logB.onClick = [this] {
        visuel.logPitch = logB.getToggleState();
        visuel.repaint();
    };
    ondes.setToggleState (true, juce::dontSendNotification);
    ondes.onClick = [this] {
        ctx.sommeCachee = ! ctx.sommeCachee;
        ctx.majOndes();
    };
    for (int k = 0; k < nbLayers; ++k)
    {
        traces[k] = std::make_unique<Icone> (Icone::Forme::onde, fr ("Forme d'onde de ") + nomLayer (k)
                                                                     + fr (" : la montrer ou la cacher dans le visuel. "
                                                                           "Un layer coupé (M) ou éteint n'est jamais montré."));
        traces[k]->couleur = couleurLayer (k);
        traces[k]->setToggleState (true, juce::dontSendNotification);
        traces[k]->onClick = [this, k] {
            ctx.traceCachee[k] = ! ctx.traceCachee[k];
            ctx.majOndes();
        };
        addChildComponent (*traces[k]);
    }
    temps.setClickingTogglesState (true);
    temps.setTooltip (fr ("Axe du temps : linéaire (Lin) ou logarithmique (Log, l'attaque prend plus de place)."));
    temps.onClick = [this] {
        const bool lg = temps.getToggleState();
        temps.setButtonText (lg ? "Log" : "Lin");
        visuel.setLogTemps (lg);
    };
    crayon.setClickingTogglesState (true);
    crayon.setTooltip (fr ("Crayon (touche B) : dessinez la courbe à main levée dans Volume, Pitch ou Filtre. "
                           "Repasser sur un endroit remplace ce qui y était."));
    crayon.onClick = [this] {
        visuel.crayon = crayon.getToggleState();
        visuel.repaint();
    };
    menvOn.relier (m.apvts, "menv_on");
    addChildComponent (menvOn.bouton);
    lier.setClickingTogglesState (true);
    lier.setTooltip (fr ("Lier : la Longueur étire les trois enveloppes du layer ensemble."));
    lier.onClick = [this] { visuel.lier = lier.getToggleState(); };
    longueur.setTextBoxStyle (juce::Slider::TextBoxLeft, true, 70, metrics::row);
    longueur.textFromValueFunction = [this] (double v) {
        return etirement ? juce::String (juce::roundToInt (v)) + " %" : fr ("Longueur");
    };
    longueur.setRange (25.0, 400.0, 0.1);
    longueur.setSkewFactorFromMidPoint (100.0);
    longueur.setValue (100.0, juce::dontSendNotification);
    longueur.setTooltip (fr ("Longueur : glisser pour étirer ou resserrer l'enveloppe dans le temps (avec Lier : les trois)."));
    longueur.onDragStart = [this] {
        etirement = true;
        visuel.debutEtirement();
    };
    longueur.onValueChange = [this] {
        if (etirement)
            visuel.etirer ((float) longueur.getValue() / 100.0f);
    };
    longueur.onDragEnd = [this] {
        etirement = false;
        visuel.finEtirement();
        longueur.setValue (100.0, juce::dontSendNotification);
        longueur.updateText();
    };
    phaseIci.setTooltip (fr ("SYNTH : la phase de départ (potard Phase) est respectée au point choisi. "
                             "Sans point choisi : au début du coup."));
    phaseIci.onClick = [this] { visuel.phaseIci(); };
    suit.setTooltip (fr ("SYNTH, avec Key allumé : le point choisi suit la note jouée (les autres restent fixes)."));
    suit.onClick = [this] { visuel.suitLaNote(); };
    for (auto* c : std::initializer_list<juce::Component*> { &formes, &copier, &coller, &aimant, &logB, &lier, &longueur, &phaseIci, &suit, &temps, &ondes, &crayon })
        addChildComponent (*c);

    visuel.geste = [this] { ecouteSiAuto(); };
    addAndMakeVisible (visuel);
    details.fermer = [this] { details.setVisible (false); };
    addChildComponent (details);
    pageLayer.basculerDetails = [this] {
        details.setVisible (! details.isVisible());
        if (details.isVisible())
            details.toFront (false);
    };

    // pages
    const char* aidesPages[] { "Réglages du layer choisi.", "Vélocité, micro-variations, hasard, alignement.",
                               "Samples : sons de test, Usine, vos dossiers." };
    for (int i = 0; i < 3; ++i)
    {
        pages[i].setButtonText (fr (nomsPages[i]));
        pages[i].setRadioGroupId (12);
        pages[i].setClickingTogglesState (true);
        pages[i].setTooltip (fr (aidesPages[i]));
        pages[i].onClick = [this, i] {
            if (pages[i].getToggleState())
                montrerPage (i);
        };
        addAndMakeVisible (pages[i]);
    }
    pages[0].setToggleState (true, juce::dontSendNotification);
    addAndMakeVisible (pageLayer);
    addChildComponent (pageFx);
    addChildComponent (pageJeu);
    addChildComponent (pageBiblio);

    for (int k = 0; k < nbLayers; ++k)
    {
        tuiles[k] = std::make_unique<TuileLayer> (ctx, k);
        tuiles[k]->geste = [this] { ecouteSiAuto(); };
        addAndMakeVisible (*tuiles[k]);
    }

    setWantsKeyboardFocus (true);
    addMouseListener (this, true);
    m.addChangeListener (this);
    m.setApercuActif (true);
    majEtat();
    majOutils();
    startTimerHz (15);
}

VueSnare::~VueSnare()
{
    m.setApercuActif (false);
    m.removeChangeListener (this);
    removeMouseListener (this);
}

//==============================================================================
void VueSnare::choisirLayer (int k)
{
    k = std::clamp (k, 0, nbLayers - 1);
    if (k == ctx.layer)
        return;
    ctx.layer = k;
    pageLayer.majLayer();
    pageJeu.majLayer();
    if (k != idxSynth)
        details.setVisible (false);
    for (auto& t : tuiles)
        t->repaint();
    majOutils();
    visuel.repaint();
    pageBiblio.repaint();
}

void VueSnare::montrerOnglet (int o)
{
    o = std::clamp (o, 0, 5);
    onglets[o].setToggleState (true, juce::dontSendNotification);
    const bool master = o == 5;
    modeFx = o == 4;
    // FX : la chaine prend toute la place entre les onglets et les tuiles
    pageFx.setVisible (modeFx);
    visuel.setVisible (! modeFx);
    for (auto& b : pages)
        b.setVisible (! modeFx);
    if (modeFx)
        details.setVisible (false);
    else
        visuel.setOnglet (master ? (int) VisuelSnare::master : o);
    montrerPage (page);
}

void VueSnare::montrerPage (int p)
{
    page = std::clamp (p, 0, 2);
    pages[page].setToggleState (true, juce::dontSendNotification);
    pageLayer.setVisible (! modeFx && page == 0);
    pageJeu.setVisible (! modeFx && page == 1);
    pageBiblio.setVisible (! modeFx && page == 2);
    if (page == 2)
        pageBiblio.rafraichir();
    majOutils();
}

void VueSnare::majOutils()
{
    const int o = visuel.onglet();
    const bool env = ! modeFx && o != VisuelSnare::son;
    const bool synthPitch = ! modeFx && o == VisuelSnare::pitch && ctx.layer == idxSynth;
    formes.setVisible (env);
    crayon.setVisible (env);
    copier.setVisible (env);
    coller.setVisible (env);
    lier.setVisible (env && o != VisuelSnare::master); // une seule courbe : rien a lier
    menvOn.bouton.setVisible (! modeFx && o == VisuelSnare::master);
    longueur.setVisible (env);
    aimant.setVisible (! modeFx && o == VisuelSnare::pitch);
    logB.setVisible (synthPitch);
    phaseIci.setVisible (synthPitch);
    suit.setVisible (synthPitch);
    temps.setVisible (! modeFx);
    ondes.setVisible (! modeFx);
    for (auto& t : traces)
        t->setVisible (! modeFx);
    resized();
}

//==============================================================================
void VueSnare::changeListenerCallback (juce::ChangeBroadcaster*)
{
    ++compteur;
    majEtat();
}

void VueSnare::majEtat()
{
    const auto& e = m.etat();
    if (ctx.majOndes)
        ctx.majOndes(); // un layer coupe ou eteint : sa trace disparait
    annuler.setEnabled (m.peutAnnuler());
    retablir.setEnabled (m.peutRetablir());
    ab.setButtonText (m.abActif() == 0 ? "A / b" : "a / B");
    ab.setToggleState (m.abActif() == 1, juce::dontSendNotification);
    auto_.setToggleState (e.ecouteAuto, juce::dontSendNotification);

    const auto noms = m.nomsPresets();
    if (noms != nomsConnus)
    {
        nomsConnus = noms;
        if (explorateur.isVisible())
            explorateur.majListe();
    }
    presets.setText (m.nomPreset() + (m.presetModifie() ? " *" : ""), juce::dontSendNotification);
    explorateur.repaint();

    if (m.message() != messageAffiche)
    {
        messageAffiche = m.message();
        messageDepuis = maintenant();
    }
    pageLayer.majEtat();
    pageFx.majEtat();
    pageJeu.majEtat();
    for (auto& t : tuiles)
        t->majEtat();
    visuel.repaint();
    repaint (getLocalBounds().removeFromBottom (metrics::footer));
}

void VueSnare::timerCallback()
{
    if (auto a = m.apercu(); a != nullptr && a->generation != dernierApercu)
    {
        dernierApercu = a->generation;
        for (auto& t : tuiles)
            t->repaint();
        exportWav.repaint();
    }
    // le message s'efface au bout de 6 s
    if (messageAffiche.isNotEmpty() && maintenant() - messageDepuis > 6000.0)
        repaint (getLocalBounds().removeFromBottom (metrics::footer));
}

void VueSnare::ecouteSiAuto()
{
    if (m.etat().ecouteAuto)
    {
        m.hote().ecouter();
        derniereEcoute = maintenant();
    }
}

void VueSnare::mouseDown (const juce::MouseEvent& e)
{
    m.toucher();
    compteurAuClic = compteur;
    if (e.eventComponent != &nomPreset && dynamic_cast<juce::TextEditor*> (e.eventComponent) == nullptr)
        grabKeyboardFocus();
}

void VueSnare::mouseUp (const juce::MouseEvent& e)
{
    // ecoute auto : un potard, un bouton ou un geste a change le son -> on rejoue a la fin du geste
    if (e.eventComponent == &ecouter || e.eventComponent == &auto_)
        return;
    const int avant = compteurAuClic;
    juce::Component::SafePointer<VueSnare> moi (this);
    juce::Timer::callAfterDelay (200, [moi, avant] {
        if (moi != nullptr && moi->compteur != avant && maintenant() - moi->derniereEcoute > 400.0)
            moi->ecouteSiAuto();
    });
}

bool VueSnare::keyPressed (const juce::KeyPress& k)
{
    const auto mods = k.getModifiers();
    const bool ctrl = mods.isCommandDown() || mods.isCtrlDown();
    const int c = k.getKeyCode();
    if (ctrl && (c == 'Z' || c == 'z'))
    {
        if (mods.isShiftDown())
            m.retablir();
        else
            m.annuler();
        return true;
    }
    if (ctrl && (c == 'Y' || c == 'y'))
    {
        m.retablir();
        return true;
    }
    if (k == juce::KeyPress::escapeKey && explorateur.isVisible())
    {
        explorateur.setVisible (false);
        return true;
    }
    if (! ctrl && (c == 'b' || c == 'B') && ! modeFx && visuel.onglet() != VisuelSnare::son)
    {
        crayon.setToggleState (! crayon.getToggleState(), juce::sendNotificationSync);
        return true;
    }
    if (! ctrl && (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey))
    {
        if (! modeFx && visuel.onglet() != VisuelSnare::son && visuel.supprimerSelection())
            return true;
        m.toucher();
        m.viderLayer (ctx.layer);
        return true;
    }
    if (! ctrl && ! mods.isAltDown() && c >= '1' && c <= '7')
    {
        choisirLayer (c - '1');
        return true;
    }
    return false; // le reste va a l'hote (raccourcis d'Ableton)
}

//==============================================================================
bool VueSnare::chargerDans (const juce::String& quoi, int k)
{
    if (k < 0 || k >= nbSamples)
        return false;
    if (quoi.startsWith ("biblio:"))
    {
        if (const auto* en = m.bibliotheque.trouver (quoi.fromFirstOccurrenceOf ("biblio:", false, false)))
            return m.chargerEntree (k, *en);
        m.dire (fr ("Sample introuvable dans la Bibliothèque"));
        return false;
    }
    if (quoi == "export")
    {
        // reechantillonner : le coup entier, master compris, devient le sample du layer
        auto b = m.rendreExport();
        if (b.getNumSamples() == 0)
            return false;
        if (auto ech = Decodeur::depuisTampon (b, m.hote().frequence(), "Coup " + m.nomPreset()))
        {
            m.chargerEch (k, ech, {});
            m.valider();
            m.dire (nomLayer (k) + fr (" : coup rééchantillonné"));
            return true;
        }
        return false;
    }
    return m.chargerFichier (k, juce::File (quoi));
}

void VueSnare::deposer (const juce::String& quoi, int layer, Role role, bool parRole)
{
    auto finir = [this, role, parRole] (int k) {
        if (parRole)
            m.setRole (k, role);
        choisirLayer (k);
        majEtat();
        ecouteSiAuto();
    };
    m.toucher();
    if (layer >= 0)
    {
        if (chargerDans (quoi, layer))
            finir (layer);
        return;
    }
    // premier layer vide qui a deja ce role, sinon premier layer vide
    int cible = -1;
    if (parRole)
        for (int k = 0; k < nbSamples && cible < 0; ++k)
            if (m.etat().l[k].ech == nullptr && (int) m.param (prefixe (k) + "role") == (int) role)
                cible = k;
    if (cible < 0)
        cible = m.premierLayerVide();
    if (cible >= 0)
    {
        if (chargerDans (quoi, cible))
            finir (cible);
        return;
    }
    // tout est pris : on demande lequel remplacer
    juce::PopupMenu p;
    p.addSectionHeader (fr ("Les six layers sont pris : remplacer lequel ?"));
    for (int k = 0; k < nbSamples; ++k)
    {
        const auto& u = m.etat().l[k];
        p.addItem (k + 1, nomLayer (k) + "  ·  " + nomRole (static_cast<Role> ((int) m.param (prefixe (k) + "role"))) + "  ·  "
                              + (u.ech != nullptr ? juce::String::fromUTF8 (u.ech->nom.c_str()) : juce::String()));
    }
    p.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&visuel).withMousePosition(), [this, sur = juce::Component::SafePointer<juce::Component> (this), quoi, finir] (int r) {
        // fenetre fermee pendant que le menu etait ouvert (docs/PIEGES.md) : plus rien a toucher
        if (sur == nullptr)
            return;
        if (r > 0 && chargerDans (quoi, r - 1))
            finir (r - 1);
    });
}

bool VueSnare::shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& d, juce::StringArray& files,
                                                     bool& canMoveFiles)
{
    if (d.description.toString() != "export")
        return false;
    juce::String raison;
    const auto f = m.ecrireExport (&raison);
    if (! f.existsAsFile())
    {
        m.dire (fr ("Export impossible : ") + raison);
        return false;
    }
    files.add (f.getFullPathName());
    canMoveFiles = false;
    m.dire (fr ("Export : ") + f.getFileName());
    return true;
}

//==============================================================================
void VueSnare::menuPreset()
{
    juce::PopupMenu p;
    const bool fichier = m.presetFichier();
    p.addItem (1, fr ("Enregistrer"), fichier);
    p.addItem (2, fr ("Enregistrer sous…"));
    p.addItem (3, fr ("Renommer…"), fichier);
    p.addItem (4, fr ("Supprimer"), fichier);
    p.addSeparator();
    p.addItem (5, fr ("Ouvrir le dossier des presets"));
    p.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&menu), [this, sur = juce::Component::SafePointer<juce::Component> (this)] (int r) {
        // fenetre fermee pendant que le menu etait ouvert (docs/PIEGES.md) : plus rien a toucher
        if (sur == nullptr)
            return;
        switch (r)
        {
            case 1: m.sauverPreset (m.nomPreset()); break;
            case 2: demanderNom (false); break;
            case 3: demanderNom (true); break;
            case 4: m.supprimerPreset(); break;
            case 5:
            {
                const auto d = Bibliotheque::dossierPresets();
                d.createDirectory();
                d.startAsProcess();
                break;
            }
            default: break;
        }
        majEtat();
    });
}

void VueSnare::basculerExplorateur()
{
    if (explorateur.isVisible())
        return explorateur.setVisible (false);
    explorateur.ouvrir();
    explorateur.setVisible (true);
    explorateur.toFront (true);
    resized();
}

void VueSnare::sauverDans (const juce::String& nom)
{
    // ou ranger le preset : une categorie de l'explorateur
    const auto& cats = ModeleSnare::categoriesPresets();
    const auto liste = m.listePresets();
    const int cours = m.indexPreset();
    const auto actuelle = cours >= 0 && cours < (int) liste.size() ? liste[(size_t) cours].categorie : cats[cats.size() - 1];
    juce::PopupMenu p;
    p.addSectionHeader (fr ("Ranger « ") + nom + fr (" » dans"));
    for (int i = 0; i < cats.size(); ++i)
        p.addItem (i + 1, cats[i], true, cats[i] == actuelle);
    p.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presets), [this, sur = juce::Component::SafePointer<juce::Component> (this), nom] (int r) {
        // fenetre fermee pendant que le menu etait ouvert (docs/PIEGES.md) : plus rien a toucher
        if (sur == nullptr)
            return;
        if (r <= 0)
            return;
        if (m.sauverPreset (nom, ModeleSnare::categoriesPresets()[r - 1]))
        {
            if (explorateur.isVisible())
                explorateur.ouvrir();
            majEtat();
        }
        else
            m.dire (fr ("Nom de preset invalide, ou fichier impossible à écrire"));
    });
}

void VueSnare::demanderNom (bool renommer)
{
    renommage = renommer;
    nomPreset.setBounds (presets.getBounds());
    nomPreset.setText (renommer ? m.nomPreset() : (m.presetFichier() ? m.nomPreset() + " 2" : fr ("Ma snare")), false);
    nomPreset.setVisible (true);
    nomPreset.toFront (true);
    nomPreset.grabKeyboardFocus();
    nomPreset.selectAll();
}

//==============================================================================
void VueSnare::paint (juce::Graphics& g)
{
    juce::String pied = messageAffiche.isNotEmpty() && maintenant() - messageDepuis < 6000.0
                            ? messageAffiche
                            : fr ("1 à 7 : choisir un layer   ·   Ctrl+Z / Ctrl+Maj+Z : annuler / rétablir   ·   "
                                  "Suppr : vider le layer   ·   Glisser EXPORT WAV vers Ableton");
    drawFooter (g, getLocalBounds(), pied);
}

void VueSnare::paintOverChildren (juce::Graphics& g)
{
    // cadre du bouton Parts : double trait orange (allume) ou simple trait (eteint), pour dire "c'est un mode"
    const auto b = parts.bouton.getBounds().toFloat();
    const bool on = parts.bouton.getToggleState();
    g.setColour (colours::accent.withMultipliedAlpha (on ? 1.0f : 0.55f));
    g.drawRoundedRectangle (b.expanded (3.0f), metrics::corner + 2.0f, 1.5f);
    if (on)
        g.drawRoundedRectangle (b.expanded (5.0f), metrics::corner + 4.0f, 1.0f);
}

void VueSnare::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (metrics::footer);
    r = r.reduced (metrics::margin, 0);
    r.removeFromTop (8);

    // barre du haut
    {
        auto b = r.removeFromTop (metrics::row);
        auto place = [&b] (juce::Component& c, int w, bool droite = false) {
            c.setBounds (droite ? b.removeFromRight (w) : b.removeFromLeft (w));
            if (droite)
                b.removeFromRight (6);
            else
                b.removeFromLeft (6);
        };
        place (exportWav, 130, true);
        place (auto_, 96, true);
        place (ecouter, 72, true);
        b.removeFromRight (6);
        place (aligner, 72, true);
        place (deGlobal, 24, true);
        b.removeFromRight (6);
        place (parts.bouton, 92, true);
        b.removeFromRight (6);
        // Parts change le mode du plugin : bouton plus grand que les autres, avec un cadre (paintOverChildren)
        parts.bouton.setBounds (parts.bouton.getBounds().expanded (0, 3));
        place (ab, 56, true);
        b.removeFromRight (6);
        place (retablir, 72, true);
        place (annuler, 72, true);
        b.removeFromRight (6);
        place (presetPrec, 24);
        const int wc = std::clamp (b.getWidth() - 24 - 6 - 70 - 6, 120, 360);
        place (presets, wc);
        place (presetSuiv, 24);
        place (menu, 70);
        if (nomPreset.isVisible())
            nomPreset.setBounds (presets.getBounds());
        explorateur.setBounds (presets.getX() - 30, b.getBottom() + 4, 560, 320);
    }
    r.removeFromTop (8);

    // onglets du visuel et outils
    {
        auto b = r.removeFromTop (metrics::row);
        for (auto& o : onglets)
        {
            o.setBounds (b.removeFromLeft (&o == &onglets[5] ? 88 : 66));
            b.removeFromLeft (4);
        }
        b.removeFromLeft (8);
        if (temps.isVisible())
        {
            temps.setBounds (b.removeFromRight (44));
            b.removeFromRight (4);
            ondes.setBounds (b.removeFromRight (28));
            b.removeFromRight (6);
            for (int k = nbLayers; --k >= 0;)
                traces[k]->setBounds (b.removeFromRight (22));
            b.removeFromRight (8);
        }
        // outils a droite ; s'il manque de la place, Log puis Lier puis Aimant se cachent
        juce::Component* outils[] { &menvOn.bouton, &formes, &copier, &coller, &longueur, &lier, &aimant, &logB, &phaseIci, &suit, &crayon };
        const int largeurs[] { 44, 70, 60, 60, 150, 48, 64, 44, 72, 88, 68 };
        bool montre[11];
        int total = 0;
        for (int i = 0; i < 11; ++i)
        {
            montre[i] = outils[i]->isVisible();
            if (montre[i])
                total += largeurs[i] + 4;
        }
        for (int cache : { 7, 5, 6, 3, 2, 1, 4 })
            if (total > b.getWidth() && montre[cache])
            {
                montre[cache] = false;
                total -= largeurs[cache] + 4;
            }
        b = b.removeFromRight (std::min (total, b.getWidth()));
        for (int i = 0; i < 11; ++i)
        {
            if (! montre[i])
            {
                outils[i]->setBounds ({});
                continue;
            }
            outils[i]->setBounds (b.removeFromLeft (largeurs[i]));
            b.removeFromLeft (4);
        }
    }
    r.removeFromTop (6);

    // tuiles des layers
    auto t = r.removeFromBottom (88);
    r.removeFromBottom (10);
    {
        const int w = (t.getWidth() - 6 * 8) / nbLayers;
        for (int k = 0; k < nbLayers; ++k)
        {
            tuiles[k]->setBounds (t.removeFromLeft (w));
            t.removeFromLeft (8);
        }
    }

    pageFx.setBounds (r);

    // pages
    const int hPage = page == 2 ? std::max (200, r.getHeight() / 2 - 40) : metrics::row + 4 + metrics::knobHeight + 14; // + 14 : le potard Filtre, plus gros
    auto p = r.removeFromBottom (hPage);
    r.removeFromBottom (6);
    {
        auto b = r.removeFromBottom (metrics::row);
        for (auto& o : pages)
        {
            o.setBounds (b.removeFromLeft (o.getButtonText().length() > 7 ? 104 : 72));
            b.removeFromLeft (4);
        }
    }
    r.removeFromBottom (10);
    for (juce::Component* c : { (juce::Component*) &pageLayer, (juce::Component*) &pageJeu,
                                (juce::Component*) &pageBiblio })
        c->setBounds (p);

    visuel.setBounds (r);
    details.setBounds (r.withSizeKeepingCentre (std::min (r.getWidth() - 40, 720), std::min (r.getHeight() - 20, 236)));
}
} // namespace snare::vue
