#include "PluginEditor.h"

namespace colours = droz::ui::colours;
namespace metrics = droz::ui::metrics;

namespace
{
juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

constexpr int W = PluginProcessor::baseWidth, H = PluginProcessor::baseHeight;
constexpr int gaucheX = 16, gaucheW = 760;
constexpr int droiteX = 792, droiteW = 312;
const juce::Rectangle<int> zoneSequence { gaucheX, 92, gaucheW, 82 };
const juce::Rectangle<int> zoneGrille { gaucheX, 210, gaucheW, 386 };
const juce::Rectangle<int> zoneMutation { droiteX, 92, droiteW, 186 };
const juce::Rectangle<int> zoneJeu { droiteX, 290, droiteW, 104 };
const juce::Rectangle<int> zoneSortie { droiteX, 406, droiteW, 190 };

/** Couleur du groupe d'une piste (un repere a cote du nom, jamais en fond). */
juce::Colour couleurGroupe (int v)
{
    return v < 4 ? colours::track (6) : (v < 8 ? colours::track (3) : colours::track (2));
}

void cadre (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& titre)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r.toFloat(), metrics::corner);
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText (droz::ui::upper (titre), r.reduced (12, 8).removeFromTop (14), juce::Justification::centredLeft, false);
}
} // namespace

//==============================================================================
juce::Rectangle<int> Grille::ligne (juce::Rectangle<int> zone, int v)
{
    const int groupe = v < 4 ? 0 : (v < 8 ? 1 : 2);
    const int y = zone.getY() + espaceGroupe + v * hauteurLigne + groupe * espaceGroupe;
    return { zone.getX(), y, zone.getWidth(), hauteurLigne };
}

void Grille::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    const auto r = processor.reglages();
    if (aCalculer || std::memcmp (&r, &vu, sizeof (dds::Reglages)) != 0)
    {
        dds::generer (r, a, b);
        kit = dds::kitDu (dds::styleDuRang (r.style));
        vu = r;
        aCalculer = false;
    }
    const auto cq = processor.calques();
    const bool joue = processor.hostPlaying.load();
    const int mj = processor.mesureJouee.load(), pj = processor.pasJoue.load();
    const int bar = (suivre && joue && mj >= 0) ? mj : mesureAffichee;
    const bool memeMesure = joue && mj >= 0 && (mj % 4) == (bar % 4);

    const auto zone = area.toNearestInt();
    static const char* groupes[] = { "Kick et snare", "Hats", "Percussions" };
    g.setFont (droz::ui::caps (8.0f));
    g.setColour (colours::dim);
    for (int k = 0; k < 3; ++k)
    {
        const auto l = ligne (zone, k * 4);
        g.drawText (droz::ui::upper (fr (groupes[k])), l.getX() + 10, l.getY() - espaceGroupe, 200, espaceGroupe, juce::Justification::centredLeft);
    }

    const int x0 = zone.getX() + largeurNoms, largeur = zone.getRight() - 8 - x0;
    const float pasW = (largeur - 3 * 6.0f) / 16.0f;
    const bool fillsOn = processor.apvts.getRawParameterValue ("fills")->load() > 0.5f;
    for (int v = 0; v < dds::nbPistes; ++v)
    {
        const auto l = ligne (zone, v);
        const bool muet = processor.piste_muette (v);
        g.setColour (couleurGroupe (v).withAlpha (muet ? 0.35f : 1.0f));
        g.fillRect (l.getX() + 8, l.getY() + 6, 3, l.getHeight() - 12);
        g.setColour (muet ? colours::dim : colours::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (ddsui::nomPiste (kit, v), l.getX() + 16, l.getY(), largeurNoms - 50, l.getHeight(), juce::Justification::centredLeft, true);

        for (int s = 0; s < 16; ++s)
        {
            const float x = x0 + s * pasW + (s / 4) * 6.0f;
            const juce::Rectangle<float> c (x + 1.0f, l.getY() + 2.0f, pasW - 2.0f, l.getHeight() - 4.0f);
            g.setColour (colours::background.withAlpha ((s / 4) % 2 == 0 ? 0.55f : 0.35f));
            g.fillRoundedRectangle (c, 2.0f);
            const auto cs = dds::caseJouee (r, kit, cq, a, b, bar, s, v, true, fillsOn);
            if (cs.x.on)
            {
                const juce::Colour col = cs.origine == dds::Origine::fill ? colours::track (4)
                                         : cs.origine == dds::Origine::variation ? colours::track (1)
                                                                                 : colours::text;
                const float h = juce::jmax (3.0f, c.getHeight() * cs.x.vel / 127.0f);
                auto barre = c.withTop (c.getBottom() - h).reduced (2.0f, 0.0f);
                g.setColour (col.withAlpha ((muet ? 0.3f : 1.0f) * (0.35f + 0.65f * cs.x.prob / 100.0f)));
                if (cs.x.roll > 1)
                {
                    const int n = cs.x.roll;
                    const float w = (barre.getWidth() - (n - 1) * 1.5f) / n;
                    for (int j = 0; j < n; ++j)
                        g.fillRect (barre.getX() + j * (w + 1.5f), barre.getY(), w, barre.getHeight());
                }
                else
                    g.fillRoundedRectangle (barre, 1.5f);
            }
            else if (cs.origine != dds::Origine::base)
            {
                // note coupee par un calque : un trait de la couleur du calque
                g.setColour ((cs.origine == dds::Origine::fill ? colours::track (4) : colours::track (1)).withAlpha (0.8f));
                g.drawLine (c.getX() + 3, c.getBottom() - 3, c.getRight() - 3, c.getY() + 3, 1.0f);
            }
            if (memeMesure && s == pj)
            {
                g.setColour (colours::accent);
                g.drawRoundedRectangle (c, 2.0f, 1.5f);
            }
        }
    }
}

//==============================================================================
Contenu::Contenu (PluginProcessor& p) : processor (p), grille (p)
{
    auto& apvts = processor.apvts;

    styleBox.addItemList (ddsui::nomsStyles(), 1);
    styleBox.setTooltip (fr ("Style : le groove est réécrit dans l'esprit du style (grooves complets, cellules, fills). Remet aussi le swing du style."));
    styleAttachment = std::make_unique<ComboAttachment> (apvts, "style", styleBox);
    styleBox.onChange = [this] {
        const int rang = styleBox.getSelectedItemIndex();
        if (rang >= 0)
            processor.choisirStyle (rang);
    };
    addAndMakeVisible (styleBox);

    formeBox.addItemList (ddsui::nomsFormes(), 1);
    formeBox.setTooltip (fr ("Forme du cycle de 4 mesures : A et B sont deux patterns frères."));
    formeAttachment = std::make_unique<ComboAttachment> (apvts, "forme", formeBox);
    addAndMakeVisible (formeBox);

    for (int i = 0; i < 4; ++i)
    {
        auto& vb = varBoutons[(size_t) i];
        vb.setButtonText ("Var");
        vb.setClickingTogglesState (true);
        vb.setTooltip (fr ("Variation sur cette mesure : quelques notes ajoutées, retirées ou roulées (nouvelles à chaque cycle)."));
        varAttachments[(size_t) i] = std::make_unique<ButtonAttachment> (apvts, "var_" + juce::String (i + 1), vb);
        addAndMakeVisible (vb);
        auto& fb = fillBoutons[(size_t) i];
        fb.setButtonText ("Fill");
        fb.setClickingTogglesState (true);
        fb.setTooltip (fr ("Fill à la fin de cette mesure : un nouveau break à chaque passage."));
        fillAttachments[(size_t) i] = std::make_unique<ButtonAttachment> (apvts, "fill_" + juce::String (i + 1), fb);
        addAndMakeVisible (fb);
    }

    suivre.setButtonText ("Suivre");
    suivre.setToggleState (true, juce::dontSendNotification);
    suivre.setTooltip (fr ("Visualisation : pendant la lecture, la grille montre la mesure qui joue, avec ses variations et ses fills."));
    suivre.onClick = [this] { grille.suivre = suivre.getToggleState(); };
    addAndMakeVisible (suivre);

    addAndMakeVisible (grille);
    for (int v = 0; v < dds::nbPistes; ++v)
    {
        auto& m = muets[(size_t) v];
        m.setButtonText ("M");
        m.setClickingTogglesState (true);
        m.setTooltip (fr ("Couper cette piste (rien n'est envoyé en MIDI)."));
        muetAttachments[(size_t) v] = std::make_unique<ButtonAttachment> (apvts, "muet_" + juce::String (v + 1), m);
        addAndMakeVisible (m);
    }

    for (int i = 0; i < 5; ++i)
    {
        auto& d = doses[(size_t) i];
        d.setButtonText (juce::String (i + 1));
        d.setTooltip (fr ("Dose de mutation : 1 = quelques pistes changent à peine, 5 = tout est recréé."));
        d.onClick = [this, i] { choisirValeur ("dose", i + 1); };
        addAndMakeVisible (d);
        auto& t = intensites[(size_t) i];
        t.setButtonText (juce::String (i + 1));
        t.setTooltip (fr ("Intensité visée : 1 = nu, 5 = sommet. Le groove est choisi parmi ceux de ce niveau."));
        t.onClick = [this, i] { choisirValeur ("intensite", i + 1); };
        addAndMakeVisible (t);
    }
    muterBouton.setButtonText ("Muter");
    muterBouton.setTooltip (fr ("Muter : selon la dose, quelques pistes changent de cellules, ou tout le groove est retiré."));
    muterBouton.onClick = [this] { processor.muter(); };
    addAndMakeVisible (muterBouton);

    struct DefPotard
    {
        const char* id;
        const char* nom;
        const char* aide;
        const char* suffixe;
    };
    static const DefPotard defs[8] = {
        { "densite", "Densité", "Densité : les coups doux tombent d'abord ; au maximum les hats se remplissent.", " %" },
        { "complexite", "Complexité", "Complexité : rolls, décalages, anticipations du kick, ghosts. Au minimum : vraiment simple.", " %" },
        { "symetrie", "Symétrie", "Symétrie : la seconde moitié de la mesure rejoue la première (haut) ou s'en écarte (bas).", " %" },
        { "energie", "Énergie", "Énergie : vélocités, open hats, accents. Au minimum, plus d'open hat.", " %" },
        { "variation", "Variation", "Variation : dose d'ornements dans les mesures « Var », et des coups probables.", " %" },
        { "swing", "Swing", "Swing des doubles croches paires (50 % = droit).", " %" },
        { "humain", "Humain", "Humain : léger retard aléatoire et toucher propre au style.", " ms" },
        { "volume_ecoute", "Écoute", "Volume du son d'écoute (batterie d'esquisse, à allumer à droite).", " dB" },
    };
    for (int i = 0; i < 8; ++i)
    {
        auto& pt = potards[(size_t) i];
        pt.knob = std::make_unique<droz::ui::Knob> (fr (defs[i].nom), fr (defs[i].aide) + fr (" Double-clic : valeur par défaut."), fr (defs[i].suffixe));
        pt.attachment = std::make_unique<SliderAttachment> (apvts, defs[i].id, pt.knob->slider);
        if (auto* param = apvts.getParameter (defs[i].id))
            pt.knob->slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        addAndMakeVisible (*pt.knob);
    }

    fills.setButtonText ("Fills");
    fills.setTooltip (fr ("Fills allumés : un break à la fin des mesures marquées « Fill »."));
    fillsAttachment = std::make_unique<ButtonAttachment> (apvts, "fills", fills);
    addAndMakeVisible (fills);
    longueurFill.addItemList ({ "1 temps", fr ("½ mesure"), "Mesure" }, 1);
    longueurFill.setTooltip (fr ("Longueur du fill, à la fin de la mesure."));
    longueurAttachment = std::make_unique<ComboAttachment> (apvts, "longueur_fill", longueurFill);
    addAndMakeVisible (longueurFill);

    canal.setTooltip (fr ("Canal MIDI de sortie (10 = batterie General MIDI). Double-clic : 10."));
    canalAttachment = std::make_unique<SliderAttachment> (apvts, "canal", canal);
    canal.setDoubleClickReturnValue (true, 10.0);
    addAndMakeVisible (canal);
    ecoute.setButtonText (fr ("Écoute"));
    ecoute.setTooltip (fr ("Écoute : une batterie d'esquisse joue le groove, pour l'entendre sans drum rack."));
    ecouteAttachment = std::make_unique<ButtonAttachment> (apvts, "ecoute", ecoute);
    addAndMakeVisible (ecoute);

    tailleBox.addItemList ({ "75 %", "100 %", "125 %", "150 %" }, 1);
    tailleBox.setTooltip (fr ("Taille de la fenêtre (on peut aussi tirer le coin)."));
    tailleBox.setText ("Taille", juce::dontSendNotification);
    tailleBox.onChange = [this] {
        static constexpr int P[] = { 75, 100, 125, 150 };
        const int i = tailleBox.getSelectedItemIndex();
        if (i >= 0 && changerTaille)
            changerTaille (P[i]);
    };
    addAndMakeVisible (tailleBox);

    // Apres avoir ajoute les controles : ils reprennent l'habillage.
    setLookAndFeel (&look);
    majBoutons();
    setSize (W, H); // en dernier : resized() a besoin de tous les controles
    startTimerHz (15);
}

Contenu::~Contenu()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Contenu::choisirValeur (const char* id, int valeur)
{
    if (auto* p = processor.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (static_cast<float> (valeur)));
        p->endChangeGesture();
    }
    majBoutons();
}

void Contenu::majBoutons()
{
    const int dose = static_cast<int> (processor.apvts.getRawParameterValue ("dose")->load());
    const int inten = static_cast<int> (processor.apvts.getRawParameterValue ("intensite")->load());
    for (int i = 0; i < 5; ++i)
    {
        doses[(size_t) i].setToggleState (i < dose, juce::dontSendNotification);
        intensites[(size_t) i].setToggleState (i + 1 == inten, juce::dontSendNotification);
    }
}

void Contenu::timerCallback()
{
    majBoutons();
    const int mj = processor.mesureJouee.load();
    if (mj != derniereMesure)
    {
        derniereMesure = mj;
        repaint (zoneSequence);
        repaint (getLocalBounds().removeFromBottom (metrics::footer));
    }
}

juce::Rectangle<int> Contenu::caseMesure (int i) const
{
    const int w = (zoneSequence.getWidth() - 24 - 3 * 8) / 4;
    return { zoneSequence.getX() + 12 + i * (w + 8), zoneSequence.getY() + 36, w, 36 };
}

void Contenu::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < 4; ++i)
        if (caseMesure (i).withTrimmedRight (100).contains (e.getPosition()))
        {
            grille.mesureAffichee = i;
            grille.suivre = false;
            suivre.setToggleState (false, juce::dontSendNotification);
            repaint (zoneSequence);
        }
}

void Contenu::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    auto name = juce::String::fromUTF8 ("Droz Drum Sequencer").substring (5);
    droz::ui::drawHeader (g, getLocalBounds(), name, JucePlugin_VersionString);

    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("STYLE", gaucheX, 56, 60, 24, juce::Justification::centredLeft);
    const double bpm = processor.hostBpm.load();
    g.setFont (droz::ui::body (13.0f));
    g.drawText (bpm > 1.0 ? fr ("Tempo du DAW : ") + juce::String (bpm, 1) + " BPM" : fr ("Tempo : celui du DAW"), 360, 56, 260, 24,
                juce::Justification::centredLeft);

    // Sequence : la forme et les 4 mesures du cycle
    cadre (g, zoneSequence, fr ("Séquence"));
    const int forme = static_cast<int> (processor.apvts.getRawParameterValue ("forme")->load());
    const int mj = processor.mesureJouee.load();
    const bool joue = processor.hostPlaying.load() && mj >= 0;
    const int vue = (grille.suivre && joue) ? mj % 4 : grille.mesureAffichee;
    for (int i = 0; i < 4; ++i)
    {
        const auto c = caseMesure (i).toFloat();
        g.setColour (i == vue ? colours::line : colours::background);
        g.fillRoundedRectangle (c, metrics::corner);
        g.setColour (i == vue ? colours::text : colours::line);
        g.drawRoundedRectangle (c.reduced (0.5f), metrics::corner, 1.0f);
        if (joue && mj % 4 == i)
        {
            g.setColour (colours::accent);
            g.fillRect (c.withTop (c.getBottom() - 3.0f).reduced (2.0f, 0.0f));
        }
        g.setColour (i == vue ? colours::text : colours::dim);
        g.setFont (droz::ui::caps (14.0f));
        g.drawText (juce::String::charToString (dds::partieDe (forme, i)), c.withTrimmedLeft (12).toNearestInt(), juce::Justification::centredLeft);
    }

    // legende de la grille
    {
        int x = gaucheX + 4;
        const int y = zoneGrille.getY() - 30;
        g.setFont (droz::ui::body (11.0f));
        for (const auto& [col, txt] : { std::pair<juce::Colour, const char*> { colours::text, "groove" }, { colours::track (1), "variation" }, { colours::track (4), "fill" } })
        {
            g.setColour (col);
            g.fillRoundedRectangle ((float) x, (float) y + 8, 10.0f, 8.0f, 1.5f);
            g.setColour (colours::dim);
            g.drawText (fr (txt), x + 14, y, 70, metrics::row, juce::Justification::centredLeft);
            x += 90;
        }
        g.drawText (fr ("hauteur = vélocité · opacité = probabilité · barres = roll"), x, y, 360, metrics::row, juce::Justification::centredLeft);
    }
    cadre (g, zoneMutation, "Mutation");
    g.setColour (colours::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("DOSE", zoneMutation.getX() + 12, zoneMutation.getY() + 28, 200, 14, juce::Justification::centredLeft);
    g.drawText (droz::ui::upper (fr ("Vers l'intensité")), zoneMutation.getX() + 12, zoneMutation.getY() + 78, 200, 14, juce::Justification::centredLeft);
    cadre (g, zoneJeu, "Jeu");
    cadre (g, zoneSortie, "Sortie MIDI");
    g.setColour (colours::dim);
    g.setFont (droz::ui::body (11.0f));
    g.drawFittedText (fr ("Chaque piste sort sur sa note (kick 36, snare 38, charley 42...). Ableton : sur la piste du drum rack, "
                          "MIDI From = cette piste, puis choisir « Droz Drum Sequencer » dans la seconde liste (pas Post FX)."),
                      zoneSortie.getX() + 12, zoneSortie.getY() + 96, zoneSortie.getWidth() - 24, 66, juce::Justification::topLeft, 5);

    const int graine = static_cast<int> (processor.apvts.getRawParameterValue ("graine")->load());
    juce::String pied = ddsui::nomsStyles()[static_cast<int> (processor.apvts.getRawParameterValue ("style")->load())]
                        + fr (" · ") + dds::formeTexte (forme) + fr (" · graine ") + juce::String (graine);
    pied << (joue ? fr (" · mesure ") + juce::String (mj % 4 + 1) + fr (" du cycle") : fr (" · à l'arrêt (le DAW lance la lecture)"));
    droz::ui::drawFooter (g, getLocalBounds(), pied + fr ("   ·   Zomban & Opus"));
}

void Contenu::resized()
{
    styleBox.setBounds (gaucheX + 48, 56, 280, metrics::row);
    tailleBox.setBounds (W - 16 - 96, 56, 96, metrics::row);

    formeBox.setBounds (zoneSequence.getX() + 100, zoneSequence.getY() + 6, 92, metrics::row);
    for (int i = 0; i < 4; ++i)
    {
        const auto c = caseMesure (i);
        fillBoutons[(size_t) i].setBounds (c.getRight() - 6 - 44, c.getY() + 7, 44, 22);
        varBoutons[(size_t) i].setBounds (c.getRight() - 6 - 44 - 4 - 44, c.getY() + 7, 44, 22);
    }
    suivre.setBounds (gaucheX + gaucheW - 100, zoneGrille.getY() - 30, 100, metrics::row);

    grille.setBounds (zoneGrille);
    for (int v = 0; v < dds::nbPistes; ++v)
    {
        const auto l = Grille::ligne ({ 0, 0, zoneGrille.getWidth(), zoneGrille.getHeight() }, v);
        muets[(size_t) v].setBounds (zoneGrille.getX() + Grille::largeurNoms - 32, zoneGrille.getY() + l.getY() + 4, 24, l.getHeight() - 8);
    }

    const int ky = zoneGrille.getBottom() + 12;
    for (int i = 0; i < 8; ++i)
        potards[(size_t) i].knob->setBounds (gaucheX + i * (metrics::knobWidth + 12), ky, metrics::knobWidth, metrics::knobHeight);

    const int bx = zoneMutation.getX() + 12, bw = (zoneMutation.getWidth() - 24 - 4 * 6) / 5;
    for (int i = 0; i < 5; ++i)
    {
        doses[(size_t) i].setBounds (bx + i * (bw + 6), zoneMutation.getY() + 46, bw, metrics::row);
        intensites[(size_t) i].setBounds (bx + i * (bw + 6), zoneMutation.getY() + 96, bw, metrics::row);
    }
    muterBouton.setBounds (bx, zoneMutation.getY() + 136, zoneMutation.getWidth() - 24, 36);

    fills.setBounds (zoneJeu.getX() + 12, zoneJeu.getY() + 30, 120, metrics::row);
    longueurFill.setBounds (zoneJeu.getX() + 12, zoneJeu.getY() + 64, zoneJeu.getWidth() - 24, metrics::row);

    canal.setBounds (zoneSortie.getX() + 12, zoneSortie.getY() + 30, zoneSortie.getWidth() - 24, metrics::row);
    ecoute.setBounds (zoneSortie.getX() + 12, zoneSortie.getY() + 62, 140, metrics::row);
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (&p), processor (p), contenu (p)
{
    addAndMakeVisible (contenu);
    contenu.changerTaille = [this] (int pourcent) { setSize (W * pourcent / 100, H * pourcent / 100); };

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (W / 2, H / 2, W * 2, H * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (static_cast<double> (W) / H);
    setSize (width, height);
    ready = true;
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    // Le contenu est dessine a sa taille de base et mis a l'echelle d'un bloc (ratio garde).
    const float s = juce::jmin (getWidth() / static_cast<float> (W), getHeight() / static_cast<float> (H));
    contenu.setTransform (juce::AffineTransform::scale (s));
}
