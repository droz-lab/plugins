#include "PluginEditor.h"

namespace ui = droz::ui;
using namespace riff;
using textes::u;

namespace
{
constexpr int yOnglets = 56, yMini = 96, xMini = 98, lMini = 1164, hMini = 28;
}

Contenu::Contenu (PluginProcessor& p)
    : ctx { p, {}, false, 0, {}, {}, {} }, proc (p), preset (presetsComplets (p), [&p] { return p.affiches.preset; }, u ("Choisir un preset")), barre (ctx), fenetre (ctx)
{
    look.curseursPoint = look.potardsCorps = true;
    setLookAndFeel (&look);
    ctx.changer = [this] { suivre (true); };
    ctx.ouvrirCourbes = [this] { montrerPage (oCourbes); };
    ctx.detail = [this] (int param, juce::Component& c) { fenetre.ouvrir (param, c); };
    proc.lireVue (ctx.vue);

    static const char* noms[] = { "Motifs", "Son 1", "Son 2", "Effets", "Courbes", "Évolution", "Live" };
    static const char* bulles[] = { "Les deux séquences, et comment elles sont écrites.", "Le son de la séquence 1.", "Le son de la séquence 2.", "Les effets des deux sons.",
                                    "Dessiner les courbes en grand.", "Ce qui change tout seul, et ce qui a déjà changé.", "Mémoires, pads, macros et gestes à jouer." };
    static constexpr int l[] = { 86, 76, 76, 82, 94, 106, 70 };
    int x = 18;
    for (int i = 0; i < nbOnglets; ++i)
    {
        auto& o = onglets[(size_t) i];
        o.setButtonText (u (noms[i]));
        o.setTooltip (u (bulles[i]));
        o.setWantsKeyboardFocus (false);
        o.onClick = [this, i] { montrerPage (i); };
        o.setBounds (x, yOnglets, l[i], 32);
        x += l[i] + 5;
        addAndMakeVisible (o);
    }
    preset.setBounds (x + 15, yOnglets, 1082 - x - 15, 32);
    addAndMakeVisible (preset);
    drop.setBounds (1092, yOnglets, 170, 32);
    drop.setTooltip (u ("À la prochaine mesure : la boucle se resserre, le filtre s'ouvre, un court silence, puis l'arrivée. Un second appui annule."));
    drop.onClick = [this] { proc.drop(); };
    addAndMakeVisible (drop);
    voyant.setBounds (196, 12, 34, 20);
    addAndMakeVisible (voyant);
    ecouter.setButtonText (u ("Écouter"));
    ecouter.setTooltip (u ("Joue le riff quand Bitwig est arrêté."));
    ecouter.onClick = [this] { proc.ecoute = ! proc.ecoute.load(); };
    ecouter.setBounds (largeur - 170, 10, 88, 24);
    annuler.setBounds (largeur - 240, 10, 28, 24);
    annuler.setTooltip ("Annuler (Ctrl Z)");
    annuler.onClick = [this] { proc.annuler(); };
    retablir.setBounds (largeur - 208, 10, 28, 24);
    retablir.setTooltip (u ("Rétablir (Ctrl Y)"));
    retablir.onClick = [this] { proc.retablir(); };
    for (auto* b : std::initializer_list<juce::Component*> { &drop, &ecouter, &annuler, &retablir })
    {
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (b);
    }
    for (int s = 0; s < 2; ++s)
    {
        sequences[(size_t) s] = std::make_unique<BoutonSequence> (p, s);
        sequences[(size_t) s]->setBounds (18, yMini + s * (hMini + 4), 74, hMini);
        addChildComponent (*sequences[(size_t) s]);
    }
    pages[oMotifs] = std::make_unique<PageMotifs> (ctx);
    pages[oSon1] = std::make_unique<PageSon> (ctx, 0);
    pages[oSon2] = std::make_unique<PageSon> (ctx, 1);
    pages[oEffets] = std::make_unique<PageEffets> (ctx);
    pages[oCourbes] = std::make_unique<PageCourbes> (ctx);
    pages[oEvolution] = std::make_unique<PageEvolution> (ctx);
    pages[oLive] = std::make_unique<PageLive> (ctx);
    for (auto& q : pages)
    {
        addChildComponent (*q);
        q->setBounds (0, 0, largeur, hauteur);
    }
    barre.setBounds (18, 744, 1244, 48);
    cpu.setBounds (largeur - ui::metrics::margin - 6 - 76, hauteur - ui::metrics::footer, 76, ui::metrics::footer);
    addAndMakeVisible (cpu);
    addChildComponent (barre);
    addChildComponent (fenetre);
    setWantsKeyboardFocus (true);
    setSize (largeur, hauteur);
    montrerPage (oMotifs);
    startTimerHz (30);
}
Contenu::~Contenu()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Contenu::montrerPage (int p)
{
    page = juce::jlimit (0, (int) nbOnglets - 1, p);
    ctx.assigne = false;
    fenetre.fermer();
    for (int i = 0; i < nbOnglets; ++i)
    {
        onglets[(size_t) i].setToggleState (i == page, juce::dontSendNotification);
        pages[(size_t) i]->setVisible (i == page);
    }
    barre.setVisible (page == oSon1 || page == oSon2 || page == oEffets);
    drop.setVisible (page != oLive);
    for (auto& s : sequences)
        s->setVisible (page != oMotifs);
    suivre (true);
    repaint();
}

void Contenu::suivre (bool neuf)
{
    if (proc.lireVue (ctx.vue))
        neuf = true;
    pages[(size_t) page]->suivre (neuf);
    if (barre.isVisible())
        barre.suivre (neuf);
    fenetre.suivre (neuf);
    preset.suivre();
    const std::array<int, 5> v { proc.toniqueVue.load(), proc.modeVu.load(), proc.relie.load(), proc.pasVu[0].load(), proc.pasVu[1].load() };
    if (v != vu || neuf)
    {
        if (neuf || v[0] != vu[0] || v[1] != vu[1] || v[2] != vu[2])
            repaint();
        else if (page != oMotifs)
            repaint (xMini, yMini, lMini, 2 * hMini + 4);
        vu = v;
    }
    if (const auto t = juce::Time::getMillisecondCounter(); neuf || t - lu > 250) // quatre fois par seconde, sinon le chiffre ne se lit pas
    {
        lu = t;
        cpu.montrer (juce::roundToInt (100 * proc.chargeActuelle()));
    }
    voyant.setRelie (proc.relie.load());
    annuler.setEnabled (proc.peutAnnuler());
    retablir.setEnabled (proc.peutRetablir());
    ecouter.setToggleState (proc.ecoute.load(), juce::dontSendNotification);
    drop.setEtat ((ui::BoutonDrop::Phase) proc.phaseDropVue(), proc.avancementDrop.load());
}

void Contenu::paint (juce::Graphics& g)
{
    auto zone = ui::drawHeader (g, getLocalBounds(), "Riff", JucePlugin_VersionString);
    static const char* aide[] = {
        "Touches 1 à 4 : les outils.  Ctrl C, Ctrl V, Ctrl A, Suppr et les flèches : la sélection.  Clic droit : noyau, accent, glissé.",
        "Point de couleur : une courbe fait bouger ce potard.  Clic droit : le relier.  Cadenas : le dé n'y touche pas.",
        "Point de couleur : une courbe fait bouger ce potard.  Clic droit : le relier.  Cadenas : le dé n'y touche pas.",
        "Glisse les points des dessins.  Clic droit sur une ligne : écrire la valeur. Sur une ligne ou un potard : le relier à une courbe.  Un effet éteint ne coûte rien.",
        "Glisser un point ou la ligne.  Double-clic : ajouter ou enlever un point.  Suppr : supprimer la courbe choisie.",
        "Chaque changement est écrit en clair.  Le noyau reste protégé tant qu'il n'est pas coché.",
        "Clic sur une mémoire : la rappeler.  Maj + clic : enregistrer dedans.",
    };
    ui::drawFooter (g, zone, u (aide[page]));
    g.setColour (ui::colours::dim);
    g.setFont (ui::body (13.5f));
    g.drawText ((proc.relie.load() ? u ("Cosmogony : ") : juce::String()) + table()[gTonalite].choix[juce::jlimit (0, 11, proc.toniqueVue.load())] + " " + table()[gMode].choix[juce::jlimit (0, 7, proc.modeVu.load())].toLowerCase(),
                largeur - 510, 10, 256, 24, juce::Justification::centredRight);
    if (page == oMotifs)
        return;
    int pas = 32;
    for (int i = 0; i < ctx.vue.riff.nb; ++i)
        pas = juce::jmax (pas, ctx.vue.riff.v[(size_t) i].len);
    for (int s = 0; s < 2; ++s)
    {
        const juce::Rectangle<float> r ((float) xMini, (float) (yMini + s * (hMini + 4)), (float) lMini, (float) hMini);
        g.setColour (ui::colours::panel);
        g.fillRoundedRectangle (r, ui::metrics::corner);
        for (int q = 4; q < pas; q += 4)
        {
            g.setColour (ui::colours::line.withAlpha (q % 16 == 0 ? 0.9f : 0.35f));
            g.fillRect (r.getX() + r.getWidth() * (float) q / (float) pas, r.getY(), 1.0f, r.getHeight());
        }
        if (s >= ctx.vue.riff.nb)
            continue;
        const auto& w = ctx.vue.riff.v[(size_t) s];
        dessinerMini (g, r, w, pas, proc.valeur (parSon (s, sOn)) > 0.5f ? 1.0f : 0.3f);
        if (const int q = proc.pasVu[(size_t) s].load(); q >= 0)
        {
            g.setColour (ui::colours::text.withAlpha (0.8f));
            g.fillRect (r.getX() + r.getWidth() * (float) q / (float) pas, r.getY(), 2.0f, r.getHeight());
        }
    }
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
        default: return pages[(size_t) page]->touche (k);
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
