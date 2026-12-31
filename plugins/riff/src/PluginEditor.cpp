#include "PluginEditor.h"

namespace ui = droz::ui;
using namespace riff;
using textes::u;

//======================================================================================================================
Choix::Choix (PluginProcessor& p, int i, const juce::String& n, const juce::String& bulle) : nom (n)
{
    boite.addItemList (table()[(size_t) i].choix, 1);
    boite.setTooltip (bulle);
    addAndMakeVisible (boite);
    lien = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, table()[(size_t) i].id, boite);
}
void Choix::paint (juce::Graphics& g)
{
    g.setColour (ui::colours::dim);
    g.setFont (ui::policeLibelle (9.0f));
    g.drawText (ui::libelle (nom), getLocalBounds().removeFromTop (12), juce::Justification::centredLeft, true);
}

Potard::Potard (PluginProcessor& p, int i, const juce::String& n, const juce::String& bulle)
    : ui::Knob (n, bulle, table()[(size_t) i].unite.isNotEmpty() ? " " + table()[(size_t) i].unite : juce::String (table()[(size_t) i].entier || ! table()[(size_t) i].part() ? "" : " %")),
      lien (p.apvts, table()[(size_t) i].id, slider)
{
}

//======================================================================================================================
Trajet::Trajet (PluginProcessor& p) : proc (p)
{
    setTooltip (u ("Ce que le riff a vécu, étape par étape. Un clic sur une étape y revient."));
}
void Trajet::montrer (const PluginProcessor::Vue& v, bool a)
{
    textes.clear();
    for (const auto& e : v.trajet)
        textes.add (riff::textes::fait (e.quoi));
    ici = v.ici;
    avant = a;
    repaint();
}
void Trajet::paint (juce::Graphics& g)
{
    // Les dernieres etapes d'abord utiles : on part de la fin, tant que ca tient
    places.assign ((size_t) textes.size(), {});
    const auto police = ui::body (12.5f);
    g.setFont (police);
    float x = (float) getWidth();
    int premier = textes.size();
    std::vector<float> l;
    for (const auto& t : textes)
        l.push_back ((float) juce::GlyphArrangement::getStringWidthInt (police, t) + 18.0f);
    while (premier > 0 && x - l[(size_t) premier - 1] - 6 >= 0)
        x -= l[(size_t) --premier] + 6;
    x = 0;
    for (int i = premier; i < textes.size(); ++i)
    {
        const juce::Rectangle<float> r (x, 0, l[(size_t) i], (float) getHeight());
        places[(size_t) i] = r;
        const bool la = i == (avant ? ici - 1 : ici);
        g.setColour (la ? ui::colours::evolution.withAlpha (0.18f) : ui::colours::panel);
        g.fillRoundedRectangle (r, ui::metrics::corner);
        if (la)
        {
            g.setColour (ui::colours::evolution);
            g.drawRoundedRectangle (r.reduced (0.5f), ui::metrics::corner, 1.2f);
        }
        g.setColour (la ? ui::colours::text : ui::colours::dim);
        g.drawText (textes[i], r, juce::Justification::centred, false);
        x += l[(size_t) i] + 6;
    }
}
void Trajet::mouseUp (const juce::MouseEvent& e)
{
    for (size_t i = 0; i < places.size(); ++i)
        if (places[i].contains (e.position))
            proc.allerA ((int) i);
}

//======================================================================================================================
Contenu::Contenu (PluginProcessor& p)
    : proc (p),
      grilles { Grille (p, 0), Grille (p, 1) },
      trajet (p),
      evolution (p, gEvolution, u ("Évolution"), u ("Tous les combien le riff change une chose. Le noyau ne bouge pas.")),
      auDrop (p, gAuDrop, "Au drop", u ("Ce qui arrive après la montée. Continuer : les mêmes notes. Développer : le riff se remplit. Revenir : le riff du départ."))
{
    look.curseursPoint = true;
    idees.setButtonText (u ("Idées"));
    developper.setButtonText (u ("Développer"));
    depouiller.setButtonText (u ("Dépouiller"));
    avant.setButtonText (u ("Avant / après"));
    seconde.setButtonText (u ("Écrire la 2"));
    ecouter.setButtonText (u ("Écouter"));

    const auto bouton = [this] (juce::Button& b, const char* bulle, std::function<void()> f) {
        b.setTooltip (u (bulle));
        b.onClick = std::move (f);
        b.setWantsKeyboardFocus (false);
        addAndMakeVisible (b);
    };
    bouton (idees, "Des points de départ complets : un motif, deux sons, des effets.", [this] { menuIdees(); });
    bouton (famille, "La façon d'écrire le motif. Les sons ne changent pas.", [this] { menuFamilles(); });
    bouton (varier, "Un nouveau motif de la même façon d'écrire. Les sons ne changent pas.", [this] { proc.varierMotif(); });
    bouton (noyau, "Un nouveau noyau : les notes qui font reconnaître le riff. Les ornements restent.", [this] { proc.noyauNeuf(); });
    bouton (orne, "De nouveaux ornements autour du même noyau. Leur quantité se règle dans Motif.", [this] { proc.ornements(); });
    bouton (pas, "L'évolution fait un pas maintenant.", [this] { proc.unPas(); });
    bouton (developper, "Le riff se remplit autour de son noyau.", [this] { proc.developper(); });
    bouton (contraster, "Même rythme, autres notes.", [this] { proc.contraster(); });
    bouton (depouiller, "Enlève la moitié des ornements.", [this] { proc.depouiller(); });
    bouton (revenir, "Le riff du départ.", [this] { proc.revenir(); });
    bouton (avant, "Écoute la version d'avant le dernier changement, puis de nouveau celle d'après.", [this] { proc.avantApres(); });
    bouton (seconde, "Compose la séquence 2 contre la 1 : elle remplit ses trous ou frappe avec elle, selon Imbrication.", [this] { proc.seconde(); });
    bouton (ecouter, "Joue le riff quand Bitwig est arrêté.", [this] { proc.ecoute = ! proc.ecoute.load(); });
    bouton (annuler, "Annuler (Ctrl Z)", [this] { proc.annuler(); });
    bouton (retablir, "Rétablir (Ctrl Y)", [this] { proc.retablir(); });
    bouton (drop, "À la prochaine mesure : la boucle se resserre, le filtre s'ouvre, un court silence, puis l'arrivée. Un second appui annule.", [this] { proc.drop(); });
    addAndMakeVisible (voyant);
    addAndMakeVisible (trajet);
    addAndMakeVisible (evolution);
    addAndMakeVisible (auDrop);
    info.setTooltip (u ("Orange : le noyau, ce qui fait reconnaître le riff. Cyan : les ornements, ce qui peut bouger. Cercle d'ambre : ce qui vient de changer. "
                        "En transparence : la boucle qui recommence. Les deux grilles ont la même échelle."));
    addAndMakeVisible (info);
    for (int i = 0; i < 2; ++i)
    {
        preparerColonne (i);
        addAndMakeVisible (grilles[(size_t) i]);
    }
    static const char* noms[] = { "Motif", "Son 1", "Son 2", "Effets", "Live" };
    static const char* bullesPages[] = { "Comment le motif est écrit, et ce que l'algorithme a fait.", "Le son de la séquence 1.", "Le son de la séquence 2.",
                                         "Corps, écrasement et réverb de l'ensemble.", "Les mémoires et les pads à toucher en jouant." };
    for (int i = 0; i < nbPages; ++i)
    {
        auto& o = onglets[(size_t) i];
        o.setButtonText (noms[i]);
        o.setTooltip (u (bullesPages[i]));
        o.onClick = [this, i] { montrerPage (i); };
        o.setWantsKeyboardFocus (false);
        addAndMakeVisible (o);
    }
    preparerPages();
    setLookAndFeel (&look);
    setWantsKeyboardFocus (true);
    montrerPage (pMotif);
    setSize (largeur, hauteur);
    timerCallback();
    startTimerHz (30);
}

Contenu::~Contenu()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Contenu::preparerColonne (int seq)
{
    auto& c = colonnes[(size_t) seq];
    c.on.setButtonText (u ("Séq. ") + juce::String (seq + 1));
    c.on.setClickingTogglesState (true);
    c.on.setTooltip (u ("Allume ou éteint cette séquence. Éteinte, elle ne coûte rien au processeur."));
    c.lien = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, table()[(size_t) parSon (seq, sOn)].id, c.on);
    const auto len = [this, seq] (int d) {
        const auto r = proc.motif();
        if (seq < r.nb)
            proc.longueur (seq, r.v[(size_t) seq].len + d);
    };
    c.moins.onClick = [len] { len (-1); };
    c.plus.onClick = [len] { len (1); };
    c.moins.setTooltip (u ("Un pas de moins dans la boucle."));
    c.plus.setTooltip (u ("Un pas de plus dans la boucle."));
    c.son.setTooltip (u ("Choisir un son. Le motif ne change pas."));
    c.son.onClick = [this, seq] { menuSons (seq); };
    c.varier.setTooltip (u ("Tire un autre son. Le motif ne change pas."));
    c.varier.onClick = [this, seq] { proc.varierSon (seq); };
    for (auto* b : std::initializer_list<juce::Component*> { &c.on, &c.moins, &c.plus, &c.son, &c.varier })
    {
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (b);
    }
}

void Contenu::mettre (int p, juce::Component& c)
{
    contenus[(size_t) p].push_back (&c);
    addChildComponent (c);
}
Potard& Contenu::potard (int p, int i, const char* nom, const char* bulle)
{
    auto k = std::make_unique<Potard> (proc, i, u (nom), u (bulle));
    auto& r = *k;
    gardes.push_back (std::move (k));
    mettre (p, r);
    return r;
}
Choix& Contenu::choix (int p, int i, const char* nom, const char* bulle)
{
    auto k = std::make_unique<Choix> (proc, i, u (nom), u (bulle));
    auto& r = *k;
    gardes.push_back (std::move (k));
    mettre (p, r);
    menus[(size_t) p].push_back (&r);
    return r;
}

void Contenu::preparerPages()
{
    const auto rang = [this] (int p, int i, const char* nom, const char* bulle) { potards[(size_t) p].push_back (&potard (p, i, nom, bulle)); };

    choix (pMotif, gAir, "Air", "Accords : combien, et sur combien de mesures. Au prochain motif.");
    choix (pMotif, gRichesse, "Richesse", "Accords : de trois sons à très riche. Au prochain motif.");
    choix (pMotif, gLiaisons, "Liaisons", "Accords : une note ne relie deux accords que si elle a une raison. Au prochain motif.");
    choix (pMotif, gOrnements, "Ornements", "Combien de notes le dé Ornements ajoute autour du noyau.");
    choix (pMotif, gTonalite, "Tonalité", "Quand Cosmogony est là et suivi, c'est la sienne.");
    choix (pMotif, gMode, "Mode", "Le motif garde ses degrés, ses notes changent de place.");
    choix (pMotif, gClavier, "Clavier", "Ce que font les notes MIDI reçues. Le canal 16 reste celui des commandes.");
    choix (pMotif, gMontee, "Montée", "Durée de la montée avant le drop. Celle de Cosmogony passe devant.");
    rang (pMotif, gImbrication, "Imbrication", "La séquence 2 remplit les trous de la 1 (100 %) ou frappe avec elle (0 %). Au prochain motif.");
    rang (pMotif, gSwing, "Swing", "Retarde une double croche sur deux.");
    rang (pMotif, gAccents, "Accents", "Une boucle d'accents d'une autre longueur que les notes. 0 : les accents du motif.");
    rang (pMotif, gTransposition, "Transpose", "En demi-tons, en plus de la tonalité.");
    suivre.setButtonText ("Suivre Cosmogony");
    suivre.setTooltip (u ("Tonalité, énergie, drops et mémoires viennent de Cosmogony."));
    lienSuivre = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "suivre", suivre);
    mettre (pMotif, suivre);

    for (int s = 0; s < 2; ++s)
    {
        const int p = pSon1 + s;
        const auto rangee = [this, p, s] (int i, std::initializer_list<const char*> bulles) {
            juce::StringArray b;
            juce::Array<int> r;
            for (auto* t : bulles)
            {
                r.add (b.size());
                b.add (u (t));
            }
            auto k = std::make_unique<ui::Boutons> (proc.parametre (parSon (s, i)), table()[(size_t) parSon (s, i)].choix, r, b);
            rangees[(size_t) p].push_back (k.get());
            mettre (p, *k);
            gardes.push_back (std::move (k));
        };
        rangee (sSource, { "Dent de scie et carré, une note à la fois ou un accord, qui glisse.", "Deux sinus, l'un secoue l'autre : cloche, orgue, métal.",
                           "Deux scies désaccordées par note.", "Une corde pincée, calculée.", "Une lame de bois ou de métal frappée." });
        rangee (sFiltre, { "Rond et gras.", "Serré, il gronde sans siffler.", "Il crie quand la résonance monte.", "Deux bosses : caoutchouc, voyelle." });
        rangee (sSat, { "Chaude, un côté plus que l'autre.", "Arrondit et tasse.", "Franche, elle mord.", "Replie l'onde : très sale quand on pousse." });
        const auto un = [&rang, p, s] (int i, const char* n, const char* b) { rang (p, parSon (s, i), n, b); };
        un (sCut, "Coupure", "L'ouverture du filtre, en octaves.");
        un (sRes, "Résonance", "Le filtre chante à sa coupure.");
        un (sEnv, "Enveloppe", "De combien chaque note ouvre le filtre.");
        un (sDec, "Déclin", "En combien de temps le filtre se referme.");
        un (sTenue, "Tenue", "La longueur des notes.");
        un (sDrive, "Drive", "Pousse la saturation.");
        un (sChaud, "Chaleur", "Du grave en plus, des aigus en moins.");
        un (sLarg, "Largeur", "Écarte les aigus. Le grave reste au centre.");
        un (sComp, "Compression", "Tasse le son : seuil et taux ensemble.");
        un (sPomp, "Pompage", "La compression met plus de temps à revenir : ça respire.");
        un (sMake, "Make-up", "Rend le niveau que la compression a pris.");
        un (sNiveau, "Niveau", "Le niveau de cette séquence.");
        un (sOctave, "Octave", "Toute la séquence, d'octave en octave.");
        source[(size_t) s] = { &potard (p, parSon (s, sOnde), "Onde", "De la dent de scie au carré."), &potard (p, parSon (s, sSub), "Sub", "Un sinus sous la note."),
                               &potard (p, parSon (s, sRatio), "Rapport", "Entier : harmonique. Entre deux : métal."), &potard (p, parSon (s, sIndice), "Mordant", "La force de la modulation."),
                               &potard (p, parSon (s, sEtouffe), "Étouffé", "Les notes sans accent durent moins, comme la paume sur les cordes.") };
    }

    choix (pEffets, fCorps, "Corps", "Le son passe dans un objet : ampli, haut-parleur, tôle, tube, cymbale (convolution).");
    choix (pEffets, fCorpsPlace, "Place du corps", "Avant l'écrasement : l'objet sature avec le son. Après : il le colore à la fin.");
    choix (pEffets, fLieu, "Lieu", "Le lieu de la réverb.");
    const auto fx = [&rang] (int i, const char* n, const char* b) { rang (pEffets, i, n, b); };
    fx (fCorpsDose, "Dose corps", "Du son seul à l'objet seul.");
    fx (fEcrase, "Écrasement", "Saturation puis compression très forte sur l'ensemble.");
    fx (fEcraseSortie, "Make-up", "Le niveau après l'écrasement. Attention, ça monte fort.");
    fx (fReverb, "Réverb", "La quantité de réverb.");
    fx (fDuree, "Durée", "Le temps que met la réverb à s'éteindre.");
    fx (fAvance, "Pré-délai", "Un temps avant la réverb : le son reste devant.");
    fx (fGraves, "Coupe-grave", "Ce qui est plus grave n'entre pas dans la réverb.");
    fx (fAigus, "Aigus", "Réverb sombre ou claire.");
    fx (fLargeur, "Largeur", "Réverb au centre ou très large.");
    fx (gVolume, "Volume", "Le niveau général.");

    memoires.lire = [this] (int i) {
        ui::CaseMemoire m;
        m.pleine = proc.memoirePleine (i);
        m.active = proc.memoireActive() == i;
        m.attente = (proc.memoireAttendue() & 0xff) == i && proc.memoireAttendue() >= 0;
        m.nom = proc.nomMemoire (i);
        m.couleur = ui::colours::memoire (proc.couleurMemoire (i));
        return m;
    };
    memoires.ranger = [this] (int i) { proc.rangerMemoire (i); };
    memoires.rappeler = [this] (int i) { proc.rappelerMemoire (i); };
    memoires.vider = [this] (int i) { proc.viderMemoire (i); };
    memoires.renommer = [this] (int i, const juce::String& n) { proc.nommerMemoire (i, n); };
    memoires.colorer = [this] (int i, int c) { proc.colorerMemoire (i, c); };
    static const char* noms[] = { "Rouge", "Orange", "Jaune", "Terre", "Vert", "Bleu", "Lavande", "Violet" };
    for (int i = 0; i < ui::colours::nbCouleursMemoire; ++i)
        memoires.couleurs.push_back ({ noms[i], ui::colours::memoire (i) });
    mettre (pLive, memoires);
    const auto pad = [this] (size_t i, int x, const char* nx, int y, const char* ny, const char* bulle) {
        pads[i].setAxes (&proc.parametre (x), u (nx), &proc.parametre (y), u (ny));
        pads[i].setTooltip (u (bulle));
        mettre (pLive, pads[i]);
    };
    pad (0, parSon (0, sCut), "Coupure 1", parSon (0, sRes), "Résonance 1", "Le filtre de la séquence 1.");
    pad (1, parSon (1, sCut), "Coupure 2", parSon (1, sRes), "Résonance 2", "Le filtre de la séquence 2.");
    pad (2, fReverb, "Réverb", fEcrase, "Écrasement", "L'espace et la force de l'ensemble.");
}

void Contenu::montrerPage (int p)
{
    page = juce::jlimit (0, (int) nbPages - 1, p);
    for (int i = 0; i < nbPages; ++i)
    {
        onglets[(size_t) i].setToggleState (i == page, juce::dontSendNotification);
        for (auto* c : contenus[(size_t) i])
            c->setVisible (i == page);
    }
    placerSource();
    timerCallback(); // la page montree est a jour tout de suite
    repaint();
}

/** Seuls les reglages propres a la source choisie se montrent. */
void Contenu::placerSource()
{
    for (int s = 0; s < 2; ++s)
    {
        const int src = juce::roundToInt (proc.valeur (parSon (s, sSource)));
        const bool ici = page == pSon1 + s;
        auto& l = source[(size_t) s];
        l[0]->setVisible (ici && src == 0);
        l[1]->setVisible (ici && src == 0);
        l[2]->setVisible (ici && src == 1);
        l[3]->setVisible (ici && src == 1);
        l[4]->setVisible (ici && src >= 2);
        sourceVue[(size_t) s] = src;
    }
}

namespace
{
constexpr int yBarre = 54, yGrille1 = 92, hGrille = 150, yTrajet = 404, yOnglets = 448, yPage = 480, m0 = 16, gauche = 132;
}

void Contenu::resized()
{
    // En-tete
    voyant.setBounds (196, 12, 34, 20);
    annuler.setBounds (largeur - 236, 10, 28, 24);
    retablir.setBounds (largeur - 204, 10, 28, 24);
    ecouter.setBounds (largeur - 166, 10, 84, 24);
    // Ce qui se joue
    int x = m0;
    const auto poser = [&x] (juce::Component& c, int l, int ecart = 4) {
        c.setBounds (x, yBarre, l, 28);
        x += l + ecart;
    };
    poser (idees, 84);
    poser (famille, 140);
    poser (varier, 78, 14);
    poser (noyau, 78);
    poser (orne, 108, 14);
    poser (pas, 66);
    poser (depouiller, 88);
    poser (contraster, 92);
    poser (developper, 98);
    x += 10;
    drop.setBounds (x, yBarre, largeur - m0 - x, 28);
    // Grilles
    for (int i = 0; i < 2; ++i)
    {
        const int y = yGrille1 + i * (hGrille + 6);
        auto& c = colonnes[(size_t) i];
        c.on.setBounds (m0, y, gauche - 24, 26);
        c.moins.setBounds (m0, y + 32, 26, 24);
        c.plus.setBounds (m0 + gauche - 24 - 26, y + 32, 26, 24);
        c.son.setBounds (m0, y + 62, gauche - 24, 26);
        c.varier.setBounds (m0, y + 92, gauche - 24, 26);
        c.varier.setButtonText ("Son");
        grilles[(size_t) i].setBounds (gauche, y, largeur - m0 - gauche, hGrille);
    }
    seconde.setBounds (m0, yGrille1 + hGrille + 6 + 122, gauche - 24, 26);
    info.setBounds (m0, yGrille1 + 128, 16, 16);
    // Trajet
    evolution.setBounds (m0, yTrajet - 2, 130, 38);
    auDrop.setBounds (m0 + 138, yTrajet - 2, 110, 38);
    trajet.setBounds (m0 + 262, yTrajet + 10, largeur - 2 * m0 - 262 - 206, 26);
    revenir.setBounds (largeur - m0 - 196, yTrajet + 9, 80, 28);
    avant.setBounds (largeur - m0 - 112, yTrajet + 9, 112, 28);
    // Pages
    for (int i = 0; i < nbPages; ++i)
        onglets[(size_t) i].setBounds (m0 + i * 104, yOnglets, 100, 26);
    const auto ranger = [] (const std::vector<Potard*>& l, int x0, int y, int pasX, int parLigne) {
        for (int i = 0; i < (int) l.size(); ++i)
            l[(size_t) i]->setBounds (x0 + (i % parLigne) * pasX, y + (i / parLigne) * 118, ui::metrics::knobWidth, ui::metrics::knobHeight);
    };
    for (int i = 0; i < (int) menus[pMotif].size(); ++i)
        menus[pMotif][(size_t) i]->setBounds (m0 + 14 + (i / 4) * 206, yPage + 14 + (i % 4) * 46, 194, 38);
    suivre.setBounds (m0 + 14 + 206, yPage + 204, 194, 24);
    ranger (potards[pMotif], m0 + 434, yPage + 12, 92, 2);
    for (int s = 0; s < 2; ++s)
    {
        const int p = pSon1 + s;
        for (int i = 0; i < 3; ++i)
            rangees[(size_t) p][(size_t) i]->setBounds (m0 + 14, yPage + 30 + i * 62, 316, 26);
        ranger (potards[(size_t) p], m0 + 352, yPage + 12, 91, 8);
        for (size_t k = 0; k < 5; ++k)
            source[(size_t) s][k]->setBounds (m0 + 352 + (k == 4 ? 5 : 5 + (int) k % 2) * 91, yPage + 12 + 118, ui::metrics::knobWidth, ui::metrics::knobHeight);
    }
    const auto carre = [this] (int i, int cx, int y) { potards[pEffets][(size_t) i]->setBounds (cx, y, ui::metrics::knobWidth, ui::metrics::knobHeight); };
    menus[pEffets][0]->setBounds (m0 + 14, yPage + 34, 190, 38);
    menus[pEffets][1]->setBounds (m0 + 14, yPage + 80, 190, 38);
    carre (0, m0 + 64, yPage + 126);
    carre (1, m0 + 236, yPage + 100);
    carre (2, m0 + 310, yPage + 100);
    carre (9, m0 + 384, yPage + 100);
    menus[pEffets][2]->setBounds (m0 + 494, yPage + 34, 190, 38);
    for (int i = 0; i < 6; ++i)
        carre (3 + i, m0 + 494 + i * 96, yPage + 100);
    memoires.setBounds (m0 + 14, yPage + 32, 440, 200);
    for (int i = 0; i < 3; ++i)
        pads[(size_t) i].setBounds (m0 + 474 + i * 204, yPage + 32, 194, 200);
}

void Contenu::paint (juce::Graphics& g)
{
    auto zone = ui::drawHeader (g, getLocalBounds(), "Riff", JucePlugin_VersionString);
    const juce::String etat = proc.relie.load() ? u ("Cosmogony mène : ") : juce::String();
    ui::drawFooter (g, zone, etat + u (table()[gTonalite].choix[proc.toniqueVue.load()].toRawUTF8()) + " " + table()[gMode].choix[juce::jlimit (0, 7, proc.modeVu.load())].toLowerCase()
                                 + u (".  Clic : ajoute une note.  Double-clic : l'enlève.  Clic droit : noyau, accent, glissé.  Ctrl Z : annuler."));
    for (int i = 0; i < 2; ++i)
    {
        g.setColour (ui::colours::text);
        g.setFont (ui::body (13.0f));
        const int y = yGrille1 + i * (hGrille + 6);
        g.drawText (i < vue.riff.nb ? juce::String (vue.riff.v[(size_t) i].len) + " pas" : juce::String ("vide"), m0 + 26, y + 32, gauche - 24 - 52, 24, juce::Justification::centred);
    }
    const juce::Rectangle<int> p (m0, yPage, largeur - 2 * m0, hauteur - ui::metrics::footer - yPage - 8);
    ui::drawPanel (g, p);
    const auto titre = [&g] (const char* t, int x, int y, int l = 300) {
        g.setColour (ui::colours::dim);
        g.setFont (ui::policeLibelle (9.0f));
        g.drawText (ui::libelle (u (t)), x, y, l, 14, juce::Justification::centredLeft);
    };
    if (page == pMotif)
    {
        titre ("Ce que l'algorithme a fait", m0 + 650, yPage + 14);
        juce::AttributedString as;
        as.append (texteMotif(), ui::body (13.5f), ui::colours::text);
        as.setLineSpacing (3.0f);
        as.draw (g, juce::Rectangle<float> ((float) m0 + 650, (float) yPage + 34, 422, 200));
    }
    else if (page == pSon1 || page == pSon2)
    {
        titre ("Source", m0 + 14, yPage + 12);
        titre ("Filtre", m0 + 14, yPage + 74);
        titre ("Saturation", m0 + 14, yPage + 136);
        const size_t s = (size_t) (page - pSon1);
        titre ("Compression en cours", m0 + 14, yPage + 200, 150);
        const juce::Rectangle<float> b ((float) m0 + 170, (float) yPage + 204, 160, 6);
        g.setColour (ui::colours::line);
        g.fillRoundedRectangle (b, 3);
        g.setColour (ui::colours::accent);
        const float db = juce::jlimit (0.0f, 1.0f, -juce::Decibels::gainToDecibels (proc.reductionVue[s].load()) / 18.0f);
        g.fillRoundedRectangle (b.withTrimmedLeft (b.getWidth() * (1 - db)), 3);
    }
    else if (page == pEffets)
    {
        titre ("Corps", m0 + 14, yPage + 12);
        titre ("Écrasement et niveau", m0 + 250, yPage + 12);
        titre ("Réverb", m0 + 494, yPage + 12);
        g.setColour (ui::colours::line);
        g.fillRect (m0 + 232, yPage + 14, 1, 220);
        g.fillRect (m0 + 466, yPage + 14, 1, 220);
    }
    else
    {
        titre ("Mémoires : motif, sons et effets", m0 + 14, yPage + 12);
        titre ("Sous les doigts", m0 + 474, yPage + 12);
    }
}

juce::String Contenu::texteMotif() const
{
    const auto& r = vue.riff;
    juce::String t = u (textes::famille (r.fam).dit) + "\n";
    if (r.fam == Famille::accords && r.dit.n > 0)
    {
        const auto nom = [this] (int m) { return textes::nomNote (proc.hauteurEntendue (m, 0)); };
        for (int i = 0; i < r.dit.n; ++i)
            t << "\n" << juce::String (i + 1) << " vers " << juce::String ((i + 1) % r.dit.n + 1) << " : " << textes::dit (r.dit[i], nom) << ".";
        return t;
    }
    if (r.nb > 1 && ! r.v[1].lente())
    {
        const auto c = algos::rencontres (r.v[0], r.v[1]);
        t << "\n" << u ("Les deux boucles se retrouvent au bout de ") << c.cycle << " pas"
          << (c.cycle % 16 == 0 ? " (" + juce::String (c.cycle / 16) + (c.cycle > 16 ? " mesures)" : " mesure)") : juce::String()) << u (". Dans ce cycle, la 2 joue ")
          << (c.ensemble + c.seule) << " fois, dont " << c.seule << " dans un trou de la 1.";
    }
    int n = 0, noy = 0;
    for (int i = 0; i < r.nb; ++i)
        for (const auto& x : r.v[(size_t) i].notes)
        {
            ++n;
            noy += x.n;
        }
    t << "\n" << n << " notes, dont " << noy << " de noyau.";
    return t;
}

juce::String Contenu::nomSon (int seq) const
{
    for (const auto& s : sons())
    {
        PluginProcessor::Valeurs x {};
        depuisSon (s.son, x, seq);
        bool egal = true;
        for (int p = sSource; p <= sNiveau && egal; ++p)
        {
            const int i = parSon (seq, p);
            egal = std::abs (proc.parametre (i).convertTo0to1 (x[(size_t) i]) - proc.parametre (i).getValue()) < 0.002f;
        }
        if (egal)
            return u (s.nom);
    }
    return u ("Son retouché");
}

void Contenu::menuSons (int seq)
{
    juce::PopupMenu m;
    juce::Component::SafePointer<Contenu> moi (this);
    const auto actuel = nomSon (seq);
    for (int i = 0; i < nbSons; ++i)
    {
        const auto n = u (sons()[(size_t) i].nom);
        m.addItem (n, true, n == actuel, [moi, seq, i] { if (moi != nullptr) moi->proc.choisirSon (seq, i); });
    }
    m.setLookAndFeel (&look);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (colonnes[(size_t) seq].son));
}

void Contenu::menuFamilles()
{
    juce::PopupMenu m;
    juce::Component::SafePointer<Contenu> moi (this);
    for (int i = 0; i < (int) Famille::nb; ++i)
        m.addItem (u (textes::famille ((Famille) i).nom), true, (int) vue.riff.fam == i, [moi, i] { if (moi != nullptr) moi->proc.varierMotif ((Famille) i); });
    m.setLookAndFeel (&look);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (famille));
}

void Contenu::menuIdees()
{
    juce::PopupMenu m;
    juce::Component::SafePointer<Contenu> moi (this);
    for (int i = 0; i < (int) textes::idees().size(); ++i)
        m.addItem (u (textes::idees()[(size_t) i].nom), [moi, i] { if (moi != nullptr) moi->proc.choisirIdee (i); });
    m.setLookAndFeel (&look);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (idees));
}

void Contenu::timerCallback()
{
    if (proc.lireVue (vue))
    {
        int pasVisibles = 32;
        for (int i = 0; i < vue.riff.nb; ++i)
            pasVisibles = juce::jmax (pasVisibles, vue.riff.v[(size_t) i].len);
        for (auto& g : grilles)
            g.montrer (vue.riff, pasVisibles);
        trajet.montrer (vue, proc.ecouteAvant());
        famille.setButtonText (u (textes::famille (vue.riff.fam).nom));
        repaint();
    }
    for (int i = 0; i < 2; ++i)
    {
        grilles[(size_t) i].suivre();
        const auto n = nomSon (i);
        if (colonnes[(size_t) i].son.getButtonText() != n)
            colonnes[(size_t) i].son.setButtonText (n);
        if (sourceVue[(size_t) i] != juce::roundToInt (proc.valeur (parSon (i, sSource))))
            placerSource();
    }
    const bool relie = proc.relie.load();
    const std::array<int, 3> ton { proc.toniqueVue.load(), proc.modeVu.load(), proc.decalageVu.load() };
    if (relie != voyant.estRelie() || ton != tonVu)
        repaint();
    tonVu = ton;
    voyant.setRelie (relie);
    menus[pMotif][4]->setEnabled (! relie);
    menus[pMotif][5]->setEnabled (! relie);
    annuler.setEnabled (proc.peutAnnuler());
    retablir.setEnabled (proc.peutRetablir());
    avant.setToggleState (proc.ecouteAvant(), juce::dontSendNotification);
    avant.setEnabled (vue.ici > 0);
    ecouter.setToggleState (proc.ecoute.load(), juce::dontSendNotification);
    drop.setEtat ((ui::BoutonDrop::Phase) proc.phaseDropVue(), proc.avancementDrop.load());
    if (page == pLive)
    {
        memoires.suivre();
        for (auto& p : pads)
            p.suivre();
    }
    else if (page == pSon1 || page == pSon2)
        repaint (m0 + 166, yPage + 200, 170, 14);
}

bool Contenu::keyPressed (const juce::KeyPress& k)
{
    int n = 0;
    switch (ui::lireTouche (k, n))
    {
        case ui::Raccourci::annuler: proc.annuler(); return true;
        case ui::Raccourci::retablir: proc.retablir(); return true;
        case ui::Raccourci::drop: proc.drop(); return true;
        case ui::Raccourci::annulerDrop: proc.annulerDrop(); return true;
        default: return false;
    }
}

//======================================================================================================================
PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (&p), contenu (p), processor (p)
{
    addAndMakeVisible (contenu);
    const int w = p.editorWidth.load(), h = p.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (840, 570, 2400, 1700);
    setSize (w, h);
    ready = true;
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    const float e = ui::scaleFor (getLocalBounds(), Contenu::largeur, Contenu::hauteur);
    contenu.setTransform (juce::AffineTransform::scale (e).translated (((float) getWidth() - e * Contenu::largeur) * 0.5f, ((float) getHeight() - e * Contenu::hauteur) * 0.5f));
}
