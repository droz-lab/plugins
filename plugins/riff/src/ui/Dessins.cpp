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
    if (b == B::bFiltre)
        setTooltip (u ("Glisser : Cutoff à l'horizontale, Résonance à la verticale."));
    else if (b == B::bEq1 || b == B::bEq2)
    {
        setTooltip (u ("Glisser les points : low cut, deux cloches, high cut. Double-clic sur un point : à plat. Derrière, le son en cours."));
        fft = std::make_unique<juce::dsp::FFT> (11);
        tampon.resize (4096);
    }
    else
        setInterceptsMouseClicks (false, false);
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
void Ecran::enveloppe (juce::Graphics& g)
{
    const auto large = [] (float t, float max) { return std::pow (juce::jlimit (0.0f, 1.0f, t / max), 0.4f); };
    const auto src = (Source) juce::roundToInt (par (sSource));
    const float s = src == Source::string || src == Source::mallet ? 0.0f : par (sSustain);
    const float a = 0.02f + 0.24f * large (par (sAttaqueA), 2), d = 0.05f + 0.33f * large (par (sTenue), 2), r = 0.03f + 0.25f * large (par (sRelache), 3);
    const bool libre = s < 0.001f && par (sRelache) > 2.99f; // elle finit toute seule
    const float fin = libre ? 1.0f : juce::jmin (0.72f, a + d + 0.12f);
    const auto niveau = [=] (float x) { return x < a ? x / a : s + (1 - s) * std::exp (-4.5f * (x - a) / d); };
    tracer (g, [=] (float x) { return 0.04f + 0.88f * (x < fin ? niveau (x) : niveau (fin) * std::exp (-4.5f * (x - fin) / r)); }, ui::colours::accent, true);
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
    const auto z = zone();
    ui::dessinerPoint (g, { z.getX() + cut * z.getWidth(), z.getBottom() - juce::jlimit (0.05f, 0.95f, f (cut)) * z.getHeight() }, c, 1, isMouseOverOrDragging());
}

float Ecran::gainEq (float hz) const
{
    const int b = bloc == B::bEq1 ? sEq1 : sEq2;
    const auto cloche = [] (float f, float f0, float db) { const float o = std::log2 (f / f0); return db * std::exp (-o * o * 1.1f); };
    return -3.01f * std::log2 (1 + std::pow (par (b + 1) / hz, 4.0f)) * (par (b + 1) > 21 ? 1.0f : 0.0f) + cloche (hz, par (b + 2), par (b + 3)) + cloche (hz, par (b + 4), par (b + 5))
           - 3.01f * std::log2 (1 + std::pow (hz / par (b + 6), 4.0f)) * (par (b + 6) < 19900 ? 1.0f : 0.0f);
}

std::array<Ecran::Poignee, 4> Ecran::poignees() const
{
    const int b = bloc == B::bEq1 ? sEq1 : sEq2;
    const auto z = zone();
    const auto lire = [this] (int p) { return ctx.proc.valeur (ind (p)); };
    const auto ou = [&z] (float hz, float db) { return juce::Point<float> (z.getX() + versX (hz) * z.getWidth(), z.getCentreY() - db / 20 * z.getHeight() * 0.5f); };
    return { Poignee { b + 1, -1, ou (lire (b + 1), 0) }, { b + 2, b + 3, ou (lire (b + 2), lire (b + 3)) }, { b + 4, b + 5, ou (lire (b + 4), lire (b + 5)) }, { b + 6, -1, ou (lire (b + 6), 0) } };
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
    const auto p = poignees();
    for (int i = 0; i < 4; ++i)
        ui::dessinerPoint (g, p[(size_t) i].ou, c, 1, i == prise, 11);
}

void Ecran::effet (juce::Graphics& g)
{
    const auto z = zone();
    const bool on = par (std::array<int, 6> { fConv, fLarge, fLofi, fDelay, fReverb, fLimiter }[(size_t) (bloc - B::bConv)]) > 0.5f;
    const auto c = couleurEffet (bloc).withAlpha (on ? 1.0f : 0.35f);
    constexpr float pi2 = juce::MathConstants<float>::twoPi;
    g.setColour (c);
    switch (bloc)
    {
        case B::bConv:
        {
            const float t = par (fConvTaille), k = par (fConvTon), f = 30 - 18 * t, a = 9 - 6 * t + 22 * (1 - par (fConvDecay)), type = par (fConvType);
            tracer (g, [=] (float x) { return 0.5f + 0.44f * std::exp (-a * x) * (std::sin (pi2 * f * x * (1 + 0.2f * type)) * (1 - 0.5f * k) + k * std::sin (pi2 * f * 2.7f * x) * std::exp (-5 * x)); }, c, false, 1.3f);
            break;
        }
        case B::bStereo:
        {
            if (juce::roundToInt (par (fLargeType)) == 3) // Cross : les deux sons, l'un vers l'autre
            {
                const float w = par (fLargeur), v = par (fVitesse), tours = v < 0.01f ? 0.0f : 0.5f + 3.5f * v;
                for (float s : { -1.0f, 1.0f })
                    tracer (g, [=] (float x) { return 0.5f + s * w * 0.42f * (tours > 0 ? std::cos (pi2 * tours * x) : 1.0f); }, c.withMultipliedAlpha (s < 0 ? 1.0f : 0.5f), false);
                break;
            }
            const float w = par (fLargeur), cx = z.getCentreX(), y0 = z.getBottom() - 10, h = z.getHeight() - 24;
            for (float s : { -1.0f, 1.0f })
            {
                const juce::Point<float> p (cx + s * w * z.getWidth() * 0.44f, y0 - h * (1 - 0.25f * w));
                g.setColour (c);
                g.drawLine ({ { cx, y0 }, p }, 1.8f);
                juce::Path e;
                e.addEllipse (-9, -h * 0.34f, 18, h * 0.68f);
                g.setColour (c.withMultipliedAlpha (0.2f));
                g.fillPath (e, juce::AffineTransform::rotation (s * w * 0.9f).translated ((cx + p.x) * 0.5f, (y0 + p.y) * 0.5f));
            }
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
            static constexpr float noires[] = { 1.f / 24, 1.f / 16, 1.f / 12, 3.f / 32, 1.f / 8, 1.f / 6, 3.f / 16, .25f, 1.f / 3, .375f, .5f, 2.f / 3, .75f, 1, 4.f / 3, 1.5f, 2, 8.f / 3, 3, 4, 16.f / 3, 6, 8, 12 };
            const float pas = juce::jlimit (5.0f, z.getWidth() * 0.45f, z.getWidth() * noires[juce::jlimit (0, 23, juce::roundToInt (par (fDelayTemps)))] / 6);
            const bool pp = juce::roundToInt (par (fDelayMode)) == 1;
            float h = 1;
            int k = 0;
            for (float x = 8; x < z.getWidth() && h > 0.03f; x += pas, h *= k == 1 ? 0.8f : juce::jmax (0.02f, par (fFeedback)), ++k)
            {
                const float y = h * (z.getHeight() - 16) * (pp ? 0.5f : 1.0f);
                g.fillRect (z.getX() + x, pp && k % 2 == 1 ? z.getCentreY() : pp ? z.getCentreY() - y : z.getBottom() - 6 - y, 3.0f, y);
            }
            break;
        }
        case B::bReverb:
        {
            const float T = par (fDuree), a = par (fAvance) / 400, k = 14 / (1 + 1.6f * T);
            tracer (g, [=] (float x) { return x < a + 0.03f ? 0.04f : 0.04f + 0.86f * juce::jmin (1.0f, (x - a - 0.03f) * 30) * std::exp (-k * (x - a - 0.03f)); }, c, true);
            break;
        }
        default:
        {
            const bool ott = par (fLimType) > 0.5f;
            const int n = ott ? 3 : 1;
            const float red = juce::jlimit (0.0f, 1.0f, -juce::Decibels::gainToDecibels (ctx.proc.ecraseVu.load()) / 18), w = (z.getWidth() - 20) / (float) n;
            for (int i = 0; i < n; ++i)
            {
                const auto b = juce::Rectangle<float> (z.getX() + 10 + (float) i * w, z.getY() + 10, w - 5, z.getHeight() - 20);
                g.setColour (c.withMultipliedAlpha (0.25f));
                g.fillRect (b.withTrimmedTop (b.getHeight() * (0.55f - 0.4f * par (fPousse))));
                g.setColour (c);
                g.fillRect (b.withHeight (juce::jmax (1.5f, b.getHeight() * red)));
            }
            break;
        }
    }
}

void Ecran::mouseDown (const juce::MouseEvent& e)
{
    prise = bloc == B::bFiltre ? 0 : -1;
    if (fft != nullptr)
    {
        float proche = 24;
        const auto p = poignees();
        for (int i = 0; i < 4; ++i)
            if (const float d = p[(size_t) i].ou.getDistanceFrom (e.position); d < proche)
            {
                proche = d;
                prise = i;
            }
    }
    if (prise < 0)
        return;
    ctx.proc.retenirGeste();
    if (fft != nullptr)
        ctx.proc.poser (ind (bloc == B::bEq1 ? sEq1 : sEq2), 1);
    mouseDrag (e);
}
void Ecran::mouseDrag (const juce::MouseEvent& e)
{
    if (prise < 0)
        return;
    const auto z = zone();
    const float x = juce::jlimit (0.0f, 1.0f, (e.position.x - z.getX()) / z.getWidth()), y = juce::jlimit (0.0f, 1.0f, (z.getBottom() - e.position.y) / z.getHeight());
    if (bloc == B::bFiltre)
    {
        ctx.proc.poser (ind (sCut), juce::jlimit (1.0f, 9.4f, x * 9.97f));
        ctx.proc.poser (ind (sRes), juce::jlimit (0.0f, 1.0f, (y - 0.3f) / 0.6f));
        return;
    }
    const auto p = poignees()[(size_t) prise];
    const auto& d = table()[(size_t) ind (p.px)];
    ctx.proc.poser (ind (p.px), juce::jlimit (d.min, d.max, versHz (x)));
    if (p.py >= 0)
        ctx.proc.poser (ind (p.py), juce::jlimit (-15.0f, 15.0f, (y - 0.5f) * 40));
}
void Ecran::mouseUp (const juce::MouseEvent&) { prise = -1; repaint(); }
void Ecran::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (fft == nullptr)
        return;
    for (const auto& p : poignees())
        if (p.ou.getDistanceFrom (e.position) < 24)
        {
            const int q = ind (p.py >= 0 ? p.py : p.px);
            ctx.proc.retenirGeste (q);
            ctx.proc.poser (q, table()[(size_t) q].defaut);
            return;
        }
}
