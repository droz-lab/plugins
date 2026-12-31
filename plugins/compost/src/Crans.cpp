// Interface de Compost : le curseur a crans (decoupe de PluginEditor.cpp, etape AA).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

//==============================================================================
Crans::Crans()
{
    curseur.setSliderSnapsToMousePosition (true);
    addAndMakeVisible (curseur);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Crans::resized()
{
    curseur.setVisible (! compact && ! enListe);
    curseur.setBounds (compact || enListe ? getLocalBounds() : getLocalBounds().removeFromTop (hauteurCurseur));
}

juce::Rectangle<float> Crans::zoneOption (int i) const
{
    auto zone = getLocalBounds().toFloat();
    if (libelleCompact.isNotEmpty())
        zone.removeFromLeft (juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), libelleCompact) + 8.0f);
    // Etape DG : chaque case a la largeur de son texte, plus la meme marge (egales avant : « Quatre sons » touchait les bords).
    const auto police = droz::ui::body (14.0f);
    const int n = juce::jmax (1, options.size());
    float textes = 0.0f, avant = 0.0f, ici = 0.0f;
    for (int k = 0; k < options.size(); ++k)
    {
        const float l = juce::GlyphArrangement::getStringWidth (police, options[k]);
        textes += l;
        avant += k < i ? l : 0.0f;
        ici = k == i ? l : ici;
    }
    const float marge = (zone.getWidth() - textes) / static_cast<float> (n);
    return { zone.getX() + avant + marge * static_cast<float> (i), zone.getY(), ici + marge, zone.getHeight() };
}

int Crans::largeurCompacte() const
{
    const auto police = droz::ui::body (14.0f);
    float l = libelleCompact.isNotEmpty() ? juce::GlyphArrangement::getStringWidth (police, libelleCompact) + 8.0f : 0.0f;
    for (const auto& o : options)
        l += juce::GlyphArrangement::getStringWidth (police, o) + 14.0f; // 7 points de chaque cote (5 avant l'etape DG)
    return static_cast<int> (std::ceil (l)) + 2;
}

float Crans::xOption (int i) const
{
    if (compact)
        return zoneOption (i).getCentreX();
    return static_cast<float> (curseur.getX()) + static_cast<float> (curseur.getPositionOfValue (curseur.getMinimum() + i));
}

void Crans::paint (juce::Graphics& g)
{
    const int n = options.size();
    if (n == 0)
        return;
    const float alpha = isEnabled() ? 1.0f : 0.35f;
    if (enListe)
    {
        // Etape DG : comme un menu de droz::ui (fond de cadre, filet, fleche), l'option courante a gauche.
        auto zone = getLocalBounds();
        g.setColour (c::panel);
        g.fillRoundedRectangle (zone.toFloat().reduced (0.5f), m::corner);
        g.setColour (isMouseOver() && isEnabled() ? c::dim : c::contour);
        g.drawRoundedRectangle (zone.toFloat().reduced (0.5f), m::corner, 1.0f);
        const auto fleche = zone.removeFromRight (18).toFloat().withSizeKeepingCentre (8.0f, 4.0f);
        juce::Path p;
        p.startNewSubPath (fleche.getX(), fleche.getY());
        p.lineTo (fleche.getCentreX(), fleche.getBottom());
        p.lineTo (fleche.getRight(), fleche.getY());
        g.setColour (c::dim.withMultipliedAlpha (alpha));
        g.strokePath (p, juce::PathStrokeType (1.5f));
        g.setColour (c::text.withMultipliedAlpha (alpha));
        g.setFont (droz::ui::body (13.0f));
        g.drawText (nomOption (choisie()), zone.withTrimmedLeft (7), juce::Justification::centredLeft, true);
        return;
    }
    if (compact)
    {
        // Une rangee d'options (les crans eux-memes) ; le libelle devant, en gris.
        const auto police = droz::ui::body (14.0f);
        g.setFont (police);
        if (libelleCompact.isNotEmpty())
        {
            g.setColour (c::dim.withMultipliedAlpha (alpha));
            g.drawText (libelleCompact, getLocalBounds().toFloat().withWidth (juce::GlyphArrangement::getStringWidth (police, libelleCompact) + 4.0f),
                        juce::Justification::centredLeft, false);
        }
        const int courante = sansChoix ? -1 : choisie();
        // Etape BA1 (rendu de Chef | Pupitre de la maquette, PALIER-5.md 8) : des cases jointives dans un cadre fin ; la
        // case choisie sur fond de filet, texte clair, souligne d'orange ; les autres sur le fond, texte gris.
        const auto tout = zoneOption (0).getUnion (zoneOption (n - 1));
        for (int i = 0; i < n; ++i)
        {
            const auto z = zoneOption (i);
            if (i == courante)
            {
                g.setColour (c::choix.withMultipliedAlpha (alpha)); // habillage vegetal : a plat, l'orange reste a ce qui joue
                g.fillRoundedRectangle (z, 3.0f);
            }
            else if (i > 0 && i - 1 != courante)
            {
                g.setColour (c::line.withMultipliedAlpha (alpha));
                g.fillRect (juce::Rectangle<float> (z.getX(), z.getY(), 1.0f, z.getHeight()));
            }
            g.setColour ((i == courante ? c::surChoix : relief ? c::text : c::dim).withMultipliedAlpha (alpha));
            g.drawText (options[i], z, juce::Justification::centred, false);
        }
        g.setColour ((relief ? c::text.withAlpha (0.75f) : c::contour).withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (tout.reduced (0.5f), 3.0f, 1.0f);
        return;
    }
    // Un petit trait a chaque cran, de part et d'autre de la piste (le curseur la dessine par-dessus).
    const float cy = static_cast<float> (curseur.getY()) + static_cast<float> (curseur.getHeight()) * 0.5f;
    g.setColour (c::line.withMultipliedAlpha (alpha));
    for (int i = 0; i < n; ++i)
        g.fillRect (juce::Rectangle<float> (xOption (i) - 1.0f, cy - 5.0f, 2.0f, 10.0f));

    // Les options sous le curseur, la courante en clair ; aucune ne deborde du composant.
    const auto police = droz::ui::body (14.0f);
    g.setFont (police);
    const int courante = choisie();
    for (int i = 0; i < n; ++i)
    {
        const float l = juce::GlyphArrangement::getStringWidth (police, options[i]) + 4.0f;
        const float x = juce::jlimit (0.0f, juce::jmax (0.0f, static_cast<float> (getWidth()) - l), xOption (i) - l * 0.5f);
        g.setColour ((i == courante ? c::text : c::dim).withMultipliedAlpha (alpha));
        g.drawText (options[i], juce::Rectangle<float> (x, static_cast<float> (hauteurCurseur), l, static_cast<float> (hauteurOptions)),
                    juce::Justification::centred, false);
    }
}

void Crans::mouseUp (const juce::MouseEvent& e)
{
    // Un clic sur une option la choisit. Un geste complet pour l'hote et les macros (etape XM : l'attache seule n'en fait
    // pas, le clic passait pour une automation).
    if (! isEnabled() || options.isEmpty() || e.mouseWasDraggedSinceMouseDown())
        return;
    if (enListe)
    {
        juce::PopupMenu menu;
        menu.setLookAndFeel (&getLookAndFeel());
        for (int i = 0; i < options.size(); ++i)
            menu.addItem (i + 1, nomOption (i), true, i == choisie());
        if (curseur.isDoubleClickReturnEnabled()) // le double-clic, ici, ouvre et ferme le menu : le defaut y a sa ligne
        {
            menu.addSeparator();
            menu.addItem (idDefaut, utf8 ("Défaut : ") + nomOption (defaut()));
        }
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                            [garde = juce::Component::SafePointer<Crans> (this)] (int id)
                            {
                                if (garde != nullptr && id > 0)
                                    garde->choisir (id == idDefaut ? garde->defaut() : id - 1);
                            });
        return;
    }
    int meilleure = 0;
    for (int i = 1; i < options.size(); ++i)
        if (compact ? e.position.x >= zoneOption (i).getX() : std::abs (xOption (i) - e.position.x) < std::abs (xOption (meilleure) - e.position.x))
            meilleure = i;
    choisir (meilleure);
}

void Crans::choisir (int i)
{
    {
        const juce::Slider::ScopedDragNotification geste (curseur);
        curseur.setValue (curseur.getMinimum() + i, juce::sendNotificationSync);
    }
    if (surChoix)
        surChoix();
    repaint();
}

int Crans::defaut() const { return juce::roundToInt (curseur.getDoubleClickReturnValue() - curseur.getMinimum()); }

juce::String Crans::nomOption (int i) const
{
    const auto nom = options[i];
    return nom.isNotEmpty() ? nom : juce::String (juce::roundToInt (curseur.getMinimum()) + i);
}

void Crans::mouseDoubleClick (const juce::MouseEvent&)
{
    // Etape BA1 (relecture) : en cases, le curseur est cache et ne recoit plus le double-clic ; la regle "double-clic =
    // valeur par defaut" passe par ici (la valeur de retour posee par l'attache du parametre).
    if (! compact || ! isEnabled() || ! curseur.isDoubleClickReturnEnabled())
        return;
    {
        const juce::Slider::ScopedDragNotification geste (curseur);
        curseur.setValue (curseur.getDoubleClickReturnValue(), juce::sendNotificationSync);
    }
    if (surChoix)
        surChoix();
    repaint();
}

//==============================================================================
// Etape BA3 (PALIER-5.md 8, "Banque") : pastille de style, panneau flottant.
int Pastille::largeurVoulue() const
{
    return juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (14.0f), getButtonText())) + 16;
}

void Pastille::paintButton (juce::Graphics& g, bool survole, bool)
{
    const auto zone = getLocalBounds().toFloat().reduced (0.5f);
    const bool allumee = getToggleState();
    g.setColour (allumee ? c::line : c::background);
    g.fillRoundedRectangle (zone, zone.getHeight() * 0.5f);
    g.setColour (survole || allumee ? c::dim : c::line);
    g.drawRoundedRectangle (zone, zone.getHeight() * 0.5f, 1.0f);
    const auto police = droz::ui::body (14.0f);
    g.setFont (police);
    g.setColour (allumee ? c::text : c::dim);
    g.drawText (getButtonText(), getLocalBounds(), juce::Justification::centred, false);
    if (! allumee) // eteinte : le nom barre
    {
        const float l = juce::GlyphArrangement::getStringWidth (police, getButtonText());
        const float x = (static_cast<float> (getWidth()) - l) * 0.5f, y = static_cast<float> (getHeight()) * 0.5f + 0.5f;
        g.drawLine (x - 1.0f, y, x + l + 1.0f, y, 1.0f);
    }
}

void PanneauFlottant::paint (juce::Graphics& g)
{
    const auto zone = getLocalBounds().toFloat();
    if (! fixe)
    {
        // L'ombre (deux filets sombres) puis le panneau et son filet : il passe au-dessus de la partition.
        g.setColour (c::background.withAlpha (0.6f));
        g.fillRoundedRectangle (zone, m::corner);
        const auto dedans = zone.reduced (2.0f);
        g.setColour (c::panel);
        g.fillRoundedRectangle (dedans, m::corner);
        g.setColour (c::dim.withAlpha (0.6f));
        g.drawRoundedRectangle (dedans.reduced (0.5f), m::corner, 1.0f);
    }
    if (titre.isNotEmpty())
    {
        g.setColour (c::dim);
        g.setFont (droz::ui::policeLibelle (13.0f));
        g.drawText (droz::ui::libelle (titre), getLocalBounds().reduced (14, 10).withHeight (14), juce::Justification::centredLeft);
    }
    g.setFont (droz::ui::body (13.0f));
    g.setColour (c::dim);
    for (const auto& [texte, x] : libelles)
        if (x != nullptr && x->isVisible())
            g.drawText (texte, x->getBounds().withY (x->getY() - 15).withHeight (14).expanded (20, 0), juce::Justification::centred, false);
}

int BoutonMenu::largeurVoulue() const
{
    return juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::body (13.0f), getButtonText())) + 38;
}

void BoutonMenu::paintButton (juce::Graphics& g, bool survole, bool enfonce)
{
    // Le fond et le filet de droz::ui, puis le texte a gauche et la fleche a droite (comme un menu).
    getLookAndFeel().drawButtonBackground (g, *this, findColour (juce::TextButton::buttonColourId), survole, enfonce);
    auto zone = getLocalBounds().reduced (8, 0);
    const auto fleche = zone.removeFromRight (10).toFloat().withSizeKeepingCentre (8.0f, 5.0f);
    g.setColour (c::text.withMultipliedAlpha (isEnabled() ? 1.0f : 0.35f));
    g.setFont (droz::ui::body (13.0f));
    g.drawText (getButtonText(), zone.withTrimmedRight (6), juce::Justification::centredLeft, true);
    juce::Path p;
    p.startNewSubPath (fleche.getX(), fleche.getY());
    p.lineTo (fleche.getCentreX(), fleche.getBottom());
    p.lineTo (fleche.getRight(), fleche.getY());
    g.setColour (c::dim);
    g.strokePath (p, juce::PathStrokeType (1.5f));
}

int TitreMenu::largeurVoulue() const
{
    return juce::roundToInt (juce::GlyphArrangement::getStringWidth (droz::ui::caps (15.0f), droz::ui::upper (getButtonText()))) + 22;
}

void TitreMenu::paintButton (juce::Graphics& g, bool survole, bool enfonce)
{
    // Le titre de l'en-tete (droz::ui::drawHeader : capitales 15, couleur du texte), centre avec sa fleche ; l'accent au
    // survol et a l'appui ; un pupitre y trouve les presets de l'utilisateur.
    const auto couleur = ! isEnabled() ? c::text : (survole || enfonce ? c::valeur : c::text);
    const auto texte = droz::ui::upper (getButtonText()); // le nom du plugin ou du preset garde la police de titre
    const auto police = droz::ui::caps (15.0f);
    const int lTexte = juce::roundToInt (juce::GlyphArrangement::getStringWidth (police, texte));
    const bool fleche = isEnabled();
    const int lTotal = juce::jmin (getWidth(), lTexte + (fleche ? 18 : 0));
    auto zone = getLocalBounds().withSizeKeepingCentre (lTotal, getHeight());
    g.setColour (couleur);
    g.setFont (police);
    if (fleche)
    {
        const auto f = zone.removeFromRight (10).toFloat().withSizeKeepingCentre (8.0f, 5.0f);
        zone.removeFromRight (8);
        juce::Path p;
        p.startNewSubPath (f.getX(), f.getY());
        p.lineTo (f.getCentreX(), f.getBottom());
        p.lineTo (f.getRight(), f.getY());
        g.strokePath (p, juce::PathStrokeType (1.5f));
    }
    g.drawFittedText (texte, zone, juce::Justification::centred, 1, 0.7f);
}
