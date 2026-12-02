#include "PluginEditor.h"

namespace
{
constexpr int largeurMin = 560, hauteurMin = 360;
}

//==============================================================================
void Grille::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    namespace c = droz::ui::colours;
    namespace m = droz::ui::metrics;

    const bool lecture = processor.vuLecture.load();
    const double ppq = processor.vuPpq.load();
    const int tonique = processor.vuTonique.load();
    const int roleCourant = juce::roundToInt (processor.apvts.getRawParameterValue ("role")->load());
    const bool tous = juce::roundToInt (processor.apvts.getRawParameterValue ("sortie")->load()) == 1;

    const auto pasCourant = static_cast<std::int64_t> (std::floor (ppq * 4.0));
    const std::int64_t debutMesure = lecture && pasCourant >= 0 ? pasCourant - pasCourant % compost_essai::pasParMesure : 0;
    const int colonneCourante = lecture && pasCourant >= 0 ? static_cast<int> (pasCourant % compost_essai::pasParMesure) : -1;

    auto zone = area.reduced (static_cast<float> (m::gap));
    // Les quatre motifs de l'essai 0.0.x (src/Motifs.h), remplaces par la lecture de la table du chef a l'etape 3.
    const juce::String noms[] = { "Basse", "Accords", juce::String::fromUTF8 ("Arpège"), juce::String::fromUTF8 ("Mélodie") };
    const float largeurNoms = 72.0f;
    const float hauteurLigne = zone.getHeight() / static_cast<float> (compost_essai::nbRoles);
    const float largeurPas = (zone.getWidth() - largeurNoms) / static_cast<float> (compost_essai::pasParMesure);

    for (int r = 0; r < compost_essai::nbRoles; ++r)
    {
        const bool actif = tous || r == roleCourant;
        auto ligne = zone.withY (zone.getY() + hauteurLigne * static_cast<float> (r)).withHeight (hauteurLigne);

        g.setColour (actif ? c::text : c::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (droz::ui::upper (noms[r]), ligne.removeFromLeft (largeurNoms), juce::Justification::centredLeft);

        for (int p = 0; p < compost_essai::pasParMesure; ++p)
        {
            const auto caseDuPas = juce::Rectangle<float> (ligne.getX() + largeurPas * static_cast<float> (p), ligne.getY(),
                                                           largeurPas, hauteurLigne).reduced (2.0f, 4.0f);
            const bool joue = compost_essai::motif (r, debutMesure + p, tonique).n > 0;
            if (joue && actif && p == colonneCourante)
                g.setColour (c::accent);
            else if (joue)
                g.setColour (actif ? c::text : c::line);
            else
                g.setColour (c::background);
            g.fillRoundedRectangle (caseDuPas, m::corner);
        }
    }

    // Tete de lecture : un filet orange sous la colonne en cours.
    if (colonneCourante >= 0)
    {
        g.setColour (c::accent);
        g.fillRect (zone.getX() + largeurNoms + largeurPas * static_cast<float> (colonneCourante) + 2.0f,
                    zone.getBottom() - m::stroke, largeurPas - 4.0f, m::stroke);
    }
}

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      grille (p),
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
    remplir (tonique, "tonique", "Tonique de la progression. Sur un pupitre, elle ne sert que si aucun chef n'est vu.", toniqueAttache);
    remplir (sortie, "sortie", "Son rôle : un seul motif. Tous les rôles : les quatre motifs à la fois, canaux 1 à 4.", sortieAttache);

    clip.setButtonText (droz::ui::upper (juce::String::fromUTF8 ("Glisser le clip")));
    clip.setTooltip (juce::String::fromUTF8 ("À tirer vers une piste MIDI du DAW : dépose 4 mesures du rôle en clip."));
    clip.tirer = [this]
    {
        const auto fichier = processor.ecrireClip();
        if (fichier.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ fichier.getFullPathName() }, false, &clip);
    };

    addAndMakeVisible (grille);
    addAndMakeVisible (temoin);
    addAndMakeVisible (clip);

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
    const auto notes = PluginProcessor::nomsDesNotes();
    const auto& commun = partage();
    const int instances = commun.instances.load();
    const int chefs = commun.chefs.load();
    const bool chef = juce::roundToInt (processor.apvts.getRawParameterValue ("mode")->load()) == 0;
    const auto ton = notes[juce::jlimit (0, 11, processor.vuTonique.load())];

    juce::String texte;
    if (chef)
        texte << "Chef, tonique " << ton << " : " << juce::String (juce::jmax (0, instances - juce::jmax (1, chefs))) << " pupitre(s) vu(s)";
    else if (processor.vuChefPresent.load())
        texte << "Pupitre : chef vu, tonique " << ton << juce::String::fromUTF8 (" reçue du chef");
    else
        texte << "Pupitre : AUCUN chef vu dans ce processus, tonique locale " << ton;
    if (chefs > 1)
        texte << " - attention, " << juce::String (chefs) << " chefs";
    texte << " - " << juce::String (instances) << " instance(s)";

    // Le chef : sa progression, ou le message si la derniere composition a echoue (la table d'avant reste).
    if (chef)
    {
        const auto erreur = processor.chef().erreur();
        const auto table = processor.chef().derniere();
        if (! erreur.empty())
            texte << juce::String::fromUTF8 (" - composition impossible : ") << juce::String::fromUTF8 (erreur.c_str());
        else if (table.cases > 0)
        {
            texte << " - cycle :";
            for (int i = 0; i < table.cases; ++i)
                texte << " " << juce::String::fromUTF8 (table.chiffrages[i]);
        }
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

    droz::ui::drawPanel (g, cadre, juce::String::fromUTF8 ("Essai de routage"));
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
    grille.setBounds (area);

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
    clip.setBounds (interieur.removeFromTop (m::row).withWidth (juce::jmin (interieur.getWidth(), 2 * largeur + m::gap)));
}
