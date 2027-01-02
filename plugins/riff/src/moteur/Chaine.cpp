#include "Chaine.h"

#include <cmath>
#include <utility>

namespace riff
{
ccb::EqProcessor::Settings versEq (const ReglagesEq& r) noexcept
{
    ccb::EqProcessor::Settings s;
    s.on = r.on;
    s.lcHz = r.bas;
    s.b1Hz = r.f1;
    s.b1Db = r.g1;
    s.b2Hz = r.f2;
    s.b2Db = r.g2;
    s.hcHz = r.haut;
    return s;
}
ccb::DistortionProcessor::Settings versSat (const ReglagesChaine& r) noexcept
{
    using D = ccb::DistortionProcessor;
    static constexpr D::Mode modes[] = { D::Mode::tube, D::Mode::diode, D::Mode::fuzz, D::Mode::fold };
    D::Settings s;
    s.mode = modes[juce::jlimit (0, 3, r.sat)];
    s.drive = r.drive;
    s.character = 0.45f;
    s.oversampling = D::Oversampling::x4;
    s.autoGain = true; // pousser le drive ne fait pas sauter le volume
    s.mix = juce::jlimit (0.0f, 1.0f, r.drive * 12); // tout en bas : rien du tout
    return s;
}
ccb::CompProcessor::Settings versComp (const ReglagesChaine& r) noexcept
{
    using M = ccb::CompProcessor::Mode;
    ccb::CompProcessor::Settings s;
    s.mode = r.comp == 0 ? M::opto : r.comp == 1 ? M::vca : M::fet;
    s.thresholdDb = -12 - 24 * r.force;
    s.ratio = 1 + 7 * r.force;
    s.attack = r.comp == 1 ? 0.5f : 0.45f;
    s.release = r.source == Pompe::soi ? 0.28f + 0.45f * r.pompe : 0.35f; // relache lente : le son pompe de lui-meme
    s.kneeDb = 9;
    s.scHpfHz = 90;
    s.color = 0.25f;
    s.makeupDb = r.make;
    s.bypass = r.force < 0.005f && r.make < 0.05f;
    return s;
}

void Chaine::preparer (double frequence, int bloc)
{
    sr = frequence;
    for (auto* e : { &eq1, &eq2 })
        e->prepare (sr, bloc);
    sat.setSettings (versSat ({})); // le surechantillonnage d'abord : il fixe la latence annoncee
    sat.prepare (sr, bloc);
    comp.setZeroLatency (true);
    comp.prepare (sr, bloc);
    vider();
}
void Chaine::vider() noexcept
{
    eq1.reset();
    eq2.reset();
    sat.reset();
    comp.reset();
    gr = gr2 = lo = hi = {};
    retard = retardG = {};
    ir = 0;
    rapide = lent = creux = 0;
    gainCreux = satG = compG = 1;
    red = 0;
    neuf = true;
}

void Chaine::ecouter (std::array<float, tailleEcoute>& s) const noexcept
{
    const int d = ie.load (std::memory_order_relaxed);
    for (int i = 0; i < tailleEcoute; ++i)
        s[(size_t) i] = ecoute[(size_t) ((d + i) % tailleEcoute)].load (std::memory_order_relaxed);
}

void Chaine::traiter (float* L, float* R, int n, const ReglagesChaine& r) noexcept
{
    jassert (n <= 256);
    float* io[2] = { L, R };
    juce::AudioBuffer<float> b (io, 2, n);
    eq1.setSettings (versEq (r.eq1));
    eq2.setSettings (versEq (r.eq2));
    sat.setSettings (versSat (r));
    comp.setSettings (versComp (r));
    eq1.process (b);

    // Serrer ne fait pas perdre le volume : ce que le seuil et le taux enlevent a un son ordinaire est rendu.
    const double rend = r.force < 0.005f || ! r.compOn ? 0.0 : (4 + 24 * r.force) * (1 - 1 / (1 + 7.0 * r.force));
    const double vise = r.niveau <= -47.9f ? 0.0 : std::pow (10.0, (r.niveau + rend) / 20), prof = r.source == Pompe::soi || ! r.compOn ? 0 : r.pompe;
    const double vSat = r.satOn ? 1 : 0, vComp = r.compOn ? 1 : 0;
    if (std::exchange (neuf, false)) // au reveil, les reglages sont deja en place
    {
        graves = r.graves;
        attaque = r.attaque;
        chaud = r.chaud;
        niveau = vise;
        pompe = prof;
        satG = vSat;
        compG = vComp;
    }

    // Les graves gardes passent a cote de la saturation ; l'attaque aussi, le temps qu'elle dure.
    const double k = 1 - std::exp (-1 / (0.02 * sr)), kg = 1 - std::exp (-2 * juce::MathConstants<double>::pi * 150 / sr);
    const double kr = 1 - std::exp (-1 / (0.0006 * sr)), kl = 1 - std::exp (-1 / (0.018 * sr));
    const int lat = juce::jlimit (0, 63, sat.getLatencySamples());
    float cote[2][256], part[256];
    for (int i = 0; i < n; ++i)
    {
        graves += k * (r.graves - graves);
        attaque += k * (r.attaque - attaque);
        const double a = std::abs (L[i]) + std::abs (R[i]);
        rapide += kr * (a - rapide);
        lent += kl * (a - lent);
        part[i] = (float) (attaque * 0.85 * juce::jlimit (0.0, 1.0, (rapide - lent * 1.4) / (rapide + 1.0e-4)));
        for (size_t c = 0; c < 2; ++c)
        {
            const float x = io[c][i];
            gr[c] += kg * (x - gr[c]);
            gr2[c] += kg * (gr[c] - gr2[c]);
            const float g = (float) (gr2[c] * graves);
            retard[c][(size_t) ir] = x;
            retardG[c][(size_t) ir] = g;
            const auto j = (size_t) ((ir - lat) & 63);
            io[c][i] = x - g;
            cote[c][i] = retardG[c][j];
            sec[c][(size_t) i] = retard[c][j];
        }
        ir = (ir + 1) & 63;
    }
    const auto glisser = [k] (double& g, double but) { g += k * (but - g); if (std::abs (but - g) < 1.0e-4) g = but; };
    const bool sature = r.satOn || satG > 0; // eteinte, elle ne calcule rien ; la latence annoncee ne change pas
    if (sature && satG <= 0)
        sat.reset();
    if (sature)
        sat.process (b);
    const double kh0 = juce::MathConstants<double>::twoPi / sr, kb = kh0 * 170;
    for (int i = 0; i < n; ++i)
    {
        chaud += k * (r.chaud - chaud);
        glisser (satG, vSat);
        const double kh = 1 - std::exp (-kh0 * (17000 - 12500 * chaud));
        for (size_t c = 0; c < 2; ++c)
        {
            double y = io[c][i] + cote[c][i];
            y += part[i] * (sec[c][(size_t) i] * 1.3 - y);
            lo[c] += kb * (y - lo[c]);
            y += lo[c] * 0.55 * chaud;
            hi[c] += kh * (y - hi[c]);
            io[c][i] = (float) (satG * hi[c] * (1 - 0.12 * chaud) + (1 - satG) * sec[c][(size_t) i]);
        }
    }
    eq2.process (b);
    {
        int w = ie.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            ecoute[(size_t) w].store (0.5f * (L[i] + R[i]), std::memory_order_relaxed);
            w = (w + 1) % tailleEcoute;
        }
        ie.store (w, std::memory_order_relaxed);
    }
    red = 0;
    if (r.compOn || compG > 0)
    {
        if (compG <= 0)
            comp.reset();
        for (size_t c = 0; c < 2; ++c)
            std::copy_n (io[c], n, cote[c]);
        comp.process (b);
        red = comp.getGainReductionDb();
        if (compG < 1 || ! r.compOn)
            for (int i = 0; i < n; ++i)
            {
                glisser (compG, vComp);
                for (size_t c = 0; c < 2; ++c)
                    io[c][i] = (float) (cote[c][i] + compG * (io[c][i] - cote[c][i]));
            }
    }

    const double kc = std::exp (-1 / (0.11 * sr)), ka = 1 - std::exp (-1 / (0.003 * sr));
    for (int i = 0; i < n; ++i)
    {
        niveau += k * (vise - niveau);
        pompe += k * (prof - pompe);
        creux *= kc;
        gainCreux += ka * (1 - pompe * std::min (1.0, creux * 1.15) - gainCreux);
        const float g = (float) (niveau * gainCreux);
        L[i] *= g;
        R[i] *= g;
    }
    if (prof > 0)
        red = juce::jmin (red, (float) (20 * std::log10 (juce::jmax (0.01, gainCreux))));
}
} // namespace riff
