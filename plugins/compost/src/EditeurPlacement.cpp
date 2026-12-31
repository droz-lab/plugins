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
    const int partie = processor.roleAfficheVu(); // etape AA : les reglages de la portee affichee, pas forcement celle jouee

    auto area = juce::Rectangle<int> (0, 0, largeurBase, hauteurBase);
    area.removeFromTop (m::header);
    area.removeFromBottom (m::footer);
    area = area.reduced (m::margin);

    const auto libelleDe = [this] (juce::Component* controle) -> juce::Rectangle<int>&
    {
        for (auto& l : libelles)
            if (l.controle == controle)
                return l.zone;
        jassertfalse;
        return libelles.front().zone;
    };
    // Etape BA1 (PALIER-5.md 8, "curseurs a cases") : un curseur a crans dont les options tiennent cote a cote dans sa place
    // devient une rangee de cases (une rangee de haut) ; sinon il garde son curseur et ses options dessous.
    const auto hauteurDe = [] (juce::Component* controle)
    {
        const auto* cr = dynamic_cast<Crans*> (controle);
        return cr != nullptr && ! cr->compact ? Crans::hauteur : m::row;
    };
    const auto ajuster = [] (juce::Component* controle, int largeur)
    {
        if (auto* cr = dynamic_cast<Crans*> (controle); cr != nullptr && cr->libelleCompact.isEmpty())
            cr->compact = cr->largeurCompacte() <= largeur;
    };
    // Une colonne : libelle au-dessus, controle dessous (un curseur a crans a ses options sous lui).
    const auto colonne = [&] (juce::Rectangle<int>& ligne, int largeur, juce::Component* controle)
    {
        auto col = ligne.removeFromLeft (juce::jmin (largeur, ligne.getWidth()));
        ligne.removeFromLeft (juce::jmin (m::gap, ligne.getWidth()));
        libelleDe (controle) = col.removeFromTop (14);
        ajuster (controle, col.getWidth());
        controle->setBounds (col.removeFromTop (hauteurDe (controle)));
        controle->setVisible (true);
    };
    const int hC = 14 + Crans::hauteur; // une rangee : libelle, curseur a crans et ses options

    // Ce que montre la page : la forme, la tonalite et la banque de progressions sur un chef seulement ; le cadre du bas
    // montre les reglages du role choisi. La graine n'est plus en facade (le de la tire ; elle reste un parametre de
    // l'hote).
    // Etape BA3 : la ligne Morceau (tonalite, progression, presets, de, ton et passage de la partie) et la ligne Parties
    // (forme, parties, energie, Enchainer) sur un chef deplie ; la banque, flottante, dans son panneau.
    const bool deplie = chef && ! processor.morceauReplie.load();
    juce::Component* duChef[] = { &tonique, &gamme, &de, &forme, &parties, &enchainer, &energie, &tonalite, &passage, &progression, &presets,
                                  &ajoutPartie }; // etape CD : + ajouter, supprimer une partie
    for (auto* x : duChef)
        x->setVisible (deplie);
    liste.setVisible (chef);
    for (auto& b : etiquettes)
        b.setVisible (chef);
    if (! chef)
        banque.setVisible (false);
    rang.setVisible (false); // etape BA3 : remplace par Presets (le reglage reste pour l'hote)
    graine.setVisible (false);
    // Etape CC : les menus de motifs des voix (menuDuRole) sont places et montres par Cycle::placerTitre.
    juce::Component* cadreTout[] = { &texture, &communes, &communesBasse, &basseApproche,
                                     &arpegeVitesse, &arpegeOctaves, &arpegeGate, &arpegeRedemarrage,
                                     &melodieAmbitus, &melodiePhrase, &melodieOrnements, &melodieForme, &melodiePassage,
                                     &melodieSilences, &melodieLiees, &melodieGlide, &accords, &sons, &duree, &rythme, &gateAccords, &ornementType, &ornements, &batterieBasseKick,
                                     &batterieRemplissage, &batterieVitesse, &batterieSwing, &batterieFantomes, &batterieOuverture,
                                     &accordsAccents, &melodieAccents, &groove,
                                     &nappeVoix, &nappeOuverture, &nappePlace, // etape AN
                                     &contrechantPlace, &contrechantContraire, // etape AO
                                     &fxMontee, &fxCourbe, // etape CF ; etape BA2 : les Clip suivent les portees
                                     &fxEcho, &fxCoupure, &fxDescente, &fxBalayage }; // etape DB
    for (auto* x : cadreTout)
        x->setVisible (false); // places plus bas selon le cas
    boutonCC.setVisible (false);
    for (int r = 0; r < compost_plugin::rolesMessages; ++r) // etape AK
    {
        ccCourbe[static_cast<size_t> (r)].setVisible (false);
        ccNumero[static_cast<size_t> (r)].setVisible (false);
        ccDucking[static_cast<size_t> (r)].setVisible (false);
    }
    melodieBend.setVisible (false); // etape AM
    for (auto& g : glisses)
        g.setVisible (false);
    zoneTitreRole = {};
    zonePhrase = {};
    selecteur.setVisible (chef);

    // Etape BA1 (PALIER-5.md 8) : une seule ligne d'en-tete, le second bandeau disparait. Le titre reste au centre et le
    // logo a gauche (charte, docs/HABILLAGE.md : drawHeader) ; a gauche du titre, Chef | Pupitre (bulle des pupitres) et
    // le role joue ; a droite, Changements, Taille, Ecoute, puis la roue des Preferences. Chaque intitule centre au-dessus
    // de son controle (11 points), tous les controles a la meme hauteur.
    bande = {};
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
        poserEnTete (joue, { x, 0, 136, 0 }); // etape BF : 150 (168 avant) pour faire place au menu Preset ; CE2 : 136, au titre
        zoneJoue = {};
        // Etape BF : le menu Preset entre "Joue" et le titre (centre). Etape CE2 : le titre est le bouton de la banque
        // principale, 200 de large au centre (le nom du preset pose ; il se resserre au-dela).
        constexpr int demiTitre = 100;
        poserEnTete (titre, { largeurBase / 2 - demiTitre, 0, 2 * demiTitre, 0 });
        {
            const int xPreset = x + 136 + 16;
            const int finPreset = largeurBase / 2 - demiTitre - 12;
            const int lPreset = juce::jlimit (80, juce::jmax (80, finPreset - xPreset), boutonPreset.largeurVoulue());
            poserEnTete (boutonPreset, { xPreset, 0, lPreset, 0 });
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
    if (panneauPreset.isVisible()) // etape BF : il suit le bouton (sa largeur suit le nom)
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
    area.removeFromTop (m::gap);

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
            constexpr int fixe = 8 + 120 + 6 + 170 + 6 + m::row; // etape CE2 : 61 crans, "12 / 61 Bossa nova"
            const int lProg = juce::jmax (0, juce::jmin (ligne.getWidth() - fixe, juce::jlimit (120, 260, progression.largeurVoulue())));
            auto z = ligne.removeFromLeft (lProg + fixe);
            libelleDe (&progression) = z.withHeight (14).withWidth (lProg);
            z.removeFromTop (14);
            auto r = z.removeFromTop (m::row);
            progression.setBounds (r.removeFromLeft (lProg));
            r.removeFromLeft (8);
            auto zp = r.removeFromLeft (120);
            presets.setBounds (zp);
            libelleDe (&presets) = zp.withY (zp.getY() - 14).withHeight (14).expanded (20, 0).withWidth (120 + 60);
            r.removeFromLeft (6);
            zoneTextePresets = r.removeFromLeft (170);
            r.removeFromLeft (6);
            de.setBounds (r.removeFromLeft (m::row).reduced (1));
        }
        area.removeFromTop (m::gap - 4);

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
    area.removeFromTop (m::gap);

    // Etape CC (R8 de Fx) : plus de bandeau des motifs sous la partition. Le menu de motifs de chaque voix est sous son
    // nom (Cycle::placerTitre) ; ses reglages propres (curseur de motif, facade, "Plus") dans le panneau flottant que sa roue
    // ouvre, pose sous sa ligne (placerPanneauVoix). La partition prend la place du bandeau.
    // Etape AB2 (PALIER-5.md 3.2 et 3.4) : les reglages du role affiche sur la grille des cinq colonnes des roles, chacune
    // coupee en deux demi-colonnes. La premiere demi-colonne porte le nom du role et "Plus" ; les reglages en facade
    // suivent (quatre au plus) ; "Plus" ouvre une rangee dessous avec les reglages avances, sur les memes lignes
    // verticales. Rien ne disparait : tous les reglages restent, a un clic au plus.
    const int largeurColonne = (area.getWidth() - 2 * m::gap - (compost_plugin::nbRoles - 1) * m::gap) / compost_plugin::nbRoles;
    const int demi = (largeurColonne - m::gap) / 2;
    const auto xDemi = [&] (int x0, int k) { return x0 + (k / 2) * (largeurColonne + m::gap) + (k % 2) * (demi + m::gap); };
    struct Place { juce::Component* controle; int demis; }; // controle nul : la phrase de la conduite des voix
    std::vector<Place> facade, avances;
    switch (partie)
    {
        case compost_plugin::partieBasse:
            facade = { { &basseApproche, 2 }, { &communesBasse, 2 } };
            break;
        case compost_plugin::partieArpege:
            facade = { { &arpegeVitesse, 2 }, { &arpegeOctaves, 2 }, { &arpegeGate, 2 } };
            avances = { { &arpegeRedemarrage, 2 } };
            break;
        case compost_plugin::partieMelodie:
            // Etape AH : les accents de la melodie en facade (la place libre de la rangee).
            facade = { { &melodieAmbitus, 2 }, { &melodiePhrase, 2 }, { &melodieForme, 1 }, { &melodiePassage, 2 }, { &melodieAccents, 2 } };
            avances = { { &melodieOrnements, 2 }, { &melodieSilences, 2 }, { &melodieLiees, 2 }, { &melodieGlide, 2 } };
            break;
        case compost_plugin::partieBatterie:
            // Etape AG : le Swing en facade ; fantomes et charley ouvert derriere "Plus".
            facade = { { &batterieVitesse, 2 }, { &batterieRemplissage, 2 }, { &batterieSwing, 2 } };
            avances = { { &batterieBasseKick, 2 }, { &batterieFantomes, 2 }, { &batterieOuverture, 2 } };
            break;
        case compost_plugin::partieNappe: // etape AN
            facade = { { &nappeVoix, 2 }, { &nappeOuverture, 2 }, { &nappePlace, 2 } };
            break;
        case compost_plugin::partieContrechant: // etape AO
            facade = { { &contrechantPlace, 2 }, { &contrechantContraire, 2 } };
            break;
        case compost_plugin::partieFx: // etape CF
            facade = { { &fxMontee, 2 }, { &fxCourbe, 3 } };
            // Etape DB : les quatre options sur une seconde rangee, toujours ouverte (pas derriere "Plus" : retour R2 de
            // Fx du 30/12, rien de cache).
            avances = { { &fxEcho, 2 }, { &fxCoupure, 2 }, { &fxDescente, 2 }, { &fxBalayage, 2 } };
            break;
        default:
            // Accords : sur un chef le cycle (nombre d'accords, duree, sons), puis la conduite des voix et sa phrase ; le
            // gate et les notes communes de la piste derriere "Plus". Le cycle n'est reglable que sur le chef.
            if (chef)
                facade = { { &accords, 1 }, { &duree, 2 }, { &sons, 2 } };
            facade.push_back ({ &texture, 2 });
            facade.push_back ({ nullptr, 2 });
            avances = { { &gateAccords, 2 }, { &communes, 2 } };
            if (chef)
                avances.push_back ({ &rythme, 2 }); // etape AD : derriere "Plus", comme le cycle seulement sur le chef
            // Etape AF : les ornements d'accords, sur chef et pupitre (le pupitre les demande au chef) ; le menu sur une
            // demi-colonne, pour tenir dans la rangee du chef (9 demi-colonnes).
            avances.push_back ({ &ornementType, 1 });
            avances.push_back ({ &ornements, 2 });
            avances.push_back ({ &accordsAccents, 2 }); // etape AH : sur un chef, une rangee de plus (au-dela de 9 demi-colonnes)
            break;
    }
    // Etape AK : les messages de controle de chaque role ton, derriere "Plus" (regle 18 : la place la plus simple). Le bouton
    // "CC" a la fin des reglages avances ; ouvert, ses trois reglages prennent la place des autres (la rangee ne grandit pas
    // pour la Melodie, ni pour l'Arpege ferme).
    if (partie >= 0 && partie < compost_plugin::rolesMessages)
    {
        const auto k = static_cast<size_t> (partie);
        const bool ouverts = (messagesOuverts >> partie) & 1;
        boutonCC.setButtonText (ouverts ? utf8 ("Retour") : utf8 ("Régler"));
        if (ouverts)
        {
            avances = { { &ccCourbe[k], 2 }, { &ccNumero[k], 2 }, { &ccDucking[k], 2 } };
            if (partie == compost_plugin::partieMelodie)
                avances.push_back ({ &melodieBend, 2 }); // etape AM : 9 demi-colonnes avec le bouton
        }
        avances.push_back ({ &boutonCC, 1 });
    }
    const bool toujoursOuvert = partie == compost_plugin::partieFx; // etape DB : la seconde rangee des FX, sans "Plus"
    const bool plusOuvert = ! avances.empty() && (toujoursOuvert || processor.plusOuvert (partie));
    // Les reglages avances prennent les demi-colonnes libres de la rangee quand ils y tiennent (Arpege, Batterie, Accords
    // d'un pupitre) ; sinon une rangee dessous (Melodie, Accords d'un chef), prise a la partition.
    const auto demisDe = [] (const std::vector<Place>& v) { int n = 0; for (const auto& x : v) n += x.demis; return n; };
    const bool memeRangee = demisDe (facade) + demisDe (avances) <= 9;
    if (plusOuvert && memeRangee)
        facade.insert (facade.end(), avances.begin(), avances.end());
    const auto texteDe = [this] (juce::Component* controle)
    {
        for (const auto& l : libelles)
            if (l.controle == controle)
                return l.texte;
        return juce::String();
    };
    panneauVoix.libelles.clear();
    const auto rangeeDeReglages = [&] (int x0, int y, const std::vector<Place>& places)
    {
        int k = 1; // apres la demi-colonne du nom
        for (const auto& place : places)
        {
            const int x = xDemi (x0, k);
            const int largeur = xDemi (x0, k + place.demis - 1) + demi - x;
            k += place.demis;
            if (place.controle == nullptr)
            {
                zonePhrase = { x, y + 14, largeur, Crans::hauteur };
                continue;
            }
            libelleDe (place.controle) = {}; // etape CC : l'intitule est dessine par le panneau de la voix
            panneauVoix.libelles.push_back ({ texteDe (place.controle), place.controle });
            ajuster (place.controle, largeur);
            place.controle->setBounds (x, y + 14, largeur, hauteurDe (place.controle));
            place.controle->setVisible (true);
        }
    };
    // Etape AH : des reglages avances qui depassent une rangee (9 demi-colonnes) passent a la suivante.
    std::vector<std::vector<Place>> rangeesAvances;
    for (const auto& place : avances)
    {
        if (rangeesAvances.empty() || demisDe (rangeesAvances.back()) + place.demis > 9)
            rangeesAvances.emplace_back();
        rangeesAvances.back().push_back (place);
    }
    const int hReglages = hC + (plusOuvert && ! memeRangee ? static_cast<int> (rangeesAvances.size()) * (8 + hC) : 0);
    {
        // Etape CC : le panneau de la voix, en coordonnees du panneau. En haut : le titre (dessine par le panneau), le
        // curseur de motif de la voix et "x" ; dessous la rangee des reglages ("Plus" dans la premiere demi-colonne), puis
        // les reglages avances.
        constexpr int x0 = 14, yRangee = 38;
        const int largeur = xDemi (x0, 10) - m::gap + 14;
        panneauVoix.setSize (largeur, yRangee + hReglages + 10);
        static const char* const quoi[compost_plugin::nbRoles] = { "jeu", "motif", "ordre", "densit\xc3\xa9", "patron", "motif", "jeu", "jeu" }; // etape DB : le 8e (FX) manquait
        panneauVoix.titre = utf8 ("Réglages · ") + utf8 (nomDePortee (partie)) + utf8 (" · ") + utf8 (quoi[juce::jlimit (0, compost_plugin::nbRoles - 1, partie)]);
        fermerVoix.setBounds (largeur - 14 - 24, 8, 24, 24);
        auto& g = glisses[static_cast<size_t> (juce::jlimit (0, compost_plugin::nbRoles - 1, partie))];
        g.setBounds (xDemi (x0, 4), 10, fermerVoix.getX() - 12 - xDemi (x0, 4), 20);
        g.setVisible (true);
        zoneTitreRole = {};
        plus.setVisible (! avances.empty() && ! toujoursOuvert);
        plus.setButtonText (plusOuvert ? utf8 ("Moins") : utf8 ("Plus"));
        // Pas d'etat allume : l'orange est reserve a ce qui joue (PALIER-5.md 3.5) ; le texte dit l'etat (Plus / Moins).
        plus.setBounds (x0, yRangee + 14, juce::jmin (demi, 72), m::row);
        rangeeDeReglages (x0, yRangee, facade);
        if (plusOuvert && ! memeRangee)
            for (size_t k = 0; k < rangeesAvances.size(); ++k)
                rangeeDeReglages (x0, yRangee + static_cast<int> (k + 1) * (hC + 8), rangeesAvances[k]);
    }

    // Le selecteur d'accords : un bandeau sous la partition, a hauteur fixe, toujours la sur un chef (rien ne saute
    // quand on choisit une case). Rien ne se recouvre.
    if (chef)
    {
        selecteur.setBounds (area.removeFromBottom (Selecteur::hauteur));
        area.removeFromBottom (m::gap);
    }
    else
        grilleOuverte = false;
    cycle.setBounds (area);
    // Etape BA4 : le bouton "Grille" au coin haut gauche de la partition (colonne des noms, rangee des chiffrages) ; ouvert,
    // le champ couvre la rangee des chiffrages, le message d'un refus a sa droite.
    boutonGrille.setVisible (chef);
    if (chef)
    {
        // En haut de la colonne des Clip (libre a la rangee des chiffrages) : le coin gauche porte deja le zoom, "Annuler la
        // note" et "Rendre les lignes" (Cycle). Etape CB : le panneau flottant s'ouvre dessous, cale a droite ; les
        // chiffrages restent lisibles et cliquables.
        boutonGrille.setBounds (area.getRight() - 68, area.getY() + 5, 64, 24);
        const int lP = juce::jmin (600, area.getWidth() - 2 * m::gap);
        panneauGrille.setBounds (boutonGrille.getRight() - lP, boutonGrille.getBottom() + 4, lP, 116);
        auto dedans = panneauGrille.getLocalBounds().reduced (14, 10);
        dedans.removeFromTop (22); // le titre
        grilleTexte.setBounds (dedans.removeFromTop (30));
        dedans.removeFromTop (6);
        aideGrille = dedans.removeFromTop (20);
        grilleRefus.setBounds (aideGrille);
    }
    grilleTexte.setVisible (chef && grilleOuverte);
    panneauGrille.setVisible (chef && grilleOuverte);
    if (panneauGrille.isVisible())
        panneauGrille.toFront (false);
    montrerRefusGrille();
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
    placerPanneauVoix(); // etape CC : sous la ligne de la voix affichee (apres les titres des voix)
    placerPanneauCase(); // etape BA3 : sous la case ouverte
}

void PluginEditor::placerPanneauVoix()
{
    // Etape CC (R8) : sous la ligne de la voix affichee, cale sur son menu de motifs ; au-dessus si la place manque dessous.
    // Ferme : cache. Une voix sans titre visible (partition vide, sortie de la vue par le zoom) : en haut de la partition.
    const int partie = juce::jlimit (0, compost_plugin::nbRoles - 1, processor.roleAfficheVu());
    auto z = zonesRoles[static_cast<size_t> (partie)];
    if (z.isEmpty())
        z = { cycle.getX() + 6, cycle.getY() + juce::roundToInt (Cycle::hauteurChiffrages) - 26, 100, 22 };
    const bool montre = reglagesOuverts;
    panneauVoix.setVisible (montre);
    cadre = {};
    if (! montre)
    {
        voixEnAvant = false;
        return;
    }
    const auto zc = cycle.getBounds();
    const int h = panneauVoix.getHeight(), l = panneauVoix.getWidth();
    const int x = juce::jlimit (zc.getX(), juce::jmax (zc.getX(), zc.getRight() - l), z.getX());
    int y = z.getBottom() + 4;
    if (y + h > zc.getBottom())
        y = juce::jmax (zc.getY(), z.getY() - 28 - h); // au-dessus du nom
    panneauVoix.setTopLeftPosition (x, y);
    if (! voixEnAvant)
    {
        // Par-dessus la partition (une fois, a l'ouverture) ; la banque, la grille, les Preferences et le Preset restent
        // au-dessus de lui.
        panneauVoix.toFront (false);
        for (juce::Component* x2 : { static_cast<juce::Component*> (&banque), static_cast<juce::Component*> (&panneauGrille),
                                     static_cast<juce::Component*> (&panneauPrefs),
                                     static_cast<juce::Component*> (&panneauPreset) })
            if (x2->isVisible())
                x2->toFront (false);
        voixEnAvant = true;
    }
    cadre = panneauVoix.getBounds();
}

void PluginEditor::ouvrirReglages (int role, bool ouvrir)
{
    if (ouvrir)
        processor.afficherRole (juce::jlimit (0, compost_plugin::nbRoles - 1, role));
    reglagesOuverts = ouvrir;
    placer();
    contenu.repaint();
}
