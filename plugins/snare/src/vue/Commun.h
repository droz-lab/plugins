// Droz Snare : outils partages par les morceaux de l'interface (VueSnare). Tout le dessin passe par droz::ui.
#pragma once

#include "modele/ModeleSnare.h"

#include <droz/ui.h>

#include <functional>

namespace snare::vue
{
inline juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

/** Ce que les morceaux de l'interface partagent : le modele et le layer choisi. */
struct Contexte
{
    explicit Contexte (ModeleSnare& mod) : m (mod) {}
    ModeleSnare& m;
    int layer = 0;
    std::function<void (int)> choisir;           // change le layer choisi (met tout l'ecran a jour)
    /** Depot d'un son : `quoi` = chemin de fichier, "biblio:<cle>" ou "export". layer >= 0 : ce layer ;
        layer < 0 : premier layer vide (avec ce role si parRole), sinon on demande lequel remplacer. */
    std::function<void (const juce::String& quoi, int layer, Role role, bool parRole)> deposer;
    // traces de forme d'onde montrees dans le visuel (affichage seulement, rien ne change dans le son)
    bool traceCachee[nbLayers] {};
    bool sommeCachee = false;                    // la somme de tous les layers (forme d'onde "master")
    int survol = -1;                             // tuile survolee : son layer ressort dans le visuel
    std::function<void()> majOndes;              // a appeler apres un changement : redessine visuel et boutons
    /** Trace d'un layer : montree si son bouton est allume, et si le layer joue (ni coupe, ni eteint). */
    bool traceVisible (int k) const
    {
        return ! traceCachee[k] && m.param (prefixe (k) + "on") > 0.5f && m.param (prefixe (k) + "mute") < 0.5f;
    }
};

inline juce::String nomLayer (int k) { return k == idxSynth ? juce::String ("SYNTH") : "S" + juce::String (k + 1); }

/** Couleur de trace d'un layer : pistes 2 a 8 (la 1, orange, est reservee a ce qui joue). */
inline juce::Colour couleurLayer (int k) { return droz::ui::colours::track (k + 1); }

inline juce::String nomRole (Role r)
{
    switch (r)
    {
        case Role::attaque: return "Attaque";
        case Role::corps:   return "Corps";
        case Role::queue:   return "Queue";
        case Role::libre:   break;
    }
    return "Libre";
}

/** Vue temporelle commune aux onglets : t0..t1 en ms, molette = zoom, Maj + molette = deplacement.
    log : axe logarithmique (ln (1 + t / 2 ms)) : les premieres millisecondes prennent de la place. */
struct VueTemps
{
    float t0 = 0.0f, t1 = 400.0f;
    float tMax = 1000.0f;
    bool log = false;
    static constexpr float tau = 2.0f;

    static float g (float t) { return std::log1p (std::max (0.0f, t) / tau); }
    static float gInv (float v) { return tau * std::expm1 (v); }
    float x (float t, juce::Rectangle<float> a) const
    {
        const float u = log ? (g (t) - g (t0)) / std::max (1.0e-6f, g (t1) - g (t0)) : (t - t0) / (t1 - t0);
        return a.getX() + u * a.getWidth();
    }
    float t (float x, juce::Rectangle<float> a) const
    {
        const float u = (x - a.getX()) / a.getWidth();
        return log ? gInv (g (t0) + u * (g (t1) - g (t0))) : t0 + u * (t1 - t0);
    }

    void zoomer (float centre, float facteur)
    {
        const float largeur = std::clamp ((t1 - t0) * facteur, 5.0f, tMax);
        const float r = (centre - t0) / (t1 - t0);
        t0 = centre - r * largeur;
        t1 = t0 + largeur;
        borner();
    }
    void deplacer (float dt)
    {
        t0 += dt;
        t1 += dt;
        borner();
    }
    void borner()
    {
        const float l = t1 - t0;
        if (t0 < 0.0f)
        {
            t0 = 0.0f;
            t1 = l;
        }
        if (t1 > tMax)
        {
            t1 = tMax;
            t0 = std::max (0.0f, tMax - l);
        }
    }
};

/** Pas de la regle des temps (ms) pour qu'il y ait 6 a 12 reperes. */
inline float pasRegle (float largeurMs)
{
    for (float p : { 1.0f, 2.0f, 5.0f, 10.0f, 20.0f, 25.0f, 50.0f, 100.0f, 200.0f, 250.0f, 500.0f })
        if (largeurMs / p <= 12.0f)
            return p;
    return 1000.0f;
}

inline juce::String texteMs (float ms)
{
    if (std::abs (ms) < 10.0f)
        return juce::String (ms, 2) + " ms";
    if (std::abs (ms) < 100.0f)
        return juce::String (ms, 1) + " ms";
    return juce::String (juce::roundToInt (ms)) + " ms";
}

inline juce::String texteHz (float hz)
{
    return hz >= 1000.0f ? juce::String (hz / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz";
}

inline juce::String nomNote (float hz)
{
    if (hz <= 0.0f)
        return {};
    const float n = 69.0f + 12.0f * std::log2 (hz / 440.0f);
    const int ni = juce::roundToInt (n);
    const int cents = juce::roundToInt ((n - (float) ni) * 100.0f);
    static const char* noms[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    juce::String s = juce::String (noms[((ni % 12) + 12) % 12]) + juce::String (ni / 12 - 1);
    if (cents != 0)
        s << (cents > 0 ? " +" : " ") << cents << " ct";
    return s;
}

//==============================================================================
/** Petites icones dessinees au trait (cadenas, de) : bouton sans texte, avec info-bulle. */
class Icone : public juce::Button
{
public:
    enum class Forme { cadenas, de, precedent, suivant, etoile, onde };
    Icone (Forme f, const juce::String& aide) : juce::Button ({}), forme (f)
    {
        setTooltip (aide);
        setClickingTogglesState (false);
    }

    juce::Colour couleur; // forme d'onde : couleur quand elle est allumee (celle du layer) ; transparente = texte

    void paintButton (juce::Graphics& g, bool survol, bool enfonce) override
    {
        dessiner (g, forme, getLocalBounds().toFloat(), getToggleState(), survol || enfonce, isEnabled(), couleur);
    }

    static void dessiner (juce::Graphics& g, Forme forme, juce::Rectangle<float> zone, bool on, bool survol, bool actif = true,
                          juce::Colour couleurOn = {})
    {
        using namespace droz::ui;
        const auto z = zone.reduced (1.0f);
        const float a = actif ? 1.0f : 0.35f;
        auto teinte = (on ? colours::accent : (survol ? colours::text : colours::dim)).withMultipliedAlpha (a);
        if (forme == Forme::onde) // forme d'onde : allumee = trace montree (texte), eteinte = grisee et barree
            teinte = (on ? (! couleurOn.isTransparent() ? couleurOn : (survol ? colours::accent : colours::text))
                         : (survol ? colours::text : colours::dim.withMultipliedAlpha (0.6f)))
                         .withMultipliedAlpha (a);
        g.setColour (teinte);
        const float s = std::min (z.getWidth(), z.getHeight());
        const auto c = z.getCentre();
        const auto r = juce::Rectangle<float> (s, s).withCentre (c).reduced (s * 0.18f);
        switch (forme)
        {
            case Forme::cadenas:
            {
                const auto corps = r.withTrimmedTop (r.getHeight() * 0.45f);
                if (on)
                    g.fillRoundedRectangle (corps, 1.5f);
                else
                    g.drawRoundedRectangle (corps, 1.5f, 1.4f);
                juce::Path anse;
                const float w = corps.getWidth() * 0.32f;
                anse.addCentredArc (corps.getCentreX() + (on ? 0.0f : w * 0.6f), corps.getY(), w, r.getHeight() * 0.34f, 0.0f,
                                    -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
                g.strokePath (anse, juce::PathStrokeType (1.4f));
                break;
            }
            case Forme::de:
            {
                g.drawRoundedRectangle (r, 2.0f, 1.4f);
                const float d = r.getWidth() * 0.13f;
                for (auto p : { juce::Point<float> (0.28f, 0.28f), { 0.72f, 0.72f }, { 0.5f, 0.5f }, { 0.72f, 0.28f }, { 0.28f, 0.72f } })
                    g.fillEllipse (r.getX() + p.x * r.getWidth() - d * 0.5f, r.getY() + p.y * r.getHeight() - d * 0.5f, d, d);
                break;
            }
            case Forme::precedent:
            case Forme::suivant:
            {
                juce::Path p;
                const float sens = forme == Forme::suivant ? 1.0f : -1.0f;
                p.startNewSubPath (c.x - sens * r.getWidth() * 0.18f, c.y - r.getHeight() * 0.32f);
                p.lineTo (c.x + sens * r.getWidth() * 0.18f, c.y);
                p.lineTo (c.x - sens * r.getWidth() * 0.18f, c.y + r.getHeight() * 0.32f);
                g.strokePath (p, juce::PathStrokeType (1.6f));
                break;
            }
            case Forme::onde:
            {
                juce::Path p;
                const int n = 24;
                for (int i = 0; i <= n; ++i)
                {
                    const float u = (float) i / (float) n;
                    const float env = 1.0f - u * 0.7f;
                    const float y = c.y - std::sin (u * juce::MathConstants<float>::twoPi * 2.0f) * r.getHeight() * 0.42f * env;
                    const float x = r.getX() + u * r.getWidth();
                    if (i == 0)
                        p.startNewSubPath (x, y);
                    else
                        p.lineTo (x, y);
                }
                g.strokePath (p, juce::PathStrokeType (1.3f));
                if (! on)
                    g.drawLine (r.getX(), r.getBottom(), r.getRight(), r.getY(), 1.3f);
                break;
            }
            case Forme::etoile:
            {
                juce::Path p;
                p.addStar (c, 5, r.getWidth() * 0.22f, r.getWidth() * 0.5f);
                if (on)
                    g.fillPath (p);
                else
                    g.strokePath (p, juce::PathStrokeType (1.2f));
                break;
            }
        }
    }

private:
    Forme forme;
};

/** Forme d'onde min / max d'un tableau d'echantillons, entre t0 et t1 (ms). */
inline juce::Path formeOnde (const std::vector<float>& s, double sr, const VueTemps& v, juce::Rectangle<float> a, float gain = 1.0f)
{
    juce::Path p;
    if (s.empty())
        return p;
    const int largeur = std::max (1, (int) a.getWidth());
    std::vector<float> hauts ((size_t) largeur), bas ((size_t) largeur);
    const float cy = a.getCentreY(), h = a.getHeight() * 0.5f;
    for (int i = 0; i < largeur; ++i)
    {
        const double ta = v.t (a.getX() + (float) i, a);
        const double tb = v.t (a.getX() + (float) (i + 1), a);
        const int ia = std::max (0, (int) (ta * 0.001 * sr)), ib = std::min ((int) s.size(), std::max (ia + 1, (int) (tb * 0.001 * sr)));
        float lo = 0.0f, hi = 0.0f;
        for (int j = ia; j < ib; ++j)
        {
            lo = std::min (lo, s[(size_t) j]);
            hi = std::max (hi, s[(size_t) j]);
        }
        hauts[(size_t) i] = cy - std::clamp (hi * gain, -1.0f, 1.0f) * h;
        bas[(size_t) i] = cy - std::clamp (lo * gain, -1.0f, 1.0f) * h;
    }
    p.startNewSubPath (a.getX(), hauts[0]);
    for (int i = 1; i < largeur; ++i)
        p.lineTo (a.getX() + (float) i, hauts[(size_t) i]);
    for (int i = largeur - 1; i >= 0; --i)
        p.lineTo (a.getX() + (float) i, bas[(size_t) i]);
    p.closeSubPath();
    return p;
}
/** Contour d'une forme d'onde : le niveau crete, lisse sur quelques pixels, en haut et en bas (miroir).
    Plus lisible que le detail onde par onde quand plusieurs layers se superposent. */
inline juce::Path contourOnde (const std::vector<float>& s, double sr, const VueTemps& v, juce::Rectangle<float> a, float gain = 1.0f)
{
    juce::Path p;
    if (s.empty())
        return p;
    const int largeur = std::max (2, (int) a.getWidth() / 2); // un point tous les 2 pixels
    std::vector<float> c ((size_t) largeur, 0.0f);
    for (int i = 0; i < largeur; ++i)
    {
        const double ta = v.t (a.getX() + (float) (2 * i), a);
        const double tb = v.t (a.getX() + (float) (2 * i + 2), a);
        const int ia = std::max (0, (int) (ta * 0.001 * sr)), ib = std::min ((int) s.size(), std::max (ia + 1, (int) (tb * 0.001 * sr)));
        float m = 0.0f;
        for (int j = ia; j < ib; ++j)
            m = std::max (m, std::abs (s[(size_t) j]));
        c[(size_t) i] = m;
    }
    // lissage : crete tenue sur 3 points, puis moyenne sur 3 points
    std::vector<float> t (c.size());
    for (size_t i = 0; i < c.size(); ++i)
        t[i] = std::max ({ c[i], i > 0 ? c[i - 1] : 0.0f, i + 1 < c.size() ? c[i + 1] : 0.0f });
    for (size_t i = 0; i < c.size(); ++i)
        c[i] = (t[i] * 2.0f + (i > 0 ? t[i - 1] : t[i]) + (i + 1 < t.size() ? t[i + 1] : t[i])) * 0.25f;
    const float cy = a.getCentreY(), h = a.getHeight() * 0.5f;
    auto y = [&] (size_t i, float sens) { return cy - sens * std::min (1.0f, c[i] * gain) * h; };
    p.startNewSubPath (a.getX(), y (0, 1.0f));
    for (size_t i = 1; i < c.size(); ++i)
        p.lineTo (a.getX() + 2.0f * (float) i, y (i, 1.0f));
    for (size_t i = c.size(); i-- > 0;)
        p.lineTo (a.getX() + 2.0f * (float) i, y (i, -1.0f));
    p.closeSubPath();
    return p;
}
} // namespace snare::vue
