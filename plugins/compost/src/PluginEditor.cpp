#include "PluginEditor.h"

namespace
{
constexpr int largeurMin = 560, hauteurMin = 360;
}

//==============================================================================
void Cycle::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    namespace c = droz::ui::colours;
    namespace m = droz::ui::metrics;

    const auto table = processor.tableVue();
    const int caseJouee = processor.vuCase.load();
    const int role = juce::roundToInt (processor.apvts.getRawParameterValue ("role")->load());
    const bool tous = juce::roundToInt (processor.apvts.getRawParameterValue ("sortie")->load()) == 1;
    auto zone = area.reduced (static_cast<float> (m::gap));

    if (table.cases <= 0 || table.cases > compost_plugin::casesMax)
    {
        const bool chef = juce::roundToInt (processor.apvts.getRawParameterValue ("mode")->load()) == 0;
        g.setColour (c::dim);
        g.setFont (droz::ui::body (14.0f));
        g.drawText (chef ? juce::String::fromUTF8 ("Le chef compose...")
                         : juce::String::fromUTF8 ("Aucun chef dans ce processus : le pupitre se tait."),
                    zone, juce::Justification::centred);
        return;
    }

    // Registre commun a toutes les cases : les points de chaque voix montent et descendent comme les notes.
    int bas = 127, haut = 0;
    for (int i = 0; i < table.cases; ++i)
        for (int v = 0; v < compost_plugin::voixTable; ++v)
        {
            bas = juce::jmin (bas, table.hauteurs[i][v]);
            haut = juce::jmax (haut, table.hauteurs[i][v]);
        }
    const float etendue = static_cast<float> (juce::jmax (12, haut - bas));

    const float largeur = zone.getWidth() / static_cast<float> (table.cases);
    for (int i = 0; i < table.cases; ++i)
    {
        auto boite = juce::Rectangle<float> (zone.getX() + largeur * static_cast<float> (i), zone.getY(), largeur, zone.getHeight())
                         .reduced (3.0f, 0.0f);
        const bool jouee = i == caseJouee;
        g.setColour (c::panel);
        g.fillRoundedRectangle (boite, m::corner);
        if (jouee)
        {
            g.setColour (c::accent);
            g.drawRoundedRectangle (boite, m::corner, m::stroke);
        }

        auto titre = boite.removeFromTop (28.0f);
        g.setColour (jouee ? c::accent : c::text);
        g.setFont (droz::ui::body (15.0f));
        g.drawFittedText (juce::String::fromUTF8 (table.chiffrages[i]), titre.toNearestInt(), juce::Justification::centred, 1);

        // Les quatre voix en points, la basse en bas ; celles du role joue en clair, les autres en sourdine.
        auto points = boite.reduced (8.0f, 10.0f);
        for (int v = 0; v < compost_plugin::voixTable; ++v)
        {
            const bool duRole = tous || (v == 0 ? role == PluginProcessor::roleBasse : role == PluginProcessor::roleAccords);
            const float y = points.getBottom() - points.getHeight() * static_cast<float> (table.hauteurs[i][v] - bas) / etendue;
            const float r = v == 0 ? 5.0f : 4.0f;
            g.setColour (duRole ? (jouee ? c::accent : c::text) : c::line);
            g.fillEllipse (points.getCentreX() - r, y - r, 2.0f * r, 2.0f * r);
        }
    }
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      cycle (p),
      temoinAttache (p.apvts, "temoin", temoin.slider)
{
    const auto remplir = [&] (juce::ComboBox& menu, const char* id, const char* aide, std::unique_ptr<Choix>& attache)
    {
        if (auto* choix = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id)))
            menu.addItemList (choix->choices, 1);
        menu.setTooltip (juce::String::fromUTF8 (aide));
        addAndMakeVisible (menu);
        attache = std::make_unique<Choix> (p.apvts, id, menu);
    };
    remplir (mode, "mode", "Chef : compose la progression et l'impose. Pupitre : suit le chef.", modeAttache);
    remplir (role, "role", "Accords : les trois voix du haut. Basse : la voix grave.", roleAttache);
    remplir (tonique, "tonique", "Tonique de la progression du chef. Sans effet sur un pupitre.", toniqueAttache);
    remplir (sortie, "sortie", "Son rôle : les voix du rôle seulement. Les quatre voix : basse canal 1, accords canal 2.", sortieAttache);

    const auto preparerClip = [this] (BoutonClip& bouton, int roleDuClip, const char* texte, const char* aide)
    {
        bouton.setButtonText (droz::ui::upper (juce::String::fromUTF8 (texte)));
        bouton.setTooltip (juce::String::fromUTF8 (aide));
        bouton.tirer = [this, &bouton, roleDuClip]
        {
            const auto fichier = processor.ecrireClip (roleDuClip);
            if (fichier.existsAsFile())
                juce::DragAndDropContainer::performExternalDragDropOfFiles ({ fichier.getFullPathName() }, false, &bouton);
        };
    };
    preparerClip (clipBasse, PluginProcessor::roleBasse, "Glisser la basse",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle de la basse en clip (voix grave, accords tenus).");
    preparerClip (clipAccords, PluginProcessor::roleAccords, "Glisser les accords",
                  "À tirer vers une piste MIDI du DAW : dépose le cycle des accords en clip (trois voix du haut, accords tenus).");

    addAndMakeVisible (cycle);
    addAndMakeVisible (temoin);
    addAndMakeVisible (clipBasse);
    addAndMakeVisible (clipAccords);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (docs/PIEGES.md, Interface).
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (largeurMin, hauteurMin, 1600, 1200);
    setSize (width, height);
    ready = true;

    dernierEtat = etat();
    startTimerHz (8);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

juce::String PluginEditor::etat() const
{
    const auto& commun = partage();
    const int instances = commun.instances.load();
    const int chefs = commun.chefs.load();
    const bool chef = juce::roundToInt (processor.apvts.getRawParameterValue ("mode")->load()) == 0;

    juce::String texte;
    if (chef)
        texte << "Chef : " << juce::String (juce::jmax (0, instances - juce::jmax (1, chefs))) << " pupitre(s) vu(s)";
    else if (processor.vuChefPresent.load())
        texte << "Pupitre : suit le chef";
    else
        texte << juce::String::fromUTF8 ("Pupitre : AUCUN chef vu dans ce processus, silence");
    if (chefs > 1)
        texte << " - attention, " << juce::String (chefs) << juce::String::fromUTF8 (" chefs : les pupitres suivent le premier déclaré");
    texte << " - " << juce::String (instances) << " instance(s)";

    // Le chef : le message si la derniere composition a echoue (la table d'avant reste).
    if (chef)
    {
        const auto erreur = processor.chef().erreur();
        if (! erreur.empty())
            texte << juce::String::fromUTF8 (" - composition impossible : ") << juce::String::fromUTF8 (erreur.c_str());
    }

    if (processor.vuLecture.load())
        texte << " - " << juce::String (processor.vuBpm.load(), 1) << " BPM";
    else
        texte << juce::String::fromUTF8 (" - à l'arrêt : lance la lecture du DAW");
    return texte;
}

void PluginEditor::timerCallback()
{
    const auto nouveau = etat();
    if (nouveau != dernierEtat)
    {
        dernierEtat = nouveau;
        repaint();
    }
}

void PluginEditor::paint (juce::Graphics& g)
{
    namespace c = droz::ui::colours;
    g.fillAll (c::background);

    auto area = droz::ui::drawHeader (g, getLocalBounds(), "Compost", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, dernierEtat);

    droz::ui::drawPanel (g, cadre, juce::String::fromUTF8 ("Pupitre"));
    static const char* const noms[4] = { "Mode", "Rôle", "Tonique", "Sortie" };
    g.setColour (c::dim);
    g.setFont (droz::ui::caps (9.0f));
    for (int i = 0; i < 4; ++i)
        g.drawText (droz::ui::upper (juce::String::fromUTF8 (noms[i])), libelles[i], juce::Justification::centredLeft);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }

    namespace m = droz::ui::metrics;
    auto area = getLocalBounds();
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area = area.reduced (m::margin);

    cadre = area.removeFromBottom (m::knobHeight + 2 * m::gap + 18);
    area.removeFromBottom (m::gap);
    cycle.setBounds (area);

    auto interieur = cadre.reduced (m::gap);
    interieur.removeFromTop (18); // titre du cadre
    temoin.setBounds (interieur.removeFromRight (m::knobWidth));
    interieur.removeFromRight (m::gap);

    auto haut = interieur.removeFromTop (14 + m::row);
    juce::ComboBox* menus[4] = { &mode, &role, &tonique, &sortie };
    const int largeur = (haut.getWidth() - 3 * m::gap) / 4;
    for (int i = 0; i < 4; ++i)
    {
        auto colonne = haut.removeFromLeft (largeur);
        haut.removeFromLeft (m::gap);
        libelles[i] = colonne.removeFromTop (14);
        menus[i]->setBounds (colonne);
    }
    interieur.removeFromTop (m::gap);
    auto bas = interieur.removeFromTop (m::row);
    clipBasse.setBounds (bas.removeFromLeft (largeur));
    bas.removeFromLeft (m::gap);
    clipAccords.setBounds (bas.removeFromLeft (largeur));
}
