#include "Dessins.h"

namespace ui = droz::ui;
using namespace riff;
using textes::u;

juce::Colour couleurEffet (int bloc)
{
    switch (bloc)
    {
        case PluginProcessor::bConv: return ui::colours::sable;
        case PluginProcessor::bStereo: return ui::colours::track (4);
        case PluginProcessor::bLofi: return ui::colours::track (5);
        case PluginProcessor::bDelay: return ui::colours::track (6);
        case PluginProcessor::bReverb: return ui::colours::track (1);
        default: return ui::colours::evolution;
    }
}

Ecran::Ecran (Partage& c, int s, int b) : ctx (c), seq (s), bloc (b)
{
    if (b == B::bEq1 || b == B::bEq2)
    {
        setTooltip (u ("Glisser les points : low cut, deux cloches, high cut. Double-clic sur un point : à plat. Derrière, le son en cours."));
        fft = std::make_unique<juce::dsp::FFT> (11);
        tampon.resize (4096);
    }
    else
        setTooltip (u (b == B::bFiltre ? "Glisser : Cutoff à l'horizontale, Résonance à la verticale. Double-clic : valeurs de départ."
                                       : "Glisser les points : chacun règle ce qui est écrit à côté. Double-clic sur un point : valeurs de départ."));
}
float Ecran::par (int p) const { return ctx.proc.entendu[(size_t) ind (p)].load (std::memory_order_relaxed); }

void Ecran::suivre()
{
    if (! isShowing())
        return;
    double s = 0;
    const bool son = PluginProcessor::estSon (bloc);
    for (int i = son ? 0 : (int) fConv, fin = son ? (int) finParSon : (int) fDosage; i < fin; ++i)
        s += (i + 1) * (double) par (i);
    for (int i = fConvDecay; ! son && i <= fOttAigu; ++i)
        s += (i + 1) * (double) par (i);
    const bool vivant = bloc == B::bComp || ((bloc == B::bEq1 || bloc == B::bEq2) && ctx.proc.calcule[(size_t) seq].load()) || (bloc == B::bLimiter && par (fLimiter) > 0.5f);
    if (vivant && fft != nullptr)
    {
        std::array<float, riff::Chaine::tailleEcoute> x;
        ctx.proc.ecouterChaine (seq, x);
        for (size_t i = 0; i < x.size(); ++i)
            tampon[i] = x[i] * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) x.size()));
        std::fill (tampon.begin() + (long) x.size(), tampon.end(), 0.0f);
        fft->performFrequencyOnlyForwardTransform (tampon.data());
        const double sr = juce::jmax (8000.0, ctx.proc.getSampleRate());
        for (size_t k = 0; k < spectre.size(); ++k)
        {
            const float f = versHz (((float) k + 0.5f) / (float) spectre.size());
            const int a = juce::jlimit (1, 1023, (int) (f * 0.95f * 2048 / sr)), b = juce::jlimit (a, 1023, (int) (f * 1.06f * 2048 / sr));
            float m = 0;
            for (int i = a; i <= b; ++i)
                m = juce::jmax (m, tampon[(size_t) i]);
            const float y = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (m / 512) + 3 * std::log2 (f / 1000) + 66) / 72);
            spectre[k] = juce::jmax (y, spectre[k] * 0.86f);
        }
    }
    if (vivant || std::abs (s - somme) > 1.0e-5)
    {
        somme = s;
        repaint();
    }
}

void Ecran::tracer (juce::Graphics& g, const std::function<float (float)>& f, juce::Colour c, bool plein, float trait) const
{
    const auto z = zone();
    juce::Path p;
    const int n = (int) z.getWidth();
    for (int i = 0; i <= n; ++i)
    {
        const float y = f ((float) i / (float) n);
        const juce::Point<float> q (z.getX() + (float) i, z.getBottom() - juce::jlimit (0.0f, 1.0f, std::isfinite (y) ? y : 0.0f) * z.getHeight());
        i == 0 ? p.startNewSubPath (q) : p.lineTo (q);
    }
    g.setColour (c);
    g.strokePath (p, juce::PathStrokeType (trait));
    if (plein)
    {
        p.lineTo (z.getBottomRight());
        p.lineTo (z.getBottomLeft());
        p.closeSubPath();
        g.setColour (c.withAlpha (0.12f));
        g.fillPath (p);
    }
}

void Ecran::paint (juce::Graphics& g)
{
    const auto z = zone();
    g.setColour (ui::colours::background);
    g.fillRoundedRectangle (z, ui::metrics::corner);
    g.setColour (ui::colours::line.withAlpha (0.3f));
    for (int k = 1; k < 4; ++k)
    {
        g.fillRect (z.getX() + z.getWidth() * 0.25f * (float) k, z.getY(), 1.0f, z.getHeight());
        g.fillRect (z.getX(), z.getY() + z.getHeight() * 0.25f * (float) k, z.getWidth(), 1.0f);
    }
    {
        juce::Graphics::ScopedSaveState garde (g);
        g.reduceClipRegion (z.toNearestInt());
        switch (bloc)
        {
            case B::bSource: source (g); break;
            case B::bFiltre: filtre (g); break;
            case B::bEnv: enveloppe (g); break;
            case B::bEq1:
            case B::bEq2: eq (g); break;
            case B::bSat:
            {
                const float d = 1 + 14 * std::pow (par (sDrive), 1.6f);
                const int type = juce::roundToInt (par (sSat));
                g.setColour (ui::colours::line);
                g.drawLine ({ z.getBottomLeft(), z.getTopRight() }, 1);
                tracer (g, [d, type] (float x) {
                    const float v = (2 * x - 1) * d;
                    float y = 0;
                    switch (type)
                    {
                        case 0: y = v > 0 ? std::tanh (v) : 0.85f * std::tanh (v * 1.2f); break;
                        case 1: y = v > 0 ? 1 - std::exp (-v) : -0.9f * (1 - std::exp (1.3f * v)); break;
                        case 2: y = juce::jlimit (-0.92f, 0.92f, v * 1.4f); break;
                        default: y = std::sin (v * 1.5f); break;
                    }
                    return 0.5f + 0.45f * y;
                }, par (sSatOn) > 0.5f ? ui::colours::accent : ui::colours::dim, false);
                break;
            }
            case B::bComp:
            {
                const float f = par (sForce), seuil = 0.85f - 0.55f * f, pente = 1 / (1 + 7 * f);
                tracer (g, [seuil, pente] (float x) { return x < seuil ? x : seuil + (x - seuil) * pente; }, par (sCompOn) > 0.5f ? ui::colours::accent : ui::colours::dim, false);
                const auto b = z.withTrimmedLeft (z.getWidth() - 15).reduced (3, 6);
                const float db = juce::jlimit (0.0f, 1.0f, -ctx.proc.reductionVue[(size_t) seq].load() / 24);
                g.setColour (ui::colours::line.withAlpha (0.5f));
                g.fillRect (b);
                g.setColour (ui::colours::evolution);
                g.fillRect (b.withHeight (b.getHeight() * db));
                break;
            }
            default: effet (g); break;
        }
        const bool eteint = bloc == B::bFiltre ? par (sFiltreOn) < 0.5f : bloc == B::bSat ? par (sSatOn) < 0.5f : bloc == B::bComp ? par (sCompOn) < 0.5f
                          : bloc == B::bEq1 ? par (sEq1) < 0.5f : bloc == B::bEq2 && par (sEq2) < 0.5f;
        points (g, eteint ? ui::colours::dim : PluginProcessor::estSon (bloc) ? ui::colours::accent : couleurEffet (bloc).withAlpha (par (std::array<int, 6> { fConv, fLarge, fLofi, fDelay, fReverb, fLimiter }[(size_t) (bloc - B::bConv)]) > 0.5f ? 1.0f : 0.45f));
    }
    g.setColour (ui::colours::line);
    g.drawRoundedRectangle (z, ui::metrics::corner, 1);
}

void Ecran::source (juce::Graphics& g)
{
    const auto c = ui::colours::accent;
    constexpr float pi2 = juce::MathConstants<float>::twoPi;
    switch ((Source) juce::roundToInt (par (sSource)))
    {
        case Source::analog:
        {
            const float o = par (sOnde), s = par (sSub);
            tracer (g, [o, s] (float x) { return 0.5f + 0.3f * (formeAnalog (o, std::fmod (x * 3.0f, 1.0f)) + 0.6f * s * std::sin (pi2 * x * 1.5f)); }, c, false);
            break;
        }
        case Source::fm:
        {
            const float r = par (sRatio), i = par (sIndice), fb = par (sRetour);
            tracer (g, [=] (float x) { const float e = std::exp (-2.2f * x); const float m = std::sin (pi2 * x * 3 * r + 2 * fb * std::sin (pi2 * x * 3 * r)); return 0.5f + 0.42f * std::sin (pi2 * x * 3 + i * e * m); }, c, false);
            break;
        }
        case Source::wavetable:
        {
            const int t = juce::roundToInt (par (sTable));
            const float p = par (sPosition);
            tracer (g, [=] (float x) { return 0.5f + 0.34f * lireTable (t, p, std::fmod (x * 2.0f, 1.0f), 110); }, c, false);
            break;
        }
        case Source::string:
        {
            const float m = par (sMute), d = par (sDoigt), k = 2 + 9 * m, q = par (sPlace);
            tracer (g, [=] (float x) { return 0.5f + 0.44f * std::exp (-k * x) * (std::sin (pi2 * x * 14) * (1 - 0.4f * q) + 0.5f * d * std::exp (-6 * x) * std::sin (pi2 * x * 57)); }, c, false, 1.3f);
            break;
        }
        case Source::mallet:
        case Source::nb:
        {
            static constexpr float rap[3] = { 3.9f, 2.76f, 2.3f };
            const float r = rap[juce::jlimit (0, 2, juce::roundToInt (par (sMatiere)))], a = par (sAnneau), t = par (sClair), d = par (sDurete);
            tracer (g, [=] (float x) { return 0.5f + 0.3f * std::exp (-(7 - 5.5f * a) * x) * (std::sin (pi2 * x * 9) + t * std::exp (-4 * x) * std::sin (pi2 * x * 9 * r) + 0.5f * d * std::exp (-16 * x) * std::sin (pi2 * x * 70)); }, c, false, 1.3f);
            break;
        }
    }
}

/** Attack, Decay, Sustain, Release : les durees sont resserrees, pour qu'une courte et une longue se lisent toutes les deux. */
static float resserre (float t, float max) { return std::pow (juce::jlimit (0.0f, 1.0f, t / max), 0.4f); }
static constexpr float xA = 0.02f, lA = 0.24f, xD = 0.05f, lD = 0.33f, xR = 0.03f, lR = 0.22f, hEnv = 0.88f, bEnveloppe = 0.04f;
void Ecran::enveloppe (juce::Graphics& g)
{
    const auto src = (Source) juce::roundToInt (par (sSource));
    const float s = src == Source::string || src == Source::mallet ? 0.0f : par (sSustain);
    const float a = xA + lA * resserre (par (sAttaqueA), 2), d = xD + lD * resserre (par (sTenue), 2), r = xR + lR * resserre (par (sRelache), 3);
    const bool libre = s < 0.001f && par (sRelache) > 2.99f; // elle finit toute seule
    const float fin = libre ? 1.0f : juce::jmin (0.72f, a + d + 0.12f);
    const auto niveau = [=] (float x) { return x < a ? x / a : s + (1 - s) * std::exp (-4.5f * (x - a) / d); };
    tracer (g, [=] (float x) { return bEnveloppe + hEnv * (x < fin ? niveau (x) : niveau (fin) * std::exp (-4.5f * (x - fin) / r)); }, ui::colours::accent, true);
    if (! libre)
    {
        const auto z = zone();
        g.setColour (ui::colours::dim.withAlpha (0.6f));
        for (float y = z.getY() + 4; y < z.getBottom() - 4; y += 6)
            g.fillRect (z.getX() + fin * z.getWidth(), y, 1.0f, 3.0f);
    }
}

void Ecran::filtre (juce::Graphics& g)
{
    const auto c = par (sFiltreOn) > 0.5f ? ui::colours::accent : ui::colours::dim;
    const float cut = par (sCut) / 9.97f, r = par (sRes), ouvre = par (sEnv) / 9.97f; // en octaves au-dessus de 20 Hz, comme versX
    const int t = juce::roundToInt (par (sFiltre));
    const auto forme = [r, t] (float ce) {
        return [=] (float x) {
            const float o = (x - ce) * 9.97f; // octaves depuis la coupure
            float db = -6 * std::log2 (1 + std::pow (2.0f, o * (t == 1 ? 3.0f : 4.0f))) + (6 + 18 * r) * r * std::exp (-o * o * (2 + 14 * r));
            if (t == 3)
                db = -26 + 30 * std::exp (-o * o * 3) + 24 * std::exp (-(o - 1.7f) * (o - 1.7f) * 5) + 14 * std::exp (-(o - 2.9f) * (o - 2.9f) * 7);
            return 0.62f + db / 60;
        };
    };
    if (ouvre > 0.01f)
        tracer (g, forme (juce::jmin (1.0f, cut + ouvre)), c.withAlpha (0.3f), false, 1);
    const auto f = forme (cut);
    tracer (g, f, c, true);
}

float Ecran::gainEq (float hz) const
{
    const int b = bloc == B::bEq1 ? sEq1 : sEq2;
    const auto cloche = [] (float f, float f0, float db) { const float o = std::log2 (f / f0); return db * std::exp (-o * o * 1.1f); };
    return -3.01f * std::log2 (1 + std::pow (par (b + 1) / hz, 4.0f)) * (par (b + 1) > 21 ? 1.0f : 0.0f) + cloche (hz, par (b + 2), par (b + 3)) + cloche (hz, par (b + 4), par (b + 5))
           - 3.01f * std::log2 (1 + std::pow (hz / par (b + 6), 4.0f)) * (par (b + 6) < 19900 ? 1.0f : 0.0f);
}

// Les ecrans des effets ont deux etages : le temps en haut, les frequences en bas
static constexpr float yBas = 0.06f, hBas = 0.28f, yHaut = 0.44f, hHaut = 0.48f;
static constexpr float xPre = 0.04f, lPre = 0.26f, xQueue = 0.4f, lQueue = 0.55f;

Ecran::Poignees Ecran::poignees() const
{
    Poignees r;
    const auto z = zone();
    const auto un = [&] (const char* nom, Axe x, Axe y) {
        if (r.n < (int) r.v.size())
            r.v[(size_t) r.n++] = { x, y, { z.getX() + lireAxe (x) * z.getWidth(), z.getBottom() - lireAxe (y) * z.getHeight() }, nom };
    };
    using L = Axe::Loi;
    const auto fixe = [] (float v) { return Axe { -1, v, 0, L::part }; };
    switch (bloc)
    {
        case B::bSource:
        {
            static constexpr int px[] = { sOnde, sRatio, sPosition, sPlace, sAnneau }, py[] = { sSub, sIndice, sWarp, sDoigt, sDurete };
            static const char* n[] = { "Wave, Sub", "Ratio, Amount", "Position, Warp", "Position, Finger", "Ring, Hardness" };
            const auto k = (size_t) juce::jlimit (0, 4, juce::roundToInt (ctx.proc.valeur (ind (sSource))));
            un (n[k], { px[k], 0.06f, 0.88f }, { py[k], 0.08f, 0.84f });
            break;
        }
        case B::bFiltre: un ("", { sCut, 1 / 9.97f, 8.4f / 9.97f }, { sRes, 0.3f, 0.6f }); break;
        case B::bEnv:
        {
            const auto src = (Source) juce::roundToInt (ctx.proc.valeur (ind (sSource)));
            const Axe a { sAttaqueA, xA, lA, L::duree }, d { sTenue, lireAxe (a) + xD, lD, L::duree };
            const bool tient = src != Source::string && src != Source::mallet;
            un ("A", a, fixe (bEnveloppe + hEnv));
            un (tient ? "D, S" : "D", d, tient ? Axe { sSustain, bEnveloppe, hEnv } : fixe (bEnveloppe));
            un ("R", { sRelache, juce::jmin (0.72f, lireAxe (d) + 0.12f) + xR, lR, L::duree }, fixe (bEnveloppe));
            break;
        }
        case B::bSat: un ("Drive, Chaleur", { sDrive, 0.08f, 0.84f }, { sChaud, 0.1f, 0.8f }); break;
        case B::bComp:
            un ("Compression", { sForce, 0.85f, -0.55f }, { sForce, 0.85f, -0.55f });
            un ("Make-up", fixe (0.8f), { sMake, 0.06f, 0.5f });
            break;
        case B::bEq1:
        case B::bEq2:
        {
            const int b = bloc == B::bEq1 ? sEq1 : sEq2;
            un ("", { b + 1, 0, 1, L::hz }, fixe (0.5f));
            un ("", { b + 2, 0, 1, L::hz }, { b + 3, 0.125f, 0.75f });
            un ("", { b + 4, 0, 1, L::hz }, { b + 5, 0.125f, 0.75f });
            un ("", { b + 6, 0, 1, L::hz }, fixe (0.5f));
            break;
        }
        case B::bConv:
            un ("Pre-delay", { fConvAvance, xPre, lPre }, fixe (yHaut));
            un ("Decay, Size", { fConvDecay, xQueue, lQueue }, { fConvTaille, yHaut, hHaut });
            un ("Low cut", { fConvBas, 0, 1, L::hz }, fixe (yBas + 0.5f * hBas));
            un ("Tone", fixe (0.86f), { fConvTon, yBas, hBas });
            break;
        case B::bStereo: un ("Width, Rate", { fLargeur, 0.52f, 0.42f }, { fVitesse, 0.1f, 0.76f }); break;
        case B::bLofi: un ("Wow, Drive", { fWow, 0.08f, 0.84f }, { fUsure, 0.1f, 0.78f }); break;
        case B::bDelay:
            un ("Time, Feedback", { fDelayTemps, 0.1f, 0.6f }, { fFeedback, yHaut, hHaut });
            un ("Age, Tone", { fDelayAge, 0.3f, 0.62f }, { fDelayTon, yBas, hBas });
            break;
        case B::bReverb:
            un ("Pre, Early", { fAvance, xPre, lPre }, { fPremieres, yHaut, hHaut });
            un ("Decay, Size", { fDuree, xQueue, lQueue }, { fTaille, yHaut, hHaut });
            un ("Low cut, Bass", { fBasse, 0, 1, L::hz }, { fGrave, yBas, hBas });
            un ("High cut", { fAigu, 0, 1, L::hz }, fixe (yBas + hBas));
            un ("Damp", { fAmorti, 0, 1, L::hz }, fixe (yBas + 0.15f * hBas));
            break;
        default:
            if (ctx.proc.valeur (fLimType) > 0.5f)
            {
                un ("Low", fixe (1 / 6.0f), { fOttGrave, 0.1f, 0.74f });
                un ("Mid", fixe (0.5f), { fOttMedium, 0.1f, 0.74f });
                un ("High", fixe (5 / 6.0f), { fOttAigu, 0.1f, 0.74f });
            }
            else
            {
                un ("Drive", fixe (0.3f), { fPousse, 0.1f, 0.74f });
                un ("Make-up", fixe (0.7f), { fRendu, 0.1f, 0.74f });
            }
            break;
    }
    return r;
}
float Ecran::lireAxe (const Axe& a) const
{
    if (a.p < 0)
        return a.de;
    const float v = ctx.proc.valeur (ind (a.p));
    const auto& d = table()[(size_t) ind (a.p)];
    return a.de + a.large * (a.loi == Axe::hz ? versX (v) : a.loi == Axe::duree ? resserre (v, d.max) : d.versPart (v));
}
void Ecran::poserAxe (const Axe& a, float place)
{
    if (a.p < 0)
        return;
    const auto& d = table()[(size_t) ind (a.p)];
    const float p = juce::jlimit (0.0f, 1.0f, (place - a.de) / a.large);
    const float v = a.loi == Axe::hz ? versHz (p) : a.loi == Axe::duree ? d.max * std::pow (p, 2.5f) : d.dePart (p);
    auto& q = ctx.proc.parametre (ind (a.p));
    const float n = q.convertTo0to1 (juce::jlimit (d.min, d.max, d.continu() ? v : std::round (v)));
    if (std::abs (n - q.getValue()) < 1.0e-6f)
        return;
    if (std::find (tenus.begin(), tenus.end(), ind (a.p)) == tenus.end()) // le type a change pendant le geste : ce n'est plus le reglage tenu
        return ctx.proc.poser (ind (a.p), q.convertFrom0to1 (n));
    q.setValueNotifyingHost (n);
}
int Ecran::proche (juce::Point<float> q) const
{
    const auto p = poignees();
    int k = p.n == 1 ? 0 : -1; // un seul point : tout l'ecran le prend
    float pres = 24;
    for (int i = 0; i < p.n && p.n > 1; ++i)
        if (const float d = p.v[(size_t) i].ou.getDistanceFrom (q); d < pres)
        {
            pres = d;
            k = i;
        }
    return k;
}
/** Les points, leur nom a cote, et en haut la valeur de celui qu'on vise. */
void Ecran::points (juce::Graphics& g, juce::Colour c)
{
    const auto z = zone();
    const auto p = poignees();
    const int ici = prise >= 0 ? prise : survol;
    const auto f = ui::body (10.5f);
    g.setFont (f);
    for (int i = 0; i < p.n; ++i)
    {
        const auto& q = p.v[(size_t) i];
        ui::dessinerPoint (g, q.ou, c, 1, i == ici, 10);
        if (q.nom[0] != 0)
        {
            const float l = juce::GlyphArrangement::getStringWidth (f, q.nom) + 2;
            g.setColour (i == ici ? ui::colours::text : ui::colours::dim);
            g.drawText (q.nom, juce::Rectangle<float> (juce::jlimit (z.getX() + 3, z.getRight() - l - 3, q.ou.x - l * 0.5f), q.ou.y - 19 < z.getY() + 13 ? q.ou.y + 7 : q.ou.y - 19, l, 12), juce::Justification::centred, false);
        }
    }
    if (ici < 0 || ici >= p.n)
        return;
    juce::String t;
    for (const auto& a : { p.v[(size_t) ici].x, p.v[(size_t) ici].y })
        if (a.p >= 0 && ! (t.isNotEmpty() && a.p == p.v[(size_t) ici].x.p))
            t << (t.isEmpty() ? "" : "   ") << ctx.proc.parametre (ind (a.p)).getCurrentValueAsText() << " " << ctx.proc.parametre (ind (a.p)).getLabel();
    g.setColour (ui::colours::background.withAlpha (0.75f));
    g.fillRect (z.withHeight (14));
    g.setColour (ui::colours::text);
    g.drawText (t.trim(), z.withHeight (14).reduced (4, 0), juce::Justification::centredRight, true);
}

void Ecran::eq (juce::Graphics& g)
{
    const bool on = par (bloc == B::bEq1 ? sEq1 : sEq2) > 0.5f;
    tracer (g, [this] (float x) {
        const float k = x * (float) (spectre.size() - 1);
        const auto i = (size_t) k;
        const float t = k - (float) i;
        return 0.9f * (spectre[i] * (1 - t) + spectre[juce::jmin (i + 1, spectre.size() - 1)] * t);
    }, ui::colours::dim.withAlpha (0.5f), true, 1);
    const auto c = on ? ui::colours::accent : ui::colours::dim;
    tracer (g, [this] (float x) { return 0.5f + gainEq (versHz (x)) / 40; }, c, false);
}

void Ecran::effet (juce::Graphics& g)
{
    const auto z = zone();
    const bool on = par (std::array<int, 6> { fConv, fLarge, fLofi, fDelay, fReverb, fLimiter }[(size_t) (bloc - B::bConv)]) > 0.5f;
    const auto c = couleurEffet (bloc).withAlpha (on ? 1.0f : 0.35f);
    constexpr float pi2 = juce::MathConstants<float>::twoPi;
    const auto part = [this] (int p) { return table()[(size_t) p].versPart (par (p)); };
    const auto etage = [&] { // la ligne entre le temps et les frequences
        g.setColour (ui::colours::line);
        g.fillRect (z.getX(), z.getBottom() - 0.39f * z.getHeight(), z.getWidth(), 1.0f);
    };
    // Une bande entre deux coupures, 12 dB par octave ; pente : de -1 (sombre) a 1 (clair)
    const auto bande = [&] (float bas, float haut, float pente) {
        tracer (g, [=] (float x) {
            const float hz = versHz (x);
            const float db = -3 * std::log2 (1 + std::pow (bas / hz, 4.0f)) - 3 * std::log2 (1 + std::pow (hz / haut, 4.0f)) + pente * 9 * (x - 0.5f) * 2;
            return yBas + hBas * juce::jlimit (0.0f, 1.1f, 0.6f + db / 30);
        }, c, true, 1.4f);
    };
    switch (bloc)
    {
        case B::bConv:
        {
            etage();
            const float t = par (fConvTaille), k = par (fConvTon), f = 46 - 30 * t, type = par (fConvType);
            const float x0 = xPre + lPre * part (fConvAvance), x1 = xQueue + lQueue * part (fConvDecay), a = 4.5f / juce::jmax (0.05f, x1 - x0);
            tracer (g, [=] (float x) {
                const float q = x - x0;
                return yHaut + 0.5f * hHaut + (q < 0 ? 0.0f : 0.48f * hHaut * std::exp (-a * q) * (std::cos (pi2 * f * q * (1 + 0.2f * type)) * (1 - 0.5f * k) + 0.5f * k * std::cos (pi2 * f * 2.7f * q)));
            }, c, false, 1.3f);
            bande (par (fConvBas), 40000, 2 * k - 1);
            break;
        }
        case B::bStereo:
        {
            const float w = par (fLargeur), v = par (fVitesse);
            if (juce::roundToInt (par (fLargeType)) == 3) // Cross : les deux sons, l'un vers l'autre
            {
                const float tours = v < 0.01f ? 0.0f : 0.5f + 3.5f * v;
                for (float s : { -1.0f, 1.0f })
                    tracer (g, [=] (float x) { return 0.5f + s * w * 0.42f * (tours > 0 ? std::cos (pi2 * tours * x) : 1.0f); }, c.withMultipliedAlpha (s < 0 ? 1.0f : 0.5f), false);
                break;
            }
            const float cx = z.getCentreX(), y0 = z.getBottom() - 8;
            const float dx = (0.02f + 0.42f * w) * z.getWidth(), y1 = z.getBottom() - (0.1f + 0.76f * v) * z.getHeight();
            juce::Path e; // ce que le son occupe, de gauche a droite
            e.startNewSubPath (cx, y0);
            e.lineTo (cx - dx, y1);
            e.quadraticTo (cx, y1 - 16, cx + dx, y1);
            e.closeSubPath();
            g.setColour (c.withMultipliedAlpha (0.16f));
            g.fillPath (e);
            g.setColour (c);
            g.strokePath (e, juce::PathStrokeType (1.6f));
            g.setColour (ui::colours::dim);
            g.fillRect (cx, z.getY() + 16, 1.0f, z.getHeight() - 24);
            break;
        }
        case B::bLofi:
        {
            const bool crush = par (fLofiType) > 0.5f;
            const float d = par (fUsure), w = par (fWow), n = crush ? 34 - 26 * d : 1000;
            tracer (g, [=] (float x) {
                const float q = crush ? std::floor (x * n) / n : x;
                const float y = std::sin (pi2 * (2 * q + 0.1f * w * std::sin (pi2 * q)));
                const float v = crush ? std::round (y * (9 - 6 * d)) / (9 - 6 * d) : std::tanh (y * (1 + 2.5f * d));
                return 0.5f + 0.36f * v;
            }, c, false);
            break;
        }
        case B::bDelay:
        {
            etage();
            // le premier echo tombe sous son point ; les suivants gardent le meme ecart
            const float x0 = 0.05f, pas = 0.05f + 0.6f * part (fDelayTemps), pied = z.getBottom() - yHaut * z.getHeight(), fb = part (fFeedback);
            const bool pp = juce::roundToInt (par (fDelayMode)) == 1;
            float h = 1;
            for (int k = 0; k < 40 && x0 + (float) k * pas < 1 && h > 0.02f; ++k)
            {
                g.setColour (k == 0 ? ui::colours::dim : pp && k % 2 == 0 ? c.withMultipliedAlpha (0.55f) : c);
                const float y = h * hHaut * z.getHeight();
                g.fillRect (z.getX() + (x0 + (float) k * pas) * z.getWidth() - 1.5f, pied - y, 3.0f, y);
                h *= juce::jmax (0.02f, fb);
            }
            bande (20, 20000 * std::pow (0.16f, par (fDelayAge)), par (fDelayTon));
            break;
        }
        case B::bReverb:
        {
            etage();
            const float x0 = xPre + lPre * part (fAvance), x1 = xQueue + lQueue * part (fDuree), e = part (fPremieres), t = par (fTaille);
            g.setColour (c);
            for (int k = 0; k < 5; ++k) // les premieres reflexions
            {
                const float h = e * hHaut * (1 - 0.13f * (float) k) * z.getHeight();
                g.fillRect (z.getX() + (x0 + (0.008f + 0.016f * t) * (float) k) * z.getWidth(), z.getBottom() - yHaut * z.getHeight() - h, 1.5f, h);
            }
            tracer (g, [=] (float x) {
                const float q = (x - x0) / juce::jmax (0.05f, x1 - x0); // 0 au depart, 1 quand elle est eteinte
                return yHaut + (q < 0 ? 0.0f : 0.8f * hHaut * juce::jmin (1.0f, q * (22 - 17 * t)) * juce::jmax (0.0f, std::exp (-3.2f * q) - 0.04f));
            }, c, false);
            const float bx = z.getX() + x1 * z.getWidth(), pied = z.getBottom() - yHaut * z.getHeight();
            g.setColour (c.withMultipliedAlpha (0.4f));
            g.fillRect (bx - 0.5f, pied - t * hHaut * z.getHeight(), 1.0f, t * hHaut * z.getHeight());
            bande (par (fBasse), par (fAigu), 0);
            g.setColour (c.withMultipliedAlpha (0.4f));
            g.fillRect (z.getX() + versX (par (fAmorti)) * z.getWidth(), z.getBottom() - (yBas + hBas) * z.getHeight(), 1.0f, hBas * z.getHeight());
            break;
        }
        default:
        {
            const bool ott = par (fLimType) > 0.5f;
            const float red = juce::jlimit (0.0f, 1.0f, -juce::Decibels::gainToDecibels (ctx.proc.ecraseVu.load()) / 18), bas = z.getBottom() - 0.1f * z.getHeight();
            const auto colonne = [&] (float x, int p, bool milieu) {
                const float l = z.getWidth() * (ott ? 0.24f : 0.3f), h = 0.74f * z.getHeight(), y = bas - part (p) * h, d = milieu ? bas - 0.5f * h : bas;
                g.setColour (c.withMultipliedAlpha (0.1f));
                g.fillRect (z.getX() + x * z.getWidth() - l / 2, bas - h, l, h);
                g.setColour (c.withMultipliedAlpha (0.35f));
                g.fillRect (juce::Rectangle<float>::leftTopRightBottom (z.getX() + x * z.getWidth() - l / 2, juce::jmin (y, d), z.getX() + x * z.getWidth() + l / 2, juce::jmax (y, d)));
            };
            if (ott)
                for (int i = 0; i < 3; ++i)
                    colonne ((float) (2 * i + 1) / 6, fOttGrave + i, true);
            else
            {
                colonne (0.3f, fPousse, false);
                colonne (0.7f, fRendu, true);
            }
            g.setColour (c); // ce qu'il retient en ce moment
            g.fillRect (z.getX() + 6, z.getBottom() - 6, (z.getWidth() - 12) * red, 3.0f);
            break;
        }
    }
}

void Ecran::mouseMove (const juce::MouseEvent& e)
{
    if (const int k = proche (e.position); std::exchange (survol, k) != k)
    {
        setMouseCursor (k >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}
void Ecran::mouseExit (const juce::MouseEvent&)
{
    survol = -1;
    repaint();
}
void Ecran::mouseDown (const juce::MouseEvent& e)
{
    prise = e.mods.isPopupMenu() ? -1 : proche (e.position);
    if (prise < 0)
        return;
    ctx.proc.retenirGeste();
    if (fft != nullptr)
        ctx.proc.poser (ind (bloc == B::bEq1 ? sEq1 : sEq2), 1);
    lacher();
    const auto tenue = poignees().v[(size_t) prise];
    tenus = { tenue.x.p < 0 ? -1 : ind (tenue.x.p), tenue.y.p < 0 || tenue.y.p == tenue.x.p ? -1 : ind (tenue.y.p) };
    for (const int i : tenus) // un seul geste du clic au relacher : l'automation de l'hote ne reprend pas la main entre-temps
        if (i >= 0)
            ctx.proc.parametre (i).beginChangeGesture();
    const auto p = tenue.ou;
    ecart = bloc == B::bFiltre || p.getDistanceFrom (e.position) > 24 ? juce::Point<float>() : p - e.position; // le point ne saute pas sous la souris
    bouger (e.position + ecart);
}
void Ecran::mouseDrag (const juce::MouseEvent& e)
{
    if (prise >= 0)
        bouger (e.position + ecart);
}
void Ecran::bouger (juce::Point<float> q)
{
    const auto z = zone();
    const auto p = poignees(); // le type peut changer pendant le geste, par l'hote
    if (prise >= p.n)
        return;
    const auto k = p.v[(size_t) prise];
    poserAxe (k.x, (q.x - z.getX()) / z.getWidth());
    if (k.y.p != k.x.p)
        poserAxe (k.y, (z.getBottom() - q.y) / z.getHeight());
    repaint();
}
void Ecran::mouseUp (const juce::MouseEvent&)
{
    lacher();
    prise = -1;
    repaint();
}
void Ecran::lacher()
{
    for (int& i : tenus)
        if (const int k = std::exchange (i, -1); k >= 0)
            ctx.proc.parametre (k).endChangeGesture();
}
void Ecran::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int k = proche (e.position);
    if (k < 0)
        return;
    const auto p = poignees().v[(size_t) k];
    ctx.proc.retenirGeste();
    for (const auto& a : { p.y, p.x })
        if (a.p >= 0)
        {
            ctx.proc.poser (ind (a.p), table()[(size_t) ind (a.p)].defaut);
            if (fft != nullptr) // une cloche revient a plat sans changer de frequence
                break;
        }
}
