#include "vue/Pages.h"

namespace snare::vue
{
using namespace droz::ui;

namespace
{
void placerPotards (std::vector<std::unique_ptr<Potard>>& p, juce::Rectangle<int> z)
{
    const int n = (int) p.size();
    if (n == 0)
        return;
    constexpr int plus = 16; // supplement de largeur d'un potard "gros" (il prend aussi toute la hauteur)
    int nGros = 0;
    for (auto& k : p)
        nGros += k->gros ? 1 : 0;
    const int w = std::min (metrics::knobWidth + metrics::gap, (z.getWidth() - nGros * plus) / n);
    const int h = std::min (metrics::knobHeight, z.getHeight());
    auto r = z.withSizeKeepingCentre (w * n + nGros * plus, h);
    for (auto& k : p)
    {
        if (k->gros)
        {
            // plus large et plus haut : le cercle grandit, l'etiquette et la valeur gardent leur place
            k->knob.setBounds (r.removeFromLeft (w + plus).withSizeKeepingCentre (metrics::knobWidth + plus, h)
                                   .withY (z.getY()).withHeight (z.getHeight()));
        }
        else
            k->knob.setBounds (r.removeFromLeft (w).withSizeKeepingCentre (metrics::knobWidth, r.getHeight()));
    }
}

void placerRangee (juce::Rectangle<int> r, std::initializer_list<std::pair<juce::Component*, int>> items)
{
    for (auto [c, w] : items)
    {
        if (c == nullptr)
        {
            r.removeFromLeft (w);
            continue;
        }
        c->setBounds (r.removeFromLeft (w));
        r.removeFromLeft (6);
    }
}

std::unique_ptr<Potard> potard (const char* nom, const char* aide, const char* suffixe = "")
{
    return std::make_unique<Potard> (fr (nom), fr (aide), fr (suffixe));
}
} // namespace

//==============================================================================
PageLayer::PageLayer (Contexte& c) : ctx (c)
{
    for (auto* b : { &on.bouton, &mute.bouton, &solo.bouton, &inv.bouton, &key.bouton, &envp.bouton })
        addAndMakeVisible (*b);
    addAndMakeVisible (aligner);
    aligner.setTooltip (fr ("Aligne la phase de ce layer sur la référence (le plus fort dans le grave, ou celle choisie "
                            "dans la page Jeu) : petit décalage et polarité, sans toucher au défilement."));
    aligner.onClick = [this] {
        ctx.m.toucher();
        ctx.m.aligner (ctx.layer);
    };
    addAndMakeVisible (prec);
    addAndMakeVisible (suiv);
    prec.onClick = [this] { ctx.m.sampleVoisin (ctx.layer, -1); };
    suiv.onClick = [this] { ctx.m.sampleVoisin (ctx.layer, 1); };
    role.addItemList ({ "Libre", "Attaque", "Corps", "Queue" }, 1);
    role.setTooltip (fr ("Rôle du layer quand Parts est allumé : il ne joue que dans sa partie du coup. "
                         "Libre : il joue en entier, par-dessus."));
    addAndMakeVisible (role);
    addAndMakeVisible (details);
    details.setTooltip (fr ("Harmoniques de SYNTH (gain, rapport, durée, phase), fondu d'entrée, décalage et résonance."));
    details.onClick = [this] {
        if (basculerDetails)
            basculerDetails();
    };
    nom.setFont (caps (10.0f));
    nom.setColour (juce::Label::textColourId, colours::dim);
    nom.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (nom);
    majLayer();
}

void PageLayer::majLayer()
{
    const int k = ctx.layer;
    const bool synth = k == idxSynth;
    const auto pre = prefixe (k);
    auto& s = ctx.m.apvts;
    on.relier (s, pre + "on");
    mute.relier (s, pre + "mute");
    solo.relier (s, pre + "solo");
    inv.relier (s, pre + "inv");
    key.relier (s, pre + "key");
    envp.relier (s, pre + "envp");
    roleAtt.reset();
    if (! synth)
        roleAtt = std::make_unique<ComboAtt> (s, pre + "role", role);
    role.setVisible (! synth);
    prec.setVisible (! synth);
    suiv.setVisible (! synth);
    aligner.setVisible (! synth);
    details.setVisible (synth);

    for (auto& p : potards)
        removeChildComponent (&p->knob);
    potards.clear();
    // Decalage et fondus : reglables a la souris dans l'onglet Son (et automatisables), pas de potard ici.
    potards.push_back (potard ("Volume", "Volume du layer, du silence à +12 dB. Double-clic : 0 dB.", " dB"));
    if (! synth)
        potards.push_back (potard ("Pan", "Place dans la stéréo. Au centre : rien ne change.", " %"));
    potards.push_back (potard ("Pitch", "Hauteur en demi-tons (les centièmes au clavier : tapez 0.25). Double-clic : 0.", " st"));
    potards.push_back (potard ("Filtre", "Un seul potard : à gauche il assourdit (passe-bas), à droite il affine (passe-haut). "
                                         "Au centre : parfaitement transparent."));
    potards.back()->gros = true;
    potards.push_back (potard ("Saturation", "Chaleur puis grain.", " %"));
    potards.push_back (potard ("Haas", "Élargit le layer en retardant un canal (jusqu'à 30 ms). À gauche : la gauche arrive après, "
                                       "le son part à droite ; à droite, l'inverse. Double-clic : 0.", " ms"));
    if (! synth)
        potards.push_back (potard ("Width", "Largeur stéréo du sample : 0 % = mono, 100 % = tel quel, 200 % = stéréo doublée. "
                                            "Sans effet sur un sample mono (utilisez Haas). Double-clic : 100 %.", " %"));
    if (synth)
    {
        potards.push_back (potard ("Harmoniques", "Ajoute les harmoniques du sinus (détail dans Détails).", " %"));
        potards.push_back (potard ("Phase", "Phase de départ du sinus, 0 à 360°. Fixée au point choisi (onglet Pitch, bouton Phase ici)."));
    }
    std::vector<juce::String> ids { "vol", "pan", "pitch", "filtre", "sat", "haas", "width" };
    if (synth)
        ids = { "vol", "pitch", "filtre", "sat", "haas", "harm", "phase" };
    for (size_t i = 0; i < ids.size(); ++i)
        potards[i]->relier (s, (synth && i >= 5 ? juce::String ("syn_") : pre) + ids[i]);
    for (auto& p : potards)
    {
        addAndMakeVisible (p->knob);
        p->knob.sendLookAndFeelChange(); // boite de valeur refaite avec l'habillage Droz (sinon : cadre blanc)
    }
    majEtat();
    resized();
}

void PageLayer::majEtat()
{
    const int k = ctx.layer;
    juce::String t = nomLayer (k);
    if (k < nbSamples)
    {
        const auto& u = ctx.m.etat().l[k];
        t << "  ·  " << (u.ech != nullptr ? juce::String::fromUTF8 (u.ech->nom.c_str()) : fr ("vide"));
    }
    nom.setText (upper (t), juce::dontSendNotification);
    // Width : rien a elargir sur un sample mono
    if (k < nbSamples && potards.size() > 6)
    {
        const auto& u = ctx.m.etat().l[k];
        const bool st = u.ech != nullptr && u.ech->stereo();
        potards[6]->knob.setEnabled (st);
        potards[6]->knob.slider.setTooltip (st ? fr ("Largeur stéréo du sample : 0 % = mono, 100 % = tel quel, 200 % = stéréo doublée. "
                                              "Double-clic : 100 %.")
                                        : fr ("Width : ce sample est mono, il n'a pas de stéréo à élargir. Utilisez Haas."));
    }
    prec.setEnabled (k < nbSamples && ctx.m.etat().l[k].source.isNotEmpty());
    suiv.setEnabled (prec.isEnabled());
}

void PageLayer::resized()
{
    auto r = getLocalBounds();
    auto haut = r.removeFromTop (metrics::row);
    nom.setBounds (haut.removeFromRight (std::min (320, haut.getWidth() / 3)));
    const bool synth = ctx.layer == idxSynth;
    placerRangee (haut, { { &on.bouton, 44 }, { &mute.bouton, 52 }, { &solo.bouton, 52 }, { &inv.bouton, 36 }, { &key.bouton, 44 },
                          { &envp.bouton, 56 }, { nullptr, 10 },
                          { synth ? (juce::Component*) &details : (juce::Component*) &role, synth ? 90 : 110 },
                          { synth ? nullptr : (juce::Component*) &aligner, synth ? 0 : 76 },
                          { synth ? nullptr : (juce::Component*) &prec, synth ? 0 : 24 },
                          { synth ? nullptr : (juce::Component*) &suiv, synth ? 0 : 24 } });
    r.removeFromTop (4);
    placerPotards (potards, r);
}

//==============================================================================
PanneauDetails::PanneauDetails (Contexte& c) : ctx (c)
{
    auto& s = ctx.m.apvts;
    const char* aides[] { "Gain de l'harmonique.", "Rapport de fréquence avec le sinus (2 = octave).",
                          "Durée de l'harmonique (ms) : elle s'éteint plus vite que le sinus.", "Phase de départ de l'harmonique." };
    const char* suf[] { "g", "r", "d", "p" };
    for (int h = 0; h < nbHarmoniques; ++h)
        for (int i = 0; i < 4; ++i)
        {
            auto& sl = lignes[h].s[i];
            sl.setSliderStyle (juce::Slider::LinearHorizontal);
            sl.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
            sl.setTooltip ("H" + juce::String (h + 1) + " : " + fr (aides[i]));
            addAndMakeVisible (sl);
            lignes[h].a[i] = std::make_unique<SliderAtt> (s, "syn_h" + juce::String (h + 1) + suf[i], sl);
        }
    for (auto* sl : { &fin, &fout, &decal, &reso })
    {
        sl->setSliderStyle (juce::Slider::LinearHorizontal);
        sl->setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
        addAndMakeVisible (*sl);
    }
    fin.setTooltip (fr ("Fondu d'entrée de SYNTH, 0 à 200 ms."));
    fout.setTooltip (fr ("Fondu de sortie de SYNTH, 0 à 1000 ms."));
    decal.setTooltip (fr ("Décalage de SYNTH, en ms."));
    reso.setTooltip (fr ("Résonance du filtre de SYNTH."));
    finA = std::make_unique<SliderAtt> (s, "syn_fin", fin);
    foutA = std::make_unique<SliderAtt> (s, "syn_fout", fout);
    decalA = std::make_unique<SliderAtt> (s, "syn_decal", decal);
    resoA = std::make_unique<SliderAtt> (s, "syn_reso", reso);
    ok.setTooltip (fr ("Ferme ce panneau."));
    ok.onClick = [this] {
        if (fermer)
            fermer();
    };
    addAndMakeVisible (ok);
}

void PanneauDetails::paint (juce::Graphics& g)
{
    auto r = drawPanel (g, getLocalBounds(), fr ("SYNTH · Détails"));
    g.setColour (colours::line);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), metrics::corner, 1.0f);
    g.setFont (caps (9.0f));
    g.setColour (colours::dim);
    r.removeFromRight (0);
    auto tete = r.removeFromTop (16);
    tete.removeFromLeft (40);
    const int w = tete.getWidth() / 4;
    for (auto t : { "GAIN", "RAPPORT", "DURÉE", "PHASE" })
        g.drawText (fr (t), tete.removeFromLeft (w), juce::Justification::centredLeft);
    for (int h = 0; h < nbHarmoniques; ++h)
        g.drawText ("H" + juce::String (h + 1), juce::Rectangle<int> (r.getX(), r.getY() + h * 28, 36, 24), juce::Justification::centredLeft);
    const int y = r.getY() + nbHarmoniques * 28 + 6;
    const int w4 = (r.getWidth() - 40) / 4;
    const char* noms[] { "FONDU ENTRÉE", "FONDU SORTIE", "DÉCALAGE", "RÉSONANCE" };
    for (int i = 0; i < 4; ++i)
        g.drawText (fr (noms[i]), juce::Rectangle<int> (r.getX() + 40 + i * w4, y, w4, 14), juce::Justification::centredLeft);
}

void PanneauDetails::resized()
{
    auto r = getLocalBounds().reduced (metrics::gap);
    ok.setBounds (r.getRight() - 80, r.getY() - 4, 80, metrics::row);
    r.removeFromTop (18 + 16);
    r.removeFromLeft (40);
    const int w = r.getWidth() / 4;
    for (int h = 0; h < nbHarmoniques; ++h)
        for (int i = 0; i < 4; ++i)
            lignes[h].s[i].setBounds (r.getX() + i * w, r.getY() + h * 28, w - 8, 24);
    const int y = r.getY() + nbHarmoniques * 28 + 22;
    const int w4 = r.getWidth() / 4;
    fin.setBounds (r.getX(), y, w4 - 8, 24);
    fout.setBounds (r.getX() + w4, y, w4 - 8, 24);
    decal.setBounds (r.getX() + 2 * w4, y, w4 - 8, 24);
    reso.setBounds (r.getX() + 3 * w4, y, w4 - 8, 24);
}

//==============================================================================
PageJeu::PageJeu (Contexte& c) : ctx (c)
{
    auto& s = ctx.m.apvts;
    expr.relier (s, "jeu_expr");
    queues.relier (s, "jeu_queues");
    addAndMakeVisible (expr.bouton);
    addAndMakeVisible (queues.bouton);
    hasard.addItem (fr ("Hasard : samples seuls"), 1);
    hasard.addItem (fr ("Hasard : samples + réglages"), 2);
    hasard.setTooltip (fr ("Ce que tirent les dés : seulement des samples de la Bibliothèque (calés sur leur transitoire, "
                           "niveaux rapprochés), ou aussi quelques réglages, selon la dose. Le volume de sortie et le "
                           "limiteur ne sont jamais tirés."));
    hasard.onChange = [this] {
        const bool r = hasard.getSelectedId() == 2;
        ctx.m.modifier ([r] (EtatUi& x) { x.hasardReglages = r; }, true);
    };
    addAndMakeVisible (hasard);
    doseHasard.setRange (0.0, 100.0, 1.0);
    doseHasard.setDoubleClickReturnValue (true, 30.0);
    doseHasard.setTooltip (fr ("Dose du hasard sur les réglages. Double-clic : 30 %."));
    doseHasard.onValueChange = [this] {
        const float d = (float) doseHasard.getValue() / 100.0f;
        doseTexte.setText (fr ("dose ") + juce::String (juce::roundToInt (d * 100.0f)) + " %", juce::dontSendNotification);
        ctx.m.modifier ([d] (EtatUi& x) { x.doseHasard = d; });
    };
    doseHasard.onDragEnd = [this] { ctx.m.valider(); };
    addAndMakeVisible (doseHasard);
    doseTexte.setFont (body (12.0f));
    doseTexte.setColour (juce::Label::textColourId, colours::dim);
    addAndMakeVisible (doseTexte);
    reference.addItem (fr ("Aligner sur : auto (le plus fort dans le grave)"), 1);
    for (int k = 0; k < nbSamples; ++k)
        reference.addItem (fr ("Aligner sur : ") + nomLayer (k), k + 2);
    reference.setTooltip (fr ("Référence du bouton Aligner."));
    reference.onChange = [this] {
        const int r = reference.getSelectedId() - 2;
        ctx.m.modifier ([r] (EtatUi& x) { x.referenceAlign = r; }, true);
    };
    addAndMakeVisible (reference);
    majLayer();
}

void PageJeu::majLayer()
{
    auto& s = ctx.m.apvts;
    for (auto& p : potards)
        removeChildComponent (&p->knob);
    potards.clear();
    const auto pre = prefixe (ctx.layer);
    const auto n = nomLayer (ctx.layer);
    auto ajouter = [&] (const juce::String& id, const juce::String& nom, const juce::String& aide, const char* suf = " %") {
        potards.push_back (std::make_unique<Potard> (nom, aide, fr (suf)));
        potards.back()->relier (s, id);
    };
    ajouter ("jeu_sens", fr ("Sensibilité"), fr ("Effet de la vélocité sur le volume. 0 : tous les coups pareils."));
    ajouter ("jeu_dose", fr ("Expression"), fr ("Dose de la vélocité expressive (bouton Expressive)."));
    ajouter ("jeu_var", fr ("Variations"), fr ("Dose globale des micro-variations de tous les layers. "
                                               "Chaque coup est un peu différent, jamais deux fois presque pareil ; "
                                               "l'export et l'écran n'en ont pas."));
    ajouter (pre + "vvol", n + " vol.", fr ("Micro-variation du volume de ") + n + ".");
    ajouter (pre + "vpitch", n + " pitch", fr ("Micro-variation du pitch de ") + n + ".");
    ajouter (pre + "vfiltre", n + " filtre", fr ("Micro-variation du filtre de ") + n + ".");
    ajouter (pre + "vdep", n + fr (" départ"), fr ("Micro-variation du point de départ de ") + n + ".");
    ajouter (pre + "reso", n + fr (" réso"), fr ("Résonance du filtre de ") + n + fr (" (petite, pour rester naturelle)."));
    for (auto& p : potards)
    {
        addAndMakeVisible (p->knob);
        p->knob.sendLookAndFeelChange(); // boite de valeur refaite avec l'habillage Droz (sinon : cadre blanc)
    }
    majEtat();
    resized();
}

void PageJeu::majEtat()
{
    const auto& e = ctx.m.etat();
    hasard.setSelectedId (e.hasardReglages ? 2 : 1, juce::dontSendNotification);
    if (! doseHasard.isMouseButtonDown())
        doseHasard.setValue (e.doseHasard * 100.0, juce::dontSendNotification);
    doseTexte.setText (fr ("dose ") + juce::String (juce::roundToInt (e.doseHasard * 100.0f)) + " %", juce::dontSendNotification);
    doseHasard.setEnabled (e.hasardReglages);
    reference.setSelectedId (e.referenceAlign + 2, juce::dontSendNotification);
}

void PageJeu::resized()
{
    auto r = getLocalBounds();
    auto haut = r.removeFromTop (metrics::row);
    placerRangee (haut, { { &expr.bouton, 100 }, { &queues.bouton, 76 }, { nullptr, 12 }, { &hasard, 220 }, { &doseHasard, 110 },
                          { &doseTexte, 70 }, { nullptr, 12 }, { &reference, 280 } });
    r.removeFromTop (4);
    placerPotards (potards, r);
}

//==============================================================================
PageBibliotheque::PageBibliotheque (Contexte& c) : ctx (c)
{
    recherche.setTextToShowWhenEmpty (fr ("Chercher un sample…"), colours::dim);
    recherche.setFont (body (13.0f));
    recherche.setTooltip (fr ("Filtre par nom ou par dossier."));
    recherche.onTextChange = [this] { rafraichir(); };
    addAndMakeVisible (recherche);
    favoris.setClickingTogglesState (true);
    favoris.setTooltip (fr ("N'affiche que les favoris (étoile)."));
    favoris.onClick = [this] { rafraichir(); };
    ajouter.setTooltip (fr ("Ajoute un dossier de samples à la Bibliothèque (ses sous-dossiers compris)."));
    ajouter.onClick = [this] {
        choix = std::make_unique<juce::FileChooser> (fr ("Dossier de samples"), juce::File::getSpecialLocation (juce::File::userHomeDirectory));
        choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this, sur = juce::Component::SafePointer<juce::Component> (this)] (const juce::FileChooser& fc) {
            // fenetre fermee pendant que le menu etait ouvert (docs/PIEGES.md) : plus rien a toucher
            if (sur == nullptr)
                return;
            const auto d = fc.getResult();
            if (d.isDirectory())
            {
                ctx.m.bibliotheque.ajouterDossier (d);
                rafraichir();
                ctx.m.dire (fr ("Dossier ajouté : ") + d.getFileName());
            }
        });
    };
    usine.setTooltip (fr ("Ouvre le dossier Usine (Documents/Droz/Snare/Usine). Déposez-y des samples puis cliquez sur Relire."));
    usine.onClick = [] {
        const auto d = Bibliotheque::dossierUsine();
        d.createDirectory();
        d.startAsProcess();
    };
    relire.setTooltip (fr ("Relit les dossiers."));
    relire.onClick = [this] {
        ctx.m.bibliotheque.rafraichir();
        rafraichir();
    };
    charger.setTooltip (fr ("Charge le sample choisi dans le layer choisi (ou double-clic dans la liste)."));
    charger.onClick = [this] {
        const int r = boite.getSelectedRow();
        if (r >= 0 && r < liste.size() && ctx.layer < nbSamples)
            ctx.m.chargerEntree (ctx.layer, liste.getReference (r));
        else if (ctx.layer >= nbSamples)
            ctx.m.dire (fr ("Choisissez d'abord un layer S1 à S6"));
    };
    for (auto* b : { &favoris, &ajouter, &usine, &relire, &charger })
        addAndMakeVisible (*b);
    boite.setRowHeight (22);
    boite.setColour (juce::ListBox::backgroundColourId, colours::panel);
    boite.setColour (juce::ListBox::outlineColourId, colours::line);
    boite.setOutlineThickness (1);
    boite.setTooltip (fr ("Clic : écouter. Double-clic : charger dans le layer choisi. Glisser sur une tuile ou une zone : "
                          "charger là. Clic sur l'étoile : favori. Flèches du layer : sample voisin."));
    addAndMakeVisible (boite);
    rafraichir();
}

void PageBibliotheque::rafraichir()
{
    liste = ctx.m.bibliotheque.filtrer (recherche.getText(), favoris.getToggleState());
    boite.updateContent();
    repaint();
}

void PageBibliotheque::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (row < 0 || row >= liste.size())
        return;
    const auto& e = liste.getReference (row);
    if (selected)
    {
        g.setColour (colours::line);
        g.fillRect (0, 0, w, h);
    }
    Icone::dessiner (g, Icone::Forme::etoile, juce::Rectangle<float> (4.0f, 2.0f, (float) h - 4.0f, (float) h - 4.0f),
                     ctx.m.bibliotheque.estFavori (e.cle), false);
    const auto& actuelle = ctx.layer < nbSamples ? ctx.m.etat().l[ctx.layer].source : juce::String();
    g.setColour (e.cle == actuelle ? colours::accent : colours::text);
    g.setFont (body (13.0f));
    g.drawText (e.nom, juce::Rectangle<int> (h + 8, 0, w / 2, h), juce::Justification::centredLeft, true);
    g.setColour (colours::dim);
    g.setFont (body (11.0f));
    g.drawText (e.racine + (e.chemin.containsChar ('/') ? " / " + e.chemin.upToLastOccurrenceOf ("/", false, false) : juce::String()),
                juce::Rectangle<int> (w / 2 + h + 8, 0, w / 2 - h - 12, h), juce::Justification::centredLeft, true);
}

void PageBibliotheque::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= liste.size())
        return;
    const auto& en = liste.getReference (row);
    if (e.x < boite.getRowHeight() + 4)
    {
        ctx.m.bibliotheque.basculerFavori (en.cle);
        if (favoris.getToggleState())
            rafraichir();
        else
            boite.repaintRow (row);
        return;
    }
    auto c = ctx.m.bibliotheque.charger (en, ctx.m.decodeur);
    if (c.ech != nullptr)
        ctx.m.hote().auditionner (c.ech);
    else
        ctx.m.dire (c.erreur);
}

void PageBibliotheque::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    if (row < 0 || row >= liste.size())
        return;
    if (ctx.layer >= nbSamples)
        return ctx.m.dire (fr ("Choisissez d'abord un layer S1 à S6"));
    ctx.m.hote().auditionner (nullptr);
    ctx.m.chargerEntree (ctx.layer, liste.getReference (row));
}

juce::var PageBibliotheque::getDragSourceDescription (const juce::SparseSet<int>& rows)
{
    if (rows.isEmpty() || rows[0] >= liste.size())
        return {};
    return "biblio:" + liste.getReference (rows[0]).cle;
}

juce::String PageBibliotheque::getTooltipForRow (int row)
{
    if (row < 0 || row >= liste.size())
        return {};
    const auto& e = liste.getReference (row);
    return e.fichier.existsAsFile() ? e.fichier.getFullPathName() : e.racine + " / " + e.chemin;
}

void PageBibliotheque::paint (juce::Graphics& g)
{
    if (liste.isEmpty())
    {
        g.setColour (colours::dim);
        g.setFont (body (12.0f));
        g.drawText (fr ("Aucun sample. Ajoutez un dossier, ou déposez des fichiers dans Documents/Droz/Snare/Usine."),
                    boite.getBounds().reduced (12), juce::Justification::centred);
    }
}

void PageBibliotheque::resized()
{
    auto r = getLocalBounds();
    auto haut = r.removeFromTop (metrics::row);
    placerRangee (haut, { { &recherche, 240 }, { &favoris, 80 }, { nullptr, 12 }, { &charger, 170 }, { nullptr, 12 },
                          { &ajouter, 150 }, { &usine, 120 }, { &relire, 70 } });
    r.removeFromTop (6);
    boite.setBounds (r);
}
} // namespace snare::vue
