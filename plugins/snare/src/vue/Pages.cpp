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
    const int w = std::min (metrics::knobWidth + metrics::gap, z.getWidth() / n);
    auto r = z.withSizeKeepingCentre (w * n, std::min (metrics::knobHeight, z.getHeight()));
    for (auto& k : p)
        k->knob.setBounds (r.removeFromLeft (w).withSizeKeepingCentre (metrics::knobWidth, r.getHeight()));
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
    potards.push_back (potard ("Volume", "Volume du layer, du silence à +12 dB. Double-clic : 0 dB.", " dB"));
    potards.push_back (potard ("Pan", "Place dans la stéréo. Au centre : rien ne change.", " %"));
    potards.push_back (potard ("Pitch", "Hauteur en demi-tons (les centièmes au clavier : tapez 0.25). Double-clic : 0.", " st"));
    potards.push_back (potard ("Filtre", "Un seul potard : à gauche il assourdit (passe-bas), à droite il affine (passe-haut). "
                                         "Au centre : parfaitement transparent."));
    potards.push_back (potard ("Saturation", "Chaleur puis grain.", " %"));
    if (synth)
    {
        potards.push_back (potard ("Harmoniques", "Ajoute les harmoniques du sinus (détail dans Détails).", " %"));
        potards.push_back (potard ("Phase", "Phase de départ du sinus, 0 à 360°. Fixée au point choisi (onglet Pitch, bouton Phase ici)."));
    }
    else
        potards.push_back (potard ("Fondu entrée", "Fondu au début du layer, 0 à 200 ms.", " ms"));
    potards.push_back (potard ("Fondu sortie", "Fondu à la fin du layer, 0 à 1000 ms.", " ms"));
    if (! synth)
        potards.push_back (potard ("Décalage", "Retarde le layer, en ms. Double-clic : 0.", " ms"));
    const char* ids[] { "vol", "pan", "pitch", "filtre", "sat" };
    for (int i = 0; i < 5; ++i)
        potards[(size_t) i]->relier (s, pre + ids[i]);
    if (synth)
    {
        potards[5]->relier (s, "syn_harm");
        potards[6]->relier (s, "syn_phase");
        potards[7]->relier (s, pre + "fout");
    }
    else
    {
        potards[5]->relier (s, pre + "fin");
        potards[6]->relier (s, pre + "fout");
        potards[7]->relier (s, pre + "decal");
    }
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
    for (auto* sl : { &fin, &decal, &reso })
    {
        sl->setSliderStyle (juce::Slider::LinearHorizontal);
        sl->setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
        addAndMakeVisible (*sl);
    }
    fin.setTooltip (fr ("Fondu d'entrée de SYNTH, 0 à 200 ms."));
    decal.setTooltip (fr ("Décalage de SYNTH, en ms."));
    reso.setTooltip (fr ("Résonance du filtre de SYNTH."));
    finA = std::make_unique<SliderAtt> (s, "syn_fin", fin);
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
    const int w3 = (r.getWidth() - 40) / 3;
    const char* noms[] { "FONDU ENTRÉE", "DÉCALAGE", "RÉSONANCE" };
    for (int i = 0; i < 3; ++i)
        g.drawText (fr (noms[i]), juce::Rectangle<int> (r.getX() + 40 + i * w3, y, w3, 14), juce::Justification::centredLeft);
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
    const int w3 = r.getWidth() / 3;
    fin.setBounds (r.getX(), y, w3 - 8, 24);
    decal.setBounds (r.getX() + w3, y, w3 - 8, 24);
    reso.setBounds (r.getX() + 2 * w3, y, w3 - 8, 24);
}

//==============================================================================
namespace
{
const char* nomsModules[] { "Transient", "EQ", "Saturation", "Compresseur", "Reverb", "Clipper", "Sortie" };
const char* prefixesModules[] { "mst_tr_", "mst_eq_", "mst_sat_", "mst_cmp_", "mst_rev_", "mst_clp_", "" };
} // namespace

PageMaster::PageMaster (Contexte& c) : ctx (c)
{
    for (int i = 0; i < 7; ++i)
    {
        choix[i].setButtonText (nomsModules[i]);
        choix[i].setRadioGroupId (41);
        choix[i].setClickingTogglesState (true);
        choix[i].setTooltip (fr ("Chaîne master, dans l'ordre : transient, EQ, saturation, compresseur, reverb, clipper, "
                                 "puis volume de sortie et limiteur de sécurité. Un point : module allumé."));
        choix[i].onClick = [this, i] {
            if (choix[i].getToggleState())
                choisirModule (i);
        };
        addAndMakeVisible (choix[i]);
    }
    addAndMakeVisible (allume.bouton);
    mode.setTooltip (fr ("Caractère du module."));
    addChildComponent (mode);
    choix[0].setToggleState (true, juce::dontSendNotification);
    choisirModule (0);
}

void PageMaster::choisirModule (int m)
{
    module = m;
    auto& s = ctx.m.apvts;
    for (auto& p : potards)
        removeChildComponent (&p->knob);
    potards.clear();
    modeAtt.reset();
    mode.clear (juce::dontSendNotification);
    mode.setVisible (false);
    allume.bouton.setVisible (m < 6);
    if (m < 6)
        allume.relier (s, juce::String (prefixesModules[m]) + "on");

    auto ajouter = [&] (const char* id, const char* nom, const char* aide, const char* suf = "") {
        potards.push_back (potard (nom, aide, suf));
        potards.back()->relier (s, id);
    };
    switch (m)
    {
        case 0:
            ajouter ("mst_tr_att", "Attaque", "Plus ou moins de claquant au début du coup.", " %");
            ajouter ("mst_tr_sus", "Sustain", "Plus ou moins de queue.", " %");
            break;
        case 1:
            ajouter ("mst_eq_lc", "Coupe-bas", "Retire le grave sous cette fréquence.", " Hz");
            ajouter ("mst_eq_b1f", "Grave Hz", "Fréquence de la bande grave.", " Hz");
            ajouter ("mst_eq_b1g", "Grave dB", "Monte ou baisse la bande grave.", " dB");
            ajouter ("mst_eq_b2f", "Aigu Hz", "Fréquence de la bande aiguë.", " Hz");
            ajouter ("mst_eq_b2g", "Aigu dB", "Monte ou baisse la bande aiguë.", " dB");
            ajouter ("mst_eq_hc", "Coupe-haut", "Retire l'aigu au-dessus de cette fréquence.", " Hz");
            break;
        case 2:
            mode.addItemList ({ "Doux", "Lampe", "Diode", "Fuzz", "Repli" }, 1);
            modeAtt = std::make_unique<ComboAtt> (s, "mst_sat_mode", mode);
            mode.setVisible (true);
            ajouter ("mst_sat_drive", "Drive", "Quantité de saturation.", " %");
            ajouter ("mst_sat_tone", "Ton", "Couleur de la saturation.", " %");
            ajouter ("mst_sat_mix", "Mix", "Mélange avec le son d'origine.", " %");
            break;
        case 3:
            mode.addItemList ({ "Opto", "VCA", "FET" }, 1);
            modeAtt = std::make_unique<ComboAtt> (s, "mst_cmp_mode", mode);
            mode.setVisible (true);
            ajouter ("mst_cmp_seuil", "Seuil", "Niveau à partir duquel il compresse.", " dB");
            ajouter ("mst_cmp_ratio", "Ratio", "Force de la compression.");
            ajouter ("mst_cmp_att", "Attaque", "Vitesse de réaction (laisser passer le claquant : plus lent).", " %");
            ajouter ("mst_cmp_rel", "Release", "Vitesse de relâchement.", " %");
            ajouter ("mst_cmp_gain", "Gain", "Rattrape le niveau perdu.", " dB");
            ajouter ("mst_cmp_mix", "Mix", "Compression parallèle : mélange avec le son d'origine.", " %");
            break;
        case 4:
            ajouter ("mst_rev_decay", "Decay", "Durée de la reverb (2,5 s au plus : une pièce, pas une cathédrale).", " s");
            ajouter ("mst_rev_size", "Taille", "Taille de la pièce.", " %");
            ajouter ("mst_rev_mix", "Mix", "Quantité de reverb.", " %");
            ajouter ("mst_rev_damp", "Amorti", "Les aigus de la reverb s'éteignent au-dessus de cette fréquence.", " Hz");
            ajouter ("mst_rev_pre", "Pré-délai", "Temps avant la reverb.", " ms");
            break;
        case 5:
            ajouter ("mst_clp_in", "Entrée", "Pousse le son dans le clipper.", " dB");
            ajouter ("mst_clp_plaf", "Plafond", "Niveau maximal en sortie du clipper.", " dB");
            ajouter ("mst_clp_douc", "Douceur", "0 : coupe net. 100 : arrondi.", " %");
            break;
        default:
            ajouter ("mst_out", "Sortie", "Volume de sortie, après tout le reste. Un limiteur de sécurité garde la crête sous -0,3 dBFS.", " dB");
            break;
    }
    for (auto& p : potards)
    {
        addAndMakeVisible (p->knob);
        p->knob.sendLookAndFeelChange(); // boite de valeur refaite avec l'habillage Droz (sinon : cadre blanc)
    }
    resized();
    repaint();
}

void PageMaster::majEtat()
{
    for (int i = 0; i < 6; ++i)
    {
        const bool on = ctx.m.param (juce::String (prefixesModules[i]) + "on") > 0.5f;
        choix[i].setButtonText (juce::String (nomsModules[i]) + (on ? fr (" ·") : juce::String()));
    }
    repaint();
}

void PageMaster::paint (juce::Graphics& g)
{
    if (module == 6)
    {
        const float red = ctx.m.hote().reductionLimiteur();
        g.setColour (red > 0.1f ? colours::accent : colours::dim);
        g.setFont (body (12.0f));
        g.drawText (fr ("Limiteur de sécurité : ") + (red > 0.1f ? "-" + juce::String (red, 1) + " dB" : fr ("au repos")),
                    getLocalBounds().withTrimmedTop (metrics::row + 4).removeFromRight (getWidth() / 2), juce::Justification::centredLeft);
    }
}

void PageMaster::resized()
{
    auto r = getLocalBounds();
    auto haut = r.removeFromTop (metrics::row);
    for (int i = 0; i < 7; ++i)
    {
        choix[i].setBounds (haut.removeFromLeft (i == 3 ? 112 : 92));
        haut.removeFromLeft (4);
    }
    haut.removeFromLeft (12);
    allume.bouton.setBounds (haut.removeFromLeft (76));
    haut.removeFromLeft (6);
    mode.setBounds (haut.removeFromLeft (110));
    r.removeFromTop (4);
    if (module == 6)
        r = r.removeFromLeft (r.getWidth() / 2);
    placerPotards (potards, r);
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
        choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc) {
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
