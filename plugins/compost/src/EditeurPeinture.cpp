// Interface de Compost : le dessin de la page (en-tete, titres des lignes, bandeau des voix, pied) (decoupe de
// PluginEditor.cpp, etape CA de la chaine 8).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

void PluginEditor::peindre (juce::Graphics& g)
{
    g.fillAll (c::background);
    // Etape BA1 : la version passe dans le titre des Preferences (la droite de l'en-tete porte la roue).
    auto area = droz::ui::drawHeader (g, juce::Rectangle<int> (0, 0, largeurBase, hauteurBase), {}); // etape CE2 : le titre est un bouton
    droz::ui::drawFooter (g, area, dernierEtat);

    const bool chef = valeur (processor, "mode") == 0;
    const int partie = processor.roleAfficheVu(); // etape AA : les reglages de la portee affichee
    {
        // Le bandeau du bas, reserve aux motifs (etape WB) : le nom de chaque role au-dessus de son curseur, celui de la
        // piste en clair avec sa marque orange ("c'est regle ici", comme sa portee) ; puis les autres reglages du role.
        droz::ui::drawPanel (g, cadre);
        static const char* const titres[compost_plugin::nbRoles] = { "Basse : jeu", "Accords : motif", "Arp\xc3\xa8ge : ordre",
                                                                     "M\xc3\xa9lodie : densit\xc3\xa9", "Batterie : patron", "Nappe : motif",
                                                                     "Contrechant : jeu" };
        g.setFont (droz::ui::caps (13.0f)); // etape AB2 : titres de zone en capitales 12 (PALIER-5.md 3.3)
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
        {
            const auto z = zonesRoles[static_cast<size_t> (r)];
            if (z.isEmpty())
                continue;
            if (r == processor.roleDeLaPiste()) // la marque orange : le role JOUE, comme sur sa portee (etape AA)
            {
                g.setColour (c::accent);
                g.fillRect (z.withWidth (3));
            }
            // Etape BA2 : le titre dans la couleur de la voix (la meme que sa portee), plus pale si elle n'est pas affichee.
            // Etape BA3 (PALIER-5.md 8) : "NOM · jeu" sur une ligne ; s'il manque de place, le nom de la voix finit par "...",
            // jamais ce qu'on regle.
            const auto titre = utf8 (titres[r]);
            const auto nom = droz::ui::upper (titre.upToFirstOccurrenceOf (" : ", false, false));
            const auto suite = utf8 (" · ") + titre.fromFirstOccurrenceOf (" : ", false, false);
            auto zt = z.withTrimmedLeft (9);
            const auto policeSuite = droz::ui::body (13.0f);
            const int lSuite = juce::roundToInt (juce::GlyphArrangement::getStringWidth (policeSuite, suite)) + 2;
            const int lNom = juce::jmin (zt.getWidth() - lSuite, juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::caps (13.0f), nom)) + 2);
            g.setFont (droz::ui::caps (13.0f));
            g.setColour (Cycle::couleurVoix (r).withMultipliedAlpha (r == partie ? 1.0f : 0.75f));
            g.drawText (nom, zt.removeFromLeft (juce::jmax (0, lNom)), juce::Justification::centredLeft, true);
            g.setFont (policeSuite);
            g.setColour (c::dim);
            g.drawText (suite, zt, juce::Justification::centredLeft, false);
        }
        if (! zoneTitreRole.isEmpty()) // etape AB2 : le nom du role affiche au-dessus de "Plus"
        {
            g.setColour (c::text);
            g.setFont (droz::ui::caps (13.0f));
            g.drawText (droz::ui::upper (utf8 (nomDePortee (partie))), zoneTitreRole, juce::Justification::centredLeft);
        }
        if (! zonePhrase.isEmpty()) // ce que fait la conduite des voix choisie, en clair (retour 11 de Fx du 04/12)
        {
            g.setColour (c::dim);
            g.setFont (droz::ui::body (13.0f));
            g.drawFittedText (phraseConduite(), zonePhrase, juce::Justification::centredLeft, 3);
        }
    }
    // Etape BA3 (PALIER-5.md 8) : les titres MORCEAU (fleche : replier, deplier) et PARTIES dans leur colonne ; replie, le
    // resume du morceau sur la meme ligne ; le texte des Presets ("n / N") a droite de son curseur.
    if (! zoneMorceau.isEmpty())
    {
        const bool replie = processor.morceauReplie.load();
        auto z = zoneMorceau.withHeight (m::row);
        const auto f = z.removeFromLeft (14).toFloat().withSizeKeepingCentre (8.0f, 8.0f);
        juce::Path fleche;
        if (replie)
        {
            fleche.startNewSubPath (f.getX() + 2.0f, f.getY());
            fleche.lineTo (f.getRight() - 1.0f, f.getCentreY());
            fleche.lineTo (f.getX() + 2.0f, f.getBottom());
        }
        else
        {
            fleche.startNewSubPath (f.getX(), f.getY() + 2.0f);
            fleche.lineTo (f.getCentreX(), f.getBottom() - 1.0f);
            fleche.lineTo (f.getRight(), f.getY() + 2.0f);
        }
        g.setColour (c::dim);
        g.strokePath (fleche, juce::PathStrokeType (1.5f));
        g.setFont (droz::ui::caps (13.0f));
        g.drawText ("MORCEAU", z.withTrimmedLeft (4), juce::Justification::centredLeft, false);
        if (! zoneResume.isEmpty())
        {
            g.setColour (c::text);
            g.setFont (droz::ui::body (14.0f));
            g.drawText (resumeMorceau(), zoneResume, juce::Justification::centredLeft, true);
        }
    }
    if (! zoneParties.isEmpty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (13.0f));
        g.drawText ("PARTIES", zoneParties.withHeight (m::row).withTrimmedLeft (18), juce::Justification::centredLeft, false);
    }
    if (! zoneTextePresets.isEmpty() && presets.isVisible())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (13.0f));
        g.drawText (textePresets(), zoneTextePresets, juce::Justification::centredLeft, true);
    }

    // Etape BA1 : la bulle du nombre de pupitres, en haut a droite de "Pupitre" (chef comme pupitre ; PALIER-5.md 8).
    if (! zoneBulle.isEmpty()) // etape BC : pas de bulle dans l'application autonome
    {
        const auto texte = juce::String (nombrePupitres());
        const auto police = droz::ui::body (13.0f);
        const float l = juce::jmax (16.0f, juce::GlyphArrangement::getStringWidth (police, texte) + 8.0f);
        const auto bulle = juce::Rectangle<float> (static_cast<float> (zoneBulle.getRight()) - l, static_cast<float> (zoneBulle.getY()), l, 16.0f);
        g.setColour (c::text);
        g.fillRoundedRectangle (bulle, 8.0f);
        g.setColour (c::background);
        g.setFont (police);
        g.drawText (texte, bulle, juce::Justification::centred, false);
    }

    // Etape BA1 : le cadre fin de la roue des Preferences (comme les cases de l'en-tete).
    g.setColour (panneauPrefs.isVisible() ? c::dim : c::line);
    g.drawRoundedRectangle (preferences.getBounds().toFloat().reduced (0.5f), 3.0f, 1.0f);

    // Etape BA1 : le bandeau du mode Assigner (le titre en orange : "c'est regle ici" ; un filet orange dessous).
    if (! zoneAssigner.isEmpty())
    {
        g.setColour (c::panel);
        g.fillRect (zoneAssigner);
        g.setColour (c::accent);
        g.fillRect (zoneAssigner.withTop (zoneAssigner.getBottom() - 1));
        auto z = zoneAssigner.withTrimmedLeft (m::margin).withRight (assignerFini.getX() - m::gap);
        g.setFont (droz::ui::caps (13.0f));
        g.drawText ("ASSIGNER", z.removeFromLeft (96), juce::Justification::centredLeft);
        g.setColour (c::text);
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (texteAssigner(), z, juce::Justification::centredLeft, 1, 0.8f);
    }

    // Le casque de l'Ecoute (retour 2 du 04/12 : une pre-ecoute, a ne pas confondre avec une sortie).
    {
        const auto z = zoneCasque.toFloat();
        const float cx = z.getCentreX(), cy = z.getCentreY();
        juce::Path arceau;
        arceau.addCentredArc (cx, cy + 1.0f, 5.5f, 5.5f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
        g.setColour (c::dim);
        g.strokePath (arceau, juce::PathStrokeType (1.5f));
        g.fillRoundedRectangle (cx - 7.0f, cy, 3.5f, 6.0f, 1.0f);
        g.fillRoundedRectangle (cx + 3.5f, cy, 3.5f, 6.0f, 1.0f);
    }

    // Etape BA3 (PALIER-5.md 8, "Pupitre") : "PUPITRE", puis "Pupitre de <voix> · suit le chef", la voix dans sa couleur ;
    // le cadre de la fenetre dans la couleur de la voix jouee.
    if (! chef)
    {
        const int joueParLaPiste = processor.roleDeLaPiste();
        const auto couleur = Cycle::couleurVoix (joueParLaPiste);
        g.setColour (couleur);
        g.drawRect (juce::Rectangle<int> (0, 0, largeurBase, hauteurBase), 2);
        auto z = zoneTitrePupitre;
        g.setColour (c::dim);
        g.setFont (droz::ui::caps (13.0f));
        g.drawText ("PUPITRE", z.removeFromLeft (88).withTrimmedLeft (18), juce::Justification::centredLeft, false);
        z.removeFromLeft (m::gap);
        const auto police = droz::ui::body (14.0f);
        g.setFont (police);
        const auto morceau = [&] (const juce::String& t, juce::Colour col)
        {
            const int l = juce::roundToInt (juce::GlyphArrangement::getStringWidth (police, t)) + 1;
            g.setColour (col);
            g.drawText (t, z.removeFromLeft (juce::jmin (l, z.getWidth())), juce::Justification::centredLeft, false);
        };
        const auto& t = processor.tableAffichee();
        morceau (utf8 ("Pupitre de "), c::dim);
        morceau (utf8 (nomDePortee (joueParLaPiste)), couleur);
        if (processor.vuChefPresent.load() && t.cases > 0)
        {
            juce::String suite = utf8 (" · suit le chef");
            if (t.tonique >= 0 && t.gamme >= 0 && t.gamme < compost_plugin::nbModes)
                suite << utf8 (" · ") << PluginProcessor::nomsDesNotes()[t.tonique] << " " << PluginProcessor::nomsDesModes()[t.gamme].toLowerCase();
            morceau (suite, c::dim);
        }
        else
            morceau (utf8 (" · aucun chef vu dans ce processus, il se tait"), c::dim);
    }
    // Etape AB2 (PALIER-5.md 3.3, question 7 a) : les libelles en minuscules, police de texte 12, gris ; les capitales
    // restent aux titres de zone.
    // Etape BA1 (PALIER-5.md 8) : l'intitule de chaque choix centre AU-DESSUS de son controle, jamais a gauche ; 11 points
    // dans l'en-tete (sa hauteur), 12 ailleurs.
    for (const auto& l : libelles)
    {
        if (! l.controle->isVisible())
            continue;
        g.setFont (droz::ui::body (l.zone.getBottom() <= m::header ? 11.0f : 12.0f));
        g.setColour (c::dim);
        g.drawFittedText (l.texte, l.zone, juce::Justification::centred, 1);
    }
}
