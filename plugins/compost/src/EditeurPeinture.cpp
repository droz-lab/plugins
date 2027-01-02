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
    sol.dessiner (g, { 0, 0, largeurBase, hauteurBase });
    // Etape BA1 : la version passe dans le titre des Preferences (la droite de l'en-tete porte la roue).
    droz::ui::drawHeader (g, juce::Rectangle<int> (0, 0, largeurBase, hauteurBase), {}); // etape CE2 : le titre est un bouton
    // Etape EA : des filets entre les zones, au lieu de cadres ; l'etat, centre, au pied de la page.
    g.setColour (c::line);
    for (const int y : filets)
        g.fillRect (246, y, largeurBase - 2 * 246, 1);
    if (zoneAssigner.isEmpty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (messagePrincipal.isNotEmpty() ? messagePrincipal : dernierEtat, juce::Rectangle<int> (246, hauteurBase - 23, largeurBase - 2 * 246, 16), juce::Justification::centred, true);
    }

    const bool chef = valeur (processor, "mode") == 0;
    // Etape BA3 : la fleche qui replie ou deplie le morceau ; replie, son resume, centre.
    if (! zoneMorceau.isEmpty())
    {
        const bool replie = processor.morceauReplie.load();
        const auto police = droz::ui::body (14.0f);
        const auto resume = replie ? resumeMorceau() : juce::String();
        const float l = juce::GlyphArrangement::getStringWidth (police, resume);
        const float x = static_cast<float> (zoneMorceau.getCentreX()) - (replie ? l * 0.5f + 12.0f : 0.0f), y = static_cast<float> (zoneMorceau.getCentreY());
        const float bas = replie ? 2.5f : -2.5f; // vers le bas : deplier ; vers le haut : replier
        juce::Path fleche;
        fleche.startNewSubPath (x - 5.0f, y - bas);
        fleche.lineTo (x, y + bas);
        fleche.lineTo (x + 5.0f, y - bas);
        g.setColour (c::dim);
        g.strokePath (fleche, juce::PathStrokeType (1.5f));
        if (replie)
        {
            g.setColour (c::text);
            g.setFont (police);
            g.drawText (resume, zoneResume.withTrimmedLeft (24), juce::Justification::centred, true);
        }
    }
    if (! zoneTextePresets.isEmpty() && presets.isVisible())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::body (12.0f));
        g.drawText (textePresets(), zoneTextePresets, juce::Justification::centredRight, true);
        if (const int k = presetMontre(); k >= 0 && k < static_cast<int> (PluginProcessor::banquePrincipale().size()))
            g.drawText (juce::String (PluginProcessor::banquePrincipale()[static_cast<size_t> (k)].tempo) + " BPM", zoneTempoPreset, juce::Justification::centredLeft, true);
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

    // Etape BA1 : le bandeau du mode Assigner (le titre en orange : "c'est regle ici" ; un filet dessus).
    if (! zoneAssigner.isEmpty())
    {
        g.setColour (c::panel);
        g.fillRect (zoneAssigner);
        g.setColour (c::valeur);
        g.fillRect (zoneAssigner.withHeight (1));
        auto z = zoneAssigner.withTrimmedLeft (246).withRight (assignerFini.getX() - m::gap);
        g.setFont (droz::ui::policeLibelle (13.0f));
        g.drawText (modeConfigurer ? "Configurer" : "Assigner", z.removeFromLeft (96), juce::Justification::centredLeft);
        g.setColour (c::text);
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (modeConfigurer ? consigneVue : texteAssigner(), z, juce::Justification::centredLeft, 1, 0.8f);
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

    // Etape BA3 (PALIER-5.md 8, "Pupitre") : "Pupitre", puis "Pupitre de <voix> · suit le chef", la voix dans sa couleur ;
    // le cadre de la fenetre dans la couleur de la voix jouee.
    if (! chef)
    {
        const int joueParLaPiste = processor.roleDeLaPiste();
        const auto couleur = Cycle::couleurVoix (joueParLaPiste);
        g.setColour (couleur);
        g.drawRect (juce::Rectangle<int> (0, 0, largeurBase, hauteurBase), 2);
        auto z = zoneTitrePupitre;
        g.setColour (c::dim);
        g.setFont (droz::ui::policeLibelle (13.0f));
        g.drawText ("Pupitre", z.removeFromLeft (88), juce::Justification::centredLeft, false);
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
        if (! l.controle->isVisible() || l.zone.isEmpty() || l.controle->getParentComponent() != &contenu)
            continue;
        g.setFont (droz::ui::body (l.zone.getBottom() <= m::header ? 11.0f : 12.0f));
        g.setColour (c::dim);
        g.drawFittedText (l.texte, l.zone, juce::Justification::centred, 1);
    }
}
