#pragma once
// Droz Vox, interface : briques communes aux pages (potards, faders, boutons relies aux parametres, spectre, dessins).
// Habillage droz::ui seulement : couleurs de droz::ui::colours, polices caps() / body().

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <functional>
#include <memory>

namespace vue
{
using Apvts = juce::AudioProcessorValueTreeState;
using namespace droz::ui;
namespace m = droz::ui::metrics;

inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::String operator""_u (const char* s, size_t n) { return juce::String::fromUTF8 (s, (int) n); }

inline const char* lettres[4] = { "A", "B", "C", "D" };
inline const char* minuscules[4] = { "a", "b", "c", "d" };
inline const char* notesFr[12] = { "Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "Sib", "Si" };
inline juce::Colour coulVoix (int v) { return colours::track (v + 1); }

//==============================================================================
// Parametres
inline juce::RangedAudioParameter* prm (Apvts& a, const juce::String& id) { return a.getParameter (id); }
inline float valeur (Apvts& a, const juce::String& id)
{
    auto* p = a.getRawParameterValue (id);
    return p != nullptr ? p->load() : 0.0f;
}
inline bool actif (Apvts& a, const juce::String& id) { return valeur (a, id) > 0.5f; }
inline void regler (Apvts& a, const juce::String& id, float v)
{
    if (auto* p = prm (a, id))
        p->setValueNotifyingHost (p->convertTo0to1 (p->getNormalisableRange().snapToLegalValue (v)));
}
inline void geste (Apvts& a, const juce::String& id, bool debut)
{
    if (auto* p = prm (a, id))
    {
        if (debut)
            p->beginChangeGesture();
        else
            p->endChangeGesture();
    }
}
inline void reglerGeste (Apvts& a, const juce::String& id, float v)
{
    geste (a, id, true);
    regler (a, id, v);
    geste (a, id, false);
}
inline float defaut (Apvts& a, const juce::String& id)
{
    if (auto* p = prm (a, id))
        return p->convertFrom0to1 (p->getDefaultValue());
    return 0.0f;
}
inline void parDefaut (Apvts& a, const juce::String& id) { reglerGeste (a, id, defaut (a, id)); }

//==============================================================================
// Texte
inline void texte (juce::Graphics& g, const juce::String& s, float x, float y, float taille, juce::Colour c,
                   juce::Justification j = juce::Justification::centredLeft, bool capitales = false)
{
    g.setColour (c);
    g.setFont (capitales ? caps (taille) : body (taille));
    const float w = 400, h = taille + 8;
    float x0 = x, y0 = y - h / 2;
    if (j.testFlags (juce::Justification::right))
        x0 = x - w;
    else if (j.testFlags (juce::Justification::horizontallyCentred))
        x0 = x - w / 2;
    if (j.testFlags (juce::Justification::top))
        y0 = y;
    else if (j.testFlags (juce::Justification::bottom))
        y0 = y - h;
    g.drawText (capitales ? upper (s) : s, juce::Rectangle<float> (x0, y0, w, h), j, false);
}

inline juce::String fmtHz (double v)
{
    if (v >= 1000)
        return juce::String (v / 1000.0, v >= 10000 ? 1 : 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + " kHz";
    return juce::String ((int) std::lround (v)) + " Hz";
}
inline juce::String fmtDb (double v) { return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB"; }

//==============================================================================
// Controles relies a un parametre (on peut les relier a un autre : bande ou voix choisie)
struct Potard
{
    Potard (const juce::String& nom, const juce::String& aide, const juce::String& suffixe = {}) : knob (nom, aide, suffixe) {}
    void lier (Apvts& a, const juce::String& id)
    {
        att.reset();
        att = std::make_unique<Apvts::SliderAttachment> (a, id, knob.slider);
    }
    droz::ui::Knob knob;
    std::unique_ptr<Apvts::SliderAttachment> att;
};

// Bouton a bascule relie a un parametre on / off (dessin des boutons droz::ui : allume = orange)
struct Bascule
{
    Bascule (const juce::String& nom, const juce::String& aide) : bouton (nom)
    {
        bouton.setTooltip (aide);
        bouton.setClickingTogglesState (true);
    }
    void lier (Apvts& a, const juce::String& id)
    {
        att.reset();
        att = std::make_unique<Apvts::ButtonAttachment> (a, id, bouton);
    }
    juce::TextButton bouton;
    std::unique_ptr<Apvts::ButtonAttachment> att;
};

struct Menu
{
    explicit Menu (const juce::String& aide) { boite.setTooltip (aide); }
    void lier (Apvts& a, const juce::String& id)
    {
        att.reset();
        boite.clear (juce::dontSendNotification);
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (a.getParameter (id)))
            boite.addItemList (p->choices, 1);
        att = std::make_unique<Apvts::ComboBoxAttachment> (a, id, boite);
    }
    juce::ComboBox boite;
    std::unique_ptr<Apvts::ComboBoxAttachment> att;
};

// Rangee de boutons pour un parametre a choix (un seul allume)
class Segments : public juce::Component
{
public:
    Segments (std::initializer_list<const char*> noms, std::initializer_list<const char*> aides = {})
    {
        auto ia = aides.begin();
        for (auto* n : noms)
        {
            auto* b = boutons.add (new juce::TextButton (u8 (n)));
            if (ia != aides.end())
                b->setTooltip (u8 (*ia++));
            const int i = boutons.size() - 1;
            b->onClick = [this, i] {
                if (att != nullptr)
                    att->setValueAsCompleteGesture ((float) (premier + i));
                if (surChoix)
                    surChoix (premier + i);
            };
            addAndMakeVisible (b);
        }
    }
    // premier : valeur du parametre qui correspond au premier bouton
    void lier (Apvts& a, const juce::String& id, int premierIndex = 0)
    {
        premier = premierIndex;
        att.reset();
        if (auto* p = a.getParameter (id))
            att = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v) { allumer ((int) std::lround (v)); });
        if (att != nullptr)
            att->sendInitialUpdate();
    }
    void allumer (int v)
    {
        for (int i = 0; i < boutons.size(); ++i)
            boutons[i]->setToggleState (premier + i == v, juce::dontSendNotification);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        const int n = boutons.size(), w = n > 0 ? (r.getWidth() - (n - 1) * 2) / n : 0;
        for (auto* b : boutons)
        {
            b->setBounds (r.removeFromLeft (w));
            r.removeFromLeft (2);
        }
    }
    std::function<void (int)> surChoix;
    juce::OwnedArray<juce::TextButton> boutons;

private:
    int premier = 0;
    std::unique_ptr<juce::ParameterAttachment> att;
};

// Fader vertical avec libelle et valeur (memes pistes que les curseurs droz::ui)
class Fader : public juce::Component
{
public:
    Fader (const juce::String& nom, const juce::String& aide, const juce::String& suffixe = {}) : libelle (upper (nom))
    {
        curseur.setSliderStyle (juce::Slider::LinearVertical);
        curseur.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
        curseur.setTextValueSuffix (suffixe);
        curseur.setTooltip (aide);
        addAndMakeVisible (curseur);
    }
    void lier (Apvts& a, const juce::String& id)
    {
        att.reset();
        att = std::make_unique<Apvts::SliderAttachment> (a, id, curseur);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (couleurLibelle);
        g.setFont (caps (9.0f));
        g.drawText (libelle, getLocalBounds().removeFromTop (14), juce::Justification::centred, true);
    }
    void resized() override { curseur.setBounds (getLocalBounds().withTrimmedTop (16)); }
    juce::Slider curseur;
    std::unique_ptr<Apvts::SliderAttachment> att;
    juce::String libelle;
    juce::Colour couleurLibelle = colours::dim;
};

//==============================================================================
// Echelle de frequences (20 Hz - 20 kHz, log)
struct Echelle
{
    float x0 = 0, w = 1;
    Echelle (juce::Rectangle<float> z, float marge = 6) : x0 (z.getX() + marge), w (std::max (1.0f, z.getWidth() - 2 * marge)) {}
    float x (double f) const { return x0 + w * (float) (std::log (juce::jlimit (20.0, 20000.0, f) / 20.0) / std::log (1000.0)); }
    double f (float px) const { return 20.0 * std::pow (1000.0, (double) juce::jlimit (0.0f, 1.0f, (px - x0) / w)); }
};

inline void grilleFrequences (juce::Graphics& g, const Echelle& e, juce::Rectangle<float> z, float yTexte, bool tous = true)
{
    const double fs[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
    const char* noms[] = { "50", "100", "200", "500", "1k", "2k", "5k", "10k" };
    for (int i = 0; i < 8; ++i)
    {
        const bool fort = fs[i] == 100 || fs[i] == 1000 || fs[i] == 10000;
        if (! tous && ! fort)
            continue;
        const float x = e.x (fs[i]);
        if (fort)
        {
            g.setColour (colours::line.withAlpha (0.55f));
            g.drawVerticalLine ((int) x, z.getY(), yTexte);
        }
        texte (g, noms[i], x + 3, yTexte + 7, 9.0f, colours::dim);
    }
}

//==============================================================================
// Spectre d'une sonde : FFT de 4096 points (Hann), lu en log sur nbPoints de 20 Hz a 20 kHz, retombee douce.
class Spectre
{
public:
    static constexpr int N = 4096, nbPoints = 240;
    Spectre()
    {
        fft.preparer (N);
        re.assign ((size_t) N, 0.0);
        im.assign ((size_t) N, 0.0);
        win.assign ((size_t) N, 0.0);
        tampon.assign ((size_t) N, 0.0f);
        for (int i = 0; i < N; ++i)
            win[(size_t) i] = 0.5 - 0.5 * std::cos (2 * vox::pi * i / N);
        db.fill (-140.0f);
    }
    // relit la sonde ; renvoie faux si elle n'a rien recu depuis la derniere fois
    bool maj (const vox::Sonde& s, double fs)
    {
        const int64_t n = s.ecrits();
        const bool neuf = n != dernier;
        dernier = n;
        if (! neuf)
        {
            for (auto& v : db)
                v = std::max (-140.0f, v - 3.0f);
            return false;
        }
        s.lire (tampon.data(), N);
        for (int i = 0; i < N; ++i)
        {
            re[(size_t) i] = tampon[(size_t) i] * win[(size_t) i];
            im[(size_t) i] = 0;
        }
        fft.run (re.data(), im.data(), false);
        const double norme = 2.0 / (N * 0.5), binHz = fs / N;
        for (int p = 0; p < nbPoints; ++p)
        {
            const double fa = 20.0 * std::pow (1000.0, (p - 0.5) / (nbPoints - 1)), fb = 20.0 * std::pow (1000.0, (p + 0.5) / (nbPoints - 1));
            int ka = std::max (1, (int) std::floor (fa / binHz)), kb = std::min (N / 2 - 1, (int) std::ceil (fb / binHz));
            if (kb < ka)
                kb = ka;
            double mx = 0;
            for (int k = ka; k <= kb; ++k)
                mx = std::max (mx, re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k]);
            const float v = (float) (10 * std::log10 (mx * norme * norme + 1e-14));
            auto& d = db[(size_t) p];
            d = v > d ? v : std::max (v, d - 2.5f);
        }
        return true;
    }
    float niveau (int p) const { return db[(size_t) p]; }
    static double freq (int p) { return 20.0 * std::pow (1000.0, (double) p / (nbPoints - 1)); }

    // trace le spectre : y(db) donne l'ordonnee
    void dessiner (juce::Graphics& g, const Echelle& e, std::function<float (float)> y, float bas, juce::Colour trait, float ep,
                   juce::Colour remplissage) const
    {
        juce::Path p;
        for (int i = 0; i < nbPoints; ++i)
        {
            const float x = e.x (freq (i)), yy = y (db[(size_t) i]);
            if (i == 0)
                p.startNewSubPath (x, yy);
            else
                p.lineTo (x, yy);
        }
        if (! remplissage.isTransparent())
        {
            juce::Path r (p);
            r.lineTo (e.x (20000), bas);
            r.lineTo (e.x (20), bas);
            r.closeSubPath();
            g.setColour (remplissage);
            g.fillPath (r);
        }
        g.setColour (trait);
        g.strokePath (p, juce::PathStrokeType (ep));
    }

private:
    vox::FFT fft;
    std::vector<double> re, im, win;
    std::vector<float> tampon;
    std::array<float, nbPoints> db {};
    int64_t dernier = -1;
};

//==============================================================================
// Dessins
inline void dessinerTete (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col, bool plein, float alpha = 1.0f)
{
    // tete (cercle de rayon r) et epaules, comme le placement du prototype
    g.setColour (col.withMultipliedAlpha (alpha));
    const juce::PathStrokeType trait (std::max (1.2f, 1.8f * r / 8.0f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    if (plein)
        g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    else
        g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, trait.getStrokeThickness());
    juce::Path p;
    p.startNewSubPath (c.x - r * 1.9f, c.y + r * 3.4f);
    p.cubicTo (c.x - r * 1.9f, c.y + r * 1.6f, c.x - r, c.y + r * 1.25f, c.x, c.y + r * 1.25f);
    p.cubicTo (c.x + r, c.y + r * 1.25f, c.x + r * 1.9f, c.y + r * 1.6f, c.x + r * 1.9f, c.y + r * 3.4f);
    g.strokePath (p, trait);
}

inline void losange (juce::Graphics& g, float x, float y, float r, juce::Colour fond, juce::Colour bord, float ep = 1.5f)
{
    juce::Path p;
    p.startNewSubPath (x, y - r);
    p.lineTo (x + r, y);
    p.lineTo (x, y + r);
    p.lineTo (x - r, y);
    p.closeSubPath();
    g.setColour (fond);
    g.fillPath (p);
    g.setColour (bord);
    g.strokePath (p, juce::PathStrokeType (ep));
}

inline void pointilles (juce::Graphics& g, juce::Line<float> l, juce::Colour c, float ep = 1.0f, float tiret = 3.0f, float vide = 3.0f)
{
    const float d[2] = { tiret, vide };
    g.setColour (c);
    g.drawDashedLine (l, d, 2, ep);
}

// Fond d'un ecran : plus sombre que le cadre (comme les ecrans du prototype)
inline void fondEcran (juce::Graphics& g, juce::Rectangle<float> z)
{
    g.setColour (colours::background);
    g.fillRect (z);
}

struct Ecran : public Visual, public juce::SettableTooltipClient
{
};
} // namespace vue
