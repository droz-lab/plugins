// Interface de Compost : ligne Morceau (banque principale, progression, grille texte, banque des progressions), ligne
// Parties, panneau d'une case, styles, Joue (decoupe de PluginEditor.cpp, etape CA de la chaine 8).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

// Etape BA3 (PALIER-5.md 8) ----------------------------------------------------------------------------------------
juce::String PluginEditor::textePresets() const
{
    // Etape CE2 : le cran du preset principal pose et son nom ("12 / 45 Bossa nova") ; aucun : "– / 45".
    if (messagePrincipal.isNotEmpty())
        return messagePrincipal;
    const auto& b = PluginProcessor::banquePrincipale();
    const int k = PluginProcessor::indicePrincipal (processor.principalCourant());
    if (k < 0)
        return utf8 ("– / ") + juce::String (static_cast<int> (b.size()));
    return juce::String (k + 1) + " / " + juce::String (static_cast<int> (b.size())) + " " + b[static_cast<size_t> (k)].nom;
}

bool PluginEditor::releverProgression()
{
    const auto grille = cycle.grilleAffichee();
    if (grille == grilleVue && progression.getButtonText().isNotEmpty())
        return false;
    grilleVue = grille;
    const int avant = progression.largeurVoulue();
    progression.setButtonText (grille.isNotEmpty() ? grille : utf8 ("…"));
    progression.repaint();
    // Le bouton prend la largeur de sa grille (120 a 260) : la ligne ne se replace que si cette largeur change.
    return juce::jlimit (120, 260, avant) != juce::jlimit (120, 260, progression.largeurVoulue());
}

// Etape BB ------------------------------------------------------------------------------------------------------------
void PluginEditor::ouvrirGrille (bool ouvrir)
{
    grilleOuverte = ouvrir && valeur (processor, "mode") == 0;
    if (! grilleOuverte)
    {
        grilleMessage.clear();
        grilleTexte.giveAwayKeyboardFocus();
    }
    placer();
    if (grilleOuverte)
    {
        ouvrirBanque (false); // la banque couvrirait le message d'un refus
        grilleCycleVue.clear(); // relu du cycle joue a l'ouverture
        releverGrille();
        grilleTexte.grabKeyboardFocus(); // Echap et Entree vont au champ
        grilleTexte.moveCaretToEnd();
    }
    montrerRefusGrille();
    contenu.repaint();
}

void PluginEditor::montrerRefusGrille()
{
    grilleRefus.setText (grilleMessage.isNotEmpty() ? utf8 ("Grille refusée : ") + grilleMessage : juce::String(), juce::dontSendNotification);
    grilleRefus.setVisible (grilleOuverte && grilleMessage.isNotEmpty()); // etape CB : par-dessus l'aide du panneau
    // Pas d'etat allume : l'orange est reserve a ce qui joue (PALIER-5.md 3.5) ; le texte dit l'etat.
    boutonGrille.setButtonText (grilleOuverte ? utf8 ("Fermer") : utf8 ("Grille"));
}

void PluginEditor::releverGrille()
{
    if (! grilleTexte.isVisible())
        return;
    const auto texte = processor.grilleTexte();
    if (texte == grilleCycleVue)
        return;
    grilleCycleVue = texte;
    // Pendant la frappe, le texte tape reste : le cycle ne le remplace qu'une fois la grille posee ou abandonnee.
    if (! grilleTexte.hasKeyboardFocus (true))
        grilleTexte.setText (texte, juce::dontSendNotification);
}

void PluginEditor::poserGrilleTexte()
{
    // Entree sur la grille telle que le cycle la joue : rien a poser (les cases libres le restent, la duree aussi).
    if (grilleTexte.getText().trim() == grilleCycleVue.trim())
    {
        grilleMessage.clear();
        grilleTexte.giveAwayKeyboardFocus();
        montrerRefusGrille();
        return;
    }
    juce::String erreur;
    int position = 0;
    if (processor.appliquerGrille (grilleTexte.getText(), erreur, position))
    {
        grilleMessage.clear();
        grilleCycleVue.clear(); // la minuterie reecrit la grille depuis le cycle recompose
        grilleTexte.giveAwayKeyboardFocus();
    }
    else
    {
        grilleMessage = erreur;
        if (position > 0)
            grilleTexte.setCaretPosition (position - 1);
    }
    montrerRefusGrille();
}

void PluginEditor::releverPresets()
{
    // Etape CE2 : le curseur suit le preset principal pose (rien pendant que l'utilisateur le tient) ; le titre le nomme.
    const bool chef = valeur (processor, "mode") == 0;
    const auto id = processor.principalCourant();
    if (id != principalVu) // un autre preset (ou aucun) : le refus d'avant ne se montre plus
    {
        principalVu = id;
        if (id.isNotEmpty())
            messagePrincipal.clear();
    }
    const int k = PluginProcessor::indicePrincipal (id);
    const auto nom = chef && k >= 0 ? PluginProcessor::banquePrincipale()[static_cast<size_t> (k)].nom : juce::String ("Compost");
    if (titre.getButtonText() != nom)
    {
        titre.setButtonText (nom);
        placer();
        contenu.repaint (titre.getBounds().expanded (40, 20));
    }
    titre.setEnabled (chef);
    if (presetsDeLUtilisateur || presets.isMouseButtonDown())
        return;
    presets.setEnabled (PluginProcessor::banquePrincipale().size() > 1);
    if (k >= 0 && juce::roundToInt (presets.getValue()) != k + 1)
    {
        presetsDeLUtilisateur = true; // ce n'est pas un geste : rien a poser
        presets.setValue (static_cast<double> (k + 1), juce::dontSendNotification);
        presetsDeLUtilisateur = false;
    }
    const auto texte = textePresets();
    if (texte != presetsVus)
    {
        presetsVus = texte;
        contenu.repaint (zoneTextePresets);
    }
}

void PluginEditor::choisirPreset()
{
    // Etape CE2 : le cran vise devient le preset principal (clic, glisser lache, molette, clavier, double-clic).
    const int k = juce::roundToInt (presets.getValue()) - 1;
    if (k != PluginProcessor::indicePrincipal (processor.principalCourant()))
        choisirPrincipal (k);
    releverPresets();
}

void PluginEditor::choisirPrincipal (int indice)
{
    juce::String erreur;
    messagePrincipal = processor.poserPrincipal (indice, erreur) ? juce::String() : erreur;
    if (messagePrincipal.isNotEmpty())
        processor.nommerPrincipal ({}); // un preset a moitie pose n'est pas nomme
    releverPresets();
    contenu.repaint();
}

juce::PopupMenu PluginEditor::menuBanquePrincipale() const
{
    // Etape CE2 (R4) : le grand menu, une colonne par famille (l'ordre du cadrage), les presets du plus lent au plus
    // rapide, avec leur tempo conseille ; le preset pose est coche. Identifiants : 1 + indice dans la banque.
    juce::PopupMenu menu;
    const auto& b = PluginProcessor::banquePrincipale();
    const auto courant = processor.principalCourant();
    bool premiere = true;
    for (const auto& f : PluginProcessor::famillesPrincipales())
    {
        std::vector<size_t> rangs;
        for (size_t k = 0; k < b.size(); ++k)
            if (b[k].famille == f.id)
                rangs.push_back (k);
        if (rangs.empty())
            continue;
        if (! premiere)
            menu.addColumnBreak();
        premiere = false;
        menu.addSectionHeader (f.nom);
        for (const auto k : rangs) // deja dans l'ordre des crans : tempo croissant
        {
            const auto& x = b[k];
            auto texte = x.nom + "   " + juce::String (x.tempo);
            if (x.mesure != "4/4")
                texte << " · " << x.mesure;
            juce::PopupMenu::Item item (texte);
            item.itemID = 1 + static_cast<int> (k);
            item.isTicked = x.id == courant;
            menu.addItem (item);
        }
    }
    return menu;
}

void PluginEditor::ouvrirBanque (bool ouvrir)
{
    if (ouvrir && valeur (processor, "mode") != 0)
        ouvrir = false;
    if (ouvrir == banque.isVisible())
        return;
    if (ouvrir)
    {
        ouvrirPreferences (false);
        liste.relever();
    }
    banque.setVisible (ouvrir);
    if (ouvrir)
    {
        banque.toFront (false);
        if (panneauPrefs.isVisible())
            panneauPrefs.toFront (false);
    }
    contenu.repaint();
}

void PluginEditor::replierMorceau (bool replie)
{
    processor.morceauReplie = replie;
    if (replie)
        ouvrirBanque (false);
    placer();
    contenu.repaint();
}

juce::String PluginEditor::resumeMorceau() const
{
    // Ligne Morceau repliee : la tonalite, la progression, la forme et la partie jouee, en une phrase.
    juce::String t;
    t << tonique.getText() << " " << gamme.getText().toLowerCase();
    if (grilleVue.isNotEmpty())
        t << utf8 ("  ·  ") << grilleVue;
    t << utf8 ("  ·  ") << forme.getText();
    if (const int j = parties.caseJouee(); j >= 0)
        t << utf8 ("  ·  ") << parties.nomCase (j);
    return t;
}

void PluginEditor::placerPanneauCase()
{
    // Sous le chiffrage de la case ouverte, aligne sur elle, sans sortir de la partition (rien ne bouge dessous).
    auto& panneau = selecteur.panneauCase();
    const int i = selecteur.indice();
    if (i < 0 || valeur (processor, "mode") != 0)
    {
        panneau.setVisible (false);
        enAvant = false;
        return;
    }
    auto zone = cycle.zoneChiffrageDe (i);
    if (zone.isEmpty())
        zone = { 0, 0, cycle.getWidth(), 30 };
    zone += cycle.getPosition();
    const auto partition = cycle.getBounds();
    const int x = juce::jlimit (partition.getX(), juce::jmax (partition.getX(), partition.getRight() - panneau.getWidth()), zone.getX());
    panneau.setTopLeftPosition (x, zone.getBottom() + 2);
    if (! panneau.isVisible() || ! enAvant)
    {
        // Par-dessus la partition (une fois, a l'ouverture) ; la banque et les Preferences restent au-dessus de lui.
        panneau.setVisible (true);
        panneau.toFront (false);
        if (banque.isVisible())
            banque.toFront (false);
        if (panneauPrefs.isVisible())
            panneauPrefs.toFront (false);
        enAvant = true;
    }
}

void PluginEditor::basculerStyle (int k)
{
    // Une etiquette : 100 % <-> 0 %. Un poids partiel (un etat d'avant, "un peu de" a 35 %, ou une automation) compte
    // comme allume : le clic l'eteint.
    if (k < 0 || k >= compost_plugin::nbStylesPeses)
        return;
    if (auto* param = processor.apvts.getParameter (compost_plugin::idsPoids[k]))
    {
        const bool allume = processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load() > 0.005f;
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (allume ? 0.0f : 1.0f));
        param->endChangeGesture();
    }
    releverStyles();
    releverFormes();
}

void PluginEditor::releverStyles()
{
    // Les etiquettes montrent les poids tels qu'ils sont (automation, emplacement, etat) : allumee si le poids n'est pas
    // nul ; un poids partiel le dit dans son texte ("Latin 35 %").
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
    {
        const int w = juce::roundToInt (processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load() * 100.0f);
        auto& b = etiquettes[static_cast<size_t> (k)];
        b.setToggleState (w > 0, juce::dontSendNotification);
        const auto texte = w > 0 && w < 100 ? nomEtiquette (k) + " " + juce::String (w) + " %" : nomEtiquette (k);
        if (b.getButtonText() != texte)
            b.setButtonText (texte);
    }
}

void PluginEditor::releverJoue()
{
    // Le menu "joue" montre le role de la piste ; sur un chef, un role sans portee est grise (on ne joue pas un role
    // retire : sa portee se remet par "+").
    const int role = processor.roleDeLaPiste();
    const int posees = valeur (processor, "mode") == 0 ? processor.porteesVues() : toutesLesPortees;
    if (posees != porteesJoueVues || role != joueVu)
    {
        porteesJoueVues = posees;
        for (int r = 0; r < compost_plugin::nbRoles; ++r)
            joue.setItemEnabled (r + 1, (posees & (1 << r)) != 0 || r == role);
    }
    // Etape BA1 : "Tous les roles" quand la piste envoie tous les roles (reglage sortie).
    const int voulu = valeur (processor, "sortie") == 1 ? idTousLesRoles : role + 1;
    if (role != joueVu || joue.getSelectedId() != voulu)
        joue.setSelectedId (voulu, juce::dontSendNotification);
    joueVu = role;
}

void PluginEditor::releverFormes()
{
    // Le menu des formes, de la plus courante a la plus rare, celles des styles allumes d'abord (regle
    // forme-filtre-style) ; refait seulement quand cet ordre change.
    if (const auto e = empreintePoids (processor); e == poidsDesFormes && forme.getNumItems() > 0)
        return;
    else
        poidsDesFormes = e;
    const auto& base = compost_plugin::baseEmbarquee();
    std::vector<std::pair<std::string, double>> poids;
    for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
        poids.emplace_back (compost_plugin::stylesPeses[k], processor.apvts.getRawParameterValue (compost_plugin::idsPoids[k])->load());
    const auto classees = compost::formesClassees (base, poids);
    juce::String cle;
    for (const auto* f : classees)
        cle << f->numero << ",";
    if (cle == formesVues && forme.getNumItems() > 0)
        return;
    formesVues = cle;
    forme.clear (juce::dontSendNotification);
    for (const auto* f : classees)
        forme.addItem (compost_plugin::accentuer (f->nom), f->numero + 1);
    forme.setSelectedId (valeur (processor, "forme") + 1, juce::dontSendNotification);
}
