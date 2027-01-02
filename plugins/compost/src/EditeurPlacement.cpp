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
    if (ready && ! hote.ajuste())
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

    // Etape EA : la page est symetrique. Des lignes centrees entre deux bords (les filets vont de l'un a l'autre) ; la
    // partition va plus loin, du nom des voix a leur motif ; au-dela, le sol et les spores.
    constexpr int bordG = 246, bordD = largeurBase - bordG, centreX = largeurBase / 2;
    filets.clear();

    const auto libelleDe = [this] (juce::Component* controle) -> juce::Rectangle<int>&
    {
        for (auto& l : libelles)
            if (l.controle == controle)
                return l.zone;
        jassertfalse;
        return libelles.front().zone;
    };
    constexpr int ecartMorceau = 14;
    // Une colonne : libelle au-dessus, controle dessous.
    const auto colonne = [&] (juce::Rectangle<int>& ligne, int largeur, juce::Component* controle)
    {
        auto col = ligne.removeFromLeft (juce::jmin (largeur, ligne.getWidth()));
        ligne.removeFromLeft (juce::jmin (ecartMorceau, ligne.getWidth()));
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
    juce::Component* duChef[] = { &tonique, &gamme, &de, &forme, &parties, &enchainer, &energie, &tonalite, &passage, &progression,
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
        // Etape EB (Fx, 31/12/2026) : ses fleches de part et d'autre, le curseur de la banque dessous, entre le rang et le tempo.
        constexpr int demiTitre = 170, demiCurseur = 110, lFleche = 24;
        poserEnTete (titre, { largeurBase / 2 - demiTitre, 0, 2 * demiTitre, 0 });
        for (juce::Component* x : { static_cast<juce::Component*> (&presets), static_cast<juce::Component*> (&presetAvant), static_cast<juce::Component*> (&presetApres) })
            x->setVisible (chef);
        zoneTextePresets = zoneTempoPreset = {};
        if (chef)
        {
            titre.setBounds (titre.getBounds().withY (3).withHeight (22));
            presetAvant.setBounds (titre.getX() - lFleche, 2, lFleche, 24);
            presetApres.setBounds (titre.getRight(), 2, lFleche, 24);
            presets.setBounds (largeurBase / 2 - demiCurseur, 25, 2 * demiCurseur, 16);
            zoneTextePresets = { presets.getX() - 8 - 70, 25, 70, 16 };
            zoneTempoPreset = { presets.getRight() + 8, 25, 70, 16 };
        }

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

    // Etape BA1 : le mode Assigner, un bandeau tant qu'il dure (la consigne et "Termine"). Etape EA : en bas, a la place de
    // l'etat, pour que rien ne bouge au-dessus.
    zoneAssigner = bandeauAssigner() ? juce::Rectangle<int> (0, hauteurBase - 26, largeurBase, 26) : juce::Rectangle<int>();
    assignerFini.setVisible (bandeauAssigner());
    if (bandeauAssigner())
        assignerFini.setBounds (zoneAssigner.withRight (bordD).removeFromRight (84).withSizeKeepingCentre (84, 20));

    macros.setBounds ((largeurBase - BandeMacros::largeur) / 2, 46, BandeMacros::largeur, BandeMacros::hauteur);
    filets.push_back (84);

    // Etape BA3 : la ligne du morceau, chaque intitule au-dessus de son controle, puis celle des parties. Entre les deux, une
    // fleche les replie en une phrase : la partition gagne la place.
    zoneMorceau = zoneResume = zoneTitrePupitre = {};
    int yPartition = 120;
    if (! deplie)
    {
        const auto ligne = juce::Rectangle<int> (bordG, 88, bordD - bordG, m::row);
        if (chef)
            zoneMorceau = zoneResume = ligne;
        else
            zoneTitrePupitre = ligne;
        filets.push_back (116);
    }
    else
    {
        yPartition = 184;
        ternaire.compact = true;
        const auto largeurTexte = [] (const juce::String& t) { return juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), t)); };
        const int lGamme = juce::jlimit (110, 210, largeurTexte (gamme.getText()) + 44), lTernaire = ternaire.largeurCompacte();
        constexpr int lTonique = 64, lGroove = 110, lTonalite = 124, lPassage = 104, largeurMax = 1240;
        const int fixe = lTonique + 6 + lGamme + 6 + m::row + lTernaire + lGroove + lTonalite + lPassage + 5 * ecartMorceau;
        // Le bouton de la grille prend sa largeur, borne par la place (son texte finit alors par "...").
        const int lProg = juce::jmin (largeurMax - fixe, juce::jlimit (110, 260, progression.largeurVoulue()));
        auto ligne = juce::Rectangle<int> (centreX - (fixe + lProg) / 2, 88, fixe + lProg, 14 + m::row);
        {
            // Tonalite : la tonique et le mode cote a cote sous un seul intitule.
            auto z = ligne.removeFromLeft (lTonique + 6 + lGamme);
            ligne.removeFromLeft (ecartMorceau);
            libelleDe (&tonique) = z.removeFromTop (14);
            libelleDe (&gamme) = {};
            tonique.setBounds (z.removeFromLeft (lTonique));
            z.removeFromLeft (6);
            gamme.setBounds (z);
        }
        {
            // Progression : la grille en cours (ouvre la banque) et le de.
            auto z = ligne.removeFromLeft (lProg + 6 + m::row);
            ligne.removeFromLeft (ecartMorceau);
            const auto titres = z.removeFromTop (14);
            progression.setBounds (z.removeFromLeft (lProg));
            z.removeFromLeft (6);
            de.setBounds (z.reduced (1));
            libelleDe (&progression) = titres.withX (progression.getX()).withWidth (lProg);
        }
        colonne (ligne, lTernaire, &ternaire);
        colonne (ligne, lGroove, &groove);
        colonne (ligne, lTonalite, &tonalite);
        colonne (ligne, lPassage, &passage);
        zoneMorceau = { centreX - 20, 128, 40, 14 };

        // Les parties a gauche, l'energie a droite. Une forme longue ecarte les deux bords autant l'un que l'autre.
        // Une forme de douze parties : l'energie passe en liste, les noms des parties restent entiers.
        constexpr int yParties = 146, lTitreEnergie = 54, lEnchainer = 92, demiMax = 690;
        const int lForme = juce::jlimit (92, 190, largeurTexte (forme.getText()) + 44), lSansEnergie = lForme + 10 + 4 + m::row + 24 + lTitreEnergie + ecartMorceau + lEnchainer;
        energie.enListe = lSansEnergie + energie.largeurCompacte() + parties.largeurVoulue() > 2 * demiMax;
        energie.compact = ! energie.enListe;
        energie.resized();
        const int lEnergie = energie.enListe ? 76 : energie.largeurCompacte(), reste = lSansEnergie + lEnergie;
        const int demi = juce::jlimit (centreX - bordG, demiMax, (reste + parties.largeurVoulue() + 1) / 2);
        auto parts = juce::Rectangle<int> (centreX - demi, yParties, 2 * demi, m::row);
        forme.setBounds (parts.removeFromLeft (lForme));
        libelleDe (&forme) = {};
        parts.removeFromLeft (10);
        enchainer.setBounds (parts.removeFromRight (lEnchainer));
        parts.removeFromRight (ecartMorceau);
        energie.setBounds (parts.removeFromRight (lEnergie));
        libelleDe (&energie) = parts.removeFromRight (lTitreEnergie);
        parts.removeFromRight (24);
        // Etape CD (R5) : le bouton des parties ("±" : ajouter, supprimer) juste apres les cases.
        parties.setBounds (parts.withWidth (juce::jmin (parts.getWidth() - 4 - m::row, parties.largeurVoulue())));
        ajoutPartie.setBounds (parties.getRight() + 4, yParties, m::row, m::row);
        filets.push_back (180);
    }

    // La partition, puis les reglages de la voix choisie, puis (sur un chef) les accords.
    constexpr int xPartition = 142, basPartition = 650;
    const auto area = juce::Rectangle<int> (xPartition, yPartition, largeurBase - 2 * xPartition, basPartition - yPartition);
    cycle.setBounds (area);
    // Etape EB : au pied de la page, de part et d'autre de l'etat, ce qui peut s'annuler (la partition les montre ou les cache).
    cycle.boutonAnnuler().setBounds (bandeauAssigner() ? juce::Rectangle<int>() : juce::Rectangle<int> (bordG, hauteurBase - 25, 130, 20));
    cycle.boutonRetouche().setBounds (bandeauAssigner() ? juce::Rectangle<int>() : juce::Rectangle<int> (bordD - 130, hauteurBase - 25, 130, 20));
    vueReglages.setVisible (chef);
    vueReglages.setBounds (cycle.getX() + cycle.xDroite() + Cycle::largeurBloc - 136, cycle.getY() + 2, 136, 26);
    // Etape EC (retour de Fx sur la 0.12.0) : d'une vue a l'autre rien ne bouge, seules les portees changent de contenu.
    filets.push_back (656);
    if (cycle.sansPortees)
    {
        placerTable();
        apercu.setBounds (area.withY (659).withHeight (82));
    }
    else
        placerBandeau ({ centreX - 595, 659, 1190, 82 });
    if (chef)
    {
        filets.push_back (746);
        selecteur.setBounds (centreX - 595, 749, 1190, Selecteur::hauteur);
    }
    sporesGauche.setBounds (0, 0, Spores::largeur, hauteurBase);
    sporesDroite.setBounds (largeurBase - Spores::largeur, 0, Spores::largeur, hauteurBase);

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
