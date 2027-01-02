// Habillage commun des plugins Droz. La regle ecrite est dans docs/HABILLAGE.md, la planche dans docs/habillage.png.
// Direction : la meme que le site drozrecordz.com. Fond presque noir, texte blanc casse, titres en Lexend Exa,
// texte en Hanken Grotesk, logo Droz, et l'orange du site comme seule couleur vive (valeurs, tete de lecture, etat actif).
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <DrozPolices.h>

#include <cmath>

// Habillage vegetal (Fx, 30/12/2026, Humus et Compost) : meme charte, couleurs de feuille et de terre. Un plugin l'active
// avec "habillage": "vegetal" dans son plugin.json (cmake/DrozPlugin.cmake pose alors cette definition). Sans elle, rien
// ne change. Une definition par plugin, jamais dans un fichier : tout le plugin doit voir la meme valeur.
// "habillage": "terre" (Fx, 31/12/2026, Compost) : les formes du vegetal, sur un brun de terre. Il pose les deux definitions.
#ifndef DROZ_UI_TERRE
 #define DROZ_UI_TERRE 0
#endif
#ifndef DROZ_UI_VEGETAL
 #define DROZ_UI_VEGETAL DROZ_UI_TERRE
#endif

namespace droz::ui
{
inline constexpr bool vegetal = DROZ_UI_VEGETAL != 0;
inline constexpr bool terre = DROZ_UI_TERRE != 0;
static_assert (vegetal || ! terre, "DROZ_UI_TERRE demande DROZ_UI_VEGETAL : passer par \"habillage\" dans plugin.json");

//==============================================================================
// Couleurs. Aucune autre couleur dans un plugin : si un besoin revient, il s'ajoute ici.
namespace colours
{
// Une couleur par habillage : base (site drozrecordz.com), vegetal, terre.
constexpr juce::uint32 selon (juce::uint32 base, juce::uint32 feuille, juce::uint32 sol) { return terre ? sol : vegetal ? feuille : base; }

inline const juce::Colour background { selon (0xff0e0f11, 0xff0c110d, 0xff0f0c09) }; // fond du site
inline const juce::Colour panel { selon (0xff22262b, 0xff151c15, 0xff1b150f) };      // cadres, menus, fond du visuel
inline const juce::Colour line { selon (0xff3a4047, 0xff33402f, 0xff5a4938) };       // filets, pistes, etat eteint
inline const juce::Colour text { selon (0xffeceff1, 0xffe9eee0, 0xfff0e8da) };       // texte du site
inline const juce::Colour dim { selon (0xff8e979f, 0xff95a28b, 0xffc4b6a2) };        // libelles, texte secondaire
inline const juce::Colour accent { 0xffff5b1f };     // orange du site : la seule couleur vive
inline const juce::Colour ok { 0xff9ccf63 };         // vert d'etat : "c'est en place" (installe, a jour). Un trait, un texte, jamais en fond

// Ce qui est regle et ce qui est choisi. Dans l'habillage de base c'est l'orange ; dans l'habillage vegetal l'orange ne
// reste que pour ce qui joue.
inline const juce::Colour valeur { selon (0xffff5b1f, 0xffa9bd94, 0xffcfb083) };    // arc d'un potard, course d'un curseur
inline const juce::Colour choix { selon (0xffff5b1f, 0xff3c5433, 0xff74542f) };     // fond d'un bouton choisi, d'une case cochee
inline const juce::Colour surChoix { selon (0xff0e0f11, 0xffe9eee0, 0xfff0e8da) };  // texte pose sur `choix`
// Le bord d'un bouton ou d'un menu. Dans la terre, un fil a peine visible : il les detache d'une image de sol.
inline const juce::Colour contour { terre ? juce::Colour (0xfff0e8da).withAlpha (0.16f) : line };

// La serie du live (24/12, Zomban : « ne met pas tout en orange, on a fait des changements de couleurs car c'etait
// necessaire »). Chaque couleur a un sens, le meme dans tous les plugins : docs/HABILLAGE.md.
inline const juce::Colour variation { 0xff3fc1d9 };   // cyan : ce qui varie, ornemente, ou vient d'ailleurs (valeur entendue)
inline const juce::Colour evolution { 0xffffa43a };   // ambre : ce qui change avec le temps (vie, evolution, arc)
inline const juce::Colour fill { 0xffb07cf2 };        // violet : fills et ruptures
inline const juce::Colour hauteur { 0xff9be7c4 };     // vert d'eau : hauteurs, pitch, courbes
inline const juce::Colour enregistre { 0xfff2262e };  // rouge : une prise s'enregistre, ou une erreur. Rien d'autre
inline const juce::Colour surAccent { 0xff111111 };   // texte ou dessin pose sur un fond de couleur vive

// Tirees des tableaux de Clara (30/12, Fx), la base de la charte : docs/HABILLAGE.md, « Les tableaux ».
inline const juce::Colour sable { 0xffd9b796 };       // sable : une voix ou une piste de plus, quand les 8 de track() sont prises
inline const juce::Colour papier { 0xffeceff1 };      // fond clair d'une partition ou d'un document, en option ; jamais la fenetre
inline const juce::Colour encre { 0xff0e0f11 };       // texte et traits poses sur papier
/** Une couleur de voix ou de piste, assombrie pour se lire sur papier. */
inline juce::Colour surPapier (juce::Colour c) { return c.darker (0.9f); }

/** Couleurs que l'on donne a une memoire (menu Couleur), dans le meme ordre partout. */
inline constexpr int nbCouleursMemoire = 8;
inline juce::Colour memoire (int i)
{
    static const juce::Colour c[nbCouleursMemoire] = {
        juce::Colour (0xfff2262e), juce::Colour (0xffff7a1a), juce::Colour (0xfff2c94c), juce::Colour (0xffb08560),
        juce::Colour (0xff62b57a), juce::Colour (0xff4fa3d9), juce::Colour (0xff8c93e0), juce::Colour (0xffb48cf2),
    };
    return c[((i % nbCouleursMemoire) + nbCouleursMemoire) % nbCouleursMemoire];
}

// Couleurs de pistes : seulement pour distinguer plusieurs courbes ou pistes superposees dans un meme visuel
// (ex. les 8 courbes de Courbes). Jamais en fond, jamais en decoration. La piste 1 est l'orange du site ;
// les autres sont de meme clarte, pour rester lisibles sur `panel` sans voler la vedette a l'orange.
inline constexpr int trackCount = 8;
inline juce::Colour track (int index)
{
    static const juce::Colour pistes[trackCount] = {
        juce::Colour (0xffff5b1f), // orange du site
        juce::Colour (0xff4fb8e8), // bleu ciel
        juce::Colour (0xff9ccf63), // vert
        juce::Colour (0xffe8c547), // jaune
        juce::Colour (0xffb48cf2), // violet
        juce::Colour (0xff45c9ad), // turquoise
        juce::Colour (0xfff27ba3), // rose
        juce::Colour (0xff9aa8f5), // lavande
    };
    return pistes[((index % trackCount) + trackCount) % trackCount];
}

/** Les huit roles d'un morceau, dans l'ordre de Compost (compost_plugin::partie...). Meme voix, meme couleur dans tous
    les plugins qui suivent Compost (Fx, 30/12/2026). Une pastille, un nom, un trait, des notes ; jamais en fond. */
enum class Role { basse, accords, arpege, melodie, batterie, nappe, contrechant, fx };
inline constexpr int nbRolesDroz = 8;
inline juce::Colour role (Role r)
{
    switch (r)
    {
        case Role::basse: return track (4);       // violet
        case Role::accords: return track (1);     // bleu ciel
        case Role::arpege: return track (5);      // turquoise
        case Role::melodie: return track (3);     // jaune
        case Role::batterie: return track (6);    // rose
        case Role::nappe: return track (2);       // vert
        case Role::contrechant: return sable;
        case Role::fx: return juce::Colour (0xffabb2b8); // gris clair
    }
    return text;
}
} // namespace colours

//==============================================================================
// Mesures, en pixels a l'echelle 1. Tout s'aligne sur une grille de 4.
namespace metrics
{
inline constexpr int header = 44;      // en-tete commun
inline constexpr int footer = 24;      // pied commun
inline constexpr int margin = 16;      // bord de la fenetre
inline constexpr int gap = 12;         // entre deux controles
inline constexpr int knobWidth = 84;   // un potard avec son libelle et sa valeur
inline constexpr int knobHeight = 108;
inline constexpr int row = 24;         // hauteur d'un bouton, d'un menu, d'un curseur horizontal
inline constexpr float stroke = 2.0f;  // epaisseur des arcs et des pistes
inline constexpr float corner = 3.0f;  // arrondi des cadres
} // namespace metrics

//==============================================================================
// Polices du site (SIL OFL, embarquees : meme rendu sur Windows, Mac et Linux).
inline juce::Typeface::Ptr titleTypeface()
{
    static const auto face = juce::Typeface::createSystemTypefaceFor (DrozPolices::LexendExaSemiBold_ttf,
                                                                      DrozPolices::LexendExaSemiBold_ttfSize);
    return face;
}

inline juce::Typeface::Ptr bodyTypeface()
{
    static const auto face = juce::Typeface::createSystemTypefaceFor (DrozPolices::HankenGroteskMedium_ttf,
                                                                      DrozPolices::HankenGroteskMedium_ttfSize);
    return face;
}

/** Lexend Exa, la police des titres du site. Titres et libelles courts, en capitales avec upper(). */
inline juce::Font caps (float size)
{
    return juce::Font (juce::FontOptions (titleTypeface()).withHeight (size)).withExtraKerningFactor (0.04f);
}

/** Hanken Grotesk, la police de texte du site. Valeurs, menus, textes. */
inline juce::Font body (float size)
{
    return juce::Font (juce::FontOptions (bodyTypeface()).withHeight (size));
}

/** Logo Droz (blanc sur transparent), a teinter avec la couleur voulue.
    Jamais d'image dans une variable statique : sous Windows elle garde Direct3D jusqu'au dechargement du plugin, et l'hote
    ne se ferme plus (docs/PIEGES.md, 2026-12-31). ImageCache evite deja de la redecoder a chaque dessin. */
inline juce::Image logo()
{
    return juce::ImageCache::getFromMemory (DrozPolices::drozlogo_png, DrozPolices::drozlogo_pngSize);
}

/** Majuscules, accents compris (toUpperCase de JUCE laisse "e accent grave" en minuscule selon le systeme). */
inline juce::String upper (const juce::String& text)
{
    juce::String out;
    for (auto c : text)
    {
        if ((c >= 0xE0 && c <= 0xFE && c != 0xF7) || (c >= 'a' && c <= 'z'))
            c -= 32;
        out += c;
    }
    return out;
}

/** Libelle d'un controle, d'un bouton ou d'un cadre : en capitales de titre, ou tel quel en police de texte dans
    l'habillage vegetal. `size` est la taille en capitales ; la police de texte prend 2,5 points de plus. */
inline juce::String libelle (const juce::String& t) { return vegetal ? t : upper (t); }
inline juce::Font policeLibelle (float size) { return vegetal ? body (size + 2.5f) : caps (size); }

/** Echelle d'une interface a ratio fixe dessinee a (baseWidth x baseHeight). Voir docs/PIEGES.md, "ratio fixe". */
inline float scaleFor (juce::Rectangle<int> bounds, int baseWidth, int baseHeight)
{
    return juce::jmin ((float) bounds.getWidth() / (float) baseWidth, (float) bounds.getHeight() / (float) baseHeight);
}

//==============================================================================
/** En-tete commun : logo Droz a gauche (souligne d'orange), nom du plugin au centre, version a droite.
    Renvoie la zone restante. Le nom se passe sans le prefixe "Droz ". */
inline juce::Rectangle<int> drawHeader (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& pluginName,
                                        const juce::String& version = {})
{
    auto header = area.removeFromTop (metrics::header);
    const auto filet = header.removeFromBottom (1);
    const auto inner = header.reduced (metrics::margin, 0);

    // Logo Droz a gauche, teinte en blanc casse.
    const auto image = logo();
    const int logoHeight = 12;
    const int logoWidth = image.isValid() ? juce::roundToInt ((float) logoHeight * (float) image.getWidth() / (float) image.getHeight()) : 0;
    g.setColour (colours::text);
    g.drawImage (image, inner.withWidth (logoWidth).withSizeKeepingCentre (logoWidth, logoHeight).toFloat(),
                 juce::RectanglePlacement::centred, true);

    g.setColour (colours::text);
    g.setFont (caps (15.0f));
    g.drawText (upper (pluginName), header, juce::Justification::centred);

    if (version.isNotEmpty())
    {
        g.setColour (colours::dim);
        g.setFont (body (11.0f));
        g.drawText ("v" + version, inner, juce::Justification::centredRight);
    }

    g.setColour (colours::line);
    g.fillRect (filet);
    g.setColour (colours::accent);
    g.fillRect (filet.withWidth (metrics::margin + logoWidth));
    return area;
}

/** Pied commun : un filet et une ligne de texte discrete (etat, aide, tempo). Renvoie la zone restante. */
inline juce::Rectangle<int> drawFooter (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& text)
{
    auto footer = area.removeFromBottom (metrics::footer);
    g.setColour (colours::line);
    g.fillRect (footer.removeFromTop (1));
    g.setColour (colours::dim);
    g.setFont (body (11.0f));
    g.drawText (text, footer.reduced (metrics::margin, 0), juce::Justification::centredLeft, true);
    return area;
}

/** Cadre de section : fond sombre, titre en capitales en haut a gauche. Renvoie l'interieur. */
inline juce::Rectangle<int> drawPanel (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title = {})
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (area.toFloat(), metrics::corner);
    auto inner = area.reduced (metrics::gap);
    if (title.isNotEmpty())
    {
        g.setColour (colours::dim);
        g.setFont (policeLibelle (9.0f));
        g.drawText (libelle (title), inner.removeFromTop (14), juce::Justification::centredLeft);
        inner.removeFromTop (4);
    }
    return inner;
}

//==============================================================================
/** Habillage de tous les controles JUCE. Un seul par editeur, pose avec setLookAndFeel apres avoir ajoute
    les controles (voir docs/PIEGES.md), retire dans le destructeur. */
/** Logo de connexion Droz (Boson) : deux orbites liees, comme deux anneaux d'une chaine, chacune avec sa planete.
    Allume (orange) quand le plugin est relie a Cosmogony, eteint (gris) sinon. */
inline void drawOrbitesLiees (juce::Graphics& g, juce::Rectangle<float> zone, bool allume)
{
    const auto c = zone.getCentre();
    const float r = juce::jmin (zone.getWidth() * 0.5f, zone.getHeight() * 0.9f);
    const float a = r * 0.50f, b = r * 0.30f, d = r * 0.30f; // demi-axes, ecart des centres
    const float inclinaison = -0.30f;
    const auto teinte = allume ? colours::accent : colours::line.brighter (0.35f);
    const juce::PathStrokeType trait (juce::jmax (1.2f, r * 0.08f));
    const auto tourne = juce::AffineTransform::rotation (inclinaison, c.x, c.y);
    auto orbite = [&] (float cx)
    {
        juce::Path p;
        p.addEllipse (cx - a, c.y - b, 2 * a, 2 * b);
        p.applyTransform (tourne);
        return p;
    };
    const auto gauche = orbite (c.x - d), droite = orbite (c.x + d);
    g.setColour (teinte);
    g.strokePath (droite, trait);
    g.strokePath (gauche, trait);
    {
        // maillons : la droite repasse devant la gauche sur le croisement du bas
        juce::Graphics::ScopedSaveState s (g);
        juce::Path bas;
        bas.addRectangle (c.x - d, c.y, 2 * d, b * 1.6f);
        bas.applyTransform (tourne);
        g.reduceClipRegion (bas);
        g.strokePath (droite, trait);
    }
    // une planete sur chaque orbite
    const float pr = juce::jmax (1.5f, r * 0.10f);
    auto planete = [&] (float cx, float angle)
    {
        juce::Point<float> q (cx + a * std::cos (angle), c.y + b * std::sin (angle));
        q.applyTransform (tourne);
        g.fillEllipse (q.x - pr, q.y - pr, 2 * pr, 2 * pr);
    };
    g.setColour (allume ? colours::text : colours::dim);
    planete (c.x - d, 3.9f);
    planete (c.x + d, 0.8f);
}

/** Le voyant Boson : orbites liees + libelle facultatif ; le proprietaire dit s'il est relie (setRelie). */
class VoyantBoson : public juce::Component, public juce::SettableTooltipClient
{
public:
    void setRelie (bool oui, const juce::String& detail = {})
    {
        if (oui == relie && detail == texte)
            return;
        relie = oui;
        texte = detail;
        setTooltip (relie ? juce::String::fromUTF8 ("Relié à Cosmogony") + (texte.isNotEmpty() ? " : " + texte : juce::String())
                          : juce::String::fromUTF8 ("Pas de Cosmogony : ce plugin joue seul."));
        repaint();
    }
    bool estRelie() const noexcept { return relie; }
    void paint (juce::Graphics& g) override
    {
        auto z = getLocalBounds().toFloat();
        drawOrbitesLiees (g, z.removeFromLeft (z.getHeight() * 1.6f), relie);
    }

private:
    bool relie = false;
    juce::String texte;
};

/** Le point lumineux (24/12, choix de Zomban) : la poignee des curseurs et des pads XY. */
inline void dessinerPoint (juce::Graphics& g, juce::Point<float> centre, juce::Colour couleur, float alpha = 1.0f, bool vif = false, float diametre = 12.0f)
{
    const float halo = diametre * (vif ? 1.65f : 1.35f);
    g.setColour (couleur.withMultipliedAlpha ((vif ? 0.35f : 0.25f) * alpha));
    g.fillEllipse (juce::Rectangle<float> (halo, halo).withCentre (centre));
    g.setColour (couleur.withMultipliedAlpha (alpha));
    g.fillEllipse (juce::Rectangle<float> (diametre, diametre).withCentre (centre));
}

/** Piste arrondie, valeur dans la couleur du reglage, point lumineux. position : 0..1 (vertical : 0 en bas). */
inline void dessinerCurseur (juce::Graphics& g, juce::Rectangle<float> zone, float position, juce::Colour couleur, bool actif = true, bool vif = false,
                             bool vertical = false)
{
    const float a = actif ? 1.0f : 0.35f, p = juce::jlimit (0.0f, 1.0f, position);
    constexpr float e = 4.0f, marge = 8.0f; // la marge laisse la place du halo aux deux bouts
    const auto r = vertical ? zone.reduced (0.0f, marge) : zone.reduced (marge, 0.0f);
    const float x = vertical ? r.getCentreX() : r.getX() + p * r.getWidth();
    const float y = vertical ? r.getBottom() - p * r.getHeight() : r.getCentreY();
    const auto piste = vertical ? r.withSizeKeepingCentre (e, r.getHeight()) : r.withSizeKeepingCentre (r.getWidth(), e);
    g.setColour (colours::line.withMultipliedAlpha (a));
    g.fillRoundedRectangle (piste, e * 0.5f);
    g.setColour (couleur.withMultipliedAlpha (a));
    g.fillRoundedRectangle (vertical ? piste.withTop (y) : piste.withRight (x), e * 0.5f);
    dessinerPoint (g, { x, y }, couleur, a, vif);
}

/** La couleur d'un juce::Slider dessine en style « point ». Sans elle : LookAndFeel::couleurCurseurs. */
inline void colorerCurseur (juce::Slider& s, juce::Colour c)
{
    s.getProperties().set ("drozCouleur", (int) c.getARGB());
    s.repaint();
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    /** 24/12 : la serie du live (Cosmogony, Drum Sequencer, Orbiter, Biocycles, Oreille et les suivants) met des points
        lumineux sur tous ses curseurs. Les autres plugins gardent le trait blanc tant qu'ils ne l'allument pas. */
    bool curseursPoint = false;
    juce::Colour couleurCurseurs { colours::valeur };
    /** 02/01/2027 : potard avec un corps, des graduations et un arc lumineux, d'apres le CCB Rack (demande de Zomban pour la
        Drum Machine). Les autres plugins gardent l'arc et le trait blanc tant qu'ils ne l'allument pas. */
    bool potardsCorps = false;

    LookAndFeel()
    {
        using namespace juce;
        setColour (ResizableWindow::backgroundColourId, colours::background);
        setColour (Label::textColourId, colours::text);
        setColour (Slider::textBoxTextColourId, colours::text);
        setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
        setColour (Slider::textBoxHighlightColourId, colours::line);
        setColour (TextEditor::backgroundColourId, colours::panel);
        setColour (TextEditor::textColourId, colours::text);
        setColour (TextEditor::highlightColourId, colours::line);
        setColour (TextEditor::highlightedTextColourId, colours::text);
        setColour (TextEditor::outlineColourId, colours::line);
        setColour (TextEditor::focusedOutlineColourId, colours::dim);
        setColour (CaretComponent::caretColourId, colours::accent);
        setColour (TextButton::textColourOffId, colours::text);
        setColour (TextButton::textColourOnId, colours::surChoix);
        setColour (ToggleButton::textColourId, colours::text);
        setColour (ComboBox::textColourId, colours::text);
        setColour (ComboBox::backgroundColourId, colours::panel);
        setColour (ComboBox::outlineColourId, colours::line);
        setColour (ComboBox::arrowColourId, colours::dim);
        setColour (PopupMenu::backgroundColourId, colours::panel);
        setColour (PopupMenu::textColourId, colours::text);
        setColour (PopupMenu::highlightedBackgroundColourId, colours::line);
        setColour (PopupMenu::highlightedTextColourId, colours::text);
        setColour (TooltipWindow::backgroundColourId, colours::panel);
        setColour (TooltipWindow::textColourId, colours::text);
        setColour (TooltipWindow::outlineColourId, colours::line);
        setColour (ScrollBar::thumbColourId, colours::line);
    }

    /** Trait lumineux : deux passes larges et transparentes sous le trait net. */
    static void tracerLueur (juce::Graphics& g, const juce::Path& p, juce::Colour c, float largeur, float lueur)
    {
        const auto trait = [&] (juce::Colour teinte, float l) {
            g.setColour (teinte);
            g.strokePath (p, juce::PathStrokeType (l, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        if (lueur > 0.0f)
        {
            trait (c.withMultipliedAlpha (0.07f * lueur), largeur + 8.0f);
            trait (c.withMultipliedAlpha (0.14f * lueur), largeur + 4.0f);
        }
        trait (c, largeur);
    }

    /** Le potard de potardsCorps. En dessous de 44 points, sans graduations : le corps garde la place. */
    static void dessinerPotardCorps (juce::Graphics& g, juce::Rectangle<float> zone, float position, float startAngle, float endAngle, juce::Slider& slider)
    {
        const float cote = juce::jmin (zone.getWidth(), zone.getHeight());
        const bool petit = cote < 44.0f;
        const auto c = zone.getCentre();
        const float r = juce::jmax (4.0f, cote * 0.5f - (petit ? 3.0f : 4.0f)); // la marge laisse la place de la lueur
        const float rArc = petit ? r - 1.0f : r - 6.0f, rCorps = rArc - (petit ? 3.5f : juce::jmax (4.5f, rArc * 0.2f));
        position = std::isfinite (position) ? juce::jlimit (0.0f, 1.0f, position) : 0.0f; // meme garde que drawRotarySlider
        const float angle = startAngle + position * (endAngle - startAngle);
        const bool actif = slider.isEnabled() && slider.isMouseOverOrDragging();
        const float alpha = slider.isEnabled() ? 1.0f : 0.35f;
        const auto teinte = colours::valeur.withMultipliedAlpha (alpha);

        g.setColour (colours::line.withMultipliedAlpha (alpha));
        if (! petit)
            for (int i = 0; i <= 10; ++i)
            {
                const float a = startAngle + (endAngle - startAngle) * 0.1f * (float) i;
                g.drawLine ({ c.getPointOnCircumference (r - 2.5f, a), c.getPointOnCircumference (r, a) }, i % 5 == 0 ? 1.5f : 1.0f);
            }
        const float l = petit ? 2.0f : 3.0f;
        juce::Path piste;
        piste.addCentredArc (c.x, c.y, rArc, rArc, 0.0f, startAngle, endAngle, true);
        g.strokePath (piste, juce::PathStrokeType (l, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Une course symetrique (-50 a +50) part du centre sans qu'on ait a le dire.
        const bool milieu = slider.getProperties().contains ("drozMilieu") || (slider.getMinimum() < 0.0 && juce::approximatelyEqual (slider.getMinimum(), -slider.getMaximum()));
        const float depart = milieu ? 0.5f * (startAngle + endAngle) : startAngle;
        if (std::abs (angle - depart) > 0.01f)
        {
            juce::Path valeur;
            valeur.addCentredArc (c.x, c.y, rArc, rArc, 0.0f, juce::jmin (depart, angle), juce::jmax (depart, angle), true);
            tracerLueur (g, valeur, teinte, l, (actif ? 1.6f : 0.8f) * (petit ? 0.6f : 1.0f));
        }

        if (rCorps < 2.0f)
            return;
        const auto corps = juce::Rectangle<float> (2.0f * rCorps, 2.0f * rCorps).withCentre (c);
        g.setGradientFill (juce::ColourGradient (colours::panel.brighter (0.14f), c.x, c.y - rCorps, colours::background.darker (0.35f), c.x, c.y + rCorps, false));
        g.fillEllipse (corps);
        g.setColour (actif ? teinte.withMultipliedAlpha (0.6f) : colours::line.withMultipliedAlpha (alpha));
        g.drawEllipse (corps, 1.0f);

        juce::Path aiguille;
        aiguille.startNewSubPath (c.getPointOnCircumference (rCorps * 0.25f, angle));
        aiguille.lineTo (c.getPointOnCircumference (rCorps * 0.9f, angle));
        tracerLueur (g, aiguille, actif ? teinte : colours::text.withMultipliedAlpha (alpha), petit ? 1.5f : 2.0f, actif && ! petit ? 1.0f : 0.0f);
    }

    //==========================================================================
    // Potard : arc fin, valeur en orange, repere blanc.
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float position, float startAngle, float endAngle, juce::Slider& slider) override
    {
        // Terre : une rangee de macros tient en 36 points, un petit potard prend alors toute sa place.
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (terre && juce::jmin (width, height) < 48 ? 2.0f : 8.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        if (potardsCorps)
        {
            dessinerPotardCorps (g, juce::Rectangle<int> (x, y, width, height).toFloat(), position, startAngle, endAngle, slider);
            return;
        }
        // JUCE ne borne pas la position : infinie, addCentredArc ajoute des points sans fin et l'hote tombe (docs/PIEGES.md).
        position = std::isfinite (position) ? juce::jlimit (0.0f, 1.0f, position) : 0.0f;
        const float angle = startAngle + position * (endAngle - startAngle);
        const juce::PathStrokeType stroke (vegetal ? 3.0f : metrics::stroke, juce::PathStrokeType::curved,
                                           vegetal ? juce::PathStrokeType::butt : juce::PathStrokeType::rounded);
        const float alpha = slider.isEnabled() ? 1.0f : 0.35f;

        juce::Path track;
        track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour (colours::line);
        g.strokePath (track, stroke);

        juce::Path value;
        // « drozMilieu » : un reglage qui part du centre (filtre, panoramique) ne montre que ce qui s'en ecarte.
        const float depart = slider.getProperties().contains ("drozMilieu") ? 0.5f * (startAngle + endAngle) : startAngle;
        value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, depart, angle, true);
        g.setColour (colours::valeur.withMultipliedAlpha (alpha));
        g.strokePath (value, stroke);

        // Repere : un trait fin du centre vers l'arc.
        const juce::Point<float> tip (centre.x + (radius - 6.0f) * std::sin (angle), centre.y - (radius - 6.0f) * std::cos (angle));
        const juce::Point<float> base (centre.x + radius * 0.45f * std::sin (angle), centre.y - radius * 0.45f * std::cos (angle));
        g.setColour (colours::text.withMultipliedAlpha (alpha));
        g.drawLine ({ base, tip }, metrics::stroke);
    }

    // Curseur droit : piste fine, valeur en orange, poignee = un trait blanc.
    /** droz::ui::Curseur dit par « drozGauche » la place de son dessin : sa course commence apres, avec la marge du halo. */
    juce::Slider::SliderLayout getSliderLayout (juce::Slider& s) override
    {
        const auto& props = s.getProperties();
        if (! props.contains ("drozGauche"))
            return LookAndFeel_V4::getSliderLayout (s);
        juce::Slider::SliderLayout l;
        l.sliderBounds = s.getLocalBounds().withTrimmedLeft ((int) props["drozGauche"]).reduced (8, 0);
        return l;
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float minSliderPos,
                           float maxSliderPos, juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        const bool horizontal = style == juce::Slider::LinearHorizontal;
        if (! horizontal && style != juce::Slider::LinearVertical)
        {
            juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
            return;
        }

        if (curseursPoint)
        {
            const auto& props = slider.getProperties();
            const auto c = props.contains ("drozCouleur") ? juce::Colour ((juce::uint32) (int) props["drozCouleur"]) : couleurCurseurs;
            const float pos = (float) slider.valueToProportionOfLength (slider.getValue());
            // la piste occupe la course du curseur, avec la marge du halo : le point reste sous la souris
            const auto zone = juce::Rectangle<int> (x, y, width, height).toFloat().expanded (horizontal ? 8.0f : 0.0f, horizontal ? 0.0f : 8.0f);
            dessinerCurseur (g, zone, pos, c, slider.isEnabled(), slider.isMouseOverOrDragging(), ! horizontal);
            return;
        }

        const float alpha = slider.isEnabled() ? 1.0f : 0.35f;
        const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
        const float half = metrics::stroke * 0.5f;
        g.setColour (colours::line);
        if (horizontal)
        {
            const float cy = area.getCentreY();
            g.fillRect (juce::Rectangle<float> (area.getX(), cy - half, area.getWidth(), metrics::stroke));
            g.setColour (colours::valeur.withMultipliedAlpha (alpha));
            g.fillRect (juce::Rectangle<float> (area.getX(), cy - half, sliderPos - area.getX(), metrics::stroke));
            g.setColour (colours::text.withMultipliedAlpha (alpha));
            g.fillRect (juce::Rectangle<float> (sliderPos - half, cy - 7.0f, metrics::stroke, 14.0f));
        }
        else
        {
            const float cx = area.getCentreX();
            g.fillRect (juce::Rectangle<float> (cx - half, area.getY(), metrics::stroke, area.getHeight()));
            g.setColour (colours::valeur.withMultipliedAlpha (alpha));
            g.fillRect (juce::Rectangle<float> (cx - half, sliderPos, metrics::stroke, area.getBottom() - sliderPos));
            g.setColour (colours::text.withMultipliedAlpha (alpha));
            g.fillRect (juce::Rectangle<float> (cx - 7.0f, sliderPos - half, 14.0f, metrics::stroke));
        }
    }

    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        auto* box = juce::LookAndFeel_V4::createSliderTextBox (slider);
        box->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        box->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        return box;
    }

    //==========================================================================
    // Bouton : cadre fin. Allume ou enfonce : plein orange, texte sombre.
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool highlighted, bool down) override
    {
        const auto area = button.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = button.getToggleState() || down;
        const float alpha = button.isEnabled() ? 1.0f : 0.35f;
        if (on)
        {
            g.setColour (colours::choix.withMultipliedAlpha (alpha));
            g.fillRoundedRectangle (area, metrics::corner);
            return;
        }
        // Sans contour, l'eteint se detache du cadre par un fond un peu plus clair que `panel`.
        const auto eteint = vegetal ? colours::panel.interpolatedWith (colours::line, terre ? 0.08f : 0.35f) : colours::panel;
        g.setColour (highlighted ? colours::line : eteint);
        g.fillRoundedRectangle (area, metrics::corner);
        if constexpr (vegetal && ! terre)
            return; // a plat, sans contour
        g.setColour ((highlighted ? colours::dim : colours::contour).withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (area, metrics::corner, 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return policeLibelle (10.0f); }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool down) override
    {
        const bool on = button.getToggleState() || down;
        g.setFont (policeLibelle (10.0f));
        g.setColour ((on ? colours::surChoix : vegetal ? colours::dim : colours::text).withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.35f));
        g.drawText (libelle (button.getButtonText()), button.getLocalBounds().reduced (6, 0), juce::Justification::centred, true);
    }

    // Case : un carre. Allumee : plein orange.
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool) override
    {
        const float alpha = button.isEnabled() ? 1.0f : 0.35f;
        auto area = button.getLocalBounds();
        const auto box = area.removeFromLeft (14).withSizeKeepingCentre (14, 14).toFloat().reduced (0.5f);
        if (button.getToggleState())
        {
            g.setColour (colours::choix.withMultipliedAlpha (alpha));
            g.fillRoundedRectangle (box, 2.0f);
        }
        else
        {
            g.setColour ((highlighted ? colours::dim : colours::line).withMultipliedAlpha (alpha));
            g.drawRoundedRectangle (box, 2.0f, 1.5f);
        }
        g.setColour (colours::text.withMultipliedAlpha (alpha));
        g.setFont (body (13.0f));
        g.drawText (button.getButtonText(), area.withTrimmedLeft (8), juce::Justification::centredLeft, true);
    }

    //==========================================================================
    // Menu deroulant : cadre sombre, chevron fin.
    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto area = juce::Rectangle<int> (width, height).toFloat().reduced (0.5f);
        g.setColour (colours::panel);
        g.fillRoundedRectangle (area, metrics::corner);
        g.setColour (box.hasKeyboardFocus (true) || box.isPopupActive() ? colours::dim : colours::contour);
        g.drawRoundedRectangle (area, metrics::corner, 1.0f);

        const float cx = (float) width - 14.0f, cy = (float) height * 0.5f;
        juce::Path chevron;
        chevron.startNewSubPath (cx - 4.0f, cy - 2.0f);
        chevron.lineTo (cx, cy + 2.0f);
        chevron.lineTo (cx + 4.0f, cy - 2.0f);
        g.setColour (colours::dim.withMultipliedAlpha (box.isEnabled() ? 1.0f : 0.35f));
        g.strokePath (chevron, juce::PathStrokeType (1.5f));
    }

    // Coin de redimensionnement : trois traits discrets au lieu du blanc de JUCE.
    void drawCornerResizer (juce::Graphics& g, int w, int h, bool over, bool dragging) override
    {
        g.setColour (over || dragging ? colours::dim : colours::line);
        for (int i = 1; i <= 3; ++i)
        {
            const float d = (float) i * 4.0f;
            g.drawLine ((float) w - d, (float) h - 1.0f, (float) w - 1.0f, (float) h - d, 1.0f);
        }
    }

    // Info-bulle : police du site, texte a gauche, largeur limitee pour les textes longs.
    juce::TextLayout bulle (const juce::String& text) const
    {
        juce::AttributedString a;
        a.setJustification (juce::Justification::topLeft);
        a.append (text, body (13.0f), colours::text);
        juce::TextLayout t;
        t.createLayoutWithBalancedLineLengths (a, 360.0f);
        return t;
    }

    juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> pos, juce::Rectangle<int> parent) override
    {
        const auto t = bulle (text);
        const int w = (int) (t.getWidth() + 2 * metrics::gap), h = (int) (t.getHeight() + metrics::gap + 4);
        return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 24,
                                     pos.y > parent.getCentreY() ? pos.y - (h + 6) : pos.y + 6, w, h)
            .constrainedWithin (parent);
    }

    void drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height) override
    {
        const auto area = juce::Rectangle<int> (width, height).toFloat();
        g.setColour (colours::panel);
        g.fillRoundedRectangle (area, metrics::corner);
        g.setColour (colours::line);
        g.drawRoundedRectangle (area.reduced (0.5f), metrics::corner, 1.0f);
        bulle (text).draw (g, area.reduced ((float) metrics::gap, (float) metrics::gap * 0.5f + 2.0f));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return body (13.0f); }
    juce::Font getPopupMenuFont() override { return body (13.0f); }
    juce::Font getLabelFont (juce::Label&) override { return body (13.0f); }
};

//==============================================================================
/** Potard complet : libelle en capitales au-dessus, valeur dessous, info-bulle. A relier au parametre avec un
    SliderAttachment sur `slider` (c'est lui qui regle le double-clic = valeur par defaut).
    Taille conseillee : metrics::knobWidth x metrics::knobHeight. */
class Knob : public juce::Component
{
public:
    Knob (const juce::String& labelText, const juce::String& tooltip, const juce::String& suffix = {})
        : label (libelle (labelText))
    {
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, metrics::knobWidth, 18);
        slider.setTextValueSuffix (suffix);
        slider.setTooltip (tooltip);
        addAndMakeVisible (slider);
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (colours::dim);
        g.setFont (policeLibelle (9.0f));
        g.drawText (label, getLocalBounds().removeFromTop (14), juce::Justification::centred, true);
    }

    void resized() override { slider.setBounds (getLocalBounds().withTrimmedTop (14)); }

    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };

private:
    juce::String label;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
};

//==============================================================================
/** Base du visuel anime d'un plugin : cadre sombre, 30 images par seconde, a l'arret quand il est cache.
    Le plugin derive et dessine dans draw(). Regles : traits fins, blanc et gris pour la matiere, orange
    pour ce qui bouge ou joue (tete de lecture, crete). Aucune lecture bloquante : valeurs par std::atomic. */
class Visual : public juce::Component, private juce::Timer
{
public:
    Visual() { setOpaque (false); }

    /** area : interieur du cadre. seconds : temps ecoule depuis l'affichage (0 a la capture). */
    virtual void draw (juce::Graphics& g, juce::Rectangle<float> area, double seconds) = 0;

    void paint (juce::Graphics& g) override
    {
        g.setColour (colours::panel);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), metrics::corner);
        juce::Graphics::ScopedSaveState state (g);
        const auto inner = getLocalBounds().reduced (1);
        g.reduceClipRegion (inner);
        draw (g, inner.toFloat(), seconds);
    }

    void visibilityChanged() override { updateTimer(); }
    void parentHierarchyChanged() override { updateTimer(); }

private:
    void updateTimer()
    {
        if (isShowing())
            startTimerHz (30);
        else
            stopTimer();
    }

    void timerCallback() override
    {
        seconds += 1.0 / 30.0;
        repaint();
    }

    double seconds = 0.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Visual)
};
} // namespace droz::ui
