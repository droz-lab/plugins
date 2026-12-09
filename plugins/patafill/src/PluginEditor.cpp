#include "PluginEditor.h"

using pf::ui::u8;
namespace c = pf::look::colours;
namespace m = pf::look::metrics;

namespace
{
// Zones de la fenetre a sa taille de base (1400 x 880). Barre d'outils commune aux pages, puis la page.
const juce::Rectangle<int> zBarre { 16, 54, 1368, 28 };
const juce::Rectangle<int> zPage { 0, 92, 1400, 756 };
// Page Fill (coordonnees de la page).
// Les lanes (34 px) laissent de la place au break et a ses courbes.
const juce::Rectangle<int> zBreak { 16, 0, 1030, 408 };
const juce::Rectangle<int> zGeneration { 1058, 0, 326, 408 };
const juce::Rectangle<int> zLanes { 16, 420, 1368, 336 };
// Page Pool.
const juce::Rectangle<int> zPool { 16, 0, 1368, 756 };
// Page Effets : deux rangees de modules, la sortie a droite.
const juce::Rectangle<int> zEffets { 16, 0, 1218, 756 };
const juce::Rectangle<int> zFader { 1250, 0, 134, 756 };

const char* nomsLongueur[] = { "1 temps", "2 temps", "1 mesure", "2 mesures", "4 mesures" };
namespace neon = pf::ui::neon;
} // namespace

//==============================================================================
BoutonGlisser::BoutonGlisser (PluginProcessor& p) : proc (p)
{
    setTooltip (u8 ("Bounce : glisse ce bouton dans l'arrangement de Live. Le break est rendu en WAV (au tempo du projet, "
                    "chaîne master comprise : ce qu'on voit sur l'onde) puis déposé. Un simple clic rend le fichier sans le glisser."));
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
    g.drawText (u8 ("BOUNCE · DRAG"), getLocalBounds(), juce::Justification::centred);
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
void Contenu::liste (juce::Component& parent, juce::ComboBox& cb, const char* id, const char* aide)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
        cb.addItemList (p->choices, 1);
    cb.setTooltip (u8 (aide));
    attachesListes.push_back (std::make_unique<AttacheListe> (proc.apvts, id, cb));
    parent.addAndMakeVisible (cb);
}

Contenu::Module& Contenu::module (const char* titre, const char* idMarche, juce::Colour teinte, int largeurVoulue,
                                  std::unique_ptr<pf::ui::Ecran> ecran)
{
    auto mo = std::make_unique<Module>();
    mo->teinte = teinte;
    mo->id = static_cast<int> (modules.size());
    mo->largeur = largeurVoulue;
    if (mo->id < pf::nbModules)
    {
        // Glisser la poignee : la place visee s'allume ; lacher : le module y passe.
        const int id = mo->id;
        mo->poignee = std::make_unique<PoigneeModule>();
        mo->poignee->glisse = [this, id] (juce::Point<int> p) {
            auto& tire = *modules[static_cast<size_t> (id)];
            if (! fantome.isVisible())
            {
                fantome.setImage (pageEffets.createComponentSnapshot (tire.zone, true, 1.0f));
                fantome.setAlpha (0.85f);
                fantome.setBounds (tire.zone);
                prise = p - tire.zone.getPosition();
                fantome.setVisible (true);
                fantome.toFront (false);
            }
            fantome.setTopLeftPosition (p - prise);
            const int c = moduleSous (p);
            if (c != cibleDeplacement)
            {
                cibleDeplacement = c;
                pageEffets.repaint();
            }
        };
        mo->poignee->lache = [this, id] (juce::Point<int> p) {
            fantome.setVisible (false);
            fantome.setImage ({});
            const int cible = moduleSous (p);
            cibleDeplacement = -1;
            if (cible >= 0 && cible < pf::nbModules && cible != id)
            {
                // Le module prend la place de la cible ; ceux d'entre les deux glissent d'un cran.
                std::vector<int> ordre;
                const auto o = proc.ordreEffets();
                for (int i = 0; i < pf::nbModules; ++i)
                    if (pf::moduleA (o, i) != id)
                        ordre.push_back (pf::moduleA (o, i));
                int placeCible = 0;
                for (int i = 0; i < pf::nbModules; ++i)
                    if (pf::moduleA (o, i) == cible)
                        placeCible = i;
                ordre.insert (ordre.begin() + placeCible, id);
                pf::Ordre nouvel = 0;
                for (int i = 0; i < pf::nbModules; ++i)
                    nouvel |= static_cast<pf::Ordre> (ordre[static_cast<size_t> (i)]) << (4 * i);
                proc.definirOrdreEffets (nouvel);
                placerModules();
            }
            pageEffets.repaint();
        };
        pageEffets.addAndMakeVisible (*mo->poignee);
    }
    mo->marche = std::make_unique<juce::ToggleButton> (u8 (titre));
    mo->marche->getProperties().set ("titre", true);
    mo->marche->setTooltip (u8 ("Allume ou éteint ce module de la chaîne master (sans clic)."));
    mo->attache = std::make_unique<AttacheBouton> (proc.apvts, idMarche, *mo->marche);
    pageEffets.addAndMakeVisible (*mo->marche);
    mo->ecran = std::move (ecran);
    pageEffets.addAndMakeVisible (*mo->ecran);
    modules.push_back (std::move (mo));
    return *modules.back();
}

pf::ui::Arc& Contenu::arc (Module& mo, const char* id, const char* nom, const char* aide, bool bipolaire)
{
    mo.arcs.push_back (std::make_unique<pf::ui::Arc> (proc.apvts, id, u8 (nom), u8 (aide), mo.teinte, bipolaire));
    pageEffets.addAndMakeVisible (*mo.arcs.back());
    return *mo.arcs.back();
}

Contenu::Contenu (PluginProcessor& p)
    : proc (p), pool (p, selection), vueBreak (p, selection), lanes (p, selection),
      pad (p.apvts, pf::ids::densite, pf::ids::complexite, u8 ("Densité"), u8 ("Complexité"), c::accent),
      ratchets (p.apvts, pf::ids::ratchetProb, "Ratchets", u8 ("Probabilité des coups doublés, triplés ou quadruplés sur un pas."), pf::look::colours::track (1)),
      mutation (p.apvts, pf::ids::mutation, "Mutation", u8 ("Intensité de Mutate : de légers changements à une variation franche."), pf::look::colours::track (6)),
      swing (p.apvts, pf::ids::swing, "Swing", u8 ("Recule les contretemps de la grille (rien en triolets). Se voit et s'entend sur le break."), c::jeu),
      pitchKit (p.apvts, pf::ids::pitchKit, "Pitch", u8 ("Pitch de tout le kit, à la source (comme un sampler : plus aigu = plus court), "
                                                      "en demi-tons. Shift : réglage fin."), c::accent, true)
{
    addAndMakeVisible (pageFill);
    addChildComponent (pagePool);
    addChildComponent (pageEffets);
    pagePool.addAndMakeVisible (pool);
    pageFill.addAndMakeVisible (vueBreak);
    pageFill.addAndMakeVisible (lanes);
    pageFill.dessin = [this] (juce::Graphics& g) { dessinerFill (g); };
    pageEffets.dessin = [this] (juce::Graphics& g) { dessinerEffets (g); };

    // Onglets.
    ongletPool.setTooltip (u8 ("Page Pool : tous les sons, leur forme d'onde, tag, type, poids, coupes des boucles."));
    ongletFill.setTooltip (u8 ("Page Fill : le break (forme d'onde éditable), la génération et les sons du fill."));
    ongletEffets.setTooltip (u8 ("Page FX : la chaîne master, dans l'ordre du signal, et la sortie."));
    ongletFill.getProperties().set ("cinzel", true);
    int n = 0;
    for (auto* o : { &ongletFill, &ongletPool, &ongletEffets })
    {
        o->setClickingTogglesState (true);
        o->setRadioGroupId (1);
        addAndMakeVisible (*o);
        const int page = n == 0 ? 1 : (n == 1 ? 0 : 2);
        o->onClick = [this, page] { montrerPage (page); };
        ++n;
    }
    ongletFill.setToggleState (true, juce::dontSendNotification);

    // Barre d'outils.
    generer.setTooltip (u8 ("Génère un nouveau fill (nouvelle seed) et le pré-écoute. Avec une sélection sur le break (bouton bleu) : "
                            "seulement les pas sélectionnés. Désactivé quand Lock est allumé."));
    generer.onClick = [this] {
        animations.declencherGenerate();
        if (vueBreak.aSelection())
            proc.genererDans (vueBreak.selectionDebut(), vueBreak.selectionFin());
        else
            proc.genererAuHasard (true);
    };
    ecouter.setTooltip (u8 ("Pré-écoute du fill courant, sans note MIDI."));
    ecouter.onClick = [this] { proc.ecouterFill(); };
    muter.setTooltip (u8 ("Mutate : une variante du fill courant (avec une sélection : seulement elle). L'intensité se règle dans Génération."));
    muter.onClick = [this] {
        if (vueBreak.aSelection())
            proc.muterDans (vueBreak.selectionDebut(), vueBreak.selectionFin());
        else
            proc.muter();
    };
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
    queue.setTooltip (u8 ("Bounce : garder la queue de reverb et la fin des sons, ou couper pile à la fin du fill."));
    queue.onClick = [this] { glisser.queue = queue.getToggleState(); };
    glisser.message = [this] (const juce::String& t) { montrer (t); };
    // Gestionnaire de presets, en haut a droite.
    presetNom.setTooltip (u8 ("Preset courant. Clic : la liste par dossiers (usine et les tiens), Enregistrer, Nouveau dossier, Ouvrir un fichier, le dossier des presets. "
                              "Un preset rappelle tout : sons du pool, break, génération, FX."));
    presetNom.onClick = [this] { menuPresets(); };
    presetPrec.setTooltip (u8 ("Preset précédent."));
    presetPrec.onClick = [this] { presetVoisin (-1); };
    presetSuiv.setTooltip (u8 ("Preset suivant."));
    presetSuiv.onClick = [this] { presetVoisin (1); };
    presetDe.setTooltip (u8 ("Un preset au hasard (usine et les tiens)."));
    presetDe.onClick = [this] { presetAuHasard(); };
    presetSauver.setTooltip (u8 ("Enregistrer le preset : écrase le tien s'il en est un, sinon demande un nom (un preset d'usine n'est jamais écrasé)."));
    presetSauver.onClick = [this] { enregistrerVite(); };
    for (auto* comp : std::initializer_list<juce::Component*> { &generer, &ecouter, &muter, &verrou, &seed, &annuler, &refaire, &presetPrec,
                                                                &presetNom, &presetSuiv, &presetDe, &presetSauver })
        addAndMakeVisible (comp);
    // Bounce, dans le cadre du break.
    pageFill.addAndMakeVisible (glisser);
    pageFill.addAndMakeVisible (queue);

    // Generation.
    pad.setTooltip (u8 ("Densité (gauche / droite) : de quelques coups aérés à un roulement plein.\n"
                        "Complexité (bas / haut) : variété des sons, syncopes, ghost notes, ratchets.\n"
                        "Attrape le point n'importe où. Double-clic : valeurs par défaut."));
    for (auto* comp : std::initializer_list<juce::Component*> { &pad, &ratchets, &mutation, &swing, &pitchKit })
        pageFill.addAndMakeVisible (comp);
    pitchKit.bouton.entiers = true;
    pitchKit.bouton.setVelocityModeParameters (0.25, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
    liste (pageFill, ratchetMax, pf::ids::ratchetMax, "Nombre maximal de coups d'un ratchet.");
    for (int k = 1; k <= pf::maxSonsFill; ++k)
        sonsMax.addItem (juce::String (k), k);
    sonsMax.setTooltip (u8 ("Nombre maximal de sons différents dans un fill (1 à 8 ; 1 : un seul son, roulement ou boucle d'un son)."));
    attachesListes.push_back (std::make_unique<AttacheListe> (proc.apvts, pf::ids::sonsMax, sonsMax));
    pageFill.addAndMakeVisible (sonsMax);
    liste (pageFill, grille, pf::ids::grille, "La subdivision des coups. Mix : croches, doubles et triples croches mêlées ; Mix T : leurs triolets.");
    liste (pageFill, longueur, pf::ids::longueur, "Longueur du fill, en temps musicaux (suit la signature du projet).");
    {
        const std::pair<juce::ToggleButton*, const char*> gens[] = { { &genPitch, pf::ids::genPitch }, { &genSerre, pf::ids::genSerre }, { &genHaas, pf::ids::genHaas } };
        for (auto& [b, id] : gens)
        {
            attachesGen.push_back (std::make_unique<AttacheBouton> (proc.apvts, id, *b));
            pageFill.addAndMakeVisible (*b);
        }
        genPitch.setTooltip (u8 ("Generate dessine aussi la courbe de pitch (sinon elle reste à plat)."));
        genSerre.setTooltip (u8 ("Generate dessine aussi la courbe de tightness."));
        genHaas.setTooltip (u8 ("Generate dessine aussi la courbe de Haas (stéréo par pas)."));
    }

    // Effets : un module par pf::Module (meme ordre), puis le limiteur.
    auto& ap = proc.apvts;
    {
        auto& m = module ("Transient", pf::ids::tsOn, neon::violet, 200, std::make_unique<pf::ui::EcranTransient> (ap));
        arc (m, pf::ids::tsAttaque, "Attaque", "Renforce (+) ou adoucit (-) les attaques.", true);
        arc (m, pf::ids::tsMaintien, "Maintien", "Allonge (+) ou raccourcit (-) le corps des sons.", true);
    }
    {
        auto& m = module ("EQ", pf::ids::eqOn, neon::givre, 380, std::make_unique<pf::ui::EcranEq> (ap, proc.mesures, [this] { return proc.frequence(); }));
        arc (m, pf::ids::eqB1Q, "Q 1", "Largeur de la cloche 1 (aussi : molette sur son point).");
        arc (m, pf::ids::eqB2Q, "Q 2", "Largeur de la cloche 2 (aussi : molette sur son point).");
    }
    {
        auto& m = module ("Compresseur", pf::ids::compOn, neon::ambre, 300, std::make_unique<pf::ui::EcranComp> (ap, proc.mesures));
        arc (m, pf::ids::compAttaque, "Attaque", "Temps d'attaque : lent = les transitoires passent.");
        arc (m, pf::ids::compRelache, u8 ("Relâche").toRawUTF8(), "Temps de relâchement.");
        arc (m, pf::ids::compGenou, "Knee", "Douceur du coude : 0 = net, 24 dB = très progressif.");
        arc (m, pf::ids::compGain, "Gain", "Gain de compensation.");
    }
    {
        auto& m = module ("OTT", pf::ids::ottOn, neon::magenta, 300, std::make_unique<pf::ui::EcranOtt> (ap, proc.mesures));
        arc (m, pf::ids::ottMix, "Amount", "Dosage de la compression (en parallèle, en phase).");
        arc (m, pf::ids::ottProfondeur, "Style", "0 = compression multibande classique, douce. 100 % = façon OTT : tout est écrasé et les détails faibles remontent fort.");
        arc (m, pf::ids::ottTemps, "Time", "Vitesse : à gauche très rapide, à droite lent.");
        arc (m, pf::ids::ottEntree, "Input", "Gain d'entrée : pousse le compresseur.", true);
        arc (m, pf::ids::ottSortie, "Output", "Gain de sortie.", true);
    }
    {
        auto& m = module ("Saturation", pf::ids::satOn, neon::braise, 250, std::make_unique<pf::ui::EcranSat> (ap, proc.mesures));
        arc (m, pf::ids::satDrive, "Drive", "Quantité de saturation (tanh, anti-repliement par antidérivée).");
        arc (m, pf::ids::satMix, "Mix", "Dosage de la saturation.");
    }
    {
        auto& m = module ("Reverb", pf::ids::revOn, neon::brume, 330, std::make_unique<pf::ui::EcranReverb> (ap));
        arc (m, pf::ids::revMix, "Mix", "Dosage de la reverb (celle de CCB Rack).");
        arc (m, pf::ids::revPredelai, u8 ("Prédélai").toRawUTF8(), "Temps avant que la reverb démarre : garde l'attaque nette.");
        arc (m, pf::ids::revLargeur, "Largeur", "Largeur stéréo de la reverb : 0 = mono, 100 % = normale, 150 % = élargie.");
        arc (m, pf::ids::revAmorti, "Amorti", "Amortissement des aigus de la queue : bas = sombre, haut = brillant.");
    }
    {
        auto& m = module ("Haas", pf::ids::haasOn, neon::phosphore, 190, std::make_unique<pf::ui::EcranHaas> (ap));
        arc (m, pf::ids::haasRetard, "Retard", "Retarde la gauche (-) ou la droite (+) de quelques millisecondes : la stéréo s'ouvre.", true);
    }
    {
        auto& m = module ("Clipper", pf::ids::clipOn, neon::corail, 300, std::make_unique<pf::ui::EcranClip> (ap, proc.mesures));
        arc (m, pf::ids::clipEntree, u8 ("Entrée").toRawUTF8(), "Niveau qui entre dans le clipper : le pousser fait rogner plus (sans compensation).");
        arc (m, pf::ids::clipSeuil, "Seuil", "Niveau où le clipper rogne (aussi : la ligne de l'écran).");
        arc (m, pf::ids::clipGenou, "Knee", "0 % : écrêtage net. 100 % : arrondi très doux (aussi : molette sur l'écran).");
    }
    {
        auto& m = module ("Pitch", pf::ids::pitchOn, neon::givre.interpolatedWith (neon::violet, 0.45f), 260,
                          std::make_unique<pf::ui::EcranHauteur> (ap));
        // Frequency shifter retire (vague 4) : le module garde sa place dans l'ordre mais n'est plus montre.
        // Le pitch se regle maintenant a la source, sur tout le kit (page Fill).
        for (juce::Component* comp : { (juce::Component*) m.poignee.get(), (juce::Component*) m.marche.get(), (juce::Component*) m.ecran.get() })
            comp->setVisible (false);
    }
    {
        auto& m = module ("Tilt", pf::ids::tiltOn, neon::ambre.interpolatedWith (neon::givre, 0.5f), 170, std::make_unique<pf::ui::EcranTilt> (ap));
        arc (m, pf::ids::tiltPente, "Tilt", "Bascule du spectre autour de 800 Hz (comme dans CCB Rack) : + = plus brillant, - = plus sombre, ±6 dB.", true);
    }
    {
        auto& m = module ("Limiteur", pf::ids::limOn, neon::cyan, 200, std::make_unique<pf::ui::EcranLimiteur> (ap, proc.mesures));
        arc (m, pf::ids::limPlafond, "Plafond", "Plafond du limiteur : rien ne le dépasse, ni 0 dBFS.");
    }
    fader = std::make_unique<pf::ui::FaderSortie> (ap, proc.mesures);
    pageEffets.addAndMakeVisible (*fader);
    gainEntree = std::make_unique<pf::ui::Arc> (ap, pf::ids::entree, u8 ("Entrée"),
                                                u8 ("Gain d'entrée de la chaîne master, avant tous les modules."), c::accent, true);
    pageEffets.addAndMakeVisible (*gainEntree);
    chaos = std::make_unique<pf::ui::Arc> (ap, pf::ids::chaos, "Chaos",
                                           u8 ("Largeur de Random : à 0 % rien ne bouge, à 100 % les réglages partent loin de leur départ."),
                                           neon::magenta);
    pageEffets.addAndMakeVisible (*chaos);
    hasard.setTooltip (u8 ("Random : tire de nouveaux réglages autour du départ (largeur = Chaos). Ne touche jamais au limiteur, "
                           "au clipper ni à l'EQ ; la reverb reste discrète."));
    hasard.onClick = [this] {
        animations.declencherHasard();
        proc.effetsAuHasard();
        pageEffets.repaint();
    };
    depart.setTooltip (u8 ("Reset : toute la page Effets revient à son état de départ, ordre des modules compris."));
    depart.onClick = [this] {
        proc.effetsAuDepart();
        placerModules();
        pageEffets.repaint();
    };
    pageEffets.addAndMakeVisible (hasard);
    pageEffets.addAndMakeVisible (depart);
    fantome.setInterceptsMouseClicks (false, false);
    pageEffets.addChildComponent (fantome);

    pool.message = [this] (const juce::String& t) { montrer (t); };
    vueBreak.fillModifie = [this] { repaint (zBarre); };
    vueBreak.message = [this] (const juce::String& t) { montrer (t); };
    lanes.message = [this] (const juce::String& t) { montrer (t); };

    // Animations, par-dessus tout.
    boutonAnimations.setTooltip (u8 ("Animations de l'interface : confettis à chaque coup, Generate magique, break vivant. "
                                     "Réglage gardé avec le projet."));
    boutonAnimations.setToggleState (proc.animationsAllumees(), juce::dontSendNotification);
    boutonAnimations.onClick = [this] {
        proc.animations = boutonAnimations.getToggleState();
        repaint();
    };
    addAndMakeVisible (boutonAnimations);
    animations.zoneGenerer = [this] { return generer.getBounds().toFloat(); };
    animations.zoneBreak = [this] {
        return pageFill.isVisible() ? vueBreak.getBounds().translated (pageFill.getX(), pageFill.getY()).toFloat() : juce::Rectangle<float>();
    };
    animations.centreTitre = [] { return juce::Point<float> (largeur * 0.5f, 26.0f); };
    animations.zoneHasard = [this] {
        return pageEffets.isVisible() ? hasard.getBounds().translated (pageEffets.getX(), pageEffets.getY()).toFloat() : juce::Rectangle<float>();
    };
    animations.selectionActive = [this] { return vueBreak.aSelection() && ! proc.params.verrou(); };
    animations.repeindreTitre = [this] {
        repaint (largeur / 2 - 170, 0, 340, m::header);
        repaint (0, 0, 80, m::header); // la spirale pulse avec le titre
    };
    vueBreak.selectionChangee = [this] { majEtats(); };
    animations.couleurSon = [this] (int son) {
        for (size_t k = 0; k < vueBreak.lanes.size(); ++k)
            if (vueBreak.lanes[k] == son)
                return pf::ui::couleurLane (static_cast<int> (k));
        return c::accent;
    };
    addAndMakeVisible (animations);
    animations.toFront (false);

    aide.setTooltip (u8 ("Visite guidée : les fonctions principales de Patafill en quelques bulles."));
    aide.onClick = [this] { visite.demarrer(); };
    addAndMakeVisible (aide);
    preparerVisite();
    addChildComponent (visite);
    visiteAFaire = pf::ui::Visite::premiereFois();

    startTimerHz (30);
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
    // Selection sur le break : Generate et Mutate passent au bleu clair et scintillent (travail local).
    const bool local = vueBreak.aSelection() && ! fige;
    const float bleu = local ? 0.5f + 0.5f * std::sin (static_cast<float> (++phaseBleu) * 0.9f) : 0.0f;
    for (auto* b : { &generer, &muter })
        if (static_cast<float> (b->getProperties().getWithDefault ("bleu", 0.0)) != bleu)
        {
            b->getProperties().set ("bleu", local ? std::max (0.01f, bleu) : 0.0f);
            b->repaint();
        }
}

void Contenu::timerCallback()
{
    if (visiteAFaire && isVisible())
    {
        visiteAFaire = false;
        visite.demarrer();
    }
    // Pad densite / complexite (et sons max) : le break suit en direct, meme graine, courbes gardees.
    {
        const float v[3] = { proc.apvts.getRawParameterValue (pf::ids::densite)->load(), proc.apvts.getRawParameterValue (pf::ids::complexite)->load(),
                             proc.apvts.getRawParameterValue (pf::ids::sonsMax)->load() };
        const bool premier = padVu[0] < 0.0f;
        const bool change = ! std::equal (std::begin (v), std::end (v), std::begin (padVu));
        std::copy (std::begin (v), std::end (v), std::begin (padVu));
        if (change && ! premier && proc.fillCourant().nbCoups > 0)
        {
            // Avec une selection sur le break, le pad ne change que la plage selectionnee.
            if (vueBreak.aSelection())
                proc.regenererEnDirect (vueBreak.selectionDebut(), vueBreak.selectionFin());
            else
                proc.regenererEnDirect();
        }
    }
    const bool nouveau = proc.recevoirDuFilAudio();
    const bool poolChange = proc.versionPool() != versionPool;
    if (poolChange)
    {
        versionPool = proc.versionPool();
        pool.rafraichir();
    }
    const auto& f = proc.fillCourant();
    // Signature des coups : les lanes et le pool suivent les sons du fill.
    std::uint64_t sig = static_cast<std::uint64_t> (f.nbCoups) * 1000003u + f.seed;
    for (int i = 0; i < f.nbCoups; ++i)
        sig = sig * 1099511628211u + static_cast<std::uint64_t> (f.coups[i].son * 4096 + f.coups[i].tic);
    if (sig != signatureFill || poolChange)
    {
        signatureFill = sig;
        const auto sons = pf::ui::lanesDuFill (f, proc.pool().nb(), [this] (int i) { return proc.pool().son (i).tag; });
        vueBreak.lanes = sons;
        lanes.definirLanes (sons);
        std::vector<bool> dans (static_cast<size_t> (proc.pool().nb()), false);
        for (int s : sons)
            dans[static_cast<size_t> (s)] = true;
        pool.marquerFill (dans);
    }
    vueBreak.surveiller (versionPool);
    if (pageEffets.isVisible())
    {
        for (auto& mo : modules)
            mo->ecran->rafraichir();
        fader->rafraichir();
    }
    if (nouveau || f.seed != seedAffichee)
    {
        seedAffichee = f.seed;
        if (! seed.hasKeyboardFocus (true))
            seed.setText (juce::String (static_cast<int> (f.seed)), false);
    }
    majEtats();
    {
        const auto nom = proc.nomPreset.isEmpty() ? juce::String ("Init") : proc.nomPreset;
        if (presetNom.getButtonText() != nom)
            presetNom.setButtonText (nom);
    }
    if (++messageAge == 180) // 6 s
        message.clear();
    if (messageAge % 3 == 0)
    {
        repaint (zBarre.withTrimmedLeft (380).withWidth (220)); // seed et historique
        repaint (getLocalBounds().removeFromBottom (m::footer));
    }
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
    animations.dessinerParticules (g); // confettis derriere toute l'interface
    auto zone = pf::look::drawHeader (g, getLocalBounds(), "Patafill", JucePlugin_VersionString, animations.pulsation());

    // Pied : tempo, signature, fill, message.
    const auto& f = proc.fillCourant();
    const int l = std::clamp (static_cast<int> (proc.apvts.getRawParameterValue (pf::ids::longueur)->load()), 0, 4);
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
    pagePool.setVisible (p == 0);
    pageFill.setVisible (p == 1);
    pageEffets.setVisible (p == 2);
    repaint();
}

void Contenu::dessinerFill (juce::Graphics& g)
{
    pf::look::drawPanel (g, zGeneration, u8 ("Génération"));
    g.setColour (c::dim);
    g.setFont (pf::look::caps (9.0f));
    g.drawText ("COURBES", genPitch.getBounds().withX (zGeneration.getX() + m::gap).withWidth (62), juce::Justification::centredLeft);
    for (auto [cb, nom] : { std::pair<juce::ComboBox*, const char*> { &grille, "GRILLE" }, { &longueur, "LONGUEUR" },
                            { &ratchetMax, "RATCHET MAX" }, { &sonsMax, "SONS MAX" } })
        g.drawText (nom, cb->getBounds().translated (0, -14).withHeight (13), juce::Justification::bottomLeft);
}

void Contenu::dessinerEffets (juce::Graphics& g)
{
    for (size_t i = 0; i < modules.size(); ++i)
    {
        const auto& mo = *modules[i];
        if (mo.zone.isEmpty())
            continue; // module retire (frequency shifter)
        const auto r = mo.zone.toFloat();
        g.setColour (c::panel);
        g.fillRoundedRectangle (r, m::corner);
        g.setColour (mo.teinte.withAlpha (mo.marche->getToggleState() ? 0.7f : 0.25f));
        g.drawRoundedRectangle (r.reduced (0.5f), m::corner, 1.2f);
        if (mo.id == cibleDeplacement)
        {
            g.setColour (c::jeu.withAlpha (0.18f));
            g.fillRoundedRectangle (r, m::corner);
            g.setColour (c::jeu);
            g.drawRoundedRectangle (r.reduced (1.0f), m::corner, 2.0f);
        }
        // Fleche vers le module suivant (meme rangee).
        const bool suivant = std::any_of (modules.begin(), modules.end(), [&mo] (const auto& x) {
            return x->zone.getY() == mo.zone.getY() && x->zone.getX() == mo.zone.getRight() + 16;
        });
        if (suivant)
        {
            const float x = r.getRight() + 2.0f, y = r.getY() + 20.0f;
            juce::Path f;
            f.addArrow ({ x, y, x + 12.0f, y }, 1.2f, 6.0f, 5.0f);
            g.setColour (c::jeu.withAlpha (0.7f));
            g.fillPath (f);
        }
    }
    const auto r = zoneSortie.toFloat();
    g.setColour (c::panel);
    g.fillRoundedRectangle (r, m::corner);
    g.setColour (c::accent.withAlpha (0.5f));
    g.drawRoundedRectangle (r.reduced (0.5f), m::corner, 1.2f);
    g.setColour (c::accent);
    g.setFont (pf::look::grand (11.0f));
    g.drawText ("SORTIE", zoneSortie.withHeight (30), juce::Justification::centred);
}

void Contenu::resized()
{
    for (auto* pg : { &pagePool, &pageFill, &pageEffets })
        pg->setBounds (zPage);
    pool.setBounds (zPool);
    vueBreak.setBounds (zBreak);
    lanes.setBounds (zLanes);
    glisser.setBounds (zBreak.getRight() - 12 - 92, zBreak.getY() + 6, 92, 20);
    queue.setBounds (glisser.getX() - 8 - 70, zBreak.getY() + 6, 70, 20);

    // Onglets, dans l'en-tete a gauche, entre le logo et le titre. Ordre : Fill, Pool, FX.
    ongletFill.setBounds (212, 10, 80, 24);
    ongletPool.setBounds (ongletFill.getRight() + 6, 10, 80, 24);
    ongletEffets.setBounds (ongletPool.getRight() + 6, 10, 64, 24);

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
    boutonAnimations.setBounds (b.removeFromRight (120));
    visite.setBounds (getLocalBounds());
    // Presets : symetriques des onglets (qui vont de 212 a 446), de 954 a 1188.
    {
        juce::Rectangle<int> h (largeur - 446, 10, 446 - 212, 24);
        presetPrec.setBounds (h.removeFromLeft (26));
        h.removeFromLeft (4);
        presetDe.setBounds (h.removeFromRight (26));
        h.removeFromRight (6);
        // Disquette et ? juste apres le de, dans l'en-tete.
        presetSauver.setBounds (presetDe.getRight() + 6, h.getY(), 26, 24);
        aide.setBounds (presetSauver.getRight() + 10, h.getY(), 26, 24);
        presetSuiv.setBounds (h.removeFromRight (26));
        h.removeFromRight (4);
        presetNom.setBounds (h);
    }
    animations.setBounds (getLocalBounds());

    // Generation : pad XY a gauche, deux arcs a droite, rail du swing, menus Grille et Longueur, segments.
    {
        auto g = zGeneration.reduced (m::gap);
        g.removeFromTop (18);
        auto haut = g.removeFromTop (170);
        pad.setBounds (haut.removeFromLeft (190));
        haut.removeFromLeft (6);
        ratchets.setBounds (haut.removeFromTop (84).withSizeKeepingCentre (78, 80));
        mutation.setBounds (haut.withTrimmedTop (4).withSizeKeepingCentre (66, 74));
        g.removeFromTop (6);
        swing.setBounds (g.removeFromTop (24));
        g.removeFromTop (8);
        // Menus en 2 x 2 (libelle au-dessus), le potard Pitch du kit a droite.
        auto bloc = g.removeFromTop (84);
        pitchKit.setBounds (bloc.removeFromRight (78).withSizeKeepingCentre (74, 80));
        bloc.removeFromRight (6);
        const int lm = (bloc.getWidth() - 10) / 2;
        auto r1 = bloc.removeFromTop (40).withTrimmedTop (14);
        grille.setBounds (r1.removeFromLeft (lm));
        r1.removeFromLeft (10);
        longueur.setBounds (r1);
        bloc.removeFromTop (4);
        auto r2 = bloc.removeFromTop (40).withTrimmedTop (14);
        ratchetMax.setBounds (r2.removeFromLeft (lm));
        r2.removeFromLeft (10);
        sonsMax.setBounds (r2);
        g.removeFromTop (12);
        auto opts = g.removeFromTop (22);
        opts.removeFromLeft (64); // libelle "COURBES"
        const int lo = opts.getWidth() / 3;
        genPitch.setBounds (opts.removeFromLeft (lo));
        genSerre.setBounds (opts.removeFromLeft (lo));
        genHaas.setBounds (opts);
    }

    placerModules();
}

int Contenu::moduleSous (juce::Point<int> p) const
{
    for (const auto& mo : modules)
        if (mo->zone.contains (p))
            return mo->id;
    return -1;
}

void Contenu::placerModules()
{
    // Ordre du signal : les modules dans l'ordre choisi, puis le limiteur. Deux rangees : on remplit la premiere
    // tant que ca tient, le reste va dans la seconde ; chaque rangee est etiree pour remplir la largeur.
    std::vector<Module*> suite;
    const auto o = proc.ordreEffets();
    for (int i = 0; i < pf::nbModules; ++i)
    {
        const int id = pf::moduleA (o, i);
        if (id == static_cast<int> (pf::Module::hauteur))
        {
            modules[static_cast<size_t> (id)]->zone = {}; // frequency shifter retire : plus montre
            continue;
        }
        suite.push_back (modules[static_cast<size_t> (id)].get());
    }
    suite.push_back (modules.back().get());

    constexpr int fleche = 16;
    const int largeurPage = zEffets.getWidth();
    // Deux rangees equilibrees : on coupe la ou la premiere depasse la moitie de la largeur totale voulue.
    int total = 0;
    for (auto* mo : suite)
        total += mo->largeur;
    std::vector<std::vector<Module*>> rangees (1);
    int somme = 0;
    for (auto* mo : suite)
    {
        if (rangees.size() == 1 && ! rangees.back().empty() && somme + mo->largeur / 2 > total / 2)
        {
            rangees.emplace_back();
            somme = 0;
        }
        somme += mo->largeur;
        rangees.back().push_back (mo);
    }
    const int hRangee = (zEffets.getHeight() - fleche) / 2;
    for (size_t r = 0; r < rangees.size(); ++r)
    {
        const auto& rangee = rangees[r];
        int voulu = 0;
        for (auto* mo : rangee)
            voulu += mo->largeur;
        const int libre = largeurPage - fleche * static_cast<int> (rangee.size() - 1);
        int x = zEffets.getX();
        const int y = zEffets.getY() + static_cast<int> (r) * (hRangee + fleche);
        for (size_t k = 0; k < rangee.size(); ++k)
        {
            auto& mo = *rangee[k];
            const int l = k + 1 == rangee.size() ? zEffets.getRight() - x : mo.largeur * libre / std::max (1, voulu);
            mo.zone = { x, y, l, hRangee };
            auto in = mo.zone.reduced (10);
            auto tete = in.removeFromTop (22);
            if (mo.poignee != nullptr)
                mo.poignee->setBounds (tete.removeFromRight (22));
            mo.marche->setBounds (tete);
            in.removeFromTop (6);
            auto bas = in.removeFromBottom (78);
            in.removeFromBottom (6);
            mo.ecran->setBounds (in);
            const int na = static_cast<int> (mo.arcs.size());
            const int la = std::min (74, bas.getWidth() / std::max (1, na));
            auto arcs = bas.withSizeKeepingCentre (la * na, bas.getHeight());
            for (auto& a : mo.arcs)
                a->setBounds (arcs.removeFromLeft (la).withSizeKeepingCentre (la, 74));
            x += l + fleche;
        }
    }
    zoneSortie = zFader;
    auto colonne = zFader.reduced (14).withTrimmedTop (24);
    gainEntree->setBounds (colonne.removeFromTop (84).withSizeKeepingCentre (74, 80));
    colonne.removeFromTop (8);
    auto basCol = colonne.removeFromBottom (150);
    fader->setBounds (colonne);
    basCol.removeFromTop (8);
    chaos->setBounds (basCol.removeFromTop (80).withSizeKeepingCentre (74, 80));
    basCol.removeFromTop (6);
    hasard.setBounds (basCol.removeFromTop (26));
    basCol.removeFromTop (6);
    depart.setBounds (basCol.removeFromTop (26));
}

//==============================================================================
void Contenu::preparerVisite()
{
    visite.montrerPage = [this] (int p) {
        ongletPool.setToggleState (p == 0, juce::dontSendNotification);
        ongletFill.setToggleState (p == 1, juce::dontSendNotification);
        ongletEffets.setToggleState (p == 2, juce::dontSendNotification);
        montrerPage (p);
    };
    auto dansPage = [] (juce::Rectangle<int> r) { return r.translated (zPage.getX(), zPage.getY()); };
    const int hCourbes = 4 * 31 + 3 * 4;
    const auto zCourbes = juce::Rectangle<int> (zBreak.getX() + 10, zBreak.getBottom() - 8 - hCourbes, zBreak.getWidth() - 20, hCourbes);
    const auto zOnde = juce::Rectangle<int> (zBreak.getX(), zBreak.getY(), zBreak.getWidth(), zCourbes.getY() - zBreak.getY() - 4);
    visite.etapes = {
        { 1, {}, u8 ("Bienvenue dans Patafill"),
          u8 ("Patafill invente des fills de batterie à partir de ton pool de sons. Une note MIDI joue le fill, calé au tempo du projet. "
              "Generate en tire un nouveau, Mutate en fait une variante. Voici l'essentiel en quelques bulles.") },
        { 1, [=] { return dansPage (zOnde); }, u8 ("Le break"),
          u8 ("La forme d'onde, c'est le fill rendu, effets compris. Chaque pastille est un coup : glisse-la pour la déplacer, "
              "vers le haut pour des ratchets, Alt + glisser pour la vélocité, double-clic pour retirer ou ajouter, clic droit pour le menu. "
              "Ctrl + glisser la copie.") },
        { 1, [=] { return dansPage (zOnde); }, u8 ("Retoucher juste un passage"),
          u8 ("Tire un rectangle dans le vide : la sélection devient bleue. Generate, Mutate et le pad ne changent alors que ce passage, "
              "le reste du fill ne bouge pas. Ctrl + C / Ctrl + V pour copier-coller (sous la souris), Ctrl + D pour dupliquer juste après, "
              "Suppr pour vider. Échap oublie la sélection.") },
        { 1, [=] { return dansPage (zCourbes); }, u8 ("Les courbes"),
          u8 ("Accents, pitch, tightness et Haas, pas par pas : dessine à la souris. Alt remet à zéro sous la souris, Shift règle finement. "
              "Le dé en tire une au hasard, la flèche ronde la remet à plat. Ça s'entend tout de suite, même pendant la lecture.") },
        { 1, [=] { return dansPage (zGeneration); }, u8 ("La génération"),
          u8 ("Le pad : densité vers la droite, complexité vers le haut ; le break suit en direct. À côté : ratchets, mutation, swing, "
              "le pitch de tout le kit, la grille et la longueur (jusqu'à 4 mesures, pour des boucles mélodiques).") },
        { 1, [=] { return dansPage (zLanes); }, u8 ("Les sons du fill"),
          u8 ("Une lane par son. Flèches : un autre son du même type ; dé : un autre son du pool. Règle son pitch, son filtre, son enveloppe. "
              "Glisse sa forme d'onde dans Live pour récupérer le son en WAV, ou sa pastille dans le break pour poser un coup.") },
        { 1, [=] { return dansPage (glisser.getBounds().expanded (4)); }, u8 ("Bounce · Drag"),
          u8 ("Glisse ce bouton dans l'arrangement de Live : le fill arrive en WAV, au tempo du projet, effets compris.") },
        { 0, [=] { return dansPage (zPool); }, u8 ("Le pool : tes sons"),
          u8 ("Glisse tes propres WAV, AIFF, FLAC ou MP3 n'importe où sur cette page : les one-shots sont triés par type, les boucles "
              "sont découpées. Les cases en haut choisissent les types que la génération tire (Ctrl + clic : un seul). "
              "Fade All met le même fondu à tous les sons, Mono empêche les sons de se chevaucher.") },
        { 2, [=] { return dansPage (zEffets.getUnion (zFader)); }, u8 ("Les effets"),
          u8 ("La chaîne master, dans l'ordre du signal. Attrape les points des écrans, déplace un module par sa poignée. "
              "Random tire des réglages autour du départ (largeur : Chaos), Reset revient au départ.") },
        { 1, [=] { return presetPrec.getBounds().getUnion (aide.getBounds()); }, u8 ("Les presets"),
          u8 ("Un preset rappelle tout : sons du pool, break, génération et effets. Clique le nom pour la liste (rangée en dossiers), "
              "les flèches pour passer au suivant, le dé pour un preset au hasard, la disquette pour enregistrer. "
              "Le bouton ? rejoue cette visite.") },
    };
}

std::vector<Contenu::EntreePreset> Contenu::listePresets() const
{
    std::vector<EntreePreset> l;
    const auto usine = PluginProcessor::presetsUsine();
    for (int i = 0; i < usine.size(); ++i)
        l.push_back ({ usine[i], i, {}, PluginProcessor::categorieUsine (i) });
    const auto racine = PluginProcessor::dossierPresets();
    for (const auto& f : PluginProcessor::presetsUtilisateur())
    {
        const auto parent = f.getParentDirectory();
        l.push_back ({ f.getFileNameWithoutExtension(), -1, f,
                       parent == racine ? juce::String() : parent.getRelativePathFrom (racine).replaceCharacter ('\\', '/') });
    }
    return l;
}

bool Contenu::estCourant (const EntreePreset& e) const
{
    if (e.usine < 0)
        return e.fichier == proc.fichierPreset;
    return proc.fichierPreset == juce::File() && e.nom == proc.nomPreset;
}

void Contenu::chargerEntree (const EntreePreset& e)
{
    const bool ok = e.usine >= 0 ? proc.chargerPresetUsine (e.usine) : proc.chargerPreset (e.fichier);
    montrer (ok ? u8 ("Preset chargé : ") + e.nom : u8 ("Preset illisible : ") + e.nom);
    apresPreset();
}

void Contenu::apresPreset()
{
    versionPool = -1;
    padVu[0] = -1.0f; // le pad ne regenere pas le fill du preset
    vueBreak.oublierSelection();
    placerModules();
    repaint();
}

void Contenu::presetVoisin (int sens)
{
    const auto l = listePresets();
    if (l.empty())
        return;
    int i = -1;
    for (size_t k = 0; k < l.size(); ++k)
        if (estCourant (l[k]))
            i = static_cast<int> (k);
    const int n = static_cast<int> (l.size());
    i = i < 0 ? (sens > 0 ? 0 : n - 1) : (i + sens + n) % n;
    chargerEntree (l[static_cast<size_t> (i)]);
}

void Contenu::presetAuHasard()
{
    const auto l = listePresets();
    if (l.size() < 2)
    {
        if (! l.empty())
            chargerEntree (l.front());
        return;
    }
    int i = 0;
    do
        i = juce::Random::getSystemRandom().nextInt (static_cast<int> (l.size()));
    while (estCourant (l[static_cast<size_t> (i)]));
    chargerEntree (l[static_cast<size_t> (i)]);
}

void Contenu::enregistrerSous()
{
    const auto racine = PluginProcessor::dossierPresets();
    racine.createDirectory();
    // Dans le dossier du preset courant s'il est a l'utilisateur, sinon a la racine des presets.
    const auto dossier = proc.fichierPreset.isAChildOf (racine) ? proc.fichierPreset.getParentDirectory() : racine;
    const auto nom = proc.nomPreset.isEmpty() || proc.fichierPreset == juce::File() ? juce::String ("Mon preset") : proc.nomPreset;
    choix = std::make_unique<juce::FileChooser> (u8 ("Enregistrer un preset Patafill"), dossier.getChildFile (nom + ".patafill"), "*.patafill");
    choix->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                        [this] (const juce::FileChooser& fc) {
                            auto f = fc.getResult();
                            if (f == juce::File())
                                return;
                            f = f.withFileExtension ("patafill");
                            montrer (proc.sauverPreset (f) ? u8 ("Preset enregistré : ") + f.getFileNameWithoutExtension()
                                                           : u8 ("Impossible d'écrire ") + f.getFullPathName());
                            repaint();
                        });
}

void Contenu::enregistrerVite()
{
    // La disquette : un preset de l'utilisateur est ecrase sans question ; Init, un preset d'usine ou un preset
    // disparu demandent un nom.
    if (proc.fichierPreset != juce::File() && proc.fichierPreset.existsAsFile())
    {
        const auto f = proc.fichierPreset;
        montrer (proc.sauverPreset (f) ? u8 ("Preset enregistré : ") + f.getFileNameWithoutExtension()
                                       : u8 ("Impossible d'écrire ") + f.getFullPathName());
        return;
    }
    enregistrerSous();
}

void Contenu::nouveauDossier()
{
    auto* fenetre = new juce::AlertWindow (u8 ("Nouveau dossier de presets"),
                                           u8 ("Nom du dossier (dans tes presets). Pour un sous-dossier : Batteries/Rock."),
                                           juce::MessageBoxIconType::NoIcon, this);
    fenetre->addTextEditor ("nom", "", u8 ("Nom"));
    fenetre->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    fenetre->addButton ("Annuler", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    fenetre->enterModalState (true, juce::ModalCallbackFunction::create ([this, fenetre] (int r) {
                                  if (r != 1)
                                      return;
                                  juce::String chemin;
                                  for (const auto& morceau : juce::StringArray::fromTokens (fenetre->getTextEditorContents ("nom"), "/\\", ""))
                                  {
                                      const auto propre = juce::File::createLegalFileName (morceau.trim());
                                      if (propre.isNotEmpty() && propre != "." && propre != "..")
                                          chemin += (chemin.isEmpty() ? "" : "/") + propre;
                                  }
                                  if (chemin.isEmpty())
                                      return;
                                  const auto d = PluginProcessor::dossierPresets().getChildFile (chemin);
                                  montrer (d.createDirectory() ? u8 ("Dossier créé : ") + chemin + u8 (". Enregistre un preset dedans (Enregistrer…).")
                                                               : u8 ("Impossible de créer ") + d.getFullPathName());
                              }),
                              true);
}

namespace
{
/** Menu a sous-menus : les entrees a la racine, puis un sous-menu par dossier (recursif). */
void remplirArbre (juce::PopupMenu& menu, const std::vector<std::pair<juce::String, int>>& entrees,
                   const std::function<void (juce::PopupMenu&, int)>& ajouter)
{
    juce::StringArray dossiers;
    for (const auto& [chemin, i] : entrees)
        if (chemin.isNotEmpty())
            dossiers.addIfNotAlreadyThere (chemin.upToFirstOccurrenceOf ("/", false, false));
    for (const auto& d : dossiers)
    {
        std::vector<std::pair<juce::String, int>> dedans;
        for (const auto& [chemin, i] : entrees)
            if (chemin.upToFirstOccurrenceOf ("/", false, false) == d)
                dedans.emplace_back (chemin.containsChar ('/') ? chemin.fromFirstOccurrenceOf ("/", false, false) : juce::String(), i);
        juce::PopupMenu sous;
        remplirArbre (sous, dedans, ajouter);
        menu.addSubMenu (d, sous);
    }
    for (const auto& [chemin, i] : entrees)
        if (chemin.isEmpty())
            ajouter (menu, i);
}
} // namespace

void Contenu::menuPresets()
{
    const auto l = listePresets();
    juce::PopupMenu menu;
    auto ajouter = [this, &l] (juce::PopupMenu& m, int k) {
        m.addItem (k + 100, l[static_cast<size_t> (k)].nom, true, estCourant (l[static_cast<size_t> (k)]));
    };
    std::vector<std::pair<juce::String, int>> usine, miens;
    for (size_t k = 0; k < l.size(); ++k)
        (l[k].usine >= 0 ? usine : miens).emplace_back (l[k].dossier, static_cast<int> (k));
    menu.addSectionHeader (u8 ("Usine"));
    // Init en tete, puis une categorie par dossier (Drum Fill, Perc Loop, Top Drum...).
    for (const auto& [chemin, k] : usine)
        if (l[static_cast<size_t> (k)].usine == 0)
            ajouter (menu, k);
    usine.erase (std::remove_if (usine.begin(), usine.end(), [&l] (const auto& e) { return l[static_cast<size_t> (e.second)].usine == 0; }), usine.end());
    remplirArbre (menu, usine, ajouter);
    menu.addSectionHeader (u8 ("Mes presets"));
    // Les dossiers de l'utilisateur, meme vides, pour qu'un dossier cree se voie tout de suite.
    {
        const auto racine = PluginProcessor::dossierPresets();
        for (const auto& d : racine.findChildFiles (juce::File::findDirectories, true))
        {
            const auto chemin = d.getRelativePathFrom (racine).replaceCharacter ('\\', '/');
            bool vide = true;
            for (const auto& e : miens)
                vide = vide && ! (e.first == chemin || e.first.startsWith (chemin + "/"));
            if (vide)
                miens.emplace_back (chemin + "/", -1);
        }
    }
    remplirArbre (menu, miens, [&ajouter] (juce::PopupMenu& m, int k) {
        if (k >= 0)
            ajouter (m, k);
        else
            m.addItem (-1, u8 ("(vide)"), false);
    });
    if (miens.empty())
        menu.addItem (-2, u8 ("(aucun : la disquette ou Enregistrer…)"), false);
    menu.addSeparator();
    menu.addItem (1, u8 ("Enregistrer…"));
    menu.addItem (4, u8 ("Nouveau dossier…"));
    menu.addItem (2, u8 ("Ouvrir un fichier…"));
    menu.addItem (3, u8 ("Ouvrir le dossier des presets"));
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetNom), [this, l] (int choixMenu) {
        if (choixMenu >= 100 && choixMenu - 100 < static_cast<int> (l.size()))
            chargerEntree (l[static_cast<size_t> (choixMenu - 100)]);
        else if (choixMenu == 1)
            enregistrerSous();
        else if (choixMenu == 4)
            nouveauDossier();
        else if (choixMenu == 2)
        {
            choix = std::make_unique<juce::FileChooser> (u8 ("Ouvrir un preset Patafill"), PluginProcessor::dossierPresets(), "*.patafill");
            choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                [this] (const juce::FileChooser& fc) {
                                    const auto f = fc.getResult();
                                    if (f != juce::File())
                                        chargerEntree ({ f.getFileNameWithoutExtension(), -1, f, {} });
                                });
        }
        else if (choixMenu == 3)
        {
            const auto dossier = PluginProcessor::dossierPresets();
            dossier.createDirectory();
            dossier.startAsProcess();
        }
    });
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
    // Redimensionnement proportionnel : jamais de bandes vides autour du contenu.
    const double ratio = static_cast<double> (Contenu::largeur) / Contenu::hauteur;
    getConstrainer()->setFixedAspectRatio (ratio);
    // Taille gardee rendue telle quelle (test commun : la fenetre se rouvre a la taille sauvee).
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
