#include "PluginEditor.h"

namespace
{
namespace m = droz::ui::metrics;
namespace couleurs = droz::ui::colours;

juce::String texte (const char* utf8) { return juce::String::fromUTF8 (utf8); }

// Le milieu, entre les deux roseaux : quatre colonnes.
constexpr int gauche = 296, largeurColonne = 127, largeurMilieu = 4 * largeurColonne;
constexpr int yChoix = 60, yEcran = 100, hauteurEcran = 204, yRangee1 = 318, yRangee2 = 446, yBas = 578;
}

//==============================================================================
void EcranSouffle::rafraichir()
{
    const auto lire = [] (const std::atomic<float>& v) { const float x = v.load (std::memory_order_relaxed); return std::isfinite (x) ? x : 0.0f; };
    const float souffle = juce::jlimit (0.0f, 1.0f, lire (processor.souffle));
    const float leRoulis = juce::jlimit (0.0f, 1.0f, lire (processor.roulis)), leTangage = juce::jlimit (-1.0f, 1.0f, lire (processor.tangage));
    const float leGlisse = lire (processor.tempsDeGlisse);
    const int leMessage = processor.souffleRecu.load (std::memory_order_relaxed) || souffle > 0.0f ? 0 : processor.auClavier() ? 2 : 1;

    bool bouge = ! juce::exactlyEqual (leRoulis, roulis) || ! juce::exactlyEqual (leTangage, tangage) || ! juce::exactlyEqual (leGlisse, glisse)
              || leMessage != message || std::abs (souffle - trace[0]) > 0.001f;
    for (size_t i = trace.size() - 1; i > 0; --i)
    {
        bouge = bouge || std::abs (trace[i] - trace[i - 1]) > 0.001f;
        trace[i] = trace[i - 1];
    }
    trace[0] = souffle;
    roulis = leRoulis;
    tangage = leTangage;
    glisse = leGlisse;
    message = leMessage;
    if (bouge)
        repaint();
}

void EcranSouffle::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    auto gestes = area.removeFromBottom (44.0f);

    // La colonne d'air, vue de cote : symetrique en haut et en bas, a gauche et a droite.
    const auto centre = area.getCentre();
    const float demi = area.getHeight() * 0.5f - 10.0f, demiLargeur = area.getWidth() * 0.5f;
    if (message > 0)
    {
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (texte (message == 2 ? "Sans souffle : la vélocité le remplace" : "En attente du souffle (CC 11, CC 2 ou pression)"),
                    area.withHeight (area.getHeight() * 0.4f), juce::Justification::centred, true);
    }
    const auto place = [&] (int rang, float sens)
    {
        const auto i = (size_t) std::abs (rang);
        const float loin = (float) i / (float) (trace.size() - 1);
        // En s'eloignant, l'air se disperse : la trace rejoint le fil juste avant les roseaux.
        const float h = demi * trace[i] * (1.0f - loin * loin);
        return juce::Point<float> (centre.x + (rang < 0 ? -1.0f : 1.0f) * loin * demiLargeur, centre.y + sens * h);
    };
    const int bout = (int) trace.size() - 1;
    juce::Path air, haut, bas;
    haut.startNewSubPath (place (-bout, -1.0f));
    bas.startNewSubPath (place (-bout, 1.0f));
    air.startNewSubPath (place (-bout, -1.0f));
    for (int i = 1 - bout; i <= bout; ++i)
    {
        haut.lineTo (place (i, -1.0f));
        bas.lineTo (place (i, 1.0f));
        air.lineTo (place (i, -1.0f));
    }
    for (int i = bout; i >= -bout; --i)
        air.lineTo (place (i, 1.0f));
    air.closeSubPath();
    g.setColour (couleurs::panel);
    g.fillPath (air);
    g.setColour (couleurs::valeur);
    g.strokePath (haut, juce::PathStrokeType (m::stroke));
    g.strokePath (bas, juce::PathStrokeType (m::stroke));
    const float souffle = trace[0];
    if (souffle > 0.0f)
    {
        g.setColour (couleurs::accent);
        g.fillRect (juce::Rectangle<float> (m::stroke, 2.0f * demi * souffle).withCentre (centre));
    }

    // Les gestes : une piste, un repere a sa place, en orange des qu'il quitte son repos.
    const auto geste = [&g] (juce::Rectangle<float> zone, const juce::String& nom, const juce::String& valeur, float ou, float repos)
    {
        auto ligne = zone.removeFromTop (20.0f);
        g.setColour (couleurs::dim);
        g.setFont (droz::ui::policeLibelle (9.0f));
        g.drawText (droz::ui::libelle (nom), ligne, juce::Justification::centredLeft, true);
        g.setColour (couleurs::text);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (valeur, ligne, juce::Justification::centredRight, true);
        const float y = zone.getY() + 10.0f;
        zone = zone.reduced (5.0f, 0.0f);
        g.setColour (couleurs::line);
        g.fillRect (juce::Rectangle<float> (zone.getX(), y - 1.0f, zone.getWidth(), m::stroke));
        g.fillRect (juce::Rectangle<float> (zone.getX() + repos * zone.getWidth() - 1.0f, y - 5.0f, 2.0f, 10.0f));
        g.setColour (std::abs (ou - repos) > 0.005f ? couleurs::accent : couleurs::dim);
        g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ zone.getX() + ou * zone.getWidth(), y }));
    };
    const auto aGauche = gestes.removeFromLeft ((gestes.getWidth() - 40.0f) * 0.5f);
    gestes.removeFromLeft (40.0f);
    geste (aGauche, texte ("Roulis, glissé"), juce::String (juce::roundToInt (1000.0f * glisse)) + " ms", roulis, 0.0f);
    geste (gestes, "Tangage, timbre", (tangage > 0.0f ? "+" : "") + juce::String (juce::roundToInt (100.0f * tangage)) + " %", 0.5f + 0.5f * tangage, 0.5f);
}

//==============================================================================
void PluginEditor::Contenu::paint (juce::Graphics& g)
{
    auto area = droz::ui::drawHeader (g, getLocalBounds(), texte (JucePlugin_Name), JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, aide);
    for (const auto& l : libelles)
        if (l.page == page)
        {
            g.setColour (l.titre ? couleurs::text : couleurs::dim);
            g.setFont (droz::ui::body (l.titre ? 15.0f : 12.0f));
            g.drawText (l.texte, l.zone, juce::Justification::centredLeft, true);
        }
}

void PluginEditor::titre (int page, int colonne, int colonnes, int y, const char* nom, const char* precision)
{
    const auto t = texte (nom);
    const int x = gauche + colonne * largeurColonne, l = juce::GlyphArrangement::getStringWidthInt (droz::ui::body (15.0f), t) + 10;
    contenu.libelles.add ({ { x, y, l, 20 }, t, true, page });
    contenu.libelles.add ({ { x + l, y + 1, colonnes * largeurColonne - l, 20 }, texte (precision), false, page });
}

void PluginEditor::rangee (int page, int colonne, int y, std::initializer_list<Reglage> reglages)
{
    for (const auto& r : reglages)
    {
        auto* p = potards.add (new droz::ui::Knob (texte (r.nom), texte (r.bulle), texte (r.suffixe)));
        contenu.addChildComponent (p);
        parPage[(size_t) page].add (p);
        p->setBounds (gauche + colonne++ * largeurColonne + (largeurColonne - m::knobWidth) / 2, y, m::knobWidth, 98);
        liens.add (new juce::AudioProcessorValueTreeState::SliderAttachment (processor.apvts, r.id, p->slider));
        // « 50 % » plutot que « 50.0 % ». La saisie passe toujours par le parametre.
        if (auto lire = p->slider.textFromValueFunction)
            p->slider.textFromValueFunction = [lire] (double v) {
                const auto t = lire (v);
                return t.containsOnly ("-0123456789.") && t.containsChar ('.') ? t.trimCharactersAtEnd ("0").trimCharactersAtEnd (".") : t;
            };
        p->slider.updateText();
    }
}

void PluginEditor::boutons (int page, juce::Rectangle<int> zone, const char* id, const juce::StringArray& noms, const juce::StringArray& bulles)
{
    juce::Array<int> rangs;
    for (int i = 0; i < noms.size(); ++i)
        rangs.add (i);
    auto* b = choix.add (new droz::ui::Boutons (*processor.apvts.getParameter (id), noms, rangs, bulles));
    contenu.addChildComponent (b);
    parPage[(size_t) page].add (b);
    b->setBounds (zone);
}

void PluginEditor::montrerPage (int page)
{
    page = juce::jlimit (0, nombreDePages - 1, page);
    processor.page = page;
    contenu.page = page;
    contenu.aide = texte (page == 0 ? "Souffle : volume et ouverture. Roulis : glissé. Tangage : timbre. Au milieu, les potards laissent le son tel quel. Double-clic : valeur par défaut."
                                    : "Le profil décrit ton instrument et ton jeu. Changer de son n'y touche pas.");
    for (int i = 0; i < nombreDePages; ++i)
    {
        for (auto* c : parPage[(size_t) i])
            c->setVisible (i == page);
        onglets[i]->setToggleState (i == page, juce::dontSendNotification);
    }
    contenu.repaint();
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      ecran (p)
{
    addAndMakeVisible (contenu);
    contenu.setSize (largeurBase, hauteurBase);
    contenu.addAndMakeVisible (roseaux);
    roseaux.setBounds (8, m::header + 6, largeurBase - 16, hauteurBase - m::footer - m::header - 6);
    contenu.addAndMakeVisible (ecran);
    ecran.setBounds (gauche, yEcran, largeurMilieu, hauteurEcran);

    // Les deux pages, de part et d'autre du nom.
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
        onglet->setBounds (i == 0 ? gauche : gauche + largeurMilieu - 120, (m::header - 1 - m::row) / 2, 120, m::row);
        contenu.addAndMakeVisible (onglet);
    }

    const juce::Rectangle<int> zoneChoix (gauche, yChoix, largeurMilieu, 28);

    // --- Jouer
    boutons (0, zoneChoix, "son", { texte ("Flûte"), "Lead chaud", "Lead psy" },
             { texte ("Le son de départ : rond, presque pur. Les potards au milieu le laissent tel quel."),
               texte ("Le son de départ : épais et doux. Les potards au milieu le laissent tel quel."),
               texte ("Le son de départ : vif et mordant. Les potards au milieu le laissent tel quel.") });
    titre (0, 0, 4, yRangee1, "Le son", "autour de celui choisi en haut");
    rangee (0, 0, yRangee1 + 24, { { "timbre", "Timbre", "La forme de l'onde, du plus pur au plus riche.", " %" },
                                   { "eclat", "Éclat", "Du sourd au brillant, à souffle égal.", " %" },
                                   { "epaisseur", "Épaisseur", "À zéro, un seul oscillateur. En montant, sept se désaccordent : le son s'élargit et bat.", " %" },
                                   { "chaleur", "Chaleur", "La saturation, du propre au gras.", " %" } });
    titre (0, 0, 3, yRangee2, "Les gestes", "souffle, roulis, tangage");
    rangee (0, 0, yRangee2 + 24, { { "ouverture", "Ouverture", "De combien le souffle ouvre le filtre. À zéro, il ne joue que sur le volume.", " %" },
                                   { "glisse", "Glissé", "Le glissé le plus long, roulis à fond. Roulis à plat, c'est « Au repos » (page Profil).", " ms" },
                                   { "tangage", "Tangage", "De combien pencher l'instrument change le timbre. À l'horizontale, rien ne change.", " %" } });
    titre (0, 3, 1, yRangee2, "Sortie", "");
    rangee (0, 3, yRangee2 + 24, { { "volume", "Volume", "Niveau de sortie.", " dB" } });

    // --- Profil
    boutons (1, zoneChoix, "souffle_source", { "Automatique", "CC 11", "CC 2", "Pression", "Clavier" },
             { "Le souffle est le premier message qui en porte.", texte ("Le souffle arrive en CC 11."), texte ("Le souffle arrive en CC 2."),
               texte ("Le souffle arrive en pression de canal."), texte ("Sans souffle : la vélocité le remplace, pour essayer au clavier.") });
    titre (1, 0, 2, yRangee1, "Souffle", "la réponse");
    rangee (1, 0, yRangee1 + 24, { { "souffle_courbe", "Courbe", "Plus haut : un souffle doux donne déjà du son. Plus bas : il faut pousser.", " %" },
                                   { "souffle_lissage", "Lissage", "Efface les marches du souffle. Trop haut, les attaques mollissent.", " ms" } });
    titre (1, 2, 2, yRangee1, "Tangage", "le timbre");
    rangee (1, 2, yRangee1 + 24, { { "tangage_zone", "Zone neutre", "La zone autour de l'horizontale où le tangage ne fait rien.", " %" },
                                   { "cc_timbre", "CC", "Le contrôleur qui porte le tangage. Sylphyo : 75.", "" } });
    titre (1, 0, 3, yRangee2, "Roulis", "le glissé");
    rangee (1, 0, yRangee2 + 24, { { "glisse_min", "Au repos", "Le glissé le plus court, roulis à plat : un lien propre entre deux notes.", " ms" },
                                   { "glisse_courbe", "Course", "Plus haut : le long glissé n'arrive qu'en fin de course du roulis.", " %" },
                                   { "cc_glisse", "CC", "Le contrôleur qui porte le roulis. Sylphyo : 76.", "" } });
    titre (1, 3, 1, yRangee2, "Hauteur", "");
    rangee (1, 3, yRangee2 + 24, { { "molette", "Pitch-bend", "L'étendue du pitch-bend, en demi-tons. La même que dans l'instrument.", " dt" } });
    boutons (1, { gauche, yBas, 3 * largeurColonne - 14, m::row }, "roulis_repos", { texte ("Roulis à plat : 0"), texte ("Roulis à plat : 64") },
             { texte ("Instrument à plat, le roulis envoie 0."), texte ("Instrument à plat, le roulis envoie 64 : il est réglé en bidirectionnel.") });

    garder.setButtonText ("Garder ce profil");
    garder.setTooltip (texte ("Les prochains Roseau posés sur cet ordinateur partiront avec ce profil. Un projet déjà enregistré garde le sien."));
    garder.onClick = [this]
    {
        contenu.aide = texte (processor.garderProfil() ? "Profil gardé : les prochains Roseau partiront avec."
                                                       : "Le profil n'a pas pu s'écrire sur le disque.");
        contenu.repaint();
    };
    garder.setBounds (gauche + 3 * largeurColonne, yBas, largeurColonne, m::row);
    contenu.addChildComponent (garder);
    parPage[1].add (&garder);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);
    montrerPage (processor.page.load());

    // Lire la taille gardee AVANT setResizeLimits : il redimensionne la fenetre (encore vide) au minimum,
    // et resized() ecraserait la taille gardee. Piege verifie par le test "interface".
    int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    if (width <= 0 || height <= 0)
    {
        // Premiere ouverture : la taille de base, ou moins si l'ecran est petit.
        float echelle = 1.0f;
        if (const auto* affichage = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            echelle = juce::jlimit (0.5f, 1.0f, juce::jmin ((float) affichage->userBounds.getWidth() * 0.9f / (float) largeurBase,
                                                              (float) affichage->userBounds.getHeight() * 0.85f / (float) hauteurBase));
        width = juce::roundToInt ((float) largeurBase * echelle);
        height = juce::roundToInt ((float) hauteurBase * echelle);
    }
    setResizable (true, true);
    setResizeLimits (largeurBase / 2, hauteurBase / 2, largeurBase * 2, hauteurBase * 2);
    if (auto* contrainte = getConstrainer())
        contrainte->setFixedAspectRatio ((double) largeurBase / (double) hauteurBase);
    setSize (width, height);
    ready = true;
    processor.editorWidth = getWidth();
    processor.editorHeight = getHeight();
    rafraichir();
    startTimerHz (30);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PluginEditor::rafraichir()
{
    ecran.rafraichir();
    roseaux.rafraichir (processor.souffle.load (std::memory_order_relaxed), processor.tangage.load (std::memory_order_relaxed));
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);
}

void PluginEditor::resized()
{
    if (ready && ! hote.ajuste())
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    const float s = droz::ui::scaleFor (getLocalBounds(), largeurBase, hauteurBase);
    contenu.setTransform (juce::AffineTransform::scale (s).translated (((float) getWidth() - s * (float) largeurBase) * 0.5f,
                                                                       ((float) getHeight() - s * (float) hauteurBase) * 0.5f));
}
