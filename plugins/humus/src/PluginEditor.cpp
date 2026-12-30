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

    // L'onde de chaque couche, deux periodes, telle que la Forme et le Timbre la reglent (sans epaisseur).
    // La couche B dessous, en gris ; une couche a zero ne se dessine pas.
    {
        constexpr int points = 240;
        float periode[points / 2];
        const auto dessiner = [&] (const humus::ReglagesCouche& couche, juce::Colour couleur)
        {
            if (couche.niveau <= 0.0f)
                return;
            humus::Moteur::dessinerOnde (couche.moteur, couche.forme + r.timbre - 0.5f, periode, points / 2);
            juce::Path onde;
            for (int i = 0; i <= points; ++i)
            {
                const float x = zoneOnde.getX() + zoneOnde.getWidth() * (float) i / (float) points;
                const float y = zoneOnde.getCentreY() - periode[i % (points / 2)] * zoneOnde.getHeight() * 0.3f * std::sqrt (couche.niveau);
                if (i == 0)
                    onde.startNewSubPath (x, y);
                else
                    onde.lineTo (x, y);
            }
            g.setColour (couleur);
            g.strokePath (onde, juce::PathStrokeType (m::stroke, juce::PathStrokeType::mitered));
        };
        dessiner (r.b, couleurs::dim);
        dessiner (r.a, couleurs::text);
    }

    // La courbe des filtres de 20 Hz a 20 kHz, sur 54 dB, la ou l'Eclat les place.
    const auto xDe = [&] (float frequence) { return area.getX() + area.getWidth() * std::log (frequence / 20.0f) / std::log (1000.0f); };
    const auto yDe = [&] (float gain) {
        const float db = juce::jlimit (-36.0f, 18.0f, juce::Decibels::gainToDecibels (gain, -60.0f));
        return area.getBottom() - area.getHeight() * (db + 36.0f) / 54.0f;
    };
    const auto courbe = [&] (const humus::ReglagesFiltre& f, float coupure) {
        juce::Path p;
        for (int i = 0; i <= 160; ++i)
        {
            const float frequence = 20.0f * std::pow (1000.0f, (float) i / 160.0f);
            const float y = yDe (gainDuFiltre (f.type, frequence, coupure, f.resonance));
            if (i == 0)
                p.startNewSubPath (xDe (frequence), y);
            else
                p.lineTo (xDe (frequence), y);
        }
        return p;
    };
    const float eclat = std::exp2 ((r.eclat - 0.5f) * 8.0f);
    const float coupure = juce::jlimit (20.0f, 20000.0f, r.f1.coupure * eclat);
    const float ouverte = juce::jlimit (20.0f, 20000.0f, coupure * std::exp2 (7.0f * r.f1.balayage * (0.4f + 0.6f * r.energie)));
    g.setColour (couleurs::line);
    g.strokePath (courbe (r.f1, ouverte), juce::PathStrokeType (m::stroke));
    if (r.routage != humus::Routage::seul)
    {
        g.setColour (couleurs::dim);
        g.strokePath (courbe (r.f2, juce::jlimit (20.0f, 20000.0f, r.f2.coupure * eclat)), juce::PathStrokeType (m::stroke));
    }
    g.setColour (couleurs::text);
    g.strokePath (courbe (r.f1, coupure), juce::PathStrokeType (m::stroke));

    // Le point orange : la coupure du filtre 1. Il grossit avec le niveau de sortie.
    const float cible = juce::jlimit (0.0f, 1.0f, processor.niveauSortie.load (std::memory_order_relaxed) * 2.0f);
    niveau = cible > niveau ? cible : niveau * 0.85f;
    const float rayon = 4.0f + 6.0f * niveau;
    g.setColour (couleurs::accent);
    g.fillEllipse (juce::Rectangle<float> (rayon * 2.0f, rayon * 2.0f)
                       .withCentre ({ xDe (coupure), yDe (gainDuFiltre (r.f1.type, coupure, coupure, r.f1.resonance)) }));
}

//==============================================================================
void PluginEditor::Contenu::paint (juce::Graphics& g)
{
    // Texte accentue : toujours passer par fromUTF8, jamais une chaine brute dans juce::String.
    auto area = droz::ui::drawHeader (g, getLocalBounds(), texte ("Humus"), JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, aides[page]);
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    for (int i = 0; i < titresChoix.size(); ++i)
        if (pagesTitres[i] == page)
            g.drawText (droz::ui::upper (titresChoix[i]), zonesTitres[i], juce::Justification::centredLeft, true);
}

void PluginEditor::ajouterPotard (int page, const char* id, const char* nom, const char* bulle, const char* suffixe)
{
    auto* potard = potards.add (new Potard (texte (nom), texte (bulle), texte (suffixe)));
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
    pagesChoix.add (page);
    contenu.titresChoix.add (texte (nom));
    contenu.pagesTitres.add (page);
    liensChoix.add (new LienChoix (processor.apvts, id, *menu));
}

void PluginEditor::montrerPage (int page)
{
    page = juce::jlimit (0, nombreDePages - 1, page);
    processor.page = page;
    contenu.page = page;
    for (int i = 0; i < potards.size(); ++i)
        potards[i]->setVisible (pagesPotards[i] == page);
    for (int i = 0; i < choix.size(); ++i)
        choix[i]->setVisible (pagesChoix[i] == page);
    for (int i = 0; i < onglets.size(); ++i)
        onglets[i]->setToggleState (i == page, juce::dontSendNotification);
    contenu.repaint();
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      ecran (p)
{
    addAndMakeVisible (contenu);
    contenu.addAndMakeVisible (ecran);

    // Sept pages de huit reglages au plus (docs/HABILLAGE.md). La premiere, la facade, porte les huit macros.
    // Les mots restent sobres jusqu'au theme (palier 5).
    static const char* const nomsPages[nombreDePages] = { "Macros", "Couche A", "Couche B", "Grave et bruit", "Filtre 1", "Filtre 2", "Jeu" };
    static const char* const bullesPages[nombreDePages] = {
        "Les huit macros : les mêmes pour tous les sons, ce sont elles que Compost pilote.",
        "La première source du son : son moteur, sa forme, sa hauteur.",
        "La seconde source, à zéro au départ. Mêmes réglages que la couche A.",
        "Un son grave sous la note, et un souffle.",
        "Le premier filtre : tout le son y passe, sauf en routage Séparés.",
        "Le second filtre et le routage : qui passe dans quel filtre.",
        "Le rôle, le geste, la saturation, le glissé et l'accent." };
    contenu.aides = { texte ("Macros : au milieu, Éclat et Timbre laissent le son tel qu'il est réglé. Compost les pilote par CC 1, 11, 74, 71 et 7."),
                      texte ("Couche A. Analogique : scie, carré, impulsion. Table : huit ondes qui se fondent. FM : du son pur au son riche."),
                      texte ("Couche B : à zéro au départ. Monte son Niveau, puis décale-la (Octave, Accord, Fin) pour épaissir ou faire un accord."),
                      texte ("Grave : un son pur ou un carré sous la note, au centre. Bruit : un souffle, de sombre à clair."),
                      texte ("Filtre 1. Balayage : de combien il s'ouvre à chaque note. Suivi : il s'ouvre avec la hauteur."),
                      texte ("Filtre 2 : éteint tant que le routage est « Filtre 1 seul ». Séparés : couche A et grave dans le 1, couche B et bruit dans le 2."),
                      texte ("Basse et Mélodie : une note à la fois, deux notes liées glissent si Glissé est au-dessus de zéro. Vélocité 100 et plus : accent.") };
    for (int i = 0; i < nombreDePages; ++i)
    {
        auto* onglet = onglets.add (new juce::TextButton (texte (nomsPages[i])));
        onglet->setTooltip (texte (bullesPages[i]));
        onglet->setClickingTogglesState (true);
        onglet->setRadioGroupId (1);
        onglet->onClick = [this, i] { if (onglets[i]->getToggleState()) montrerPage (i); };
        contenu.addAndMakeVisible (onglet);
    }

    ajouterPotard (0, "m_energie", "Énergie", "De joué doucement à joué fort : plus fort, plus saturé, le filtre s'ouvre plus à chaque note. Suit CC 1.", " %");
    ajouterPotard (0, "m_souffle", "Souffle", "Comme le souffle dans un instrument à vent : à zéro, silence ; en montant, le son arrive et s'éclaircit. Suit CC 11.", " %");
    ajouterPotard (0, "m_eclat", "Éclat", "Du sourd au brillant : les filtres se ferment à gauche, s'ouvrent à droite. Au milieu, le son tel qu'il est réglé. Suit CC 74.", " %");
    ajouterPotard (0, "m_timbre", "Timbre", "Déplace la Forme des deux couches : autre onde, autre couleur. Au milieu, le son tel qu'il est réglé. Suit CC 71.", " %");
    ajouterPotard (0, "m_epaisseur", "Épaisseur", "Ajoute de l'épaisseur aux deux couches : le son s'élargit et bat.", " %");
    ajouterPotard (0, "m_mouvement", "Mouvement", "À zéro, le son est immobile. En montant, le timbre et le filtre ondulent lentement, la hauteur vibre un peu.", " %");
    ajouterPotard (0, "m_espace", "Espace", "La largeur : à zéro tout est au centre, à 100 % les côtés sont deux fois plus présents.", " %");
    ajouterPotard (0, "volume", "Volume", "Niveau de sortie. Suit CC 7.", " dB");

    for (int couche = 0; couche < 2; ++couche)
    {
        const int page = 1 + couche;
        const auto id = [couche] (const char* suffixe) { return juce::String (couche == 0 ? "a_" : "b_") + suffixe; };
        ajouterChoix (page, id ("moteur").toRawUTF8(), "Moteur", "Ce qui fabrique le son. Analogique : scie, carré, impulsion. Table : huit ondes qui se fondent. FM : un son pur secoué par un autre.");
        ajouterChoix (page, id ("octave").toRawUTF8(), "Octave", "La couche jouée une ou deux octaves plus bas ou plus haut.");
        ajouterPotard (page, id ("forme").toRawUTF8(), "Forme", "Analogique : de la scie au carré à 50 %, puis à l'impulsion. Table : d'une onde à l'autre. FM : du son pur au son très riche.", " %");
        ajouterPotard (page, id ("epaisseur").toRawUTF8(), "Épaisseur", "À zéro, un seul oscillateur. En montant, sept oscillateurs se désaccordent : le son s'élargit et bat.", " %");
        ajouterPotard (page, id ("niveau").toRawUTF8(), "Niveau", "Le niveau de la couche. À zéro elle est éteinte et ne coûte rien.", " %");
        ajouterPotard (page, id ("accord").toRawUTF8(), "Accord", "Décale la couche par demi-tons : 7 pour une quinte, 12 pour une octave.", " dt");
        ajouterPotard (page, id ("fin").toRawUTF8(), "Fin", "Décale très légèrement la hauteur : deux couches un peu fausses entre elles battent.", " ct");
    }

    ajouterChoix (3, "grave_octave", "Octave du grave", "Le grave sonne une ou deux octaves sous la note.");
    ajouterChoix (3, "grave_forme", "Forme du grave", "Son pur : rond, discret. Carré : plus présent, s'entend sur de petites enceintes.");
    ajouterPotard (3, "grave", "Grave", "Le niveau du son grave ajouté sous la note. Il reste au centre.", " %");
    ajouterPotard (3, "bruit", "Bruit", "Le niveau du souffle ajouté au son.", " %");
    ajouterPotard (3, "bruit_couleur", "Couleur", "La couleur du bruit : sombre à gauche (un grondement), clair à droite (un chuintement).", " %");

    for (int filtre = 0; filtre < 2; ++filtre)
    {
        const int page = 4 + filtre;
        const auto id = [filtre] (const char* suffixe) { return juce::String (filtre == 0 ? "f1_" : "f2_") + suffixe; };
        if (filtre == 1)
            ajouterChoix (page, "routage", "Routage", "Qui passe dans quel filtre. Filtre 1 seul. En série : le 1 puis le 2. En parallèle : les deux, additionnés. Séparés : couche A et grave dans le 1, couche B et bruit dans le 2.");
        ajouterChoix (page, id ("type").toRawUTF8(), "Filtre", "L'échelle sature et grogne. Les trois autres restent propres.");
        ajouterPotard (page, id ("coupure").toRawUTF8(), "Coupure", "Le son s'ouvre (clair) ou se ferme (sourd).", " Hz");
        ajouterPotard (page, id ("resonance").toRawUTF8(), "Résonance", "Le filtre chante à sa coupure. Tout en haut, le filtre en échelle siffle seul.", " %");
        ajouterPotard (page, id ("env").toRawUTF8(), "Balayage", "De combien le filtre s'ouvre à chaque note avant de retomber.", " %");
        ajouterPotard (page, id ("suivi").toRawUTF8(), "Suivi", "Le filtre s'ouvre avec la hauteur de la note. À 100 %, chaque note a la même couleur.", " %");
    }

    ajouterChoix (6, "role", "Rôle", "Basse : une note à la fois, le grave reste au centre. Mélodie : une note à la fois, le bas est laissé à la basse. Nappe : huit notes, le bas est laissé à la basse. Libre : huit notes, rien de coupé.");
    ajouterChoix (6, "geste", "Geste", "La façon dont la note naît et s'éteint. Frappé et Pincé s'éteignent seuls, Soufflé et Frotté montent en douceur, Tenu reste plein (le geste de l'acid).");
    ajouterChoix (6, "glisse_mode", "Quand glisser", "Notes liées : seulement quand deux notes se chevauchent (le slide d'une 303). Toujours : chaque note glisse depuis la précédente.");
    ajouterChoix (6, "a_phase", "Départ d'onde", "Remis à zéro : chaque note a la même attaque (pour une basse). Libre : chaque note part ailleurs dans l'onde.");
    ajouterPotard (6, "duree", "Durée", "Étire le geste : court et sec à gauche, long à droite.", " %");
    ajouterPotard (6, "saturation", "Saturation", "Du propre au tordu : le son grossit et gagne des aigus, à niveau à peu près égal.", " %");
    ajouterPotard (6, "glisse", "Glissé", "Le temps pour passer d'une note à la suivante. À zéro : chaque note repart.", " ms");
    ajouterPotard (6, "accent", "Accent", "La force des notes accentuées (vélocité 100 et plus) : plus fort, filtre plus ouvert et plus vif.", " %");

    // Tous les controles ont le double-clic = valeur par defaut par leur lien au parametre.
    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Mise en place a la taille de base ; la fenetre met ensuite `contenu` a son echelle.
    contenu.setSize (largeurBase, hauteurBase);
    {
        const int largeur = largeurBase - 2 * m::margin;
        int y = m::header + m::gap;
        ecran.setBounds (m::margin, y, largeur, 140);
        y += 140 + m::gap;

        // Les onglets : cote a cote sur toute la largeur, chacun large comme son nom.
        {
            const auto police = droz::ui::caps (10.0f);
            int total = 0;
            juce::Array<int> largeurs;
            for (auto* onglet : onglets)
            {
                largeurs.add (juce::GlyphArrangement::getStringWidthInt (police, droz::ui::upper (onglet->getButtonText())) + 20);
                total += largeurs.getLast();
            }
            const int libre = largeur - 4 * (onglets.size() - 1) - total;
            int x = m::margin;
            for (int i = 0; i < onglets.size(); ++i)
            {
                const int l = i == onglets.size() - 1 ? m::margin + largeur - x : largeurs[i] + libre / onglets.size();
                onglets[i]->setBounds (x, y, l, m::row);
                x += l + 4;
            }
        }
        y += m::row + m::gap + 4;

        // Une page : une rangee de potards, et dessous les choix, titre au-dessus de chaque menu.
        const int yChoix = y + m::knobHeight + m::gap;
        const int largeurChoix = (largeur - 4 * m::gap) / 5;
        contenu.zonesTitres.resize (choix.size());
        for (int page = 0; page < nombreDePages; ++page)
        {
            int nombre = 0;
            for (const int laPage : pagesPotards)
                nombre += laPage == page ? 1 : 0;
            int x = (largeurBase - (nombre * m::knobWidth + (nombre - 1) * m::gap)) / 2;
            for (int i = 0; i < potards.size(); ++i)
                if (pagesPotards[i] == page)
                {
                    potards[i]->setBounds (x, y, m::knobWidth, m::knobHeight);
                    x += m::knobWidth + m::gap;
                }
            nombre = 0;
            for (const int laPage : pagesChoix)
                nombre += laPage == page ? 1 : 0;
            x = (largeurBase - (nombre * largeurChoix + (nombre - 1) * m::gap)) / 2;
            for (int i = 0; i < choix.size(); ++i)
            {
                if (pagesChoix[i] != page)
                    continue;
                const juce::Rectangle<int> zone (x, yChoix, largeurChoix, 14 + m::row);
                contenu.zonesTitres.set (i, zone.withHeight (14));
                choix[i]->setBounds (zone.withTrimmedTop (14));
                x += largeurChoix + m::gap;
            }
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
    // Ratio fixe : le contenu est dessine a sa taille de base puis mis a l'echelle (docs/PIEGES.md, « ratio fixe »).
    const float s = droz::ui::scaleFor (getLocalBounds(), largeurBase, hauteurBase);
    contenu.setTransform (juce::AffineTransform::scale (s).translated (((float) getWidth() - s * (float) largeurBase) * 0.5f,
                                                                       ((float) getHeight() - s * (float) hauteurBase) * 0.5f));
}
