#include "Reglages.h"
#include <algorithm>
#include <cmath>

namespace transi
{
static const Reglage table[nbIds] = {
#define X(id, nom, court, fam, a, b, d, u, l, r0, r1) \
    { #id, nom, court, Famille::fam, (float) (a), (float) (b), (float) (d), Unite::u, l != 0, (float) (r0), (float) (r1) },
    TRANSI_REGLAGES (X)
#undef X
};

const Reglage& reglage (int id) noexcept { return table[juce::jlimit (0, (int) nbIds - 1, id)]; }
juce::String nomDe (int id) { return juce::String::fromUTF8 (reglage (id).nom); }
juce::String courtDe (int id) { return juce::String::fromUTF8 (reglage (id).court); }

int idDepuisCle (const juce::String& cle) noexcept
{
    for (int i = 0; i < nbIds; ++i)
        if (cle == table[i].cle)
            return i;
    return aucunId;
}

float vraie (int id, float y) noexcept
{
    const auto& q = reglage (id);
    return q.log ? q.a * std::pow (q.b / q.a, y) : q.a + (q.b - q.a) * y;
}

float norme (int id, float x) noexcept
{
    const auto& q = reglage (id);
    if (! std::isfinite (x))
        return 0.0f;
    if (q.log)
        return x <= q.a ? 0.0f : juce::jlimit (0.0f, 1.0f, std::log (x / q.a) / std::log (q.b / q.a));
    return juce::jlimit (0.0f, 1.0f, (x - q.a) / (q.b - q.a));
}

juce::String texteDe (int id, float y)
{
    const auto& q = reglage (id);
    const float x = vraie (id, y);
    auto n = [] (float v, int d) { return juce::String (v, d); };
    switch (q.unite)
    {
        case Unite::dB: return q.a <= -59.0f && y <= 0.0f ? juce::String ("silence") : (x > 0.05f ? "+" : "") + n (x, 1) + " dB";
        case Unite::pan: return std::abs (x) < 1.0f ? juce::String ("centre") : n (std::abs (x), 0) + (x < 0 ? " G" : " D");
        case Unite::Hz: return std::abs (x) >= 1000.0f ? n (x / 1000.0f, std::abs (x) >= 10000.0f ? 1 : 2) + " kHz" : n (x, std::abs (x) < 10.0f ? 2 : 0) + " Hz";
        case Unite::dt: return (x > 0.05f ? "+" : "") + n (x, 1) + " dt";
        case Unite::fois: return n (x, 2) + " x";
        case Unite::s: return n (x, 2) + " s";
        case Unite::ms: return n (x, 0) + " ms";
        case Unite::parS: return n (x, 0) + " /s";
        case Unite::ratio: return n (x, 1) + ":1";
        case Unite::bits: return n (x, 1) + " bits";
        case Unite::tenu: return x >= 0.5f ? "tenu" : "libre";
        case Unite::pc: break;
    }
    return n (x, 0) + " %";
}

float normeDepuisTexte (int id, const juce::String& t)
{
    const auto s = t.trim().toLowerCase().replaceCharacter (',', '.');
    if (s.startsWith ("sil"))
        return 0.0f;
    if (reglage (id).unite == Unite::pan && s.startsWith ("c"))
        return norme (id, 0.0f);
    if (reglage (id).unite == Unite::tenu)
        return s.startsWith ("t") || s.getFloatValue() >= 0.5f ? 1.0f : 0.0f;
    float x = s.getFloatValue();
    if (reglage (id).unite == Unite::Hz && s.contains ("k"))
        x *= 1000.0f;
    if (reglage (id).unite == Unite::pan && s.contains ("g"))
        x = -std::abs (x);
    return norme (id, x);
}

// ----------------------------------------------------------------
const InfoFx& infoFx (int fx) noexcept
{
    static const InfoFx infos[nbFx] = {
        { "filter", "Filtre", { f_hp, f_lp, f_res, f_drv }, { f_hp, f_lp, f_res, f_drv }, chFiltre },
        { "crush", "Crush", { c_bits, c_rate, c_mix }, { c_bits, c_rate, c_mix }, chCrush },
        { "dist", "Distorsion", { d_drv, d_tone, d_mix }, { d_drv, d_tone, d_mix }, chDisto },
        { "mb", "Multibande", { m_amt, m_time }, { m_amt, m_time }, -1 },
        { "delay", "Délai", { dl_time, dl_fb, dl_tone, dl_age, dl_wid, dl_foc, dl_mix, dl_off, dl_duck }, { dl_time, dl_fb, dl_tone, dl_mix }, chDelai },
        { "reverb", "Reverb", { r_mix, r_dec, r_size, r_pre, r_diff, r_er, r_lo, r_hi, r_damp, r_bass, r_mod, r_rate, r_wid, r_duck, r_drel, r_frz },
          { r_mix, r_dec, r_size, r_damp }, chReverb },
        { "eq", "EQ", { e_low, e_mid, e_freq, e_high }, { e_low, e_mid, e_freq, e_high }, -1 },
        { "comp", "Compression", { k_thr, k_rat, k_mix }, { k_thr, k_rat, k_mix }, -1 },
    };
    return infos[juce::jlimit (0, (int) nbFx - 1, fx)];
}

int fxDe (int id) noexcept
{
    switch (reglage (id).famille)
    {
        case Famille::filtre: return fxFiltre;
        case Famille::crush: return fxCrush;
        case Famille::disto: return fxDisto;
        case Famille::multibande: return fxMulti;
        case Famille::delai: return fxDelai;
        case Famille::reverb: return fxReverb;
        case Famille::eq: return fxEq;
        case Famille::comp: return fxComp;
        case Famille::niveau: case Famille::pan: case Famille::pitch: case Famille::source: case Famille::lfo: break;
    }
    return -1;
}

bool automatisable (int id) noexcept
{
    const int f = fxDe (id);
    if (f != fxDelai && f != fxReverb)
        return id != au_gain;
    const auto& c = infoFx (f).carte;
    return std::find (c.begin(), c.end(), id) != c.end();
}

const std::vector<int>& fxPossibles (Type t) noexcept
{
    static const std::vector<int> lane { fxFiltre, fxCrush, fxDisto, fxMulti, fxDelai, fxReverb },
        master { fxFiltre, fxEq, fxDisto, fxComp, fxMulti, fxDelai, fxReverb };
    return t == Type::master ? master : lane;
}

const char* cleChoix (int c) noexcept
{
    static const char* n[nbVerrousChoix] = { "table", "noise", "fmode", "cmode", "dmode", "dlmode", "rmode", "dlsync", "dltc", "dlpp", "rpsync", "uni", "root",
                                             "smp", "shape0", "shape1" };
    return n[juce::jlimit (0, (int) nbVerrousChoix - 1, c)];
}

const juce::StringArray& nomsChoix (int c)
{
    auto u = [] (std::initializer_list<const char*> l) { juce::StringArray a; for (auto* s : l) a.add (juce::String::fromUTF8 (s)); return a; };
    static const juce::StringArray noms[nbChoix] = {
        u ({ "Basique", "Harmoniques", "Pulse (PWM)", "Formant" }),
        u ({ "Blanc", "Rose", "Vinyle", "Digital", "Vent", "Pluie", "Radio" }),
        u ({ "Ladder", "Diode", "Clean" }), u ({ "Linear", "µ-law", "Sampler" }), u ({ "Soft", "Tube", "Diode", "Fuzz", "Fold" }),
        u ({ "Stereo", "Ping-Pong", "Mid-Side" }), u ({ "Modern", "Vintage" }), u ({ "ms", "Sync" }), u ({ "Tape", "Jump" }), u ({ "Gauche", "Droite" }),
        u ({ "ms", "Sync" }), {}, {}
    };
    return noms[juce::jlimit (0, (int) nbChoix - 1, c)];
}

const juce::StringArray& nomsFormes()
{
    static const juce::StringArray n { "Sinus", "Triangle", "Scie", juce::String::fromUTF8 ("Carré"), "Hasard" };
    return n;
}

const std::vector<int>& reglagesSource (Type t)
{
    static const std::vector<int> synth { wt_lvl, wt_pos, wt_det, wt_bld, wt_spr, wt_str, wt_shift, nz_lvl, nz_tone }, sample { sm_scan },
        grain { gr_pos, gr_size, gr_dens, gr_spray, gr_rev, gr_wide }, audio { au_hz }, rien;
    return t == Type::synth ? synth : t == Type::sample ? sample : t == Type::grain ? grain : t == Type::audio ? audio : rien;
}

const std::vector<int>& reglagesDe (Type t)
{
    auto fait = [] (Type type)
    {
        std::vector<int> v;
        auto ajoute = [&v] (const std::vector<int>& l) { v.insert (v.end(), l.begin(), l.end()); };
        if (type == Type::master)
            ajoute ({ m_in, pan, passage, pass_w });
        else
        {
            ajoute ({ vol, pan, pitch, passage, pass_w, out });
            ajoute (reglagesSource (type));
        }
        ajoute ({ l1_spd, l1_amt, l2_spd, l2_amt });
        for (int f : fxPossibles (type))
            ajoute (infoFx (f).ids);
        return v;
    };
    static const std::vector<int> listes[5] = { fait (Type::synth), fait (Type::sample), fait (Type::grain), fait (Type::master), fait (Type::audio) };
    return listes[(int) t];
}

juce::String nomType (Type t)
{
    switch (t)
    {
        case Type::synth: return juce::String::fromUTF8 ("Synthé");
        case Type::sample: return "Sample";
        case Type::grain: return "Granulaire";
        case Type::audio: return "Audio";
        case Type::master: break;
    }
    return "Master";
}
} // namespace transi
