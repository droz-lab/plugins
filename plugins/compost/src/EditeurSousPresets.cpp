// Interface de Compost, etape CD (CHAINE-8.md : R5, R3, cadenas de R4) : menus de sous-presets (voix et forme) avec les
// sous-presets de l'utilisateur et la case vide a la disquette, "(modifié)", cadenas par voix, ajouter et supprimer une
// partie de la forme. Fil de message seulement.
#include "EditeurCommun.h"
#include "Savoir.h"

//==============================================================================
juce::PopupMenu MenuSousPresets::menuComplet() const
{
    auto menu = *const_cast<MenuSousPresets*> (this)->getRootMenu();
    const int choisi = getSelectedId();
    for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();)
        if (auto& item = it.getItem(); item.itemID != 0)
            item.isTicked = item.itemID == choisi;
    if (completer)
        completer (menu);
    return menu;
}

void MenuSousPresets::showPopup()
{
    if (! completer)
    {
        juce::ComboBox::showPopup();
        return;
    }
    auto menu = menuComplet();
    int articles = 0;
    for (juce::PopupMenu::MenuItemIterator it (menu, false); it.next();)
    {
        ++articles;
        if (const auto* sous = it.getItem().subMenu.get(); sous != nullptr)
        {
            for (juce::PopupMenu::MenuItemIterator s (*sous, true); s.next();)
                ++articles;
        }
    }
    juce::PopupMenu::Options options;
    juce::Label* texte = nullptr;
    for (auto* c : getChildren())
        if ((texte = dynamic_cast<juce::Label*> (c)) != nullptr)
            break;
    if (texte != nullptr)
        options = getLookAndFeel().getOptionsForComboBoxPopupMenu (*this, *texte);
    else
        options = juce::PopupMenu::Options().withTargetComponent (this);
    const int n = LookCompost::colonnesPour (articles);
    options = options.withMinimumNumColumns (n).withMaximumNumColumns (n);
    menu.setLookAndFeel (&getLookAndFeel());
    juce::Component::SafePointer<MenuSousPresets> moi (this);
    menu.showMenuAsync (options, [moi] (int r)
    {
        if (moi == nullptr)
            return;
        moi->hidePopup(); // comme juce::ComboBox : le menu se rouvre ensuite (relecture CD)
        if (r == 0)
            return;
        if (r >= idExtras)
        {
            if (moi->choisirExtra)
                moi->choisirExtra (r);
        }
        else
        {
            moi->setSelectedId (r);
            if (moi->choisi)
                moi->choisi();
        }
    });
}

std::unique_ptr<juce::Drawable> MenuSousPresets::disquette()
{
    // Une disquette : le corps, l'etiquette en haut, le volet en bas (contours), dans la couleur du texte.
    juce::Path p;
    p.startNewSubPath (1.0f, 1.0f);
    p.lineTo (12.0f, 1.0f);
    p.lineTo (15.0f, 4.0f);
    p.lineTo (15.0f, 15.0f);
    p.lineTo (1.0f, 15.0f);
    p.closeSubPath();
    p.addRectangle (4.0f, 1.0f, 7.0f, 4.5f);
    p.addRectangle (3.5f, 9.0f, 9.0f, 6.0f);
    juce::Path trait;
    juce::PathStrokeType (1.3f).createStrokedPath (trait, p);
    auto d = std::make_unique<juce::DrawablePath>();
    d->setPath (trait);
    d->setFill (c::text);
    return d;
}

//==============================================================================
void PluginEditor::construireSousPresets()
{
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        auto& boite = menuDuRole (r);
        boite.completer = [this, r] (juce::PopupMenu& m) { completerMenuVoix (r, m); };
        boite.choisirExtra = [this, r] (int id) { choisirExtraVoix (r, id); };
        boite.choisi = [this, r] { processor.quitterPhrase (r); releverSousPresets(); }; // le jeu d'origine, rechoisi, doit s'entendre

        auto& cad = cadenasRoles[static_cast<size_t> (r)];
        cad = std::make_unique<juce::ShapeButton> ("cadenas", c::dim, c::text, c::text);
        cad->setShape (compost_editeur::cadenas (false), false, true, false);
        cad->setClickingTogglesState (false);
        cad->setTooltip (utf8 ("Cadenas de ") + utf8 (nomDePortee (r))
                         + utf8 (" : fermé, la voix garde son motif et ses réglages (et son muet) quand un preset de la banque "
                                 "principale se pose ; ouvert, le preset les change. Gardé avec le morceau. Défaut : ouvert."));
        cad->onClick = [this, r]
        {
            processor.verrouillerRole (r, ! processor.roleVerrouille (r));
            releverSousPresets();
        };
        contenu.addChildComponent (*cad);
    }
    forme.completer = [this] (juce::PopupMenu& m) { completerMenuForme (m); };
    forme.choisirExtra = [this] (int id) { choisirExtraForme (id); };

    ajoutPartie.setButtonText (utf8 ("±"));
    ajoutPartie.setTooltip (utf8 ("Ajouter ou supprimer une partie de la forme. Ajouter : juste après la partie jouée, une des "
                                  "parties de la forme (Couplet, Refrain...). Supprimer : la partie jouée (il en reste toujours "
                                  "une ; ses réglages restent rangés). La forme devient « (modifié) » : son menu la sauve dans "
                                  "sa case vide (la disquette). Pas sur la Boucle."));
    ajoutPartie.onClick = [this]
    {
        juce::Component::SafePointer<PluginEditor> moi (this);
        auto menu = menuAjoutPartie();
        menu.setLookAndFeel (&getLookAndFeel());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&ajoutPartie), [moi] (int r)
        {
            if (moi != nullptr && r > 0)
                moi->choisirDansMenuParties (r);
        });
    };
    contenu.addAndMakeVisible (ajoutPartie);
}

juce::PopupMenu PluginEditor::menuAjoutPartie() const
{
    juce::PopupMenu menu;
    const auto& plan = processor.planDeForme();
    const int rang = processor.partieDansLaForme();
    const int apres = rang >= 0 ? rang : static_cast<int> (plan.suite.size()) - 1;
    const auto nomApres = apres >= 0 && apres < static_cast<int> (plan.suite.size())
                              ? compost_plugin::accentuer (plan.emplacements[static_cast<size_t> (plan.suite[static_cast<size_t> (apres)])])
                              : juce::String();
    const bool boucle = processor.formeEnBoucle();
    menu.addSectionHeader (utf8 ("Ajouter après « ") + nomApres + utf8 (" »"));
    for (size_t e = 0; e < plan.emplacements.size(); ++e)
        menu.addItem (static_cast<int> (e) + 1, compost_plugin::accentuer (plan.emplacements[e]), ! boucle);
    menu.addSeparator();
    menu.addItem (idSupprimerPartie, utf8 ("Supprimer « ") + nomApres + utf8 (" » (la partie jouée)"), ! boucle && plan.suite.size() > 1);
    return menu;
}

void PluginEditor::choisirDansMenuParties (int id)
{
    const int rang = processor.partieDansLaForme();
    const int n = static_cast<int> (processor.planDeForme().suite.size());
    const int ici = rang >= 0 ? rang : n - 1;
    const bool fait = id == idSupprimerPartie ? processor.supprimerPartie (ici) : processor.ajouterPartie (ici, id - 1);
    if (fait)
    {
        parties.actualiser();
        releverSousPresets();
        placer();
    }
}

void PluginEditor::completerMenuVoix (int role, juce::PopupMenu& menu)
{
    // Variantes par genre, en tete : d'autres motifs pour cette voix dans son preset, chacun avec son son dans Humus.
    if (const int preset = processor.principalDeVoix (role); ! PluginProcessor::variantes (preset, role).empty() && valeur (processor, "mode") == 0)
    {
        const auto jeux = menu;
        menu.clear();
        menu.addSectionHeader (utf8 ("Variantes · ") + PluginProcessor::banquePrincipale()[static_cast<size_t> (preset)].nom);
        const int posee = processor.voixModifiee (role) ? 0 : processor.varianteDeVoix (role);
        menu.addItem (MenuSousPresets::idVariantes + 1, utf8 ("1. D'origine"), true, posee == 1);
        for (const auto& v : PluginProcessor::variantes (preset, role))
            menu.addItem (MenuSousPresets::idVariantes + v.numero, juce::String (v.numero) + ". " + v.nom, true, posee == v.numero && processor.nomSousPreset (role) == v.nom);
        for (juce::PopupMenu::MenuItemIterator it (jeux, false); it.next();)
            menu.addItem (it.getItem());
    }
    sousPresetsVus = processor.sousPresets (role);
    menu.addSectionHeader (utf8 ("Mes réglages de ") + utf8 (nomDePortee (role)).toLowerCase());
    for (size_t k = 0; k < sousPresetsVus.size(); ++k)
        menu.addItem (MenuSousPresets::idExtras + 1 + static_cast<int> (k), sousPresetsVus[k].nom, true,
                      sousPresetsVus[k].nom == processor.nomSousPreset (role) && ! processor.voixModifiee (role));
    const bool modifiee = processor.voixModifiee (role);
    juce::PopupMenu::Item vide (modifiee ? utf8 ("Sauver « ") + processor.texteMenuVoix (role) + utf8 (" »")
                                         : utf8 ("Case vide (rien de modifié)"));
    vide.itemID = MenuSousPresets::idExtras;
    vide.isEnabled = modifiee;
    vide.image = MenuSousPresets::disquette();
    menu.addItem (std::move (vide));
}

void PluginEditor::completerMenuForme (juce::PopupMenu& menu)
{
    sousPresetsVus = processor.sousPresets (PluginProcessor::presetForme);
    menu.addSectionHeader (utf8 ("Mes formes"));
    for (size_t k = 0; k < sousPresetsVus.size(); ++k)
        menu.addItem (MenuSousPresets::idExtras + 1 + static_cast<int> (k), sousPresetsVus[k].nom, true,
                      sousPresetsVus[k].nom == processor.nomFormeCourante() && ! processor.formeModifiee());
    const bool modifiee = processor.formeModifiee();
    juce::PopupMenu::Item vide (modifiee ? utf8 ("Sauver « ") + processor.texteMenuForme() + utf8 (" »")
                                         : utf8 ("Case vide (rien de modifié)"));
    vide.itemID = MenuSousPresets::idExtras;
    vide.isEnabled = modifiee;
    vide.image = MenuSousPresets::disquette();
    menu.addItem (std::move (vide));
}

void PluginEditor::choisirExtraVoix (int role, int id)
{
    juce::String erreur, nom;
    bool ok = false;
    if (id > MenuSousPresets::idVariantes)
        ok = processor.poserVariante (role, id - MenuSousPresets::idVariantes, erreur);
    else if (id == MenuSousPresets::idExtras)
        ok = processor.sauverSousPreset (role, nom, erreur);
    else if (const int k = id - MenuSousPresets::idExtras - 1; k >= 0 && k < static_cast<int> (sousPresetsVus.size()))
        ok = processor.rappelerSousPreset (sousPresetsVus[static_cast<size_t> (k)], erreur);
    if (! ok && erreur.isNotEmpty())
        selecteur.dire (erreur);
    releverSousPresets();
}

void PluginEditor::choisirExtraForme (int id)
{
    juce::String erreur, nom;
    bool ok = false;
    if (id == MenuSousPresets::idExtras)
        ok = processor.sauverSousPreset (PluginProcessor::presetForme, nom, erreur);
    else if (const int k = id - MenuSousPresets::idExtras - 1; k >= 0 && k < static_cast<int> (sousPresetsVus.size()))
        ok = processor.rappelerSousPreset (sousPresetsVus[static_cast<size_t> (k)], erreur);
    if (! ok && erreur.isNotEmpty())
        selecteur.dire (erreur);
    parties.actualiser();
    releverSousPresets();
    placer();
}

void PluginEditor::releverSousPresets()
{
    const bool chef = valeur (processor, "mode") == 0;
    for (int r = 0; r < compost_plugin::nbRoles; ++r)
    {
        auto& boite = menuDuRole (r);
        if (const auto t = processor.texteMenuVoix (r); t.isNotEmpty() && boite.getText() != t)
            boite.setText (t, juce::dontSendNotification);
        // Etape DG : la barre de motif ecrit ce que le menu dit ; le bouton du preset, le preset de la banque de la voix.
        auto& barre = glisses[static_cast<size_t> (r)];
        if (barre.getProperties()["motif"].toString() != boite.getText())
        {
            barre.getProperties().set ("motif", boite.getText());
            barre.repaint();
        }
        const int k = processor.principalDeVoix (r);
        const auto nom = k >= 0 ? PluginProcessor::banquePrincipale()[static_cast<size_t> (k)].nom : utf8 ("Preset");
        if (auto& preset = presetsVoix[static_cast<size_t> (r)]; preset.getButtonText() != nom)
        {
            preset.setButtonText (nom);
            preset.setTooltip (utf8 ("Preset de ") + utf8 (nomDuRole (r)) + (k >= 0 ? utf8 (" : ") + nom + ". " : utf8 (" : aucun. "))
                               + utf8 ("La voix prend le motif et les réglages d'un preset de la banque, et son son dans Humus, sans toucher aux "
                                       "autres voix ni à la grille."));
        }
        auto& cad = *cadenasRoles[static_cast<size_t> (r)];
        const bool ferme = processor.roleVerrouille (r);
        if (cad.getToggleState() != ferme)
        {
            cad.setToggleState (ferme, juce::dontSendNotification);
            cad.setShape (compost_editeur::cadenas (ferme), false, true, false);
            cad.setColours (ferme ? c::text : c::dim, c::text, c::text);
        }
        if (! chef)
            cad.setVisible (false);
    }
    if (const auto t = processor.texteMenuForme(); t.isNotEmpty() && forme.getText() != t)
    {
        forme.setText (t, juce::dontSendNotification);
        if (chef)
            placer(); // la largeur du menu suit son texte
    }
    const bool boucle = processor.formeEnBoucle();
    ajoutPartie.setEnabled (chef && ! boucle);
}
