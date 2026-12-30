#include "PluginEditor.h"

#include <complex>

namespace
{
namespace m = droz::ui::metrics;
namespace couleurs = droz::ui::colours;

juce::String texte (const char* utf8) { return juce::String::fromUTF8 (utf8); }

/** Gain du filtre a une frequence, pour le dessin : memes formules que le moteur, en lineaire. */
float gainDuFiltre (humus::TypeFiltre type, float frequence, float coupure, float resonance)
{
    const std::complex<float> s (0.0f, frequence / coupure);
    if (type == humus::TypeFiltre::echelle)
    {
        const float k = humus::Moteur::retourDe (resonance);
        const auto etage = 1.0f / (1.0f + s);
        const auto quatre = etage * etage * etage * etage;
        return std::abs ((1.0f + humus::rattrapageEchelle * k) * quatre / (1.0f + k * quatre));
    }
    const float amortissement = humus::Moteur::amortissementDe (resonance);
    const auto bas = humus::Moteur::entreeDe (amortissement) / (s * s + amortissement * s + 1.0f);
    if (type == humus::TypeFiltre::passeBas)
        return std::abs (bas);
    return std::abs (type == humus::TypeFiltre::passeBande ? bas * s : bas * s * s);
}
}

//==============================================================================
void EcranHumus::draw (juce::Graphics& g, juce::Rectangle<float> area, double)
{
    const auto r = processor.lireReglages();
    area = area.reduced (12.0f, 10.0f);
    auto zoneOnde = area.removeFromLeft (area.getWidth() * 0.28f);
    area.removeFromLeft (16.0f);

    // La forme de l'onde, deux periodes : scie - melange * scie decalee (comme le moteur, sans la correction).
    {
        const float melange = juce::jmin (1.0f, 2.0f * r.forme);
        const float largeur = r.forme <= 0.5f ? 0.5f : 0.5f - (r.forme - 0.5f) * 0.9f;
        juce::Path onde;
        const int points = 240;
        for (int i = 0; i <= points; ++i)
        {
            const float t = std::fmod (2.0f * (float) i / (float) points + 0.5f, 1.0f);
            const float t2 = std::fmod (t + largeur, 1.0f);
            const float v = (2.0f * t - 1.0f) - melange * (2.0f * t2 - 1.0f);
            const float x = zoneOnde.getX() + zoneOnde.getWidth() * (float) i / (float) points;
            const float y = zoneOnde.getCentreY() - v * zoneOnde.getHeight() * 0.24f;
            if (i == 0)
                onde.startNewSubPath (x, y);
            else
                onde.lineTo (x, y);
        }
        g.setColour (couleurs::text);
        g.strokePath (onde, juce::PathStrokeType (m::stroke, juce::PathStrokeType::mitered));
    }

    // La courbe du filtre de 20 Hz a 20 kHz, sur 48 dB. En gris : ouverte a fond par le balayage. En blanc : au repos.
    const auto xDe = [&] (float frequence) { return area.getX() + area.getWidth() * std::log (frequence / 20.0f) / std::log (1000.0f); };
    const auto yDe = [&] (float gain) {
        const float db = juce::jlimit (-36.0f, 18.0f, juce::Decibels::gainToDecibels (gain, -60.0f));
        return area.getBottom() - area.getHeight() * (db + 36.0f) / 54.0f;
    };
    const auto courbe = [&] (float coupure) {
        juce::Path p;
        for (int i = 0; i <= 160; ++i)
        {
            const float f = 20.0f * std::pow (1000.0f, (float) i / 160.0f);
            const float y = yDe (gainDuFiltre (r.filtre, f, coupure, r.resonance));
            if (i == 0)
                p.startNewSubPath (xDe (f), y);
            else
                p.lineTo (xDe (f), y);
        }
        return p;
    };
    const float coupure = juce::jlimit (20.0f, 20000.0f, r.coupure);
    const float ouverte = juce::jlimit (20.0f, 20000.0f, coupure * std::exp2 (7.0f * r.balayage));
    g.setColour (couleurs::line);
    g.strokePath (courbe (ouverte), juce::PathStrokeType (m::stroke));
    g.setColour (couleurs::text);
    g.strokePath (courbe (coupure), juce::PathStrokeType (m::stroke));

    // Le point orange : la coupure. Il grossit avec le niveau de sortie.
    const float cible = juce::jlimit (0.0f, 1.0f, processor.niveauSortie.load (std::memory_order_relaxed) * 2.0f);
    niveau = cible > niveau ? cible : niveau * 0.85f;
    const float rayon = 4.0f + 6.0f * niveau;
    g.setColour (couleurs::accent);
    g.fillEllipse (juce::Rectangle<float> (rayon * 2.0f, rayon * 2.0f)
                       .withCentre ({ xDe (coupure), yDe (gainDuFiltre (r.filtre, coupure, coupure, r.resonance)) }));
}

//==============================================================================
void PluginEditor::Contenu::paint (juce::Graphics& g)
{
    // Texte accentue : toujours passer par fromUTF8, jamais une chaine brute dans juce::String.
    auto area = droz::ui::drawHeader (g, getLocalBounds(), texte ("Humus"), JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, texte ("Rôle Basse : une note à la fois. Glissé au-dessus de zéro : deux notes liées glissent sans réattaquer. Vélocité 100 et plus : accent."));
    droz::ui::drawPanel (g, cadreJeu, "Jeu");
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    for (int i = 0; i < titresChoix.size(); ++i)
        g.drawText (droz::ui::upper (titresChoix[i]), zonesTitres[i], juce::Justification::centredLeft, true);
}

void PluginEditor::ajouterPotard (const char* id, const char* nom, const char* bulle, const char* suffixe, bool enFacade)
{
    auto* potard = (enFacade ? facade : jeu).add (new Potard (texte (nom), texte (bulle), texte (suffixe)));
    contenu.addAndMakeVisible (potard);
    liensPotards.add (new LienPotard (processor.apvts, id, potard->slider));
}

void PluginEditor::ajouterChoix (const char* id, const char* nom, const char* bulle)
{
    auto* menu = choix.add (new juce::ComboBox());
    if (auto* parametre = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter (id)))
        menu->addItemList (parametre->choices, 1);
    menu->setTooltip (texte (bulle));
    contenu.addAndMakeVisible (menu);
    contenu.titresChoix.add (texte (nom));
    liensChoix.add (new LienChoix (processor.apvts, id, *menu));
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      ecran (p)
{
    addAndMakeVisible (contenu);
    contenu.addAndMakeVisible (ecran);

    // La facade : huit reglages, pas plus (docs/HABILLAGE.md). Les mots restent sobres jusqu'au theme (palier 5).
    ajouterPotard ("a_forme", "Forme", "De la dent de scie (pleine) au carré (creux) à 50 %, puis à l'impulsion fine (nasale).", " %", true);
    ajouterPotard ("a_epaisseur", "Épaisseur", "À zéro, un seul oscillateur. En montant, sept oscillateurs se désaccordent : le son s'élargit et bat.", " %", true);
    ajouterPotard ("f1_coupure", "Coupure", "Le son s'ouvre (clair) ou se ferme (sourd).", " Hz", true);
    ajouterPotard ("f1_resonance", "Résonance", "Le filtre chante à sa coupure. Tout en haut, le filtre en échelle siffle seul.", " %", true);
    ajouterPotard ("f1_env", "Balayage", "De combien le filtre s'ouvre à chaque note avant de retomber.", " %", true);
    ajouterPotard ("duree", "Durée", "Étire le geste : court et sec à gauche, long à droite.", " %", true);
    ajouterPotard ("saturation", "Saturation", "Du propre au tordu : le son grossit et gagne des aigus, à niveau à peu près égal.", " %", true);
    ajouterPotard ("volume", "Volume", "Niveau de sortie.", " dB", true);

    ajouterPotard ("glisse", "Glissé", "Le temps pour passer d'une note à la suivante. À zéro : chaque note repart.", " ms", false);
    ajouterPotard ("accent", "Accent", "La force des notes accentuées (vélocité 100 et plus) : plus fort, filtre plus ouvert et plus vif.", " %", false);
    ajouterPotard ("f1_suivi", "Suivi", "Le filtre s'ouvre avec la hauteur de la note. À 100 %, chaque note a la même couleur.", " %", false);

    ajouterChoix ("role", "Rôle", "Basse : une note à la fois, le grave reste au centre. Libre : huit notes en accord.");
    ajouterChoix ("geste", "Geste", "La façon dont la note naît et s'éteint. Frappé et Pincé s'éteignent seuls, Soufflé et Frotté montent en douceur, Tenu reste plein (le geste de l'acid).");
    ajouterChoix ("f1_type", "Filtre", "L'échelle sature et grogne. Les trois autres restent propres.");
    ajouterChoix ("glisse_mode", "Quand glisser", "Notes liées : seulement quand deux notes se chevauchent (le slide d'une 303). Toujours : chaque note glisse depuis la précédente.");
    ajouterChoix ("a_phase", "Départ d'onde", "Remis à zéro : chaque note a la même attaque (pour une basse). Libre : chaque note part ailleurs dans l'onde.");

    // Tous les controles ont le double-clic = valeur par defaut par leur lien au parametre.
    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Mise en place a la taille de base ; la fenetre met ensuite `contenu` a son echelle.
    contenu.setSize (largeurBase, hauteurBase);
    {
        int y = m::header + m::gap;
        ecran.setBounds (m::margin, y, largeurBase - 2 * m::margin, 112);
        y += 112 + m::gap;
        const int largeurRang = 8 * m::knobWidth + 7 * m::gap;
        int x = (largeurBase - largeurRang) / 2;
        for (auto* potard : facade)
        {
            potard->setBounds (x, y, m::knobWidth, m::knobHeight);
            x += m::knobWidth + m::gap;
        }
        y += m::knobHeight + m::gap;

        contenu.cadreJeu = { m::margin, y, largeurBase - 2 * m::margin, hauteurBase - m::footer - m::gap - y };
        auto interieur = contenu.cadreJeu.reduced (m::gap);
        interieur.removeFromTop (18);
        auto gauche = interieur.removeFromLeft (3 * m::knobWidth + 2 * m::gap);
        for (auto* potard : jeu)
        {
            potard->setBounds (gauche.removeFromLeft (m::knobWidth).withSizeKeepingCentre (m::knobWidth, m::knobHeight));
            gauche.removeFromLeft (m::gap);
        }
        // Les cinq choix : trois puis deux, titre au-dessus de chaque menu.
        interieur.removeFromLeft (2 * m::gap);
        const int largeurChoix = (interieur.getWidth() - 2 * m::gap) / 3;
        for (int i = 0; i < choix.size(); ++i)
        {
            const int colonne = i % 3, rang = i / 3;
            const juce::Rectangle<int> zone (interieur.getX() + colonne * (largeurChoix + m::gap), interieur.getY() + rang * 50,
                                             largeurChoix, 14 + m::row);
            contenu.zonesTitres.add (zone.withHeight (14));
            choix[i]->setBounds (zone.withTrimmedTop (14));
        }
    }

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
    // Ratio fixe : le contenu est dessine a sa taille de base puis mis a l'echelle (docs/PIEGES.md, « ratio fixe »).
    const float s = droz::ui::scaleFor (getLocalBounds(), largeurBase, hauteurBase);
    contenu.setTransform (juce::AffineTransform::scale (s).translated (((float) getWidth() - s * (float) largeurBase) * 0.5f,
                                                                       ((float) getHeight() - s * (float) hauteurBase) * 0.5f));
}
