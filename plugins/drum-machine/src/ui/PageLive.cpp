#include "PageLive.h"

namespace ddm::ui
{
namespace
{
using droz::ui::metrics::corner;

constexpr const char* nomsButs[] = { "Densité", "Complexité", "Symétrie", "Énergie", "Variations", "Swing", "Humain", "Évolution", "Vie",
                                     "Filtre", "Disto", "Clipper", "Punch", "Grave", "Court", "Grain", "Loin", "Largeur", "Volume", "Pièce", "Retour délai",
                                     "Niveau", "Délai", "Reverb", "Clarté", "Longueur", "Hauteur" };
static_assert (std::size (nomsButs) == (size_t) live::nbButs);

juce::String texteCible (const live::Cible& c)
{
    auto t = fr (nomsButs[c.but]);
    if (c.but < live::finPiece || c.familles == live::tous)
        return t;
    if (c.familles == live::saufKick)
        return t + " sauf kick";
    static constexpr const char* f[] = { "kick", "snare", "hats", "cymbales", "percus" };
    juce::StringArray l;
    for (int i = 0; i < live::nbFamilles; ++i)
        if ((c.familles >> i & 1) != 0)
            l.add (f[i]);
    return t + " " + l.joinIntoString (", ");
}

juce::String aideMacro (const live::Macro& m)
{
    juce::StringArray l;
    for (const auto& c : m.cibles)
        if (c.but < live::nbButs)
            l.add (texteCible (c));
    return fr (m.aide) + fr ("\nElle bouge : ") + l.joinIntoString (", ") + fr (".\nDouble-clic : au neutre.");
}

void remplirMacros (juce::ComboBox& b, int premier)
{
    for (int i = 0; i < live::nbLive; ++i)
        b.addItem (fr (live::macros[i].nom), premier + i);
}

juce::String titre (const char* t) { return droz::ui::upper (fr (t)); }
} // namespace

//==============================================================================
void Cran::regler (const juce::String& nom, int largeurNom, const juce::StringArray& textes, std::function<int()> lire, std::function<void (int)> ecrire, juce::Colour couleur)
{
    libelle = nom;
    large = largeurNom;
    cases = textes;
    lit = std::move (lire);
    ecrit = std::move (ecrire);
    teinte = couleur;
}

void Cran::relier (juce::RangedAudioParameter* p, const juce::String& nom, int largeurNom, const juce::StringArray& textes, juce::Colour couleur)
{
    jassert (p != nullptr);
    const auto debut = p->getNormalisableRange().start;
    regler (nom, largeurNom, textes, [p, debut] { return juce::roundToInt (p->convertFrom0to1 (p->getValue()) - debut); },
            [p, debut] (int i) {
                p->beginChangeGesture();
                p->setValueNotifyingHost (p->convertTo0to1 (debut + (float) i));
                p->endChangeGesture();
            }, couleur);
}

void Cran::tic()
{
    if (const int v = lit ? lit() : -1; v != vu)
    {
        vu = v;
        repaint();
    }
}

juce::Rectangle<float> Cran::rCase (int i) const
{
    const float e = 3.0f, w = ((float) (getWidth() - large) + e) / (float) std::max (1, cases.size());
    return { (float) large + w * (float) i, 0.0f, w - e, (float) getHeight() };
}

void Cran::paint (juce::Graphics& g)
{
    if (large > 0)
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (libelle, 0, 0, large - 6, getHeight(), juce::Justification::centredLeft);
    }
    const auto souris = getMouseXYRelative().toFloat();
    for (int i = 0; i < cases.size(); ++i)
    {
        const auto r = rCase (i).reduced (0.5f);
        const bool oui = i == vu, sur = isMouseOver() && r.contains (souris);
        g.setColour (oui ? teinte : sur ? couleurs::line : couleurs::background);
        g.fillRoundedRectangle (r, corner);
        if (! oui)
        {
            g.setColour (couleurs::line);
            g.drawRoundedRectangle (r, corner, 1.0f);
        }
        g.setColour (oui ? couleurs::surAccent : couleurs::text);
        g.setFont (droz::ui::body (12.0f));
        g.drawFittedText (cases[i], r.toNearestInt().reduced (2, 0), juce::Justification::centred, 1, 0.8f);
    }
}

void Cran::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < cases.size(); ++i)
        if (rCase (i).contains (e.position) && ecrit && ! e.mods.isPopupMenu())
            ecrit (i);
    tic();
}

//==============================================================================
PageLive::Potard::Potard (PageLive& p) : page (p)
{
    remplirMacros (choix, 1);
    choix.setTooltip (fr ("La macro à cette place : choisis parmi les ") + juce::String (live::nbLive) + ".");
    choix.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (choix);
    addAndMakeVisible (bouton);
}

void PageLive::Potard::montrer (int m)
{
    if (m == macro)
        return;
    macro = m;
    lien = nullptr;
    choix.setSelectedId (m + 1, juce::dontSendNotification);
    bouton.setVisible (m >= 0);
    if (m >= 0)
    {
        lien = std::make_unique<AttacheSlider> (page.c.p.apvts, PluginProcessor::idLive (m), bouton);
        bouton.setDoubleClickReturnValue (true, 0.0);
        bouton.setTooltip (aideMacro (live::macros[m]));
    }
    repaint();
}

void PageLive::Potard::resized()
{
    choix.setBounds (6, 0, getWidth() - 12, 24);
    bouton.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    bouton.setBounds (0, 24, getWidth(), 98);
}

void PageLive::Potard::paint (juce::Graphics& g)
{
    if (macro < 0)
        return;
    int y = 124;
    for (const auto& q : live::macros[macro].cibles)
        if (q.but < live::nbButs && y + 14 <= getHeight())
        {
            const int w = getWidth();
            g.setColour (q.but < live::nbJeu ? couleurs::variation : couleurs::accent);
            g.fillEllipse (14.0f, (float) y + 4.5f, 5.0f, 5.0f);
            g.setColour (couleurs::dim);
            g.setFont (droz::ui::body (11.0f));
            g.drawText (texteCible (q), 24, y, w - 28, 14, juce::Justification::centredLeft, true);
            y += 15;
        }
    // Ce que le drop ou un fill y ajoute en ce moment
    const float voulue = (float) bouton.getValue() * 0.01f;
    if (std::abs (entendue - voulue) > 0.02f)
    {
        const float cx = (float) getWidth() * 0.5f, demi = 34.0f;
        g.setColour (couleurs::fill);
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (cx + demi * std::min (voulue, entendue), 121.0f, cx + demi * std::max (voulue, entendue), 123.0f));
    }
}

//==============================================================================
void PageLive::PadRolls::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (couleurs::background);
    g.fillRoundedRectangle (r, corner);
    g.setColour (couleurs::line.withAlpha (0.45f));
    for (int k = 1; k < 5; ++k)
        g.fillRect (r.getX() + r.getWidth() * 0.2f * (float) k, r.getY(), 1.0f, r.getHeight());
    g.fillRect (r.getX(), r.getCentreY(), r.getWidth(), 1.0f);
    g.setColour (tenu ? couleurs::fill : couleurs::line);
    g.drawRoundedRectangle (r, corner, 1.0f);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    const auto t = r.reduced (7.0f, 6.0f);
    g.drawText (fr ("↑ MONTE"), t, juce::Justification::topLeft);
    g.drawText (fr ("PLUS VITE →"), t, juce::Justification::bottomRight);
    if (tenu)
        droz::ui::dessinerPoint (g, { r.getX() + seq.padRollX.load() * r.getWidth(), r.getBottom() - seq.padRollY.load() * r.getHeight() }, couleurs::fill, 1.0f, true, 14.0f);
    else
    {
        g.setFont (droz::ui::body (12.0f));
        g.drawText (fr ("Tenir : le hat roule"), r, juce::Justification::centred);
    }
}

void PageLive::PadRolls::mouseDrag (const juce::MouseEvent& e)
{
    tenu = true;
    seq.padRollY.store (juce::jlimit (0.0f, 1.0f, 1.0f - e.position.y / (float) std::max (1, getHeight())));
    seq.padRollX.store (juce::jlimit (0.0f, 1.0f, e.position.x / (float) std::max (1, getWidth())));
    repaint();
}

void PageLive::PadRolls::lacher()
{
    if (std::exchange (tenu, false))
        seq.padRollX.store (-1.0f);
    repaint();
}

//==============================================================================
void PageLive::Tuile::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.75f);
    const auto teinte = couleurGroupe (page.c.m.r, page.c.m.r.pistes[(size_t) piste].groupe);
    g.setColour (muette ? couleurs::panel : couleurs::background);
    g.fillRoundedRectangle (r, corner);
    g.setColour (seule ? couleurs::text : muette ? couleurs::line : isMouseOver() ? teinte.brighter (0.4f) : teinte);
    g.drawRoundedRectangle (r, corner, seule ? 2.0f : 1.25f);
    g.setColour (muette ? couleurs::dim : couleurs::text);
    g.setFont (droz::ui::body (13.0f));
    const auto t = getLocalBounds().reduced (9, 7);
    g.drawFittedText (fr (droz::kit::info (page.c.m.r.pistes[(size_t) piste].son).nom), t.withHeight (18), juce::Justification::centredLeft, 1, 0.8f);
    if (muette || seule)
    {
        g.setFont (droz::ui::body (11.0f));
        g.drawText (fr (seule ? "seule" : "coupée"), t, juce::Justification::bottomLeft);
        return;
    }
    const auto b = t.toFloat().removeFromBottom (5.0f);
    g.setColour (couleurs::line);
    g.fillRoundedRectangle (b, 2.5f);
    if (niveau > 0.02f)
    {
        g.setColour (teinte);
        g.fillRoundedRectangle (b.withWidth (std::max (5.0f, b.getWidth() * niveau)), 2.5f);
    }
}

void PageLive::Tuile::mouseDown (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        page.startTimer (piste, 260);
}

void PageLive::Tuile::mouseUp (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;
    page.stopTimer (piste);
    if (std::exchange (seule, false))
        page.poser (page.c.p.parametre (piste, "solo"), 0.0f);
    else if (page.isShowing())
        page.poser (page.c.p.parametre (piste, "coupe"), page.c.p.parametre (piste, "coupe")->getValue() > 0.5f ? 0.0f : 1.0f);
    tic();
    repaint();
}

void PageLive::Tuile::tic()
{
    const float x = std::clamp (1.0f + droz::gainToDb (page.c.p.moteur.vues.cretes[(size_t) piste].load(), -48.0f) / 48.0f, 0.0f, 1.0f);
    const bool m = page.c.p.parametre (piste, "coupe")->getValue() > 0.5f;
    if (std::abs (x - niveau) > 0.015f || m != muette)
    {
        niveau = x;
        muette = m;
        repaint();
    }
}

//==============================================================================
PageLive::PageLive (Contexte& contexte) : Page (contexte), seq (*contexte.p.seq)
{
    auto& ds = seq.apvts;
    drop.setTooltip (fr ("Lance un drop : la montée part à la mesure suivante, puis l'impact. Un second appui annule."));
    drop.onClick = [this] { seq.demanderDrop(); };
    montee.relier (ds.getParameter ("drop_montee"), fr ("Montée"), 74, { "1", "2", "4", "8", "16", "32" });
    montee.setTooltip (fr ("Longueur de la montée, en mesures."));
    respiration.relier (ds.getParameter ("drop_respiration"), "Respiration", 74, { "0", fr ("½"), "1", "2", "mes." });
    respiration.setTooltip (fr ("Le trou juste avant l'impact : rien, un demi-temps, un temps, deux temps ou une mesure. Se change pendant la montée."));
    intensite.relier (ds.getParameter ("drop_intensite"), fr ("Intensité"), 74, { "1", "2", "3", "4", "5" }, couleurs::evolution);
    intensite.setTooltip (fr ("Intensité du drop : 1 très léger, 3 le plus pratique, 5 abusé."));
    rappel.regler (fr ("Rappeler"), 62, { "Tout", "Pattern", "Sons" }, [this] { return c.p.porteeMemoire.load(); }, [this] (int i) { c.p.porteeMemoire = i; });
    rappel.setTooltip (fr ("Ce que rappelle une mémoire : le pattern et les sons, ou l'un des deux. Chaque mémoire garde toujours les deux."));
    bascule.relier (ds.getParameter ("bascule"), fr ("Tombe à"), 58, { "Temps", "Mesure", "Cycle", "Cosmo" });
    bascule.setTooltip (fr ("Quand une mémoire rappelée entre : au temps, à la mesure, au cycle, ou comme le dit Cosmogony."));
    portee.regler ({}, 0, { "Tout", "Pattern", "Sons" }, [this] { return c.p.porteeVarier.load(); }, [this] (int i) { c.p.porteeVarier = i; }, couleurs::variation);
    portee.setTooltip (fr ("Ce que tire le dé : le pattern et les sons, ou l'un des deux."));

    static constexpr const char* nomsGestes[] = { "Développer", "Contraster", "Dépouiller" };
    static constexpr const char* aidesGestes[] = { "Un cran plus haut : le motif s'enrichit.", "L'autre idée : même style, motif opposé.", "L'essentiel seulement." };
    for (size_t i = 0; i < gestes.size(); ++i)
    {
        gestes[i].setButtonText (fr (nomsGestes[i]));
        gestes[i].setTooltip (fr (aidesGestes[i]));
        gestes[i].onClick = [this, i] { seq.geste ((int) i + 1); c.dire (fr (aidesGestes[i])); };
        addAndMakeVisible (gestes[i]);
    }
    freeze.setClickingTogglesState (true);
    freeze.setTooltip (fr ("Fige et boucle la dernière mesure jouée. Rien de nouveau n'entre tant qu'il tient."));
    lienFreeze = std::make_unique<AttacheBouton> (ds, "freeze", freeze);
    fill.setButtonText ("Fill (tenir)");
    fill.setTooltip (fr ("Tant que tu tiens, le batteur part en fill."));
    fill.tenir = [this] (bool oui) { seq.fillTenu = oui; };
    roll.setButtonText ("Roll (tenir)");
    roll.setTooltip (fr ("Tant que tu tiens, le hat roule. Le pad « Rolls » en règle la vitesse."));
    roll.tenir = [this] (bool oui) {
        if (oui)
            seq.padRollY.store (0.75f);
        seq.padRollX.store (oui ? 0.5f : -1.0f);
    };
    sansKick.setButtonText ("Sans kick");
    sansKick.setTooltip (fr ("Coupe les kicks, puis les rend."));
    sansKick.onClick = [this] { couper ({ live::fKick }); };
    sansHats.setButtonText ("Sans hats");
    sansHats.setTooltip (fr ("Coupe les hats et les cymbales, puis les rend."));
    sansHats.onClick = [this] { couper ({ live::fHats, live::fCymbales }); };
    varier.setTooltip (fr ("Varier : tire une autre version de ce qui est choisi dessous."));
    varier.onClick = [this] {
        dernierVarier = c.p.porteeVarier.load();
        c.p.varierPortee();
        c.dire (fr (dernierVarier == PluginProcessor::pTout ? "Pattern et sons variés. Avant revient." : dernierVarier == PluginProcessor::pPattern ? "Pattern varié. Avant revient." : "Sons variés. Avant revient."));
    };
    avant.setButtonText ("Avant");
    avant.setTooltip (fr ("Revient à ce qui jouait avant le dé."));
    avant.onClick = [this] {
        const int q = dernierVarier < 0 ? c.p.porteeVarier.load() : dernierVarier;
        const bool a = q != PluginProcessor::pSons && seq.annuler(), b = q != PluginProcessor::pPattern && c.p.annuler();
        c.dire (fr (a || b ? "Revenu à l'idée d'avant." : "Rien avant."));
    };
    neutre.setButtonText ("Neutre");
    neutre.setTooltip (fr ("Toutes les macros de la page au neutre, même celles qui ne sont pas montrées."));
    neutre.onClick = [this] { c.p.neutreLive(); c.dire ("Macros au neutre."); };
    ressort.setButtonText ("Ressort");
    ressort.setClickingTogglesState (true);
    ressort.setTooltip (fr ("Allumé : un pad lâché revient au neutre. Éteint : il reste où tu l'as laissé."));
    ressort.onClick = [this] { c.p.changerMontre ([this] (live::Montre& m) { m.ressort = ressort.getToggleState(); }); };

    for (auto* q : std::initializer_list<juce::Component*> { &drop, &montee, &respiration, &intensite, &rappel, &bascule, &portee, &memoires, &freeze, &fill, &roll, &sansKick, &sansHats,
                                                              &varier, &avant, &neutre, &ressort, &dropMacro, &fillMacro, &dropDose, &fillDose })
        addAndMakeVisible (*q);
    memoires.setTooltip (fr ("Case vide : y ranger le pattern et le kit. Pleine : la rappeler. Maj + clic : écraser. Alt + clic : vider. Clic droit : nom et couleur."));

    for (auto [b, dose, lb, ld, nom, aide] : { std::tuple { &dropMacro, &dropDose, &lienDropMacro, &lienDropDose, "drop", "La macro que la montée d'un drop pousse petit à petit, et lâche à l'impact." },
                                              { &fillMacro, &fillDose, &lienFillMacro, &lienFillDose, "fill", "La macro que chaque fill pousse, un peu autrement à chaque fois." } })
    {
        b->addItem ("Rien", 1);
        remplirMacros (*b, 2);
        b->setTooltip (fr (aide));
        *lb = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (c.p.apvts, "live_" + juce::String (nom) + "_macro", *b);
        *ld = std::make_unique<AttacheSlider> (c.p.apvts, "live_" + juce::String (nom) + "_dose", *dose);
        dose->setTooltip (fr ("De combien, à gauche dans l'autre sens. Double-clic : dose de départ."));
        dose->setPopupDisplayEnabled (true, true, this);
    }
    for (int i = 0; i < nbM; ++i)
    {
        auto& q = potards[(size_t) i];
        q = std::make_unique<Potard> (*this);
        q->choix.onChange = [this, i] {
            const int m = potards[(size_t) i]->choix.getSelectedId() - 1;
            if (m >= 0)
                c.p.changerMontre ([=] (live::Montre& v) {
                    // Deja montree ailleurs : les deux places s'echangent
                    for (auto& autre : v.m)
                        if (autre == m)
                            autre = v.m[(size_t) i];
                    v.m[(size_t) i] = (int8_t) m;
                });
            rafraichir();
        };
        addAndMakeVisible (*q);
    }
    padMontre.fill (-1);
    for (int k = 0; k < nbP; ++k)
    {
        auto& b = choixPads[(size_t) k];
        for (int i = 0; i < live::nbPadsLive; ++i)
        {
            const auto& q = live::padsLive[i];
            b.addItem (fr (q.nom) + (q.x == nullptr ? fr ("  ·  hats tenus") : fr ("  ·  ") + fr (live::macros[live::rangMacro (q.x)].nom) + fr (" × ") + fr (live::macros[live::rangMacro (q.y)].nom)), i + 1);
        }
        b.setTooltip (fr ("Le pad à cette place : ") + juce::String (live::nbPadsLive) + " au choix.");
        b.onChange = [this, k] {
            const int m = choixPads[(size_t) k].getSelectedId() - 1;
            if (m >= 0)
                c.p.changerMontre ([=] (live::Montre& v) { v.p[(size_t) k] = (int8_t) m; });
            montrerPad (k, m);
        };
        addAndMakeVisible (b);
        auto& pad = pads[(size_t) k];
        pad.lache = [this, k] {
            if (const int m = padMontre[(size_t) k]; ressort.getToggleState() && m >= 0 && m != live::padRolls)
                for (const char* id : { live::padsLive[m].x, live::padsLive[m].y })
                {
                    auto* q = c.p.apvts.getParameter (PluginProcessor::idLive (live::rangMacro (id)));
                    poser (q, q->getDefaultValue());
                }
        };
        addChildComponent (pad);
        auto& pr = padsRolls[(size_t) k];
        pr = std::make_unique<PadRolls> (seq);
        pr->setTooltip (fr ("Tenir : le hat roule. À droite : plus vite. En haut : il monte, en bas il descend."));
        addChildComponent (*pr);
    }
    for (int i = 0; i < nbPistes; ++i)
    {
        auto& t = tuiles[(size_t) i];
        t = std::make_unique<Tuile> (*this, i);
        t->setTooltip (fr ("Toucher : couper ou rendre la piste. Tenir : elle joue seule tant que tu tiens."));
        addChildComponent (*t);
    }
}

void PageLive::poser (juce::RangedAudioParameter* p, float v01)
{
    if (p == nullptr || juce::exactlyEqual (p->getValue(), v01))
        return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (v01);
    p->endChangeGesture();
}

void PageLive::timerCallback (int piste)
{
    stopTimer (piste);
    auto& t = *tuiles[(size_t) piste];
    t.seule = true;
    poser (c.p.parametre (piste, "solo"), 1.0f);
    t.repaint();
}

void PageLive::lacher()
{
    seq.fillTenu = false;
    seq.padRollX.store (-1.0f);
    for (int i = 0; i < nbPistes; ++i)
    {
        stopTimer (i);
        if (std::exchange (tuiles[(size_t) i]->seule, false))
            poser (c.p.parametre (i, "solo"), 0.0f);
    }
    for (auto& r : padsRolls)
        r->lacher();
}

bool PageLive::coupees (std::initializer_list<live::Famille> familles) const
{
    int n = 0;
    for (int i = 0; i < nbPistes; ++i)
        if (const auto& p = c.m.r.pistes[(size_t) i]; p.active != 0 && std::find (familles.begin(), familles.end(), live::famille (p.machine)) != familles.end())
        {
            if (c.p.parametre (i, "coupe")->getValue() < 0.5f)
                return false;
            ++n;
        }
    return n > 0;
}

void PageLive::couper (std::initializer_list<live::Famille> familles)
{
    const float v = coupees (familles) ? 0.0f : 1.0f;
    for (int i = 0; i < nbPistes; ++i)
        if (const auto& p = c.m.r.pistes[(size_t) i]; p.active != 0 && std::find (familles.begin(), familles.end(), live::famille (p.machine)) != familles.end())
            poser (c.p.parametre (i, "coupe"), v);
}

void PageLive::montrerPad (int k, int m)
{
    if (m < 0 || m == padMontre[(size_t) k])
        return;
    padMontre[(size_t) k] = m;
    const bool rolls = m == live::padRolls;
    auto& pad = pads[(size_t) k];
    padsRolls[(size_t) k]->lacher();
    padsRolls[(size_t) k]->setVisible (rolls);
    pad.setVisible (! rolls);
    choixPads[(size_t) k].setSelectedId (m + 1, juce::dontSendNotification);
    if (rolls)
        return;
    const auto &x = live::macros[live::rangMacro (live::padsLive[m].x)], &y = live::macros[live::rangMacro (live::padsLive[m].y)];
    auto jeu = [] (const live::Macro& q) { return std::all_of (std::begin (q.cibles), std::end (q.cibles), [] (const live::Cible& z) { return z.but < live::nbJeu || z.but >= live::nbButs; }); };
    pad.couleur = jeu (x) && jeu (y) ? couleurs::variation : couleurs::accent;
    pad.setAxes (c.p.apvts.getParameter ("live_" + juce::String (x.id)), titre (x.nom), c.p.apvts.getParameter ("live_" + juce::String (y.id)), titre (y.nom));
    pad.setTooltip (fr ("→ ") + fr (x.nom) + " : " + fr (x.aide) + fr ("\n↑ ") + fr (y.nom) + " : " + fr (y.aide) + fr ("\nDouble-clic : au neutre."));
}

void PageLive::rafraichir()
{
    const auto v = c.p.montre();
    for (int i = 0; i < nbM; ++i)
        potards[(size_t) i]->montrer (v.m[(size_t) i]);
    for (int k = 0; k < nbP; ++k)
        montrerPad (k, v.p[(size_t) k]);
    ressort.setToggleState (v.ressort, juce::dontSendNotification);

    // Les pistes gardent l'ordre des groupes, quatre par rangee
    const auto o = c.ordre();
    for (auto& t : tuiles)
        t->setVisible (std::find (o.begin(), o.end(), t->piste) != o.end());
    const auto z = zPistes.reduced (12).withTrimmedTop (24);
    const int e = 6, w = (z.getWidth() - 3 * e) / 4, h = (z.getHeight() - 3 * e) / 4;
    for (size_t i = 0; i < o.size(); ++i)
    {
        auto& t = *tuiles[(size_t) o[i]];
        t.setBounds (z.getX() + (int) (i % 4) * (w + e), z.getY() + (int) (i / 4) * (h + e), w, h);
        t.repaint();
    }
}

void PageLive::tic()
{
    using Ph = droz::ui::BoutonDrop::Phase;
    const int ph = seq.dropPhase.load();
    drop.setEtat (ph == 4 ? Ph::arme : static_cast<Ph> (juce::jlimit (0, 3, ph)), juce::jlimit (0.0f, 1.0f, seq.dropProgression.load()));
    for (auto* q : { &montee, &respiration, &intensite, &rappel, &bascule, &portee })
        q->tic();
    memoires.repaint();
    sansKick.setToggleState (coupees ({ live::fKick }), juce::dontSendNotification);
    sansHats.setToggleState (coupees ({ live::fHats, live::fCymbales }), juce::dontSendNotification);
    for (auto& q : potards)
        if (q->macro >= 0)
            if (const float v = c.p.valeursLive[(size_t) q->macro].load(); std::abs (v - q->entendue) > 0.01f)
            {
                q->entendue = v;
                q->repaint (0, 118, q->getWidth(), 6);
            }
    for (auto& p : pads)
        if (p.isVisible())
            p.suivre();
    for (auto& t : tuiles)
        if (t->isVisible())
            t->tic();
}

void PageLive::resized()
{
    // Trois rangees : lancer, tourner, toucher
    auto r = getLocalBounds();
    const int e = 12;
    auto haut = r.removeFromTop (240);
    r.removeFromTop (e);
    zMacros = r.removeFromTop (222);
    r.removeFromTop (e);
    zPistes = r.removeFromRight (520);
    r.removeFromRight (e);
    zPads = r;
    zDrop = haut.removeFromLeft (300);
    haut.removeFromLeft (e);
    zGestes = haut.removeFromRight (290);
    haut.removeFromRight (e);
    zMem = haut;

    auto d = zDrop.reduced (e);
    for (auto* q : { &intensite, &respiration, &montee })
    {
        q->setBounds (d.removeFromBottom (26));
        d.removeFromBottom (6);
    }
    d.removeFromBottom (4);
    drop.setBounds (d);

    auto m = zMem.reduced (e);
    auto ligne = m.removeFromTop (24);
    rappel.setBounds (ligne.removeFromLeft (270));
    ligne.removeFromLeft (18);
    bascule.setBounds (ligne.removeFromLeft (310));
    m.removeFromTop (8);
    memoires.setBounds (m);

    auto gz = zGestes.reduced (e);
    juce::Component* rangees[][2] = { { &gestes[0], &gestes[1] }, { &gestes[2], &freeze }, { &fill, &roll }, { &sansKick, &sansHats }, { &varier, &avant }, { &portee, nullptr } };
    const int hg = (gz.getHeight() - 5 * 6) / 6;
    for (auto& q : rangees)
    {
        auto l = gz.removeFromTop (hg);
        gz.removeFromTop (6);
        q[0]->setBounds (q[1] == nullptr ? l : l.removeFromLeft ((l.getWidth() - 6) / 2));
        if (q[1] != nullptr)
            q[1]->setBounds (l.withTrimmedLeft (6));
    }

    auto z = zMacros.reduced (e, 8);
    auto t = z.removeFromTop (24);
    neutre.setBounds (t.removeFromRight (90));
    t.removeFromRight (24);
    fillDose.setBounds (t.removeFromRight (100));
    fillMacro.setBounds (t.removeFromRight (128).withTrimmedRight (6));
    t.removeFromRight (100);
    dropDose.setBounds (t.removeFromRight (100));
    dropMacro.setBounds (t.removeFromRight (128).withTrimmedRight (6));
    z.removeFromTop (6);
    for (int i = 0; i < nbM; ++i)
        potards[(size_t) i]->setBounds (z.getX() + z.getWidth() * i / nbM, z.getY(), z.getWidth() / nbM, z.getHeight());

    auto p = zPads.reduced (e);
    ressort.setBounds (p.removeFromTop (24).removeFromRight (100));
    p.removeFromTop (8);
    const int wp = (p.getWidth() - 3 * 10) / nbP;
    for (int k = 0; k < nbP; ++k)
    {
        juce::Rectangle<int> q { p.getX() + k * (wp + 10), p.getY(), wp, p.getHeight() };
        choixPads[(size_t) k].setBounds (q.removeFromTop (26));
        q.removeFromTop (6);
        pads[(size_t) k].setBounds (q);
        padsRolls[(size_t) k]->setBounds (q);
    }
    rafraichir();
}

void PageLive::paint (juce::Graphics& g)
{
    for (const auto& z : { zDrop, zMem, zGestes, zMacros, zPads, zPistes })
        droz::ui::drawPanel (g, z);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    auto t = [&g] (const char* s, juce::Rectangle<int> z, int haut = 12) { g.drawText (titre (s), z.getX() + 12, z.getY() + haut, 200, 24, juce::Justification::centredLeft); };
    t ("Macros", zMacros, 8);
    t ("Pads", zPads);
    t ("Pistes", zPistes, 6);
    g.setFont (droz::ui::body (12.0f));
    g.drawText (fr ("toucher : couper  ·  tenir : seule"), zPistes.reduced (12, 6).removeFromTop (24), juce::Justification::centredRight);
    g.drawText ("Le drop pousse", dropMacro.getX() - 106, dropMacro.getY(), 100, 24, juce::Justification::centredRight);
    g.drawText ("les fills", fillMacro.getX() - 84, fillMacro.getY(), 78, 24, juce::Justification::centredRight);
    auto l = juce::Rectangle<int> (zMacros.getX() + 90, zMacros.getY() + 8, 200, 24);
    for (auto [teinte, nom] : { std::pair { couleurs::variation, "le jeu" }, { couleurs::accent, "le son" } })
    {
        g.setColour (teinte);
        g.fillEllipse ((float) l.getX(), (float) l.getCentreY() - 2.5f, 5.0f, 5.0f);
        g.setColour (couleurs::dim);
        g.drawText (nom, l.withTrimmedLeft (10), juce::Justification::centredLeft);
        l.removeFromLeft (64);
    }
}
} // namespace ddm::ui
