#include "Effets.h"

namespace transi
{
void Effets::prepare (double sampleRate)
{
    sr = sampleRate;
    auto vider = [] (auto& p) { p.pret.store (nullptr); p.possede.reset(); };
    vider (filtre); vider (crush); vider (disto); vider (multi); vider (delai); vider (reverb); vider (comp);
    eq.sr = sr;
    // latences des modules sur-echantillonnes, lues sur de vrais modules regles comme ici
    auto f = std::make_unique<ccb::FilterProcessor>();
    ccb::FilterProcessor::Settings fs;
    fs.oversampling = ccb::FilterProcessor::Oversampling::x2;
    f->setSettings (fs);
    f->prepare (sr, maxMorceau);
    latFiltre = f->getLatencySamples();
    auto d = std::make_unique<ccb::DistortionProcessor>();
    ccb::DistortionProcessor::Settings ds;
    ds.oversampling = ccb::DistortionProcessor::Oversampling::x4;
    d->setSettings (ds);
    d->prepare (sr, maxMorceau);
    latDisto = d->getLatencySamples();
    auto c = std::make_unique<ccb::CompProcessor>();
    c->prepare (sr, maxMorceau);
    latComp = c->getLatencySamples();
}

template <typename M> void Effets::creer (Place<M>& p)
{
    if (p.possede != nullptr)
        return;
    p.possede = std::make_unique<M>();
    p.possede->prepare (sr, maxMorceau);
    p.pret.store (p.possede.get(), std::memory_order_release);
}

void Effets::assurer (const Lane& l)
{
    for (int fx = 0; fx < nbFx; ++fx)
        if (l.fx[(size_t) fx])
            switch (fx)
            {
                case fxFiltre: creer (filtre); break;
                case fxCrush: creer (crush); break;
                case fxDisto: creer (disto); break;
                case fxMulti: creer (multi); break;
                case fxDelai: creer (delai); break;
                case fxReverb: creer (reverb); break;
                case fxComp: creer (comp); break;
                default: break;
            }
}

int Effets::latence (int fx, const Lane& l) const noexcept
{
    if (! l.fx[(size_t) fx])
        return 0;
    if (fx == fxFiltre)
        return l.ch[chFiltre] == 2 ? 0 : latFiltre; // Clean est lineaire : rien a sur-echantillonner
    return fx == fxDisto ? latDisto : fx == fxComp ? latComp : 0;
}

int Effets::latenceMax (Type t) const noexcept { return latFiltre + latDisto + (t == Type::master ? latComp : 0); }

void Effets::regler (int fx, const Lane& l, const Valeurs& v, double bpm, bool fenetre) noexcept
{
    switch (fx)
    {
        case fxFiltre:
            if (auto* m = filtre.pret.load (std::memory_order_acquire))
            {
                ccb::FilterProcessor::Settings s;
                s.lpOn = v[f_lp] < 19500.0f;
                s.lpFreq = v[f_lp];
                s.hpOn = v[f_hp] > 21.0f;
                s.hpFreq = v[f_hp];
                s.lpRes = s.hpRes = v[f_res] * 0.01f;
                s.lpSlope = s.hpSlope = 24.0f;
                s.drive = v[f_drv] * 0.01f;
                s.mode = (ccb::FilterProcessor::Mode) l.ch[chFiltre];
                s.oversampling = l.ch[chFiltre] == 2 ? ccb::FilterProcessor::Oversampling::x1 : ccb::FilterProcessor::Oversampling::x2;
                m->setSettings (s);
            }
            break;
        case fxCrush:
            if (auto* m = crush.pret.load (std::memory_order_acquire))
            {
                ccb::CrushProcessor::Settings s;
                s.bits = v[c_bits];
                s.rateHz = v[c_rate];
                s.mix = v[c_mix] * 0.01f;
                s.mode = (ccb::CrushProcessor::Mode) l.ch[chCrush];
                m->setSettings (s);
            }
            break;
        case fxDisto:
            if (auto* m = disto.pret.load (std::memory_order_acquire))
            {
                ccb::DistortionProcessor::Settings s;
                s.drive = v[d_drv] * 0.01f;
                s.mode = (ccb::DistortionProcessor::Mode) l.ch[chDisto];
                // le coupe-haut du module s'arrete a 2 kHz : plus bas, son Tone prend le relais
                s.lowpassHz = juce::jmax (2000.0f, v[d_tone]);
                s.tone = v[d_tone] < 2000.0f ? -std::log (2000.0f / v[d_tone]) / std::log (2000.0f / 300.0f) : 0.0f;
                s.mix = v[d_mix] * 0.01f;
                s.oversampling = ccb::DistortionProcessor::Oversampling::x4;
                m->setSettings (s);
            }
            break;
        case fxMulti:
            if (auto* m = multi.pret.load (std::memory_order_acquire))
            {
                ccb::MultibandProcessor::Settings s;
                s.on = true;
                s.amount = v[m_amt] * 0.01f;
                s.time = juce::jlimit (0.0f, 1.0f, (v[m_time] / 0.75f - 25.0f) / 575.0f); // relachement affiche en ms
                m->setSettings (s);
            }
            break;
        case fxDelai:
            if (auto* m = delai.pret.load (std::memory_order_acquire))
            {
                ccb::DelayProcessor::Settings s;
                s.timeMs = v[dl_time];
                s.sync = l.ch[chDelaiSync] == 1;
                s.division = s.sync ? ccb::DelayProcessor::nearestDivision (v[dl_time], bpm) : 0;
                s.feedback = v[dl_fb] * 0.01f;
                s.tone = v[dl_tone] * 0.01f;
                s.age = v[dl_age] * 0.01f;
                s.width = v[dl_wid] * 0.01f;
                s.msFocus = v[dl_foc] * 0.01f;
                s.mode = (ccb::DelayProcessor::Mode) l.ch[chDelai];
                s.mix = v[dl_mix] * 0.01f;
                s.offset = v[dl_off] * 0.01f;
                s.duck = v[dl_duck] * 0.01f;
                s.timeChange = (ccb::DelayProcessor::TimeChange) l.ch[chDelaiTemps];
                s.pingPongStart = l.ch[chPingPong];
                m->setTempo (bpm);
                m->setSettings (s);
            }
            break;
        case fxReverb:
            if (auto* m = reverb.pret.load (std::memory_order_acquire))
            {
                ccb::ReverbProcessor::Settings s;
                s.decay = v[r_dec];
                s.size = v[r_size] * 0.01f;
                s.predelayMs = v[r_pre];
                s.predelaySync = l.ch[chPreSync] == 1;
                s.predelayDiv = s.predelaySync ? ccb::DelayProcessor::nearestDivision (juce::jmax (8.0f, v[r_pre]), bpm) : 4;
                s.diffusion = v[r_diff] * 0.01f;
                s.dampingHz = v[r_damp];
                s.bassMult = v[r_bass];
                s.erLevelDb = v[r_er] <= -39.9f ? -60.0f : v[r_er];
                s.modDepth = v[r_mod] * 0.01f;
                s.modRate = v[r_rate];
                s.focusLowHz = v[r_lo];
                s.focusHighHz = v[r_hi];
                s.width = v[r_wid] * 0.01f;
                s.freeze = fenetre && v[r_frz] >= 0.5f; // apres la fenetre, un son tenu finit de s'eteindre
                s.duckAmount = v[r_duck] * 0.01f;
                s.duckReleaseMs = v[r_drel];
                s.character = (ccb::ReverbProcessor::Character) l.ch[chReverb];
                s.mix = v[r_mix] * 0.01f;
                m->setTempo (bpm);
                m->setSettings (s);
            }
            break;
        case fxComp:
            if (auto* m = comp.pret.load (std::memory_order_acquire))
            {
                ccb::CompProcessor::Settings s;
                s.thresholdDb = v[k_thr];
                s.ratio = v[k_rat];
                s.mix = v[k_mix] * 0.01f;
                s.autoMakeup = true;
                m->setSettings (s);
            }
            break;
        default: break;
    }
}

void Effets::reset (int fx, const Lane& l, const Valeurs& v, double bpm, bool fenetre) noexcept
{
    regler (fx, l, v, bpm, fenetre);
    auto vider = [] (auto& p) { if (auto* m = p.pret.load (std::memory_order_acquire)) m->reset(); };
    switch (fx)
    {
        case fxFiltre: vider (filtre); break;
        case fxCrush: vider (crush); break;
        case fxDisto: vider (disto); break;
        case fxMulti: vider (multi); break;
        case fxDelai: vider (delai); break;
        case fxReverb: vider (reverb); break;
        case fxComp: vider (comp); break;
        case fxEq: eq.reset(); break;
        default: break;
    }
}

bool Effets::traiter (int fx, const Lane& l, const Valeurs& v, double bpm, bool fenetre, juce::AudioBuffer<float>& b) noexcept
{
    regler (fx, l, v, bpm, fenetre);
    auto passer = [&b] (auto& p)
    {
        auto* m = p.pret.load (std::memory_order_acquire);
        if (m != nullptr)
            m->process (b);
        return m != nullptr;
    };
    switch (fx)
    {
        case fxFiltre: return passer (filtre);
        case fxCrush: return passer (crush);
        case fxDisto: return passer (disto);
        case fxMulti: return passer (multi);
        case fxDelai: return passer (delai);
        case fxReverb: return passer (reverb);
        case fxComp: return passer (comp);
        case fxEq: eq.traiter (v, b, false); return true;
        default: return true;
    }
}

// ---------------------------------------------------------------- EQ : etagere grave 140 Hz, cloche, etagere aigue 5 kHz (SVF, Cytomic)
void Effets::Eq::reset() noexcept
{
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < 3; ++i)
            ic1[c][i] = ic2[c][i] = 0.0f;
    premier = true;
}

void Effets::Eq::traiter (const Valeurs& v, juce::AudioBuffer<float>& b, bool) noexcept
{
    const float cible[3] = { v[e_low], v[e_mid], v[e_high] };
    const float k0 = premier ? 1.0f : 1.0f - std::exp (-(float) b.getNumSamples() / (0.01f * (float) sr));
    for (int i = 0; i < 3; ++i)
        g[i] += (cible[i] - g[i]) * k0;
    fMid *= std::pow (v[e_freq] / fMid, k0);
    premier = false;
    const float freq[3] = { 140.0f, fMid, 5000.0f }, q[3] = { 0.7f, 0.9f, 0.7f };
    for (int i = 0; i < 3; ++i)
    {
        const float A = std::pow (10.0f, g[i] / 40.0f), w = (float) std::tan (juce::MathConstants<double>::pi * juce::jmin (freq[i] / sr, 0.45));
        const float G = i == 0 ? w / std::sqrt (A) : i == 2 ? w * std::sqrt (A) : w, k = i == 1 ? 1.0f / (q[i] * A) : 1.0f / q[i];
        const float a1 = 1.0f / (1.0f + G * (G + k)), a2 = G * a1, a3 = G * a2;
        const float m0 = i == 2 ? A * A : 1.0f, m1 = i == 0 ? k * (A - 1.0f) : i == 1 ? k * (A * A - 1.0f) : k * (1.0f - A) * A;
        const float m2 = i == 0 ? A * A - 1.0f : i == 1 ? 0.0f : 1.0f - A * A;
        for (int c = 0; c < juce::jmin (2, b.getNumChannels()); ++c)
        {
            auto* x = b.getWritePointer (c);
            for (int s = 0; s < b.getNumSamples(); ++s)
            {
                const float v3 = x[s] - ic2[c][i], v1 = a1 * ic1[c][i] + a2 * v3, v2 = ic2[c][i] + a2 * ic1[c][i] + a3 * v3;
                ic1[c][i] = 2.0f * v1 - ic1[c][i];
                ic2[c][i] = 2.0f * v2 - ic2[c][i];
                x[s] = m0 * x[s] + m1 * v1 + m2 * v2;
            }
        }
    }
}
} // namespace transi
