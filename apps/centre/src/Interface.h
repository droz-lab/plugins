// La fenetre du centre : une seule page, une grille de cartes centree, sur un tableau de Clara en fond. Par plugin : sa fiche en clair, sa
// version, un bouton. Au-dessus : recherche par nom, filtres par type, collection, createur et etat. Installe et
// a jour : l'etat en vert. La description entiere en bulle au survol de la carte. Pas de bouton Actualiser : le catalogue se relit quand la fenetre revient devant (ou F5). Habillage : droz::ui uniquement (docs/HABILLAGE.md). Tout travail long passe par un fil a part,
// un a la fois.
#pragma once

#include "Moteur.h"
#include "Systeme.h"
#include "Vignettes.h"

#include <droz/ui.h>
#if DROZ_CENTRE_FOND
 #include <CentreImages.h>
#endif
#include <juce_data_structures/juce_data_structures.h>

#include <functional>
#include <map>

namespace centre
{
namespace ui = droz::ui;

/** Le fond de la fenetre : un tableau de Clara (apps/centre/fond.jpg). Image vide si l'appli est compilee sans. */
inline juce::Image fond()
{
   #if DROZ_CENTRE_FOND
    static const auto image = juce::ImageCache::getFromMemory (CentreImages::fond_jpg, CentreImages::fond_jpgSize);
    return image;
   #else
    return {};
   #endif
}

/** Windows demande les droits a chaque installation, Mac jamais (le dossier VST3 par defaut est celui de la personne). */
inline juce::String siWindows (const char* texte)
{
   #if JUCE_WINDOWS
    return fr (texte);
   #else
    juce::ignoreUnused (texte);
    return {};
   #endif
}

/** Opacites sur le tableau : le voile general, la pastille des titres de section, les cartes. */
constexpr float voileFond = 0.45f, voileBande = 0.82f, voileCarte = 0.86f;

//==============================================================================
/** Une carte par plugin, tout centre : auteur, nom, fiche, etat, bouton. Un plugin qui a son illustration
    (plugins/<dossier>/carte.jpg) la montre en haut, et la carte prend la couleur du bas de l'image. */
class Carte final : public juce::Component,
                    public juce::SettableTooltipClient
{
public:
    static constexpr int hauteur = 200, hauteurImage = 136, largeurMin = 288;

    std::function<void (const juce::String& nom, bool installer)> surAction;

    Carte()
    {
        principal.setTooltip (fr ("Pose le plugin dans le dossier VST3 choisi.") + siWindows (" Windows demande les droits à chaque fois."));
        retirer.setTooltip (fr ("Retire le plugin du dossier VST3."));
        retirer.setButtonText (fr ("Désinstaller"));
        principal.onClick = [this] { cliquer (true); };
        retirer.onClick = [this] { cliquer (false); };
        addAndMakeVisible (principal);
        addAndMakeVisible (retirer);
        // Le survol se voit sur toute la carte, boutons compris.
        principal.addMouseListener (this, false);
        retirer.addMouseListener (this, false);
    }

    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    // Ecouter les boutons fait aussi arriver leur molette ici : on ne la fait suivre qu'une fois.
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d) override
    {
        if (e.eventComponent == this)
            juce::Component::mouseWheelMove (e, d);
    }
    void mouseMagnify (const juce::MouseEvent& e, float facteur) override
    {
        if (e.eventComponent == this)
            juce::Component::mouseMagnify (e, facteur);
    }

    void regler (const Plugin& p, bool occupe, bool bloque, const Resultat& dernier, bool catalogueLu)
    {
        plugin = p;
        avecCatalogue = catalogueLu;
        enCours = occupe;
        resultat = dernier;
        const auto etat = p.etat();
        principal.setVisible (p.dansCatalogue && p.disponible && etat != Etat::installe);
        principal.setButtonText (resultat.verrouille ? fr ("Réessayer") : etat == Etat::miseAJour ? fr ("Mettre à jour") : fr ("Installer"));
        retirer.setVisible (p.installe);
        if (p.estUnSet())
        {
            retirer.setButtonText (fr ("Ouvrir dans Live"));
            retirer.setTooltip (fr ("Ouvre un nouveau Set à partir de celui-ci. L'original reste intact."));
            principal.setTooltip (fr ("Installe ce qui manque et pose le Set dans les Templates de Live.") + siWindows (" Windows demande les droits à chaque plugin."));
        }
        principal.setEnabled (! bloque);
        retirer.setEnabled (! bloque);
        setTooltip (bulle (p));
        resized();
        repaint();
    }

    /** L'illustration du plugin. Pas encore lue : sa place reste vide. Introuvable : la carte redevient une carte simple. */
    void illustrer (const juce::Image& image, bool introuvable)
    {
        illustration = image;
        illustree = plugin.carte.isNotEmpty() && ! introuvable;
        prete = {};
        teinte = image.isValid() ? couleurDuBas (image) : ui::colours::panel;
        repaint();
    }

    bool estIllustree() const { return illustree; }

    void paint (juce::Graphics& g) override
    {
        const auto zone = getLocalBounds();
        const auto etat = plugin.etat();
        const bool peinte = illustree && illustration.isValid();
        g.setColour (peinte ? teinte : ui::colours::panel.withAlpha (fond().isValid() ? voileCarte : 1.0f));
        g.fillRoundedRectangle (zone.toFloat(), ui::metrics::corner);
        if (peinte)
            peindreIllustration (g, zone.withHeight (hauteurImage + fondu));
        if (peinte || isMouseOver (true)) // sans filet, une carte sombre se perdrait dans le noir du tableau
        {
            g.setColour (isMouseOver (true) ? ui::colours::dim : ui::colours::line);
            g.drawRoundedRectangle (zone.toFloat().reduced (0.5f), ui::metrics::corner, 1.0f);
        }
        // Un filet en haut dit l'etat de loin : vert en place, orange s'il y a quelque chose a faire.
        if (etat != Etat::absent || enCours)
        {
            g.setColour (enCours || etat == Etat::miseAJour ? ui::colours::accent : ui::colours::ok);
            g.fillRect (zone.withHeight (juce::roundToInt (ui::metrics::stroke)).reduced (juce::roundToInt (ui::metrics::corner), 0));
        }
        const auto dedans = zone.reduced (ui::metrics::margin);
        int y = dedans.getY() + (illustree ? hauteurImage : 0);
        const auto ligne = [&] (int h) { const auto r = dedans.withY (y).withHeight (h); y += h; return r; };

        // Qui, et l'etiquette des chantiers.
        juce::StringArray qui;
        if (plugin.auteur.isNotEmpty())
            qui.add ("par " + plugin.auteur);
        if (plugin.essai)
            qui.add ("essai");
        else if (plugin.chantier)
            qui.add ("en chantier");
        g.setColour (ui::colours::dim);
        g.setFont (ui::caps (9.0f));
        g.drawText (ui::upper (qui.joinIntoString ("  -  ")), ligne (12), juce::Justification::centred, true);
        y += 4;

        // Nom, sans le prefixe "Droz" : il est deja dans l'en-tete.
        const auto nom = plugin.nom.startsWithIgnoreCase ("droz ") ? plugin.nom.substring (5) : plugin.nom;
        g.setColour (ui::colours::text);
        g.setFont (ui::caps (15.0f));
        g.drawText (ui::upper (nom), ligne (20), juce::Justification::centred, true);
        y += 8;

        // La fiche en clair, ou ce qui vient de se passer si ca a rate.
        const bool echec = resultat.message.isNotEmpty() && ! resultat.ok;
        const auto fiche = echec ? resultat.message
                         : plugin.fiche.isNotEmpty() ? plugin.fiche
                         : plugin.dansCatalogue ? plugin.description
                         : avecCatalogue ? fr ("Absent du catalogue.") : juce::String();
        g.setColour (echec ? ui::colours::text : ui::colours::dim);
        g.setFont (ui::body (13.0f));
        g.drawFittedText (fiche, ligne (52), juce::Justification::centredTop, 3, 1.0f);
        y += 8;

        const auto& details = plugin.estUnSet() ? plugin.contenu : plugin.reglages;
        if (! details.isEmpty() && ! echec)
        {
            g.setColour (ui::colours::dim);
            g.setFont (ui::body (11.0f));
            g.drawText (details.joinIntoString ("  -  "), dedans.withY (y).withHeight (14), juce::Justification::centred, true);
        }

        // Etat, juste au-dessus du bouton.
        juce::String un;
        auto couleur = ui::colours::dim;
        if (enCours)
        {
            un = "en cours...";
            couleur = ui::colours::accent;
        }
        else if (etat == Etat::miseAJour)
        {
            un = fr ("mise à jour  ") + (plugin.version != plugin.versionInstallee ? plugin.versionInstallee + " > " + plugin.version : juce::String ("nouvel essai"));
            couleur = ui::colours::accent; // l'orange dit "il y a quelque chose a faire ici"
        }
        else if (etat == Etat::installe)
        {
            un = fr ("installé  ") + plugin.versionInstallee;
            couleur = ui::colours::ok;
        }
        else
        {
            un = plugin.disponible ? "version " + plugin.version : fr ("pas encore sur Mac");
        }
        g.setColour (couleur);
        g.setFont (ui::caps (9.0f));
        g.drawText (ui::upper (un), dedans.withTop (dedans.getBottom() - ui::metrics::row - ui::metrics::gap - 12).withHeight (12),
                    juce::Justification::centred, true);
    }

    void resized() override
    {
        auto bas = getLocalBounds().reduced (ui::metrics::margin).removeFromBottom (ui::metrics::row);
        // Un bouton : toute la largeur. Deux : moitie-moitie.
        if (principal.isVisible() && retirer.isVisible())
        {
            principal.setBounds (bas.removeFromLeft ((bas.getWidth() - ui::metrics::gap) / 2));
            bas.removeFromLeft (ui::metrics::gap);
            retirer.setBounds (bas);
        }
        else
        {
            principal.setBounds (bas);
            retirer.setBounds (bas);
        }
    }

    Plugin plugin;

    /** Le texte de la bulle : tout ce que la carte coupe (fiche, description entiere, reglages). */
    static juce::String bulle (const Plugin& p)
    {
        juce::StringArray morceaux;
        if (p.fiche.isNotEmpty())
            morceaux.add (p.fiche);
        const auto description = p.descriptionComplete.isNotEmpty() ? p.descriptionComplete : p.description;
        if (description.isNotEmpty() && ! p.fiche.containsIgnoreCase (description))
            morceaux.add (description);
        if (! p.reglages.isEmpty())
            morceaux.add (fr ("Réglages : ") + p.reglages.joinIntoString (", "));
        if (p.estUnSet())
            morceaux.add (fr ("Contient : ") + p.contenu.joinIntoString (", ") + ".");
        juce::StringArray qui;
        if (p.famille.isNotEmpty())
            qui.add (p.famille.substring (0, 1).toUpperCase() + p.famille.substring (1));
        if (! p.collections.isEmpty())
            qui.add ("collection " + p.collections.joinIntoString (", "));
        if (p.auteur.isNotEmpty())
            qui.add ("par " + p.auteur);
        if (! qui.isEmpty())
            morceaux.add (qui.joinIntoString (", "));
        if (p.chantier)
            morceaux.add (fr ("En chantier : il peut encore beaucoup changer d'une version à l'autre."));
        return morceaux.joinIntoString ("\n\n");
    }

private:
    // Le bas de l'image, deja fondu dans la couleur de la carte, passe sous les premieres lignes de texte.
    static constexpr int fondu = 24;

    /** La couleur de la derniere ligne de l'image. Assombrie au besoin : le texte clair doit s'y lire. */
    static juce::Colour couleurDuBas (const juce::Image& image)
    {
        float r = 0, v = 0, b = 0;
        const int l = image.getWidth();
        for (int x = 0; x < l; ++x)
        {
            const auto c = image.getPixelAt (x, image.getHeight() - 1);
            r += c.getFloatRed();
            v += c.getFloatGreen();
            b += c.getFloatBlue();
        }
        const auto c = juce::Colour::fromFloatRGBA (r / (float) l, v / (float) l, b / (float) l, 1.0f);
        const float clarte = c.getPerceivedBrightness(), limite = ui::colours::panel.getPerceivedBrightness();
        return clarte > limite ? c.withMultipliedBrightness (limite / clarte) : c;
    }

    /** Remplit la zone sans deformer, centre en largeur, cale en bas : c'est le bas qui rejoint la couleur de la carte. */
    void peindreIllustration (juce::Graphics& g, juce::Rectangle<int> zone)
    {
        // Mise a la taille des points de l'ecran une seule fois : ni scintillement ni travail au defilement.
        const float echelle = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        const int l = juce::roundToInt ((float) zone.getWidth() * echelle), h = juce::roundToInt ((float) zone.getHeight() * echelle);
        if (prete.getWidth() != l || prete.getHeight() != h)
        {
            const double k = juce::jmax ((double) l / illustration.getWidth(), (double) h / illustration.getHeight());
            const int li = juce::jmax (l, juce::roundToInt (illustration.getWidth() * k)), hi = juce::jmax (h, juce::roundToInt (illustration.getHeight() * k));
            auto taille = vignettes::reduire (illustration, li);
            if (taille.getWidth() != li)
                taille = taille.rescaled (li, hi, juce::Graphics::highResamplingQuality);
            prete = juce::Image (juce::Image::ARGB, l, h, true);
            juce::Graphics f (prete);
            juce::Path cadre; // seuls les coins du haut sont arrondis, comme la carte
            cadre.addRoundedRectangle (0.0f, 0.0f, (float) l, (float) h, ui::metrics::corner * echelle, ui::metrics::corner * echelle, true, true, false, false);
            f.reduceClipRegion (cadre);
            f.drawImageAt (taille, (l - li) / 2, h - taille.getHeight());
        }
        g.drawImage (prete, zone.toFloat());
    }

    // L'action refait la grille, donc detruit cette carte : on la lance apres le clic, avec une copie du nom.
    void cliquer (bool installer)
    {
        juce::MessageManager::callAsync ([action = surAction, nom = plugin.nom, installer]
        {
            if (action)
                action (nom, installer);
        });
    }

    bool enCours = false, avecCatalogue = true;
    Resultat resultat;
    juce::Image illustration, prete;
    juce::Colour teinte;
    bool illustree = false;
    juce::TextButton principal, retirer;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Carte)
};

//==============================================================================
/** La grille des cartes, par sections. Les colonnes se partagent la largeur : tout reste centre. */
class Grille final : public juce::Component
{
public:
    struct Section
    {
        juce::String titre;
        juce::OwnedArray<Carte> cartes;
        juce::Rectangle<int> zoneTitre;
    };

    void vider()
    {
        sections.clear();
    }

    Carte* ajouter (const juce::String& titre)
    {
        if (sections.isEmpty() || sections.getLast()->titre != titre)
            sections.add (new Section())->titre = titre;
        auto* carte = sections.getLast()->cartes.add (new Carte());
        addAndMakeVisible (carte);
        return carte;
    }

    bool vide() const { return sections.isEmpty(); }

    void paint (juce::Graphics& g) override
    {
        if (sections.isEmpty())
        {
            g.setColour (ui::colours::dim);
            g.setFont (ui::body (13.0f));
            g.drawFittedText (messageVide, getLocalBounds().reduced (ui::metrics::margin), juce::Justification::centred, 3);
            return;
        }
        // Titre de section : au centre, un filet de chaque cote.
        for (auto* s : sections)
        {
            const auto police = ui::caps (9.0f);
            const auto texte = ui::upper (s->titre);
            const int largeur = juce::roundToInt (juce::GlyphArrangement::getStringWidth (police, texte)) + 2 * ui::metrics::gap;
            const auto milieu = s->zoneTitre.withSizeKeepingCentre (largeur, s->zoneTitre.getHeight());
            if (fond().isValid())
            {
                g.setColour (ui::colours::background.withAlpha (voileBande));
                g.fillRoundedRectangle (milieu.withSizeKeepingCentre (milieu.getWidth() - 8, 20).toFloat(), ui::metrics::corner);
            }
            g.setColour (fond().isValid() ? ui::colours::text : ui::colours::dim);
            g.setFont (police);
            g.drawText (texte, milieu, juce::Justification::centred);
            g.setColour (ui::colours::line);
            const int y = s->zoneTitre.getCentreY();
            g.fillRect (s->zoneTitre.getX(), y, milieu.getX() - s->zoneTitre.getX(), 1);
            g.fillRect (milieu.getRight(), y, s->zoneTitre.getRight() - milieu.getRight(), 1);
        }
    }

    /** Range les cartes pour cette largeur et renvoie la hauteur totale. */
    int ranger (int largeur)
    {
        const int gap = ui::metrics::gap;
        const int colonnes = juce::jlimit (1, 4, (largeur + gap) / (Carte::largeurMin + gap));
        const int largeurCarte = (largeur - (colonnes - 1) * gap) / colonnes;
        int y = 0;
        for (auto* s : sections)
        {
            s->zoneTitre = { 0, y, largeur, hauteurTitre };
            y += hauteurTitre;
            // Les cartes illustrees d'abord, plus hautes, sur leurs propres rangees ; puis les autres. Une rangee incomplete reste centree.
            for (const bool illustrees : { true, false })
            {
                juce::Array<Carte*> groupe;
                for (auto* carte : s->cartes)
                    if (carte->estIllustree() == illustrees)
                        groupe.add (carte);
                const int hauteurCarte = Carte::hauteur + (illustrees ? Carte::hauteurImage : 0);
                for (int reste = groupe.size(), i = 0; reste > 0;)
                {
                    // Illustrees : pas de carte seule en bas, 4 cartes sur 3 colonnes font 2 et 2.
                    const int dansRangee = illustrees && colonnes > 2 && reste == colonnes + 1 ? (reste + 1) / 2 : juce::jmin (colonnes, reste);
                    int x = (largeur - (dansRangee * largeurCarte + (dansRangee - 1) * gap)) / 2;
                    for (int k = 0; k < dansRangee; ++k, x += largeurCarte + gap)
                        groupe[i++]->setBounds (x, y, largeurCarte, hauteurCarte);
                    reste -= dansRangee;
                    y += hauteurCarte + gap;
                }
            }
            y += 4;
        }
        return juce::jmax (y, 160);
    }

    juce::OwnedArray<Section> sections;
    juce::String messageVide;

private:
    static constexpr int hauteurTitre = 36;
};

//==============================================================================
struct Options
{
    juce::String catalogue;  // vide : l'adresse fixe
    juce::File dossierVst3;  // vide : celui retenu, sinon celui du systeme
    juce::File dossierDonnees;
    bool synchrone = false;  // captures : tout se fait sur place, aucun reglage n'est lu ni ecrit
};

class Fenetre final : public juce::Component
{
public:
    explicit Fenetre (const Options& o) : options (o)
    {
        if (! options.synchrone)
        {
            juce::PropertiesFile::Options p;
            p.applicationName = "DrozSoftwareCenter";
            p.filenameSuffix = ".settings";
            p.folderName = "Droz";
            p.osxLibrarySubFolder = "Application Support";
            reglages = std::make_unique<juce::PropertiesFile> (p);
        }
        moteur.source = options.catalogue.isNotEmpty() ? options.catalogue : juce::String (adresseCatalogue);
        moteur.dossierVst3 = options.dossierVst3 != juce::File() ? options.dossierVst3
                           : reglages != nullptr && reglages->getValue ("dossierVst3").isNotEmpty() ? juce::File (reglages->getValue ("dossierVst3"))
                           : systeme::dossierVst3ParDefaut();
        moteur.dossierDonnees = options.dossierDonnees != juce::File() ? options.dossierDonnees
                              : reglages != nullptr ? reglages->getFile().getSiblingFile ("SoftwareCenter") : juce::File();
        dossierAffiche = moteur.dossierVst3;

        changer.setTooltip (fr ("Choisir le dossier où ton DAW lit ses VST3. Il est retenu pour la suite."));
        toutMettre.setTooltip (fr ("Met à niveau tous les plugins marqués « mise à jour », l'un après l'autre."));
        nouvelleVersion.setTooltip (fr ("Ouvre le téléchargement de la nouvelle version du centre."));
        changer.onClick = [this] { choisirDossier(); };
        toutMettre.onClick = [this] { toutMettreAJour(); };
        nouvelleVersion.onClick = [this] { juce::URL (etat.installeurCentre).launchInDefaultBrowser(); };
        addAndMakeVisible (changer);

        // Recherche et filtres : la grille se refait a chaque frappe ou choix, rien n'est relu.
        recherche.setTextToShowWhenEmpty (fr ("Rechercher par nom"), ui::colours::dim);
        recherche.setFont (ui::body (13.0f));
        recherche.setIndents (8, 4);
        recherche.setTooltip (fr ("Tape une partie du nom. Échap efface."));
        recherche.onTextChange = [this] { reconstruire(); };
        recherche.onEscapeKey = [this] { recherche.clear(); reconstruire(); };
        famille.setTooltip (fr ("Ne montrer qu'un type de plugin : effet audio, instrument, générateur MIDI..."));
        collection.setTooltip (fr ("Ne montrer qu'une collection : CCB, Live..."));
        createur.setTooltip (fr ("Ne montrer que les plugins d'un créateur."));
        statut.setTooltip (fr ("Ne montrer que les plugins installés, pas installés, ou à mettre à jour."));
        statut.addItem (fr ("Tous les états"), 1);
        statut.addItem (fr ("Installés"), 2);
        statut.addItem (fr ("Pas installés"), 3);
        statut.addItem (fr ("À mettre à jour"), 4);
        statut.setSelectedId (1, juce::dontSendNotification);
        for (auto* menu : { &famille, &collection, &createur, &statut })
        {
            menu->onChange = [this] { reconstruire(); };
            addAndMakeVisible (*menu);
        }
        addAndMakeVisible (recherche);
        addChildComponent (toutMettre);
        addChildComponent (nouvelleVersion);
        vue.setViewedComponent (&grille, false);
        vue.setScrollBarsShown (true, false);
        vue.setScrollBarThickness (barre);
        addAndMakeVisible (vue);

        setLookAndFeel (&look);
        setWantsKeyboardFocus (true);
        setSize (1000, 720);
        recharger();
    }

    ~Fenetre() override
    {
        filImages.removeAllJobs (true, 15000);
        fil.removeAllJobs (true, 15000);
        setLookAndFeel (nullptr);
    }

    /** Vrai si une installation tourne : la fenetre ne doit pas se fermer au milieu. */
    bool occupee() const { return ! occupes.isEmpty(); }

    /** La fenetre revient au premier plan : on relit le catalogue, sans bouton, au plus une fois par demi-minute. */
    void revenir()
    {
        const auto maintenant = juce::Time::getMillisecondCounter();
        if (! lecture && occupes.isEmpty() && maintenant - derniereLecture > 30000)
            recharger();
    }

    bool keyPressed (const juce::KeyPress& touche) override
    {
        if (touche == juce::KeyPress::F5Key && ! lecture && occupes.isEmpty())
        {
            recharger();
            return true;
        }
        return false;
    }

    //==========================================================================
    void paint (juce::Graphics& g) override
    {
        g.fillAll (ui::colours::background);
        if (fond().isValid())
        {
            // Le tableau reste fixe derriere la grille, cale en haut de celle-ci : le dessin se voit des deux cotes
            // des cartes. En-tete, outils et pied restent sur le fond uni.
            // Mis a la taille une fois, voile compris : le defilement ne redessine pas 5 millions de points.
            const auto cadre = getLocalBounds().withTop (vue.getY() - 4).withTrimmedBottom (ui::metrics::footer);
            if (! cadre.isEmpty())
            {
                if (fondPret.getWidth() != cadre.getWidth() || fondPret.getHeight() != cadre.getHeight())
                {
                    fondPret = juce::Image (juce::Image::RGB, cadre.getWidth(), cadre.getHeight(), true);
                    juce::Graphics f (fondPret);
                    f.drawImage (fond(), fondPret.getBounds().toFloat(), juce::RectanglePlacement::xMid | juce::RectanglePlacement::yTop | juce::RectanglePlacement::fillDestination);
                    f.fillAll (ui::colours::background.withAlpha (voileFond));
                }
                g.drawImageAt (fondPret, cadre.getX(), cadre.getY());
            }
        }
        auto zone = ui::drawHeader (g, getLocalBounds(), "Software Center", DROZ_CENTRE_VERSION);
        // Le pied : a gauche ce qui se passe, a droite le dossier VST3 et son bouton (place dans resized).
        zone = ui::drawFooter (g, zone, {});
        g.setColour (ui::colours::dim);
        g.setFont (ui::body (11.0f));
        g.drawText (pied(), zonePied, juce::Justification::centredLeft, true);
        g.setFont (ui::caps (9.0f));
        g.drawText ("DOSSIER VST3", zoneLibelle, juce::Justification::centredLeft);
        g.setColour (ui::colours::text);
        g.setFont (ui::body (11.0f));
        g.drawText (dossierAffiche.getFullPathName(), zoneChemin, juce::Justification::centredLeft, true);

        if (avis().isNotEmpty())
        {
            g.setColour (ui::colours::dim);
            g.setFont (ui::body (13.0f));
            g.drawText (avis(), zoneAvis, juce::Justification::centred, true);
        }
    }

    void resized() override
    {
        auto zone = getLocalBounds();
        zone.removeFromTop (ui::metrics::header);
        zone.removeFromBottom (ui::metrics::footer);
        // Meme marge a gauche et a droite : la barre de defilement a sa place reservee des deux cotes.
        zone.reduce (ui::metrics::margin + barre, ui::metrics::margin);

        // Dossier VST3 : dans le pied, a droite. On le regle une fois, il n'a pas a tenir une ligne en haut.
        {
            auto bas = getLocalBounds().removeFromBottom (ui::metrics::footer).withTrimmedTop (1).reduced (ui::metrics::margin, 0);
            const int largeurBouton = 80;
            changer.setBounds (bas.removeFromRight (largeurBouton).reduced (0, 2));
            bas.removeFromRight (ui::metrics::gap);
            const int largeurLibelle = juce::roundToInt (juce::GlyphArrangement::getStringWidth (ui::caps (9.0f), "DOSSIER VST3")) + ui::metrics::gap;
            const int largeurChemin = juce::jmin (bas.getWidth() / 2 - largeurLibelle,
                                                  juce::roundToInt (juce::GlyphArrangement::getStringWidth (ui::body (11.0f), dossierAffiche.getFullPathName())) + 4);
            zoneChemin = bas.removeFromRight (juce::jmax (0, largeurChemin));
            zoneLibelle = bas.removeFromRight (largeurLibelle);
            bas.removeFromRight (ui::metrics::gap);
            zonePied = bas;
        }

        // Une seule ligne d'outils, centree : recherche, filtres, et "Tout mettre a jour" quand il y a de quoi.
        const bool aJour = nombreAMettreAJour() == 0;
        toutMettre.setVisible (! aJour);
        {
            const auto rangee = zone.removeFromTop (ui::metrics::row);
            const int n = aJour ? 4 : 5; // elements apres la recherche
            const int fixe = aJour ? 0 : juce::jlimit (144, largeurTout, rangee.getWidth() / 4);
            const int voulu = largeurRecherche + 4 * largeurMenu + fixe + n * ui::metrics::gap;
            const float e = juce::jlimit (0.3f, 1.0f, (float) (rangee.getWidth() - fixe - n * ui::metrics::gap) / (float) (voulu - fixe - n * ui::metrics::gap));
            const int lr = juce::roundToInt (largeurRecherche * e), lm = juce::roundToInt (largeurMenu * e);
            auto filtres = rangee.withSizeKeepingCentre (lr + 4 * lm + fixe + n * ui::metrics::gap, rangee.getHeight());
            recherche.setBounds (filtres.removeFromLeft (lr));
            for (auto* menu : { &famille, &collection, &createur, &statut })
            {
                filtres.removeFromLeft (ui::metrics::gap);
                menu->setBounds (filtres.removeFromLeft (lm));
            }
            if (! aJour)
            {
                filtres.removeFromLeft (ui::metrics::gap);
                toutMettre.setBounds (filtres.removeFromLeft (fixe));
            }
        }

        // Une ligne de plus seulement quand il y a quelque chose a dire.
        nouvelleVersion.setVisible (nouvelleVersionDispo());
        zoneAvis = {};
        if (avis().isNotEmpty())
        {
            zone.removeFromTop (ui::metrics::gap);
            zoneAvis = zone.removeFromTop (ui::metrics::row);
            if (nouvelleVersion.isVisible())
            {
                const int largeurTexte = juce::roundToInt (juce::GlyphArrangement::getStringWidth (ui::body (13.0f), avis())) + 4;
                auto ensemble = zoneAvis.withSizeKeepingCentre (juce::jmin (zoneAvis.getWidth(), largeurTexte + ui::metrics::gap + 132), zoneAvis.getHeight());
                nouvelleVersion.setBounds (ensemble.removeFromRight (132));
                ensemble.removeFromRight (ui::metrics::gap);
                zoneAvis = ensemble;
            }
        }
        zone.removeFromTop (4);
        // La vue deborde a droite de la largeur de sa barre : la grille reste au centre de la fenetre.
        vue.setBounds (zone.withTrimmedRight (-barre));
        grille.setSize (zone.getWidth(), grille.ranger (zone.getWidth()));
    }

    /** Captures : regle la recherche, et la collection ou le createur qui porte ce nom, comme le ferait un clic. */
    void filtrer (const juce::String& texte, const juce::String& qui)
    {
        recherche.setText (texte, false);
        for (auto* menu : { &collection, &createur })
            for (int i = 0; i < menu->getNumItems(); ++i)
                if (menu->getItemText (i).equalsIgnoreCase (qui))
                    menu->setSelectedItemIndex (i, juce::dontSendNotification);
        reconstruire();
    }

    /** Captures : rend la fenetre telle qu'elle est. */
    juce::Image capture (float echelle) { return createComponentSnapshot (getLocalBounds(), true, echelle); }

    /** Captures : la fenetre avec la bulle de la premiere carte, comme si la souris s'y posait. */
    juce::Image captureAvecBulle (float echelle)
    {
        auto image = capture (echelle);
        if (grille.sections.isEmpty() || grille.sections[0]->cartes.isEmpty())
            return image;
        auto* carte = grille.sections[0]->cartes[0];
        const auto texte = carte->getTooltip();
        const auto souris = getLocalPoint (carte, carte->getLocalBounds().getCentre());
        const auto zone = getLookAndFeel().getTooltipBounds (texte, souris, getLocalBounds());
        juce::Graphics g (image);
        g.addTransform (juce::AffineTransform::scale (echelle).translated ((float) zone.getX() * echelle, (float) zone.getY() * echelle));
        getLookAndFeel().drawTooltip (g, texte, zone.getWidth(), zone.getHeight());
        return image;
    }

private:
    //==========================================================================
    struct Instantane
    {
        std::vector<Plugin> plugins;
        bool horsLigne = false, catalogueAncien = false;
        juce::String erreur, versionCentre, installeurCentre, genere;
        juce::File dossier;
    };

    Instantane prendre() const
    {
        return { moteur.plugins, moteur.horsLigne, moteur.catalogueAncien, moteur.erreurCatalogue,
                 moteur.versionCentre, moteur.installeurCentre, moteur.genere, moteur.dossierVst3 };
    }

    /** Fait `travail` hors du fil de l'interface (un seul a la fois), puis `fin` sur le fil de l'interface. */
    void lancer (std::function<void()> travail, std::function<void()> fin = {})
    {
        if (options.synchrone)
        {
            travail();
            appliquer (prendre());
            if (fin)
                fin();
            return;
        }
        juce::Component::SafePointer<Fenetre> moi (this);
        fil.addJob ([this, moi, travail = std::move (travail), fin = std::move (fin)]
        {
            travail(); // `this` vit jusqu'a la fin : le destructeur attend le fil
            const auto photo = prendre();
            juce::MessageManager::callAsync ([moi, photo, fin]
            {
                if (moi != nullptr)
                {
                    moi->appliquer (photo);
                    if (fin)
                        fin();
                }
            });
        });
    }

    void recharger()
    {
        lecture = true;
        derniereLecture = juce::Time::getMillisecondCounter();
        mettreAJourBoutons();
        repaint();
        lancer ([this] { moteur.charger(); }, [this]
        {
            lecture = false;
            derniers.clear();
            demanderImages();
            reconstruire();
        });
    }

    /** Les illustrations arrivent une par une, sur leur propre fil : ni le catalogue ni une installation ne les attendent. */
    void demanderImages()
    {
        juce::StringArray adresses;
        for (const auto& p : etat.plugins)
            if (p.carte.isNotEmpty())
                adresses.addIfNotAlreadyThere (p.carte);
        if (! etat.horsLigne)
            vignettes::menage (moteur.dossierDonnees, adresses);
        for (const auto& adresse : adresses)
        {
            if (images.count (adresse) > 0 || imagesAttendues.contains (adresse))
                continue;
            if (options.synchrone)
            {
                recevoir (adresse, vignettes::charger (moteur.source, adresse, moteur.dossierDonnees));
                continue;
            }
            imagesAttendues.add (adresse);
            filImages.addJob ([moi = juce::Component::SafePointer<Fenetre> (this), adresse, source = moteur.source, donnees = moteur.dossierDonnees]
            {
                const auto image = vignettes::charger (source, adresse, donnees);
                juce::MessageManager::callAsync ([moi, adresse, image]
                {
                    if (moi != nullptr)
                        moi->recevoir (adresse, image);
                });
            });
        }
    }

    /** Une illustration est la, ou a rate : dans ce cas la prochaine lecture du catalogue la redemande. */
    void recevoir (const juce::String& adresse, const juce::Image& image)
    {
        imagesAttendues.removeString (adresse);
        const bool rangeeAvant = imagesIntrouvables.contains (adresse);
        if (image.isValid())
        {
            images[adresse] = image;
            imagesIntrouvables.removeString (adresse);
        }
        else
            imagesIntrouvables.addIfNotAlreadyThere (adresse);
        for (auto* s : grille.sections)
            for (auto* carte : s->cartes)
                if (carte->plugin.carte == adresse)
                    illustrer (*carte);
        if (rangeeAvant != ! image.isValid())
            resized(); // la carte perd, ou retrouve, la place de son image
    }

    void illustrer (Carte& carte) const
    {
        const auto trouvee = images.find (carte.plugin.carte);
        carte.illustrer (trouvee != images.end() ? trouvee->second : juce::Image(), imagesIntrouvables.contains (carte.plugin.carte));
    }

    void agir (juce::String nom, bool installer) // par valeur : reconstruire() detruit les cartes
    {
        if (occupes.contains (nom))
            return;
        occupes.add (nom);
        derniers.erase (nom);
        reconstruire();
        auto resultat = std::make_shared<Resultat>();
        lancer ([this, nom, installer, resultat]
                {
                    const auto* p = moteur.trouver (nom);
                    *resultat = installer ? moteur.installer (nom) : p != nullptr && p->estUnSet() ? moteur.ouvrirSet (nom) : moteur.desinstaller (nom);
                },
                [this, nom, resultat]
                {
                    occupes.removeString (nom);
                    derniers[nom] = *resultat;
                    dernierMessage = resultat->message;
                    reconstruire();
                });
    }

    void toutMettreAJour()
    {
        for (const auto& p : etat.plugins)
            if (p.etat() == Etat::miseAJour)
                agir (p.nom, true);
    }

    void choisirDossier()
    {
        selecteur = std::make_unique<juce::FileChooser> (fr ("Dossier où ton DAW lit ses VST3"), dossierAffiche);
        selecteur->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& s)
        {
            const auto choix = s.getResult();
            if (choix == juce::File())
                return;
            if (reglages != nullptr)
                reglages->setValue ("dossierVst3", choix.getFullPathName());
            dossierAffiche = choix;
            derniers.clear();
            lancer ([this, choix]
            {
                moteur.dossierVst3 = choix;
                moteur.relireInstalles();
            }, [this] { reconstruire(); });
        });
    }

    void appliquer (const Instantane& photo)
    {
        etat = photo;
        dossierAffiche = photo.dossier;
    }

    bool nouvelleVersionDispo() const
    {
        return etat.versionCentre.isNotEmpty() && etat.installeurCentre.isNotEmpty() && comparerVersions (etat.versionCentre, DROZ_CENTRE_VERSION) > 0;
    }

    int nombreAMettreAJour() const
    {
        int n = 0;
        for (const auto& p : etat.plugins)
            n += p.etat() == Etat::miseAJour ? 1 : 0;
        return n;
    }

    juce::String avis() const
    {
        if (lecture && etat.plugins.empty())
            return {};
        if (etat.horsLigne)
            return fr ("Catalogue non lu (") + etat.erreur + "). "
                 + (etat.catalogueAncien ? fr ("Voici le dernier catalogue connu et ce qui est installé.") : fr ("Voici ce qui est installé."));
        if (nouvelleVersionDispo())
            return fr ("Une nouvelle version du centre existe : ") + etat.versionCentre;
        return {};
    }

    juce::String pied() const
    {
        if (lecture)
            return "Lecture du catalogue...";
        if (! occupes.isEmpty())
            return fr ("En cours : ") + occupes.joinIntoString (", ") + "." + siWindows (" Windows peut demander les droits.");
        if (dernierMessage.isNotEmpty())
            return dernierMessage;
        return fr ("Droz Software Center, par Fx") + (fond().isValid() ? fr ("  -  fond : tableau de Clara") : juce::String())
             + (etat.genere.isNotEmpty() ? fr ("  -  catalogue du ") + etat.genere : juce::String());
    }

    void mettreAJourBoutons()
    {
        const int n = nombreAMettreAJour();
        toutMettre.setButtonText (fr ("Tout mettre à jour") + (n > 1 ? " (" + juce::String (n) + ")" : juce::String()));
        toutMettre.setEnabled (! lecture && occupes.isEmpty());
        changer.setEnabled (! lecture && occupes.isEmpty());
    }

    /** Refait les cartes a partir du dernier etat connu. Sections : a mettre a jour, Sets Live, publies, chantiers, hors catalogue. */
    /** Remplit un menu de filtre avec les valeurs du catalogue, en gardant le choix en cours s'il existe encore. */
    static void remplir (juce::ComboBox& menu, const juce::String& tous, const juce::StringArray& valeurs)
    {
        const auto choix = menu.getSelectedId() > 1 ? menu.getText() : juce::String();
        menu.clear (juce::dontSendNotification);
        menu.addItem (tous, 1);
        for (int i = 0; i < valeurs.size(); ++i)
            menu.addItem (valeurs[i], i + 2);
        const int garde = valeurs.indexOf (choix, true);
        menu.setSelectedId (garde >= 0 ? garde + 2 : 1, juce::dontSendNotification);
    }

    static juce::String capitale (const juce::String& t) { return t.substring (0, 1).toUpperCase() + t.substring (1); }

    /** Les familles et les createurs du catalogue, sans doublon (la casse ne compte pas), par ordre alphabetique. */
    void remplirFiltres()
    {
        juce::StringArray familles, collections, createurs;
        for (const auto& p : etat.plugins)
        {
            for (const auto& c : p.collections)
                collections.addIfNotAlreadyThere (c, true);
            if (p.famille.isNotEmpty() && ! familles.contains (capitale (p.famille), true))
                familles.add (capitale (p.famille));
            if (p.auteur.isNotEmpty() && p.auteur != "-" && ! createurs.contains (p.auteur, true))
                createurs.add (p.auteur);
        }
        familles.sortNatural();
        collections.sortNatural();
        createurs.sortNatural();
        remplir (famille, "Tous les types", familles);
        remplir (collection, "Toutes les collections", collections);
        remplir (createur, fr ("Tous les créateurs"), createurs);
    }

    bool filtresActifs() const
    {
        return recherche.getText().trim().isNotEmpty() || famille.getSelectedId() > 1 || collection.getSelectedId() > 1 || createur.getSelectedId() > 1 || statut.getSelectedId() > 1;
    }

    /** Vrai si la carte de ce plugin passe la recherche et les trois filtres. */
    bool montre (const Plugin& p) const
    {
        const auto texte = recherche.getText().trim();
        if (texte.isNotEmpty() && ! correspond (p.nom, texte))
            return false;
        if (famille.getSelectedId() > 1 && ! p.famille.equalsIgnoreCase (famille.getText()))
            return false;
        if (collection.getSelectedId() > 1 && ! p.collections.contains (collection.getText(), true))
            return false;
        if (createur.getSelectedId() > 1 && ! p.auteur.equalsIgnoreCase (createur.getText()))
            return false;
        switch (statut.getSelectedId())
        {
            case 2: return p.installe;
            case 3: return ! p.installe;
            case 4: return p.etat() == Etat::miseAJour;
            default: return true;
        }
    }

    void reconstruire()
    {
        grille.vider();
        remplirFiltres();
        const bool catalogueLu = ! etat.horsLigne || etat.catalogueAncien;
        // Ce qui demande un geste passe en tete.
        const char* const titres[] = { "À mettre à jour", "Pour Ableton Live", "Plugins", "En chantier", catalogueLu ? "Installés, absents du catalogue" : "Installés" };
        for (int section = 0; section < 5; ++section)
            for (const auto& p : etat.plugins)
            {
                const int rang = ! p.dansCatalogue ? 4 : p.etat() == Etat::miseAJour ? 0 : p.estUnSet() ? 1 : p.chantier ? 3 : 2;
                if (rang != section || ! montre (p))
                    continue;
                auto* carte = grille.ajouter (fr (titres[section]));
                const auto trouve = derniers.find (p.nom);
                carte->regler (p, occupes.contains (p.nom), lecture || occupes.contains (p.nom),
                               trouve != derniers.end() ? trouve->second : Resultat(), catalogueLu);
                illustrer (*carte);
                carte->surAction = [moi = juce::Component::SafePointer<Fenetre> (this)] (const juce::String& nom, bool installer)
                {
                    if (moi != nullptr)
                        moi->agir (nom, installer);
                };
            }
        grille.messageVide = filtresActifs() && ! etat.plugins.empty() ? fr ("Aucun plugin ne correspond. Efface la recherche (Échap) ou remets les filtres sur « Tous ».")
                           : etat.horsLigne ? fr ("Aucun plugin Droz dans ce dossier VST3.")
                                            : fr ("Aucun plugin pour l'instant. Chaque plugin apparaît ici dès qu'il passe les contrôles.");
        mettreAJourBoutons();
        resized();
        repaint();
    }

    //==========================================================================
    Options options;
    std::unique_ptr<juce::PropertiesFile> reglages;
    Moteur moteur;            // touche seulement depuis `fil` (ou sur place en mode synchrone)
    juce::ThreadPool fil { 1 }, filImages { 1 };
    std::map<juce::String, juce::Image> images; // par adresse
    juce::StringArray imagesAttendues, imagesIntrouvables;
    Instantane etat;          // copie pour l'interface
    juce::File dossierAffiche;
    juce::StringArray occupes;
    std::map<juce::String, Resultat> derniers;
    juce::String dernierMessage;
    bool lecture = false;
    juce::uint32 derniereLecture = 0;
    juce::Rectangle<int> zoneLibelle, zoneChemin, zoneAvis, zonePied;
    juce::Image fondPret;      // le tableau a la taille de la grille, sous son voile

    ui::LookAndFeel look;
    juce::TooltipWindow bulles { this, 600 };
    juce::TextButton changer { "Changer" }, toutMettre { fr ("Tout mettre à jour") }, nouvelleVersion { fr ("Télécharger") };
    juce::TextEditor recherche;
    juce::ComboBox famille, collection, createur, statut;
    juce::Viewport vue;
    Grille grille;
    std::unique_ptr<juce::FileChooser> selecteur;

    static constexpr int barre = 8, largeurRecherche = 208, largeurMenu = 160, largeurTout = 200;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Fenetre)
};
} // namespace centre
