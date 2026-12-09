// Interface de Compost : la banque de progressions (decoupe de PluginEditor.cpp, etape AA).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

//==============================================================================

ListeProgressions::ListeProgressions (PluginProcessor& p) : processor (p), boite ("progressions", this)
{
    boite.setRowHeight (hauteurLigne);
    boite.setColour (juce::ListBox::backgroundColourId, c::panel);
    boite.setColour (juce::ListBox::outlineColourId, c::line);
    boite.setOutlineThickness (1);
    boite.setTooltip (utf8 ("Les progressions du style, de la plus commune à la plus rare. Clic : l'entendre et l'essayer. "
                            "Reclic (ou Entrée) : la garder, ses accords vont au cycle."));
    addAndMakeVisible (boite);
    // Etape X : plus de menu de style (les etiquettes de la banque sont les poids) ; un filtre garde par un etat d'avant
    // se montre et s'enleve ici.
    sansFiltreStyle.setTooltip (utf8 ("Ce morceau garde un filtre de style d'une version d'avant : seules les progressions "
                                      "courantes dans ce style sont montrées. Clic : tout montrer."));
    sansFiltreStyle.onClick = [this]
    {
        processor.filtreStyle = -1;
        relever();
    };
    addChildComponent (sansFiltreStyle);
    recherche.setTextToShowWhenEmpty (utf8 ("Chercher : ii V I"), c::dim);
    recherche.setTooltip (utf8 ("Taper des accords (chiffrage classique ou moderne, séparés par des espaces) : la liste ne montre "
                                "que les progressions qui les jouent à la suite, le dernier pouvant être le début d'un chiffrage "
                                "(\"ii V\" trouve ii V7). Majuscules et minuscules comptent (ii n'est pas II). Vide : toutes."));
    recherche.setFont (droz::ui::body (14.0f));
    recherche.setColour (juce::TextEditor::backgroundColourId, c::panel);
    recherche.setColour (juce::TextEditor::outlineColourId, c::line);
    recherche.setColour (juce::TextEditor::focusedOutlineColourId, c::dim);
    recherche.setColour (juce::TextEditor::textColourId, c::text);
    recherche.setIndents (6, 4);
    recherche.onTextChange = [this] { chercher (recherche.getText()); };
    recherche.onEscapeKey = [this] { recherche.clear(); chercher ({}); };
    addAndMakeVisible (recherche);
    filtreFam.addItem (utf8 ("Fonctions : toutes"), 1); // etape BA3 (PALIER-5.md 8) : ce que fait la grille
    for (int k = 0; k < compost::nbFamilles; ++k)
        filtreFam.addItem (utf8 (compost::familles()[static_cast<size_t> (k)].nom), k + 2);
    filtreFam.setTooltip (utf8 ("Entrée par famille de fonctions : montre seulement les progressions qui la portent "
                                "(cadences, schémas comme l'andalouse ou l'axe I V vi IV, emprunts...), toujours de la plus "
                                "commune à la plus rare. S'ajoute au filtre par style. Rien n'est retiré du catalogue : le "
                                "curseur Commune → Rare et le dé parcourent toujours toute la liste. Par défaut : toutes."));
    filtreFam.setSelectedId (processor.filtreFamille.load() + 2, juce::dontSendNotification);
    filtreFam.onChange = [this]
    {
        processor.filtreFamille = juce::jlimit (-1, compost::nbFamilles - 1, filtreFam.getSelectedId() - 2);
        relever();
    };
    addAndMakeVisible (filtreFam);
    relever();
    startTimerHz (10);
}

ListeProgressions::~ListeProgressions()
{
    stopTimer();
}

bool ListeProgressions::relever()
{
    const auto nouvelle = processor.chef().liste();
    const int moderne = valeur (processor, "chiffrage");
    const auto choixActuel = processor.choixCourant();
    bool changee = false;
    if (nouvelle != vue || moderne != vusModerne)
    {
        const bool autreListe = nouvelle != vue;
        vue = nouvelle;
        vusModerne = moderne;
        textes.clear();
        accordsAffiches.clear();
        accordsClassiques.clear();
        if (vue != nullptr)
        {
            const auto& base = compost_plugin::baseEmbarquee();
            for (const auto& l : vue->lignes)
            {
                juce::String t;
                juce::StringArray affiches, classiques;
                for (const auto& a : l.cases)
                {
                    const auto affiche = utf8 (compost_plugin::chiffrageAffiche (base, vue->contexte.gamme, a, moderne == 1));
                    t << (t.isEmpty() ? "" : "  ") << affiche;
                    affiches.add (affiche);
                    classiques.add (utf8 (a));
                }
                textes.push_back (t);
                accordsAffiches.push_back (affiches);
                accordsClassiques.push_back (classiques);
            }
            info.clear();
            if (! vue->erreur.empty())
                info = utf8 ("Liste impossible : ") + utf8 (vue->erreur);
            else
                info << utf8 ("Montrées : ") << partTexte (vue->masse) << utf8 (" du style, sur ")
                     << nombreTexte (vue->permises) << (vue->permises > 9.0e15 ? utf8 (" environ") : juce::String())
                     << utf8 (" progressions permises");
        }
        filtrer();
        boite.updateContent();
        if (autreListe)
        {
            boite.deselectAllRows(); // une ligne preselectionnee dans l'ancienne liste ne designe plus la meme progression
            essai = -1;
        }
        choixVu = {};                // pour retrouver la ligne jouee dans la nouvelle liste
        jouee = -2;
        changee = true;
    }
    if (const int f = processor.filtreStyle.load(), g = processor.filtreFamille.load(); f != filtreVu || g != filtreFamilleVu)
    {
        // Un filtre a change (menu, etat relu) : autres rangees montrees, la selection ne vaut plus.
        filtreFam.setSelectedId (g + 2, juce::dontSendNotification);
        sansFiltreStyle.setButtonText (utf8 ("Style ") + nomStyle (f) + utf8 (" seulement  \xc3\x97"));
        sansFiltreStyle.setVisible (f >= 0);
        resized();
        filtrer();
        boite.updateContent();
        boite.deselectAllRows();
        essai = -1;
        jouee = -2;
        changee = true;
    }
    if (const bool a = aJour(); a != aJourVu)
    {
        aJourVu = a;
        changee = true;
    }
    if (changee || ! (choixActuel == choixVu))
    {
        choixVu = choixActuel;
        const int avant = jouee;
        jouee = -1;
        horsListe = false;
        if (vue != nullptr && choixActuel.rempli && compost_plugin::memeListe (vue->contexte, choixActuel.contexte))
        {
            horsListe = true;
            for (size_t i = 0; i < vue->lignes.size() && jouee < 0; ++i)
            {
                const auto& l = vue->lignes[i];
                bool meme = static_cast<int> (l.cases.size()) == choixActuel.contexte.accords;
                for (size_t k = 0; k < l.cases.size() && meme; ++k)
                    meme = compost_plugin::accordDuChoix (choixActuel, static_cast<int> (k)) == l.cases[k];
                if (meme)
                    jouee = static_cast<int> (i);
            }
            horsListe = jouee < 0 && vue->erreur.empty();
        }
        if (jouee >= 0 && jouee != avant && rangeeDe (jouee) >= 0)
            boite.scrollToEnsureRowIsOnscreen (rangeeDe (jouee));
        changee = true;
    }
    if (changee)
    {
        boite.repaint();
        repaint();
    }
    return vue != nullptr;
}

void ListeProgressions::filtrer()
{
    filtreVu = processor.filtreStyle.load();
    filtreFamilleVu = processor.filtreFamille.load();
    montrees.clear();
    partMax = 0.0;
    if (vue == nullptr)
        return;
    for (const auto& l : vue->lignes) // etape BA3 : la barre de la Part, relative a la plus courante
        partMax = juce::jmax (partMax, l.part);
    const bool filtrant = filtreVu >= 0 && vue->notee;
    const bool parFamille = filtreFamilleVu >= 0 && vue->familles;
    const bool parRecherche = ! cherches.isEmpty() && accordsAffiches.size() == vue->lignes.size();
    for (size_t i = 0; i < vue->lignes.size(); ++i)
        if ((! filtrant || compost_plugin::montreeParFiltre (vue->lignes[i], filtreVu))
            && (! parFamille || compost_plugin::montreeParFamille (vue->lignes[i], filtreFamilleVu))
            && (! parRecherche || contient (accordsAffiches[i], cherches) || contient (accordsClassiques[i], cherches)))
            montrees.push_back (static_cast<int> (i));
}

bool ListeProgressions::contient (const juce::StringArray& accords, const juce::StringArray& voulus)
{
    // Les accords voulus a la suite dans la progression ; le dernier peut n'etre que le debut d'un chiffrage. Les
    // majuscules comptent (ii n'est pas II). Rien de voulu : oui.
    const int n = accords.size(), k = voulus.size();
    if (k == 0)
        return true;
    for (int debut = 0; debut + k <= n; ++debut)
    {
        bool ok = true;
        for (int j = 0; j < k && ok; ++j)
            ok = j + 1 < k ? accords[debut + j] == voulus[j] : accords[debut + j].startsWith (voulus[j]);
        if (ok)
            return true;
    }
    return false;
}

void ListeProgressions::chercher (const juce::String& texte)
{
    juce::StringArray voulus;
    voulus.addTokens (texte.replace (",", " ").replace ("-", " "), " ", "");
    voulus.removeEmptyStrings();
    voulus.trim();
    if (recherche.getText() != texte)
        recherche.setText (texte, juce::dontSendNotification);
    if (voulus == cherches)
        return;
    cherches = voulus;
    filtrer();
    boite.updateContent();
    boite.deselectAllRows();
    essai = -1;
    if (jouee >= 0 && rangeeDe (jouee) >= 0)
        boite.scrollToEnsureRowIsOnscreen (rangeeDe (jouee));
    boite.repaint();
    repaint();
}

int ListeProgressions::ligneDe (int rangee) const noexcept
{
    return rangee >= 0 && rangee < nbMontrees() ? montrees[static_cast<size_t> (rangee)] : -1;
}

int ListeProgressions::rangeeDe (int ligne) const noexcept
{
    const auto it = std::lower_bound (montrees.begin(), montrees.end(), ligne);
    return it != montrees.end() && *it == ligne ? static_cast<int> (it - montrees.begin()) : -1;
}

juce::String ListeProgressions::chiffrage (int ligne) const
{
    return ligne >= 0 && ligne < static_cast<int> (textes.size()) ? textes[static_cast<size_t> (ligne)] : juce::String();
}

juce::String ListeProgressions::etiquette (int ligne) const
{
    // Le style ou la progression est la plus courante, avec son score (etape H, regle style-score), s'il depasse 1 ;
    // sinon la rotation d'une boucle deja listee (etape G). Les familles de fonctions ont leur texte (famillesTexte).
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return {};
    const auto& l = vue->lignes[static_cast<size_t> (ligne)];
    if (vue->notee)
    {
        const auto meilleur = std::max_element (l.scores.begin(), l.scores.end());
        if (*meilleur >= static_cast<float> (compost::seuilFiltreStyle))
            return nomStyle (static_cast<int> (meilleur - l.scores.begin())) + " " + scoreTexte (*meilleur);
    }
    return l.rotationDe >= 0 ? utf8 ("rotation du ") + juce::String (l.rotationDe + 1) : juce::String();
}

juce::String ListeProgressions::famillesTexte (int ligne) const
{
    if (vue == nullptr || ! vue->familles || ligne < 0 || ligne >= nbLignes())
        return {};
    return utf8 (compost::nomsFamilles (vue->lignes[static_cast<size_t> (ligne)].familles));
}

juce::String ListeProgressions::texteLigne (int ligne) const
{
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return {};
    return juce::String (ligne + 1) + "  " + chiffrage (ligne) + "  " + partTexte (vue->lignes[static_cast<size_t> (ligne)].part)
           + (etiquette (ligne).isNotEmpty() ? "  " + etiquette (ligne) : juce::String())
           + (famillesTexte (ligne).isNotEmpty() ? "  [" + famillesTexte (ligne) + "]" : juce::String());
}

juce::String ListeProgressions::getTooltipForRow (int rangee)
{
    const int ligne = ligneDe (rangee);
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return {};
    juce::String t;
    const auto& l = vue->lignes[static_cast<size_t> (ligne)];
    t << utf8 ("N° ") << (ligne + 1) << " : " << chiffrage (ligne) << utf8 (". Part du style : ") << partTexte (l.part)
      << utf8 (" (probabilité du modèle de style, pas un nombre de morceaux).");
    if (vue->notee)
    {
        // Les styles du plus au moins courant : 1 = aussi courante qu'en moyenne des styles.
        std::array<int, compost_plugin::nbStylesPeses> ordre {};
        for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
            ordre[static_cast<size_t> (k)] = k;
        std::stable_sort (ordre.begin(), ordre.end(), [&] (int a, int b) { return l.scores[static_cast<size_t> (a)] > l.scores[static_cast<size_t> (b)]; });
        t << utf8 (" Scores de style (1 = aussi courante qu'en moyenne) : ");
        for (int k = 0; k < compost_plugin::nbStylesPeses; ++k)
            t << (k > 0 ? ", " : "") << nomStyle (ordre[static_cast<size_t> (k)]) << " " << scoreTexte (l.scores[static_cast<size_t> (ordre[static_cast<size_t> (k)])]);
        t << ".";
    }
    if (vue->familles && l.familles != 0)
    {
        t << utf8 (" Familles de fonctions : ");
        bool premiere = true;
        for (int k = 0; k < compost::nbFamilles; ++k)
            if ((l.familles & (1u << k)) != 0)
            {
                t << (premiere ? "" : ", ") << utf8 (compost::familles()[static_cast<size_t> (k)].nom);
                premiere = false;
            }
        t << ".";
    }
    if (l.rotationDe >= 0)
        t << utf8 (" Même boucle que le n° ") << (l.rotationDe + 1) << utf8 (", jouée à partir d'une autre case.");
    t << utf8 (" Clic : l'entendre et l'essayer. Reclic : la garder.");
    return t;
}

void ListeProgressions::paintListBoxItem (int rangee, juce::Graphics& g, int largeur, int hauteur, bool selectionnee)
{
    const int ligne = ligneDe (rangee);
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes())
        return;
    const bool joue = ligne == jouee;
    if (selectionnee)
    {
        g.setColour (c::line);
        g.fillRect (0, 0, largeur, hauteur);
    }
    // Etape BA3 (PALIER-5.md 8, "Banque") : une ligne par grille, compacte : n, grille, fonctions (familles), Part avec une
    // barre relative a la plus courante. Les colonnes suivent celles de l'en-tete (colonnes()).
    const auto col = colonnes (largeur);
    const auto& l = vue->lignes[static_cast<size_t> (ligne)];
    g.setFont (droz::ui::body (13.0f));
    g.setColour (joue ? c::accent : c::dim);
    g.drawText (juce::String (ligne + 1), col.n.withHeight (hauteur), juce::Justification::centredRight);
    g.drawText (partTexte (l.part), col.part.withHeight (hauteur), juce::Justification::centredRight);
    if (partMax > 0.0)
    {
        const auto barre = col.barre.withHeight (hauteur).toFloat().withSizeKeepingCentre (static_cast<float> (col.barre.getWidth()), 3.0f);
        g.setColour (c::line);
        g.fillRect (barre);
        g.setColour (joue ? c::accent : c::dim);
        g.fillRect (barre.withWidth (barre.getWidth() * static_cast<float> (juce::jlimit (0.0, 1.0, l.part / partMax))));
    }
    if (const auto f = famillesTexte (ligne); f.isNotEmpty())
        g.drawText (f, col.familles.withHeight (hauteur), juce::Justification::centredLeft, true);
    g.setFont (droz::ui::body (14.0f));
    g.setColour (joue ? c::accent : c::text);
    g.drawText (chiffrage (ligne), col.grille.withHeight (hauteur), juce::Justification::centredLeft, true);
}

ListeProgressions::Colonnes ListeProgressions::colonnes (int largeur)
{
    auto z = juce::Rectangle<int> (6, 0, juce::jmax (0, largeur - 12), 1);
    Colonnes col;
    col.n = z.removeFromLeft (24);
    z.removeFromLeft (8);
    col.part = z.removeFromRight (44);
    z.removeFromRight (5);
    col.barre = z.removeFromRight (30);
    z.removeFromRight (8);
    col.grille = z.removeFromLeft (z.getWidth() * 11 / 20);
    z.removeFromLeft (8);
    col.familles = z;
    return col;
}

bool ListeProgressions::aJour() const
{
    // La liste vaut pour les reglages courants (gamme, style, sons, longueur, cases fixees) : sinon, elle se recalcule.
    return vue != nullptr && compost_plugin::memeListe (vue->contexte, processor.contexteCourant());
}

void ListeProgressions::cliquer (int ligne)
{
    // Le geste unique (etape R) : le premier clic fait entendre et met a l'essai, le second sur la meme ligne la garde.
    if (ligne >= 0 && ligne == essai)
        choisir (ligne);
    else
        preselectionner (ligne);
}

void ListeProgressions::preselectionner (int ligne)
{
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes() || ! aJour())
        return;
    essai = ligne;
    if (rangeeDe (ligne) >= 0)
        boite.selectRow (rangeeDe (ligne));
    processor.ecouterProgression (vue->lignes[static_cast<size_t> (ligne)].cases);
}

bool ListeProgressions::choisir (int ligne)
{
    if (vue == nullptr || ligne < 0 || ligne >= nbLignes() || ! aJour())
        return false;
    const auto& l = vue->lignes[static_cast<size_t> (ligne)];
    if (rangeeDe (ligne) >= 0)
        boite.selectRow (rangeeDe (ligne));
    essai = -1;
    const bool ok = processor.choisirDansListe (l.cases, l.debut + l.part / 2.0);
    relever();
    return ok;
}

void ListeProgressions::resized()
{
    // De haut en bas : ce que montre la liste (et le filtre de style d'un etat d'avant), la recherche et la famille cote a
    // cote, la liste, l'aide du geste.
    auto zone = getLocalBounds();
    zoneInfo = zone.removeFromTop (16);
    if (sansFiltreStyle.isVisible())
        sansFiltreStyle.setBounds (zoneInfo.removeFromRight (juce::jmin (170, zoneInfo.getWidth() / 2)).withHeight (16));
    zone.removeFromTop (4);
    auto filtres = zone.removeFromTop (m::row);
    zone.removeFromTop (6);
    const int moitie = (filtres.getWidth() - m::gap / 2) / 2;
    recherche.setBounds (filtres.removeFromLeft (moitie));
    filtres.removeFromLeft (m::gap / 2);
    filtreFam.setBounds (filtres);
    zoneEntete = zone.removeFromTop (16); // etape BA3 : # Grille Fonctions Part
    zoneAide = zone.removeFromBottom (18);
    zone.removeFromBottom (4);
    boite.setBounds (zone);
}

void ListeProgressions::paint (juce::Graphics& g)
{
    g.setFont (droz::ui::body (13.0f));
    g.setColour (c::dim);
    const bool chef = valeur (processor, "mode") == 0;
    juce::String texte = info;
    if (! chef)
        texte = utf8 ("Pupitre : la progression se choisit sur le chef.");
    else if (vue == nullptr || ! aJour())
        texte = utf8 ("Le chef classe les progressions...");
    g.drawText (texte, zoneInfo, juce::Justification::centredLeft, true);
    juce::String aide = essai >= 0 ? utf8 ("À l'essai : recliquer la ligne pour la garder.") : utf8 ("Clic : entendre et essayer. Reclic : garder.");
    if (chef && vue != nullptr && (filtreVu >= 0 || filtreFamilleVu >= 0 || ! cherches.isEmpty()) && aJour())
        aide = (filtreVu >= 0 && ! vue->notee) ? utf8 ("Scores de style indisponibles : filtre sans effet.")
               : (filtreFamilleVu >= 0 && ! vue->familles) ? utf8 ("Familles indisponibles : filtre sans effet.")
                                                            : juce::String (nbMontrees()) + utf8 (" sur ") + juce::String (nbLignes());
    if (chef && vue != nullptr && aJour() && ! cherches.isEmpty() && nbMontrees() == 0)
        aide = utf8 ("Aucune progression de la liste ne joue ces accords à la suite.");
    const bool rare = chef && horsListe && aJour();
    if (rare)
        aide = utf8 ("Jouée : hors de la liste (plus rare).");
    g.setColour (rare ? c::accent : c::dim);
    g.drawText (aide, zoneAide, juce::Justification::centredLeft, true);
    // Etape BA3 : l'en-tete des colonnes, un filet dessous.
    if (! zoneEntete.isEmpty())
    {
        const auto col = colonnes (boite.getWidth() - boite.getViewport()->getScrollBarThickness());
        const auto ici = [this] (juce::Rectangle<int> r) { return r.withY (zoneEntete.getY()).withHeight (zoneEntete.getHeight()).translated (boite.getX(), 0); };
        g.setFont (droz::ui::body (13.0f));
        g.setColour (c::dim);
        g.drawText ("#", ici (col.n), juce::Justification::centredRight);
        g.drawText (utf8 ("Grille"), ici (col.grille), juce::Justification::centredLeft);
        g.drawText (utf8 ("Fonctions"), ici (col.familles), juce::Justification::centredLeft);
        g.drawText (utf8 ("Part"), ici (col.barre.getUnion (col.part)), juce::Justification::centredRight);
        g.setColour (c::line);
        g.fillRect (zoneEntete.withTop (zoneEntete.getBottom() - 1));
    }
}
