#include "PluginEditor.h"

// Interface de Droz Vox : une rangee de tuiles (un module chacune, logo, interrupteur), puis la page du module
// choisi : un ecran (visuel anime, souvent interactif) et une rangee de reglages. Habillage droz::ui seulement.

namespace vue
{
using namespace droz::ui;
namespace m = droz::ui::metrics;

juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }
inline juce::String operator""_u (const char* s, size_t n) { return juce::String::fromUTF8 (s, (int) n); }

constexpr int nbPages = 8;
const char* idsOn[nbPages] = { "tune_on", "eq_on", "ds_on", "cp_on", "mb_on", "db_on", "harm_on", "rv_on" };
const char* nomsPages[nbPages] = { "Tune", "EQ", "De-esser", "Comp", "Multibande", "Doubleur", "Harmonies", "Réverbe" };
const char* aidesPages[nbPages] = {
    "Tune : correction de la justesse, et source des harmonies. Clic : ouvrir la page.",
    "EQ dynamique, 8 bandes (façon Pro-Q). Clic : ouvrir la page.",
    "De-esser spectral : adoucit les S. Clic : ouvrir la page.",
    "Comp : trois étages en série (Opto, VCA, FET, Clipper). Clic : ouvrir la page.",
    "Multibande : 1 à 5 bandes, vers le bas et vers le haut (façon Pro-MB). Éteint par défaut. Clic : ouvrir la page.",
    "Doubleur : deux copies désaccordées, ouvertes en stéréo. Éteint par défaut. Clic : ouvrir la page.",
    "Harmonies : 4 voix (A à D) placées dans la stéréo. Clic : ouvrir la page.",
    "Réverbe hall (CCB) et ses envois. Clic : ouvrir la page.",
};
const char* lettres[4] = { "A", "B", "C", "D" };
const char* minuscules[4] = { "a", "b", "c", "d" };

juce::RangedAudioParameter* prm (Apvts& a, const juce::String& id) { return a.getParameter (id); }
float valeur (Apvts& a, const juce::String& id) { return a.getRawParameterValue (id)->load(); }
void regler (Apvts& a, const juce::String& id, float v)
{
    if (auto* p = prm (a, id))
        p->setValueNotifyingHost (p->convertTo0to1 (p->getNormalisableRange().snapToLegalValue (v)));
}
void geste (Apvts& a, const juce::String& id, bool debut)
{
    if (auto* p = prm (a, id))
    {
        if (debut)
            p->beginChangeGesture();
        else
            p->endChangeGesture();
    }
}
void parDefaut (Apvts& a, const juce::String& id)
{
    if (auto* p = prm (a, id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }
}

//==============================================================================
// Logos des modules (traits fins, dessines dans un carre de 24 x 24 mis a l'echelle)
void dessinerTete (juce::Graphics& g, juce::Point<float> c, float s, juce::Colour col, float alpha = 1.0f)
{
    juce::Path p;
    p.addEllipse (c.x - 0.22f * s, c.y - 0.62f * s, 0.44f * s, 0.44f * s);
    p.startNewSubPath (c.x - 0.42f * s, c.y + 0.32f * s);
    p.quadraticTo (c.x - 0.42f * s, c.y - 0.08f * s, c.x, c.y - 0.08f * s);
    p.quadraticTo (c.x + 0.42f * s, c.y - 0.08f * s, c.x + 0.42f * s, c.y + 0.32f * s);
    g.setColour (col.withMultipliedAlpha (alpha));
    g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void dessinerLogo (juce::Graphics& g, int page, juce::Rectangle<float> r, juce::Colour col)
{
    const float s = std::min (r.getWidth(), r.getHeight()) / 24.0f;
    const auto o = r.getCentre() - juce::Point<float> (12.0f * s, 12.0f * s);
    auto P = [&] (float x, float y) { return juce::Point<float> (o.x + x * s, o.y + y * s); };
    const juce::PathStrokeType trait (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    juce::Path p;
    g.setColour (col);
    switch (page)
    {
        case 0: // note de musique
        {
            p.addEllipse (P (4, 15).x, P (4, 15).y, 7 * s, 5 * s);
            p.startNewSubPath (P (11, 17.5f));
            p.lineTo (P (11, 3));
            p.quadraticTo (P (15, 7), P (19, 7.5f));
            g.strokePath (p, trait);
            break;
        }
        case 1: // cloche d'EQ
        {
            p.startNewSubPath (P (2, 17));
            p.lineTo (P (6, 17));
            p.cubicTo (P (10, 17), P (10, 5), P (12, 5));
            p.cubicTo (P (14, 5), P (14, 17), P (18, 17));
            p.lineTo (P (22, 17));
            g.strokePath (p, trait);
            g.setColour (col.withMultipliedAlpha (0.4f));
            g.drawLine (P (2, 20).x, P (2, 20).y, P (22, 20).x, P (22, 20).y, 1.0f);
            break;
        }
        case 2: // une bouche
        {
            p.startNewSubPath (P (3, 12));
            p.cubicTo (P (6, 6), P (10, 8), P (12, 9));
            p.cubicTo (P (14, 8), P (18, 6), P (21, 12));
            p.cubicTo (P (17, 18), P (7, 18), P (3, 12));
            p.closeSubPath();
            p.startNewSubPath (P (3, 12));
            p.quadraticTo (P (12, 14), P (21, 12));
            g.strokePath (p, trait);
            break;
        }
        case 3: // courbe de compresseur : seuil, ratio
        {
            p.startNewSubPath (P (3, 21));
            p.lineTo (P (12, 12));
            p.lineTo (P (21, 8));
            g.strokePath (p, trait);
            g.setColour (col.withMultipliedAlpha (0.4f));
            g.drawLine (P (3, 21).x, P (3, 21).y, P (21, 3).x, P (21, 3).y, 1.0f);
            g.drawLine (P (12, 3).x, P (12, 3).y, P (12, 21).x, P (12, 21).y, 1.0f);
            break;
        }
        case 4: // trois bandes
        {
            for (int b = 0; b < 3; ++b)
            {
                const float x0 = 2.5f + b * 6.8f, h = b == 1 ? 13.0f : (b == 0 ? 9.0f : 6.0f);
                p.addRoundedRectangle (P (x0, 20 - h).x, P (x0, 20 - h).y, 5.5f * s, h * s, 1.0f * s);
            }
            g.strokePath (p, trait);
            break;
        }
        case 5: // une tete qui se dedouble a gauche et a droite
        {
            dessinerTete (g, P (5.5f, 14), 8 * s, col, 0.45f);
            dessinerTete (g, P (18.5f, 14), 8 * s, col, 0.45f);
            dessinerTete (g, P (12, 15), 10 * s, col);
            break;
        }
        case 6: // des tetes de toutes les couleurs
        {
            dessinerTete (g, P (5, 13), 8 * s, colours::track (1));
            dessinerTete (g, P (19, 13), 8 * s, colours::track (2));
            dessinerTete (g, P (8.5f, 17), 8 * s, colours::track (3));
            dessinerTete (g, P (15.5f, 17), 8 * s, colours::track (4));
            dessinerTete (g, P (12, 15), 9 * s, col);
            break;
        }
        default: // reverbe : ondes qui s'eloignent
        {
            for (int k = 0; k < 4; ++k)
            {
                const float rr = 3.0f + 4.5f * k;
                juce::Path a;
                a.addCentredArc (P (4, 12).x, P (4, 12).y, rr * s, rr * s, 0.0f, 0.55f, 2.6f, true);
                g.setColour (col.withMultipliedAlpha (1.0f - 0.2f * k));
                g.strokePath (a, trait);
            }
            break;
        }
    }
}

//==============================================================================
class Editeur;

class Tuile : public juce::Component, public juce::SettableTooltipClient
{
public:
    Tuile (Editeur& e, int i, Apvts& a);
    void paint (juce::Graphics& g) override;
    void resized() override { marche.setBounds (getWidth() - 22, 6, 16, 16); }
    void mouseUp (const juce::MouseEvent& ev) override;
    bool choisie = false;

private:
    Editeur& ed;
    int index;
    Apvts& apvts;
    juce::ToggleButton marche;
    Apvts::ButtonAttachment att;
};

//==============================================================================
// Ecrans
struct Echelle // frequences en log, 20 Hz - 20 kHz
{
    juce::Rectangle<float> z;
    float x (double f) const { return z.getX() + z.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); }
    double f (float px) const { return 20.0 * std::pow (1000.0, (double) ((px - z.getX()) / z.getWidth())); }
};

void grilleFrequences (juce::Graphics& g, const Echelle& e, juce::Rectangle<float> z)
{
    const double fs[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
    const char* noms[] = { "50", "100", "200", "500", "1k", "2k", "5k", "10k" };
    for (int i = 0; i < 8; ++i)
    {
        const float x = e.x (fs[i]);
        g.setColour (colours::line.withMultipliedAlpha (0.6f));
        g.drawVerticalLine ((int) x, z.getY(), z.getBottom());
        g.setColour (colours::dim);
        g.setFont (body (11.0f));
        g.drawText (noms[i], juce::Rectangle<float> (x + 3, z.getBottom() - 16, 40, 14), juce::Justification::centredLeft);
    }
}

struct Ecran : public Visual, public juce::SettableTooltipClient
{
};

class EcranTune : public Ecran
{
public:
    EcranTune (PluginProcessor& p) : proc (p) { setTooltip ("Hauteur de la voix : gris = ce qui entre, orange = ce qui sort. Lignes : les notes de la gamme."_u); }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        auto& t = proc.tune;
        const int64_t fin = t.affFin.load (std::memory_order_acquire);
        const int N = std::min (vox::Tune::nbTrames - 8, (int) std::lround (4.0 / std::max (1e-4, t.dureeTrame())));
        float lo = 1e9f, hi = -1e9f;
        for (int k = 0; k < N && fin >= 0; ++k)
        {
            const float v = t.affSortie[(size_t) ((fin - k) & (vox::Tune::nbTrames - 1))].load (std::memory_order_relaxed);
            if (v > 0)
            {
                lo = std::min (lo, v);
                hi = std::max (hi, v);
            }
        }
        float centre = hi > lo ? 0.5f * (lo + hi) : 60.0f;
        const float demi = std::max (7.0f, 0.5f * (hi - lo) + 3.0f);
        centreLisse += 0.1f * (centre - centreLisse);
        demiLisse += 0.1f * (demi - demiLisse);
        centre = centreLisse;
        auto y = [&] (float midi) { return z.getCentreY() - (midi - centre) / demiLisse * z.getHeight() * 0.5f; };
        const int tonique = (int) valeur (proc.apvts, "tune_tonique"), gamme = (int) valeur (proc.apvts, "tune_gamme");
        const auto dans = vox::masqueGamme (gamme, tonique);
        static const char* notes[12] = { "Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "Sib", "Si" };
        for (int q = (int) std::floor (centre - demiLisse); q <= (int) std::ceil (centre + demiLisse); ++q)
        {
            if (! dans[(size_t) vox::mod12 (q)])
                continue;
            const float yy = y ((float) q);
            g.setColour (colours::line.withMultipliedAlpha (vox::mod12 (q) == tonique ? 1.0f : 0.55f));
            g.drawHorizontalLine ((int) yy, z.getX() + 44, z.getRight());
            g.setColour (colours::dim);
            g.setFont (body (11.0f));
            g.drawText (u8 (notes[vox::mod12 (q)]) + juce::String (q / 12 - 1), juce::Rectangle<float> (z.getX() + 6, yy - 7, 40, 14),
                        juce::Justification::centredLeft);
        }
        if (fin < 0)
        {
            g.setColour (colours::dim);
            g.setFont (body (13.0f));
            g.drawText ("En attente d'une voix"_u, z, juce::Justification::centred);
            return;
        }
        auto courbe = [&] (std::array<std::atomic<float>, vox::Tune::nbTrames>& tab, juce::Colour col, float ep) {
            juce::Path p;
            bool dedans = false;
            for (int k = N - 1; k >= 0; --k)
            {
                const float v = tab[(size_t) ((fin - k) & (vox::Tune::nbTrames - 1))].load (std::memory_order_relaxed);
                const float x = z.getX() + 44 + (z.getWidth() - 50) * (float) (N - 1 - k) / (float) (N - 1);
                if (v <= 0)
                {
                    dedans = false;
                    continue;
                }
                if (! dedans)
                    p.startNewSubPath (x, y (v));
                else
                    p.lineTo (x, y (v));
                dedans = true;
            }
            g.setColour (col);
            g.strokePath (p, juce::PathStrokeType (ep, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        courbe (t.affDet, colours::dim, 1.5f);
        courbe (t.affSortie, colours::accent, m::stroke);
    }

private:
    PluginProcessor& proc;
    float centreLisse = 60, demiLisse = 9;
};

class EcranEq : public Ecran
{
public:
    EcranEq (PluginProcessor& p, std::function<void (int)> choisir, std::function<int()> choisie)
        : proc (p), choisirBande (std::move (choisir)), bandeChoisie (std::move (choisie))
    {
        setTooltip ("EQ : glisser un point = fréquence et gain, molette = Q, double-clic = gain et Q par défaut, "_u
                    "clic dans le vide = nouvelle bande, Alt-clic sur un point = éteindre la bande."_u);
    }

    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1); }
    float yDb (double db, juce::Rectangle<float> z) const { return z.getCentreY() - (float) (db / 24.0) * z.getHeight() * 0.45f; }
    double dbY (float y, juce::Rectangle<float> z) const { return (z.getCentreY() - y) / (z.getHeight() * 0.45f) * 24.0; }

    vox::BandeEq bande (int i) const
    {
        static const int pentes[3] = { 12, 24, 48 };
        const juce::String p = "eq" + juce::String (i + 1) + "_";
        auto& a = proc.apvts;
        vox::BandeEq b;
        b.on = valeur (a, p + "on") > 0.5f;
        b.type = (int) valeur (a, p + "type");
        b.f = valeur (a, p + "freq");
        b.g = valeur (a, p + "gain");
        b.q = valeur (a, p + "q");
        b.pente = pentes[juce::jlimit (0, 2, (int) valeur (a, p + "pente"))];
        b.dyn = valeur (a, p + "dyn") > 0.5f;
        b.plage = valeur (a, p + "plage");
        b.seuil = valeur (a, p + "seuil");
        return b;
    }
    juce::Point<float> point (int i, juce::Rectangle<float> z) const
    {
        const auto b = bande (i);
        Echelle e { z };
        const bool aGain = vox::estDynamique (b.type);
        return { e.x (b.f), yDb (aGain ? b.g : 0.0, z) };
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        Echelle e { z };
        grilleFrequences (g, e, z);
        for (int db : { -18, -12, -6, 0, 6, 12, 18 })
        {
            g.setColour (colours::line.withMultipliedAlpha (db == 0 ? 1.0f : 0.45f));
            g.drawHorizontalLine ((int) yDb (db, z), z.getX(), z.getRight());
            g.setColour (colours::dim);
            g.setFont (body (11.0f));
            g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (z.getRight() - 34, yDb (db, z) - 7, 30, 14),
                        juce::Justification::centredRight);
        }
        const double fs = proc.frequence.load();
        const bool on = valeur (proc.apvts, "eq_on") > 0.5f;
        vox::BandeEq bs[vox::nbBandesEq];
        for (int i = 0; i < vox::nbBandesEq; ++i)
            bs[i] = bande (i);
        juce::Path c, cd;
        for (float x = z.getX(); x <= z.getRight(); x += 2.0f)
        {
            const double f = e.f (x);
            double mag = 1, magD = 1;
            for (int i = 0; i < vox::nbBandesEq; ++i)
                if (bs[i].on)
                {
                    mag *= vox::reponseEq (bs[i], f, fs, bs[i].g);
                    const double gd = vox::estDynamique (bs[i].type) && bs[i].dyn ? proc.mesEq[(size_t) i].load() : bs[i].g;
                    magD *= vox::reponseEq (bs[i], f, fs, gd);
                }
            const float y = juce::jlimit (z.getY(), z.getBottom(), yDb (20 * std::log10 (std::max (mag, 1e-6)), z));
            const float yd = juce::jlimit (z.getY(), z.getBottom(), yDb (20 * std::log10 (std::max (magD, 1e-6)), z));
            if (x == z.getX())
            {
                c.startNewSubPath (x, y);
                cd.startNewSubPath (x, yd);
            }
            else
            {
                c.lineTo (x, y);
                cd.lineTo (x, yd);
            }
        }
        g.setColour (colours::text.withMultipliedAlpha (on ? 0.5f : 0.25f));
        g.strokePath (c, juce::PathStrokeType (1.0f));
        g.setColour (colours::accent.withMultipliedAlpha (on ? 1.0f : 0.35f));
        g.strokePath (cd, juce::PathStrokeType (m::stroke));
        const int sel = bandeChoisie();
        for (int i = 0; i < vox::nbBandesEq; ++i)
        {
            if (! bs[i].on)
                continue;
            const auto pt = point (i, z);
            g.setColour (colours::track (i).withMultipliedAlpha (on ? 1.0f : 0.35f));
            g.fillEllipse (pt.x - 6, pt.y - 6, 12, 12);
            if (i == sel)
            {
                g.setColour (colours::text);
                g.drawEllipse (pt.x - 9, pt.y - 9, 18, 18, 1.5f);
            }
            g.setColour (colours::background);
            g.setFont (caps (8.0f));
            g.drawText (juce::String (i + 1), juce::Rectangle<float> (pt.x - 6, pt.y - 6, 12, 12), juce::Justification::centred);
        }
    }

    int pres (juce::Point<float> pos) const
    {
        const auto z = zone();
        int best = -1;
        float bd = 14.0f;
        for (int i = 0; i < vox::nbBandesEq; ++i)
            if (bande (i).on)
            {
                const float d = point (i, z).getDistanceFrom (pos);
                if (d < bd)
                {
                    bd = d;
                    best = i;
                }
            }
        return best;
    }

    void mouseDown (const juce::MouseEvent& ev) override
    {
        auto& a = proc.apvts;
        const auto z = zone();
        Echelle e { z };
        tenue = pres (ev.position);
        if (tenue >= 0 && ev.mods.isAltDown())
        {
            const juce::String id = "eq" + juce::String (tenue + 1) + "_on";
            geste (a, id, true);
            regler (a, id, 0.0f);
            geste (a, id, false);
            tenue = -1;
            return;
        }
        if (tenue < 0)
        {
            for (int i = 0; i < vox::nbBandesEq; ++i)
                if (! bande (i).on)
                {
                    tenue = i;
                    const juce::String p = "eq" + juce::String (i + 1) + "_";
                    for (auto id : { "on", "type", "freq", "gain", "q" })
                        geste (a, p + id, true);
                    regler (a, p + "type", (float) vox::cloche);
                    regler (a, p + "freq", (float) e.f (ev.position.x));
                    regler (a, p + "gain", (float) dbY (ev.position.y, z));
                    regler (a, p + "q", 1.0f);
                    regler (a, p + "on", 1.0f);
                    for (auto id : { "on", "type", "q" })
                        geste (a, p + id, false);
                    choisirBande (i);
                    glisse = true;
                    return;
                }
            return;
        }
        choisirBande (tenue);
        const juce::String p = "eq" + juce::String (tenue + 1) + "_";
        geste (a, p + "freq", true);
        geste (a, p + "gain", true);
        glisse = true;
    }
    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (tenue < 0 || ! glisse)
            return;
        auto& a = proc.apvts;
        const auto z = zone();
        Echelle e { z };
        const juce::String p = "eq" + juce::String (tenue + 1) + "_";
        regler (a, p + "freq", (float) juce::jlimit (10.0, 20000.0, e.f (ev.position.x)));
        if (vox::estDynamique (bande (tenue).type))
            regler (a, p + "gain", (float) juce::jlimit (-30.0, 30.0, dbY (ev.position.y, z)));
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (tenue >= 0 && glisse)
        {
            const juce::String p = "eq" + juce::String (tenue + 1) + "_";
            geste (proc.apvts, p + "freq", false);
            geste (proc.apvts, p + "gain", false);
        }
        glisse = false;
        tenue = -1;
    }
    void mouseDoubleClick (const juce::MouseEvent& ev) override
    {
        const int i = pres (ev.position);
        if (i < 0)
            return;
        const juce::String p = "eq" + juce::String (i + 1) + "_";
        parDefaut (proc.apvts, p + "gain");
        parDefaut (proc.apvts, p + "q");
    }
    void mouseWheelMove (const juce::MouseEvent& ev, const juce::MouseWheelDetails& w) override
    {
        int i = pres (ev.position);
        if (i < 0)
            i = bandeChoisie();
        if (i < 0 || ! bande (i).on)
            return;
        const juce::String id = "eq" + juce::String (i + 1) + "_q";
        geste (proc.apvts, id, true);
        regler (proc.apvts, id, (float) juce::jlimit (0.1, 40.0, bande (i).q * std::exp (w.deltaY * 1.5)));
        geste (proc.apvts, id, false);
    }

private:
    PluginProcessor& proc;
    std::function<void (int)> choisirBande;
    std::function<int()> bandeChoisie;
    int tenue = -1;
    bool glisse = false;
};

class EcranDeEsser : public Ecran
{
public:
    EcranDeEsser (PluginProcessor& p) : proc (p) { setTooltip ("Bande éclairée : là où le de-esser agit. Orange : la baisse, fréquence par fréquence ; en bas, les S trouvés dans le temps."_u); }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        Echelle e { z };
        grilleFrequences (g, e, z);
        const float bas = valeur (proc.apvts, "ds_bas"), haut = valeur (proc.apvts, "ds_haut");
        const float x0 = e.x (std::min (bas, haut)), x1 = e.x (std::max (bas, haut));
        g.setColour (colours::line.withMultipliedAlpha (0.5f));
        g.fillRect (juce::Rectangle<float> (x0, z.getY(), x1 - x0, z.getHeight()));
        const float red = proc.mesDeEsser.load();
        histo[(size_t) pos] = red;
        pos = (pos + 1) % (int) histo.size();
        // reduction actuelle, comme une cloche inversee dans la bande
        const float rmax = std::max (6.0f, valeur (proc.apvts, "ds_reduction"));
        juce::Path p;
        const float y0 = z.getY() + 18;
        p.startNewSubPath (x0, y0);
        for (float x = x0; x <= x1; x += 2)
        {
            const float u = (x - x0) / std::max (1.0f, x1 - x0);
            const float d = red * std::sin (juce::MathConstants<float>::pi * u);
            p.lineTo (x, y0 + d / rmax * (z.getHeight() * 0.55f));
        }
        g.setColour (colours::accent);
        g.strokePath (p, juce::PathStrokeType (m::stroke));
        // historique en bas
        const float hb = z.getHeight() * 0.25f;
        for (size_t k = 0; k < histo.size(); ++k)
        {
            const float v = histo[(k + (size_t) pos) % histo.size()];
            const float x = z.getX() + z.getWidth() * (float) k / (float) histo.size();
            g.setColour (colours::accent.withMultipliedAlpha (0.8f));
            g.drawVerticalLine ((int) x, z.getBottom() - 20 - hb * std::min (1.0f, v / rmax), z.getBottom() - 20);
        }
        g.setColour (colours::text);
        g.setFont (body (13.0f));
        g.drawText ("Réduction "_u + juce::String (red, 1) + " dB", z.reduced (10).removeFromTop (18), juce::Justification::centredRight);
    }

private:
    PluginProcessor& proc;
    std::array<float, 240> histo {};
    int pos = 0;
};

class EcranComp : public Ecran
{
public:
    EcranComp (PluginProcessor& p) : proc (p) { setTooltip ("Réduction de chaque étage dans le temps (une couleur par étage), en dB."_u); }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        for (int k = 0; k < 3; ++k)
            hist[(size_t) k][(size_t) pos] = proc.mesComp[(size_t) k].load();
        pos = (pos + 1) % (int) hist[0].size();
        const float pleine = 24.0f;
        for (int db : { 3, 6, 12, 18 })
        {
            const float y = z.getY() + 12 + (z.getHeight() - 24) * db / pleine;
            g.setColour (colours::line.withMultipliedAlpha (0.5f));
            g.drawHorizontalLine ((int) y, z.getX() + 36, z.getRight());
            g.setColour (colours::dim);
            g.setFont (body (11.0f));
            g.drawText ("-" + juce::String (db), juce::Rectangle<float> (z.getX() + 4, y - 7, 30, 14), juce::Justification::centredLeft);
        }
        for (int k = 0; k < 3; ++k)
        {
            juce::Path p;
            const size_t n = hist[0].size();
            for (size_t i = 0; i < n; ++i)
            {
                const float v = hist[(size_t) k][(i + (size_t) pos) % n];
                const float x = z.getX() + 36 + (z.getWidth() - 40) * (float) i / (float) (n - 1);
                const float y = z.getY() + 12 + (z.getHeight() - 24) * std::min (1.0f, v / pleine);
                if (i == 0)
                    p.startNewSubPath (x, y);
                else
                    p.lineTo (x, y);
            }
            g.setColour (colours::track (k));
            g.strokePath (p, juce::PathStrokeType (m::stroke));
            g.setFont (caps (9.0f));
            g.drawText ("ÉTAGE "_u + juce::String (k + 1) + "  -" + juce::String (proc.mesComp[(size_t) k].load(), 1) + " dB",
                        juce::Rectangle<float> (z.getRight() - 150, z.getY() + 8 + 14 * k, 140, 14), juce::Justification::centredRight);
        }
    }

private:
    PluginProcessor& proc;
    std::array<std::array<float, 200>, 3> hist {};
    int pos = 0;
};

class EcranMulti : public Ecran
{
public:
    EcranMulti (PluginProcessor& p, std::function<void (int)> choisir, std::function<int()> choisie)
        : proc (p), choisirBande (std::move (choisir)), bandeChoisie (std::move (choisie))
    {
        setTooltip ("Multibande : clic dans une bande = la choisir, glisser un trait = déplacer la coupure, double-clic sur un trait = coupure par défaut. "_u
                    "Barre blanche = gain de la bande, orange = ce que la dynamique ajoute ou retire."_u);
    }
    int bandes() const { return (int) valeur (proc.apvts, "mb_bandes") + 1; }
    float coupure (int k) const { return valeur (proc.apvts, "mb_coup" + juce::String (k + 1)); }
    float yDb (float db, juce::Rectangle<float> z) const { return z.getCentreY() - db / 24.0f * z.getHeight() * 0.42f; }

    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        Echelle e { z };
        grilleFrequences (g, e, z);
        const int n = bandes();
        const bool on = valeur (proc.apvts, "mb_on") > 0.5f;
        g.setColour (colours::line);
        g.drawHorizontalLine ((int) yDb (0, z), z.getX(), z.getRight());
        float xg = z.getX();
        for (int b = 0; b < n; ++b)
        {
            const float xd = b < n - 1 ? e.x (coupure (b)) : z.getRight();
            const juce::String p = "mb" + juce::String (b + 1) + "_";
            const float gain = valeur (proc.apvts, p + "gain"), dyn = proc.mesMb[(size_t) b].load();
            const bool actif = valeur (proc.apvts, p + "on") > 0.5f;
            const auto col = juce::Rectangle<float> (xg + 3, z.getY(), xd - xg - 6, z.getHeight());
            if (b == bandeChoisie())
            {
                g.setColour (colours::line.withMultipliedAlpha (0.45f));
                g.fillRect (col);
            }
            const float a = (on && actif) ? 1.0f : 0.35f;
            g.setColour (colours::text.withMultipliedAlpha (a));
            g.fillRect (juce::Rectangle<float> (col.getX() + 6, yDb (gain, z) - 1, col.getWidth() - 12, 2));
            const float y0 = yDb (gain, z), y1 = yDb (gain + dyn, z);
            g.setColour (colours::accent.withMultipliedAlpha (a));
            g.fillRect (juce::Rectangle<float> (col.getCentreX() - 6, std::min (y0, y1), 12, std::abs (y1 - y0) + 1));
            g.setColour (colours::dim);
            g.setFont (caps (9.0f));
            g.drawText (juce::String (b + 1) + (valeur (proc.apvts, p + "solo") > 0.5f ? " SOLO" : ""),
                        juce::Rectangle<float> (col.getX(), z.getY() + 6, col.getWidth(), 14), juce::Justification::centred);
            if (b < n - 1)
            {
                g.setColour (b == survol ? colours::accent : colours::text.withMultipliedAlpha (0.7f));
                g.drawLine (xd, z.getY(), xd, z.getBottom(), 1.5f);
            }
            xg = xd;
        }
    }

    int traitPres (float x) const
    {
        Echelle e { getLocalBounds().toFloat().reduced (1) };
        for (int k = 0; k < bandes() - 1; ++k)
            if (std::abs (e.x (coupure (k)) - x) < 6.0f)
                return k;
        return -1;
    }
    int bandeA (float x) const
    {
        Echelle e { getLocalBounds().toFloat().reduced (1) };
        const int n = bandes();
        for (int k = 0; k < n - 1; ++k)
            if (x < e.x (coupure (k)))
                return k;
        return n - 1;
    }
    void mouseMove (const juce::MouseEvent& ev) override { survol = traitPres (ev.position.x); }
    void mouseExit (const juce::MouseEvent&) override { survol = -1; }
    void mouseDown (const juce::MouseEvent& ev) override
    {
        tenu = traitPres (ev.position.x);
        if (tenu >= 0)
            geste (proc.apvts, "mb_coup" + juce::String (tenu + 1), true);
        else
            choisirBande (bandeA (ev.position.x));
    }
    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (tenu < 0)
            return;
        Echelle e { getLocalBounds().toFloat().reduced (1) };
        regler (proc.apvts, "mb_coup" + juce::String (tenu + 1), (float) juce::jlimit (30.0, 16000.0, e.f (ev.position.x)));
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (tenu >= 0)
            geste (proc.apvts, "mb_coup" + juce::String (tenu + 1), false);
        tenu = -1;
    }
    void mouseDoubleClick (const juce::MouseEvent& ev) override
    {
        const int k = traitPres (ev.position.x);
        if (k >= 0)
            parDefaut (proc.apvts, "mb_coup" + juce::String (k + 1));
    }

private:
    PluginProcessor& proc;
    std::function<void (int)> choisirBande;
    std::function<int()> bandeChoisie;
    int tenu = -1, survol = -1;
};

class EcranDoubleur : public Ecran
{
public:
    EcranDoubleur (PluginProcessor& p) : proc (p) { setTooltip ("Doubleur : au centre la lead, à gauche et à droite ses deux copies (écart = largeur, taille = volume)."_u); }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double t) override
    {
        const bool on = valeur (proc.apvts, "db_on") > 0.5f;
        const float larg = valeur (proc.apvts, "db_largeur") / 100.0f, vol = valeur (proc.apvts, "db_volume");
        const float varia = valeur (proc.apvts, "db_variation") / 100.0f;
        const float s = z.getHeight() * 0.45f;
        dessinerTete (g, { z.getCentreX(), z.getCentreY() + 0.1f * s }, s, colours::accent);
        const float taille = s * juce::jmap (vol, -36.0f, 0.0f, 0.35f, 0.9f);
        for (int c = 0; c < 2; ++c)
        {
            const float sg = c ? 1.0f : -1.0f;
            const float d = (float) std::sin (t * (0.7 + 0.3 * c) + c) * 6.0f * varia;
            const float x = z.getCentreX() + sg * (0.12f + 0.33f * larg) * z.getWidth() + d;
            dessinerTete (g, { x, z.getCentreY() + 0.12f * s }, taille, colours::text, on ? 0.8f : 0.3f);
        }
        g.setColour (colours::dim);
        g.setFont (caps (9.0f));
        g.drawText ("G", z.reduced (12).removeFromLeft (20), juce::Justification::centredLeft);
        g.drawText ("D", z.reduced (12).removeFromRight (20), juce::Justification::centredRight);
    }

private:
    PluginProcessor& proc;
};

class EcranScene : public Ecran
{
public:
    EcranScene (PluginProcessor& p, std::function<void (int)> choisir, std::function<int()> choisie)
        : proc (p), choisirVoix (std::move (choisir)), voixChoisie (std::move (choisie))
    {
        setTooltip ("Placement : chaque tête est une voix. Gauche / droite = sa place dans la stéréo, haut / bas = son volume. "_u
                    "Double-clic = place et volume par défaut. La lead (orange) reste au centre."_u);
    }
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (28, 22); }
    float xPan (float pan, juce::Rectangle<float> z) const { return z.getCentreX() + pan * z.getWidth() * 0.5f; }
    float yVol (float db, juce::Rectangle<float> z) const { return z.getY() + (6.0f - db) / 54.0f * z.getHeight(); }
    juce::Point<float> tete (int v) const
    {
        const auto z = zone();
        const juce::String p = juce::String ("h") + minuscules[v] + "_";
        return { xPan (valeur (proc.apvts, p + "pan"), z), yVol (valeur (proc.apvts, p + "volume"), z) };
    }
    void draw (juce::Graphics& g, juce::Rectangle<float> zz, double) override
    {
        const auto z = zone();
        g.setColour (colours::line.withMultipliedAlpha (0.6f));
        g.drawVerticalLine ((int) z.getCentreX(), zz.getY(), zz.getBottom());
        for (int db : { 0, -12, -24, -36 })
        {
            g.setColour (colours::line.withMultipliedAlpha (0.35f));
            g.drawHorizontalLine ((int) yVol ((float) db, z), zz.getX(), zz.getRight());
            g.setColour (colours::dim);
            g.setFont (body (11.0f));
            g.drawText (juce::String (db) + " dB", juce::Rectangle<float> (zz.getX() + 4, yVol ((float) db, z) - 14, 60, 12), juce::Justification::centredLeft);
        }
        g.setFont (caps (9.0f));
        g.drawText ("G", zz.reduced (8).removeFromBottom (14), juce::Justification::centredLeft);
        g.drawText ("D", zz.reduced (8).removeFromBottom (14), juce::Justification::centredRight);
        // la lead, au centre, en haut
        juce::Path tri;
        const float cx = z.getCentreX(), ty = zz.getY() + 6;
        tri.addTriangle (cx - 7, ty, cx + 7, ty, cx, ty + 10);
        g.setColour (colours::accent);
        g.fillPath (tri);
        g.setFont (caps (9.0f));
        g.drawText ("LEAD", juce::Rectangle<float> (cx + 10, ty - 2, 60, 14), juce::Justification::centredLeft);
        const bool modOn = valeur (proc.apvts, "harm_on") > 0.5f;
        for (int v = 0; v < 4; ++v)
        {
            const juce::String p = juce::String ("h") + minuscules[v] + "_";
            const bool on = valeur (proc.apvts, p + "on") > 0.5f && modOn;
            const auto c = tete (v);
            const float niv = juce::jlimit (0.0f, 1.0f, proc.mesVoix[(size_t) v].load() * 3.0f);
            if (on && niv > 0.01f)
            {
                g.setColour (colours::track (v + 1).withMultipliedAlpha (0.25f));
                g.fillEllipse (c.x - 18 - 10 * niv, c.y - 22 - 10 * niv, 36 + 20 * niv, 36 + 20 * niv);
            }
            dessinerTete (g, c, 30.0f, colours::track (v + 1), on ? 1.0f : 0.35f);
            g.setColour (v == voixChoisie() ? colours::text : colours::dim);
            g.setFont (caps (10.0f));
            g.drawText (lettres[v], juce::Rectangle<float> (c.x - 10, c.y + 12, 20, 14), juce::Justification::centred);
        }
    }
    int pres (juce::Point<float> pos) const
    {
        int best = -1;
        float bd = 26.0f;
        for (int v = 0; v < 4; ++v)
        {
            const float d = tete (v).getDistanceFrom (pos);
            if (d < bd)
            {
                bd = d;
                best = v;
            }
        }
        return best;
    }
    void mouseDown (const juce::MouseEvent& ev) override
    {
        tenue = pres (ev.position);
        if (tenue < 0)
            return;
        choisirVoix (tenue);
        const juce::String p = juce::String ("h") + minuscules[tenue] + "_";
        geste (proc.apvts, p + "pan", true);
        geste (proc.apvts, p + "volume", true);
        decal = ev.position - tete (tenue);
    }
    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (tenue < 0)
            return;
        const auto z = zone();
        const auto pos = ev.position - decal;
        const juce::String p = juce::String ("h") + minuscules[tenue] + "_";
        regler (proc.apvts, p + "pan", juce::jlimit (-1.0f, 1.0f, (pos.x - z.getCentreX()) / (z.getWidth() * 0.5f)));
        regler (proc.apvts, p + "volume", juce::jlimit (-48.0f, 6.0f, 6.0f - (pos.y - z.getY()) / z.getHeight() * 54.0f));
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (tenue >= 0)
        {
            const juce::String p = juce::String ("h") + minuscules[tenue] + "_";
            geste (proc.apvts, p + "pan", false);
            geste (proc.apvts, p + "volume", false);
        }
        tenue = -1;
    }
    void mouseDoubleClick (const juce::MouseEvent& ev) override
    {
        const int v = pres (ev.position);
        if (v < 0)
            return;
        const juce::String p = juce::String ("h") + minuscules[v] + "_";
        parDefaut (proc.apvts, p + "pan");
        parDefaut (proc.apvts, p + "volume");
    }

private:
    PluginProcessor& proc;
    std::function<void (int)> choisirVoix;
    std::function<int()> voixChoisie;
    int tenue = -1;
    juce::Point<float> decal;
};

class EcranReverbe : public Ecran
{
public:
    EcranReverbe (PluginProcessor& p) : proc (p)
    {
        const char* ids[5] = { "rv_lead", "ha_envoi", "hb_envoi", "hc_envoi", "hd_envoi" };
        for (int k = 0; k < 5; ++k)
        {
            auto& f = faders[(size_t) k];
            f.setSliderStyle (juce::Slider::LinearVertical);
            f.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 56, 16);
            f.setTextValueSuffix (" %");
            f.setTooltip (k == 0 ? "Envoi de la lead dans la réverbe (0 à 100 %). Double-clic : valeur par défaut."_u
                                 : "Envoi de la voix "_u + juce::String (lettres[k - 1]) + " dans la réverbe, après son volume. Double-clic : valeur par défaut."_u);
            addAndMakeVisible (f);
            atts[(size_t) k] = std::make_unique<Apvts::SliderAttachment> (proc.apvts, ids[k], f);
        }
        setTooltip ("Réverbe : enveloppe de la queue (pré-délai, decay) et mixeur d'envois."_u);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (12).removeFromLeft (5 * 64);
        r.removeFromTop (18);
        for (auto& f : faders)
            f.setBounds (r.removeFromLeft (64).reduced (6, 0));
    }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        auto r = z.reduced (12);
        auto mix = r.removeFromLeft (5 * 64);
        g.setFont (caps (9.0f));
        for (int k = 0; k < 5; ++k)
        {
            g.setColour (k == 0 ? colours::accent : colours::track (k));
            g.drawText (k == 0 ? juce::String ("LEAD") : juce::String (lettres[k - 1]), mix.removeFromLeft (64).removeFromTop (14),
                        juce::Justification::centred);
        }
        r.removeFromLeft (24);
        const float decay = valeur (proc.apvts, "rv_decay"), pre = valeur (proc.apvts, "rv_predelai") / 1000.0f;
        const float duree = std::max (2.0f, pre + decay * 1.2f);
        juce::Path p;
        const float y0 = r.getBottom() - 16, hh = r.getHeight() - 40;
        p.startNewSubPath (r.getX(), y0);
        for (float x = r.getX(); x <= r.getRight(); x += 2)
        {
            const float tt = (x - r.getX()) / r.getWidth() * duree;
            const float v = tt < pre ? 0.0f : std::pow (10.0f, -3.0f * (tt - pre) / decay);
            p.lineTo (x, y0 - hh * v);
        }
        const bool on = valeur (proc.apvts, "rv_on") > 0.5f;
        g.setColour (colours::accent.withMultipliedAlpha (on ? 1.0f : 0.35f));
        g.strokePath (p, juce::PathStrokeType (m::stroke));
        g.setColour (colours::line);
        g.drawHorizontalLine ((int) y0, r.getX(), r.getRight());
        g.setColour (colours::dim);
        g.setFont (body (11.0f));
        g.drawText ("0 s", juce::Rectangle<float> (r.getX(), y0 + 2, 40, 14), juce::Justification::centredLeft);
        g.drawText (juce::String (duree, 1) + " s", juce::Rectangle<float> (r.getRight() - 50, y0 + 2, 50, 14), juce::Justification::centredRight);
        const float wet = proc.mesReverbe.load();
        g.setColour (colours::text);
        g.setFont (body (13.0f));
        g.drawText ("Retour "_u + juce::String (juce::Decibels::gainToDecibels (wet, -90.0f), 0) + " dBFS", r.removeFromTop (18),
                    juce::Justification::centredRight);
    }

private:
    PluginProcessor& proc;
    std::array<juce::Slider, 5> faders;
    std::array<std::unique_ptr<Apvts::SliderAttachment>, 5> atts;
};

//==============================================================================
class Editeur : public juce::Component, private juce::Timer
{
public:
    explicit Editeur (PluginProcessor& p) : proc (p), a (p.apvts)
    {
        for (int i = 0; i < nbPages; ++i)
        {
            tuiles[(size_t) i] = std::make_unique<Tuile> (*this, i, a);
            addAndMakeVisible (*tuiles[(size_t) i]);
        }
        ecranTune = std::make_unique<EcranTune> (p);
        ecranEq = std::make_unique<EcranEq> (p, [this] (int i) { choisirEq (i); }, [this] { return selEq; });
        ecranDs = std::make_unique<EcranDeEsser> (p);
        ecranCp = std::make_unique<EcranComp> (p);
        ecranMb = std::make_unique<EcranMulti> (p, [this] (int i) { choisirMb (i); }, [this] { return selMb; });
        ecranDb = std::make_unique<EcranDoubleur> (p);
        ecranHa = std::make_unique<EcranScene> (p, [this] (int i) { choisirVoix (i); }, [this] { return selVoix; });
        ecranRv = std::make_unique<EcranReverbe> (p);
        ecrans = { ecranTune.get(), ecranEq.get(), ecranDs.get(), ecranCp.get(), ecranMb.get(), ecranDb.get(), ecranHa.get(), ecranRv.get() };
        for (auto* e : ecrans)
            addChildComponent (e);

        // Tune
        tonique.lier (a, "tune_tonique");
        gamme.lier (a, "tune_gamme");
        tVitesse.lier (a, "tune_vitesse");
        tVibrato.lier (a, "tune_vibrato");
        tForce.lier (a, "tune_force");
        tTolerance.lier (a, "tune_tolerance");
        tFormant.lier (a, "tune_formant");
        tTranspo.lier (a, "tune_transpo");
        page[0] = { &tonique.boite, &gamme.boite, &tVitesse.knob, &tVibrato.knob, &tForce.knob, &tTolerance.knob, &tFormant.knob, &tTranspo.knob };

        // EQ
        for (int i = 0; i < vox::nbBandesEq; ++i)
        {
            auto& b = selsEq[(size_t) i];
            b.setButtonText (juce::String (i + 1));
            b.setTooltip ("Choisir la bande "_u + juce::String (i + 1) + " (ses réglages s'affichent à côté)."_u);
            b.onClick = [this, i] { choisirEq (i); };
            page[1].push_back (&b);
        }
        eqSortie.lier (a, "eq_sortie");
        page[1].insert (page[1].end(), { &eqOn.bouton, &eqDyn.bouton, &eqType.boite, &eqPente.boite, &eqFreq.knob, &eqGain.knob, &eqQ.knob,
                                         &eqPlage.knob, &eqSeuil.knob, &eqSortie.knob });

        // De-esser
        dsBas.lier (a, "ds_bas");
        dsHaut.lier (a, "ds_haut");
        dsSeuil.lier (a, "ds_seuil");
        dsReduction.lier (a, "ds_reduction");
        dsLarge.lier (a, "ds_large");
        dsDelta.lier (a, "ds_delta");
        page[2] = { &dsLarge.bouton, &dsDelta.bouton, &dsBas.knob, &dsHaut.knob, &dsSeuil.knob, &dsReduction.knob };

        // Comp
        for (int i = 0; i < 3; ++i)
        {
            auto& b = selsCp[(size_t) i];
            b.setButtonText ("Étage "_u + juce::String (i + 1));
            b.setTooltip ("Choisir l'étage "_u + juce::String (i + 1) + " (type, seuil, ratio, vitesse)."_u);
            b.onClick = [this, i] { choisirCp (i); };
            page[3].push_back (&b);
        }
        cpAuto.lier (a, "cp_auto");
        cpEntree.lier (a, "cp_entree");
        cpMix.lier (a, "cp_mix");
        cpSortie.lier (a, "cp_sortie");
        page[3].insert (page[3].end(), { &cpType.boite, &cpAuto.bouton, &cpSeuil.knob, &cpRatio.knob, &cpVitesse.knob, &cpEntree.knob, &cpMix.knob, &cpSortie.knob });

        // Multibande
        mbBandes.lier (a, "mb_bandes");
        for (int i = 0; i < vox::mbMax; ++i)
        {
            auto& b = selsMb[(size_t) i];
            b.setButtonText (juce::String (i + 1));
            b.setTooltip ("Choisir la bande "_u + juce::String (i + 1) + ".");
            b.onClick = [this, i] { choisirMb (i); };
            page[4].push_back (&b);
        }
        mbEntree.lier (a, "mb_entree");
        mbSortie.lier (a, "mb_sortie");
        mbQuantite.lier (a, "mb_quantite");
        page[4].insert (page[4].end(), { &mbBandes.boite, &mbOn.bouton, &mbSolo.bouton, &mbGain.knob, &mbSeuil.knob, &mbRatio.knob, &mbSeuilH.knob,
                                         &mbRatioH.knob, &mbMaxH.knob, &mbVitesse.knob, &mbEntree, &mbSortie, &mbQuantite });

        // Doubleur
        dbVolume.lier (a, "db_volume");
        dbLargeur.lier (a, "db_largeur");
        dbEcart.lier (a, "db_ecart");
        dbDesaccord.lier (a, "db_desaccord");
        dbVariation.lier (a, "db_variation");
        page[5] = { &dbVolume.knob, &dbLargeur.knob, &dbEcart.knob, &dbDesaccord.knob, &dbVariation.knob };

        // Harmonies
        for (int i = 0; i < 4; ++i)
        {
            auto& b = selsVoix[(size_t) i];
            b.setButtonText (lettres[i]);
            b.setTooltip ("Choisir la voix "_u + juce::String (lettres[i]) + ".");
            b.onClick = [this, i] { choisirVoix (i); };
            page[6].push_back (&b);
        }
        haSeules.lier (a, "harm_seules");
        page[6].insert (page[6].end(), { &hOn.bouton, &hDegre.boite, &haSeules.bouton, &hVolume.knob, &hPan.knob, &hFormant.knob, &hHumain.knob,
                                         &hLc.knob, &hHc.knob });

        // Reverbe
        rvDecay.lier (a, "rv_decay");
        rvTaille.lier (a, "rv_taille");
        rvPredelai.lier (a, "rv_predelai");
        rvDiffusion.lier (a, "rv_diffusion");
        rvAmorti.lier (a, "rv_amorti");
        rvGraves.lier (a, "rv_graves");
        rvLargeur.lier (a, "rv_largeur");
        rvRetour.lier (a, "rv_retour");
        rvPremieres.lier (a, "rv_premieres");
        rvProfondeur.lier (a, "rv_profondeur");
        rvVitMod.lier (a, "rv_vitmod");
        rvFocusBas.lier (a, "rv_focusbas");
        rvFocusHaut.lier (a, "rv_focushaut");
        page[7] = { &rvDecay.knob, &rvTaille.knob, &rvPredelai.knob, &rvDiffusion.knob, &rvAmorti.knob, &rvGraves.knob, &rvLargeur.knob,
                    &rvRetour.knob, &rvPremieres, &rvProfondeur, &rvVitMod, &rvFocusBas, &rvFocusHaut };

        sortie.lier (a, "sortie");
        addAndMakeVisible (sortie.knob);

        for (auto& pg : page)
            for (auto* c : pg)
                addChildComponent (c);

        choisirEq (0);
        choisirCp (0);
        choisirMb (0);
        choisirVoix (0);
        montrer (juce::jlimit (0, nbPages - 1, proc.page.load()));
        startTimerHz (15);
    }

    void montrer (int pg)
    {
        courante = pg;
        proc.page = pg;
        for (int i = 0; i < nbPages; ++i)
        {
            tuiles[(size_t) i]->choisie = i == pg;
            ecrans[(size_t) i]->setVisible (i == pg);
            for (auto* c : page[(size_t) i])
                c->setVisible (i == pg);
        }
        resized();
        repaint();
    }

    void choisirEq (int i)
    {
        selEq = i;
        const juce::String p = "eq" + juce::String (i + 1) + "_";
        eqOn.lier (a, p + "on");
        eqDyn.lier (a, p + "dyn");
        eqType.lier (a, p + "type");
        eqPente.lier (a, p + "pente");
        eqFreq.lier (a, p + "freq");
        eqGain.lier (a, p + "gain");
        eqQ.lier (a, p + "q");
        eqPlage.lier (a, p + "plage");
        eqSeuil.lier (a, p + "seuil");
        for (int k = 0; k < vox::nbBandesEq; ++k)
            selsEq[(size_t) k].setToggleState (k == i, juce::dontSendNotification);
    }
    void choisirCp (int i)
    {
        selCp = i;
        const juce::String p = "cp" + juce::String (i + 1) + "_";
        cpType.lier (a, p + "type");
        cpSeuil.lier (a, p + "seuil");
        cpRatio.lier (a, p + "ratio");
        cpVitesse.lier (a, p + "vitesse");
        for (int k = 0; k < 3; ++k)
            selsCp[(size_t) k].setToggleState (k == i, juce::dontSendNotification);
    }
    void choisirMb (int i)
    {
        selMb = i;
        const juce::String p = "mb" + juce::String (i + 1) + "_";
        mbOn.lier (a, p + "on");
        mbSolo.lier (a, p + "solo");
        mbGain.lier (a, p + "gain");
        mbSeuil.lier (a, p + "seuil");
        mbRatio.lier (a, p + "ratio");
        mbSeuilH.lier (a, p + "seuilh");
        mbRatioH.lier (a, p + "ratioh");
        mbMaxH.lier (a, p + "maxh");
        mbVitesse.lier (a, p + "vitesse");
        for (int k = 0; k < vox::mbMax; ++k)
            selsMb[(size_t) k].setToggleState (k == i, juce::dontSendNotification);
    }
    void choisirVoix (int i)
    {
        selVoix = i;
        const juce::String p = juce::String ("h") + minuscules[i] + "_";
        hOn.lier (a, p + "on");
        hDegre.lier (a, p + "degre");
        hVolume.lier (a, p + "volume");
        hPan.lier (a, p + "pan");
        hFormant.lier (a, p + "formant");
        hHumain.lier (a, p + "humain");
        hLc.lier (a, p + "lc");
        hHc.lier (a, p + "hc");
        hOn.bouton.setButtonText ("Voix "_u + juce::String (lettres[i]));
        for (int k = 0; k < 4; ++k)
            selsVoix[(size_t) k].setToggleState (k == i, juce::dontSendNotification);
    }

    void paint (juce::Graphics& g) override
    {
        if (! panneau.isEmpty())
            drawPanel (g, panneau, panneauTitre);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (m::margin, 0);
        r.removeFromTop (m::gap);
        auto ligneTuiles = r.removeFromTop (64);
        sortie.knob.setBounds (ligneTuiles.removeFromRight (84).withY (ligneTuiles.getY() - 4).withHeight (64 + m::gap));
        ligneTuiles.removeFromRight (m::gap);
        const int lt = (ligneTuiles.getWidth() - (nbPages - 1) * 8) / nbPages;
        for (int i = 0; i < nbPages; ++i)
        {
            tuiles[(size_t) i]->setBounds (ligneTuiles.removeFromLeft (lt));
            ligneTuiles.removeFromLeft (8);
        }
        r.removeFromTop (m::gap);
        auto bas = r.removeFromBottom (m::knobHeight + m::gap);
        bas.removeFromBottom (m::gap);
        panneau = {};
        panneauTitre = {};
        auto ecran = r;
        if (courante == 4 || courante == 7)
        {
            panneau = ecran.removeFromRight (300);
            ecran.removeFromRight (m::gap);
            panneauTitre = courante == 4 ? "Multibande"_u : "Réglages fins"_u;
        }
        ecrans[(size_t) courante]->setBounds (ecran);
        auto pan = panneau.reduced (12).withTrimmedTop (22);
        auto colonne = [&] (int w) {
            auto c = bas.removeFromLeft (w);
            bas.removeFromLeft (m::gap);
            return c;
        };
        auto rang = [] (juce::Rectangle<int>& c) {
            auto l = c.removeFromTop (m::row);
            c.removeFromTop (4);
            return l;
        };
        auto potards = [&] (std::initializer_list<Potard*> ps) {
            for (auto* p : ps)
            {
                p->knob.setBounds (bas.removeFromLeft (m::knobWidth));
                bas.removeFromLeft (m::gap / 2);
            }
        };
        auto boutons = [] (juce::Rectangle<int> l, auto& tab) {
            const int n = (int) tab.size(), w = (l.getWidth() - (n - 1) * 3) / n;
            for (auto& b : tab)
            {
                b.setBounds (l.removeFromLeft (w));
                l.removeFromLeft (3);
            }
        };
        switch (courante)
        {
            case 0:
            {
                auto c = colonne (190);
                c.removeFromTop (16);
                tonique.boite.setBounds (rang (c));
                gamme.boite.setBounds (rang (c));
                potards ({ &tVitesse, &tVibrato, &tForce, &tTolerance, &tFormant, &tTranspo });
                break;
            }
            case 1:
            {
                auto c = colonne (232);
                boutons (rang (c), selsEq);
                auto l = rang (c);
                eqOn.bouton.setBounds (l.removeFromLeft (l.getWidth() / 2));
                eqDyn.bouton.setBounds (l);
                eqType.boite.setBounds (rang (c));
                eqPente.boite.setBounds (rang (c));
                potards ({ &eqFreq, &eqGain, &eqQ, &eqPlage, &eqSeuil, &eqSortie });
                break;
            }
            case 2:
            {
                auto c = colonne (150);
                c.removeFromTop (16);
                dsLarge.bouton.setBounds (rang (c));
                dsDelta.bouton.setBounds (rang (c));
                potards ({ &dsBas, &dsHaut, &dsSeuil, &dsReduction });
                break;
            }
            case 3:
            {
                auto c = colonne (232);
                boutons (rang (c), selsCp);
                cpType.boite.setBounds (rang (c));
                cpAuto.bouton.setBounds (rang (c));
                potards ({ &cpSeuil, &cpRatio, &cpVitesse });
                bas.removeFromLeft (m::gap);
                potards ({ &cpEntree, &cpMix, &cpSortie });
                break;
            }
            case 4:
            {
                auto c = colonne (170);
                mbBandes.boite.setBounds (rang (c));
                boutons (rang (c), selsMb);
                auto l = rang (c);
                mbOn.bouton.setBounds (l.removeFromLeft (l.getWidth() / 2));
                mbSolo.bouton.setBounds (l);
                potards ({ &mbGain, &mbSeuil, &mbRatio, &mbSeuilH, &mbRatioH, &mbMaxH, &mbVitesse });
                for (auto* li : { &mbEntree, &mbSortie, &mbQuantite })
                {
                    li->setBounds (pan.removeFromTop (m::row));
                    pan.removeFromTop (8);
                }
                break;
            }
            case 5: potards ({ &dbVolume, &dbLargeur, &dbEcart, &dbDesaccord, &dbVariation }); break;
            case 6:
            {
                auto c = colonne (190);
                boutons (rang (c), selsVoix);
                hOn.bouton.setBounds (rang (c));
                hDegre.boite.setBounds (rang (c));
                haSeules.bouton.setBounds (rang (c));
                potards ({ &hVolume, &hPan, &hFormant, &hHumain, &hLc, &hHc });
                break;
            }
            default:
            {
                potards ({ &rvDecay, &rvTaille, &rvPredelai, &rvDiffusion, &rvAmorti, &rvGraves, &rvLargeur, &rvRetour });
                for (auto* li : { &rvPremieres, &rvProfondeur, &rvVitMod, &rvFocusBas, &rvFocusHaut })
                {
                    li->setBounds (pan.removeFromTop (m::row));
                    pan.removeFromTop (8);
                }
                break;
            }
        }
    }

    juce::String pied() const
    {
        const double lat = proc.getLatencySamples() / std::max (1.0, proc.frequence.load()) * 1000.0;
        const float lim = proc.mesLimiteur.load();
        return "Latence "_u + juce::String (lat, 0) + " ms (compensée par le DAW)"
               + (lim > 0.5f ? "   ·   limiteur -"_u + juce::String (lim, 1) + " dB" : juce::String())
               + "   ·   double-clic = valeur par défaut"_u;
    }

private:
    void timerCallback() override
    {
        for (auto& t : tuiles)
            t->repaint();
        if (auto* parent = getParentComponent())
            parent->repaint (parent->getLocalBounds().removeFromBottom (m::footer));
    }

    PluginProcessor& proc;
    Apvts& a;
    int courante = 0, selEq = 0, selCp = 0, selMb = 0, selVoix = 0;
    std::array<std::unique_ptr<Tuile>, nbPages> tuiles;
    std::unique_ptr<EcranTune> ecranTune;
    std::unique_ptr<EcranEq> ecranEq;
    std::unique_ptr<EcranDeEsser> ecranDs;
    std::unique_ptr<EcranComp> ecranCp;
    std::unique_ptr<EcranMulti> ecranMb;
    std::unique_ptr<EcranDoubleur> ecranDb;
    std::unique_ptr<EcranScene> ecranHa;
    std::unique_ptr<EcranReverbe> ecranRv;
    std::array<juce::Component*, nbPages> ecrans {};
    std::array<std::vector<juce::Component*>, nbPages> page;
    juce::Rectangle<int> panneau;
    juce::String panneauTitre;

    Potard sortie { "Sortie", "Niveau final de Droz Vox (lead, harmonies et réverbe), avant le limiteur de sécurité. Double-clic : valeur par défaut."_u, " dB" };

    // Tune
    Menu tonique { "Tonique : la note de base de la gamme."_u }, gamme { "Gamme : les notes vers lesquelles la voix est ramenée."_u };
    Potard tVitesse { "Vitesse", "Temps pour rejoindre la note juste. 0 = effet robot, 40 à 120 = correction pop, au-delà = discret. Double-clic : valeur par défaut."_u, " ms" };
    Potard tVibrato { "Vibrato", "Part du vibrato d'origine gardée. 0 = voix figée sur la note. Double-clic : valeur par défaut."_u, " %" };
    Potard tForce { "Force", "Quantité de correction : 100 = jusqu'à la note juste, 0 = rien. Double-clic : valeur par défaut."_u, " %" };
    Potard tTolerance { "Tolérance"_u, "Écart en cents laissé tel quel : une note presque juste n'est pas touchée. Double-clic : valeur par défaut."_u, " ct" };
    Potard tFormant { "Formant", "Timbre sans changer la note : négatif = plus sombre, positif = plus clair et plus petit. Double-clic : valeur par défaut."_u, " dt" };
    Potard tTranspo { "Transpo", "Transposition de la lead en demi-tons, après la correction. Double-clic : valeur par défaut."_u, " dt" };

    // EQ
    std::array<juce::TextButton, vox::nbBandesEq> selsEq;
    Case eqOn { "Allumée"_u, "Allume ou éteint la bande choisie."_u }, eqDyn { "Dynamique", "Bande dynamique : au-dessus du Seuil, le gain va vers gain + Plage (cloche et plateaux)."_u };
    Menu eqType { "Type de la bande : cloche, plateaux, coupe-bas / coupe-haut, coupe-bande."_u }, eqPente { "Pente des coupes : 12, 24 ou 48 dB par octave."_u };
    Potard eqFreq { "Fréquence"_u, "Fréquence de la bande. Double-clic : valeur par défaut."_u, " Hz" };
    Potard eqGain { "Gain", "Gain de la bande (cloche et plateaux). Double-clic : valeur par défaut."_u, " dB" };
    Potard eqQ { "Q", "Largeur : petit Q = large, grand Q = étroit. Sur une coupe : la résonance. Double-clic : valeur par défaut."_u };
    Potard eqPlage { "Plage", "Bande dynamique : jusqu'où le gain bouge quand ça déborde (négatif = se creuse). Double-clic : valeur par défaut."_u, " dB" };
    Potard eqSeuil { "Seuil", "Bande dynamique : niveau à partir duquel elle agit. Double-clic : valeur par défaut."_u, " dB" };
    Potard eqSortie { "Sortie", "Niveau de sortie de l'EQ. Double-clic : valeur par défaut."_u, " dB" };

    // De-esser
    Potard dsBas { "Bas", "Bas de la bande où l'on cherche les S. Double-clic : valeur par défaut."_u, " Hz" };
    Potard dsHaut { "Haut", "Haut de la bande où l'on cherche les S. Double-clic : valeur par défaut."_u, " Hz" };
    Potard dsSeuil { "Seuil", "Au-dessus du corps de la voix + Seuil, la bande est baissée. Plus bas = plus de S pris. Double-clic : valeur par défaut."_u, " dB" };
    Potard dsReduction { "Réduction"_u, "Baisse maximale. Double-clic : valeur par défaut."_u, " dB" };
    Case dsLarge { "Large", "Une seule baisse pour toute la bande (au lieu de fréquence par fréquence)."_u };
    Case dsDelta { "Delta", "Écoute ce qui est retiré (les S seuls)."_u };

    // Comp
    std::array<juce::TextButton, 3> selsCp;
    Menu cpType { "Type de l'étage : Éteint, Opto (doux), VCA (précis), FET (rapide), Clipper (écrêtage doux)."_u };
    Case cpAuto { "Gain auto", "Chaque étage rend le niveau qu'il retire (éteint par défaut)."_u };
    Potard cpSeuil { "Seuil", "Niveau à partir duquel l'étage agit. Double-clic : valeur par défaut."_u, " dB" };
    Potard cpRatio { "Ratio", "Force de la compression (Clipper : dureté de la courbe). Double-clic : valeur par défaut."_u, ":1" };
    Potard cpVitesse { "Vitesse", "Attaque et retour de l'étage : 0 = rapide, 100 = lent. Double-clic : valeur par défaut."_u, " %" };
    Potard cpEntree { "Entrée"_u, "Gain avant les étages : plus haut = plus de compression. Double-clic : valeur par défaut."_u, " dB" };
    Potard cpMix { "Mix", "Compression parallèle : 100 = tout compressé. Double-clic : valeur par défaut."_u, " %" };
    Potard cpSortie { "Sortie", "Niveau de sortie du comp. Double-clic : valeur par défaut."_u, " dB" };

    // Multibande
    Menu mbBandes { "Nombre de bandes (1 à 5)."_u };
    std::array<juce::TextButton, vox::mbMax> selsMb;
    Case mbOn { "Active", "La bande choisie compresse (éteinte : elle passe telle quelle)."_u }, mbSolo { "Solo", "N'écouter que la bande choisie."_u };
    Potard mbGain { "Gain", "Hauteur de la bande. Double-clic : valeur par défaut."_u, " dB" };
    Potard mbSeuil { "Seuil", "Compression vers le bas au-dessus de ce niveau. Double-clic : valeur par défaut."_u, " dB" };
    Potard mbRatio { "Ratio", "Force de la compression vers le bas. Double-clic : valeur par défaut."_u, ":1" };
    Potard mbSeuilH { "Seuil haut", "En dessous de ce niveau, la bande remonte (compression vers le haut). Double-clic : valeur par défaut."_u, " dB" };
    Potard mbRatioH { "Ratio haut", "Force de la remontée. Double-clic : valeur par défaut."_u, ":1" };
    Potard mbMaxH { "Max", "Remontée maximale. Double-clic : valeur par défaut."_u, " dB" };
    Potard mbVitesse { "Vitesse", "Attaque et retour : 0 = rapide, 100 = lent. Double-clic : valeur par défaut."_u, " %" };
    Ligne mbEntree { "Entrée"_u, "Gain avant le multibande. Double-clic : valeur par défaut."_u, " dB" };
    Ligne mbSortie { "Sortie", "Niveau de sortie du multibande. Double-clic : valeur par défaut."_u, " dB" };
    Ligne mbQuantite { "Quantité"_u, "Dosage de toute la dynamique (0 = seuls les gains). Double-clic : valeur par défaut."_u, " %" };

    // Doubleur
    Potard dbVolume { "Volume", "Niveau des deux copies. Double-clic : valeur par défaut."_u, " dB" };
    Potard dbLargeur { "Largeur", "Placement des copies : 0 = au centre, 100 = à fond à gauche et à droite. Double-clic : valeur par défaut."_u, " %" };
    Potard dbEcart { "Écart"_u, "Retard des copies. Double-clic : valeur par défaut."_u, " ms" };
    Potard dbDesaccord { "Désaccord"_u, "Désaccord des copies en cents. Double-clic : valeur par défaut."_u, " ct" };
    Potard dbVariation { "Variation", "Dérive lente (hauteur, retard, niveau) : les copies vivent. Double-clic : valeur par défaut."_u, " %" };

    // Harmonies
    std::array<juce::TextButton, 4> selsVoix;
    Case hOn { "Voix A", "Allume ou éteint la voix choisie."_u };
    Menu hDegre { "Intervalle de la voix, en degrés de la gamme (une tierce suit la gamme)."_u };
    Case haSeules { "Seules", "Harmonies seules : la lead se tait (pour les écouter ou les exporter)."_u };
    Potard hVolume { "Volume", "Niveau de la voix. Double-clic : valeur par défaut."_u, " dB" };
    Potard hPan { "Pan", "Place dans la stéréo : -1 = gauche, +1 = droite. Double-clic : valeur par défaut."_u };
    Potard hFormant { "Formant", "Timbre de la voix : négatif = plus sombre, positif = plus clair. Double-clic : valeur par défaut."_u, " dt" };
    Potard hHumain { "Humain", "Petit retard et dérive de hauteur : la voix sonne chantée à côté. Double-clic : valeur par défaut."_u, " %" };
    Potard hLc { "Coupe-bas", "Coupe-bas 24 dB/oct de la voix. Double-clic : valeur par défaut."_u, " Hz" };
    Potard hHc { "Coupe-haut", "Coupe-haut 24 dB/oct de la voix. Double-clic : valeur par défaut."_u, " Hz" };

    // Reverbe
    Potard rvDecay { "Decay", "Durée de la queue (-60 dB). Double-clic : valeur par défaut."_u, " s" };
    Potard rvTaille { "Taille", "Taille de la salle. Double-clic : valeur par défaut."_u, " %" };
    Potard rvPredelai { "Pré-délai"_u, "Temps avant que la réverbe commence. Double-clic : valeur par défaut."_u, " ms" };
    Potard rvDiffusion { "Diffusion", "Densité des échos : bas = plus granuleux. Double-clic : valeur par défaut."_u, " %" };
    Potard rvAmorti { "Amorti", "Les aigus s'éteignent au-dessus de cette fréquence. Double-clic : valeur par défaut."_u, " Hz" };
    Potard rvGraves { "Graves", "Durée des graves par rapport au Decay. Double-clic : valeur par défaut."_u, "x" };
    Potard rvLargeur { "Largeur", "Largeur stéréo de la réverbe. Double-clic : valeur par défaut."_u, " %" };
    Potard rvRetour { "Retour", "Niveau de retour de la réverbe. Le dosage par voix se fait avec les envois. Double-clic : valeur par défaut."_u, " dB" };
    Ligne rvPremieres { "Premières"_u, "Niveau des premières réflexions. Double-clic : valeur par défaut."_u, " dB" };
    Ligne rvProfondeur { "Modulation", "Profondeur de modulation de la queue. Double-clic : valeur par défaut."_u, " %" };
    Ligne rvVitMod { "Vitesse mod", "Vitesse de modulation. Double-clic : valeur par défaut."_u, " Hz" };
    Ligne rvFocusBas { "Focus bas", "Coupe-bas avant la réverbe. Double-clic : valeur par défaut."_u, " Hz" };
    Ligne rvFocusHaut { "Focus haut", "Coupe-haut avant la réverbe. Double-clic : valeur par défaut."_u, " Hz" };
};

Tuile::Tuile (Editeur& e, int i, Apvts& a) : ed (e), index (i), apvts (a), att (a, idsOn[i], marche)
{
    marche.setTooltip ("Allume ou éteint le module "_u + u8 (nomsPages[i]) + ".");
    setTooltip (u8 (aidesPages[i]));
    addAndMakeVisible (marche);
}

void Tuile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = valeur (apvts, idsOn[index]) > 0.5f;
    g.setColour (choisie ? colours::line : colours::panel);
    g.fillRoundedRectangle (r, m::corner);
    g.setColour (choisie ? colours::dim : colours::line);
    g.drawRoundedRectangle (r, m::corner, 1.0f);
    if (choisie)
    {
        g.setColour (colours::accent);
        g.fillRect (r.removeFromBottom (2.0f).reduced (6, 0));
    }
    auto zl = getLocalBounds().toFloat().reduced (8, 6);
    auto nom = zl.removeFromBottom (14);
    dessinerLogo (g, index, zl.withSizeKeepingCentre (30, 30), on ? colours::accent : colours::dim);
    g.setColour (choisie ? colours::text : colours::dim);
    g.setFont (caps (8.5f));
    g.drawText (upper (u8 (nomsPages[index])), nom, juce::Justification::centred, true);
}

void Tuile::mouseUp (const juce::MouseEvent& ev)
{
    if (getLocalBounds().contains (ev.getPosition()))
        ed.montrer (index);
}
} // namespace vue

//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (&p), processor (p)
{
    corps = std::make_unique<vue::Editeur> (p);
    addAndMakeVisible (*corps);

    // Apres avoir ajoute les controles : c'est ce qui leur fait reprendre l'habillage (zones de texte comprises).
    setLookAndFeel (&look);

    // Lire la taille gardee AVANT setResizeLimits (voir docs/PIEGES.md).
    const int width = processor.editorWidth.load(), height = processor.editorHeight.load();
    setResizable (true, true);
    setResizeLimits (900, 600, 2000, 1400);
    setSize (width, height);
    ready = true;
}

PluginEditor::~PluginEditor()
{
    setLookAndFeel (nullptr);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);
    auto area = droz::ui::drawHeader (g, getLocalBounds(), "Vox", JucePlugin_VersionString);
    droz::ui::drawFooter (g, area, corps != nullptr ? corps->pied() : juce::String());
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
    auto r = getLocalBounds();
    r.removeFromTop (droz::ui::metrics::header);
    r.removeFromBottom (droz::ui::metrics::footer);
    if (corps != nullptr)
        corps->setBounds (r);
}
