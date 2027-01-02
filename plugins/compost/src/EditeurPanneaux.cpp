// Interface de Compost : panneaux flottants Preferences et Preset, OSC, mode Assigner, ligne d'etat (decoupe de
// PluginEditor.cpp, etape CA de la chaine 8).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

int PluginEditor::nombrePupitres() const
{
    // Les instances du processus moins les chefs (sans chef : toutes sont des pupitres).
    const auto& commun = partage();
    return juce::jmax (0, commun.instances.load() - commun.chefs.load());
}

void PluginEditor::poserAdresseOsc()
{
    // Etape BG : une adresse lisible est prise (le fil d'envoi la lit au message suivant) ; sinon l'ancienne revient.
    processor.osc.choisir (adresseOsc.getText());
    adresseOsc.setText (processor.osc.adresse(), juce::dontSendNotification);
}

void PluginEditor::releverOsc()
{
    const int voulu = processor.oscActif.load() ? 2 : 1;
    if (ligneOsc.marche.getSelectedId() != voulu)
        ligneOsc.marche.setSelectedId (voulu, juce::dontSendNotification);
    if (! adresseOsc.hasKeyboardFocus (true) && adresseOsc.getText() != processor.osc.adresse())
        adresseOsc.setText (processor.osc.adresse(), juce::dontSendNotification);
    ligneOsc.essai.setEnabled (processor.oscActif.load());
}

void PluginEditor::placerPreferences()
{
    // Le panneau sous la roue, cale a droite ; une colonne : Assigner, Port MIDI, OSC et son adresse (etape BG), Chiffrage,
    // Critique, l'accordage (chef) et la sortie micro-tonale. Croches et Groove : sur la ligne Morceau (etape DG).
    const bool chef = valeur (processor, "mode") == 0;
    accordage.setVisible (chef); // etape BH : l'accordage vient du chef ; la sortie est a chaque instance
    microSortie.setVisible (true);
    constexpr int largeur = 260, marge = 12;
    int y = marge + 16 + 8;
    for (auto& l : panneauPrefs.libelles)
    {
        auto* x = l.second;
        if (! x->isVisible())
            continue;
        y += 15;
        int h = m::row;
        if (auto* cr = dynamic_cast<Crans*> (x))
        {
            cr->compact = true;
            x->setBounds (marge, y, juce::jmin (largeur - 2 * marge, cr->largeurCompacte()), h);
            x->setBounds (x->getBounds().withX ((largeur - x->getWidth()) / 2));
        }
        else
            x->setBounds (marge, y, largeur - 2 * marge, h);
        y += h + 10;
    }
    panneauPrefs.setBounds (preferences.getRight() - largeur, preferences.getBottom() + 6, largeur, y + 2);
}

// Etape BF (CHAINE-7.md, presets) -------------------------------------------------------------------------------------

BanquePresets::Liste PluginEditor::listePresets (int role)
{
    // Etape DG (Fx, 30/12/2026) : un seul menu de presets, sous le titre. Sur un chef, la banque principale par familles ;
    // chef comme pupitre, les presets de l'utilisateur (leur portee entre parentheses quand ce n'est pas tous les roles).
    // Etape EB : la meme banque, seule, pour le preset d'une voix.
    const bool chef = valeur (processor, "mode") == 0;
    BanquePresets::Liste l;
    const auto& b = PluginProcessor::banquePrincipale();
    if (role >= 0)
        l.titre = utf8 ("Preset de la voix ") + PluginProcessor::nomDeLaPortee (role);
    if (chef)
    {
        const int coche = role >= 0 ? processor.principalDeVoix (role) : PluginProcessor::indicePrincipal (processor.principalCourant());
        for (const auto& f : PluginProcessor::famillesPrincipales())
        {
            BanquePresets::Groupe g;
            g.nom = f.nom;
            for (size_t k = 0; k < b.size(); ++k) // deja dans l'ordre des crans : tempo croissant
                if (b[k].famille == f.id)
                {
                    auto detail = juce::String (b[k].tempo);
                    if (b[k].mesure != "4/4")
                        detail = b[k].mesure + utf8 (" · ") + detail;
                    g.articles.push_back ({ 1000 + static_cast<int> (k), b[k].nom, detail, utf8 ("Tempo conseillé : ") + juce::String (b[k].tempo) + " BPM, " + b[k].mesure + ".",
                                            static_cast<int> (k) == coche, true });
                }
            if (! g.articles.empty())
                l.groupes.push_back (std::move (g));
        }
    }
    if (role >= 0)
        return l;
    const auto miens = processor.presetsUtilisateur();
    presetsDuMenu = miens; // relecture : le choix vise la liste montree, meme si le dossier change pendant que le menu est ouvert
    const auto courant = processor.presetCourant();
    const auto identite = processor.identitePresetCourant();
    const auto estCourant = [&] (const PluginProcessor::Preset& p)
    { return identite.isNotEmpty() ? identite == (p.usine ? p.id : p.fichier.getFullPathName()) : p.nom == courant; };
    for (size_t k = 0; k < miens.size() && k < 500; ++k)
    {
        const auto& p = miens[k];
        const auto portee = p.portee != PluginProcessor::presetTous ? PluginProcessor::nomDeLaPortee (p.portee) : juce::String();
        l.miens.push_back ({ 2000 + static_cast<int> (k), p.nom, portee, p.nom, estCourant (p), chef || p.portee != PluginProcessor::presetTous });
    }
    l.avecMiens = true;
    l.renommable = std::any_of (miens.begin(), miens.end(), estCourant);
    return l;
}

void PluginEditor::ouvrirBanquePresets (bool ouvrir, int role)
{
    if (! ouvrir)
    {
        if (banquePresets.isVisible() && banquePresets.hasKeyboardFocus (true))
            contenu.grabKeyboardFocus();
        banquePresets.setVisible (false);
        return;
    }
    ouvrirPreferences (false);
    ouvrirBanque (false);
    ouvrirPanneauPreset (false);
    cibleBanque = role;
    banquePresets.montrer (listePresets (role));
    banquePresets.setBounds ((largeurBase - banquePresets.largeurVoulue()) / 2, 47, banquePresets.largeurVoulue(), banquePresets.hauteurVoulue());
    banquePresets.setVisible (true);
    banquePresets.toFront (false);
    if (isShowing())
        banquePresets.grabKeyboardFocus();
}

void PluginEditor::choisirDansMenuPresets (int id)
{
    juce::String erreur;
    if (id == 1)
        ouvrirPanneauPreset (true, false);
    else if (id == 2)
        ouvrirPanneauPreset (true, true);
    else if (id == 3)
    {
        const auto dossier = processor.dossierPresets();
        dossier.createDirectory();
        dossier.startAsProcess(); // le gestionnaire de fichiers du systeme
    }
    else if (id >= 1000 && id < 2000)
        choisirPrincipal (id - 1000);
    else if (id >= 2000)
    {
        const auto& miens = presetsDuMenu;
        if (id - 2000 < static_cast<int> (miens.size()) && ! processor.rappelerPreset (miens[static_cast<size_t> (id - 2000)], erreur))
            messagePreset = erreur;
    }
    if (erreur.isNotEmpty())
    {
        // Le refus se lit dans le panneau (Fermer le ferme), sous le menu ; rien a sauver (Sauver cache : un Entree
        // reflexe n'ecrit rien).
        renommage = false;
        ouvrirPanneauPreset (true, false);
        validerPreset.setVisible (false);
        nomPreset.setVisible (false);
        porteePreset.setVisible (false);
        panneauPreset.titre = utf8 ("Preset");
        placerPanneauPreset();
        messagePreset = erreur;
        textePreset.texte = erreur;
        textePreset.repaint();
    }
    releverPresets();
    adapter();
    if (banquePresets.isVisible() && cibleBanque < 0) // il reste ouvert : la coche suit
        banquePresets.montrer (listePresets());
}

void PluginEditor::ouvrirPanneauPreset (bool ouvrir, bool renommer)
{
    if (! ouvrir)
    {
        panneauPreset.setVisible (false);
        nomPreset.giveAwayKeyboardFocus();
        return;
    }
    ouvrirPreferences (false);
    ouvrirBanque (false);
    ouvrirBanquePresets (false);
    renommage = renommer;
    remplacerPreset = false;
    messagePreset.clear();
    textePreset.texte.clear();
    const bool chef = valeur (processor, "mode") == 0;
    const auto courant = processor.presetCourant();
    validerPreset.setVisible (true);
    nomPreset.setVisible (true);
    if (renommer)
    {
        presetARenommer = {};
        const auto identite = processor.identitePresetCourant();
        for (const auto& p : processor.presetsUtilisateur())
            if (identite.isNotEmpty() ? identite == p.fichier.getFullPathName() : p.nom == courant)
                presetARenommer = p;
        if (presetARenommer.fichier == juce::File())
        {
            panneauPreset.setVisible (false);
            messagePrincipal = utf8 ("Ce preset n'est plus dans le dossier."); // au pied de la page
            contenu.repaint();
            return;
        }
    }
    panneauPreset.titre = renommer ? utf8 ("Renommer le preset") : utf8 ("Sauver un preset");
    nomPreset.setText (renommer ? presetARenommer.nom : (titre.getButtonText() != "Compost" ? titre.getButtonText() : courant), juce::dontSendNotification);
    porteeRoleVue = processor.roleAfficheVu();
    porteePreset.options = { utf8 ("Tous les rôles"), PluginProcessor::nomDeLaPortee (porteeRoleVue) };
    porteePreset.curseur.setValue (chef ? 0.0 : 1.0, juce::dontSendNotification);
    porteePreset.setEnabled (chef); // un pupitre ne sauve que son role (le morceau vit dans le chef)
    porteePreset.setVisible (! renommer);
    validerPreset.setButtonText (renommer ? utf8 ("Renommer") : utf8 ("Sauver"));
    placerPanneauPreset();
    panneauPreset.setVisible (true);
    panneauPreset.toFront (false);
    nomPreset.selectAll();
    if (isShowing())
        nomPreset.grabKeyboardFocus();
}

void PluginEditor::placerPanneauPreset()
{
    constexpr int largeur = 300, marge = 12;
    int y = marge + 16 + 8 + 15;
    if (nomPreset.isVisible())
    {
        nomPreset.setBounds (marge, y, largeur - 2 * marge, m::row);
        y += m::row + 10;
    }
    if (porteePreset.isVisible())
    {
        y += 15;
        porteePreset.compact = true;
        const int l = juce::jmin (largeur - 2 * marge, porteePreset.largeurCompacte());
        porteePreset.setBounds ((largeur - l) / 2, y, l, m::row);
        y += m::row + 10;
    }
    textePreset.setBounds (marge, y, largeur - 2 * marge, 30);
    y += 30 + 4;
    fermerPreset.setBounds (largeur - marge - 84, y, 84, m::row);
    validerPreset.setBounds (fermerPreset.getX() - m::gap - 96, y, 96, m::row);
    y += m::row + marge;
    const int x = juce::jlimit (4, largeurBase - largeur - 4, titre.getBounds().getCentreX() - largeur / 2);
    panneauPreset.setBounds (x, titre.getBottom() + 6, largeur, y);
}

void PluginEditor::validerPanneauPreset()
{
    if (! validerPreset.isVisible())
        return;
    juce::String erreur;
    const auto nom = nomPreset.getText().trim();
    bool ok = false;
    if (renommage)
        ok = processor.renommerPreset (presetARenommer, nom, erreur);
    else
    {
        const int portee = porteePreset.choisie() == 0 ? PluginProcessor::presetTous : porteeRoleVue;
        ok = processor.sauverPreset (nom, portee, remplacerPreset, erreur);
        if (! ok && erreur.contains (utf8 ("existe déjà")))
        {
            // Un second clic remplace (le bouton le dit).
            remplacerPreset = true;
            erreur << utf8 (" : « Remplacer » l'écrase.");
            validerPreset.setButtonText (utf8 ("Remplacer"));
        }
    }
    if (ok)
    {
        ouvrirPanneauPreset (false);
        releverPresets();
        return;
    }
    messagePreset = erreur;
    textePreset.texte = erreur;
    textePreset.repaint();
}

void PluginEditor::MessagePreset::paint (juce::Graphics& g)
{
    g.setColour (droz::ui::colours::text);
    g.setFont (droz::ui::body (13.0f));
    g.drawFittedText (texte, getLocalBounds(), juce::Justification::centredLeft, 2, 1.0f);
}

void PluginEditor::ouvrirPreferences (bool ouvrir)
{
    if (ouvrir == panneauPrefs.isVisible())
        return;
    if (ouvrir)
    {
        fondPartition.curseur.setValue (processor.partitionPapier.load() ? 1.0 : 0.0, juce::dontSendNotification); // etat relu entre-temps
        placerPreferences();
        panneauPrefs.toFront (false);
    }
    panneauPrefs.setVisible (ouvrir);
    preferences.setToggleState (ouvrir, juce::dontSendNotification);
}

void PluginEditor::assigner (bool actif)
{
    // Etape BA1 (PALIER-5.md 8 ; point 15 des retours sur la 0.1.5) : le mode Assigner. Les macros passent sur la page
    // Libre ; la prochaine macro libre apprend (le prochain reglage touche par un geste lui va, sur toute sa plage, et
    // elle prend son nom). Le controleur se relie ensuite a la macro dans l'hote (MIDI Map de Live) : regle "assigner"
    // de FICHE.md. Fin : "Termine", ou plus aucune macro libre.
    auto& m = processor.lesMacros();
    if (actif && processor.casesLive().actif())
    {
        processor.casesLive().activer (false); // un seul mode a la fois
        modeConfigurer = false;
    }
    modeAssigner = actif;
    derniereAssignee = macroEnAttente = -1;
    if (actif)
    {
        if (m.page() != compost_plugin::Macros::pageLibre)
            m.choisirPage (compost_plugin::Macros::pageLibre);
        macros.ouvrir (-1);
        suivreAssigner();
    }
    else if (m.apprentissage() >= 0)
        m.apprendre (-1);
    assignerMidi.setToggleState (actif, juce::dontSendNotification);
    macros.actualiser();
    placer();
    contenu.repaint();
}

void PluginEditor::suivreConfigurer()
{
    // « Configurer » (0.16.0) : le device Max ouvre le mode ; chaque reglage touche ici prend un potard sur le device.
    auto& l = processor.casesLive();
    if (l.actif() != modeConfigurer)
    {
        if (l.actif() && modeAssigner)
            assigner (false); // un seul mode a la fois
        modeConfigurer = l.actif();
        consigneVue = {};
        placer();
        contenu.repaint();
    }
    if (! modeConfigurer)
        return;
    juce::String t;
    if (const int k = l.derniere(); k >= 0 && l.rang (k) >= 0)
        t << l.nomDe (k) << utf8 (" : ajouté au device. ");
    t << (l.pleine() ? utf8 ("Les 32 places sont prises : retire un réglage sur le device (x).")
                     : utf8 ("Touche un réglage : il apparaît sur le device Compost dans Live, prêt à mapper ou à automatiser."));
    if (t != consigneVue)
    {
        consigneVue = t;
        contenu.repaint();
    }
}

void PluginEditor::suivreAssigner()
{
    if (! modeAssigner)
        return;
    auto& m = processor.lesMacros();
    if (m.apprentissage() >= 0)
        return; // une macro attend son reglage
    if (m.page() != compost_plugin::Macros::pageLibre)
    {
        assigner (false); // la page a change : le mode s'arrete
        return;
    }
    // La macro qui vient d'apprendre devient la derniere assignee ; la suivante libre apprend.
    const int avant = derniereAssignee;
    if (macroEnAttente >= 0 && ! m.macro (macroEnAttente).cibles.empty())
        derniereAssignee = macroEnAttente;
    macroEnAttente = -1;
    int libre = -1;
    for (int k = 0; k < compost_plugin::Macros::nb && libre < 0; ++k)
        if (m.macro (k).cibles.empty())
            libre = k;
    if (libre < 0)
    {
        if (derniereAssignee != avant || macroEnAttente != -1)
            contenu.repaint(); // une fois : la consigne dit que tout est pris
        return; // plus de macro libre : la consigne le dit, "Termine" ferme
    }
    m.apprendre (libre);
    macroEnAttente = libre;
    contenu.repaint();
}

juce::String PluginEditor::texteAssigner() const
{
    const auto& m = processor.lesMacros();
    const int k = m.apprentissage();
    juce::String t;
    if (derniereAssignee >= 0)
        t << m.nomDe (derniereAssignee) << utf8 (" → Macro ") << (derniereAssignee + 1) << utf8 (". ");
    if (k >= 0)
        t << utf8 ("1. Clique un réglage : il va à la Macro ") << (k + 1)
          << utf8 (", qui prend son nom. 2. Dans Live, MIDI Map (Ctrl+M) : clique Macro ") << (k + 1)
          << utf8 (" du plugin, tourne un potard ou frappe un pad.");
    else
        t << utf8 ("Les 8 macros de la page Libre sont prises : retire un réglage d'une macro (clic sur son nom) ou « Terminé ».");
    return t;
}

juce::String PluginEditor::etatCourt (bool ligneDuHaut) const
{
    if (ligneDuHaut)
        return processor.vuLecture.load() ? utf8 ("Lecture, ") + juce::String (processor.vuBpm.load(), 1).replaceCharacter ('.', ',') + " BPM"
                                          : utf8 ("À l'arrêt");
    if (valeur (processor, "mode") == 0)
    {
        const auto& commun = partage();
        const int pupitres = juce::jmax (0, commun.instances.load() - juce::jmax (1, commun.chefs.load()));
        return juce::String (pupitres) + (pupitres > 1 ? " pupitres vus" : " pupitre vu");
    }
    return processor.vuChefPresent.load() ? utf8 ("Suit le chef") : utf8 ("Aucun chef vu");
}
