// Interface de Compost : le bandeau des macros (decoupe de PluginEditor.cpp, etape AA).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace
{
constexpr int largeurPotard = 34; // etape BA4 : le potard a gauche de sa cellule
} // namespace

//==============================================================================
// Bandeau des macros (etape XM).
BandeMacros::BandeMacros (PluginProcessor& p) : processor (p), macros (p.lesMacros())
{
    remplirPages();
    pages.setTooltip (utf8 ("Pages de macros : chaque page donne aux 8 macros d'autres réglages à piloter (Jeu, Rythme, "
                            "Mélodie, Libre). Changer de page ne change pas le son : les macros se posent là où sont leurs "
                            "réglages. Dernier article : remettre la page comme à l'origine."));
    pages.onChange = [this]
    {
        const int id = pages.getSelectedId();
        if (id == 100)
            macros.retablirPage();
        else if (id >= 1 && id <= compost_plugin::Macros::nbPages)
            macros.choisirPage (id - 1);
        ouvrir (-1);
        remplirPages();
    };
    addAndMakeVisible (pages);

    for (int k = 0; k < compost_plugin::Macros::nb; ++k)
    {
        auto& s = potards[static_cast<size_t> (k)];
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setTooltip (utf8 ("Macro ") + juce::String (k + 1)
                      + utf8 (" : pilote ses réglages, chacun dans sa plage. Automatisable et mappable dans Live (Macro ")
                      + juce::String (k + 1) + utf8 ("). Un réglage que l'hôte automatise reste à l'hôte. Double-clic : 0 %."));
        attaches.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, compost_plugin::Macros::ids[k], s));
        addAndMakeVisible (s);
    }

    de.setShape (faceDeDe(), false, true, false);
    de.setTooltip (utf8 ("Dé des macros : tire les valeurs des macros qui ont des réglages (tirage semé : le même numéro de "
                         "tirage donne les mêmes valeurs). La flèche à côté revient en arrière."));
    de.onClick = [this]
    {
        macros.tirer();
        actualiser();
    };
    addAndMakeVisible (de);
    annuler.setShape (flecheRetour(), false, true, false);
    annuler.setTooltip (utf8 ("Annuler le dernier tirage du dé : les macros et leurs réglages reviennent à leurs valeurs d'avant "
                              "(16 tirages au plus)."));
    annuler.onClick = [this]
    {
        macros.annuler();
        actualiser();
    };
    addAndMakeVisible (annuler);

    assigner.setButtonText ("Assigner");
    assigner.setClickingTogglesState (false);
    assigner.setTooltip (utf8 ("Puis toucher un contrôle de la page (curseur, menu, bouton) : son réglage s'ajoute à cette "
                               "macro, sur toute sa plage. Recliquer : annule. 6 réglages par macro au plus."));
    assigner.onClick = [this]
    {
        macros.apprendre (macros.apprentissage() == detail ? -1 : detail);
        actualiser();
    };
    addChildComponent (assigner);
    fini.setButtonText ("Fini");
    fini.setTooltip (utf8 ("Revenir aux 8 macros."));
    fini.onClick = [this] { ouvrir (-1); };
    addChildComponent (fini);

    for (int i = 0; i < compost_plugin::Macros::ciblesMax; ++i)
    {
        for (auto* s : { &mins[static_cast<size_t> (i)], &maxs[static_cast<size_t> (i)] })
        {
            s->setSliderStyle (juce::Slider::LinearHorizontal);
            s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            s->setRange (0.0, 1.0, 0.01);
            s->onValueChange = [this, i]
            {
                if (detail >= 0)
                    macros.reglerPlage (detail, i, static_cast<float> (mins[static_cast<size_t> (i)].getValue()),
                                        static_cast<float> (maxs[static_cast<size_t> (i)].getValue()));
            };
            addChildComponent (*s);
        }
        mins[static_cast<size_t> (i)].setDoubleClickReturnValue (true, 0.0);
        maxs[static_cast<size_t> (i)].setDoubleClickReturnValue (true, 1.0);
        mins[static_cast<size_t> (i)].setTooltip (utf8 ("Bas de la plage : ce que vaut le réglage quand la macro est à 0 %. "
                                                       "Au-dessus du haut : le sens s'inverse. Double-clic : 0 %."));
        maxs[static_cast<size_t> (i)].setTooltip (utf8 ("Haut de la plage : ce que vaut le réglage quand la macro est à 100 %. "
                                                       "Double-clic : 100 %."));
        auto& x = retraits[static_cast<size_t> (i)];
        x.setButtonText ("x");
        x.setTooltip (utf8 ("Retirer ce réglage de la macro."));
        x.onClick = [this, i]
        {
            macros.retirer (detail, i);
            ciblesVues = -1;
            actualiser();
        };
        addChildComponent (x);
    }
}

BandeMacros::~BandeMacros()
{
    for (auto& s : mins)
        s.onValueChange = nullptr;
    for (auto& s : maxs)
        s.onValueChange = nullptr;
    if (macros.apprentissage() >= 0)
        macros.apprendre (-1); // fenetre fermee : plus personne pour toucher un controle
}

void BandeMacros::remplirPages()
{
    pages.clear (juce::dontSendNotification);
    for (int k = 0; k < compost_plugin::Macros::nbPages; ++k)
        pages.addItem (macros.pageVue (k).nom, k + 1);
    pages.addSeparator();
    pages.addItem (utf8 ("Rétablir la page ") + macros.pageVue (macros.page()).nom, 100);
    pages.setSelectedId (macros.page() + 1, juce::dontSendNotification);
    pageVue = macros.page();
}

void BandeMacros::ouvrir (int k)
{
    detail = juce::jlimit (-1, compost_plugin::Macros::nb - 1, k);
    if (detail < 0 && macros.apprentissage() >= 0)
        macros.apprendre (-1);
    ciblesVues = -1;
    placer();
    repaint();
}

void BandeMacros::resized() { placer(); }

void BandeMacros::replier (bool r)
{
    if (r == repliee)
        return;
    repliee = r;
    if (repliee)
        ouvrir (-1);
    placer();
    repaint();
    if (surRepli)
        surRepli();
}

void BandeMacros::placer()
{
    // Etape BA1 (PALIER-5.md 8, maquette) : a gauche le titre (fleche, MACROS) et le menu des pages ; au milieu les 8
    // macros sur 8 colonnes egales (potard, nom d'une ligne, valeur) ; a droite le de et la fleche de retour. Replie : une
    // ligne fine, le titre et la page, puis "nom valeur" de chaque macro.
    auto zone = getLocalBounds();
    auto gauche = zone.removeFromLeft (132);
    zone.removeFromLeft (m::gap);
    if (repliee)
    {
        zoneRepli = zoneTitre = gauche;
        for (juce::Component* x : { static_cast<juce::Component*> (&pages), static_cast<juce::Component*> (&de),
                                    static_cast<juce::Component*> (&annuler), static_cast<juce::Component*> (&assigner),
                                    static_cast<juce::Component*> (&fini) })
            x->setVisible (false);
        const int l = zone.getWidth() / compost_plugin::Macros::nb;
        for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        {
            cellules[static_cast<size_t> (k)] = { zone.getX() + k * l, zone.getY(), l - 6, zone.getHeight() };
            potards[static_cast<size_t> (k)].setVisible (false);
        }
        for (int i = 0; i < compost_plugin::Macros::ciblesMax; ++i)
        {
            mins[static_cast<size_t> (i)].setVisible (false);
            maxs[static_cast<size_t> (i)].setVisible (false);
            retraits[static_cast<size_t> (i)].setVisible (false);
            colonnes[static_cast<size_t> (i)] = {};
        }
        zoneEntete = {};
        return;
    }
    {
        auto bloc = gauche.withSizeKeepingCentre (gauche.getWidth(), 14 + 6 + m::row);
        zoneTitre = zoneRepli = bloc.removeFromTop (14);
        bloc.removeFromTop (6);
        pages.setBounds (bloc.removeFromTop (m::row));
        pages.setVisible (true);
    }
    auto droite = zone.removeFromRight (132);
    zone.removeFromRight (m::gap);
    {
        auto bas = droite.withSizeKeepingCentre (droite.getWidth(), m::row).removeFromRight (2 * 30 + 8);
        de.setBounds (bas.removeFromLeft (30).reduced (4, 2));
        bas.removeFromLeft (8);
        annuler.setBounds (bas.removeFromLeft (30).reduced (6, 3));
        de.setVisible (true);
        annuler.setVisible (true);
    }

    const bool enDetail = detail >= 0;
    for (auto& s : potards)
        s.setVisible (! enDetail);
    assigner.setVisible (enDetail);
    fini.setVisible (enDetail);
    if (! enDetail)
    {
        const int l = (zone.getWidth() + m::gap) / compost_plugin::Macros::nb;
        for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        {
            auto cellule = juce::Rectangle<int> (zone.getX() + k * l, zone.getY(), l - m::gap, zone.getHeight());
            cellules[static_cast<size_t> (k)] = cellule;
            // Etape BA4 : le potard a gauche de sa cellule, le nom et la valeur a sa droite (une bande de 56).
            potards[static_cast<size_t> (k)].setBounds (cellule.removeFromLeft (largeurPotard).withSizeKeepingCentre (34, 34));
        }
        for (int i = 0; i < compost_plugin::Macros::ciblesMax; ++i)
        {
            mins[static_cast<size_t> (i)].setVisible (false);
            maxs[static_cast<size_t> (i)].setVisible (false);
            retraits[static_cast<size_t> (i)].setVisible (false);
            colonnes[static_cast<size_t> (i)] = {};
        }
        zoneEntete = {};
        return;
    }

    // Le detail d'une macro : son nom et ses boutons, puis une colonne par reglage.
    zone = zone.withSizeKeepingCentre (zone.getWidth(), 52);
    zoneEntete = zone.removeFromLeft (170);
    zone.removeFromLeft (m::gap);
    {
        auto boutons = zoneEntete.withTrimmedTop (zoneEntete.getHeight() - m::row);
        assigner.setBounds (boutons.removeFromLeft (92));
        boutons.removeFromLeft (6);
        fini.setBounds (boutons);
    }
    const auto& mac = macros.macro (detail);
    const int n = static_cast<int> (mac.cibles.size());
    const int l = zone.getWidth() / compost_plugin::Macros::ciblesMax;
    for (int i = 0; i < compost_plugin::Macros::ciblesMax; ++i)
    {
        const bool la = i < n;
        auto col = juce::Rectangle<int> (zone.getX() + i * l, zone.getY(), l - 10, zone.getHeight());
        colonnes[static_cast<size_t> (i)] = la ? col : juce::Rectangle<int>();
        auto& x = retraits[static_cast<size_t> (i)];
        auto& lo = mins[static_cast<size_t> (i)];
        auto& hi = maxs[static_cast<size_t> (i)];
        x.setVisible (la);
        lo.setVisible (la);
        hi.setVisible (la);
        if (! la)
            continue;
        auto haut = col.removeFromTop (18);
        x.setBounds (haut.removeFromRight (24));
        col.removeFromTop (2);
        lo.setBounds (col.removeFromTop (14).withTrimmedLeft (32)); // etape AA : MIN et MAX en 12 points
        col.removeFromTop (2);
        hi.setBounds (col.removeFromTop (14).withTrimmedLeft (32));
        const auto& c = mac.cibles[static_cast<size_t> (i)];
        if (! lo.isMouseButtonDown())
            lo.setValue (c.min, juce::dontSendNotification);
        if (! hi.isMouseButtonDown())
            hi.setValue (c.max, juce::dontSendNotification);
    }
    ciblesVues = n;
}

juce::Rectangle<int> BandeMacros::zoneNom (int k) const
{
    if (detail >= 0 || k < 0 || k >= compost_plugin::Macros::nb)
        return {};
    return repliee ? cellules[static_cast<size_t> (k)] : cellules[static_cast<size_t> (k)].withTrimmedLeft (largeurPotard + 2);
}

int BandeMacros::macroSous (juce::Point<int> p) const
{
    for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        if (zoneNom (k).contains (p))
            return k;
    return -1;
}

void BandeMacros::mouseUp (const juce::MouseEvent& e)
{
    if (zoneRepli.contains (e.getPosition()) && ! e.mouseWasDraggedSinceMouseDown())
    {
        replier (! repliee);
        return;
    }
    if (repliee)
        return;
    if (const int k = macroSous (e.getPosition()); k >= 0 && ! e.mouseWasDraggedSinceMouseDown())
        ouvrir (k);
}

void BandeMacros::mouseMove (const juce::MouseEvent& e)
{
    const int k = repliee ? -1 : macroSous (e.getPosition());
    setMouseCursor (k >= 0 || zoneRepli.contains (e.getPosition()) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (k != survolee)
    {
        survolee = k;
        repaint();
    }
}

juce::String BandeMacros::getTooltip()
{
    if (zoneRepli.contains (getMouseXYRelative()))
        return repliee ? utf8 ("Déplier les macros.") : utf8 ("Replier les macros en une ligne (leurs valeurs restent écrites).");
    const int k = macroSous (getMouseXYRelative());
    if (k < 0)
        return {};
    const auto& mac = macros.macro (k);
    juce::String t = utf8 ("Macro ") + juce::String (k + 1) + " : ";
    if (mac.cibles.empty())
        t << utf8 ("aucun réglage.");
    else
        for (size_t i = 0; i < mac.cibles.size(); ++i)
            t << (i > 0 ? ", " : "") << macros.nomReglage (mac.cibles[i].id) << " (" << juce::roundToInt (mac.cibles[i].min * 100.0f)
              << utf8 (" à ") << juce::roundToInt (mac.cibles[i].max * 100.0f) << " %)";
    return t + utf8 (" Clic : voir, assigner, régler les plages.");
}

void BandeMacros::actualiser()
{
    if (macros.page() != pageVue)
        remplirPages();
    annuler.setEnabled (macros.peutAnnuler());
    annuler.setAlpha (macros.peutAnnuler() ? 1.0f : 0.35f); // etape BA1 : une forme ne se grise pas seule (charte : 35 %)
    assigner.setToggleState (detail >= 0 && macros.apprentissage() == detail, juce::dontSendNotification);
    juce::String etat;
    etat << macros.page() << "/" << macros.apprentissage() << "/" << detail << "/" << (int) macros.peutAnnuler();
    for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        etat << "|" << macros.nomDe (k) << "=" << macros.texteValeur (k) << "#" << (int) macros.macro (k).cibles.size();
    if (detail >= 0)
    {
        const auto& mac = macros.macro (detail);
        for (const auto& c : mac.cibles)
            etat << "|" << c.id << ":" << c.min << ":" << c.max << (macros.tenuParHote (c.id) ? "H" : "");
        if (static_cast<int> (mac.cibles.size()) != ciblesVues)
            placer();
    }
    if (etat != vu)
    {
        vu = etat;
        if (detail >= 0)
            placer(); // les plages (un autre geste, un etat relu)
        repaint();
    }
}

void BandeMacros::paint (juce::Graphics& g)
{
    // Le titre et sa fleche (bas : ouvert, droite : replie) ; replie, la page suit.
    {
        const auto t = zoneTitre.toFloat();
        juce::Path fleche;
        const float cx = t.getX() + 5.0f, cy = t.getCentreY();
        if (repliee)
        {
            fleche.startNewSubPath (cx - 1.5f, cy - 3.0f);
            fleche.lineTo (cx + 1.5f, cy);
            fleche.lineTo (cx - 1.5f, cy + 3.0f);
        }
        else
        {
            fleche.startNewSubPath (cx - 3.0f, cy - 1.5f);
            fleche.lineTo (cx, cy + 1.5f);
            fleche.lineTo (cx + 3.0f, cy - 1.5f);
        }
        g.setColour (c::dim);
        g.strokePath (fleche, juce::PathStrokeType (1.5f));
        g.setFont (droz::ui::policeLibelle (13.0f));
        g.drawText (repliee ? droz::ui::libelle (utf8 ("Macros · ") + macros.pageVue (macros.page()).nom) : juce::String ("Macros"),
                    zoneTitre.withTrimmedLeft (16), juce::Justification::centredLeft, true);
    }
    if (repliee)
    {
        for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        {
            const auto z = cellules[static_cast<size_t> (k)];
            juce::AttributedString t;
            t.append (macros.nomDe (k) + " ", droz::ui::body (13.0f), c::dim);
            if (! macros.macro (k).cibles.empty())
                t.append (macros.texteValeur (k), droz::ui::body (13.0f), c::text);
            t.setJustification (juce::Justification::centredLeft);
            t.setWordWrap (juce::AttributedString::none);
            t.draw (g, z.toFloat());
        }
        return;
    }
    if (detail < 0)
    {
        for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        {
            const auto z = zoneNom (k);
            const auto& mac = macros.macro (k);
            const bool vide = mac.cibles.empty();
            const bool apprend = macros.apprentissage() == k;
            // Etape BA1 : sous le potard, le nom d'une ligne (12, gris ; la macro prend le nom de ce qu'on lui assigne) et la
            // valeur (13, clair) ; une macro libre n'ecrit rien dessous.
            g.setFont (droz::ui::body (13.0f));
            g.setColour (apprend ? c::valeur : (survolee == k ? c::text : c::dim));
            const auto texteZ = z.withSizeKeepingCentre (z.getWidth(), 33);
            g.drawFittedText (macros.nomDe (k), texteZ.withHeight (16), juce::Justification::centredLeft, 1, 0.8f);
            if (! vide)
            {
                g.setFont (droz::ui::body (14.0f));
                g.setColour (c::text);
                auto texte = macros.texteValeur (k);
                if (mac.cibles.size() > 1)
                    texte << "  x" << static_cast<int> (mac.cibles.size());
                g.drawFittedText (texte, texteZ.withTrimmedTop (16).withHeight (17), juce::Justification::centredLeft, 1, 0.8f);
            }
        }
        return;
    }

    // Detail : "MACRO 3" puis son nom, ou la consigne pendant l'apprentissage.
    const auto& mac = macros.macro (detail);
    g.setColour (c::text);
    g.setFont (droz::ui::policeLibelle (13.0f));
    g.drawText (droz::ui::libelle (utf8 ("Macro ") + juce::String (detail + 1)), zoneEntete.withHeight (15), juce::Justification::centredLeft);
    g.setFont (droz::ui::body (13.0f));
    const bool apprend = macros.apprentissage() == detail;
    g.setColour (apprend ? c::valeur : c::dim);
    g.drawFittedText (apprend ? utf8 ("Toucher un contrôle de la page…") : macros.nomDe (detail),
                      zoneEntete.withTrimmedTop (15).withHeight (15), juce::Justification::centredLeft, 1, 0.9f);
    for (int i = 0; i < static_cast<int> (mac.cibles.size()) && i < compost_plugin::Macros::ciblesMax; ++i)
    {
        const auto col = colonnes[static_cast<size_t> (i)];
        const auto& cible = mac.cibles[static_cast<size_t> (i)];
        const bool hote = macros.tenuParHote (cible.id);
        g.setFont (droz::ui::body (13.0f));
        g.setColour (hote ? c::dim : c::text);
        g.drawFittedText (macros.nomReglage (cible.id) + (hote ? utf8 (" (hôte)") : juce::String()), col.withHeight (18).withTrimmedRight (28),
                          juce::Justification::centredLeft, 1, 0.8f);
        g.setColour (c::dim);
        g.setFont (droz::ui::policeLibelle (13.0f));
        g.drawText ("Min", juce::Rectangle<int> (col.getX(), col.getY() + 20, 30, 14), juce::Justification::centredLeft);
        g.drawText ("Max", juce::Rectangle<int> (col.getX(), col.getY() + 36, 30, 14), juce::Justification::centredLeft);
    }
    if (mac.cibles.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        auto z = getLocalBounds().withTrimmedLeft (zoneEntete.getRight() + 12).withRight (annuler.getX() - 24);
        g.drawFittedText (utf8 ("Aucun réglage : « Assigner », puis toucher un contrôle de la page."), z, juce::Justification::centredLeft, 2);
    }
}
