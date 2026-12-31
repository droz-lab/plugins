// Interface de Compost : ligne Morceau (banque principale, progression, banque des progressions), ligne
// Parties, panneau d'une case, styles, Joue (decoupe de PluginEditor.cpp, etape CA de la chaine 8).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

// Etape BA3 (PALIER-5.md 8) ----------------------------------------------------------------------------------------
int PluginEditor::presetMontre() const
{
    // Etape EC : pendant qu'on glisse le curseur, le cran vise ; sinon le preset pose.
    return presetsDeLUtilisateur ? juce::roundToInt (presets.getValue()) - 1 : PluginProcessor::indicePrincipal (processor.principalCourant());
}

juce::String PluginEditor::textePresets() const
{
    // Etape CE2 : le cran du preset principal pose ("12 / 61") ; aucun : "– / 61". Etape EB : le titre, juste a cote, le nomme.
    const auto& b = PluginProcessor::banquePrincipale();
    const int k = presetMontre();
    if (k < 0)
        return utf8 ("– / ") + juce::String (static_cast<int> (b.size()));
    return juce::String (k + 1) + " / " + juce::String (static_cast<int> (b.size()));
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
    // Etape DG : le titre nomme aussi le preset de l'utilisateur (rappele ou sauve), chef comme pupitre ; sur un preset de la
    // banque, celui d'un seul role ne prend pas sa place.
    auto nom = processor.presetCourant();
    if (const auto identite = processor.identitePresetCourant() + "|" + nom; identite != identiteVue)
    {
        identiteVue = identite; // le dossier n'est relu que quand le preset change
        courantEntier = false;
        for (const auto& x : processor.presetsUtilisateur())
            if (x.fichier.getFullPathName() == processor.identitePresetCourant())
                courantEntier = x.portee == PluginProcessor::presetTous;
    }
    if (nom.isEmpty() || (chef && k >= 0 && ! courantEntier))
        nom = chef && k >= 0 ? PluginProcessor::banquePrincipale()[static_cast<size_t> (k)].nom : juce::String ("Compost");
    if (chef && presetsDeLUtilisateur) // etape EC (retour de Fx) : le titre suit le curseur qu'on glisse
        if (const int vise = presetMontre(); vise >= 0 && vise < static_cast<int> (PluginProcessor::banquePrincipale().size()))
            nom = PluginProcessor::banquePrincipale()[static_cast<size_t> (vise)].nom;
    if (titre.getButtonText() != nom)
    {
        titre.setButtonText (nom);
        if (! presetsDeLUtilisateur) // un autre preset pose : la ligne du morceau reprend ses largeurs
            placer();
        contenu.repaint (titre.getBounds().expanded (40, 20));
    }
    if (presetsDeLUtilisateur || presets.isMouseButtonDown())
        return;
    presets.setEnabled (PluginProcessor::banquePrincipale().size() > 1);
    if (k >= 0 && juce::roundToInt (presets.getValue()) != k + 1)
    {
        presets.setValue (static_cast<double> (k + 1), juce::dontSendNotification); // ce n'est pas un geste : rien a poser
    }
    const auto texte = textePresets() + messagePrincipal;
    if (texte != presetsVus)
    {
        presetsVus = texte;
        contenu.repaint();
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

void PluginEditor::suivreCurseurPresets (double maintenant)
{
    // Etape EC : le curseur tenu sans bouger sur un cran pose ce preset, sans attendre qu'on le lache. En passant vite, rien
    // n'est pose : chaque preset recharge les huit voix.
    if (! presetsDeLUtilisateur || presetViseDepuis <= 0.0 || maintenant - presetViseDepuis < attentePreset)
        return;
    presetViseDepuis = 0.0;
    if (valeur (processor, "mode") == 0) // passe en pupitre entre-temps : rien a poser
        choisirPreset();
}

void PluginEditor::choisirPrincipal (int indice)
{
    juce::String erreur;
    messagePrincipal = processor.poserPrincipal (indice, erreur) ? juce::String() : erreur;
    if (messagePrincipal.isNotEmpty())
        processor.nommerPrincipal ({}); // un preset a moitie pose n'est pas nomme
    releverPresets();
    placer(); // le titre l'a deja nomme pendant le glisser : la ligne du morceau, elle, change maintenant
    if (banquePresets.isVisible()) // la coche suit
        banquePresets.montrer (listePresets (cibleBanque));
    contenu.repaint();
}

void PluginEditor::presetVoisin (int pas)
{
    // Etape EB : sans preset de la banque pose (un des tiens, ou aucun), on revient dans la banque la ou est le curseur.
    const int n = static_cast<int> (PluginProcessor::banquePrincipale().size());
    if (n == 0 || valeur (processor, "mode") != 0)
        return;
    const int k = PluginProcessor::indicePrincipal (processor.principalCourant());
    const int depart = k >= 0 ? k + pas : juce::roundToInt (presets.getValue()) - 1 + juce::jmin (0, pas);
    choisirPrincipal ((depart % n + n) % n);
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
    // Etape CC (R7 de Fx) : plus de panneau sur la partition. Les suggestions, la duree, le motif et la saisie de la case
    // ouverte sont dans la rangee du haut du selecteur ; la case garde son contour (Cycle). Aucune note n'est cachee.
    selecteur.panneauCase().setVisible (false);
    enAvant = false;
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
