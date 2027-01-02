#pragma once

#include "BanquePresets.h"
#include "PluginProcessor.h"
#include "Portee.h"
#include "Sol.h"

#include <droz/fenetre.h>
#include <droz/ui.h>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>

// Interface (paliers/PALIER-2.md, etape 5 ; retours d'ecoute du 0.1, etape B ; retouches de l'etape R, PALIER-4.md).
// Une seule page, trois profondeurs (plan) : la bande des reglages du chef en haut, au centre une ligne par voix
// (ses reglages, puis sa portee), dessous le bandeau de la voix choisie et le selecteur d'accords (etape DG). Depuis l'etape R, un pupitre n'affiche que sa
// voix et les reglages de son role, rien n'est grise ; la page est dessinee a une taille fixe et mise a l'echelle
// (100, 125, 150, 200 % et coin entre les paliers).

/** Curseur a crans (retour 7 de Fx) : pour un reglage de 5 options au plus, un curseur dont toutes les options sont
    ecrites sous lui, l'option courante en clair ; un clic sur une option la choisit. Habillage droz::ui (le curseur est
    dessine par droz::ui::LookAndFeel, les options avec ses polices et ses couleurs). A relier au parametre avec un
    SliderAttachment sur "curseur" (double-clic : valeur par defaut). */
class Crans final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Crans();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override; // etape BA1 : en cases aussi, la valeur par defaut
    void setTooltip (const juce::String& t) override // aussi sur les options ecrites sous le curseur
    {
        juce::SettableTooltipClient::setTooltip (t);
        curseur.setTooltip (t);
    }

    juce::Slider curseur { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::StringArray options; // ecrites sous le curseur, dans l'ordre des valeurs
    // Etape AA : sur une seule rangee (m::row de haut, le bandeau des accords) : les crans sont les options elles-memes,
    // cote a cote, la courante sur fond clair ; un libelle facultatif devant. Le curseur reste dessous, cache, pour la valeur.
    bool compact = false;
    juce::String libelleCompact;
    // Etape DG (CHAINE-9.md) : sur la ligne d'une voix, des options qui ne tiennent pas cote a cote : l'option courante et
    // une fleche ; le clic ouvre la liste.
    bool enListe = false;
    int defaut() const; // le rang de la valeur par defaut
    static constexpr int idDefaut = 1000; // la ligne « Defaut » du menu d'une liste
    juce::String nomOption (int i) const; // une option sans nom (Phrase : un cran sur quatre nomme) : sa valeur
    void choisir (int i);                 // un geste complet (clic sur une option, article de la liste)
    bool relief = false; // etape EB : un choix a voir de loin (Portees | Reglages) : filet et texte clairs partout
    bool sansChoix = false; // etape BA1 : aucune option allumee (Taille reglee au coin, entre deux paliers)
    /** Etape BA1 (PALIER-5.md 8, "curseurs a cases") : la largeur qu'il faut pour ecrire toutes les options cote a cote. */
    int largeurCompacte() const;
    std::function<void()> surChoix; // apres un clic sur une option (geste de l'utilisateur)
    juce::Rectangle<float> zoneOption (int i) const; // compact : la case de l'option i
    int choisie() const { return juce::roundToInt (curseur.getValue() - curseur.getMinimum()); }
    float xOption (int i) const; // centre de l'option i, en coordonnees du composant
    static constexpr int hauteurCurseur = 20, hauteurOptions = 16, hauteur = hauteurCurseur + hauteurOptions;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Crans)
};

/** Etape BA1 (PALIER-5.md 8, "Menus") : l'habillage droz::ui, et un menu de plus de 10 choix s'ouvre en colonnes
    (remplies colonne par colonne, 10 lignes environ chacune) au lieu d'une longue liste. Aucun dessin ici : seulement la
    disposition du menu (a verser a droz::ui par une PR `commun:` si un autre plugin en a besoin). */
class LookCompost final : public droz::ui::LookAndFeel
{
public:
    static int colonnesPour (int articles) noexcept { return articles <= 10 ? 1 : juce::jmin (6, (articles + 9) / 10); }
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu (juce::ComboBox& box, juce::Label& label) override
    {
        auto options = droz::ui::LookAndFeel::getOptionsForComboBoxPopupMenu (box, label);
        const int n = colonnesPour (box.getNumItems());
        return n > 1 ? options.withMinimumNumColumns (n).withMaximumNumColumns (n) : options;
    }
    // Etape BA3 (PALIER-5.md 8, "Bandeau des voix") : un menu marque "abrege" ecrit sa valeur en 12 et la termine par "..."
    // si elle ne tient pas (jamais ecrasee) ; la fleche reste visible. Le nom complet est dans le menu et l'aide.
    juce::Font getPopupMenuFont() override { return droz::ui::body (14.0f); } // etape CB (P1) : 13 avant
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return droz::ui::policeLibelle (12.0f); } // etape CB (P1) : 10 avant
    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool down) override
    {
        if (button.getProperties().contains ("spore") && ! button.isOver() && ! down)
            return;
        // Etape CB (P1) : comme droz::ui, en capitales 12 (10 avant) ; 11 puis 10 si le texte ne tient pas (jamais coupe).
        const bool on = button.getToggleState() || down;
        const auto texte = droz::ui::libelle (button.getButtonText());
        const auto zone = button.getLocalBounds().reduced (5, 0);
        auto police = droz::ui::policeLibelle (12.0f);
        for (float t : { 11.0f, 10.0f })
            if (juce::GlyphArrangement::getStringWidth (police, texte) > static_cast<float> (zone.getWidth()))
                police = droz::ui::policeLibelle (t);
        g.setFont (police);
        g.setColour ((on ? droz::ui::colours::surChoix : droz::ui::colours::text).withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.35f));
        g.drawText (texte, zone, juce::Justification::centred, true);
    }
    juce::Font getLabelFont (juce::Label&) override { return droz::ui::body (14.0f); } // etape CB (P1) : 13 avant
    juce::Font getComboBoxFont (juce::ComboBox& box) override
    {
        // Etape CB (P1 de Fx) : menus en 14 (13 avant), 13 pour un menu abrege (12 avant).
        return box.getProperties().contains ("abrege") ? droz::ui::body (13.0f) : droz::ui::body (14.0f);
    }
    // Etape BA3 (PALIER-5.md 8, "Bandeau des voix") : un curseur de motif marque "voix" (sa couleur, en ARGB) est cranté :
    // un petit trait par choix sous la piste, la part parcourue et la poignee dans la couleur de la voix (plus d'orange :
    // il est reserve a ce qui joue). Les autres curseurs gardent le dessin de droz::ui.
    // Etape EA : le Clip d'une voix se tire de sa spore (le dessin est sous le bouton) ; survole, il dit son nom.
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& couleur, bool survole, bool enfonce) override
    {
        if (! button.getProperties().contains ("spore"))
            droz::ui::LookAndFeel::drawButtonBackground (g, button, couleur, survole, enfonce);
        else if (survole || enfonce)
        {
            g.setColour (droz::ui::colours::background.withAlpha (0.8f));
            g.fillRoundedRectangle (button.getLocalBounds().toFloat().withSizeKeepingCentre (38.0f, 20.0f), droz::ui::metrics::corner);
        }
    }
    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float minSliderPos,
                           float maxSliderPos, juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        const auto* v = slider.getProperties().getVarPointer ("voix");
        if (v == nullptr || style != juce::Slider::LinearHorizontal)
        {
            droz::ui::LookAndFeel::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
            return;
        }
        namespace co = droz::ui::colours;
        const auto couleur = juce::Colour (static_cast<juce::uint32> (static_cast<juce::int64> (*v)));
        const float alpha = slider.isEnabled() ? 1.0f : 0.35f;
        if (const auto* nom = slider.getProperties().getVarPointer ("motif"); nom != nullptr)
        {
            // Etape DG : la barre de motif d'une voix, pleine largeur, remplie dans sa couleur jusqu'au motif choisi, avec son nom.
            const auto barre = slider.getLocalBounds().toFloat();
            g.setColour (co::background);
            g.fillRoundedRectangle (barre, droz::ui::metrics::corner);
            {
                const juce::Graphics::ScopedSaveState garde (g);
                g.reduceClipRegion (barre.withRight (juce::jmax (barre.getX() + 3.0f, sliderPos)).getSmallestIntegerContainer());
                g.setColour (couleur.withMultipliedAlpha (0.38f * alpha));
                g.fillRoundedRectangle (barre, droz::ui::metrics::corner);
            }
            g.setColour (couleur.withMultipliedAlpha (alpha));
            g.fillRect (juce::Rectangle<float> (sliderPos - 1.0f, barre.getY(), 2.0f, barre.getHeight()));
            g.setColour (slider.isMouseOverOrDragging() ? co::dim : co::line);
            g.drawRoundedRectangle (barre.reduced (0.5f), droz::ui::metrics::corner, 1.0f);
            g.setColour (co::text.withMultipliedAlpha (alpha));
            g.setFont (droz::ui::body (13.0f));
            g.drawText (nom->toString(), barre.withTrimmedLeft (16.0f).withTrimmedRight (6.0f), juce::Justification::centredLeft, true);
            return;
        }
        if (slider.getProperties().contains ("case"))
        {
            // Etape EB : dans la vue Reglages, une case comme les listes, remplie a la couleur de la voix, sa valeur dedans.
            const auto boite = slider.getLocalBounds().toFloat();
            const float part = static_cast<float> (slider.valueToProportionOfLength (slider.getValue()));
            g.setColour (co::panel);
            g.fillRoundedRectangle (boite.reduced (0.5f), droz::ui::metrics::corner);
            {
                const juce::Graphics::ScopedSaveState garde (g);
                g.reduceClipRegion (boite.withWidth (boite.getWidth() * part).getSmallestIntegerContainer());
                g.setColour (couleur.withMultipliedAlpha (0.38f * alpha));
                g.fillRoundedRectangle (boite.reduced (0.5f), droz::ui::metrics::corner);
            }
            g.setColour (couleur.withMultipliedAlpha (alpha));
            g.fillRect (juce::Rectangle<float> (juce::jlimit (1.0f, boite.getWidth() - 3.0f, boite.getWidth() * part - 1.0f), 1.0f, 2.0f, boite.getHeight() - 2.0f));
            g.setColour (slider.isMouseOverOrDragging() ? co::dim : co::contour);
            g.drawRoundedRectangle (boite.reduced (0.5f), droz::ui::metrics::corner, 1.0f);
            g.setColour (co::text.withMultipliedAlpha (alpha));
            g.setFont (droz::ui::body (13.0f));
            g.drawText (slider.getTextFromValue (slider.getValue()), boite, juce::Justification::centred, false);
            return;
        }
        const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
        const float cy = area.getCentreY(), demi = droz::ui::metrics::stroke * 0.5f;
        g.setColour (co::line);
        g.fillRect (juce::Rectangle<float> (area.getX(), cy - demi, area.getWidth(), droz::ui::metrics::stroke));
        const int crans = juce::roundToInt ((slider.getMaximum() - slider.getMinimum()) / juce::jmax (1.0e-9, slider.getInterval())) + 1;
        if (crans >= 2 && crans <= 64)
            for (int k = 0; k < crans; ++k)
            {
                const float cx = area.getX() + area.getWidth() * static_cast<float> (k) / static_cast<float> (crans - 1);
                g.fillRect (juce::Rectangle<float> (cx - 0.5f, cy + 3.0f, 1.0f, 4.0f));
            }
        g.setColour (couleur.withMultipliedAlpha (alpha));
        g.fillRect (juce::Rectangle<float> (area.getX(), cy - demi, sliderPos - area.getX(), droz::ui::metrics::stroke));
        g.fillRect (juce::Rectangle<float> (sliderPos - demi, cy - 7.0f, droz::ui::metrics::stroke, 14.0f));
    }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        droz::ui::LookAndFeel::positionComboBoxText (box, label);
        if (box.getProperties().contains ("fleche")) // etape DG : au bout d'une barre de motif, la fleche seule
            label.setBounds (0, 0, 0, 0);
        else if (box.getProperties().contains ("abrege"))
            label.setBounds (3, 1, box.getWidth() - 22, box.getHeight() - 2);
        if (box.getProperties().contains ("abrege"))
            label.setMinimumHorizontalScale (1.0f);
    }
};

/** Etape CD (CHAINE-8.md, R5) : un menu de sous-presets (motifs d'une voix, forme du morceau). Ses articles sont ceux du
    reglage (un id par valeur, comme avant) ; "completer" ajoute dessous, a l'ouverture, les sous-presets de l'utilisateur
    et la case vide marquee d'une disquette (ids a partir de idExtras, jamais dans la liste du ComboBox : les attaches
    gardent leurs ids). "choisirExtra" recoit l'id d'un de ces articles. Le texte montre peut etre un nom hors liste
    ("Marchante (modifié)") : aucun article n'est alors coche. */
class MenuSousPresets final : public juce::ComboBox
{
public:
    static constexpr int idExtras = 20000;
    std::function<void (juce::PopupMenu&)> completer;
    std::function<void (int)> choisirExtra;
    juce::PopupMenu menuComplet() const; // le menu tel qu'il s'ouvre (tests)
    void showPopup() override;
    // La disquette (une case vide) : un petit dessin, dans la couleur du texte.
    static std::unique_ptr<juce::Drawable> disquette();
};

/** Le contenu de la fenetre, dessine a la taille de base et mis a l'echelle par l'editeur (retour 1 de Fx). */
class Contenu final : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<juce::String (juce::Point<int>)> aide; // info-bulle des zones cliquables (vide : aucune)
    void mouseMove (const juce::MouseEvent& e) override
    {
        const auto texte = aide ? aide (e.getPosition()) : juce::String();
        if (texte != getTooltip())
            setTooltip (texte);
        setMouseCursor (texte.isNotEmpty() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }
    std::function<void (juce::Graphics&)> peindre;
    std::function<void()> placer;
    std::function<void (juce::Point<int>)> clic; // un clic hors des controles (etape WB : le nom d'un role, en bas)
    // Etape EB : le clavier. "touche" recoit les touches que personne n'a prises ; "dessus" dessine le reglage choisi.
    std::function<bool (const juce::KeyPress&)> touche;
    std::function<void (juce::Graphics&)> dessus;
    bool keyPressed (const juce::KeyPress& k) override { return touche && touche (k); }
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }
    void paintOverChildren (juce::Graphics& g) override { if (dessus) dessus (g); }
    void paint (juce::Graphics& g) override { if (peindre) peindre (g); }
    void resized() override { if (placer) placer(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (clic && ! e.mouseWasDraggedSinceMouseDown())
            clic (e.getPosition());
    }
};

/** Bouton qu'on tire : au-dela de 6 points, "tirer" est appele une fois (un clip MIDI vers une piste du DAW, un accord
    du selecteur vers une case de la partition). Un clic sans tirer reste un clic. */
class BoutonTirable final : public juce::TextButton
{
public:
    std::function<void()> tirer;

    void mouseDrag (const juce::MouseEvent& e) override
    {
        juce::TextButton::mouseDrag (e);
        if (! enCours && isEnabled() && tirer != nullptr && e.getDistanceFromDragStart() > 6)
        {
            enCours = true;
            tirer();
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        // Apres avoir tire, le lacher n'est pas un clic, meme sur le bouton (sinon un glisser abandonne garderait ou
        // libererait l'accord).
        if (enCours)
        {
            enCours = false;
            setState (juce::Button::buttonNormal);
            return;
        }
        juce::TextButton::mouseUp (e);
    }

private:
    bool enCours = false;
};
using BoutonClip = BoutonTirable; // il depose le clip MIDI du role

/** Bouton haut-parleur d'une portee (etape W, decision du 04/12 : un muet par role). Allume = le role est muet (le
    haut-parleur est barre et eteint). Couleurs et epaisseurs de droz::ui ; a verser a droz::ui avec Crans et le de
    (PR `commun:` a proposer). A relier au parametre "muet_..." par un ButtonAttachment. */
class BoutonSon final : public juce::Button
{
public:
    BoutonSon() : juce::Button ("son") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool survole, bool enfonce) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoutonSon)
};

/** Etape BA3 (PALIER-5.md 8, "Banque") : une etiquette de style en petite pastille. Allumee : texte clair sur fond de
    panneau ; eteinte : texte gris, barre. Jamais d'orange (reserve a ce qui joue). Couleurs et polices de droz::ui. */
class Pastille final : public juce::Button
{
public:
    Pastille() : juce::Button ("style") {}
    void paintButton (juce::Graphics&, bool survole, bool enfonce) override;
    int largeurVoulue() const; // la largeur du texte, plus la marge

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Pastille)
};

/** Etape BA3 (PALIER-5.md 8, "Menus") : un bouton qui ouvre quelque chose (la banque) porte une petite fleche vers le bas,
    a droite ; son texte, a gauche, n'est jamais coupe (le bouton prend sa largeur, largeurVoulue). */
class BoutonMenu final : public juce::TextButton
{
public:
    void paintButton (juce::Graphics&, bool survole, bool enfonce) override;
    int largeurVoulue() const;
};

/** Etape CE2 (CHAINE-8.md, R4) : le titre au centre de l'en-tete, en capitales comme celui de droz::ui::drawHeader, suivi
    d'une petite fleche : il nomme le preset principal pose ("COMPOST" sans preset) et ouvre la banque principale. Sans
    fond ; survole : en couleur d'accent. Le texte se resserre s'il est trop long pour sa place. */
class TitreMenu final : public juce::Button
{
public:
    TitreMenu() : juce::Button ("titre") {}
    void paintButton (juce::Graphics&, bool survole, bool enfonce) override;
    int largeurVoulue() const;
};

/** Etape BA3 : un panneau flottant (banque de progressions, reglages d'une case) : fond de panneau, filet et ombre ; il
    passe par-dessus la partition sans rien deplacer. Son titre facultatif en capitales, en haut a gauche. */
class PanneauFlottant final : public juce::Component
{
public:
    juce::String titre;
    bool fixe = false; // etape DG : pose dans la page (le bandeau d'une voix) : sans cadre ni ombre
    std::vector<std::pair<juce::String, juce::Component*>> libelles; // intitule centre au-dessus de chaque controle
    std::function<void (juce::Graphics&)> dessus; // etape BA4 : ce que son proprietaire y dessine (suggestions)
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics& g) override { if (dessus) dessus (g); }
};

/** Le cycle en partition d'orchestre (etape W, CHAINE-5.md ; retour 7 de Fx du 04/12) : une portee par role, empilees
    (Accords, Basse, Arpege, Melodie, Batterie en portee de percussion). Chaque portee montre ce que le role joue
    vraiment sur le cycle (Portee.h, ligneJouee) : les notes a leur date, un trait pour leur duree. Le chiffrage est
    au-dessus de la premiere portee, la case jouee est en orange, un trait orange suit la lecture. Cliquer une portee
    ou son nom l'affiche : ses autres reglages dans le bandeau, etape DG (PluginProcessor::afficherRole, etape AA), chef comme pupitre ;
    le role joue par la piste (marque orange) ne se change que par le menu "joue" de l'en-tete (etape AB2). Clic sur une case : on entend
    son accord, et sur un chef "clic" recoit l'indice dans le cycle (le selecteur s'ouvre) ; clic sur un chiffrage : la
    meme chose sans changer de role ; clic sur une note : on l'entend seule. A gauche de chaque portee : son nom, le
    haut-parleur (muet du role) et, sur un chef, "x" qui la retire (le role se tait, ses reglages sont gardes) ; "+"
    sous la derniere en ajoute une. Sur un pupitre (etape AB2) : la portee affichee ouverte, les autres repliees en une ligne
    fine avec leur nom ; un clic en ouvre une (et ferme l'autre). Lit tout par std::atomic
    ou par des copies prises sur le fil de message ; jamais rien du fil audio. */
class Cycle final : public droz::ui::Visual, public juce::SettableTooltipClient, public juce::DragAndDropTarget
{
public:
    explicit Cycle (PluginProcessor&);
    ~Cycle() override;
    void draw (juce::Graphics& g, juce::Rectangle<float> area, double seconds) override;
    void paint (juce::Graphics& g) override { draw (g, getLocalBounds().toFloat(), 0.0); } // etape EA : pose sur la page, sans cadre
    void resized() override { actualiser(); }
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void jouerRole (int role); // la piste joue ce role (etape AB2 : le menu "joue" de l'en-tete, PluginEditor)

    std::function<void (int)> clic; // indice dans le cycle

    // Etape Z (CHAINE-5.md ; PALIER-4.md 4.7 volet 3) : sur un chef, une tete de note de la portee Accords se glisse vers
    // un autre son de son accord (elle s'aimante au plus proche) ; au lacher, la note est imposee et la conduite se
    // refait autour (PluginProcessor::imposerNote). Une note imposee est cerclee d'orange ; double-clic dessus : elle se
    // libere. Annuler (bouton en haut a gauche) revient au changement d'avant. Un deplacement impossible est
    // refuse et le message le dit, sous les chiffrages.
    struct Prise
    {
        int k = -1;        // case de la table
        int voix = -1;
        int hauteur = 0;   // la note prise
        int cible = 0;     // la note visee (aimantee sur un son de l'accord)
        float y0 = 0.0f;
        std::uint32_t numero = 0; // table de la prise
        bool glisse = false;
    };
    const Prise& priseCourante() const noexcept { return prise; }
    juce::String messageNote;   // dernier refus (ou confirmation), montre sous les chiffrages
    juce::Button& boutonAnnuler() noexcept { return annuler; }
    /** Etape BE : le bouton des retouches (annuler la derniere, ou rendre les lignes composees). */
    juce::Button& boutonRetouche() noexcept { return retouche; }
    // Etape CB (R10 de Fx, 09/12) : zoom de la partition seule (pas de la fenetre). "-", "+" et "Ajuster" en haut a gauche.
    // Etape DG (Fx, 30/12/2026) : en largeur seulement, les noms des voix ne bougent pas et les huit voix restent a l'ecran.
    // Ctrl + molette zoome autour du pointeur ; la molette fait defiler les mesures. Garde dans l'etat (zoomH).
    void zoomer (float facteur, float autour);
    void ajusterZoom();
    void defiler (float dx);
    float defilementH() const noexcept { return defilH; }
    juce::Button& boutonZoom (int k) noexcept { return k <= 0 ? zoomMoins : (k == 1 ? zoomPlus : zoomAjuster); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    /** Etape BE : un message dans la rangee des chiffrages (ce qu'une retouche a fait, ou son refus). */
    void annoncer (const juce::String& texte, bool refus);
    /** Ce que fait le lacher d'une prise (tests) : impose la cible, ou rend le refus. */
    bool deposerNote (int k, int voix, int hauteur);
    int ouverte = -1;               // case dont le selecteur est ouvert (cadre clair), -1 : aucune

    // Etape WB (retour 8 de Fx du 04/12) : un accord du selecteur glisse sur une case la pose. La description du
    // glisser est prefixeAccord suivi du chiffrage classique ; "depot" recoit la case (indice dans le cycle) et le
    // chiffrage (l'editeur le garde a la case et la selectionne). Sur un chef seulement.
    static constexpr const char* prefixeAccord = "compost-accord:";
    static juce::String accordGlisse (const juce::var& description); // vide : ce n'est pas un accord
    std::function<void (int, const juce::String&)> depot;
    int visee = -1; // case sous l'accord qu'on glisse (cadre clair epais), -1 : aucune
    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails& d) override { itemDragMove (d); }
    void itemDragMove (const SourceDetails&) override;
    void itemDragExit (const SourceDetails&) override;
    void itemDropped (const SourceDetails&) override;

    /** Indice dans le cycle de la case sous "position" (coordonnees du composant), -1 si aucune. */
    int caseSous (juce::Point<float> position) const;
    // Etape BA3 : la grille jouee en une ligne ("i VI III VII", ecriture choisie) et la zone du chiffrage de la case i du
    // cycle (coordonnees du cycle ; vide si elle n'est pas montree) : le panneau de la case se pose dessous.
    juce::String grilleAffichee();
    juce::Rectangle<int> zoneChiffrageDe (int indice);
    /** Le role dont la portee (ou le nom) est sous "position", -1 si aucun. */
    int roleSous (juce::Point<float> position) const;

    /** Mise en page (tests et capture). Les portees se partagent la hauteur selon ce qu'il leur faut (notes les plus
        hautes et les plus basses), au meme interligne. */
    struct Rangee
    {
        int role = -1;
        juce::Rectangle<float> zone; // toute la rangee, nom compris
        float yDoCentral = 0.0f;     // portees a hauteurs ; batterie : y de sa ligne du haut
        float ecart = 0.0f;          // batterie : entre deux lignes
        bool cleDeFa = false;
        bool repliee = false;        // etape AB2 : pupitre, une portee qui n'est pas affichee (son nom et un filet)
        bool lettres = false;        // etape AM : la melodie a une bande pour les lettres de sa forme
        bool noms = false;           // etape AO : la bande des noms de notes (tombe quand sept portees ne tiennent pas)
    };
    struct Geometrie
    {
        juce::Rectangle<float> zone;       // interieur
        juce::Rectangle<float> chiffrages; // la rangee des chiffrages, au-dessus de la premiere portee
        float interligne = 6.0f;
        float xPortees = 0.0f;  // debut des lignes (apres les noms)
        float xCases = 0.0f;    // debut de la premiere case (apres cles et armature ; etape CB : moins le defilement)
        float xCasesFixe = 0.0f; // etape CB : debut des cases sans defilement (les notes sont coupees a gauche de ce trait)
        juce::Rectangle<float> portees; // la zone des portees (sous les chiffrages)
        float largeurCase = 0.0f;
        // Etape Y : debut et nombre de cases de l'accord de chaque case (lus une fois dans la table de la geometrie).
        std::array<std::int8_t, compost_plugin::casesMax> debutAccord {}, casesAccord {};
        int n = 0;
        std::array<Rangee, compost_plugin::nbRoles> rangees {};
        const Rangee* rangeeDe (int role) const noexcept
        {
            for (int i = 0; i < n; ++i)
                if (rangees[static_cast<size_t> (i)].role == role)
                    return &rangees[static_cast<size_t> (i)];
            return nullptr;
        }
    };
    Geometrie geometrie (const compost_plugin::Table&, bool huitVoix = false); // huitVoix : comme si toutes etaient posees
    /** Le son de l'accord de la case k de la table le plus proche de "y" sur la portee Accords (tests : la geometrie de
        la prise). */
    int cibleSous (const compost_plugin::Table&, const Geometrie&, int k, int hauteur, float y) const;
    // Etape AN : la Nappe juste sous les Accords (elle tient les memes accords).
    // Etape AO : le Contrechant juste sous la Melodie (il lui repond).
    // Etape BA2 (PALIER-5.md 8) : par registre, l'aigu en haut ; la batterie tout en bas. Le meme ordre pour les portees, le
    // bandeau des voix et le menu "Joue".
    // Etape DG (retour R3 de Fx) : les FX en tete, au-dessus de la Melodie.
    static constexpr int ordre[compost_plugin::nbRoles] = { compost_plugin::partieFx, compost_plugin::partieMelodie, compost_plugin::partieContrechant,
                                                            compost_plugin::partieArpege, compost_plugin::partieAccords,
                                                            compost_plugin::partieNappe, compost_plugin::partieBasse,
                                                            compost_plugin::partieBatterie };
    /** Etape BA2 : la couleur de chaque voix, la meme partout (portee, notes, nom, colonne de motif). Couleurs de pistes de
        droz::ui (colours::track) ; sur papier, la meme teinte assombrie pour se lire sur le clair. */
    static juce::Colour couleurVoix (int role, bool papier = false);
    // Etape BA2 : l'encre de la partition selon le fond (Noir : celui de la page ; Papier : clair, encre sombre).
    struct Encre
    {
        juce::Colour fond, trait, texte, faible;
    };
    static Encre encre (bool papier);
    /** Vue Reglages (0.12.0) : les noms, les chiffrages et les blocs restent, les portees laissent leur place aux reglages. */
    bool sansPortees = false;
    /** Etape BA2 (chef) : une voix seule, en grand, les autres repliees ; reclic : tout deplier. Etape DG : par double-clic sur
        son nom (un clic la choisit, ses autres reglages dans le bandeau). -1 : toutes ouvertes. Une vue, pas gardee. */
    int voixSeule() const noexcept { return seule; }
    void montrerSeule (int role);
    /** Etape BA2 : S (solo) d'une voix : elle seule sonne (les autres voix posees passent en muet) ; reclic : toutes
        rejouent. Allume quand elle est la seule voix posee non muette. */
    bool estSolo (int role) const;
    void basculerSolo (int role);
    juce::Button& boutonSolo (int role) noexcept { return solos[static_cast<size_t> (juce::jlimit (0, compost_plugin::nbRoles - 1, role))]; }
    // Etape EA : le Clip d'une voix se tire de sa spore, a droite (l'editeur la place) ; cachee si la voix n'a pas de portee.
    std::function<void (int role, bool posee)> placerClip;
    // Etapes DG et EA : la rangee de chaque voix, sur toute la largeur. L'editeur y place ce qui est a lui (preset, motif,
    // cadenas) ; vide : voix repliee, retiree, ou portee trop basse.
    std::function<void (int role, juce::Rectangle<int> ligne)> placerVoix;
    static constexpr float hauteurDeuxLignes = 46.0f; // une portee plus basse garde le nom seul
    float yDuNom (const Rangee& r) const noexcept
    {
        return ! r.repliee && r.zone.getHeight() >= hauteurDeuxLignes ? r.zone.getCentreY() - 12.0f : r.zone.getCentreY();
    }
    // Etape EA (Fx, 31/12/2026 : « laisser la plus grande largeur possible pour la portee », symetrique) : la portee au
    // centre ; a gauche le nom et les boutons de la voix, a droite son preset et son motif, dans deux blocs egaux.
    static constexpr int largeurBloc = 112, margeBloc = 8;
    static constexpr float largeurDroite = 136.0f;
    int xDroite() const noexcept { return getWidth() - margeBloc - largeurBloc; }
    /** Etape EC : la portee de la voix choisie, a la largeur de la partition, au milieu de "zone" (sous la vue Reglages). */
    void dessinerPortee (juce::Graphics&, juce::Rectangle<int> zone);
    /** Ce dont ce dessin depend : change, il se refait. */
    std::array<double, 6> etatDePortee() const;
    /** Ou en est la lecture, en cases du cycle ; -1 a l'arret. */
    double positionEnCases() const;
    /** Ce que la voix fait entendre a cet instant : 1 a l'attaque, puis moins, 0 quand elle se tait. Allume sa spore. */
    float eclat (int role);
    // Etape BA2 : figures dessinees au dernier dessin (tests) : hampes, ligatures, crochets, points.
    int hampesDessinees = 0, ligaturesDessinees = 0, pointsDessines = 0;
    int chevauchementsBatterie = 0; // etape BA4 : frappes d'une meme voix dont les tetes se touchent (tests : 0)
    static constexpr float largeurNoms = 124.0f, // etape EA : le bloc de gauche (640 avant, avec les reglages de la voix)
                            hauteurChiffrages = 34.0f, hauteurAjout = 28.0f; // etape CB (R6) : 30 avant
    static constexpr float hauteurRepliee = 26.0f; // etape AB2 : une portee repliee d'un pupitre
    static constexpr float interligneMaxi = 8.0f;  // etape BA4 : plafond de l'interligne (6 avant)
    static constexpr float interligneSeule = 16.0f; // etape CB (P1) : plafond d'une voix seule (12 avant ; pupitre, voix seule du chef)

    /** Place les boutons des portees (haut-parleur, x, +) et les montre selon les portees posees, chef ou pupitre.
        Appele par la minuterie de l'editeur, au changement de taille, et par les tests. */
    void actualiser();
    void replacer() { porteesVues = -1; actualiser(); } // etape BA2 : refaire la place des boutons (la partition a bouge)
    juce::Button& boutonMuet (int role) noexcept { return muets[static_cast<size_t> (juce::jlimit (0, compost_plugin::nbRoles - 1, role))]; }
    juce::Button& boutonRetirer (int role) noexcept { return retraits[static_cast<size_t> (juce::jlimit (0, compost_plugin::nbRoles - 1, role))]; }
    juce::Button& boutonAjouter() noexcept { return ajout; }
    /** Les roles qu'on peut ajouter (sans portee), dans l'ordre des portees ; ajouter (role) en pose une. */
    std::vector<int> rolesAbsents() const;
    void ajouter (int role);
    void retirer (int role);

    // Au dernier dessin (tests et capture) : notes MIDI entrantes, frappes de la portee de percussion, notes de chaque
    // portee a hauteurs (par role), portees dessinees.
    int entrantesDessinees = 0;
    int batterieDessinee = 0;
    int fxDessinees = 0, chevauchementsFx = 0; // etape CF
    int lettresDessinees = 0; // etape AM : reperes de la forme ecrits au-dessus de la melodie
    std::array<int, compost_plugin::nbRoles> notesDessinees {};
    int porteesDessinees = 0;
    int porteesRepliees = 0; // etape AB2 : pupitre, portees repliees au dernier dessin
    int notesImposeesDessinees = 0; // etape Z : notes cerclees (imposees) a la portee Accords

    // Etape AJ (regle critique-voyants) : les voyants du critique. Un par portee et par case qui a au moins une remarque
    // (plein orange : une erreur ; cercle : des avertissements), en haut a droite de la case (sur le filet d'une portee
    // repliee). Survol : la remarque, sa regle, son niveau de savoir et sa source (texteVoyant). Reglage "critique" :
    // Masquee, plus rien. Une "cle" = role x casesMax + case.
    int voyantsDessines = 0; // au dernier dessin (tests et capture)
    bool critiqueVisible() const;
    juce::Rectangle<float> boiteVoyant (const Geometrie&, const Rangee&, int k) const;
    int voyantSous (const compost_plugin::Table&, const Geometrie&, juce::Point<float> position) const; // cle, -1 : aucun
    juce::String texteVoyant (const compost_plugin::Table&, int cle);
    /** La ligne jouee d'un role, telle que la portee la montre (tests). */
    const compost_plugin::portee::LigneJouee& ligne (int role, const compost_plugin::Table&);

private:
    juce::Rectangle<float> boite (int k, const Geometrie&) const; // colonne de la case k, sur toutes les portees
    void dessinerBatterie (juce::Graphics&, const compost_plugin::Table&, const Geometrie&, const Rangee&, int caseJouee, juce::Colour clair, float alpha);
    void dessinerRole (juce::Graphics&, const compost_plugin::Table&, const Geometrie&, const Rangee&, juce::Colour clair, float alpha, double positionCases);
    // Etape BA2 : tetes, hampes, crochets et ligatures d'une ligne jouee.
    void dessinerFigures (juce::Graphics&, const compost_plugin::Table&, const Geometrie&, const std::vector<compost_plugin::portee::NoteJouee>&,
                          const compost_plugin::portee::Mise&, bool cleDeFa, juce::Colour clair, float alpha, double positionCases);
    int accordsDuCycle (const compost_plugin::Table&) const;
    bool chef() const;
    const juce::String& affiche (const compost_plugin::Table&, int k); // chiffrage de la case k, ecriture choisie
    juce::String aideDeCase (int k);
    static constexpr float largeurDuNom = 122.0f; // le bloc de gauche : le nom de la voix
    int vientDOuvrir = -1; // le premier clic d'un double-clic a ouvert cette voix repliee
    juce::Rectangle<int> ligneSansTable() const; // etape DG : la ligne de la voix d'un pupitre sans chef
    void rafraichir (const compost_plugin::Table&); // lignes jouees refaites quand la table ou les reglages changent
    float xNote (const Geometrie&, float debutCases) const noexcept;

    PluginProcessor& processor;
    juce::SharedResourcePointer<Teintes> teintes; // la graine devant chaque nom
    int survolee = -1;     // indice dans la table
    int roleSurvole = -1;
    int voyantSurvole = -1; // etape AJ : cle du voyant sous la souris
    std::uint32_t numeroBulle = 0; // etape AJ : table de l'info-bulle du voyant

    // Chiffrages affiches, refaits seulement quand la table ou l'ecriture changent (fil de message).
    char vusChiffrages[compost_plugin::casesMax][compost_plugin::chiffrageMax] {};
    int vusGamme = -2, vusModerne = -1;
    juce::String textes[compost_plugin::casesMax];

    // Lignes jouees, par role (indice = role) : refaites quand la table, les notes communes ou la mesure changent.
    std::array<compost_plugin::portee::LigneJouee, compost_plugin::nbRoles> lignes;
    std::uint32_t numeroVu = 0;
    int communesVues = -1, casesVues = -1;
    double mesureVue = 0.0;
    bool lignesPretes = false;

    std::array<BoutonSon, compost_plugin::nbRoles> muets;
    std::array<juce::TextButton, compost_plugin::nbRoles> retraits, solos;
    int seule = -1;
    juce::TextButton ajout;
    juce::TextButton annuler; // etape Z
    juce::TextButton zoomMoins, zoomPlus, zoomAjuster; // etape CB (R10) : zoom de la partition
    float defilH = 0.0f; // etape CB : defilement des mesures (points), borne par la geometrie
    float zoomHVu = -1.0f, defilHVu = -1.0f;
    juce::TextButton retouche; // etape BE
    Prise prise;
    double messageJusqua = 0.0;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> attachesMuets;
    int porteesVues = -1, modeVu = -1, afficheVu = -2, seuleVue = -2, muetsVus = -1;
    juce::Rectangle<int> boundsVus;
    std::uint32_t numeroPlace = 0;
};

/** Selecteur d'accords (picker), en bandeau sous la partition (etape WB, retour 8 de Fx du 04/12) : toujours la sur un
    chef, a hauteur fixe (rien ne saute). Trois rangees : les suggestions du moteur pour la case choisie avec leur
    probabilite (calculees hors du fil de message : jusqu'a 0,5 s), les accords du mode a place fixe (ordre des degres),
    les emprunts (modes paralleles, dominantes secondaires). Sans case choisie : la palette du mode et des emprunts, a
    ecouter (clic) et a glisser sur une case de la partition (Cycle::depot). Avec une case, le geste unique (etape R,
    retour 10) : un clic fait entendre l'accord et le met a l'essai (cadre clair) ; recliquer l'accord a l'essai le
    garde (fixe a la case, allume) ; cliquer l'accord garde libere la case. Un chiffrage tape a la main s'impose par
    Entree. Echap ou "x" lache la case. Rafraichissement sans clignotement : a un changement de case ou de reglage, les
    boutons du mode et des emprunts restent en place (seul leur etat change) et les anciennes suggestions restent
    affichees, attenuees, jusqu'a l'arrivee des nouvelles. Les chiffrages s'affichent dans l'ecriture choisie
    (classique ou moderne), la saisie accepte les deux. */
class Selecteur final : public juce::Component, private juce::Timer
{
public:
    explicit Selecteur (PluginProcessor&);
    ~Selecteur() override;

    void ouvrir (int indice); // -1 : aucune case (la palette seule)
    void fermer();            // lache la case : la palette reste
    int indice() const noexcept { return caseOuverte; }
    std::function<void()> surFermeture;
    std::function<void()> surPanneau; // etape BA3 : la case a change, le panneau flottant se replace
    void dire (const juce::String& texte); // un message a la place de l'etat de la case (depot refuse)

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override; // les chiffrages, par-dessus les boutons
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    // Releve les suggestions calculees (minuterie du fil de message ; appele aussi par les tests et la capture).
    // Vrai quand celles de la case ouverte sont arrivees.
    bool relever();
    bool suggestionsRecues() const noexcept { return recues; }

    // Hauteur du bandeau, fixe. Etape CC (R7 de Fx) : deux rangees. En haut, les suggestions de la case ouverte selon la
    // voix affichee (accords pour les Accords et la Nappe, notes pour les voix chantantes et la basse, frappes pour la
    // batterie), puis a droite la duree, le motif et la saisie de la case ; dessous, la palette d'accords (dans la gamme,
    // hors gamme). Plus rien ne flotte sur la partition. 98 (52 avant, avec un panneau sur la partition).
    // Etape EA : une seule rangee sous ses intitules (98 avant). Case ouverte : les emprunts passent dans leur menu "+N", les
    // suggestions et les reglages de la case prennent leur place.
    static constexpr int hauteur = 44;
    // Etape CC : le panneau flottant de la case n'existe plus (garde vide et cache pour l'editeur et les tests).
    PanneauFlottant& panneauCase() noexcept { return panneau; }
    int hauteurVoulue (int) const { return hauteur; }
    // Etape CC : ce que la rangee du haut montre, selon la voix affichee : 0 accords, 1 notes, 2 frappes.
    int sorteDeTete() const noexcept { return sorteTete; }
    int nbPuces() const noexcept { return static_cast<int> (puces.size()); }
    juce::String textePuce (int k) const { return k >= 0 && k < nbPuces() ? puces[static_cast<size_t> (k)].texte : juce::String(); }
    juce::Button* boutonPuce (int k) const { return k >= 0 && k < nbPuces() ? puces[static_cast<size_t> (k)].bouton.get() : nullptr; }
    // Les notes (ou frappes General MIDI) qu'une voix joue dans une case, avec leur nombre : donne par l'editeur (Cycle).
    struct NoteDeCase { int hauteur = 0, nombre = 0; juce::String nom; }; // nom ecrit comme la portee (La3 = 440 Hz)
    std::function<std::vector<NoteDeCase> (int role, int indice)> notesDeCase;
    void suivreRole(); // minuterie de l'editeur : la voix affichee ou la partition ont change, la tete suit

    // Tests et capture : ce que montre le bandeau.
    int nbSuggestions() const noexcept { return static_cast<int> (enTete.size()); }
    bool suggestionsAttenuees() const noexcept { return enAttente && ! enTete.empty(); }
    int nbDuMode() const noexcept { return static_cast<int> (mode.size()); }
    int nbEmprunts() const noexcept { return static_cast<int> (ailleurs.size()); }
    juce::Button* boutonDuMode (int k) const { return k >= 0 && k < nbDuMode() ? mode[static_cast<size_t> (k)].bouton.get() : nullptr; }
    juce::Button* boutonSuggestion (int k) const { return k >= 0 && k < nbSuggestions() ? enTete[static_cast<size_t> (k)].bouton.get() : nullptr; }
    juce::String chiffrageDuMode (int k) const { return k >= 0 && k < nbDuMode() ? mode[static_cast<size_t> (k)].chiffrage : juce::String(); }
    juce::String detail() const; // la phrase d'etat de la case
    int boutonsCrees = 0;        // depuis la construction (tests : rien n'est refait sans raison)

private:
    struct Choix
    {
        std::unique_ptr<BoutonTirable> bouton;
        juce::String chiffrage; // classique : ce qui est range dans la case
        juce::String affiche;   // dans l'ecriture choisie
        double probabilite = -1.0; // suggestions seulement
    };

    void timerCallback() override;
    // Le message "le moteur classe..." n'apparait qu'au-dela de ce delai : un calcul rapide ne fait rien clignoter.
    static constexpr juce::uint32 delaiAnnonce = 400; // ms
    juce::uint32 ouvertA = 0;
    bool annonce = false;
    bool enAttente = false; // les suggestions affichees sont celles d'avant (attenuees), les nouvelles arrivent

    // Boite aux lettres entre le fil de calcul et le fil de message : partagee, elle survit a l'editeur.
    struct Courrier
    {
        juce::CriticalSection verrou;
        int generation = -1;
        std::optional<compost::Suggestions> suggestions;
    };
    std::shared_ptr<Courrier> courrier = std::make_shared<Courrier>();
    // tape : saisie a la main ; peutLiberer : recliquer l'accord fixe le libere (faux pour Entree).
    void choisir (const juce::String& chiffrage, bool tape = false, bool peutLiberer = true);
public:
    void cliquer (const juce::String& chiffrage);       // le geste unique (etape R) : essayer, garder, liberer
    juce::String aLEssai() const { return preselection; }
private:
    void valider();                                     // Entree : le texte tape, sinon l'accord a l'essai
    void preselectionner (const juce::String& chiffrage); // premier clic : on entend, l'accord est a l'essai
    void glisser (const juce::String& chiffrage, juce::Component& source); // on tire un bouton vers la partition
    juce::String preselection;
    void reconstruire();
    Choix& ajouter (std::vector<Choix>&, const juce::String& chiffrage);
    void regler (Choix&, const juce::String& aide); // allume si garde a la case, info-bulle
    void placer (std::vector<Choix>&, juce::Rectangle<int> premiere, juce::Rectangle<int> seconde, int largeur);

    PluginProcessor& processor;
    int caseOuverte = -1;
    juce::String actuel;  // chiffrage impose a la case, vide si libre
    juce::String joue;    // chiffrage que la table donne a la case
    std::vector<std::string> duMode;
    std::vector<compost_plugin::Emprunt> emprunts;
    compost::Suggestions suggestions;
    bool recues = false;
    int generation = 0;
    juce::String message;

    std::vector<Choix> enTete, mode, ailleurs;
    // Etape CC : la tete d'une voix qui n'est pas d'accords : ses notes (clic : l'entendre) ou ses frappes dans la case.
    struct Puce
    {
        std::unique_ptr<juce::TextButton> bouton;
        int hauteur = 0, nombre = 0;
        juce::String texte;
    };
    std::vector<Puce> puces;
    int sorteTete = 0, roleTete = -1;
    std::uint32_t numeroTete = 0;
    juce::String cleTete; // reglages dont depend la ligne d'une voix (notes communes, mesure)
    juce::TextButton autresPuces; // "+N" : les notes qui ne tiennent pas dans la tete
    juce::String cleDesLignes() const;
    void refairePuces();
    juce::String afficher (const juce::String& classique) const; // ecriture choisie (reglage "chiffrage")
    int modeAffiche = -1; // ecriture des boutons en place (reglage "chiffrage") : refaits quand elle change

    PanneauFlottant panneau; // etape BA3 : porte fermerBouton, saisie, dureeCase et motifCase
    juce::TextButton fermerBouton;
    juce::TextButton autresEmprunts; // etape BA4 : "+N", les emprunts qui ne tiennent pas dans la rangee, en menu
public:
    juce::Button& boutonAutresEmprunts() noexcept { return autresEmprunts; } // tests
    juce::Button& boutonAutresPuces() noexcept { return autresPuces; }       // tests (etape CC)
private:
    juce::TextEditor saisie;
    // Etape Y (PALIER-4.md 4.6) : "Duree de cet accord" et "Motif de cet accord", pour la case ouverte.
    Crans dureeCase;      // etape AA : crans compacts (Cycle, 1/2, 1, 2, 4), la valeur = rang dans nomsDureesCase
    juce::ComboBox motifCase;
    void montrerCase();   // les deux menus prennent les valeurs de la case ouverte
    void changerCase();   // un menu a bouge : la case garde sa duree et son motif
public:
    Crans& menuDuree() noexcept { return dureeCase; }  // tests et capture
    juce::ComboBox& menuMotif() noexcept { return motifCase; }
private:

    void ecrireChoix (juce::Graphics&, const Choix&) const;    // le chiffrage d'un bouton, par-dessus
    juce::Rectangle<int> zoneEnTete, zoneDetail, zoneEmprunts;
    juce::Rectangle<int> libelleMode, libelleEmprunts;

    juce::ThreadPool calcul { juce::ThreadPoolOptions {}.withThreadName ("Compost suggestions").withNumberOfThreads (1) };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Selecteur)
};

/** La bande des parties de la forme du morceau (etape X, retour 6 de Fx sur la 0.1.5 ; PALIER-4.md 6.3) : une case
    par partie, dans l'ordre de la forme (Intro, Couplet, Refrain...), qui remplace les 8 emplacements. La partie jouee
    est pleine (orange) ; les autres parties qui partagent son emplacement (couplet 1 et couplet 2) sont cernees. Clic :
    la partie devient la partie jouee (reglage "emplacement" : un pad par partie). Forme Boucle : les 8 emplacements,
    "Partie 1" a "Partie 8", comme les 0.1.x. Enchainer allume et en lecture : un filet sous la partie jouee avance
    avec le cycle. Couleurs et polices de droz::ui (comme Crans). */
class BandeParties final : public juce::Component, public juce::TooltipClient
{
public:
    explicit BandeParties (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    juce::String getTooltip() override;

    int nbCases() const;                      // parties montrees
    juce::String nomCase (int i) const;       // "Couplet", "Partie 3"
    int emplacementDe (int i) const;          // 0 a 7
    juce::Rectangle<int> zoneCase (int i) const;
    float largeurNaturelle (int i) const;     // etape BA3 : la largeur de son nom
    int largeurVoulue() const;                // etape BA3 : toutes les cases a la largeur de leur nom
    int caseSous (juce::Point<int>) const;    // -1 : aucune
    int caseJouee() const;                    // la partie jouee (pleine), -1 : aucune
    bool actualiser();                        // repeint si ce qu'elle montre a change (minuterie de l'editeur) ; vrai si change

private:
    PluginProcessor& processor;
    int survolee = -1;
    juce::String vu;
};

/** La liste des progressions (etape G ; cadrage du catalogue, section 2.4) : les 500 plus communes du style pour les
    reglages du chef, une ligne chacune (rang, chiffrage, familles de fonctions, part du style, etiquette de style),
    filtrable par style et par famille, dans la fenetre a droite du cycle,
    sans rien recouvrir (retour d'ecoute 5). Comme le selecteur, un seul geste (etape R) : un clic fait entendre la
    progression et la met a l'essai ; recliquer la meme ligne (ou Entree) la garde (ses accords sont enregistres, le
    curseur Commune -> Rare se pose sur elle). La ligne jouee est en orange. La liste vient du fil du chef. */
class ListeProgressions final : public juce::Component, private juce::ListBoxModel, private juce::Timer
{
public:
    explicit ListeProgressions (PluginProcessor&);
    ~ListeProgressions() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Releve la liste du chef et la progression jouee (minuterie ; tests et capture). Vrai si une liste est la.
    bool relever();
    int nbLignes() const noexcept { return vue != nullptr ? static_cast<int> (vue->lignes.size()) : 0; }
    int ligneJouee() const noexcept { return jouee; } // -1 : hors de la liste (la queue) ou pas encore de liste
    juce::String texteLigne (int ligne) const;      // rang, chiffrage, part, etiquette (tests) ; ligne = rang dans la liste entiere
    int nbMontrees() const noexcept { return static_cast<int> (montrees.size()); } // apres les filtres (style, famille)
    int ligneDeMontree (int rangee) const noexcept { return ligneDe (rangee); }   // tests et capture
    juce::ComboBox& menuFamille() noexcept { return filtreFam; }
    // Etape X : recherche rapide (taper un chiffrage, "ii V I") : montre les progressions qui contiennent ces accords a
    // la suite (le dernier peut etre le debut d'un chiffrage). Vide : toutes. S'ajoute au filtre par famille.
    juce::TextEditor& champRecherche() noexcept { return recherche; }
    void chercher (const juce::String& texte);
    static bool contient (const juce::StringArray& accords, const juce::StringArray& cherches); // la regle de la recherche
    juce::Button& boutonSansFiltreStyle() noexcept { return sansFiltreStyle; }
    void preselectionner (int ligne);               // premier clic : on entend, la ligne est a l'essai
    bool choisir (int ligne);                       // reclic sur la ligne a l'essai, Entree
    void cliquer (int ligne);                       // le geste unique (etape R)

    static constexpr int hauteurLigne = 24; // etape BA3 : une ligne par grille (n, grille, fonctions, part)

private:
    int getNumRows() override { return nbMontrees(); }
    int ligneDe (int rangee) const noexcept; // rangee montree -> rang dans la liste entiere (-1 si hors)
    int rangeeDe (int ligne) const noexcept; // l'inverse (-1 : ligne filtree)
    void filtrer();                          // refait "montrees" (liste ou filtre changes)
    void paintListBoxItem (int ligne, juce::Graphics&, int largeur, int hauteur, bool selectionnee) override;
    void listBoxItemClicked (int rangee, const juce::MouseEvent&) override { cliquer (ligneDe (rangee)); }
    void returnKeyPressed (int rangee) override { choisir (ligneDe (rangee)); }
    juce::String getTooltipForRow (int ligne) override;
    void timerCallback() override { relever(); }

    juce::String chiffrage (int ligne) const;   // dans l'ecriture choisie
    juce::String etiquette (int ligne) const;
    juce::String famillesTexte (int ligne) const; // noms courts des familles de fonctions, "" s'il n'y en a pas
    bool aJour() const;                         // la liste est celle des reglages courants

    PluginProcessor& processor;
    std::shared_ptr<const compost_plugin::ListeVue> vue;
    std::vector<juce::String> textes; // chiffrages affiches, refaits quand la liste ou l'ecriture changent
    int vusModerne = -1;
    compost_plugin::Choix choixVu;
    int jouee = -1;
    bool horsListe = false; // la progression jouee est dans la queue de cette liste
    bool aJourVu = false;
    juce::String info;

    std::vector<int> montrees; // rangs (dans vue->lignes) des lignes que le filtre montre
    int filtreVu = -2, filtreFamilleVu = -2;

    juce::ListBox boite;
    int essai = -1; // ligne a l'essai (premier clic), -1 : aucune
    // Filtre par style (regle style-filtre, etapes H et K2) : sans menu depuis l'etape X (les etiquettes de style de la
    // banque sont les poids). Un etat d'avant qui le porte le montre, avec ce bouton pour l'enlever.
    juce::TextButton sansFiltreStyle;
    juce::TextEditor recherche;
    juce::StringArray cherches; // les accords tapes, separes
    std::vector<juce::StringArray> accordsAffiches, accordsClassiques; // par ligne : ses accords, ecriture choisie et classique
    juce::ComboBox filtreFam; // filtre par famille (regle famille-filtre) : 1 = toutes, k + 2 = compost::familles()[k]
    juce::Rectangle<int> zoneInfo, zoneAide, zoneEntete;
    double partMax = 0.0; // etape BA3 : la part de la plus courante (barres relatives)
    struct Colonnes { juce::Rectangle<int> n, grille, familles, barre, part; };
    static Colonnes colonnes (int largeur);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ListeProgressions)
};

/** Le bandeau des macros (etape XM, retour 3 de Fx du 04/12 ; src/Macros.h), sous le bandeau superieur : le menu des
    pages, huit petits potards (reglages "macro_1" a "macro_8" de l'hote) avec le nom et la valeur de ce qu'ils pilotent,
    le de qui tire leurs valeurs et "Annuler". Un clic sur le nom d'une macro ouvre son detail a la place des potards :
    ses reglages (jusqu'a 6), chacun avec sa plage min / max et "x" pour le retirer ; "Assigner" puis toucher un controle
    de la page l'ajoute ; "Fini" revient aux potards. Couleurs, polices et controles de droz::ui. */
class BandeMacros final : public juce::Component, public juce::TooltipClient
{
public:
    explicit BandeMacros (PluginProcessor&);
    ~BandeMacros() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    juce::String getTooltip() override;

    // Etape BA1 (PALIER-5.md 8, "Macros") : potard, nom d'une ligne et valeur dessous, sur 8 colonnes ; replie, une ligne
    // fine (les valeurs seules). Ouvert par defaut.
    // Etape BA4 (densite de la maquette) : 56 (76 avant), le nom et la valeur a droite du potard.
    // Etape EA : quatre potards de chaque cote du menu des pages, sur 36 points ; elle ne se replie plus.
    static constexpr int hauteur = 36, largeur = 1244;
    void ouvrir (int macro); // -1 : les potards
    int ouverte() const noexcept { return detail; }
    void actualiser();       // minuterie de l'editeur : textes, page, detail apres un apprentissage
    int macroSous (juce::Point<int>) const; // la zone du nom d'une macro, -1 : aucune

    // Tests et capture.
    juce::Slider& potard (int k) noexcept { return potards[static_cast<size_t> (juce::jlimit (0, 7, k))]; }
    juce::ComboBox& menuPages() noexcept { return pages; }
    juce::Button& boutonDe() noexcept { return de; }
    juce::Button& boutonAnnuler() noexcept { return annuler; }
    juce::Button& boutonAssigner() noexcept { return assigner; }
    juce::Slider& minimum (int i) noexcept { return mins[static_cast<size_t> (juce::jlimit (0, 5, i))]; }
    juce::Slider& maximum (int i) noexcept { return maxs[static_cast<size_t> (juce::jlimit (0, 5, i))]; }
    juce::Button& boutonRetirer (int i) noexcept { return retraits[static_cast<size_t> (juce::jlimit (0, 5, i))]; }

private:
    void placer();
    void remplirPages();
    juce::Rectangle<int> zoneNom (int k) const;

    PluginProcessor& processor;
    compost_plugin::Macros& macros;
    juce::ComboBox pages;
    std::array<juce::Slider, compost_plugin::Macros::nb> potards;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attaches;
    juce::ShapeButton de { "de macros", droz::ui::colours::text, droz::ui::colours::valeur, droz::ui::colours::valeur };
    // Etape BA1 : "Annuler" devient une fleche de retour a cote du de (annule le dernier tirage).
    juce::ShapeButton annuler { "annuler le tirage", droz::ui::colours::text, droz::ui::colours::valeur, droz::ui::colours::valeur };
    juce::TextButton assigner, fini;
    std::array<juce::Slider, compost_plugin::Macros::ciblesMax> mins, maxs;
    std::array<juce::TextButton, compost_plugin::Macros::ciblesMax> retraits;
    std::array<juce::Rectangle<int>, compost_plugin::Macros::nb> cellules {};
    std::array<juce::Rectangle<int>, compost_plugin::Macros::ciblesMax> colonnes {};
    juce::Rectangle<int> zoneEntete, zoneDetail;
    int detail = -1;
    int survolee = -1;
    juce::String vu; // ce que montre le bandeau (repeint quand ca change)
    int ciblesVues = -1, pageVue = -1;
};

class PluginEditor final : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, public juce::FileDragAndDropTarget,
                           private juce::Timer
{
public:
    // Etape BE (retouches faites dans Live) : un clip MIDI (.mid) glisse sur la fenetre du chef est relu
    // (PluginProcessor::retoucherClip) ; le message dit ce qui a ete fait. Le clip que l'editeur exporte n'est pas repris.
    bool isInterestedInFileDrag (const juce::StringArray& fichiers) override;
    void fileDragEnter (const juce::StringArray&, int, int) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray& fichiers, int, int) override;
    /** Tests et application : relit un clip comme s'il etait glisse. Vrai s'il a change quelque chose. */
    bool deposerClip (const juce::File&);
    juce::String messageRetouche() const { return dernierMessageRetouche; }
    void paintOverChildren (juce::Graphics&) override; // le cadre du survol d'un clip

    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Capture et tests : ouvre le selecteur sur une case du cycle.
    void ouvrirSelecteur (int indice);
    Selecteur& selecteurOuvert() noexcept { return selecteur; }
    juce::ComboBox& menuMotif() noexcept { return motif; } // tests : capture du menu ouvert
    juce::ComboBox& menuPatron() noexcept { return batteriePatron; }
    juce::Component& menuVitesse() noexcept { return arpegeVitesse; } // etape AA : un reglage de l'Arpege (tests)
    // Bandeau des motifs (etape WB) : le curseur et le menu du role (tests et capture).
    juce::Slider& glisseDuRole (int role) noexcept { return glisses[static_cast<size_t> (juce::jlimit (0, compost_plugin::nbRoles - 1, role))]; }
    MenuSousPresets& menuDuRole (int role) noexcept;
    // Etape CD (tests) : le cadenas de chaque voix, les boutons des parties, le texte des menus de sous-presets.
    juce::Button& cadenasDuRole (int role) noexcept { return *cadenasRoles[static_cast<size_t> (juce::jlimit (0, compost_plugin::nbRoles - 1, role))]; }
    juce::Button& boutonParties() noexcept { return ajoutPartie; }
    juce::PopupMenu menuAjoutPartie() const; // "Ajouter après ..." : id = emplacement + 1 ; "Supprimer ..." : idSupprimer
    static constexpr int idSupprimerPartie = 100;
    void choisirDansMenuParties (int id);
    void releverSousPresets();               // textes des menus ("(modifié)"), cadenas, boutons des parties
    void construireSousPresets();            // etape CD : appele par le constructeur
    juce::Button& clipDuRole (int role) noexcept;
    // Etape AB2 : le role JOUE, menu de l'en-tete a droite du titre (question 1 du 05/12) .
    juce::ComboBox& menuJoue() noexcept { return joue; }
    void releverJoue(); // le menu "joue" suit le role de la piste et les portees posees (minuterie, tests)
    void poserAccord (int indice, const juce::String& chiffrage); // un accord glisse sur une case : garde, case choisie
    Crans& cransRedemarrage() noexcept { return redemarrage; }
    juce::ComboBox& menuTaille() noexcept { return taille; } // etape CB (R2) : menu 50 a 200 % (le coin regle le reste)
    Crans& cransMode() noexcept { return mode; }
    // Etape BA1 : les Preferences (roue de l'en-tete) et le mode Assigner (PALIER-5.md 8).
    juce::Button& boutonPreferences() noexcept { return preferences; }
    juce::Component& panneauPreferences() noexcept { return panneauPrefs; }
    void ouvrirPreferences (bool ouvrir);
    juce::Button& boutonAssigner() noexcept { return assignerMidi; }
    Spores& colonneDeSpores (bool aDroite) noexcept { return aDroite ? sporesDroite : sporesGauche; }
    juce::Button& boutonTermine() noexcept { return assignerFini; }
    void assigner (bool actif); // le mode Assigner : page Libre, chaque reglage clique va a la prochaine macro libre
    bool assignerActif() const noexcept { return modeAssigner; }
    bool configurerActif() const noexcept { return modeConfigurer; } // « Configurer » du device Max (src/CasesLive.h)
    bool bandeauAssigner() const noexcept { return modeAssigner || modeConfigurer; }
    void suivreConfigurer(); // minuterie : le mode est ouvert et ferme par le device, ou par « Terminé »
    juce::String texteAssigner() const; // la consigne du bandeau
    void suivreAssignerPourTests() { suivreAssigner(); } // la minuterie ne tourne pas dans les tests
    static constexpr int idTousLesRoles = 100; // menu "Joue" : le dernier article, "Tous les roles" (reglage sortie)
    juce::Slider& curseurEcoute() noexcept { return ecoute; }
    ListeProgressions& listeProgressions() noexcept { return liste; }
    // Etape X : forme du morceau, etiquettes de style de la banque.
    BandeParties& bandeParties() noexcept { return parties; }
    BandeMacros& bandeMacros() noexcept { return macros; } // etape XM
    MenuSousPresets& menuForme() noexcept { return forme; }
    // Etape AF (tests) : le type d'ornement et la quantite.
    juce::ComboBox& menuOrnement() noexcept { return ornementType; }
    juce::Slider& curseurOrnements() noexcept { return ornements; }
    // Etape AG (tests) : le ternaire et les trois reglages de jeu de la batterie.
    Crans& cransTernaire() noexcept { return ternaire; }
    juce::Slider& curseurSwing() noexcept { return batterieSwing; }
    juce::Slider& curseurFantomes() noexcept { return batterieFantomes; }
    juce::Slider& curseurOuverture() noexcept { return batterieOuverture; }
    // Etape AH (tests) : le groove et les accents.
    juce::ComboBox& menuGroove() noexcept { return groove; }
    juce::ComboBox& menuAccordage() noexcept { return accordage; }     // etape BH (tests)
    juce::ComboBox& menuMicroSortie() noexcept { return microSortie; } // etape BH (tests)
    Crans& cransAccentsAccords() noexcept { return accordsAccents; }
    Crans& cransAccentsMelodie() noexcept { return melodieAccents; }
    juce::ComboBox& menuCourbeCC (int role) noexcept { return ccCourbe[static_cast<size_t> (juce::jlimit (0, compost_plugin::rolesMessages - 1, role))]; }
    juce::ComboBox& menuNumeroCC (int role) noexcept { return ccNumero[static_cast<size_t> (juce::jlimit (0, compost_plugin::rolesMessages - 1, role))]; }
    juce::ComboBox& menuBend() noexcept { return melodieBend; } // etape AM (tests)
    juce::Slider& curseurDucking (int role) noexcept { return ccDucking[static_cast<size_t> (juce::jlimit (0, compost_plugin::rolesMessages - 1, role))]; }
    // Etape ZM (tests) : l'etendue en notes, les reglages de la melodie.
    juce::ComboBox& menuEtendue() noexcept { return melodieAmbitus; }
    juce::ComboBox& menuFormePhrase() noexcept { return melodieForme; }
    juce::Component& reglageMelodie (int k) noexcept
    {
        juce::Component* x[] = { &melodiePassage, &melodieSilences, &melodieLiees, &melodieGlide };
        return *x[juce::jlimit (0, 3, k)];
    }
    // Etape AN (tests) : les reglages de la nappe (0 motif, 1 voix, 2 ouverture, 3 place).
    juce::Component& reglageNappe (int k) noexcept
    {
        juce::Component* x[] = { &nappeMotif, &nappeVoix, &nappeOuverture, &nappePlace };
        return *x[juce::jlimit (0, 3, k)];
    }
    // Etape AO (tests) : les reglages du contrechant (0 jeu, 1 place, 2 contraire).
    // Etape CF (tests) : les reglages des FX (0 jeu, 1 montee, 2 courbe ; etape DB : 3 echo, 4 coupure, 5 descente,
    // 6 balayage).
    juce::Component& reglageFx (int k) noexcept
    {
        juce::Component* x[] = { &fxJeu, &fxMontee, &fxCourbe, &fxEcho, &fxCoupure, &fxDescente, &fxBalayage };
        return *x[juce::jlimit (0, 6, k)];
    }
    juce::Component& reglageContrechant (int k) noexcept
    {
        juce::Component* x[] = { &contrechantJeu, &contrechantPlace, &contrechantContraire };
        return *x[juce::jlimit (0, 2, k)];
    }
    juce::Button& boutonEnchainer() noexcept { return enchainer; }
    juce::Button& etiquetteStyle (int k) noexcept { return etiquettes[static_cast<size_t> (juce::jlimit (0, compost_plugin::nbStylesPeses - 1, k))]; }
    juce::ComboBox& menuTonique() noexcept { return tonique; }
    // Etape CB (tests) : la tonalite et le passage de la partie, leur etat relu.
    juce::ComboBox& menuTonalitePartie() noexcept { return tonalite; }
    juce::ComboBox& menuPassagePartie() noexcept { return passage; }
    void releverTonaliteTests() { releverTonalite(); }
    juce::ComboBox& menuGamme() noexcept { return gamme; }
    juce::Rectangle<int> cadreDeLaBanque() const noexcept { return cadreListe; }
    // Etape BA3 (PALIER-5.md 8) : ligne Morceau (Tonalite, Progression, Presets, de ; repliable) et ligne Parties (Forme a
    // gauche, cases a la largeur de leur nom, Energie, Enchainer) ; la banque en panneau flottant, ouverte par Progression.
    juce::Button& boutonProgression() noexcept { return progression; }
    static constexpr double attentePreset = 250.0; // etape EC : l'arret (ms) qui pose le preset vise
    void suivreCurseurPresets (double maintenant);
    juce::Slider& curseurPresets() noexcept { return presets; }
    juce::String textePresets() const; // etape CE2 : "12 / 61 Bossa nova" (le preset principal pose)
    void releverPresets();
    bool releverProgression(); // vrai si la grille du bouton a change
    juce::Component& panneauBanque() noexcept { return banque; }
    void ouvrirBanque (bool ouvrir);
    bool banqueOuverte() const noexcept { return banque.isVisible(); }
    void replierMorceau (bool replie);
    bool morceauReplie() const noexcept { return processor.morceauReplie.load(); }
    juce::Rectangle<int> zoneDuMorceau() const noexcept { return zoneMorceau; } // le titre MORCEAU (clic : replier)
    juce::String resumeMorceau() const;
    void placerPanneauCase(); // le panneau de la case ouverte, sous son chiffrage
    void basculerStyle (int k); // clic sur une etiquette : 100 % <-> 0 % (aucune allumee = tous les styles)
    void releverFormes();       // le menu des formes, classe selon les styles allumes
    juce::Slider& curseurRang() noexcept { return rang; }
    juce::Component& contenuInterne() noexcept { return contenu; } // tous les controles sont dedans (tests)
    juce::Button& boutonDe() noexcept { return de; }
    Cycle& cycleInterne() noexcept { return cycle; }
    void nouvelleGraine();

    // Taille (etape R, retour 1) : la page est dessinee a largeurBase x hauteurBase puis mise a l'echelle ; les paliers
    // 100, 125, 150 et 200 % et le coin (rapport fixe) entre echelleMin et echelleMax. Les controles caches (pupitre) ne
    // comptent pas.
    // Etape EA (Fx, 31/12/2026) : un peu moins haute que 16:9 (1600 x 900 avant), la barre des taches de Windows prend sa
    // part. 85 % au depart : la fenetre tient alors sur un ecran de 1920 points regle a 125 %.
    static constexpr int largeurBase = 1600, hauteurBase = 820;
    static constexpr float echelleMin = 0.5f, echelleMax = 2.0f; // etape W (retour 1 du 04/12) : dezoom sous 100 %
    static constexpr float echelleDefaut = 0.85f;
    static constexpr int largeurDefaut = 1360, hauteurDefaut = 697; // echelleDefaut
    static constexpr int largeurMin = 800, hauteurMin = 410; // echelleMin
    // Etape CB (R2 de Fx) : un menu de huit paliers, dont quatre sous 100 % (id = rang + 1).
    static constexpr int nbPaliers = 8;
    static constexpr float paliers[nbPaliers] = { 0.5f, 0.67f, 0.75f, 0.85f, 1.0f, 1.25f, 1.5f, 2.0f };
    static constexpr int palierCent = 4;
    float echelle() const noexcept { return static_cast<float> (getWidth()) / static_cast<float> (largeurBase); }
    void choisirEchelle (float e);
    // « 100 % » du menu Taille (Fx, 02/01/2027) : la page a sa taille, ou la plus grande qui tient dans l'ecran avec la barre
    // de titre et la barre des taches. Les paliers se comptent a partir de la ; ceux qui depasseraient sont grises.
    void choisirPalier (float palier) { choisirEchelle (palier * cent); }
    void mesurerEcran (juce::Rectangle<int> ecran); // vide : pas a l'ecran, 100 % = 1600 x 820
    float echelleCent() const noexcept { return cent; }
    droz::ui::FenetreHote& fenetreHote() noexcept { return hote; }
    void releverTaille(); // le menu Taille montre le palier courant, ou la taille reglee au coin
    // Taille de depart d'un etat garde : une taille au rapport de la page est reprise ; une page de 1100 x 880 ou 1100 x 780
    // (0.1.6 a 0.1.54) garde son echelle, a 85 % pres (la hauteur reste proche) ; une autre : la taille par defaut.
    static juce::Point<int> tailleDepart (int largeur, int hauteur) noexcept;

    // Ce que montre la page : vrai si le controle est visible (tests).
    bool montre (const juce::Component& c) const { return c.isVisible(); }
    void adapter(); // chef ou pupitre, role : ce qui est visible (aussi pour les tests, sans boucle de messages)

private:
    void timerCallback() override;
    juce::String etat() const;
    void placer();                  // mise en page, a la taille de base
    void peindre (juce::Graphics&); // dessin du contenu, a la taille de base

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    LookCompost look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu;

    // Bandeau superieur (etape W, retours 1 et 2 du 04/12) : les reglages essentiels de l'instance, discrets : Chef ou
    // Pupitre, Sortie, Chiffrage, Port MIDI, Redemarrage, Ecoute (au casque : une pre-ecoute, pas une sortie), Taille
    // (petit menu : 50 a 200 %), et l'etat en deux lignes. Le role JOUE : le menu "joue" de l'en-tete (etape AB2).
    Crans mode, redemarrage;
    juce::ComboBox joue;          // etape AB2 : id = role + 1, dans l'ordre des portees
    juce::Rectangle<int> zoneJoue; // son libelle, dans l'en-tete
    int joueVu = -1, porteesJoueVues = -1;
    juce::ComboBox taille; // etape CB (R2) : un menu, 50 a 200 % ; le coin regle entre les paliers
    juce::Rectangle<int> zoneEtat, zoneCasque;
    std::vector<int> filets; // etape EA : ordonnees des filets qui separent les zones de la page
    // Etape BA1 : en-tete d'une ligne. La roue des Preferences (Port MIDI, Chiffrage, Critique, le mode
    // Assigner), un panneau flottant ; la bulle du nombre de pupitres sur "Pupitre".
    juce::ShapeButton preferences { "preferences", droz::ui::colours::dim, droz::ui::colours::text, droz::ui::colours::text };
    struct PanneauPrefs final : juce::Component
    {
        std::vector<std::pair<juce::String, juce::Component*>> libelles; // intitule au-dessus de chaque controle
        juce::String titre;
        void paint (juce::Graphics&) override;
    };
    PanneauPrefs panneauPrefs;
    // Un clic n'importe ou dans la page, hors du panneau et de la roue, ferme les Preferences (relecture de BA1).
    struct Fermeur final : juce::MouseListener
    {
        std::function<void (const juce::MouseEvent&)> surClic, surClicBanque; // etape BA3 : la banque flottante aussi
        void mouseDown (const juce::MouseEvent& e) override { if (surClic) surClic (e); }
    };
    Fermeur fermeur;
    juce::TextButton assignerMidi, assignerFini;
    Crans fondPartition; // etape BA2 : Noir | Papier (vue, processor.partitionPapier)
    Sol sol; // etape EA : la coupe de sol et les deux gaines de spores
    Spores sporesGauche { false }, sporesDroite { true };
    // Etape BF (CHAINE-7.md, presets) : les presets de l'utilisateur, Sauver, Renommer, le dossier (dans le menu du titre
    // depuis l'etape DG) et le panneau flottant Sauver / Renommer (nom, portee : tous les roles ou le role affiche ; message).
    // Etape CE2 (CHAINE-8.md, R4) : la banque principale, ouverte par le titre (un panneau, etape EB) et
    // parcourue par le curseur sous le titre (un cran par preset principal, tempo croissant).
    TitreMenu titre;
    void construirePreferences(); // etape CA : morceaux du constructeur (src/PluginEditor.cpp)
    void construirePanneaux();
    // Etape EB (Fx, 31/12/2026) : le curseur de la banque et ses fleches autour du titre ; tous les presets dans un panneau.
    juce::ShapeButton presetAvant { "precedent", droz::ui::colours::dim, droz::ui::colours::valeur, droz::ui::colours::valeur },
        presetApres { "suivant", droz::ui::colours::dim, droz::ui::colours::valeur, droz::ui::colours::valeur };
    BanquePresets banquePresets;
    int cibleBanque = -1; // la voix pour laquelle elle est ouverte ; -1 : le morceau
    // Etape EB : le reglage choisi (le dernier clique), que les fleches du clavier font bouger.
    juce::Component::SafePointer<juce::Component> reglageChoisi;
    void construireClavier();
    bool toucheReglage (const juce::KeyPress&);
    void choisirPrincipal (int indice);
    juce::String messagePrincipal; // le refus du dernier preset principal (vide : aucun)
    juce::String identiteVue;      // le preset de l'utilisateur vu au dernier releve, et s'il porte tous les roles
    bool courantEntier = false;
    juce::String principalVu;      // le preset principal vu au dernier releve
    PanneauFlottant panneauPreset;
    juce::TextEditor nomPreset;
    Crans porteePreset;
    juce::TextButton validerPreset, fermerPreset;
    juce::String messagePreset;
    bool renommage = false, remplacerPreset = false;
    PluginProcessor::Preset presetARenommer;
    std::vector<PluginProcessor::Preset> presetsDuMenu; // la liste montree par le dernier menu (ids 2000 + rang)
    int porteeRoleVue = -1; // le role montre dans la seconde case de porteePreset
    void placerPanneauPreset();
    struct MessagePreset final : juce::Component
    {
        juce::String texte;
        void paint (juce::Graphics&) override;
    };
    MessagePreset textePreset;
public:
    Crans& cransFondPartition() noexcept { return fondPartition; }
    // Etape BF : pour les tests et les captures.
    TitreMenu& boutonTitre() noexcept { return titre; }                 // etape CE2
    juce::Component& panneauPresets() noexcept { return panneauPreset; }
    juce::TextEditor& champNomPreset() noexcept { return nomPreset; }
    Crans& cransPorteePreset() noexcept { return porteePreset; }
    juce::TextButton& boutonValiderPreset() noexcept { return validerPreset; }
    juce::String messagePresetVu() const { return messagePreset; }
    // Etape EB : ce que montre le panneau des presets (ids : 1 a 3 actions, 1000 + banque, 2000 + les tiens), pour le
    // morceau (-1) ou pour une voix.
    BanquePresets::Liste listePresets (int role = -1);
    void ouvrirBanquePresets (bool ouvrir, int role = -1);
    BanquePresets& panneauDesPresets() noexcept { return banquePresets; }
    void presetVoisin (int pas); // -1 : le precedent, 1 : le suivant ; la banque boucle
    void choisirReglage (juce::Component* clique); // etape EB : le reglage que contient ce composant (aucun : plus rien)
    juce::Component* reglageAuClavier() const noexcept { return reglageChoisi.getComponent(); }
    bool touche (const juce::KeyPress& k) { return toucheReglage (k); } // tests
    void choisirDansMenuPresets (int id);
    void ouvrirPanneauPreset (bool ouvrir, bool renommer = false);
    void validerPanneauPreset();
private:
    bool modeAssigner = false;
    bool modeConfigurer = false;
    juce::String consigneVue; // la consigne de Configurer affichee
    int macroEnAttente = -1;   // la macro qui apprend
    int tailleVue = -2;
    float cent = 1.0f; // l'echelle du « 100 % » sur cet ecran
    juce::Rectangle<int> ecranVu;
    int pupitresVus = -1;      // la bulle de "Pupitre" : repeinte quand le nombre change        // palier montre par les cases de Taille
    int derniereAssignee = -1; // la derniere macro qui a pris un reglage (consigne du bandeau)
    juce::Rectangle<int> zoneAssigner, zoneBulle;
    void suivreAssigner(); // minuterie : la macro suivante apprend
    void placerPreferences();
    int nombrePupitres() const;
    juce::ComboBox tonique, gamme;
    // Etiquettes de style de la banque (etape X, retour 4 de Fx sur la 0.1.5 et 6 sur la 0.1.10 ; PALIER-4.md 4.4) :
    // une par style pesable, dans l'ordre de stylesPeses ; allumee = son poids n'est pas nul. Elles ne sont que les
    // reglages "poids_..." (remplacent "Style" et "Un peu de") ; relues a chaque tic (automation, emplacement).
    std::array<Pastille, compost_plugin::nbStylesPeses> etiquettes; // etape BA3 : pastilles (eteinte = barree)
public:
    void releverStyles(); // aussi pour les tests et la capture (sans boucle de messages, la minuterie ne tourne pas)
private:
    // Forme du morceau (etape X) : menu des formes (id = numero + 1, classees de la plus courante a la plus rare, celles
    // des styles allumes d'abord), bande des parties, Enchainer.
    MenuSousPresets forme; // etape CD : + les formes de l'utilisateur et la disquette
    std::unique_ptr<juce::ParameterAttachment> attacheForme;
    juce::String formesVues;     // ordre du menu montre (styles allumes)
    juce::String poidsDesFormes; // poids pour lesquels il a ete classe
    BandeParties parties { processor };
    BandeMacros macros { processor }; // etape XM : sous le bandeau superieur
    juce::ToggleButton enchainer;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attacheEnchainer;
    juce::Rectangle<int> zoneRang; // libelle du curseur Commune -> Rare dans la banque
    // Gamme : menu par categories (ordreDesModes), l'identifiant d'un article = rang dans modesDuPlugin + 1. Attache a
    // la main : celle de JUCE suppose les articles dans l'ordre des valeurs du parametre.
    std::unique_ptr<juce::ParameterAttachment> attacheGamme;
    juce::Slider rang { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight }; // Commune -> Rare (remplace Surprise)
    juce::Slider graine { juce::Slider::LinearHorizontal, juce::Slider::TextBoxLeft };
    juce::ShapeButton de { "de", droz::ui::colours::text, droz::ui::colours::valeur, droz::ui::colours::valeur }; // ex-"Nouvelle" (retour 5)
    // Etape BA3 : la banque flottante, le bouton de la grille en cours, le curseur des presets (un cran par progression de
    // la banque : choisir le cran n choisit la n-ieme ; le reglage "rang" de l'hote reste, cache), les zones des titres.
    PanneauFlottant banque;
    BoutonMenu progression;
    juce::Slider presets { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::String grilleVue, presetsVus, resumeVu;
    bool presetsDeLUtilisateur = false;
    bool enAvant = false; // le panneau de la case a ete passe devant a son ouverture
    double presetViseDepuis = 0.0; // etape EC : quand le curseur tenu a change de cran (ms) ; 0 : rien a poser
    int presetMontre() const;      // l'indice que montrent le rang, le titre et le tempo ; -1 : aucun
    void choisirPreset();
    juce::Rectangle<int> zoneMorceau, zoneResume, zoneTextePresets, zoneTempoPreset;

    Cycle cycle;
    bool survolClip = false;            // etape BE : un clip survole la fenetre (cadre orange)
    juce::String dernierMessageRetouche;
    Selecteur selecteur;
    ListeProgressions liste;

    // Les motifs (etape WB, retours 9 et 10 de Fx du 04/12) : pour chaque role, un curseur qui passe d'un motif au suivant du
    // plus simple au plus dense, et un menu qui les range par categories. Etape DG : le curseur est la barre de motif sur la
    // ligne de la voix, le menu la fleche a son bout.
    std::array<juce::Slider, compost_plugin::nbRoles> glisses; // indice = role
    std::vector<int> echelleMotifs, echellePatrons, echelleJeuxBasse; // position du curseur -> rang (du simple au dense)
    std::unique_ptr<juce::ParameterAttachment> attacheGlisseMotif, attacheGlissePatron, attacheGlisseBasse;
    std::array<std::unique_ptr<juce::ShapeButton>, compost_plugin::nbRoles> cadenasRoles; // etape CD (R4) : chef seulement
    juce::TextButton ajoutPartie; // etape CD (R5) : "±", ajouter ou supprimer une partie de la forme
    void completerMenuVoix (int role, juce::PopupMenu& menu);
    void completerMenuForme (juce::PopupMenu& menu);
    void choisirExtraVoix (int role, int id);
    void choisirExtraForme (int id);
    std::vector<PluginProcessor::Preset> sousPresetsVus; // ceux du dernier menu ouvert (id - idExtras - 1)
    // Etapes DG et EA : le preset de chaque voix (un preset de la banque pour elle seule) et, sous la partition, les reglages de
    // la voix choisie, sur deux lignes.
    std::array<BoutonMenu, compost_plugin::nbRoles> presetsVoix;
    struct Reglage { juce::Component* controle = nullptr; int largeur = 0; }; // 0 : sa largeur naturelle
    std::vector<Reglage> reglagesDeLigne (int role);
    std::vector<Reglage> reglagesDuBandeau (int role);
    void construireVoix();                                    // constructeur
    void placerVoix (int role, juce::Rectangle<int> ligne);   // la ligne d'une voix (coordonnees du Cycle)
    void placerBandeau (juce::Rectangle<int> zone);
    bool cotesDuBandeau();                                    // la valeur ecrite dans l'intitule d'un curseur a bouge
    juce::StringArray cotesVues;
    juce::String texteDe (const juce::Component*) const;      // l'intitule d'un controle, avec sa valeur sur une ligne
    PanneauFlottant bandeau;
    juce::Rectangle<int> zoneNomDuBandeau;
    // 0.12.0 (Fx, 31/12/2026 : « tous les réglages de chaque voix sur sa ligne ») : la vue Reglages, a la place des portees.
    struct Table final : public juce::Component
    {
        std::function<void (juce::Graphics&)> dessin;
        void paint (juce::Graphics& g) override { if (dessin) dessin (g); }
    } tableReglages;
    // Etape EC (retour de Fx : la vue Reglages « grossit l'interface ») : les voix gardent leur place d'une vue a l'autre ; a
    // la place du bandeau, ce que joue la voix choisie.
    struct Apercu final : public juce::Component, private juce::Timer
    {
        explicit Apercu (Cycle& x) : partition (x) { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics& g) override { partition.dessinerPortee (g, getLocalBounds()); }
        void visibilityChanged() override { if (isVisible()) startTimerHz (30); else stopTimer(); }

    private:
        void timerCallback() override
        {
            if (const auto e = partition.etatDePortee(); e != vu)
            {
                vu = e;
                repaint();
            }
        }
        Cycle& partition;
        std::array<double, 6> vu {};
    } apercu { cycle };
    Crans vueReglages; // Portees | Reglages
    static constexpr int nbColonnesTable = 13;
    std::array<juce::Component*, nbColonnesTable> colonnesDeVoix (int role);
    std::vector<std::pair<int, juce::Rectangle<int>>> cellulesVides; // la voix, la case sans reglage
    juce::String texteCourt (const juce::Component*) const;
    void placerTable();
    std::vector<int> rangsDeLaTable(); // la hauteur de chaque voix (-1 : absente) ; elle change, la table se replace
    std::vector<int> rangsVus;
    std::map<juce::Slider*, std::pair<juce::Slider::TextEntryBoxPosition, int>> zonesDeTexte; // rendues au retour des portees
    int roleDuBandeau = 0; // la voix dont il porte les reglages (son titre et eux changent ensemble)
public:
    BoutonMenu& presetDuRole (int role) noexcept { return presetsVoix[static_cast<size_t> (juce::jlimit (0, compost_plugin::nbRoles - 1, role))]; }
    void choisirPresetVoix (int role, int indice);
    std::vector<juce::Component*> controlesDeLigne (int role);   // tests : ses reglages principaux
    std::vector<juce::Component*> controlesDuBandeau (int role); // tests : les autres
    void montrerReglages (bool oui);
    juce::Component& tableDesReglages() noexcept { return tableReglages; } // tests
    juce::Component& bandeauDeLaVoix() noexcept { return bandeau; }
    void choisirVoix (int role);                              // la voix affichee (clic sur sa ligne)
private:
    juce::ComboBox accords;
    MenuSousPresets motif; // etape CD
    Crans sons, texture, sortie, chiffrage, critique, communes, communesBasse; // critique : etape AJ
    Crans duree; // etape AA : crans 1/2, 1, 2, 4 mesures (reglage reordonne, etat 10)
    Crans rythme; // etape AD : rythme harmonique (comme le style, un accord par case, accelere vers la cadence)
    Crans energie; // etape AE : energie de la partie jouee, dans la rangee de la forme (compact)
    juce::ComboBox tonalite, passage; // etape AI : tonalite et passage de la partie jouee, sur la ligne Tonique et Mode
    juce::String derniereTonalite;    // etape AI : le libelle affiche (ton de la partie), refait quand il change
    void releverTonalite();
    juce::Slider gateAccords { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight }; // etape Y
    // Etape AF (question 5 du 05/12, reponse b) : ornements d'accords, le type et la quantite, des Accords.
    juce::ComboBox ornementType;
    juce::Slider ornements { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    // Roles (etape N) : sur un pupitre, seuls ceux de son role (etape R).
    MenuSousPresets basseJeu, arpegeOrdre; // etape CD
    juce::ComboBox basseApproche, arpegeVitesse;
    std::unique_ptr<juce::ParameterAttachment> attacheBasseJeu; // etape YB : menu par familles (ordreDesJeuxBasse), id = rang + 1
    Crans arpegeOctaves, arpegeRedemarrage;
    juce::Slider arpegeGate { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    // Melodie (etape P).
    MenuSousPresets melodieDensite; // etape CD
    juce::ComboBox melodieAmbitus;
    Crans melodiePhrase; // etape AA : crans (longueur de la phrase en mesures)
    juce::Slider melodieOrnements { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    // Etape ZM (retour 15 de Fx du 04/12) : forme de la phrase, notes de passage, silences, notes liees, glide.
    juce::ComboBox melodieForme;
    juce::Slider melodiePassage { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Slider melodieSilences { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    Crans melodieLiees, melodieGlide;
    // Batterie (etape V) : une rangee sous celle de la melodie.
    MenuSousPresets batteriePatron; // etape CD
    std::unique_ptr<juce::ParameterAttachment> attachePatron; // menu par styles (ordreDesPatrons), id = rang + 1
    Crans batterieBasseKick, batterieRemplissage, batterieVitesse; // vitesse : etape YB
    // Etape AN : la nappe. Le motif (menu sous le curseur de la colonne), puis voix, ouverture et place en facade.
    MenuSousPresets nappeMotif; // etape CD
    Crans nappeVoix, nappeOuverture, nappePlace;
    // Etape AO : le contrechant. Le jeu (menu sous le curseur de la colonne), puis place et contraire en facade.
    MenuSousPresets contrechantJeu; // etape CD
    Crans contrechantPlace;
    juce::Slider contrechantContraire { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    // Etape CF : les FX. Le jeu (menu de la voix), puis montee et courbe en facade.
    MenuSousPresets fxJeu;
    Crans fxMontee, fxCourbe;
    // Etape DB : la suite des FX, quatre options a deux positions (Coupe / Allume), sur une seconde rangee du panneau de
    // la voix, toujours ouverte.
    Crans fxEcho, fxCoupure, fxDescente, fxBalayage;
    // Etape AG (question 6 b du 05/12) : swing, force des fantomes et ouverture du charley de la batterie ; le ternaire de
    // toute la piste (question 25 a) dans le bandeau superieur d'un chef.
    juce::Slider batterieSwing { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Slider batterieFantomes { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Slider batterieOuverture { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    Crans ternaire;
    // Etape AH : le groove de toute la piste (bandeau superieur d'un chef) ; les accents des accords et de la melodie.
    juce::ComboBox groove;
    // Etape BH : l'accordage (chef) et la sortie micro-tonale (chaque instance), dans les Preferences.
    juce::ComboBox accordage, microSortie;
    Crans accordsAccents, melodieAccents;
    // Etape AK (regles messages-*) : pour chaque role ton (basse, accords, arpege, melodie) : la courbe
    // du message de controle, son numero, le ducking sur la grosse caisse.
    std::array<juce::ComboBox, compost_plugin::rolesMessages> ccCourbe, ccNumero;
    std::array<juce::Slider, compost_plugin::rolesMessages> ccDucking;
    juce::ComboBox melodieBend; // etape AM : la molette de la melodie, dans son bandeau
    // Port MIDI virtuel (etape J) : "Coupe" (id 1) puis les ports du systeme (id 2...). Choisir un port allume le
    // reglage port_virtuel et garde le nom ; "Coupe" l'eteint (le nom reste).
    struct MenuPorts final : juce::ComboBox
    {
        std::function<void()> avantOuverture; // relit les ports du systeme juste avant d'ouvrir la liste
        void showPopup() override
        {
            if (avantOuverture)
                avantOuverture();
            juce::ComboBox::showPopup();
        }
    };
    MenuPorts port;
    // Etape BG (OSC vers VJ et lumiere) : une ligne des Preferences, "Coupe / Allume" et le bouton Essai ; l'adresse
    // "hote:port" dessous. Gardes dans l'etat de l'instance (osc_actif, osc_adresse), jamais dans un preset.
    struct LigneOsc final : juce::Component
    {
        juce::ComboBox marche;
        juce::TextButton essai;
        LigneOsc() { addAndMakeVisible (marche); addAndMakeVisible (essai); }
        void resized() override
        {
            auto r = getLocalBounds();
            essai.setBounds (r.removeFromRight (64));
            r.removeFromRight (8);
            marche.setBounds (r);
        }
    };
    LigneOsc ligneOsc;
    struct DoubleClicOsc final : juce::MouseListener // double-clic sur l'adresse : celle par defaut
    {
        std::function<void()> surDoubleClic;
        void mouseDoubleClick (const juce::MouseEvent&) override { if (surDoubleClic) surDoubleClic(); }
    };
    DoubleClicOsc doubleClicOsc;
    juce::TextEditor adresseOsc;
    void poserAdresseOsc();
public:
    void releverOsc(); // minuterie (et tests) : le menu, l'adresse et Essai suivent le processeur
    juce::ComboBox& menuOsc() noexcept { return ligneOsc.marche; }       // tests
    juce::Button& boutonEssaiOsc() noexcept { return ligneOsc.essai; }  // tests
    juce::TextEditor& champAdresseOsc() noexcept { return adresseOsc; } // tests
    bool ligneOscVisible() const noexcept // tests : la ligne et l'adresse ont une place dans le panneau
    {
        return ligneOsc.isVisible() && adresseOsc.isVisible() && ! ligneOsc.getBounds().isEmpty() && ! adresseOsc.getBounds().isEmpty()
               && ligneOsc.marche.getWidth() > 60;
    }
private:
    juce::StringArray portsVus, portsPresents;
    static constexpr int idSansPort = 1000; // allume (automation) sans port choisi
    void releverPorts (bool relire);
    std::unique_ptr<juce::ParameterAttachment> attacheMotif; // Motif : menu par groupes (ordreDesMotifs), id = rang + 1
    juce::Slider ecoute { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight }; // ex-"Temoin" (retour 14)
    BoutonClip clipBasse, clipAccords, clipArpege, clipMelodie, clipBatterie, clipNappe, clipContrechant, clipFx; // un fichier MIDI par role

    using AttacheMenu = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using AttacheCurseur = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<AttacheMenu>> attachesMenus;
    std::vector<std::unique_ptr<AttacheCurseur>> attachesCurseurs;

    // Libelles des controles (dessines dans paint).
    struct Libelle
    {
        juce::String texte;
        juce::Component* controle = nullptr;
        juce::Rectangle<int> zone;
    };
    std::vector<Libelle> libelles;
    juce::Rectangle<int> cadreListe, zoneTitrePupitre;
    juce::String etatCourt (bool ligneDuHaut) const; // bandeau superieur : lecture et BPM, puis pupitres vus ou chef suivi
    juce::String dernierEtat;
    int dernierMode = -1, dernierePartie = -1;
    juce::String derniereEmpreinte; // reglages qui changent ce que propose le selecteur

    juce::TooltipWindow tooltips { this, 600 };
    droz::ui::FenetreHote hote { *this }; // tient dans l'ecran, espace = lecture de Live

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
