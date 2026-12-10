#pragma once
// Droz Vox, interface : pages Tune, EQ, De-esser, Comp (reprises du prototype HTML, carnet/yoy/drozvox-prototype).

#include "Vue.h"

namespace vue
{
//==============================================================================
// Une page : des cadres (dessines sous les controles) et ses controles.
class Page : public juce::Component, protected juce::Timer
{
public:
    explicit Page (PluginProcessor& p) : proc (p), a (p.apvts) {}
    void paint (juce::Graphics& g) override
    {
        for (auto& c : cadres)
            drawPanel (g, c.first, c.second);
        dessinerPlus (g);
    }
    virtual void dessinerPlus (juce::Graphics&) {}
    void visibilityChanged() override
    {
        if (isVisible())
            startTimerHz (12);
        else
            stopTimer();
    }
    void timerCallback() override { suivre(); }
    virtual void suivre() {}

protected:
    template <typename T>
    T& ajouter (T& c)
    {
        addAndMakeVisible (c);
        return c;
    }
    // range des potards de gauche a droite dans r
    static void rangee (juce::Rectangle<int>& r, std::initializer_list<Potard*> ps, int ecart = 4)
    {
        for (auto* p : ps)
        {
            p->knob.setBounds (r.removeFromLeft (m::knobWidth).withHeight (m::knobHeight));
            r.removeFromLeft (ecart);
        }
    }
    PluginProcessor& proc;
    Apvts& a;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> cadres;
};

inline vox::ReglagesTune lireGamme (Apvts& a)
{
    vox::ReglagesTune r;
    r.tonique = (int) valeur (a, "tune_tonique");
    r.gamme = (int) valeur (a, "tune_gamme");
    for (int n = 0; n < 12; ++n)
        r.notes[(size_t) n] = actif (a, "tune_n" + juce::String (n));
    return r;
}

inline juce::String nomNote (int m)
{
    const int pc = ((m % 12) + 12) % 12;
    return u8 (notesFr[pc]) + juce::String ((int) std::floor (m / 12.0) - 1);
}

//==============================================================================
// TUNE
// Jauge : arc -50..+50 cents, aiguille = ecart de la voix, arc orange = correction ; geometrie qui tourne derriere.
class EcranJauge : public Ecran
{
public:
    explicit EcranJauge (PluginProcessor& p) : proc (p), a (p.apvts)
    {
        setTooltip ("Jauge : l'aiguille blanche montre l'écart de la voix à la note visée (en cents), l'arc orange la correction appliquée. Au centre, la note visée."_u);
    }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double t) override
    {
        fondEcran (g, z);
        auto& T = proc.tune;
        const int64_t k = T.affFin.load();
        if (k != dernierK)
        {
            dernierK = k;
            depuis = t;
        }
        float det = 0, cib = 0, sor = 0;
        if (k >= 0)
        {
            const auto i = (size_t) (k & (vox::Tune::nbTrames - 1));
            det = T.affDet[i].load();
            cib = T.affCible[i].load();
            sor = T.affSortie[i].load();
        }
        const float transpo = valeur (a, "tune_transpo");
        const bool on = det > 0 && cib != 0 && actif (a, "tune_on") && t - depuis < 0.4;
        if (on)
        {
            const float e = (det - (cib - transpo)) * 100.0f, c = (sor - transpo - det) * 100.0f;
            ecart += 0.5f * (e - ecart);
            corr += 0.5f * (c - corr);
            note = nomNote ((int) std::lround (cib));
        }
        const float W = z.getWidth(), H = z.getHeight(), cx = z.getX() + W / 2, cy = z.getY() + H * 0.64f, R = std::min (W * 0.42f, H * 0.56f);
        auto P = [&] (float ang, float r) { return juce::Point<float> (cx + std::cos (ang) * r, cy + std::sin (ang) * r); };

        // geometrie de fond : polygones emboites, autant de cotes que la gamme a de notes
        int n = 0;
        for (bool b : vox::masque (lireGamme (a)))
            n += b ? 1 : 0;
        n = std::max (3, n);
        const float faux = juce::jlimit (0.0f, 1.0f, std::abs (on ? ecart : 0.0f) / 50.0f);
        for (int j = 0; j < 14; ++j)
        {
            const float r = R * 0.95f * std::pow (0.86f + 0.05f * faux, (float) j);
            juce::Path p;
            for (int q = 0; q <= n; ++q)
            {
                const float b = (float) t * 0.05f * (j % 2 ? -1.0f : 1.0f) + j * (0.04f + 0.25f * faux) + q * 2 * juce::MathConstants<float>::pi / n;
                if (q == 0)
                    p.startNewSubPath (P (b, r));
                else
                    p.lineTo (P (b, r));
            }
            g.setColour (colours::text.withAlpha (0.035f + 0.05f * (1 - j / 14.0f)));
            g.strokePath (p, juce::PathStrokeType (1.0f));
        }
        // graduations
        const float pi = juce::MathConstants<float>::pi, a0 = pi * 1.15f, a1 = pi * 1.85f;
        auto ang = [&] (float ct) { return a0 + (juce::jlimit (-50.0f, 50.0f, ct) + 50) / 100 * (a1 - a0); };
        auto arc = [&] (float d0, float d1, float r) {
            juce::Path p;
            const int nb = 48;
            for (int i = 0; i <= nb; ++i)
            {
                const auto q = P (d0 + (d1 - d0) * i / nb, r);
                if (i == 0)
                    p.startNewSubPath (q);
                else
                    p.lineTo (q);
            }
            return p;
        };
        g.setColour (colours::line);
        g.strokePath (arc (a0, a1, R), juce::PathStrokeType (2.0f));
        for (int ct = -50; ct <= 50; ct += 5)
        {
            const float an = ang ((float) ct), l = ct % 25 == 0 ? 14.0f : (ct % 10 == 0 ? 9.0f : 5.0f);
            g.setColour (colours::text.withAlpha (ct == 0 ? 0.9f : (ct % 25 == 0 ? 0.5f : 0.22f)));
            g.drawLine (juce::Line<float> (P (an, R - 6), P (an, R - 6 - l)), 1.0f);
        }
        for (auto [ct, s] : { std::pair<float, const char*> { -50.0f, "-50" }, { 0.0f, "0" }, { 50.0f, "+50" } })
        {
            const auto q = P (ang (ct), R + 14);
            texte (g, s, q.x, q.y, 10.0f, colours::dim, juce::Justification::centred);
        }
        if (on)
        {
            const float c = juce::jlimit (-50.0f, 50.0f, corr);
            g.setColour (colours::accent);
            g.strokePath (arc (ang (std::min (0.0f, c)), ang (std::max (0.0f, c)), R), juce::PathStrokeType (4.0f));
            const float an = ang (ecart);
            g.setColour (colours::text);
            g.drawLine (juce::Line<float> (P (an, R * 0.5f), P (an, R - 4)), 2.0f);
        }
        g.setColour (on ? colours::text : colours::dim);
        g.setFont (caps (std::min (46.0f, R * 0.34f)));
        g.drawText (on ? note : juce::String ("-"), juce::Rectangle<float> (cx - 120, cy - R * 0.12f - 30, 240, 60), juce::Justification::centred);
        const auto ligne = on ? "VOIX " + juce::String (ecart > 0 ? "+" : "") + juce::String (juce::roundToInt (ecart)) + " CT   CORRECTION "
                                    + (corr > 0 ? "+" : "") + juce::String (juce::roundToInt (corr)) + " CT"
                              : u8 ("EN ATTENTE DE VOIX");
        texte (g, ligne, cx, cy + R * 0.2f, 10.0f, colours::dim, juce::Justification::centred, true);
    }

private:
    PluginProcessor& proc;
    Apvts& a;
    int64_t dernierK = -2;
    double depuis = 0;
    float ecart = 0, corr = 0;
    juce::String note;
};

// Frise : hauteur dans le temps (4 dernieres secondes). Blanc = voix d'origine, orange = voix corrigee,
// couleurs = voix d'harmonie. En bas, le niveau de la voix.
class EcranFrise : public Ecran
{
public:
    explicit EcranFrise (PluginProcessor& p) : proc (p), a (p.apvts)
    {
        setTooltip ("Frise : hauteur de la voix dans le temps. Blanc = voix d'origine, orange = voix corrigée, couleurs = voix d'harmonie A à D. Lignes = notes de la gamme."_u);
    }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        fondEcran (g, z);
        auto& T = proc.tune;
        const int64_t fin = T.affFin.load();
        const float hA = 26, hP = z.getHeight() - hA - 4, gauche = 40, W = z.getWidth();
        if (fin < 0)
        {
            texte (g, u8 ("Lance la lecture : la hauteur de la voix s'affiche ici."), z.getCentreX(), z.getY() + hP / 2, 13.0f, colours::dim,
                   juce::Justification::centred);
            return;
        }
        const int n = std::min<int> (vox::Tune::nbTrames - 8, (int) std::lround (4.0 / std::max (1e-4, T.dureeTrame())));
        const int64_t k0 = fin - n + 1;
        auto lit = [&] (const std::array<std::atomic<float>, vox::Tune::nbTrames>& arr, int64_t k) {
            return k < 0 ? 0.0f : arr[(size_t) (k & (vox::Tune::nbTrames - 1))].load (std::memory_order_relaxed);
        };
        float lo = 200, hi = -200;
        const bool harmOn = actif (a, "harm_on");
        auto bornes = [&] (const std::array<std::atomic<float>, vox::Tune::nbTrames>& arr) {
            for (int64_t k = k0; k <= fin; ++k)
                if (const float m = lit (arr, k); m > 0)
                {
                    lo = std::min (lo, m);
                    hi = std::max (hi, m);
                }
        };
        bornes (T.affDet);
        bornes (T.affSortie);
        if (harmOn)
            for (int v = 0; v < vox::nbHarmonies; ++v)
                if (actif (a, juce::String ("h") + minuscules[v] + "_on"))
                    bornes (T.affHarm[(size_t) v]);
        if (lo > hi)
        {
            lo = 55;
            hi = 67;
        }
        lo = std::floor (lo) - 1;
        hi = std::ceil (hi) + 1;
        if (hi - lo < 8)
        {
            const float c = (hi + lo) / 2;
            lo = std::floor (c - 4);
            hi = std::ceil (c + 4);
        }
        // la fenetre glisse doucement d'une hauteur a l'autre
        if (loL > hiL)
        {
            loL = lo;
            hiL = hi;
        }
        loL += 0.15f * (lo - loL);
        hiL += 0.15f * (hi - hiL);
        const float marge = 8, x0 = z.getX(), y0 = z.getY();
        auto mY = [&] (float mm) { return y0 + hP - marge - (mm - loL) / (hiL - loL) * (hP - 2 * marge); };
        auto tX = [&] (int64_t k) { return x0 + gauche + (float) (k - k0) / (float) n * (W - gauche); };
        const auto dans = vox::masque (lireGamme (a));
        const int ton = (int) valeur (a, "tune_tonique");
        const int pas = std::max (1, (int) std::ceil (12.0f / ((hP - 2 * marge) / (hiL - loL))));
        for (int mm = (int) std::ceil (loL); mm <= (int) std::floor (hiL); ++mm)
        {
            const int pc = ((mm % 12) + 12) % 12;
            const float y = std::round (mY ((float) mm)) + 0.5f;
            g.setColour (colours::text.withAlpha (dans[(size_t) pc] ? (pc == ton ? 0.26f : 0.13f) : 0.04f));
            g.drawHorizontalLine ((int) y, x0 + gauche, x0 + W);
            if (dans[(size_t) pc] && (mm - (int) std::ceil (loL)) % pas == 0)
                texte (g, nomNote (mm), x0 + gauche - 6, y, 10.0f, pc == ton ? colours::text : colours::dim, juce::Justification::centredRight);
        }
        auto courbe = [&] (const std::array<std::atomic<float>, vox::Tune::nbTrames>& arr, juce::Colour c, float ep) {
            juce::Path p;
            bool dedans = false;
            float prec = 0;
            for (int64_t k = k0; k <= fin; ++k)
            {
                const float mm = lit (arr, k);
                if (mm <= 0 || (dedans && std::abs (mm - prec) > 4))
                {
                    dedans = false;
                    if (mm <= 0)
                        continue;
                }
                const juce::Point<float> q (tX (k), mY (mm));
                if (dedans)
                    p.lineTo (q);
                else
                    p.startNewSubPath (q);
                dedans = true;
                prec = mm;
            }
            g.setColour (c);
            g.strokePath (p, juce::PathStrokeType (ep, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        if (harmOn)
            for (int v = 0; v < vox::nbHarmonies; ++v)
                if (actif (a, juce::String ("h") + minuscules[v] + "_on"))
                    courbe (T.affHarm[(size_t) v], coulVoix (v).withAlpha (0.85f), 1.5f);
        courbe (T.affDet, colours::text.withAlpha (0.6f), 1.5f);
        courbe (T.affSortie, colours::accent, 2.0f);
        // niveau de la voix
        const float yA = y0 + z.getHeight() - hA;
        g.setColour (colours::panel);
        g.fillRect (x0, yA, W, hA);
        float mx = 1e-9f;
        for (int64_t k = k0; k <= fin; ++k)
            mx = std::max (mx, lit (T.affNiv, k));
        g.setColour (colours::text.withAlpha (0.32f));
        for (float x = 0; x < W; x += 1)
        {
            const int64_t k = k0 + (int64_t) (x / W * n);
            const float h = std::sqrt (lit (T.affNiv, k) / mx) * (hA - 6);
            g.fillRect (x0 + x, yA + (hA - h) / 2, 1.0f, h);
        }
        g.setColour (colours::accent);
        g.fillRect (x0 + W - 2, y0, 2.0f, hP);
    }

private:
    PluginProcessor& proc;
    Apvts& a;
    float loL = 1, hiL = 0;
};

// Clavier : les 12 notes. Clair = dans la gamme ; un clic l'autorise ou l'interdit (gamme personnalisee).
class Clavier : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit Clavier (PluginProcessor& p) : proc (p), a (p.apvts)
    {
        setTooltip ("Notes de la gamme : clique une note pour l'autoriser ou l'interdire (la gamme devient « Personnalisée »). Contour orange = note visée ; points de couleur = notes des voix d'harmonie."_u);
        startTimerHz (15);
    }
    void paint (juce::Graphics& g) override
    {
        const auto mq = vox::masque (lireGamme (a));
        auto& T = proc.tune;
        const int64_t k = T.affFin.load();
        int vise = -1;
        std::array<int, 4> harm { -1, -1, -1, -1 };
        if (k >= 0 && k == dernierK && actif (a, "tune_on"))
        {
            const auto i = (size_t) (k & (vox::Tune::nbTrames - 1));
            const float transpo = valeur (a, "tune_transpo"), cib = T.affCible[i].load();
            if (cib != 0)
                vise = (((int) std::lround (cib - transpo)) % 12 + 12) % 12;
            if (actif (a, "harm_on"))
                for (int v = 0; v < 4; ++v)
                    if (const float h = T.affHarm[(size_t) v][i].load(); h > 0 && actif (a, juce::String ("h") + minuscules[v] + "_on"))
                        harm[(size_t) v] = (((int) std::lround (h - transpo)) % 12 + 12) % 12;
        }
        for (int pc = 0; pc < 12; ++pc)
        {
            const auto r = touche (pc).toFloat().reduced (0.5f);
            const bool d = mq[(size_t) pc];
            g.setColour (d ? colours::panel : colours::background);
            g.fillRoundedRectangle (r, m::corner);
            g.setColour (pc == vise ? colours::accent : (d ? colours::panel : colours::line));
            g.drawRoundedRectangle (r, m::corner, pc == vise ? 1.5f : 1.0f);
            g.setColour (pc == vise ? colours::accent : (d ? colours::text : colours::dim));
            g.setFont (caps (10.0f));
            g.drawText (upper (u8 (notesFr[pc])), r.withTrimmedBottom (6), juce::Justification::centred);
            for (int v = 0; v < 4; ++v)
                if (harm[(size_t) v] == pc)
                {
                    g.setColour (coulVoix (v));
                    g.fillEllipse (r.getCentreX() + (v - 1.5f) * 6 - 2.5f, r.getBottom() - 9, 5, 5);
                }
        }
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        for (int pc = 0; pc < 12; ++pc)
            if (touche (pc).contains (e.getPosition()))
            {
                auto mq = vox::masque (lireGamme (a));
                mq[(size_t) pc] = ! mq[(size_t) pc];
                bool un = false;
                for (bool b : mq)
                    un = un || b;
                if (! un)
                    return;
                for (int n = 0; n < 12; ++n)
                    reglerGeste (a, "tune_n" + juce::String (n), mq[(size_t) n] ? 1.0f : 0.0f);
                reglerGeste (a, "tune_gamme", (float) vox::gammePerso);
                repaint();
            }
    }

private:
    juce::Rectangle<int> touche (int pc) const
    {
        const int w = (getWidth() - 11 * 4) / 12;
        return { pc * (w + 4), 0, w, getHeight() };
    }
    void timerCallback() override
    {
        const int64_t k = proc.tune.affFin.load();
        if (k == dernierK)
            ++fige;
        else
            fige = 0;
        dernierK = k;
        if (fige > 6)
            dernierK = -3; // plus de voix depuis un moment : plus de note visee
        repaint();
    }
    PluginProcessor& proc;
    Apvts& a;
    int64_t dernierK = -2;
    int fige = 0;
};

class PageTune : public Page
{
public:
    explicit PageTune (PluginProcessor& p) : Page (p), jauge (p), frise (p), clavier (p)
    {
        ajouter (jauge);
        ajouter (frise);
        ajouter (clavier);
        tonique.lier (a, "tune_tonique");
        gamme.lier (a, "tune_gamme");
        ajouter (tonique.boite);
        ajouter (gamme.boite);
        for (auto* q : { &vitesse, &vibrato, &force, &tolerance, &formant, &transpo })
            ajouter (q->knob);
        vitesse.lier (a, "tune_vitesse");
        vibrato.lier (a, "tune_vibrato");
        force.lier (a, "tune_force");
        tolerance.lier (a, "tune_tolerance");
        formant.lier (a, "tune_formant");
        transpo.lier (a, "tune_transpo");
        struct Pr
        {
            const char *nom, *aide;
            float v[4];
        };
        static const Pr pr[3] = { { "Invisible", "Correction discrète, vibrato intact.", { 180, 100, 80, 15 } },
                                  { "Pop", "Voix pop moderne, juste et propre.", { 40, 70, 100, 0 } },
                                  { "Robot", "Effet marqué : marches nettes entre les notes.", { 0, 0, 100, 0 } } };
        for (int i = 0; i < 3; ++i)
        {
            auto& b = presets[(size_t) i];
            b.setButtonText (pr[i].nom);
            b.setTooltip (u8 (pr[i].aide));
            b.onClick = [this, i] {
                const char* ids[4] = { "tune_vitesse", "tune_vibrato", "tune_force", "tune_tolerance" };
                for (int j = 0; j < 4; ++j)
                    reglerGeste (a, ids[j], pr[i].v[j]);
            };
            ajouter (b);
        }
    }
    void resized() override
    {
        cadres.clear();
        auto r = getLocalBounds();
        auto haut = r.removeFromTop (std::max (200, r.getHeight() - 40 - m::gap - 150 - m::gap));
        jauge.setBounds (haut.removeFromLeft (300));
        haut.removeFromLeft (m::gap);
        frise.setBounds (haut);
        r.removeFromTop (m::gap);
        clavier.setBounds (r.removeFromTop (40));
        r.removeFromTop (m::gap);
        cadres.push_back ({ r, "Correction" });
        auto in = r.reduced (m::gap);
        auto tete = in.removeFromTop (m::row);
        const int wp = 92;
        for (int i = 2; i >= 0; --i)
        {
            presets[(size_t) i].setBounds (tete.removeFromRight (wp));
            tete.removeFromRight (2);
        }
        tete = tete.withTrimmedLeft (120);
        tonique.boite.setBounds (tete.removeFromLeft (90));
        tete.removeFromLeft (6);
        gamme.boite.setBounds (tete.removeFromLeft (190));
        in.removeFromTop (6);
        rangee (in, { &vitesse, &vibrato, &force, &tolerance, &formant, &transpo }, 8);
    }

private:
    EcranJauge jauge;
    EcranFrise frise;
    Clavier clavier;
    Menu tonique { "Tonique : la note de base de la gamme."_u }, gamme { "Gamme : les notes vers lesquelles la voix est ramenée. « Personnalisée » = les notes cochées au clavier."_u };
    Potard vitesse { "Vitesse", "Temps pour rejoindre la note juste. 0 = effet robot, 40 à 120 = correction pop, au-delà = discret."_u, " ms" };
    Potard vibrato { "Vibrato", "Part du vibrato d'origine gardée. 0 = voix figée sur la note."_u, " %" };
    Potard force { "Force", "Quantité de correction : 100 = jusqu'à la note juste, 0 = rien."_u, " %" };
    Potard tolerance { "Tolérance"_u, "Écart en cents laissé tel quel : une note presque juste n'est pas touchée."_u, " ct" };
    Potard formant { "Formant", "Timbre sans changer la note : négatif = plus sombre, positif = plus clair."_u, " dt" };
    Potard transpo { "Transpo", "Transposition de la lead en demi-tons, après la correction."_u, " dt" };
    std::array<juce::TextButton, 3> presets;
};

//==============================================================================
// EQ : spectre avant (gris) et apres (blanc), courbe, points ; panneau de la bande choisie.
inline vox::BandeEq lireBandeEq (Apvts& a, int k)
{
    const juce::String p = "eq" + juce::String (k + 1) + "_";
    vox::BandeEq b;
    b.on = actif (a, p + "on");
    b.type = (int) valeur (a, p + "type");
    b.f = valeur (a, p + "freq");
    b.g = valeur (a, p + "gain");
    b.q = valeur (a, p + "q");
    const int pe = (int) valeur (a, p + "pente");
    b.pente = pe == 0 ? 12 : (pe == 2 ? 48 : 24);
    b.dyn = actif (a, p + "dyn");
    b.plage = valeur (a, p + "plage");
    b.seuil = valeur (a, p + "seuil");
    return b;
}
inline juce::String idEq (int k, const char* s) { return "eq" + juce::String (k + 1) + "_" + s; }
inline juce::Colour coulEq (int k) { return colours::track ((k % 7) + 1); }
inline const char* nomsTypesEq[6] = { "Cloche", "Plateau bas", "Plateau haut", "Coupe-bas", "Coupe-haut", "Coupe-bande" };

class EcranEq : public Ecran
{
public:
    EcranEq (PluginProcessor& p, std::function<void (int)> choisir, std::function<int()> choisie)
        : proc (p), a (p.apvts), surChoix (std::move (choisir)), sel (std::move (choisie))
    {
        setWantsKeyboardFocus (true);
        setTooltip ("EQ : double-clic dans le vide = nouvelle bande (cloche ; tout à gauche un coupe-bas, tout à droite un coupe-haut). Glisser un point = fréquence et gain (Maj = fin). Molette = largeur (Q). Double-clic sur un point, Alt + clic ou Suppr = le retirer. Bande dynamique : glisser l'anneau = la Plage. Fond : spectre avant (gris) et après (blanc)."_u);
    }
    struct Geo
    {
        float hS, mid, pxDb, y0;
        float y (double db) const { return y0 + mid - (float) juce::jlimit (-18.0, 18.0, db) * pxDb; }
    };
    Geo geo() const
    {
        const auto z = zone();
        const float hS = z.getHeight() - 16;
        return { hS, hS / 2, (hS / 2 - 12) / 18, z.getY() };
    }
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1); }
    juce::Point<float> pos (const vox::BandeEq& b) const
    {
        const Echelle e (zone());
        const auto G = geo();
        return { e.x (b.f), vox::estDynamique (b.type) ? G.y (b.g) : G.y (0) };
    }

    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        fondEcran (g, z);
        const Echelle e (z);
        const auto G = geo();
        const double fs = proc.frequence.load();
        const bool on = actif (a, "eq_on");
        for (double f : { 100.0, 1000.0, 10000.0 })
        {
            g.setColour (colours::text.withAlpha (0.08f));
            g.drawVerticalLine ((int) e.x (f), z.getY(), z.getY() + G.hS);
        }
        const double fl[] = { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
        const char* nl[] = { "50", "100", "200", "500", "1k", "2k", "5k", "10k" };
        for (int i = 0; i < 8; ++i)
            texte (g, nl[i], e.x (fl[i]) + 3, z.getY() + G.hS + 8, 9.0f, colours::dim);
        for (int db : { 12, 6, -6, -12 })
        {
            const float y = G.y (db);
            g.setColour (colours::text.withAlpha (0.05f));
            g.drawHorizontalLine ((int) y, z.getX(), z.getRight());
            texte (g, (db > 0 ? "+" : "") + juce::String (db), z.getRight() - 4, y - 7, 9.0f, colours::dim, juce::Justification::centredRight);
        }
        g.setColour (colours::text.withAlpha (0.14f));
        g.drawHorizontalLine ((int) G.y (0), z.getX(), z.getRight());
        // spectres
        auto ySp = [&] (float db) { return z.getY() + G.hS - juce::jlimit (0.0f, 1.0f, (db + 110) / 100) * G.hS * 0.92f; };
        avant.maj (proc.sEqAvant, fs);
        avant.dessiner (g, e, ySp, z.getY() + G.hS, colours::text.withAlpha (0.14f), 1.2f, colours::text.withAlpha (0.03f));
        if (on)
        {
            apres.maj (proc.sEqApres, fs);
            apres.dessiner (g, e, ySp, z.getY() + G.hS, colours::text.withAlpha (0.4f), 1.2f, juce::Colours::transparentBlack);
        }
        // reponses
        const int NP = std::max (2, (int) (z.getWidth() / 2) + 1);
        std::vector<float> tot ((size_t) NP, 0.0f), vif ((size_t) NP, 0.0f);
        bool dynVivant = false;
        const int s = sel();
        for (int k = 0; k < vox::nbBandesEq; ++k)
        {
            const auto b = lireBandeEq (a, k);
            if (! b.on)
                continue;
            const auto col = coulEq (k);
            const bool choisie = k == s, sur = survol.k == k;
            const float gv = proc.mesEq[(size_t) k].load();
            juce::Path pb, pz;
            for (int i = 0; i < NP; ++i)
            {
                const float x = z.getX() + i * 2.0f;
                const double f = e.f (x);
                const float rb = (float) (20 * std::log10 (std::max (1e-6, vox::reponseEq (b, f, fs, b.g))));
                tot[(size_t) i] += rb;
                if (b.dyn && vox::estDynamique (b.type))
                {
                    vif[(size_t) i] += (float) (20 * std::log10 (std::max (1e-6, vox::reponseEq (b, f, fs, gv))));
                    dynVivant = true;
                }
                else
                    vif[(size_t) i] += rb;
                if (i == 0)
                    pb.startNewSubPath (x, G.y (rb));
                else
                    pb.lineTo (x, G.y (rb));
            }
            if (b.dyn && vox::estDynamique (b.type))
            {
                juce::Path zd (pb);
                for (int i = NP - 1; i >= 0; --i)
                {
                    const float x = z.getX() + i * 2.0f;
                    zd.lineTo (x, G.y (20 * std::log10 (std::max (1e-6, vox::reponseEq (b, e.f (x), fs, b.g + b.plage)))));
                }
                zd.closeSubPath();
                g.setColour (col.withAlpha (choisie ? 0.22f : 0.12f));
                g.fillPath (zd);
            }
            if (choisie || sur)
            {
                juce::Path rz (pb);
                rz.lineTo (z.getX() + (NP - 1) * 2.0f, G.y (0));
                rz.lineTo (z.getX(), G.y (0));
                rz.closeSubPath();
                g.setColour (col.withAlpha (0.08f));
                g.fillPath (rz);
                g.setColour (col.withAlpha (0.8f));
                g.strokePath (pb, juce::PathStrokeType (1.0f));
            }
        }
        auto trace = [&] (const std::vector<float>& v, juce::Colour c, float ep) {
            juce::Path p;
            for (int i = 0; i < NP; ++i)
            {
                const float x = z.getX() + i * 2.0f;
                if (i == 0)
                    p.startNewSubPath (x, G.y (v[(size_t) i]));
                else
                    p.lineTo (x, G.y (v[(size_t) i]));
            }
            g.setColour (c);
            g.strokePath (p, juce::PathStrokeType (ep));
        };
        trace (tot, on ? (dynVivant ? colours::text.withAlpha (0.45f) : colours::text) : colours::dim, dynVivant ? 1.5f : 2.0f);
        if (on && dynVivant)
            trace (vif, colours::accent, 2.0f);
        // points
        bool aucune = true;
        for (int k = 0; k < vox::nbBandesEq; ++k)
        {
            const auto b = lireBandeEq (a, k);
            if (! b.on)
                continue;
            aucune = false;
            const auto col = coulEq (k);
            const bool choisie = k == s, sur = survol.k == k;
            const auto P = pos (b);
            const float r = choisie || sur ? 8.0f : 6.5f;
            if (b.dyn && vox::estDynamique (b.type))
            {
                const float ya = G.y (b.g + b.plage), ra = sur && survol.anneau ? 7.0f : 5.5f;
                pointilles (g, { P.x, P.y, P.x, ya }, col, 1.0f, 2, 2);
                g.setColour (col);
                g.drawEllipse (P.x - ra, ya - ra, 2 * ra, 2 * ra, 2.0f);
                if (on)
                {
                    g.setColour (colours::text);
                    const float yv = G.y (proc.mesEq[(size_t) k].load());
                    g.fillEllipse (P.x - 3, yv - 3, 6, 6);
                }
            }
            g.setColour (col);
            g.fillEllipse (P.x - r, P.y - r, 2 * r, 2 * r);
            g.setColour (choisie ? colours::text : col);
            g.drawEllipse (P.x - r, P.y - r, 2 * r, 2 * r, choisie ? 2.0f : 1.5f);
            texte (g, juce::String (k + 1), P.x, P.y + 0.5f, 8.0f, colours::background, juce::Justification::centred, true);
        }
        // etiquette du point survole
        const int ie = glisse.k >= 0 ? glisse.k : survol.k;
        if (ie >= 0)
        {
            const auto b = lireBandeEq (a, ie);
            if (b.on)
            {
                const auto P = pos (b);
                juce::String t = u8 (nomsTypesEq[b.type]) + "  " + fmtHz (b.f);
                if (vox::estDynamique (b.type))
                    t << "  " << fmtDb (b.g);
                t << "  Q " << juce::String (b.q, 2);
                if (vox::estCoupe (b.type))
                    t << "  " << b.pente << " dB/oct";
                if (b.dyn && vox::estDynamique (b.type))
                    t << "  plage " << fmtDb (b.plage);
                const float tw = juce::GlyphArrangement::getStringWidth (body (10.0f), t) + 12;
                const float bx = juce::jlimit (z.getX() + 2, z.getRight() - tw - 2, P.x - tw / 2), by = P.y - z.getY() > 40 ? P.y - 32 : P.y + 14;
                g.setColour (colours::panel);
                g.fillRect (bx, by, tw, 18.0f);
                g.setColour (coulEq (ie));
                g.drawRect (bx, by, tw, 18.0f, 1.0f);
                texte (g, t, bx + 6, by + 9, 10.0f, colours::text);
            }
        }
        if (! on)
            texte (g, u8 ("module éteint"), z.getX() + 6, z.getY() + 10, 10.0f, colours::dim);
        else if (aucune)
            texte (g, "double-clic : nouvelle bande", z.getCentreX(), G.y (0) - 18, 11.0f, colours::dim, juce::Justification::centred);
    }

    struct Prise
    {
        int k = -1;
        bool anneau = false;
    };
    Prise proche (juce::Point<float> p) const
    {
        Prise best;
        float bd = 13;
        const auto G = geo();
        for (int k = 0; k < vox::nbBandesEq; ++k)
        {
            const auto b = lireBandeEq (a, k);
            if (! b.on)
                continue;
            const auto P = pos (b);
            if (const float d = P.getDistanceFrom (p); d < bd)
            {
                bd = d;
                best = { k, false };
            }
            if (b.dyn && vox::estDynamique (b.type))
                if (const float d = p.getDistanceFrom ({ P.x, G.y (b.g + b.plage) }); d < bd)
                {
                    bd = d;
                    best = { k, true };
                }
        }
        return best;
    }
    void mouseMove (const juce::MouseEvent& ev) override
    {
        survol = proche (ev.position);
        setMouseCursor (survol.k >= 0 ? (survol.anneau ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::DraggingHandCursor)
                                      : juce::MouseCursor::CrosshairCursor);
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        if (glisse.k < 0)
            survol = {};
    }
    void mouseDown (const juce::MouseEvent& ev) override
    {
        grabKeyboardFocus();
        const auto h = proche (ev.position);
        if (h.k < 0)
        {
            surChoix (-1);
            return;
        }
        if (ev.mods.isAltDown())
        {
            retirer (h.k);
            return;
        }
        glisse = h;
        dernier = ev.position;
        const auto b = lireBandeEq (a, h.k);
        virt = { Echelle (zone()).x (b.f), geo().y (h.anneau ? b.g + b.plage : b.g) };
        if (h.anneau)
            geste (a, idEq (h.k, "plage"), true);
        else
        {
            geste (a, idEq (h.k, "freq"), true);
            geste (a, idEq (h.k, "gain"), true);
        }
        surChoix (h.k);
    }
    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (glisse.k < 0)
            return;
        const float fin = ev.mods.isShiftDown() ? 0.2f : 1.0f;
        virt += (ev.position - dernier) * fin;
        dernier = ev.position;
        const auto G = geo();
        const auto b = lireBandeEq (a, glisse.k);
        const double gv = (G.y0 + G.mid - virt.y) / G.pxDb;
        if (glisse.anneau)
            regler (a, idEq (glisse.k, "plage"), (float) (std::round (juce::jlimit (-24.0, 24.0, gv - b.g) * 2) / 2));
        else
        {
            regler (a, idEq (glisse.k, "freq"), (float) std::round (juce::jlimit (10.0, 20000.0, Echelle (zone()).f (virt.x))));
            if (vox::estDynamique (b.type))
                regler (a, idEq (glisse.k, "gain"), (float) (std::round (juce::jlimit (-30.0, 30.0, gv) * 10) / 10));
        }
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (glisse.k < 0)
            return;
        if (glisse.anneau)
            geste (a, idEq (glisse.k, "plage"), false);
        else
        {
            geste (a, idEq (glisse.k, "freq"), false);
            geste (a, idEq (glisse.k, "gain"), false);
        }
        glisse = {};
    }
    void mouseDoubleClick (const juce::MouseEvent& ev) override
    {
        const auto h = proche (ev.position);
        if (h.k >= 0)
        {
            retirer (h.k);
            return;
        }
        int k = -1;
        for (int i = 0; i < vox::nbBandesEq && k < 0; ++i)
            if (! actif (a, idEq (i, "on")))
                k = i;
        if (k < 0)
            return;
        const double f = Echelle (zone()).f (ev.position.x);
        const auto G = geo();
        const int type = f < 40 ? vox::coupeBas : (f > 15000 ? vox::coupeHaut : vox::cloche);
        const double gn = juce::jlimit (-18.0, 18.0, (double) ((G.y0 + G.mid - ev.position.y) / G.pxDb));
        reglerGeste (a, idEq (k, "type"), (float) type);
        reglerGeste (a, idEq (k, "freq"), (float) std::round (f));
        reglerGeste (a, idEq (k, "gain"), type == vox::cloche ? (float) (std::round (gn * 2) / 2) : 0.0f);
        reglerGeste (a, idEq (k, "q"), type == vox::cloche ? 1.0f : 0.71f);
        reglerGeste (a, idEq (k, "pente"), 1.0f);
        reglerGeste (a, idEq (k, "dyn"), 0.0f);
        reglerGeste (a, idEq (k, "on"), 1.0f);
        surChoix (k);
    }
    void mouseWheelMove (const juce::MouseEvent& ev, const juce::MouseWheelDetails& w) override
    {
        const auto h = proche (ev.position);
        const int k = h.k >= 0 ? h.k : sel();
        if (k < 0 || ! actif (a, idEq (k, "on")) || w.deltaY == 0)
            return;
        const float q = valeur (a, idEq (k, "q")) * std::pow (ev.mods.isShiftDown() ? 1.03f : 1.12f, w.deltaY > 0 ? 1.0f : -1.0f);
        reglerGeste (a, idEq (k, "q"), juce::jlimit (0.1f, 40.0f, q));
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if ((k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) && sel() >= 0)
        {
            retirer (sel());
            return true;
        }
        return false;
    }
    void retirer (int k)
    {
        reglerGeste (a, idEq (k, "on"), 0.0f);
        if (sel() == k)
            surChoix (-1);
    }

private:
    PluginProcessor& proc;
    Apvts& a;
    std::function<void (int)> surChoix;
    std::function<int()> sel;
    Prise survol, glisse;
    juce::Point<float> dernier, virt;
    Spectre avant, apres;
};

class PageEq : public Page
{
public:
    explicit PageEq (PluginProcessor& p) : Page (p), ecran (p, [this] (int k) { choisir (k); }, [this] { return sel; })
    {
        ajouter (ecran);
        ajouter (types);
        ajouter (pentes);
        ajouter (dyn.bouton);
        ajouter (retirer);
        for (auto* q : { &freq, &gain, &q, &plage, &seuil, &sortie })
            ajouter (q->knob);
        sortie.lier (a, "eq_sortie");
        retirer.setTooltip ("Retirer la bande (aussi : double-clic ou Alt + clic sur son point, ou Suppr)."_u);
        retirer.onClick = [this] { ecran.retirer (sel); };
        types.surChoix = [this] (int t) {
            if (vox::estCoupe (t))
            {
                reglerGeste (a, idEq (sel, "q"), 0.71f);
                reglerGeste (a, idEq (sel, "dyn"), 0.0f);
            }
        };
        for (int k = 0; k < vox::nbBandesEq && sel < 0; ++k)
            if (actif (a, idEq (k, "on")))
                sel = k;
        choisir (sel);
    }
    void choisir (int k)
    {
        sel = k;
        if (k >= 0)
        {
            types.lier (a, idEq (k, "type"));
            pentes.lier (a, idEq (k, "pente"));
            dyn.lier (a, idEq (k, "dyn"));
            freq.lier (a, idEq (k, "freq"));
            gain.lier (a, idEq (k, "gain"));
            q.lier (a, idEq (k, "q"));
            plage.lier (a, idEq (k, "plage"));
            seuil.lier (a, idEq (k, "seuil"));
        }
        signature = -99;
        suivre();
    }
    void suivre() override
    {
        if (sel >= 0 && ! actif (a, idEq (sel, "on")))
            sel = -1;
        int s = sel;
        if (sel >= 0)
            s += 100 * (int) valeur (a, idEq (sel, "type")) + 1000 * (actif (a, idEq (sel, "dyn")) ? 1 : 0);
        if (s != signature)
        {
            signature = s;
            resized();
            repaint();
        }
    }
    void resized() override
    {
        cadres.clear();
        auto r = getLocalBounds();
        auto bas = r.removeFromBottom (m::row + m::knobHeight + 3 * m::gap);
        r.removeFromBottom (m::gap);
        ecran.setBounds (r);
        auto glob = bas.removeFromRight (m::knobWidth + 2 * m::gap);
        bas.removeFromRight (m::gap);
        cadres.push_back ({ glob, "Global" });
        sortie.knob.setBounds (glob.reduced (m::gap).withTrimmedTop (m::row + 4).removeFromLeft (m::knobWidth).withHeight (m::knobHeight));
        cadres.push_back ({ bas, {} });
        zoneBande = bas;
        const bool aSel = sel >= 0;
        const auto b = aSel ? lireBandeEq (a, sel) : vox::BandeEq {};
        const bool aG = aSel && vox::estDynamique (b.type), coupe = aSel && vox::estCoupe (b.type), dy = aG && b.dyn;
        for (juce::Component* c : { (juce::Component*) &types, (juce::Component*) &retirer, (juce::Component*) &freq.knob, (juce::Component*) &q.knob })
            c->setVisible (aSel);
        pentes.setVisible (coupe);
        dyn.bouton.setVisible (aG);
        gain.knob.setVisible (aG);
        plage.knob.setVisible (dy);
        seuil.knob.setVisible (dy);
        if (! aSel)
            return;
        auto in = bas.reduced (m::gap);
        auto tete = in.removeFromTop (m::row);
        tete.removeFromLeft (100);
        retirer.setBounds (tete.removeFromRight (84));
        tete.removeFromRight (8);
        types.setBounds (tete.removeFromLeft (std::min (560, tete.getWidth() - 260)));
        tete.removeFromLeft (8);
        if (coupe)
        {
            pentes.setBounds (tete.removeFromLeft (150));
            tete.removeFromLeft (8);
        }
        if (aG)
            dyn.bouton.setBounds (tete.removeFromLeft (100));
        in.removeFromTop (6);
        rangee (in, { &freq });
        if (aG)
            rangee (in, { &gain });
        rangee (in, { &q });
        if (dy)
            rangee (in, { &plage, &seuil });
    }
    void dessinerPlus (juce::Graphics& g) override
    {
        auto in = zoneBande.reduced (m::gap);
        if (sel < 0)
        {
            texte (g, u8 ("Clique un point pour le régler. Double-clic dans le graphe : nouvelle bande (tout à gauche un coupe-bas, tout à droite un coupe-haut)."),
                   (float) in.getX(), (float) in.getCentreY(), 11.0f, colours::dim);
            return;
        }
        g.setColour (coulEq (sel));
        g.fillEllipse ((float) in.getX(), in.getY() + m::row / 2.0f - 4, 8, 8);
        texte (g, "Bande " + juce::String (sel + 1), (float) in.getX() + 14, in.getY() + m::row / 2.0f, 10.0f, colours::text, juce::Justification::centredLeft, true);
    }

private:
    EcranEq ecran;
    int sel = -1, signature = -99;
    juce::Rectangle<int> zoneBande;
    Segments types { { "Cloche", "Plat. bas", "Plat. haut", "Coupe-bas", "Coupe-haut", "Coupe-bande" },
                     { "Cloche : monte ou creuse autour de la fréquence.", "Plateau bas : monte ou baisse tout le grave sous la fréquence.",
                       "Plateau haut : monte ou baisse tout l'aigu au-dessus de la fréquence.", "Coupe-bas : retire le grave sous la fréquence.",
                       "Coupe-haut : retire l'aigu au-dessus de la fréquence.", "Coupe-bande : creuse une bande étroite (sifflement, résonance)." } };
    Segments pentes { { "12 dB", "24 dB", "48 dB" }, { "Pente : 12 dB par octave.", "Pente : 24 dB par octave.", "Pente : 48 dB par octave." } };
    Bascule dyn { "Dynamique", "Bande dynamique : son gain bouge avec le niveau de la voix dans sa bande (au-dessus du Seuil, il va vers gain + Plage)."_u };
    juce::TextButton retirer { "Retirer" };
    Potard freq { "Fréquence"_u, "Fréquence de la bande (aussi en glissant son point de côté)."_u, " Hz" };
    Potard gain { "Gain", "Gain fixe de la bande (aussi en glissant son point haut / bas)."_u, " dB" };
    Potard q { "Q", "Largeur : petit = large, grand = étroit (aussi à la molette sur le point). Sur une coupe : la résonance."_u };
    Potard plage { "Plage", "Jusqu'où le gain bouge quand la voix dépasse le Seuil : négatif = la bande se creuse (aussi en glissant l'anneau)."_u, " dB" };
    Potard seuil { "Seuil", "Niveau de la voix dans la bande à partir duquel le gain bouge."_u, " dB" };
    Potard sortie { "Sortie", "Niveau de sortie de l'EQ."_u, " dB" };
};

//==============================================================================
// DE-ESSER : spectre, bande eclairee (bords a glisser), plafond, baisse ; jauge a droite ; en bas, les S trouves.
class EcranDeEsser : public Ecran
{
public:
    explicit EcranDeEsser (PluginProcessor& p) : proc (p), a (p.apvts)
    {
        hist.fill (0.0f);
        setTooltip ("Spectre de la voix. Bande éclairée = là où le de-esser agit : glisse ses bords (Maj = fin, double-clic = défaut). Pointillé = le plafond, il suit le niveau de la voix. Orange = la baisse, fréquence par fréquence ; en bas, les S trouvés dans le temps."_u);
    }
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1); }
    Echelle echelle() const { return Echelle (zone().withTrimmedRight (30)); }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double t) override
    {
        fondEcran (g, z);
        const float bas = 40, hS = z.getHeight() - bas, y0 = z.getY();
        const auto e = echelle();
        auto yDb = [&] (float v) { return y0 + juce::jlimit (0.0f, 1.0f, (10 - v) / 110) * (hS - 14) + 4; };
        for (double f : { 100.0, 1000.0, 10000.0 })
        {
            g.setColour (colours::text.withAlpha (0.08f));
            g.drawVerticalLine ((int) e.x (f), y0, y0 + hS);
        }
        texte (g, "100", e.x (100) + 3, y0 + hS - 7, 9.0f, colours::dim);
        texte (g, "1k", e.x (1000) + 3, y0 + hS - 7, 9.0f, colours::dim);
        texte (g, "10k", e.x (10000) + 3, y0 + hS - 7, 9.0f, colours::dim);
        const bool on = actif (a, "ds_on");
        const float fb = std::min (valeur (a, "ds_bas"), valeur (a, "ds_haut")), fh = std::max (valeur (a, "ds_bas"), valeur (a, "ds_haut"));
        const float xb = e.x (fb), xh = e.x (fh);
        g.setColour (colours::accent.withAlpha (on ? 0.07f : 0.03f));
        g.fillRect (xb, y0, xh - xb, hS);
        const auto& D = proc.lireDeEsser();
        const int n = vox::DeEsser::nbAff;
        auto fP = [&] (int p) { return 20.0 * std::pow (1000.0, (double) p / (n - 1)); };
        bool vivant = false;
        for (int p = 0; p < n; ++p)
            if (D.affE[(size_t) p].load() > -119)
                vivant = true;
        if (vivant)
        {
            juce::Path sp;
            for (int p = 0; p < n; ++p)
            {
                const float x = e.x (fP (p)), y = yDb (D.affE[(size_t) p].load());
                if (p == 0)
                    sp.startNewSubPath (x, y);
                else
                    sp.lineTo (x, y);
            }
            g.setColour (colours::text.withAlpha (0.45f));
            g.strokePath (sp, juce::PathStrokeType (1.5f));
            sp.lineTo (e.x (20000), y0 + hS);
            sp.lineTo (e.x (20), y0 + hS);
            sp.closeSubPath();
            g.setColour (colours::text.withAlpha (0.06f));
            g.fillPath (sp);
            if (on)
            {
                const float y = yDb (D.affPlafond.load());
                pointilles (g, { xb, y, xh, y }, colours::text.withAlpha (0.55f), 1.0f, 4, 4);
                texte (g, "plafond", xh - 4, y - 8, 9.0f, colours::dim, juce::Justification::centredRight);
                juce::Path rp;
                rp.startNewSubPath (xb, y0);
                for (int p = 0; p < n; ++p)
                {
                    const double f = fP (p);
                    if (f < fb || f > fh)
                        continue;
                    rp.lineTo (e.x (f), y0 + D.affR[(size_t) p].load() / 24.0f * 0.4f * hS);
                }
                rp.lineTo (xh, y0);
                rp.closeSubPath();
                g.setColour (colours::accent.withAlpha (0.22f));
                g.fillPath (rp);
                g.setColour (colours::accent);
                g.strokePath (rp, juce::PathStrokeType (2.0f));
            }
        }
        // bords de la bande
        for (int k = 0; k < 2; ++k)
        {
            const float x = k == 0 ? xb : xh, y = y0 + hS * 0.62f;
            const bool sur = survol == k || glisse == k;
            const float r = sur ? 7.0f : 6.0f;
            pointilles (g, { x, y0, x, y0 + hS }, colours::accent.withAlpha (sur ? 0.6f : 0.3f), 1.0f);
            losange (g, x, y, r, sur ? colours::accent : colours::background, colours::accent);
            texte (g, sur ? fmtHz (k == 0 ? fb : fh) : juce::String (k == 0 ? "BAS" : "HAUT"), x + (k == 0 ? -10.0f : 10.0f), y, 8.0f,
                   sur ? colours::text : colours::dim, k == 0 ? juce::Justification::centredRight : juce::Justification::centredLeft, ! sur);
        }
        // jauge de baisse a droite, avec la crete
        const float red = on ? proc.mesDeEsser.load() : 0.0f;
        if (t - creteT > 1.2 || red > crete)
        {
            crete = red;
            creteT = t;
        }
        const float W = z.getRight();
        g.setColour (colours::line);
        g.fillRect (W - 18, y0 + 4, 4.0f, hS - 18);
        g.setColour (colours::accent);
        g.fillRect (W - 18, y0 + 4, 4.0f, juce::jlimit (0.0f, 1.0f, red / 24) * (hS - 18));
        g.setColour (colours::text);
        g.fillRect (W - 21, y0 + 4 + juce::jlimit (0.0f, 1.0f, crete / 24) * (hS - 18), 10.0f, 1.5f);
        texte (g, crete > 0.05f ? "-" + juce::String (crete, 1) : "0", W - 16, y0 + hS - 6, 10.0f, crete > 0.05f ? colours::text : colours::dim,
               juce::Justification::centred);
        // historique des S
        if (t - histT > 0.033)
        {
            histT = t;
            hist[(size_t) histK] = red;
            histK = (histK + 1) % (int) hist.size();
        }
        g.setColour (colours::line);
        g.drawHorizontalLine ((int) (y0 + hS), z.getX(), z.getRight());
        const int H = (int) hist.size();
        const float bw = z.getWidth() / H;
        for (int k = 0; k < H; ++k)
        {
            const float v = hist[(size_t) ((histK + k) % H)];
            if (v < 0.1f)
                continue;
            const float h = juce::jlimit (0.0f, 1.0f, v / 12) * (bas - 10);
            g.setColour (colours::accent.withAlpha (0.35f + 0.65f * juce::jlimit (0.0f, 1.0f, v / 8)));
            g.fillRect (z.getX() + k * bw, y0 + hS + 5, std::max (1.0f, bw - 1), h);
        }
        texte (g, ! on ? u8 ("module éteint") : (actif (a, "ds_delta") ? u8 ("écoute de ce qui est retiré") : u8 ("S trouvés")), z.getX() + 6,
               z.getBottom() - 10, 9.0f, colours::dim);
    }
    int proche (float x) const
    {
        const auto e = echelle();
        const float db = std::abs (x - e.x (valeur (a, "ds_bas"))), dh = std::abs (x - e.x (valeur (a, "ds_haut")));
        return std::min (db, dh) > 24 ? -1 : (db <= dh ? 0 : 1);
    }
    static const char* id (int k) { return k == 0 ? "ds_bas" : "ds_haut"; }
    void mouseMove (const juce::MouseEvent& ev) override
    {
        survol = proche (ev.position.x);
        setMouseCursor (survol >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseExit (const juce::MouseEvent&) override { survol = -1; }
    void mouseDown (const juce::MouseEvent& ev) override
    {
        glisse = proche (ev.position.x);
        if (glisse < 0)
            return;
        geste (a, id (glisse), true);
        dernier = ev.position.x;
        virt = echelle().x (valeur (a, id (glisse)));
    }
    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (glisse < 0)
            return;
        virt += (ev.position.x - dernier) * (ev.mods.isShiftDown() ? 0.2f : 1.0f);
        dernier = ev.position.x;
        regler (a, id (glisse), (float) (std::round (echelle().f (virt) / 10) * 10));
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (glisse >= 0)
            geste (a, id (glisse), false);
        glisse = -1;
    }
    void mouseDoubleClick (const juce::MouseEvent& ev) override
    {
        if (const int k = proche (ev.position.x); k >= 0)
            parDefaut (a, id (k));
    }

private:
    PluginProcessor& proc;
    Apvts& a;
    std::array<float, 160> hist {};
    int histK = 0, survol = -1, glisse = -1;
    double histT = 0, creteT = 0;
    float crete = 0, dernier = 0, virt = 0;
};

class PageDeEsser : public Page
{
public:
    explicit PageDeEsser (PluginProcessor& p) : Page (p), ecran (p)
    {
        ajouter (ecran);
        ajouter (mode);
        ajouter (delta.bouton);
        mode.lier (a, "ds_large");
        delta.lier (a, "ds_delta");
        for (auto* q : { &bas, &haut, &seuil, &reduction })
            ajouter (q->knob);
        bas.lier (a, "ds_bas");
        haut.lier (a, "ds_haut");
        seuil.lier (a, "ds_seuil");
        reduction.lier (a, "ds_reduction");
    }
    void resized() override
    {
        cadres.clear();
        auto r = getLocalBounds();
        cadres.push_back ({ r, "De-esser" });
        auto in = r.reduced (m::gap);
        auto tete = in.removeFromTop (m::row);
        delta.bouton.setBounds (tete.removeFromRight (110));
        tete.removeFromRight (8);
        mode.setBounds (tete.removeFromRight (190));
        in.removeFromTop (8);
        auto bas = in.removeFromBottom (m::knobHeight);
        in.removeFromBottom (m::gap);
        ecran.setBounds (in);
        rangee (bas, { &this->bas, &haut, &seuil, &reduction }, 8);
    }

private:
    EcranDeEsser ecran;
    Segments mode { { "Spectral", "Large" },
                    { "Spectral : chaque fréquence de la bande est baissée selon ce qu'elle dépasse (le plus précis).",
                      "Large : une seule baisse pour toute la bande (plus classique)." } };
    Bascule delta { "Écoute S"_u, "Écouter seulement ce que le de-esser retire (les S)."_u };
    Potard bas { "Bas", "Bord bas de la bande surveillée. Plus bas : attrape aussi les « ch » et les « j » ; trop bas : la voix perd de sa présence."_u, " Hz" };
    Potard haut { "Haut", "Bord haut de la bande. Plus bas : laisse l'air de la voix intact."_u, " Hz" };
    Potard seuil { "Seuil", "Plafond des S par rapport au corps de la voix (suivi tout seul). Plus bas : plus de S attrapés, et plus fort."_u, " dB" };
    Potard reduction { "Réduction"_u, "Baisse maximale. Au-delà de 10 dB, les S peuvent sonner zozotés : écouter avec Écoute S."_u, " dB" };
};

//==============================================================================
// COMP : forme d'onde (centre = -48 dB, bords = 0 dBFS), blanc = entree, orange = sortie ; un seuil par etage a
// glisser ; en bas la reduction de chaque etage.
inline juce::Colour coulEtage (int k) { return colours::track (k + 1); }
inline const char* nomsTypesCp[5] = { "—", "Opto", "VCA", "FET", "Clip" };

class EcranComp : public Ecran
{
public:
    explicit EcranComp (PluginProcessor& p) : proc (p), a (p.apvts)
    {
        setTooltip ("Forme d'onde de la lead : blanc = entrée, orange = sortie. Chaque trait de couleur est le seuil d'un étage : glisse-le haut / bas (Maj = fin, double-clic = défaut). En bas, la réduction de chaque étage."_u);
    }
    struct Geo
    {
        float bas, h, mid;
        float y (double db, int sgn) const { return mid - sgn * juce::jlimit (0.0f, 1.0f, (float) (db + 48) / 48) * (h / 2 - 2); }
    };
    Geo geo() const
    {
        const auto z = getLocalBounds().toFloat().reduced (1);
        const float bas = 44, h = z.getHeight() - bas - 8;
        return { bas, h, z.getY() + 4 + h / 2 };
    }
    static juce::String id (int k, const char* s) { return "cp" + juce::String (k + 1) + "_" + s; }
    void draw (juce::Graphics& g, juce::Rectangle<float> z, double) override
    {
        fondEcran (g, z);
        const auto G = geo();
        const float Wv = z.getWidth() - 70, x0 = z.getX();
        for (int db : { -6, -12, -24, -36 })
        {
            for (int s : { 1, -1 })
            {
                g.setColour (colours::text.withAlpha (0.05f));
                g.drawHorizontalLine ((int) G.y (db, s), x0, x0 + Wv);
            }
            texte (g, juce::String (db), x0 + Wv + 4, G.y (db, 1), 9.0f, colours::dim);
        }
        g.setColour (colours::text.withAlpha (0.12f));
        g.drawHorizontalLine ((int) G.mid, x0, x0 + Wv);
        auto& Hc = proc.histoComp;
        const int N = 640, T = vox::HistoComp::taille;
        const int64_t fin = Hc.fin.load();
        const float cw = Wv / N;
        auto dbOf = [] (float v) { return 20.0f * std::log10 (v + 1e-9f); };
        auto cas = [&] (int j, int c) {
            const int64_t k = fin - N + j;
            return k < 0 ? 0.0f : Hc.cases[(size_t) (k & (T - 1))][(size_t) c].load (std::memory_order_relaxed);
        };
        for (int j = 0; j < N; ++j)
        {
            const float xi = cas (j, 0), xo = cas (j, 1);
            if (xi <= 0 && xo <= 0)
                continue;
            const float x = x0 + j * cw, yi = G.y (dbOf (xi), 1), yo = G.y (dbOf (xo), 1);
            g.setColour (colours::text.withAlpha (0.22f));
            g.fillRect (x, yi, std::max (1.0f, cw), 2 * (G.mid - yi));
            g.setColour (colours::accent.withAlpha (0.75f));
            g.fillRect (x, yo, std::max (1.0f, cw), 2 * (G.mid - yo));
        }
        for (int k = 0; k < 3; ++k)
        {
            const int type = (int) valeur (a, id (k, "type"));
            if (type == vox::eteint)
                continue;
            const bool sur = survol == k || glisse == k;
            const auto col = coulEtage (k).withAlpha (sur ? 1.0f : 0.75f);
            const float s = valeur (a, id (k, "seuil"));
            for (int sg : { 1, -1 })
            {
                const float y = G.y (s, sg);
                if (type == vox::clip)
                {
                    g.setColour (col);
                    g.drawLine (x0, y, x0 + Wv, y, sur ? 2.0f : 1.5f);
                }
                else
                    pointilles (g, { x0, y, x0 + Wv, y }, col, sur ? 2.0f : 1.5f, 6, 4);
            }
            const float y = G.y (s, 1);
            g.setColour (colours::background);
            g.fillRect (x0 + Wv - 132, y - 8, 132.0f, 15.0f);
            texte (g, juce::String (k + 1) + " " + upper (nomsTypesCp[type]) + "  " + (s > 0 ? "+" : "") + juce::String (s, 1) + " dB", x0 + Wv - 8, y,
                   9.0f, sur ? colours::text : coulEtage (k), juce::Justification::centredRight, true);
        }
        // reduction par etage
        const float lh = (G.bas - 12) / 3, yb = z.getBottom() - G.bas + 6;
        g.setColour (colours::line);
        g.drawHorizontalLine ((int) (z.getBottom() - G.bas), x0, z.getRight());
        for (int k = 0; k < 3; ++k)
        {
            const float y = yb + k * lh;
            texte (g, juce::String (k + 1), x0 + 4, y + lh / 2, 9.0f, coulEtage (k), juce::Justification::centredLeft, true);
            if ((int) valeur (a, id (k, "type")) == vox::eteint)
                continue;
            const float w = (Wv - 16) / N;
            for (int j = 0; j < N; ++j)
            {
                const float v = cas (j, 2 + k);
                if (v < 0.1f)
                    continue;
                g.setColour (coulEtage (k).withAlpha (0.35f + 0.65f * juce::jlimit (0.0f, 1.0f, v / 12)));
                g.fillRect (x0 + 16 + j * w, y + 2, std::max (1.0f, w), juce::jlimit (0.08f, 1.0f, v / 12) * (lh - 4));
            }
            const float gr = actif (a, "cp_on") ? proc.mesComp[(size_t) k].load() : 0.0f;
            texte (g, gr > 0.05f ? "-" + juce::String (gr, 1) + " dB" : juce::String ("0 dB"), z.getRight() - 6, y + lh / 2, 10.0f,
                   gr > 0.05f ? colours::text : colours::dim, juce::Justification::centredRight);
        }
        if (! actif (a, "cp_on"))
            texte (g, u8 ("module éteint"), x0 + 6, z.getY() + 10, 10.0f, colours::dim);
    }
    int proche (float y) const
    {
        const auto G = geo();
        int best = -1;
        float bd = 12;
        for (int k = 0; k < 3; ++k)
        {
            if ((int) valeur (a, id (k, "type")) == vox::eteint)
                continue;
            for (int s : { 1, -1 })
                if (const float d = std::abs (y - G.y (valeur (a, id (k, "seuil")), s)); d < bd)
                {
                    bd = d;
                    best = k;
                }
        }
        return best;
    }
    void mouseMove (const juce::MouseEvent& ev) override
    {
        survol = proche (ev.position.y);
        setMouseCursor (survol >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseExit (const juce::MouseEvent&) override { survol = -1; }
    void mouseDown (const juce::MouseEvent& ev) override
    {
        glisse = proche (ev.position.y);
        if (glisse < 0)
            return;
        geste (a, id (glisse, "seuil"), true);
        sgn = ev.position.y < geo().mid ? 1 : -1;
        v0 = valeur (a, id (glisse, "seuil"));
        dernier = ev.position.y;
        acc = 0;
    }
    void mouseDrag (const juce::MouseEvent& ev) override
    {
        if (glisse < 0)
            return;
        acc += (ev.position.y - dernier) * (ev.mods.isShiftDown() ? 0.2f : 1.0f);
        dernier = ev.position.y;
        const float dbPx = 48 / (geo().h / 2 - 2);
        regler (a, id (glisse, "seuil"), std::round (juce::jlimit (-48.0f, 0.0f, v0 - sgn * acc * dbPx) * 2) / 2);
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (glisse >= 0)
            geste (a, id (glisse, "seuil"), false);
        glisse = -1;
    }
    void mouseDoubleClick (const juce::MouseEvent& ev) override
    {
        if (const int k = proche (ev.position.y); k >= 0)
            parDefaut (a, id (k, "seuil"));
    }

private:
    PluginProcessor& proc;
    Apvts& a;
    int survol = -1, glisse = -1, sgn = 1;
    float v0 = 0, dernier = 0, acc = 0;
};

// Un etage : pastille, titre, type (— Opto VCA FET Clip), Ratio (Durete pour le clipper) et Vitesse.
class BoiteEtage : public juce::Component, private juce::Timer
{
public:
    BoiteEtage (Apvts& ap, int k) : a (ap), n (k)
    {
        const juce::String p = "cp" + juce::String (k + 1) + "_";
        type.lier (a, p + "type");
        ratio.lier (a, p + "ratio");
        durete.lier (a, p + "ratio");
        vitesse.lier (a, p + "vitesse");
        addAndMakeVisible (type);
        addChildComponent (ratio.knob);
        addChildComponent (durete.knob);
        addAndMakeVisible (vitesse.knob);
        startTimerHz (8);
        timerCallback();
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (colours::background.withAlpha (0.35f));
        g.fillRoundedRectangle (r, m::corner);
        g.setColour (colours::line);
        g.drawRoundedRectangle (r, m::corner, 1.0f);
        g.setColour (coulEtage (n));
        g.fillEllipse (10, 10 + m::row / 2.0f - 4, 8, 8);
        texte (g, u8 ("Étage ") + juce::String (n + 1), 24, 10 + m::row / 2.0f, 10.0f, colours::text, juce::Justification::centredLeft, true);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (10);
        r.removeFromTop (m::row + 4);
        type.setBounds (r.removeFromTop (m::row));
        r.removeFromTop (6);
        auto ra = r.removeFromLeft (m::knobWidth).withHeight (m::knobHeight);
        ratio.knob.setBounds (ra);
        durete.knob.setBounds (ra);
        r.removeFromLeft (8);
        vitesse.knob.setBounds (r.removeFromLeft (m::knobWidth).withHeight (m::knobHeight));
    }
    void timerCallback() override
    {
        const int t = (int) valeur (a, "cp" + juce::String (n + 1) + "_type");
        ratio.knob.setVisible (t != vox::clip);
        durete.knob.setVisible (t == vox::clip);
        vitesse.knob.setAlpha (t == vox::clip ? 0.35f : 1.0f);
        const float al = t == vox::eteint ? 0.45f : 1.0f;
        ratio.knob.setAlpha (al);
        durete.knob.setAlpha (al);
    }

private:
    Apvts& a;
    int n;
    Segments type { { "—", "Opto", "VCA", "FET", "Clip" },
                    { "Étage éteint.", "Opto (esprit LA-2A) : lent et doux ; lisse une voix sans qu'on l'entende.",
                      "VCA (esprit SSL / dbx) : précis et neutre, tient le niveau.", "FET (esprit 1176) : très rapide, attrape les attaques, plus de mordant.",
                      "Clipper : écrêtage doux des pointes qui dépassent le seuil, sans temps de réaction." } };
    Potard ratio { "Ratio", "Force de la compression au-delà du seuil."_u, ":1" };
    Potard durete { "Dureté"_u, "Clipper : bas = arrondi dès le début, haut = presque un mur au seuil."_u };
    Potard vitesse { "Vitesse", "Attaque et relâche ensemble : à gauche très rapide, à droite lent et coulant."_u, " %" };
};

class PageComp : public Page
{
public:
    explicit PageComp (PluginProcessor& p) : Page (p), ecran (p), e1 (a, 0), e2 (a, 1), e3 (a, 2)
    {
        ajouter (ecran);
        ajouter (autoG.bouton);
        autoG.lier (a, "cp_auto");
        for (auto* e : { &e1, &e2, &e3 })
            ajouter (*e);
        for (auto* q : { &entree, &mix, &sortie })
            ajouter (q->knob);
        entree.lier (a, "cp_entree");
        mix.lier (a, "cp_mix");
        sortie.lier (a, "cp_sortie");
    }
    void resized() override
    {
        cadres.clear();
        auto r = getLocalBounds();
        cadres.push_back ({ r, "Compression" });
        auto in = r.reduced (m::gap);
        auto tete = in.removeFromTop (m::row);
        autoG.bouton.setBounds (tete.removeFromRight (110));
        in.removeFromTop (8);
        auto bas = in.removeFromBottom (m::knobHeight + 2 * m::row + 30);
        in.removeFromBottom (m::gap);
        ecran.setBounds (in);
        auto pots = bas.removeFromRight (3 * m::knobWidth + 16);
        pots.removeFromTop (2 * m::row + 14);
        bas.removeFromRight (m::gap);
        const int w = (bas.getWidth() - 2 * 10) / 3;
        for (auto* e : { &e1, &e2, &e3 })
        {
            e->setBounds (bas.removeFromLeft (w));
            bas.removeFromLeft (10);
        }
        rangee (pots, { &entree, &mix, &sortie }, 8);
    }

private:
    EcranComp ecran;
    BoiteEtage e1, e2, e3;
    Bascule autoG { "Gain auto", "Gain auto : chaque étage rend le niveau qu'il retire. Éteint par défaut : seuls Entrée et Sortie comptent."_u };
    Potard entree { "Entrée"_u, "Gain d'entrée : plus fort = les trois étages travaillent plus (les seuils ne bougent pas)."_u, " dB" };
    Potard mix { "Mix", "Compression parallèle : part de la voix compressée mélangée à la voix d'origine."_u, " %" };
    Potard sortie { "Sortie", "Niveau de sortie du module."_u, " dB" };
};
} // namespace vue
