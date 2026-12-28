// Reperes de la Drum Machine (28/12, Zomban) : une icone par role, une par geste, et les couleurs des sons.
// La couleur dit toujours le son, l'icone dit le role : aucun role n'a de couleur.
#pragma once

#include <droz/icones.h>

namespace droz::reperes
{
/** Couleurs des groupes de sons, loin des couleurs qui disent ce qui se passe (droz::ui::colours : orange, cyan, violet,
    ambre). Le rang est celui de droz::kit::Groupe::couleur ; les deux derniers sont pour les groupes ajoutes. */
inline juce::Colour son (int couleur)
{
    static const juce::Colour t[] = {
        juce::Colour (0xffff5b1f), // kick
        juce::Colour (0xff5b8def), // snare
        juce::Colour (0xff9ccf63), // hats
        juce::Colour (0xfff0e27a), // cymbales
        juce::Colour (0xfff27ba3), // percs 1
        juce::Colour (0xffc08f62), // percs 2
        juce::Colour (0xffd9cbb0), // sable
        juce::Colour (0xffa3b0ba), // ardoise
    };
    constexpr int n = (int) std::size (t);
    static_assert (n == droz::ui::colours::trackCount);
    return t[((couleur % n) + n) % n];
}
inline const char* const nomsSons[] = { "Orange", "Bleu", "Vert", "Jaune pâle", "Rose", "Brun", "Sable", "Ardoise" };

/** Un pattern en petit : quatre lignes (kick, snares, hats et cymbales, percus), une mesure. */
struct Miniature
{
    int pas = 16, parTemps = 4;
    uint8_t force[4][32] {}; // 0 : rien
    uint8_t couleur[4][32] {};
    bool vide() const noexcept
    {
        for (const auto& l : force)
            for (auto x : l)
                if (x != 0)
                    return false;
        return true;
    }
    void dessiner (juce::Graphics& g, juce::Rectangle<float> r, bool fond = true) const
    {
        const int n = juce::jlimit (1, 32, pas);
        const float w = r.getWidth() / (float) n, h = r.getHeight() / 4.0f, e = juce::jmin (1.0f, w * 0.12f);
        for (int l = 0; l < 4; ++l)
            for (int s = 0; s < n; ++s)
            {
                const auto z = juce::Rectangle<float> (r.getX() + (float) s * w, r.getY() + (float) l * h, w, h).reduced (e, e);
                if (force[l][s] != 0)
                    g.setColour (son (couleur[l][s]).withAlpha (0.45f + 0.55f * (float) force[l][s] / 127.0f));
                else if (fond)
                    g.setColour (juce::Colour ((s / juce::jmax (1, parTemps)) % 2 == 0 ? 0xff30363c : 0xff292e33));
                else
                    continue;
                g.fillRoundedRectangle (z, 1.0f);
            }
    }
};

/** Un dessin au trait, ecrit dans une boite de 16 x 16. plein : la partie remplie. */
struct Trace { const char* trait; float epaisseur; const char* trait2; float epaisseur2; const char* plein; };

inline void dessiner (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, const Trace& t)
{
    const float k = juce::jmin (r.getWidth(), r.getHeight()) / 16.0f;
    const auto place = juce::AffineTransform::translation (-8.0f, -8.0f).scaled (k).translated (r.getCentreX(), r.getCentreY());
    g.setColour (c);
    for (const auto& [chemin, e] : { std::pair { t.trait, t.epaisseur }, { t.trait2, t.epaisseur2 } })
        if (chemin != nullptr)
            g.strokePath (juce::Drawable::parseSVGPath (chemin), juce::PathStrokeType (e, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), place);
    if (t.plein != nullptr)
        g.fillPath (juce::Drawable::parseSVGPath (t.plein), place);
}

/** Pouls : un battement. Backbeat : deux coups sur la mesure. Clave : une cloche. Reponse : un coup et son echo.
    Accompagnement : ce qui remplit. Libre : une etincelle. role : 1 a 6 (dds::roles). */
inline void dessinerRole (juce::Graphics& g, juce::Rectangle<float> r, int role, juce::Colour c)
{
    static constexpr Trace t[] = {
        { "M1.5 8.5 L4.5 8.5 L6 4 L9.2 12.5 L10.8 8.5 L14.5 8.5", 1.7f, nullptr, 0.0f, nullptr },
        { "M2 11.5 L14 11.5", 1.4f, "M5.5 11.5 L5.5 4 M12 11.5 L12 4", 2.6f, nullptr },
        { "M8 1.6 L8 2.8 M3 11.6 C4.3 10.4 4.4 9 4.4 7 C4.4 4.9 6 3.4 8 3.4 C10 3.4 11.6 4.9 11.6 7 C11.6 9 11.7 10.4 13 11.6 Z", 1.4f, "M6.7 13.6 C7 14.6 9 14.6 9.3 13.6", 1.8f, nullptr },
        { "M3.6 8.2 C4.6 2.8 11 2.8 12.3 7.8", 1.5f, "M14.4 11.3 C14.4 14.1 10.4 14.1 10.4 11.3 C10.4 8.5 14.4 8.5 14.4 11.3", 1.4f, "M5.7 11.3 C5.7 14.4 1.1 14.4 1.1 11.3 C1.1 8.2 5.7 8.2 5.7 11.3 Z" },
        { "M2.5 13 L2.5 9 M6.2 13 L6.2 6.5 M9.8 13 L9.8 9 M13.5 13 L13.5 6.5", 1.7f, nullptr, 0.0f, nullptr },
        { "M8 1.8 L9.5 6.5 L14.2 8 L9.5 9.5 L8 14.2 L6.5 9.5 L1.8 8 L6.5 6.5 Z", 1.4f, nullptr, 0.0f, nullptr },
    };
    dessiner (g, r, c, t[juce::jlimit (1, 6, role) - 1]);
}

enum class Repere { developper, contraster, depouiller, avant, drop, fill, roll, base, ressort, lien, pattern, sons, ecouter, etoile, horloge, dossier, recherche };

inline void dessinerRepere (juce::Graphics& g, juce::Rectangle<float> r, Repere q, juce::Colour c)
{
    static constexpr Trace t[] = {
        { "M3 13 L13 3 M7 3 L13 3 L13 9", 1.6f, nullptr, 0, nullptr },
        { "M2 5.5 L13 5.5 M10 2.5 L13 5.5 L10 8.5 M14 10.5 L3 10.5 M6 7.5 L3 10.5 L6 13.5", 1.4f, nullptr, 0, nullptr },
        { "M3 3 L13 13 M13 7 L13 13 L7 13", 1.6f, nullptr, 0, nullptr },
        { "M3 6 L10 6 C14.7 6 14.7 13 10 13 L6 13 M6 3 L3 6 L6 9", 1.5f, nullptr, 0, nullptr },
        { "M8 2 L8 11 M4 7.5 L8 12 L12 7.5 M3 14.5 L13 14.5", 1.5f, nullptr, 0, nullptr },
        { "M2 13 L2 9 M5 13 L5 6 M8 13 L8 10 M11 13 L11 4 M14 13 L14 2", 2.0f, nullptr, 0, nullptr },
        { "M2 13 L2 3 M5.5 13 L5.5 5 M9 13 L9 7.5 M12.5 13 L12.5 10", 2.3f, nullptr, 0, nullptr },
        { "M14 8 C14 16 2 16 2 8 C2 0 14 0 14 8 Z", 1.4f, nullptr, 0, "M10 8 C10 10.7 6 10.7 6 8 C6 5.3 10 5.3 10 8 Z" },
        // un ressort vu de cote : des spires rondes
        { "M0.8 10.5 C2.4 10.5 3 9.6 3 7.6 C3 3.4 6.6 3.4 6.6 7.6 C6.6 11.6 4.2 11.6 4.2 7.6 C4.2 3.4 9.8 3.4 9.8 7.6 C9.8 11.6 7.4 11.6 7.4 7.6 C7.4 3.4 13 3.4 13 7.6 C13 9.6 13.6 10.5 15.2 10.5", 1.2f, nullptr, 0, nullptr },
        { "M5.6 7 L10.6 4.2 M5.6 9 L10.6 11.8", 1.4f, "M5.8 8 C5.8 10.7 1.8 10.7 1.8 8 C1.8 5.3 5.8 5.3 5.8 8 Z M14.4 3.4 C14.4 6.1 10.4 6.1 10.4 3.4 C10.4 0.7 14.4 0.7 14.4 3.4 Z M14.4 12.6 C14.4 15.3 10.4 15.3 10.4 12.6 C10.4 9.9 14.4 9.9 14.4 12.6 Z", 1.4f, nullptr },
        { nullptr, 0, nullptr, 0, "M1.5 3 h3.4 v3 h-3.4 Z M6.3 3 h3.4 v3 h-3.4 Z M11.1 10 h3.4 v3 h-3.4 Z M1.5 10 h3.4 v3 h-3.4 Z M11.1 3 h3.4 v3 h-3.4 Z" },
        { "M1.5 8 L4 8 L5.5 3.5 L8 12.5 L10.5 5 L11.7 8 L14.5 8", 1.4f, nullptr, 0, nullptr },
        { nullptr, 0, nullptr, 0, "M4 2.5 L13 8 L4 13.5 Z" },
        { nullptr, 0, nullptr, 0, "M8 1.3 L10 5.8 L14.8 6.3 L11.2 9.5 L12.2 14.3 L8 11.8 L3.8 14.3 L4.8 9.5 L1.2 6.3 L6 5.8 Z" },
        { "M14 8 C14 16 2 16 2 8 C2 0 14 0 14 8 Z M8 4.5 L8 8 L10.5 9.5", 1.4f, nullptr, 0, nullptr },
        { "M1.8 12.8 L1.8 3.4 L6 3.4 L7.5 5 L14.2 5 L14.2 12.8 Z", 1.4f, nullptr, 0, nullptr },
        { "M11.4 7 C11.4 12.8 2.6 12.8 2.6 7 C2.6 1.2 11.4 1.2 11.4 7 Z M10.2 10.2 L14 14", 1.4f, nullptr, 0, nullptr },
    };
    dessiner (g, r, c, t[(int) q]);
}

/** Un cadenas ferme, ou ouvert et penche. */
inline void dessinerCadenas (juce::Graphics& g, juce::Rectangle<float> r, bool ferme, juce::Colour c)
{
    dessiner (g, r, c, ferme ? Trace { "M5 7 L5 5 C5 1 11 1 11 5 L11 7", 1.6f, nullptr, 0, "M3.2 7 L12.8 7 L12.8 14 L3.2 14 Z" }
                             : Trace { "M9.6 7 L9.6 4.6 C9.6 0.8 15 0.8 15 4.6 L15 5.6", 1.6f, nullptr, 0, "M2 7 L11.6 7 L11.6 14 L2 14 Z" });
}

/** Un bouton qui porte un de ces reperes, avec ou sans texte. */
class BoutonRepere : public juce::TextButton
{
public:
    explicit BoutonRepere (Repere q = Repere::developper, const juce::String& texte = {}) : juce::TextButton (texte), repere (q) {}
    Repere repere;
    float taille = 17.0f;
    void paintButton (juce::Graphics& g, bool survol, bool appui) override
    {
        auto& lf = getLookAndFeel();
        lf.drawButtonBackground (g, *this, findColour (getToggleState() ? buttonOnColourId : buttonColourId), survol, appui);
        const auto c = findColour (getToggleState() ? textColourOnId : textColourOffId).withMultipliedAlpha (isEnabled() ? 1.0f : 0.45f);
        const auto texte = droz::ui::upper (getButtonText());
        const auto z = getLocalBounds().toFloat();
        if (texte.isEmpty())
            return dessinerRepere (g, z.withSizeKeepingCentre (taille, taille), repere, c);
        const auto police = lf.getTextButtonFont (*this, getHeight());
        const float l = (float) juce::GlyphArrangement::getStringWidthInt (police, texte), x = juce::jmax (5.0f, z.getCentreX() - (taille + 7.0f + l) * 0.5f);
        dessinerRepere (g, { x, z.getCentreY() - taille * 0.5f, taille, taille }, repere, c);
        g.setColour (c);
        g.setFont (police);
        g.drawFittedText (texte, z.withLeft (x + taille + 7.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
    }
};

/** Quelques roles parmi six : clic pour en prendre ou en rendre un, glisser pour en balayer plusieurs. Aucun ou tous : tout. */
class ChoixRoles : public juce::Component, public juce::TooltipClient
{
public:
    static constexpr uint32_t tous = 63;
    std::function<void()> change;
    bool avecTout = true; // la case TOUT devant
    ChoixRoles() { setRepaintsOnMouseActivity (true); }
    uint32_t masque() const noexcept { return choisis; }
    bool tout() const noexcept { return choisis == 0 || choisis == tous; }
    void poser (uint32_t m)
    {
        if (m != choisis)
        {
            choisis = m;
            repaint();
            if (change)
                change();
        }
    }
    static const char* nom (int role)
    {
        static constexpr const char* n[] = { "Pouls", "Backbeat", "Clave", "Réponse", "Accompagnement", "Libre" };
        return n[juce::jlimit (1, 6, role) - 1];
    }
    void paint (juce::Graphics& g) override
    {
        namespace co = droz::ui::colours;
        const int sous = isMouseOverOrDragging() ? caseA (getMouseXYRelative()) : -1;
        for (int k = avecTout ? 0 : 1; k <= 6; ++k)
        {
            const auto z = rCase (k);
            const bool oui = k == 0 ? tout() : ! tout() && (choisis >> (k - 1) & 1u) != 0;
            g.setColour (oui ? co::text : co::background);
            g.fillRoundedRectangle (z, droz::ui::metrics::corner);
            g.setColour (oui ? co::text : k == sous ? co::dim : co::line);
            g.drawRoundedRectangle (z, droz::ui::metrics::corner, 1.0f);
            const auto c = oui ? co::background : k == sous ? co::text : co::dim;
            if (k > 0)
                dessinerRole (g, z.withSizeKeepingCentre (juce::jmin (20.0f, z.getHeight() - 8.0f), juce::jmin (20.0f, z.getHeight() - 8.0f)), k, c);
            else
            {
                g.setColour (c);
                g.setFont (droz::ui::caps (9.5f));
                g.drawText ("TOUT", z, juce::Justification::centred, false);
            }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int k = caseA (e.getPosition());
        balaye = k > 0;
        if (k == 0)
            return poser (0);
        if (k < 0)
            return;
        const uint32_t m = tout() ? 0 : choisis;
        pose = (m >> (k - 1) & 1u) == 0;
        poser (pose ? m | 1u << (k - 1) : m & ~(1u << (k - 1)));
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const int k = caseA ({ e.x, getHeight() / 2 });
        if (balaye && k > 0)
            poser (pose ? choisis | 1u << (k - 1) : choisis & ~(1u << (k - 1)));
    }
    void mouseUp (const juce::MouseEvent&) override { balaye = false; }
    juce::String getTooltip() override
    {
        const int k = caseA (getMouseXYRelative());
        if (k < 0)
            return {};
        return k == 0 ? juce::String::fromUTF8 ("Tous les rôles.") : juce::String::fromUTF8 (nom (k)) + juce::String::fromUTF8 (" : clic pour le prendre ou le rendre. Glisse pour en balayer plusieurs.");
    }

private:
    juce::Rectangle<float> rCase (int k) const
    {
        const int n = avecTout ? 7 : 6, i = avecTout ? k : k - 1;
        const float w = ((float) getWidth() + 4.0f) / (float) n;
        return juce::Rectangle<float> ((float) i * w, 0.0f, w - 4.0f, (float) getHeight()).reduced (0.5f);
    }
    int caseA (juce::Point<int> p) const
    {
        for (int k = avecTout ? 0 : 1; k <= 6; ++k)
            if (rCase (k).expanded (2.0f, 0.0f).contains (p.toFloat()))
                return k;
        return -1;
    }
    uint32_t choisis = 0;
    bool balaye = false, pose = true;
};
} // namespace droz::reperes
