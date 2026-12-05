// Interface de Compost : le bandeau des macros (decoupe de PluginEditor.cpp, etape AA).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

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
    de.setTooltip (utf8 ("Hasard : tire les valeurs des macros qui ont des réglages (tirage semé : le même numéro de tirage "
                         "donne les mêmes valeurs). Annuler revient en arrière."));
    de.onClick = [this]
    {
        macros.tirer();
        actualiser();
    };
    addAndMakeVisible (de);
    annuler.setButtonText ("Annuler");
    annuler.setTooltip (utf8 ("Remet les macros et leurs réglages d'avant le dernier tirage du dé (16 tirages au plus)."));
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

void BandeMacros::placer()
{
    auto zone = getLocalBounds();
    auto gauche = zone.removeFromLeft (120);
    zone.removeFromLeft (m::gap);
    zoneTitre = gauche.removeFromTop (14);
    pages.setBounds (gauche.removeFromTop (m::row + 4).withTrimmedTop (4));
    auto droite = zone.removeFromRight (106);
    zone.removeFromRight (m::gap);
    {
        auto bas = droite.withTrimmedTop (18).removeFromTop (m::row);
        de.setBounds (bas.removeFromLeft (m::row).reduced (1));
        bas.removeFromLeft (6);
        annuler.setBounds (bas);
    }

    const bool enDetail = detail >= 0;
    for (auto& s : potards)
        s.setVisible (! enDetail);
    assigner.setVisible (enDetail);
    fini.setVisible (enDetail);
    if (! enDetail)
    {
        const int l = zone.getWidth() / compost_plugin::Macros::nb;
        for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        {
            auto cellule = juce::Rectangle<int> (zone.getX() + k * l, zone.getY(), l - 6, zone.getHeight());
            cellules[static_cast<size_t> (k)] = cellule;
            potards[static_cast<size_t> (k)].setBounds (cellule.removeFromLeft (42).withSizeKeepingCentre (42, 42));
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
    return cellules[static_cast<size_t> (k)].withTrimmedLeft (46);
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
    if (const int k = macroSous (e.getPosition()); k >= 0 && ! e.mouseWasDraggedSinceMouseDown())
        ouvrir (k);
}

void BandeMacros::mouseMove (const juce::MouseEvent& e)
{
    const int k = macroSous (e.getPosition());
    setMouseCursor (k >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (k != survolee)
    {
        survolee = k;
        repaint();
    }
}

juce::String BandeMacros::getTooltip()
{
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
    g.setColour (c::dim);
    g.setFont (droz::ui::caps (12.0f));
    g.drawText ("MACROS", zoneTitre, juce::Justification::centredLeft);
    if (detail < 0)
    {
        for (int k = 0; k < compost_plugin::Macros::nb; ++k)
        {
            const auto z = zoneNom (k);
            const auto& mac = macros.macro (k);
            const bool vide = mac.cibles.empty();
            const bool apprend = macros.apprentissage() == k;
            // Etape AA : 12 points (PALIER-4.md 4.11) en bas de casse, sur deux lignes : les noms longs ("Conduite des
            // voix", "Accords : notes communes") ne se coupent pas au milieu d'un mot.
            g.setFont (droz::ui::body (12.0f));
            g.setColour (apprend ? c::accent : (survolee == k ? c::text : c::dim));
            g.drawFittedText (macros.nomDe (k), z.withHeight (30), juce::Justification::topLeft, 2, 1.0f);
            g.setFont (droz::ui::body (12.0f));
            g.setColour (vide ? c::dim : c::text);
            const auto texte = vide ? utf8 ("libre") : macros.texteValeur (k);
            g.drawFittedText (texte, z.withTrimmedTop (32).withHeight (18), juce::Justification::centredLeft, 1, 0.9f);
            if (mac.cibles.size() > 1)
            {
                g.setColour (c::dim);
                g.setFont (droz::ui::body (12.0f));
                g.drawText ("x" + juce::String (static_cast<int> (mac.cibles.size())), z.withTrimmedTop (32).withHeight (18),
                            juce::Justification::centredRight);
            }
        }
        return;
    }

    // Detail : "MACRO 3" puis son nom, ou la consigne pendant l'apprentissage.
    const auto& mac = macros.macro (detail);
    g.setColour (c::text);
    g.setFont (droz::ui::caps (12.0f));
    g.drawText (droz::ui::upper (utf8 ("Macro ") + juce::String (detail + 1)), zoneEntete.withHeight (15), juce::Justification::centredLeft);
    g.setFont (droz::ui::body (12.0f));
    const bool apprend = macros.apprentissage() == detail;
    g.setColour (apprend ? c::accent : c::dim);
    g.drawFittedText (apprend ? utf8 ("Toucher un contrôle de la page…") : macros.nomDe (detail),
                      zoneEntete.withTrimmedTop (15).withHeight (15), juce::Justification::centredLeft, 1, 0.9f);
    for (int i = 0; i < static_cast<int> (mac.cibles.size()) && i < compost_plugin::Macros::ciblesMax; ++i)
    {
        const auto col = colonnes[static_cast<size_t> (i)];
        const auto& cible = mac.cibles[static_cast<size_t> (i)];
        const bool hote = macros.tenuParHote (cible.id);
        g.setFont (droz::ui::body (12.0f));
        g.setColour (hote ? c::dim : c::text);
        g.drawFittedText (macros.nomReglage (cible.id) + (hote ? utf8 (" (hôte)") : juce::String()), col.withHeight (18).withTrimmedRight (28),
                          juce::Justification::centredLeft, 1, 0.8f);
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (12.0f));
        g.drawText ("MIN", juce::Rectangle<int> (col.getX(), col.getY() + 20, 30, 14), juce::Justification::centredLeft);
        g.drawText ("MAX", juce::Rectangle<int> (col.getX(), col.getY() + 36, 30, 14), juce::Justification::centredLeft);
    }
    if (mac.cibles.empty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.0f));
        auto z = getLocalBounds().withTrimmedLeft (zoneEntete.getRight() + 12).withRight (annuler.getX() - 24);
        g.drawFittedText (utf8 ("Aucun réglage : « Assigner », puis toucher un contrôle de la page."), z, juce::Justification::centredLeft, 2);
    }
}
