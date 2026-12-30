#include "PluginEditor.h"

namespace
{
namespace m = droz::ui::metrics;
namespace couleurs = droz::ui::colours;

juce::String texte (const char* utf8) { return juce::String::fromUTF8 (utf8); }
}

//==============================================================================
void EcranSouffle::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    trace[tete] = processor.souffle.load (std::memory_order_relaxed);
    tete = (tete + 1) % trace.size();
    const float souffle = trace[(tete + trace.size() - 1) % trace.size()];

    area = area.reduced (14.0f, 12.0f);
    auto gestes = area.removeFromRight (190.0f);
    area.removeFromRight (24.0f);

    // Le souffle : une matiere symetrique, comme une colonne d'air vue de cote.
    const float milieu = area.getCentreY(), demi = area.getHeight() * 0.46f;
    if (! processor.souffleRecu.load (std::memory_order_relaxed) && souffle <= 0.0f)
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (texte (processor.auClavier() ? "Sans souffle : la vélocité le remplace" : "En attente du souffle (CC 11, CC 2 ou pression)"), area.withHeight (area.getHeight() * 0.4f), juce::Justification::centred, true);
    }
    juce::Path haut, bas;
    for (size_t i = 0; i < trace.size(); ++i)
    {
        const float x = area.getX() + area.getWidth() * static_cast<float> (i) / static_cast<float> (trace.size() - 1);
        const float h = 1.0f + demi * trace[(tete + i) % trace.size()];
        if (i == 0)
        {
            haut.startNewSubPath (x, milieu - h);
            bas.startNewSubPath (x, milieu + h);
        }
        else
        {
            haut.lineTo (x, milieu - h);
            bas.lineTo (x, milieu + h);
        }
    }
    g.setColour (couleurs::text);
    g.strokePath (haut, juce::PathStrokeType (m::stroke));
    g.setColour (couleurs::dim);
    g.strokePath (bas, juce::PathStrokeType (m::stroke));
    const float rayon = 4.0f + 6.0f * souffle;
    g.setColour (couleurs::accent);
    g.fillEllipse (juce::Rectangle<float> (rayon * 2.0f, rayon * 2.0f).withCentre ({ area.getRight(), milieu - 1.0f - demi * souffle }));

    // Les gestes : une piste, un point orange a sa place.
    const auto geste = [&g] (juce::Rectangle<float> zone, const juce::String& nom, const juce::String& valeur, float place, float repos)
    {
        auto ligne = zone.removeFromTop (18.0f);
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (droz::ui::upper (nom), ligne, juce::Justification::centredLeft, true);
        g.setColour (couleurs::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (valeur, ligne, juce::Justification::centredRight, true);
        const float y = zone.getY() + 12.0f;
        g.setColour (couleurs::line);
        g.fillRect (juce::Rectangle<float> (zone.getX(), y - 1.0f, zone.getWidth(), m::stroke));
        g.setColour (couleurs::dim);
        g.fillRect (juce::Rectangle<float> (zone.getX() + repos * (zone.getWidth() - 2.0f), y - 5.0f, 2.0f, 10.0f));
        g.setColour (couleurs::accent);
        g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ zone.getX() + place * zone.getWidth(), y }));
    };
    const float roulis = processor.roulis.load (std::memory_order_relaxed), tangage = processor.tangage.load (std::memory_order_relaxed);
    const int ms = juce::roundToInt (1000.0f * processor.tempsDeGlisse.load (std::memory_order_relaxed));
    geste (gestes.removeFromTop (gestes.getHeight() * 0.5f), texte ("Glissé"), juce::String (ms) + " ms", roulis, 0.0f);
    geste (gestes, "Tangage", (tangage > 0.0f ? "+" : "") + juce::String (juce::roundToInt (100.0f * tangage)) + " %", 0.5f + 0.5f * tangage, 0.5f);
}

//==============================================================================
void PluginEditor::Contenu::paint (juce::Graphics& g)
{
    auto area = droz::ui::drawHeader (g, getLocalBounds(), texte (JucePlugin_Name), JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, aide);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    for (int i = 0; i < titres.size(); ++i)
        if (pages[i] == page)
            g.drawText (droz::ui::upper (titres[i]), zones[i], juce::Justification::centredLeft, true);
}

void PluginEditor::ajouterPotard (int page, const char* id, const char* nom, const char* bulle, const char* suffixe)
{
    auto* potard = potards.add (new droz::ui::Knob (texte (nom), texte (bulle), texte (suffixe)));
    contenu.addChildComponent (potard);
    pagesPotards.add (page);
    liensPotards.add (new LienPotard (processor.apvts, id, potard->slider));
}

void PluginEditor::ajouterChoix (int page, const char* id, const char* nom, const char* bulle)
{
    auto* menu = choix.add (new juce::ComboBox());
    if (auto* parametre = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter (id)))
        menu->addItemList (parametre->choices, 1);
    menu->setTooltip (texte (bulle));
    contenu.addChildComponent (menu);
    contenu.titres.add (texte (nom));
    contenu.pages.add (page);
    liensChoix.add (new LienChoix (processor.apvts, id, *menu));
}

void PluginEditor::montrerPage (int page)
{
    page = juce::jlimit (0, nombreDePages - 1, page);
    processor.page = page;
    contenu.page = page;
    contenu.aide = texte (page == 0 ? "Souffle : volume et ouverture. Roulis : glissé. Tangage : timbre. Au milieu, les potards laissent le son tel quel."
                                    : "Le profil décrit ton instrument et ton jeu. Changer de son n'y touche pas.");
    for (int i = 0; i < potards.size(); ++i)
        potards[i]->setVisible (pagesPotards[i] == page);
    for (int i = 0; i < choix.size(); ++i)
        choix[i]->setVisible (contenu.pages[i] == page);
    for (int i = 0; i < onglets.size(); ++i)
        onglets[i]->setToggleState (i == page, juce::dontSendNotification);
    garder.setVisible (page == 1);
    contenu.repaint();
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      ecran (p)
{
    addAndMakeVisible (contenu);
    contenu.addAndMakeVisible (ecran);

    static const char* const noms[nombreDePages] = { "Jouer", "Profil" };
    static const char* const bulles[nombreDePages] = { "Le son, et ce que les gestes en font.",
                                                       "L'instrument et le joueur : source du souffle, courbes, étendues." };
    for (int i = 0; i < nombreDePages; ++i)
    {
        auto* onglet = onglets.add (new juce::TextButton (texte (noms[i])));
        onglet->setTooltip (texte (bulles[i]));
        onglet->setClickingTogglesState (true);
        onglet->setRadioGroupId (1);
        onglet->onClick = [this, i] { if (onglets[i]->getToggleState()) montrerPage (i); };
        contenu.addAndMakeVisible (onglet);
    }

    ajouterChoix (0, "son", "Son", "Le son de départ. Les potards au milieu le laissent tel quel.");
    ajouterPotard (0, "ouverture", "Ouverture", "De combien le souffle ouvre le filtre. À zéro, il ne joue que sur le volume.", " %");
    ajouterPotard (0, "eclat", "Éclat", "Du sourd au brillant, à souffle égal.", " %");
    ajouterPotard (0, "timbre", "Timbre", "La forme de l'onde, du plus pur au plus riche.", " %");
    ajouterPotard (0, "epaisseur", "Épaisseur", "À zéro, un seul oscillateur. En montant, sept se désaccordent : le son s'élargit et bat.", " %");
    ajouterPotard (0, "chaleur", "Chaleur", "La saturation, du propre au gras.", " %");
    ajouterPotard (0, "glisse", "Glissé", "Le glissé le plus long, roulis à fond. Roulis à plat, c'est « Au repos » (page Profil).", " ms");
    ajouterPotard (0, "tangage", "Tangage", "De combien pencher l'instrument change le timbre. À l'horizontale, rien ne change.", " %");
    ajouterPotard (0, "volume", "Volume", "Niveau de sortie.", " dB");

    ajouterChoix (1, "souffle_source", "Souffle", "D'où vient le souffle. Automatique : le premier message qui en porte. Sans souffle : la vélocité le remplace, pour essayer au clavier.");
    ajouterChoix (1, "roulis_repos", "Repos du roulis", "Ce que le roulis envoie instrument à plat : 0, ou 64 s'il est réglé en bidirectionnel.");
    ajouterPotard (1, "souffle_courbe", "Courbe", "Plus haut : un souffle doux donne déjà du son. Plus bas : il faut pousser.", " %");
    ajouterPotard (1, "souffle_lissage", "Lissage", "Efface les marches du souffle. Trop haut, les attaques mollissent.", " ms");
    ajouterPotard (1, "glisse_min", "Au repos", "Le glissé le plus court, roulis à plat : un lien propre entre deux notes.", " ms");
    ajouterPotard (1, "glisse_courbe", "Course", "Plus haut : le long glissé n'arrive qu'en fin de course du roulis.", " %");
    ajouterPotard (1, "tangage_zone", "Zone", "La zone neutre autour de l'horizontale, où le tangage ne fait rien.", " %");
    ajouterPotard (1, "molette", "Bend", "L'étendue du pitch-bend, en demi-tons. La même que dans l'instrument.", " dt");
    ajouterPotard (1, "cc_glisse", "CC roulis", "Le contrôleur qui porte le roulis. Sylphyo : 76.", "");
    ajouterPotard (1, "cc_timbre", "CC tangage", "Le contrôleur qui porte le tangage. Sylphyo : 75.", "");

    garder.setButtonText ("Garder ce profil");
    garder.setTooltip (texte ("Les prochains Roseau posés sur cet ordinateur partiront avec ce profil. Un projet déjà enregistré garde le sien."));
    garder.onClick = [this]
    {
        contenu.aide = texte (processor.garderProfil() ? "Profil gardé : les prochains Roseau partiront avec."
                                                       : "Le profil n'a pas pu s'écrire sur le disque.");
        contenu.repaint();
    };
    contenu.addChildComponent (garder);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    contenu.setSize (largeurBase, hauteurBase);
    {
        const int largeur = largeurBase - 2 * m::margin;
        int y = m::header + m::gap;
        ecran.setBounds (m::margin, y, largeur, 140);
        y += 140 + m::gap;

        const int largeurOnglet = (largeur - m::gap) / nombreDePages;
        for (int i = 0; i < nombreDePages; ++i)
            onglets[i]->setBounds (m::margin + i * (largeurOnglet + m::gap), y, largeurOnglet, m::row);
        y += m::row + m::gap + 4;

        const int yChoix = y + m::knobHeight + m::gap;
        constexpr int largeurChoix = 180;
        contenu.zones.resize (choix.size());
        for (int page = 0; page < nombreDePages; ++page)
        {
            const auto compter = [page] (const juce::Array<int>& pages) {
                int n = 0;
                for (const int laPage : pages)
                    n += laPage == page ? 1 : 0;
                return n;
            };
            int nombre = compter (pagesPotards);
            int x = (largeurBase - (nombre * m::knobWidth + (nombre - 1) * m::gap)) / 2;
            for (int i = 0; i < potards.size(); ++i)
                if (pagesPotards[i] == page)
                {
                    potards[i]->setBounds (x, y, m::knobWidth, m::knobHeight);
                    x += m::knobWidth + m::gap;
                }
            nombre = compter (contenu.pages) + (page == 1 ? 1 : 0); // le bouton « Garder ce profil » suit les menus
            x = (largeurBase - (nombre * largeurChoix + (nombre - 1) * m::gap)) / 2;
            for (int i = 0; i < choix.size(); ++i)
                if (contenu.pages[i] == page)
                {
                    contenu.zones.set (i, { x, yChoix, largeurChoix, 14 });
                    choix[i]->setBounds (x, yChoix + 14, largeurChoix, m::row);
                    x += largeurChoix + m::gap;
                }
            if (page == 1)
                garder.setBounds (x, yChoix + 14, largeurChoix, m::row);
        }
    }
    montrerPage (processor.page.load());

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (largeurBase * 4 / 5, hauteurBase * 4 / 5, largeurBase * 2, hauteurBase * 2);
    if (auto* contrainte = getConstrainer())
        contrainte->setFixedAspectRatio ((double) largeurBase / (double) hauteurBase);
    setSize (width, height);
    ready = true;
}

PluginEditor::~PluginEditor()
{
    setLookAndFeel (nullptr);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    const float s = droz::ui::scaleFor (getLocalBounds(), largeurBase, hauteurBase);
    contenu.setTransform (juce::AffineTransform::scale (s).translated (((float) getWidth() - s * (float) largeurBase) * 0.5f,
                                                                       ((float) getHeight() - s * (float) hauteurBase) * 0.5f));
}
