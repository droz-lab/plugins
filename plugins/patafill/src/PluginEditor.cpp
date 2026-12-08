#include "PluginEditor.h"

using pf::ui::u8;
namespace c = pf::look::colours;
namespace m = pf::look::metrics;

namespace
{
// Zones de la fenetre a sa taille de base (1400 x 880). Barre d'outils commune aux deux pages, puis la page.
const juce::Rectangle<int> zBarre { 16, 54, 1368, 28 };
const juce::Rectangle<int> zPage { 0, 92, 1400, 756 };
// Page Fill (coordonnees de la page).
const juce::Rectangle<int> zGrille { 16, 0, 1010, 252 };
const juce::Rectangle<int> zGeneration { 1038, 0, 346, 252 };
const juce::Rectangle<int> zSons { 16, 264, 1368, 492 };
// Page Effets.
const juce::Rectangle<int> zMaster { 16, 34, 1148, 396 };
const juce::Rectangle<int> zSortie { 1184, 34, 200, 396 };

const char* nomsLongueur[] = { "1 temps", "2 temps", "1 mesure", "2 mesures" };
} // namespace

//==============================================================================
BoutonGlisser::BoutonGlisser (PluginProcessor& p) : proc (p)
{
    setTooltip (u8 ("Glisse ce bouton dans l'arrangement de Live : le fill courant est rendu en WAV (au tempo du projet, "
                    "chaîne master comprise) puis déposé. Un simple clic rend le fichier sans le glisser."));
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

void BoutonGlisser::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (enCours ? c::accent : c::panel);
    g.fillRoundedRectangle (r, m::corner);
    g.setColour (c::accent);
    g.drawRoundedRectangle (r, m::corner, enCours ? 1.0f : 1.4f);
    g.setColour (enCours ? c::background : c::accent);
    g.setFont (pf::look::caps (10.0f));
    g.drawText ("DRAG", getLocalBounds(), juce::Justification::centred);
}

void BoutonGlisser::mouseDrag (const juce::MouseEvent& e)
{
    if (enCours || e.getDistanceFromDragStart() < 6)
        return;
    enCours = true;
    repaint();
    const auto fichier = proc.rendreFichier (queue);
    if (! fichier.existsAsFile())
    {
        enCours = false;
        repaint();
        if (message)
            message (u8 ("Rendu impossible (dossier temporaire inaccessible)."));
        return;
    }
    if (message)
        message (u8 ("Dépose le fichier dans Live : ") + fichier.getFileName());
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ fichier.getFullPathName() }, false, this, [this] {
        enCours = false;
        repaint();
    });
}

void BoutonGlisser::mouseUp (const juce::MouseEvent& e)
{
    if (enCours || e.getDistanceFromDragStart() >= 6)
        return;
    const auto fichier = proc.rendreFichier (queue);
    if (message)
        message (fichier.existsAsFile() ? u8 ("Fichier prêt : ") + fichier.getFullPathName() : u8 ("Rendu impossible."));
}

//==============================================================================
pf::look::Knob& Contenu::potard (juce::Component& parent, const char* id, const char* nom, const char* aide, const char* suffixe, bool petit)
{
    potards.push_back (std::make_unique<pf::look::Knob> (u8 (nom), u8 (aide) + u8 (" Double-clic : valeur par défaut."), u8 (suffixe)));
    auto& k = *potards.back();
    if (petit)
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, pf::ui::petitLarge, 16);
    attaches.push_back (std::make_unique<Attache> (proc.apvts, id, k.slider));
    parent.addAndMakeVisible (k);
    return k;
}

void Contenu::liste (juce::Component& parent, juce::ComboBox& cb, const char* id, const char* aide)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
        cb.addItemList (p->choices, 1);
    cb.setTooltip (u8 (aide));
    attachesListes.push_back (std::make_unique<AttacheListe> (proc.apvts, id, cb));
    parent.addAndMakeVisible (cb);
}

void Contenu::module (const char* titre, const char* idMarche, std::vector<pf::look::Knob*> ks)
{
    Module mo;
    mo.titre = u8 (titre);
    mo.marche = std::make_unique<juce::ToggleButton> (u8 (titre));
    mo.marche->setTooltip (u8 ("Allume ou éteint ce module de la chaîne master (sans clic)."));
    mo.attache = std::make_unique<AttacheBouton> (proc.apvts, idMarche, *mo.marche);
    pageEffets.addAndMakeVisible (*mo.marche);
    mo.potards = std::move (ks);
    modules.push_back (std::move (mo));
}

Contenu::Contenu (PluginProcessor& p) : proc (p), pool (p, selection), grille (p, selection)
{
    addAndMakeVisible (pageFill);
    addChildComponent (pageEffets);
    pageFill.addAndMakeVisible (pool);
    pageFill.addAndMakeVisible (grille);
    pageFill.dessin = [this] (juce::Graphics& g) { dessinerFill (g); };
    pageEffets.dessin = [this] (juce::Graphics& g) { dessinerEffets (g); };

    // Onglets.
    ongletFill.setTooltip (u8 ("Page Fill : grille du fill, génération et réglages de chaque son."));
    ongletEffets.setTooltip (u8 ("Page Effets : la chaîne master, dans l'ordre du signal, et la sortie."));
    for (auto* o : { &ongletFill, &ongletEffets })
    {
        o->setClickingTogglesState (true);
        o->setRadioGroupId (1);
        addAndMakeVisible (*o);
    }
    ongletFill.onClick = [this] { montrerPage (0); };
    ongletEffets.onClick = [this] { montrerPage (1); };
    ongletFill.setToggleState (true, juce::dontSendNotification);

    // Barre d'outils.
    generer.setTooltip (u8 ("Génère un nouveau fill (nouvelle seed) et le pré-écoute. Désactivé quand Lock est allumé."));
    generer.onClick = [this] { proc.genererAuHasard (true); };
    ecouter.setTooltip (u8 ("Pré-écoute du fill courant, sans note MIDI."));
    ecouter.onClick = [this] { proc.ecouterFill(); };
    muter.setTooltip (u8 ("Mutate : une variante du fill courant. L'intensité se règle dans Génération."));
    muter.onClick = [this] { proc.muter(); };
    verrou.setClickingTogglesState (true);
    verrou.setTooltip (u8 ("Lock : fige le fill courant. Les notes MIDI le rejouent, Generate et l'édition sont désactivés."));
    attacheVerrou = std::make_unique<AttacheBouton> (proc.apvts, pf::ids::verrou, verrou);
    seed.setInputRestrictions (6, "0123456789");
    seed.setJustification (juce::Justification::centred);
    seed.setFont (pf::look::body (13.0f));
    seed.setTooltip (u8 ("Seed du fill. Tape un nombre puis Entrée pour retrouver ce fill (mêmes réglages, même pool)."));
    seed.onReturnKey = [this] {
        if (seed.getText().isNotEmpty())
            proc.generer (static_cast<std::uint32_t> (seed.getText().getLargeIntValue()), true);
        seed.giveAwayKeyboardFocus();
    };
    annuler.setTooltip (u8 ("Fill précédent dans l'historique (50 derniers fills)."));
    annuler.onClick = [this] { proc.annuler(); };
    refaire.setTooltip (u8 ("Fill suivant dans l'historique."));
    refaire.onClick = [this] { proc.refaire(); };
    liste (*this, mode, pf::ids::mode, "Mode : chaque note génère un nouveau fill, ou chaque note rejoue le fill affiché.");
    queue.setToggleState (true, juce::dontSendNotification);
    queue.setTooltip (u8 ("Drag : garder la queue de reverb et la fin des sons, ou couper pile à la fin du fill."));
    queue.onClick = [this] { glisser.queue = queue.getToggleState(); };
    glisser.message = [this] (const juce::String& t) { montrer (t); };
    avecPool.setTooltip (u8 ("Inclure le pool (audio compris) dans le preset. Sinon : réglages seulement, appliqués aux sons de même nom."));
    sauver.setTooltip (u8 ("Sauver un preset (réglages de génération, par son et chaîne master)."));
    sauver.onClick = [this] {
        choix = std::make_unique<juce::FileChooser> (u8 ("Sauver un preset Patafill"), juce::File(), "*.patafill");
        choix->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                            [this] (const juce::FileChooser& fc) {
                                auto f = fc.getResult();
                                if (f == juce::File())
                                    return;
                                f = f.withFileExtension ("patafill");
                                montrer (proc.sauverPreset (f, avecPool.getToggleState()) ? u8 ("Preset sauvé : ") + f.getFileName()
                                                                                           : u8 ("Impossible d'écrire ") + f.getFullPathName());
                            });
    };
    charger.setTooltip (u8 ("Charger un preset Patafill."));
    charger.onClick = [this] {
        choix = std::make_unique<juce::FileChooser> (u8 ("Charger un preset Patafill"), juce::File(), "*.patafill");
        choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc) {
            const auto f = fc.getResult();
            if (f == juce::File())
                return;
            montrer (proc.chargerPreset (f) ? u8 ("Preset chargé : ") + f.getFileName() : u8 ("Preset illisible : ") + f.getFileName());
            versionPool = -1;
        });
    };
    for (auto* comp : std::initializer_list<juce::Component*> { &generer, &ecouter, &muter, &verrou, &seed, &annuler, &refaire, &glisser, &queue, &avecPool, &sauver, &charger })
        addAndMakeVisible (comp);

    // Generation.
    generation = {
        &potard (pageFill, pf::ids::densite, "Densité", "Nombre de coups dans le fill : de quelques coups aérés à un roulement plein.", " %", true),
        &potard (pageFill, pf::ids::complexite, "Complexité", "Variété des sons, syncopes, ghost notes et ratchets.", " %", true),
        &potard (pageFill, pf::ids::swing, "Swing", "Recule les contretemps de la grille (rien en triolets).", " %", true),
        &potard (pageFill, pf::ids::ratchetProb, "Ratchets", "Probabilité des coups doublés, triplés ou quadruplés sur un pas.", " %", true),
        &potard (pageFill, pf::ids::veloSens, "Vélocité", "Sensibilité à la vélocité de la note MIDI (0 % : ignorée).", " %", true),
        &potard (pageFill, pf::ids::mutation, "Mutation", "Intensité de Mutate : de légers changements à une variation franche.", " %", true),
    };
    liste (pageFill, grilleChoix, pf::ids::grille, "Grille : la subdivision des coups. Mixte combine plusieurs subdivisions dans le même fill.");
    liste (pageFill, longueur, pf::ids::longueur, "Longueur du fill, en temps musicaux (suit la signature du projet).");
    liste (pageFill, ratchetMax, pf::ids::ratchetMax, "Nombre maximal de coups d'un ratchet.");

    // Master, dans l'ordre du signal.
    module ("Transient", pf::ids::tsOn, { &potard (pageEffets, pf::ids::tsAttaque, "Attaque", "Renforce (+) ou adoucit (-) les attaques.", " %"),
                                          &potard (pageEffets, pf::ids::tsMaintien, "Maintien", "Allonge (+) ou raccourcit (-) le corps des sons.", " %") });
    module ("EQ", pf::ids::eqOn, { &potard (pageEffets, pf::ids::eqCoupeBas, "Graves", "Coupe les graves sous cette fréquence (filtre coupe-bas de l'EQ, CCB Rack). 20 Hz : rien n'est coupé.", ""),
                                   &potard (pageEffets, pf::ids::eqB1Freq, "B1 fréq", "Fréquence de la première cloche.", ""),
                                   &potard (pageEffets, pf::ids::eqB1Gain, "B1 gain", "Gain de la première cloche.", " dB"),
                                   &potard (pageEffets, pf::ids::eqB2Freq, "B2 fréq", "Fréquence de la deuxième cloche.", ""),
                                   &potard (pageEffets, pf::ids::eqB2Gain, "B2 gain", "Gain de la deuxième cloche.", " dB"),
                                   &potard (pageEffets, pf::ids::eqCoupeHaut, "Aigus", "Coupe les aigus au-dessus de cette fréquence (filtre coupe-haut de l'EQ). 20 kHz : rien n'est coupé.", "") });
    module ("Compresseur", pf::ids::compOn, { &potard (pageEffets, pf::ids::compSeuil, "Seuil", "Seuil du compresseur de bus.", " dB"),
                                              &potard (pageEffets, pf::ids::compRatio, "Ratio", "Taux de compression.", ":1"),
                                              &potard (pageEffets, pf::ids::compAttaque, "Attaque", "Temps d'attaque : lent = les transitoires passent.", " ms"),
                                              &potard (pageEffets, pf::ids::compRelache, "Relâche", "Temps de relâchement.", " ms"),
                                              &potard (pageEffets, pf::ids::compGain, "Gain", "Gain de compensation.", " dB") });
    module ("OTT", pf::ids::ottOn, { &potard (pageEffets, pf::ids::ottMix, "Mix", "Dosage de l'OTT (multibande du CCB Rack), en parallèle.", " %"),
                                     &potard (pageEffets, pf::ids::ottProfondeur, "Force", "De la compression multibande classique à l'écrasement façon OTT.", " %") });
    module ("Saturation", pf::ids::satOn, { &potard (pageEffets, pf::ids::satDrive, "Drive", "Quantité de saturation (tanh, anti-repliement par antidérivée).", " dB"),
                                            &potard (pageEffets, pf::ids::satMix, "Mix", "Dosage de la saturation.", " %") });
    module ("Reverb", pf::ids::revOn, { &potard (pageEffets, pf::ids::revDuree, "Durée", "Durée de la reverb (CCB Rack).", " s"),
                                        &potard (pageEffets, pf::ids::revTaille, "Taille", "Taille de la pièce.", " %"),
                                        &potard (pageEffets, pf::ids::revMix, "Mix", "Dosage de la reverb.", " %") });
    module ("Clipper", pf::ids::clipOn, { &potard (pageEffets, pf::ids::clipDrive, "Drive", "Soft clipper : arrondit les crêtes, plus fort avec le drive.", " dB") });
    module ("Limiteur", pf::ids::limOn, { &potard (pageEffets, pf::ids::limPlafond, "Plafond", "Plafond du limiteur : rien ne le dépasse, ni 0 dBFS.", " dB") });
    mixGlobal = &potard (pageEffets, pf::ids::mix, "Mix", "Mélange du son sec des samples et du son passé dans la chaîne master.", " %");
    sortieGlobale = &potard (pageEffets, pf::ids::sortie, "Sortie", "Volume de sortie, avant le limiteur.", " dB");

    pool.message = [this] (const juce::String& t) { montrer (t); };
    grille.fillModifie = [this] { repaint (zBarre); };
    selection.ecouteurs.push_back ([this] {
        grille.repaint();
        pool.montrerSon (selection.son);
    });

    startTimerHz (20);
}

Contenu::~Contenu() { stopTimer(); }

void Contenu::montrer (const juce::String& t)
{
    message = t;
    messageAge = 0;
    repaint (getLocalBounds().removeFromBottom (m::footer));
}

void Contenu::majEtats()
{
    const bool fige = proc.params.verrou();
    generer.setEnabled (! fige);
    muter.setEnabled (! fige);
    seed.setEnabled (! fige);
    annuler.setEnabled (! fige && proc.positionHistorique() > 0);
    refaire.setEnabled (! fige && proc.positionHistorique() + 1 < proc.tailleHistorique());
}

void Contenu::timerCallback()
{
    const bool nouveau = proc.recevoirDuFilAudio();
    if (proc.versionPool() != versionPool)
    {
        versionPool = proc.versionPool();
        pool.rafraichir();
    }
    const auto& f = proc.fillCourant();
    if (nouveau || f.seed != seedAffichee)
    {
        seedAffichee = f.seed;
        if (! seed.hasKeyboardFocus (true))
            seed.setText (juce::String (static_cast<int> (f.seed)), false);
    }
    majEtats();
    if (++messageAge == 120) // 6 s
        message.clear();
    repaint (zBarre.withTrimmedLeft (380).withWidth (220)); // seed et historique
    repaint (getLocalBounds().removeFromBottom (m::footer));
}

void Contenu::paint (juce::Graphics& g)
{
    // Fond etoile : dessine une fois (taille de base), recopie a chaque image.
    if (! fond.isValid())
    {
        fond = juce::Image (juce::Image::RGB, largeur * 2, hauteur * 2, false);
        juce::Graphics gf (fond);
        gf.addTransform (juce::AffineTransform::scale (2.0f));
        pf::look::drawFond (gf, { 0, 0, largeur, hauteur });
    }
    g.drawImage (fond, getLocalBounds().toFloat());
    auto zone = pf::look::drawHeader (g, getLocalBounds(), "Patafill", JucePlugin_VersionString);

    // Pied : tempo, signature, fill, message.
    const auto& f = proc.fillCourant();
    const int l = std::clamp (static_cast<int> (proc.apvts.getRawParameterValue (pf::ids::longueur)->load()), 0, 3);
    juce::String pied = juce::String (proc.bpmHote(), 1).replace (".", ",") + " BPM  " + u8 ("·  ") + juce::String (proc.signatureNum()) + "/"
                        + juce::String (proc.signatureDen()) + u8 ("  ·  fill ") + u8 (nomsLongueur[l]) + ", " + juce::String (f.nbCoups)
                        + u8 (" coups, seed ") + juce::String (static_cast<int> (f.seed)) + (f.mutation != 0 ? u8 (" (mutée)") : juce::String());
    if (message.isNotEmpty())
        pied << u8 ("  ·  ") << message;
    pf::look::drawFooter (g, zone, pied);

    // Libelles de la barre.
    g.setColour (c::dim);
    g.setFont (pf::look::caps (9.0f));
    g.drawText ("SEED", seed.getBounds().withX (seed.getX() - 40).withWidth (36), juce::Justification::centredRight);
    g.setFont (pf::look::body (11.0f));
    g.drawText (juce::String (proc.positionHistorique() + 1) + " / " + juce::String (proc.tailleHistorique()),
                refaire.getBounds().withX (refaire.getRight() + 4).withWidth (52), juce::Justification::centredLeft);

}

void Contenu::montrerPage (int p)
{
    pageFill.setVisible (p == 0);
    pageEffets.setVisible (p == 1);
    repaint();
}

void Contenu::dessinerFill (juce::Graphics& g)
{
    pf::look::drawPanel (g, zGeneration, u8 ("Génération"));
    g.setColour (c::dim);
    g.setFont (pf::look::caps (9.0f));
    for (auto* cb : { &grilleChoix, &longueur, &ratchetMax })
    {
        const juce::String t = cb == &grilleChoix ? "GRILLE" : cb == &longueur ? "LONGUEUR" : "RATCHETS MAX";
        g.drawText (t, cb->getBounds().translated (0, -16).withHeight (14), juce::Justification::centredLeft);
    }
}

void Contenu::dessinerEffets (juce::Graphics& g)
{
    g.setColour (c::accent.withAlpha (0.85f));
    g.setFont (pf::look::caps (10.0f));
    g.drawText (u8 ("CHAÎNE MASTER"), zMaster.withHeight (16).translated (0, -24), juce::Justification::centredLeft);
    g.setColour (c::dim);
    g.setFont (pf::look::body (11.0f));
    g.drawText (u8 ("Dans l'ordre du signal, de gauche à droite puis la rangée du bas. Chaque module s'allume ou s'éteint sans clic."),
                zMaster.withHeight (16).translated (0, -24).withTrimmedLeft (120), juce::Justification::centredLeft);
    for (size_t i = 0; i < modules.size(); ++i)
    {
        const auto& mo = modules[i];
        pf::look::drawPanel (g, mo.zone);
        // Fleche vers le module suivant (meme rangee).
        if (i + 1 < modules.size() && modules[i + 1].zone.getY() == mo.zone.getY())
        {
            const float x = static_cast<float> (mo.zone.getRight()) + 2.0f, y = static_cast<float> (mo.zone.getCentreY());
            juce::Path f;
            f.addArrow ({ x, y, x + 12.0f, y }, 1.2f, 6.0f, 5.0f);
            g.setColour (c::jeu.withAlpha (0.7f));
            g.fillPath (f);
        }
    }
    pf::look::drawPanel (g, zSortie, "Sortie");
    // Une grande spirale sous la chaine : le ciel de Patafora.
    const auto bas = juce::Rectangle<float> (0.0f, static_cast<float> (zMaster.getBottom() + 20), static_cast<float> (getWidth()), 300.0f);
    pf::look::traitLumineux (g, pf::look::spirale (bas.getCentre().translated (0.0f, 40.0f), 520.0f, 110.0f, 6.0f), c::jeu.withAlpha (0.35f), 2.0f);
}

void Contenu::resized()
{
    pageFill.setBounds (zPage);
    pageEffets.setBounds (zPage);
    pool.setBounds (zSons);
    grille.setBounds (zGrille);

    // Onglets, dans l'en-tete a droite.
    ongletEffets.setBounds (largeur - 16 - 60 - 84, 10, 84, 24);
    ongletFill.setBounds (ongletEffets.getX() - 6 - 84, 10, 84, 24);

    // Barre d'outils.
    auto b = zBarre;
    auto place = [&b] (juce::Component& comp, int w, int ecart = 8) {
        comp.setBounds (b.removeFromLeft (w));
        b.removeFromLeft (ecart);
    };
    place (generer, 96);
    place (ecouter, 80);
    place (muter, 84);
    place (verrou, 64, 48);
    place (seed, 84);
    place (annuler, 28, 4);
    place (refaire, 28, 64);
    place (mode, 224);
    place (glisser, 84);
    place (queue, 76);
    charger.setBounds (b.removeFromRight (80));
    b.removeFromRight (8);
    sauver.setBounds (b.removeFromRight (80));
    b.removeFromRight (8);
    avecPool.setBounds (b.removeFromRight (120));

    // Generation : deux rangees de trois potards, puis les trois listes.
    {
        auto g = zGeneration.reduced (m::gap);
        g.removeFromTop (18);
        const int lk = g.getWidth() / 3;
        for (int rangee = 0; rangee < 2; ++rangee)
        {
            auto r = g.removeFromTop (78);
            for (int k = 0; k < 3; ++k)
                generation[static_cast<size_t> (rangee * 3 + k)]->setBounds (r.removeFromLeft (lk).withSizeKeepingCentre (76, 78));
        }
        g.removeFromTop (22);
        const int lc = (g.getWidth() - 2 * 8) / 3;
        for (auto* cb : { &grilleChoix, &longueur, &ratchetMax })
        {
            cb->setBounds (g.removeFromLeft (lc).withHeight (m::row));
            g.removeFromLeft (8);
        }
    }

    // Effets : deux rangees de modules, potards en taille normale, la sortie a droite.
    {
        auto gl = zSortie.reduced (m::gap);
        gl.removeFromTop (30);
        mixGlobal->setBounds (gl.removeFromTop (gl.getHeight() / 2).withSizeKeepingCentre (m::knobWidth, m::knobHeight));
        sortieGlobale->setBounds (gl.withSizeKeepingCentre (m::knobWidth, m::knobHeight));
    }
    const int hRangee = (zMaster.getHeight() - 20) / 2;
    const std::vector<std::vector<int>> rangees = { { 0, 1, 2 }, { 3, 4, 5, 6, 7 } };
    constexpr int fleche = 20, lk = 78;
    for (size_t r = 0; r < rangees.size(); ++r)
    {
        int potardsRangee = 0;
        for (int i : rangees[r])
            potardsRangee += static_cast<int> (modules[static_cast<size_t> (i)].potards.size());
        const int n = static_cast<int> (rangees[r].size());
        const int libre = zMaster.getWidth() - potardsRangee * lk - n * 2 * m::gap - (n - 1) * fleche;
        const int bonus = std::max (0, libre / n);
        int x = zMaster.getX();
        const int y = zMaster.getY() + static_cast<int> (r) * (hRangee + 20);
        for (int i : rangees[r])
        {
            auto& mo = modules[static_cast<size_t> (i)];
            const int w = static_cast<int> (mo.potards.size()) * lk + 2 * m::gap + bonus;
            mo.zone = { x, y, w, hRangee };
            auto in = mo.zone.reduced (m::gap, 12);
            mo.marche->setBounds (in.removeFromTop (20));
            const int pl = in.getWidth() / std::max (1, static_cast<int> (mo.potards.size()));
            for (auto* k : mo.potards)
                k->setBounds (in.removeFromLeft (pl).withSizeKeepingCentre (lk, std::min (in.getHeight(), m::knobHeight)));
            x += w + fleche;
        }
    }
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (&p), processor (p)
{
    addAndMakeVisible (contenu);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (docs/PIEGES.md).
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (840, 528, 2800, 1760);
    setSize (width, height);
    ready = true;
}

PluginEditor::~PluginEditor()
{
    setLookAndFeel (nullptr);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (c::background);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    // Ratio fixe : le contenu garde sa taille de base et se met a l'echelle, centre (docs/PIEGES.md).
    const float s = pf::look::scaleFor (getLocalBounds(), Contenu::largeur, Contenu::hauteur);
    contenu.setBounds (0, 0, Contenu::largeur, Contenu::hauteur);
    const float dx = (static_cast<float> (getWidth()) - Contenu::largeur * s) * 0.5f;
    const float dy = (static_cast<float> (getHeight()) - Contenu::hauteur * s) * 0.5f;
    contenu.setTransform (juce::AffineTransform::scale (s).translated (dx, dy));
}
