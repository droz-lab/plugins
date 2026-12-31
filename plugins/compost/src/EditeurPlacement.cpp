// Interface de Compost : le placement de chaque controle (resized, placer) (decoupe de PluginEditor.cpp, etape CA de la
// chaine 8).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    // La page se dessine a la taille de base et se met a l'echelle de la fenetre (rapport fixe).
    const float e = juce::jmin (static_cast<float> (getWidth()) / static_cast<float> (largeurBase),
                                static_cast<float> (getHeight()) / static_cast<float> (hauteurBase));
    contenu.setTransform (juce::AffineTransform::scale (juce::jmax (0.1f, e)));
    contenu.setBounds (0, 0, largeurBase, hauteurBase);
    placer();
    releverTaille();
}

void PluginEditor::placer()
{
    const bool chef = valeur (processor, "mode") == 0;

    auto area = juce::Rectangle<int> (0, 0, largeurBase, hauteurBase);
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area = area.reduced (m::margin, 8);

    const auto libelleDe = [this] (juce::Component* controle) -> juce::Rectangle<int>&
    {
        for (auto& l : libelles)
            if (l.controle == controle)
                return l.zone;
        jassertfalse;
        return libelles.front().zone;
    };
    // Une colonne : libelle au-dessus, controle dessous.
    const auto colonne = [&] (juce::Rectangle<int>& ligne, int largeur, juce::Component* controle)
    {
        auto col = ligne.removeFromLeft (juce::jmin (largeur, ligne.getWidth()));
        ligne.removeFromLeft (juce::jmin (m::gap, ligne.getWidth()));
        libelleDe (controle) = col.removeFromTop (14);
        if (auto* cr = dynamic_cast<Crans*> (controle))
            cr->compact = true;
        controle->setBounds (col.removeFromTop (m::row));
        controle->setVisible (true);
    };

    // Ce que montre la page : la forme, la tonalite et la banque de progressions sur un chef seulement. La graine n'est plus en facade (le de la tire ; elle reste un parametre de
    // l'hote).
    // Etape BA3 : la ligne Morceau (tonalite, progression, presets, de, ton et passage de la partie) et la ligne Parties
    // (forme, parties, energie, Enchainer) sur un chef deplie ; la banque, flottante, dans son panneau.
    const bool deplie = chef && ! processor.morceauReplie.load();
    juce::Component* duChef[] = { &tonique, &gamme, &de, &forme, &parties, &enchainer, &energie, &tonalite, &passage, &progression, &presets,
                                  &ajoutPartie, // etape CD : + ajouter, supprimer une partie
                                  &ternaire, &groove }; // etape DG (Q4 de Fx) : sortis des Preferences
    for (auto* x : duChef)
        x->setVisible (deplie);
    liste.setVisible (chef);
    for (auto& b : etiquettes)
        b.setVisible (chef);
    if (! chef)
        banque.setVisible (false);
    rang.setVisible (false); // etape BA3 : remplace par Presets (le reglage reste pour l'hote)
    graine.setVisible (false);
    // Les lignes des voix sont placees par la partition (placerVoix), les autres reglages de la voix choisie par placerBandeau.
    selecteur.setVisible (chef);

    // Etape BA1 (PALIER-5.md 8) : une seule ligne d'en-tete, le second bandeau disparait. Le titre reste au centre et le
    // logo a gauche (charte, docs/HABILLAGE.md : drawHeader) ; a gauche du titre, Chef | Pupitre (bulle des pupitres) et
    // le role joue ; a droite, Changements, Taille, Ecoute, puis la roue des Preferences. Chaque intitule centre au-dessus
    // de son controle (11 points), tous les controles a la meme hauteur.
    zoneEtat = {};
    {
        constexpr int yLibelle = 3, hLibelle = 13, yControle = 18;
        const auto poserEnTete = [&] (juce::Component& x, juce::Rectangle<int> zone)
        {
            x.setBounds (zone.withY (yControle).withHeight (m::row));
            x.setVisible (true);
            for (auto& l : libelles)
                if (l.controle == &x)
                    l.zone = zone.withY (yLibelle).withHeight (hLibelle).expanded (24, 0);
        };
        const auto image = droz::ui::logo();
        const int largeurLogo = image.isValid() ? juce::roundToInt (12.0f * static_cast<float> (image.getWidth()) / static_cast<float> (image.getHeight())) : 0;
        int x = m::margin + largeurLogo + 20;
        if (processor.autonome)
        {
            // Etape BC : l'application autonome est un chef seul, sans pupitre ni bulle.
            mode.setVisible (false);
            zoneBulle = {};
            for (auto& l : libelles)
                if (l.controle == &mode)
                    l.zone = {};
        }
        else
        {
            mode.compact = true;
            const int lMode = mode.largeurCompacte();
            poserEnTete (mode, { x, 0, lMode, 0 });
            zoneBulle = { x + lMode - 2, yControle - 12, 18, 16 }; // au coin, sans couvrir "Pupitre"
            x += lMode + 18;
        }
        poserEnTete (joue, { x, 0, 168, 0 });
        zoneJoue = {};
        // Etape CE2 : le titre est le bouton de la banque principale (le nom du preset pose ; il se resserre au-dela). Etape
        // DG : il ouvre aussi les presets de l'utilisateur, le bouton Preset a gauche disparait (doublon, Fx le 30/12/2026).
        constexpr int demiTitre = 190;
        poserEnTete (titre, { largeurBase / 2 - demiTitre, 0, 2 * demiTitre, 0 });

        int d = largeurBase - m::margin;
        preferences.setBounds (d - 34, yControle, 34, m::row);
        preferences.setVisible (true);
        d -= 34 + m::gap;
        const int lEcoute = 16 + 6 + 56;
        poserEnTete (ecoute, { d - 56, 0, 56, 0 });
        for (auto& l : libelles)
            if (l.controle == &ecoute)
                l.zone = juce::Rectangle<int> (d - lEcoute, yLibelle, lEcoute, hLibelle);
        zoneCasque = { d - lEcoute, yControle, 16, m::row };
        d -= lEcoute + m::gap;
        const int lTaille = 76; // etape CB : un menu ("125 %" et sa fleche)
        poserEnTete (taille, { d - lTaille, 0, lTaille, 0 });
        d -= lTaille + m::gap;
        redemarrage.compact = true;
        const int lChang = redemarrage.largeurCompacte();
        poserEnTete (redemarrage, { d - lChang, 0, lChang, 0 });
        sortie.setVisible (false); // etape BA1 : dans le menu "Joue" ("Tous les roles")
    }
    placerPreferences();
    if (panneauPreset.isVisible()) // etape BF : il suit le titre
        placerPanneauPreset();

    // Etape BA1 : le mode Assigner, un bandeau sous l'en-tete tant qu'il dure (la consigne et "Termine").
    if (modeAssigner)
    {
        zoneAssigner = area.removeFromTop (30).withX (0).withWidth (largeurBase);
        assignerFini.setBounds (zoneAssigner.withTrimmedRight (m::margin).removeFromRight (84).withSizeKeepingCentre (84, 22));
        assignerFini.setVisible (true);
        area.removeFromTop (m::gap / 2);
    }
    else
    {
        zoneAssigner = {};
        assignerFini.setVisible (false);
    }

    // Le bandeau des macros (etape XM, retour 3 de Fx du 04/12 ; etape BA1 : potards, noms et valeurs dessous, repliable),
    // chef et pupitre : sous l'en-tete, au-dessus du morceau.
    macros.setBounds (area.removeFromTop (macros.hauteurVoulue()));
    area.removeFromTop (6);

    // Etape BA3 (PALIER-5.md 8, "Morceau et parties") : sous les macros, la ligne MORCEAU (repliable : un clic sur son
    // titre) puis la ligne PARTIES ; les titres dans une colonne a gauche, chaque intitule au-dessus de son controle.
    const int hL = 14 + m::row; // une rangee : libelle, menu ou bouton
    constexpr int lTitre = 88;
    zoneMorceau = zoneParties = zoneResume = zoneTextePresets = {};
    if (chef && ! deplie)
    {
        auto ligne = area.removeFromTop (m::row);
        zoneMorceau = ligne.removeFromLeft (lTitre);
        zoneResume = ligne.withTrimmedLeft (m::gap);
        zoneTitrePupitre = {};
    }
    else if (chef)
    {
        auto ligne = area.removeFromTop (hL);
        zoneMorceau = ligne.removeFromLeft (lTitre).withTrimmedTop (14);
        ligne.removeFromLeft (m::gap);
        // A droite : le ton de la partie et son passage (etape AI).
        {
            auto droite = ligne.removeFromRight (juce::jmin (300, ligne.getWidth() / 3));
            auto zP = droite.removeFromRight (110);
            droite.removeFromRight (m::gap);
            libelleDe (&tonalite) = droite.removeFromTop (14).expanded (16, 0);
            tonalite.setBounds (droite.removeFromTop (m::row));
            libelleDe (&passage) = zP.removeFromTop (14);
            passage.setBounds (zP.removeFromTop (m::row));
            ligne.removeFromRight (m::gap);
        }
        // Tonalite : la tonique et le mode cote a cote sous un seul intitule.
        {
            const int lGamme = juce::jlimit (150, 230, juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), gamme.getText())) + 44);
            auto z = ligne.removeFromLeft (64 + 6 + lGamme);
            ligne.removeFromLeft (m::gap + 4);
            libelleDe (&tonique) = z.removeFromTop (14);
            libelleDe (&gamme) = {};
            auto r = z.removeFromTop (m::row);
            tonique.setBounds (r.removeFromLeft (64));
            r.removeFromLeft (6);
            gamme.setBounds (r);
        }
        // Progression : la grille en cours (ouvre la banque), les Presets en crans "n / N", le de.
        {
            // La place qui reste borne le bouton (son texte finit alors par "...") : Presets, son texte et le de restent.
            // Etape DG : et la place des Croches et du Groove, a leur droite.
            ternaire.compact = true;
            const int lTernaire = ternaire.largeurCompacte();
            constexpr int lBanque = 140, lGroove = 130;
            const int fixe = 8 + lBanque + 6 + 170 + 6 + m::row; // etape CE2 : 61 crans, "12 / 61 Bossa nova"
            const int lProg = juce::jmax (0, juce::jmin (ligne.getWidth() - fixe - lTernaire - lGroove - 3 * m::gap, juce::jlimit (120, 260, progression.largeurVoulue())));
            auto z = ligne.removeFromLeft (lProg + fixe);
            libelleDe (&progression) = z.withHeight (14).withWidth (lProg);
            z.removeFromTop (14);
            auto r = z.removeFromTop (m::row);
            progression.setBounds (r.removeFromLeft (lProg));
            r.removeFromLeft (8);
            auto zp = r.removeFromLeft (lBanque);
            presets.setBounds (zp);
            libelleDe (&presets) = zp.withY (zp.getY() - 14).withHeight (14).expanded (20, 0).withWidth (lBanque + 40);
            r.removeFromLeft (6);
            zoneTextePresets = r.removeFromLeft (170);
            r.removeFromLeft (6);
            de.setBounds (r.removeFromLeft (m::row).reduced (1));
            ligne.removeFromLeft (m::gap);
            colonne (ligne, lTernaire, &ternaire);
            colonne (ligne, lGroove, &groove);
        }
        area.removeFromTop (6);

        auto parts = area.removeFromTop (hL);
        zoneParties = parts.removeFromLeft (lTitre).withTrimmedTop (14);
        parts.removeFromLeft (m::gap);
        const int lForme = juce::jlimit (120, 230, juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), forme.getText())) + 44);
        colonne (parts, lForme, &forme);
        auto droite = parts.removeFromRight (84); // etape CD : 90 avant (la place du bouton des parties)
        parts.removeFromRight (m::gap);
        enchainer.setBounds (droite.withTrimmedTop (14).withHeight (m::row));
        // Etape AE : l'energie de la partie, en cases, entre les parties et Enchainer.
        energie.compact = true;
        auto zoneEnergie = parts.removeFromRight (juce::jmin (energie.largeurCompacte(), parts.getWidth() / 2));
        parts.removeFromRight (m::gap);
        libelleDe (&energie) = zoneEnergie.removeFromTop (14);
        energie.setBounds (zoneEnergie.removeFromTop (m::row));
        // Etape CD (R5) : le bouton des parties ("±" : ajouter, supprimer) juste apres les cases.
        auto zoneCases = parts.withTrimmedTop (14).withHeight (m::row);
        zoneCases.removeFromRight (m::row + 4);
        parties.setBounds (zoneCases.withWidth (juce::jmin (zoneCases.getWidth(), parties.largeurVoulue())));
        ajoutPartie.setBounds (parties.getRight() + 4, zoneCases.getY(), m::row, m::row);
        zoneTitrePupitre = {};
    }
    else
        zoneTitrePupitre = area.removeFromTop (m::row + 4);
    area.removeFromTop (8);

    // Le selecteur d'accords : un bandeau sous la partition, a hauteur fixe, toujours la sur un chef (rien ne saute
    // quand on choisit une case). Rien ne se recouvre.
    if (chef)
    {
        selecteur.setBounds (area.removeFromBottom (Selecteur::hauteur));
        area.removeFromBottom (8);
    }
    // Etape DG : le bandeau fixe des autres reglages de la voix choisie, chef comme pupitre.
    placerBandeau (area.removeFromBottom (54));
    area.removeFromBottom (8);
    cycle.setBounds (area);
    // Etape BA3 (PALIER-5.md 8, "Banque") : la banque flottante, a droite par-dessus la partition, sur toute sa hauteur :
    // le titre, les styles en pastilles (a la largeur de leur nom), puis la liste (recherche, fonctions, une ligne par
    // grille). La partition garde toute la largeur.
    if (chef)
    {
        banque.setBounds (area.withTrimmedLeft (juce::jmax (0, area.getWidth() - 380)));
        cadreListe = banque.getBounds();
        auto dedans = banque.getLocalBounds().reduced (14, 10);
        dedans.removeFromTop (20);
        int x = dedans.getX(), y = dedans.getY();
        constexpr int hPastille = 20, ecart = 4;
        for (auto& b : etiquettes)
        {
            const int l = b.largeurVoulue();
            if (x + l > dedans.getRight() && x > dedans.getX())
            {
                x = dedans.getX();
                y += hPastille + ecart;
            }
            b.setBounds (x, y, l, hPastille);
            x += l + ecart;
        }
        dedans.setTop (y + hPastille + 8);
        liste.setBounds (dedans);
    }
    else
        cadreListe = {};

    cycle.replacer(); // etape BA2 : les boutons Clip suivent les portees, meme si la partition n'a que bouge
    placerPanneauCase(); // etape BA3 : sous la case ouverte
}
