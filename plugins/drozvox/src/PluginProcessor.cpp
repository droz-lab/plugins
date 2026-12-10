#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
constexpr int stateVersion = 1;

constexpr double retourReverbe = 0.32;                           // meme energie de reverbe que le prototype
constexpr double retardHumain[vox::nbHarmonies] = { 0.014, 0.022, 0.03, 0.018 }; // s, a Humain 100 %
constexpr float pan0[vox::nbHarmonies] = { -0.4f, 0.4f, 0.0f, -0.7f };
constexpr float vol0[vox::nbHarmonies] = { -6.0f, -6.0f, -6.0f, -9.0f };
constexpr int degre0[vox::nbHarmonies] = { 2, 4, -7, 7 }; // en degres de la gamme : tierce, quinte, octave dessous, octave
constexpr float eqVoixF0[4] = { 160, 600, 2800, 9000 }, eqVoixQ0[4] = { 0.7f, 1, 1, 0.7f };
const char* lettres[vox::nbHarmonies] = { "a", "b", "c", "d" };
const char* lettresMaj[vox::nbHarmonies] = { "A", "B", "C", "D" };
constexpr float eqFreq0[vox::nbBandesEq] = { 80, 200, 500, 1000, 2500, 5000, 8000, 12000 };
constexpr int eqType0[vox::nbBandesEq] = { vox::coupeBas, vox::plateauBas, vox::cloche, vox::cloche, vox::cloche, vox::cloche, vox::plateauHaut, vox::coupeHaut };

juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

void flottant (Layout& l, const juce::String& id, const juce::String& nom, float lo, float hi, float defaut, const juce::String& unite,
               float centre = 0.0f, float pas = 0.0f)
{
    juce::NormalisableRange<float> r (lo, hi, pas);
    if (centre != 0.0f && centre > lo && centre < hi)
        r.setSkewForCentre (centre);
    const float etendue = hi - lo;
    const int decimales = etendue >= 100.0f ? 0 : (etendue >= 10.0f ? 1 : 2);
    const bool hz = unite == "Hz";
    auto texte = [decimales, hz] (float v, int)
    {
        if (hz && v >= 1000.0f)
            return juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + "k";
        return juce::String (v, decimales);
    };
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, nom, r, defaut,
                                                        juce::AudioParameterFloatAttributes().withLabel (unite)
                                                            .withStringFromValueFunction (texte)));
}
void interrupteur (Layout& l, const juce::String& id, const juce::String& nom, bool defaut)
{
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, nom, defaut));
}
void liste (Layout& l, const juce::String& id, const juce::String& nom, const juce::StringArray& choix, int defaut)
{
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, nom, choix, defaut));
}
} // namespace

juce::String PluginProcessor::nomDegre (int degre, bool court)
{
    static const char* noms[15] = { "unisson", "seconde", "tierce", "quarte", "quinte", "sixte", "septième", "octave", "neuvième",
                                    "dixième", "onzième", "douzième", "treizième", "quatorzième", "deux octaves" };
    static const char* courts[15] = { "unis.", "2de", "3ce", "4te", "5te", "6te", "7e", "8ve", "9e", "10e", "11e", "12e", "13e", "14e", "2 oct" };
    const int n = std::min (14, std::abs (degre));
    if (court)
        return juce::String (degre > 0 ? "+" : (degre < 0 ? "-" : "")) + juce::String (n) + " " + u8 (courts[n]);
    if (degre == 0)
        return u8 ("unisson");
    return u8 (noms[n]) + (degre > 0 ? u8 (" au-dessus") : u8 (" en dessous"));
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    // Les identifiants et leur numero de version (1) ne changent JAMAIS apres une sortie.
    Layout l;
    flottant (l, "sortie", u8 ("Sortie"), -24, 12, 0, "dB");

    // Tune
    interrupteur (l, "tune_on", u8 ("Tune"), true);
    liste (l, "tune_tonique", u8 ("Tonique"), { "Do", "Do#", u8 ("Ré"), "Mib", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "Sib", "Si" }, 0);
    liste (l, "tune_gamme", u8 ("Gamme"), { u8 ("Chromatique"), u8 ("Majeur"), u8 ("Mineur"), u8 ("Mineur harmonique"), u8 ("Penta majeure"), u8 ("Penta mineure"), u8 ("Personnalisée") }, 1);
    {
        static const char* noms[12] = { "Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "Sib", "Si" };
        const bool majeur[12] = { true, false, true, false, true, true, false, true, false, true, false, true };
        for (int n = 0; n < 12; ++n)
            interrupteur (l, "tune_n" + juce::String (n), u8 ("Note ") + u8 (noms[n]), majeur[n]);
    }
    flottant (l, "tune_vitesse", u8 ("Vitesse"), 0, 400, 40, "ms", 80);
    flottant (l, "tune_vibrato", u8 ("Vibrato"), 0, 100, 70, "%");
    flottant (l, "tune_force", u8 ("Force"), 0, 100, 100, "%");
    flottant (l, "tune_tolerance", u8 ("Tolérance"), 0, 50, 0, "ct");
    flottant (l, "tune_formant", u8 ("Formant"), -12, 12, 0, "dt");
    flottant (l, "tune_transpo", u8 ("Transpo"), -12, 12, 0, "dt", 0, 1);

    // EQ
    interrupteur (l, "eq_on", u8 ("EQ"), true);
    flottant (l, "eq_sortie", u8 ("EQ sortie"), -24, 24, 0, "dB");
    const juce::StringArray typesEq { u8 ("Cloche"), u8 ("Plateau bas"), u8 ("Plateau haut"), u8 ("Coupe-bas"), u8 ("Coupe-haut"), u8 ("Coupe-bande") };
    for (int i = 0; i < vox::nbBandesEq; ++i)
    {
        const juce::String p = "eq" + juce::String (i + 1) + "_", n = "EQ " + juce::String (i + 1) + " ";
        interrupteur (l, p + "on", n + u8 ("allumée"), false);
        liste (l, p + "type", n + u8 ("type"), typesEq, eqType0[i]);
        flottant (l, p + "freq", n + u8 ("fréquence"), 10, 20000, eqFreq0[i], "Hz", 1000);
        flottant (l, p + "gain", n + u8 ("gain"), -30, 30, 0, "dB");
        flottant (l, p + "q", n + "Q", 0.1f, 40, 1, "", 1.5f);
        liste (l, p + "pente", n + u8 ("pente"), { "12 dB/oct", "24 dB/oct", "48 dB/oct" }, 1);
        interrupteur (l, p + "dyn", n + u8 ("dynamique"), false);
        flottant (l, p + "plage", n + u8 ("plage"), -24, 24, -6, "dB");
        flottant (l, p + "seuil", n + u8 ("seuil"), -80, 0, -30, "dB");
    }

    // De-esser
    interrupteur (l, "ds_on", u8 ("De-esser"), true);
    flottant (l, "ds_bas", u8 ("De-esser bas"), 1000, 20000, 4500, "Hz", 6000);
    flottant (l, "ds_haut", u8 ("De-esser haut"), 1000, 20000, 12000, "Hz", 6000);
    flottant (l, "ds_seuil", u8 ("De-esser seuil"), -40, 10, -12, "dB");
    flottant (l, "ds_reduction", u8 ("De-esser réduction"), 0, 24, 8, "dB");
    interrupteur (l, "ds_large", u8 ("De-esser large"), false);
    interrupteur (l, "ds_delta", u8 ("De-esser delta"), false);

    // Comp
    interrupteur (l, "cp_on", u8 ("Comp"), true);
    flottant (l, "cp_entree", u8 ("Comp entrée"), -24, 24, 0, "dB");
    flottant (l, "cp_mix", u8 ("Comp mix"), 0, 100, 100, "%");
    flottant (l, "cp_sortie", u8 ("Comp sortie"), -24, 24, 0, "dB");
    interrupteur (l, "cp_auto", u8 ("Comp gain auto"), false);
    const juce::StringArray typesCp { u8 ("Éteint"), "Opto", "VCA", "FET", "Clipper" };
    const int type0[3] = { vox::opto, vox::fet, vox::clip };
    const float seuil0[3] = { -18, -10, -3 }, ratio0[3] = { 2.5f, 4, 10.5f }, vit0[3] = { 50, 35, 50 };
    for (int i = 0; i < 3; ++i)
    {
        const juce::String p = "cp" + juce::String (i + 1) + "_", n = u8 ("Étage ") + juce::String (i + 1) + " ";
        liste (l, p + "type", n + "type", typesCp, type0[i]);
        flottant (l, p + "seuil", n + "seuil", -60, 0, seuil0[i], "dB");
        flottant (l, p + "ratio", n + "ratio", 1, 20, ratio0[i], ":1", 4);
        flottant (l, p + "vitesse", n + "vitesse", 0, 100, vit0[i], "%");
    }

    // Multibande
    interrupteur (l, "mb_on", u8 ("Multibande"), false);
    flottant (l, "mb_entree", u8 ("Multibande entrée"), -24, 24, 0, "dB");
    flottant (l, "mb_sortie", u8 ("Multibande sortie"), -24, 24, 0, "dB");
    flottant (l, "mb_quantite", u8 ("Multibande quantité"), 0, 100, 100, "%");
    const float coup0[nbMb - 1] = { 120, 2500 };
    for (int k = 0; k < nbMb - 1; ++k)
        flottant (l, "mb_coup" + juce::String (k + 1), u8 ("Coupure ") + juce::String (k + 1), 30, 16000, coup0[k], "Hz", 1000);
    for (int b = 0; b < nbMb; ++b)
    {
        const juce::String p = "mb" + juce::String (b + 1) + "_", n = "Bande " + juce::String (b + 1) + " ";
        flottant (l, p + "gain", n + "gain", -24, 24, 0, "dB");
        flottant (l, p + "seuil", n + "seuil", -80, 0, -24, "dB");
        flottant (l, p + "ratio", n + "ratio", 1, 20, 3, ":1", 4);
        flottant (l, p + "seuilh", n + "seuil haut", -80, 0, -45, "dB");
        flottant (l, p + "ratioh", n + "ratio haut", 1, 10, 1.5f, ":1", 3);
        flottant (l, p + "maxh", n + u8 ("remontée max"), 0, 24, 6, "dB");
        flottant (l, p + "vitesse", n + "vitesse", 0, 100, 40, "%");
        interrupteur (l, p + "on", n + u8 ("active"), true);
        interrupteur (l, p + "solo", n + "solo", false);
    }

    // Doubleur
    interrupteur (l, "db_on", u8 ("Doubleur"), false);
    flottant (l, "db_volume", u8 ("Doubleur volume"), -36, 0, -9, "dB");
    flottant (l, "db_largeur", u8 ("Doubleur largeur"), 0, 100, 80, "%");
    flottant (l, "db_ecart", u8 ("Doubleur écart"), 5, 60, 18, "ms");
    flottant (l, "db_desaccord", u8 ("Doubleur désaccord"), 0, 40, 9, "ct");
    flottant (l, "db_variation", u8 ("Doubleur variation"), 0, 100, 40, "%");

    // Harmonies
    interrupteur (l, "harm_on", u8 ("Harmonies"), true);
    interrupteur (l, "harm_seules", u8 ("Harmonies seules"), false);
    for (int v = 0; v < vox::nbHarmonies; ++v)
    {
        const juce::String p = juce::String ("h") + lettres[v] + "_", n = juce::String ("Voix ") + lettresMaj[v] + " ";
        interrupteur (l, p + "on", n + u8 ("allumée"), false);
        l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { p + "degre", 1 }, n + u8 ("degré"), -14, 14, degre0[v],
                                                          juce::AudioParameterIntAttributes().withStringFromValueFunction (
                                                              [] (int d, int) { return PluginProcessor::nomDegre (d, true); })));
        flottant (l, p + "formant", n + "formant", -12, 12, 0, "dt");
        flottant (l, p + "humain", n + "humain", 0, 100, 40, "%");
        flottant (l, p + "volume", n + "volume", -48, 6, vol0[v], "dB", -12);
        flottant (l, p + "pan", n + "pan", -1, 1, pan0[v], "");
        flottant (l, p + "lc", n + "coupe-bas", 20, 2000, 120, "Hz", 200);
        flottant (l, p + "hc", n + "coupe-haut", 1000, 20000, 12000, "Hz", 6000);
        flottant (l, p + "envoi", n + u8 ("envoi réverbe"), 0, 100, 30, "%");
        for (int b = 0; b < 4; ++b)
        {
            const juce::String q = p + "eq" + juce::String (b + 1) + "_", m = n + "EQ " + juce::String (b + 1) + " ";
            flottant (l, q + "freq", m + u8 ("fréquence"), 20, 20000, eqVoixF0[b], "Hz", 1000);
            flottant (l, q + "gain", m + "gain", -18, 18, 0, "dB");
            flottant (l, q + "q", m + "Q", 0.3f, 8, eqVoixQ0[b], "", 1.5f);
        }
    }

    // Reverbe
    interrupteur (l, "rv_on", u8 ("Réverbe"), true);
    flottant (l, "rv_decay", u8 ("Decay"), 0.2f, 20, 1.6f, "s", 2.5f);
    flottant (l, "rv_taille", u8 ("Taille"), 0, 100, 50, "%");
    flottant (l, "rv_predelai", u8 ("Pré-délai"), 0, 500, 20, "ms", 60);
    flottant (l, "rv_diffusion", u8 ("Diffusion"), 0, 100, 75, "%");
    flottant (l, "rv_amorti", u8 ("Amorti"), 1000, 20000, 6500, "Hz", 5000);
    flottant (l, "rv_graves", u8 ("Graves"), 0.5f, 2, 1, "x", 1);
    flottant (l, "rv_premieres", u8 ("Premières réflexions"), -60, 0, -12, "dB");
    flottant (l, "rv_profondeur", u8 ("Modulation"), 0, 100, 35, "%");
    flottant (l, "rv_vitmod", u8 ("Vitesse modulation"), 0.05f, 5, 0.5f, "Hz", 0.7f);
    flottant (l, "rv_focusbas", u8 ("Focus bas"), 20, 2000, 150, "Hz", 200);
    flottant (l, "rv_focushaut", u8 ("Focus haut"), 1000, 20000, 12000, "Hz", 6000);
    flottant (l, "rv_largeur", u8 ("Largeur"), 0, 150, 100, "%");
    flottant (l, "rv_retour", u8 ("Retour"), -24, 12, 0, "dB");
    flottant (l, "rv_lead", u8 ("Envoi lead"), 0, 100, 0, "%");
    return l;
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    auto v = [this] (const juce::String& id) {
        auto* p = apvts.getRawParameterValue (id);
        jassert (p != nullptr);
        return p;
    };
    P.sortie = v ("sortie");
    P.tuneOn = v ("tune_on");
    P.tonique = v ("tune_tonique");
    P.gamme = v ("tune_gamme");
    P.vitesse = v ("tune_vitesse");
    P.vibrato = v ("tune_vibrato");
    P.force = v ("tune_force");
    P.tolerance = v ("tune_tolerance");
    P.formant = v ("tune_formant");
    P.transpo = v ("tune_transpo");
    for (int n = 0; n < 12; ++n)
        P.notes[(size_t) n] = v ("tune_n" + juce::String (n));
    P.eqOn = v ("eq_on");
    P.eqSortie = v ("eq_sortie");
    for (int i = 0; i < vox::nbBandesEq; ++i)
    {
        const juce::String p = "eq" + juce::String (i + 1) + "_";
        auto& b = P.eq[(size_t) i];
        b.on = v (p + "on");
        b.type = v (p + "type");
        b.freq = v (p + "freq");
        b.gain = v (p + "gain");
        b.q = v (p + "q");
        b.pente = v (p + "pente");
        b.dyn = v (p + "dyn");
        b.plage = v (p + "plage");
        b.seuil = v (p + "seuil");
    }
    P.dsOn = v ("ds_on");
    P.dsBas = v ("ds_bas");
    P.dsHaut = v ("ds_haut");
    P.dsSeuil = v ("ds_seuil");
    P.dsReduction = v ("ds_reduction");
    P.dsLarge = v ("ds_large");
    P.dsDelta = v ("ds_delta");
    P.cpOn = v ("cp_on");
    P.cpEntree = v ("cp_entree");
    P.cpMix = v ("cp_mix");
    P.cpSortie = v ("cp_sortie");
    P.cpAuto = v ("cp_auto");
    for (int i = 0; i < 3; ++i)
    {
        const juce::String p = "cp" + juce::String (i + 1) + "_";
        auto& e = P.cp[(size_t) i];
        e.type = v (p + "type");
        e.seuil = v (p + "seuil");
        e.ratio = v (p + "ratio");
        e.vitesse = v (p + "vitesse");
    }
    P.mbOn = v ("mb_on");
    P.mbEntree = v ("mb_entree");
    P.mbSortie = v ("mb_sortie");
    P.mbQuantite = v ("mb_quantite");
    for (int k = 0; k < nbMb - 1; ++k)
        P.mbCoupure[(size_t) k] = v ("mb_coup" + juce::String (k + 1));
    for (int b = 0; b < nbMb; ++b)
    {
        const juce::String p = "mb" + juce::String (b + 1) + "_";
        auto& m = P.mb[(size_t) b];
        m.gain = v (p + "gain");
        m.seuil = v (p + "seuil");
        m.ratio = v (p + "ratio");
        m.seuilh = v (p + "seuilh");
        m.ratioh = v (p + "ratioh");
        m.maxh = v (p + "maxh");
        m.vitesse = v (p + "vitesse");
        m.on = v (p + "on");
        m.solo = v (p + "solo");
    }
    P.dbOn = v ("db_on");
    P.dbVolume = v ("db_volume");
    P.dbLargeur = v ("db_largeur");
    P.dbEcart = v ("db_ecart");
    P.dbDesaccord = v ("db_desaccord");
    P.dbVariation = v ("db_variation");
    P.haOn = v ("harm_on");
    P.haSeules = v ("harm_seules");
    for (int i = 0; i < vox::nbHarmonies; ++i)
    {
        const juce::String p = juce::String ("h") + lettres[i] + "_";
        auto& h = P.h[(size_t) i];
        h.on = v (p + "on");
        h.degre = v (p + "degre");
        h.formant = v (p + "formant");
        h.humain = v (p + "humain");
        h.volume = v (p + "volume");
        h.pan = v (p + "pan");
        h.lc = v (p + "lc");
        h.hc = v (p + "hc");
        h.envoi = v (p + "envoi");
        for (int b = 0; b < 4; ++b)
        {
            const juce::String q = p + "eq" + juce::String (b + 1) + "_";
            h.eq[(size_t) b] = { v (q + "freq"), v (q + "gain"), v (q + "q") };
        }
    }
    P.rvOn = v ("rv_on");
    P.rvDecay = v ("rv_decay");
    P.rvTaille = v ("rv_taille");
    P.rvPredelai = v ("rv_predelai");
    P.rvDiffusion = v ("rv_diffusion");
    P.rvAmorti = v ("rv_amorti");
    P.rvGraves = v ("rv_graves");
    P.rvPremieres = v ("rv_premieres");
    P.rvProfondeur = v ("rv_profondeur");
    P.rvVitMod = v ("rv_vitmod");
    P.rvFocusBas = v ("rv_focusbas");
    P.rvFocusHaut = v ("rv_focushaut");
    P.rvLargeur = v ("rv_largeur");
    P.rvRetour = v ("rv_retour");
    P.rvLead = v ("rv_lead");
    preparerModules(); // annonce la latence (48 kHz) avant le premier prepareToPlay
}

double PluginProcessor::getTailLengthSeconds() const
{
    return std::min (20.0, 1.5 * (double) P.rvDecay->load() + 0.5 + 0.2);
}

void PluginProcessor::lireReglages()
{
    auto b = [] (std::atomic<float>* p) { return p->load() > 0.5f; };
    auto f = [] (std::atomic<float>* p) { return (double) p->load(); };
    auto i = [] (std::atomic<float>* p) { return (int) std::lround (p->load()); };

    rTune.on = b (P.tuneOn);
    rTune.tonique = juce::jlimit (0, 11, i (P.tonique));
    rTune.gamme = juce::jlimit (0, vox::gammePerso, i (P.gamme));
    for (size_t n = 0; n < 12; ++n)
        rTune.notes[n] = b (P.notes[n]);
    rTune.vitesse = f (P.vitesse);
    rTune.vibrato = f (P.vibrato);
    rTune.force = f (P.force);
    rTune.tolerance = f (P.tolerance);
    rTune.formant = f (P.formant);
    rTune.transpo = f (P.transpo);

    rEq.on = b (P.eqOn);
    rEq.sortie = f (P.eqSortie);
    static const int pentes[3] = { 12, 24, 48 };
    for (size_t k = 0; k < (size_t) vox::nbBandesEq; ++k)
    {
        const auto& s = P.eq[k];
        auto& d = rEq.b[k];
        d.on = b (s.on);
        d.type = juce::jlimit (0, 5, i (s.type));
        d.f = f (s.freq);
        d.g = f (s.gain);
        d.q = f (s.q);
        d.pente = pentes[juce::jlimit (0, 2, i (s.pente))];
        d.dyn = b (s.dyn);
        d.plage = f (s.plage);
        d.seuil = f (s.seuil);
    }

    rDs.on = b (P.dsOn);
    rDs.bas = f (P.dsBas);
    rDs.haut = f (P.dsHaut);
    rDs.seuil = f (P.dsSeuil);
    rDs.reduction = f (P.dsReduction);
    rDs.large = b (P.dsLarge);
    rDs.delta = b (P.dsDelta);

    rCp.on = b (P.cpOn);
    rCp.entree = f (P.cpEntree);
    rCp.mix = f (P.cpMix);
    rCp.sortie = f (P.cpSortie);
    rCp.autoGain = b (P.cpAuto);
    for (size_t k = 0; k < 3; ++k)
    {
        rCp.et[k].type = juce::jlimit (0, 4, i (P.cp[k].type));
        rCp.et[k].seuil = f (P.cp[k].seuil);
        rCp.et[k].ratio = f (P.cp[k].ratio);
        rCp.et[k].vitesse = f (P.cp[k].vitesse) / 100.0;
    }

    rMb.on = b (P.mbOn);
    rMb.entree = f (P.mbEntree);
    rMb.sortie = f (P.mbSortie);
    rMb.quantite = f (P.mbQuantite);
    rMb.bandes = nbMb;
    for (size_t k = 0; k < (size_t) nbMb - 1; ++k)
        rMb.coupures[k] = f (P.mbCoupure[k]);
    for (size_t k = 0; k < (size_t) nbMb; ++k)
    {
        const auto& s = P.mb[k];
        auto& d = rMb.b[k];
        d.gain = f (s.gain);
        d.seuil = f (s.seuil);
        d.ratio = f (s.ratio);
        d.seuilHaut = f (s.seuilh);
        d.ratioHaut = f (s.ratioh);
        d.maxHaut = f (s.maxh);
        d.vitesse = f (s.vitesse);
        d.on = b (s.on);
        d.solo = b (s.solo);
    }

    rDb.on = b (P.dbOn);
    rDb.volume = f (P.dbVolume);
    rDb.largeur = f (P.dbLargeur);
    rDb.ecart = f (P.dbEcart);
    rDb.desaccord = f (P.dbDesaccord);
    rDb.variation = f (P.dbVariation);

    for (size_t k = 0; k < (size_t) vox::nbHarmonies; ++k)
    {
        rHarm[k].degre = juce::jlimit (-14, 14, i (P.h[k].degre));
        for (size_t q = 0; q < 4; ++q)
            rEqVoix[k][q] = { f (P.h[k].eq[q].f), f (P.h[k].eq[q].g), f (P.h[k].eq[q].q) };
        rHarm[k].formant = f (P.h[k].formant);
        rHarm[k].humain = f (P.h[k].humain);
    }

    rRv.on = b (P.rvOn);
    rRv.decay = f (P.rvDecay);
    rRv.taille = f (P.rvTaille) / 100.0;
    rRv.predelai = f (P.rvPredelai);
    rRv.diffusion = f (P.rvDiffusion) / 100.0;
    rRv.amorti = f (P.rvAmorti);
    rRv.graves = f (P.rvGraves);
    rRv.premieres = f (P.rvPremieres);
    rRv.profondeur = f (P.rvProfondeur) / 100.0;
    rRv.vitMod = f (P.rvVitMod);
    rRv.focusBas = f (P.rvFocusBas);
    rRv.focusHaut = f (P.rvFocusHaut);
    rRv.largeur = f (P.rvLargeur) / 100.0;
    rRv.retour = f (P.rvRetour);
}

void PluginProcessor::preparerModules()
{
    lireReglages();
    tune.preparer (fs);
    eq.preparer (fs, rEq);
    deesser.preparer (fs, rDs);
    comp.preparer (fs, rCp);
    multi.preparer (fs, rMb);
    doubleur.preparer (fs, rDb);
    reverbe.preparer (fs, rRv);
    for (size_t v = 0; v < (size_t) vox::nbHarmonies; ++v)
    {
        auto& t = tranches[v];
        t.ret.preparer (deesser.latence() + (int) (0.05 * fs) + 64);
        t.ret.vider();
        for (int s = 0; s < 2; ++s)
        {
            t.hp[s].vider();
            t.lp[s].vider();
        }
        const auto& h = P.h[v];
        t.retard = deesser.latence() + h.humain->load() / 100.0 * retardHumain[v] * fs;
        t.lc = h.lc->load();
        t.hc = h.hc->load();
        t.vol = h.on->load() > 0.5f ? vox::dbToGain (h.volume->load()) : 0.0;
        t.pan = h.pan->load();
        t.envoi = h.envoi->load() / 100.0 * 0.9;
        t.crete = 0;
        t.eq.preparer (fs, rEqVoix[v]);
    }
    ecrit = 0;
    compteur = 0;
    aLent = vox::alphaFor (0.02, fs);
    aRapide = vox::alphaFor (0.01, fs);
    leadAudible = (P.haSeules->load() > 0.5f && P.haOn->load() > 0.5f) ? 0.0 : 1.0;
    busH = P.haOn->load() > 0.5f ? 1.0 : 0.0;
    rvOn = P.rvOn->load() > 0.5f ? 1.0 : 0.0;
    envoiLead = rvOn * P.rvLead->load() / 100.0 * 0.9;
    gainSortie = vox::dbToGain (P.sortie->load());
    limGain = 1;
    limAtt = vox::alphaFor (0.001, fs);
    limRel = vox::alphaFor (0.12, fs);
    creteSortie = creteEntree = creteRev = 0;
    setLatencySamples (tune.latence() + deesser.latence());
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    fs = sampleRate > 0 ? sampleRate : 48000.0;
    frequence = fs;
    preparerModules();
    pret = true;
}

void PluginProcessor::reset()
{
    if (pret)
        preparerModules();
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int nIn = getTotalNumInputChannels(), nOut = getTotalNumOutputChannels();
    for (int ch = nIn; ch < nOut; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());
    const int numSamples = buffer.getNumSamples();
    const int nc = buffer.getNumChannels();
    if (numSamples <= 0 || nc <= 0)
        return;
    if (! pret)
    {
        buffer.clear();
        return;
    }

    lireReglages();
    const bool haOn = P.haOn->load() > 0.5f;
    const double cibleLead = (P.haSeules->load() > 0.5f && haOn) ? 0.0 : 1.0;
    const double cibleBusH = haOn ? 1.0 : 0.0;
    const double cibleRv = rRv.on ? 1.0 : 0.0;
    const double cibleEnvoiLead = cibleRv * juce::jlimit (0.0, 100.0, (double) P.rvLead->load()) / 100.0 * 0.9;
    const double cibleSortie = vox::dbToGain (juce::jlimit (-24.0, 12.0, (double) P.sortie->load()));
    const int nds = deesser.latence();

    double cibleRetard[vox::nbHarmonies], cibleVol[vox::nbHarmonies], ciblePan[vox::nbHarmonies], cibleEnvoi[vox::nbHarmonies],
        cibleLc[vox::nbHarmonies], cibleHc[vox::nbHarmonies];
    for (size_t v = 0; v < (size_t) vox::nbHarmonies; ++v)
    {
        const auto& h = P.h[v];
        const bool on = h.on->load() > 0.5f;
        cibleRetard[v] = nds + juce::jlimit (0.0, 100.0, (double) h.humain->load()) / 100.0 * retardHumain[v] * fs;
        cibleVol[v] = on ? vox::dbToGain (juce::jlimit (-48.0, 6.0, (double) h.volume->load())) : 0.0;
        ciblePan[v] = juce::jlimit (-1.0, 1.0, (double) h.pan->load());
        cibleEnvoi[v] = (on && haOn) ? cibleRv * juce::jlimit (0.0, 100.0, (double) h.envoi->load()) / 100.0 * 0.9 : 0.0;
        cibleLc[v] = juce::jlimit (20.0, 2000.0, (double) h.lc->load());
        cibleHc[v] = juce::jlimit (1000.0, std::min (20000.0, 0.45 * fs), (double) h.hc->load());
    }

    const float* inL = buffer.getReadPointer (0);
    const float* inR = nIn > 1 && nc > 1 ? buffer.getReadPointer (1) : inL;
    float* outL = buffer.getWritePointer (0);
    float* outR = nc > 1 ? buffer.getWritePointer (1) : nullptr;
    const double seuilLim = 0.7079; // -3 dBFS : le limiteur commence ici, le plafond doux finit a -1 dBFS

    for (int i = 0; i < numSamples; ++i)
    {
        const double x = nIn > 1 ? 0.5 * ((double) inL[i] + (double) inR[i]) : (double) inL[i];
        creteEntree = std::max (creteEntree, std::abs (x));
        double lead = 0, harm[vox::nbHarmonies] {};
        tune.pas ((float) vox::fini (x), rTune, rHarm.data(), lead, harm);

        // lead : EQ -> de-esser -> comp -> multibande -> doubleur
        double l0 = lead, l1 = lead;
        sEqAvant.ecrire ((float) lead);
        eq.pas (l0, l1, rEq);
        sEqApres.ecrire ((float) (0.5 * (l0 + l1)));
        deesser.pas (l0, l1, rDs);
        const double avantComp = std::max (std::abs (l0), std::abs (l1));
        comp.pas (l0, l1, rCp);
        histoComp.pas (avantComp, std::max (std::abs (l0), std::abs (l1)), comp.reduction (0), comp.reduction (1), comp.reduction (2));
        multi.pas (l0, l1, rMb);
        sMb.ecrire ((float) (0.5 * (l0 + l1)));
        doubleur.pas (l0, l1, rDb);
        sDbG.ecrire ((float) l0);
        sDbD.ecrire ((float) l1);

        leadAudible += aRapide * (cibleLead - leadAudible);
        busH += aRapide * (cibleBusH - busH);
        rvOn += aRapide * (cibleRv - rvOn);
        envoiLead += aLent * (cibleEnvoiLead - envoiLead);
        gainSortie += aLent * (cibleSortie - gainSortie);
        l0 *= leadAudible;
        l1 *= leadAudible;
        double rvL = l0 * envoiLead, rvR = l1 * envoiLead;
        double o0 = l0, o1 = l1;

        // harmonies : retard (cale sur le de-esser de la lead + humain), filtres, volume, pan ; envoi avant le pan
        const bool ctrl = (compteur & 15) == 0;
        double h0 = 0, h1 = 0;
        for (size_t v = 0; v < (size_t) vox::nbHarmonies; ++v)
        {
            auto& t = tranches[v];
            t.ret[ecrit] = (float) harm[v];
            t.retard += aLent * (cibleRetard[v] - t.retard);
            t.vol += aLent * (cibleVol[v] - t.vol);
            t.pan += aLent * (ciblePan[v] - t.pan);
            t.envoi += aLent * (cibleEnvoi[v] - t.envoi);
            if (ctrl)
            {
                const double k = 1 - std::exp (-16.0 / (0.02 * fs));
                t.lc *= std::pow (cibleLc[v] / t.lc, k);
                t.hc *= std::pow (cibleHc[v] / t.hc, k);
                t.hp[0].hp (fs, t.lc <= 20.5 ? 10.0 : t.lc, 0.5412);
                t.hp[1].hp (fs, t.lc <= 20.5 ? 10.0 : t.lc, 1.3066);
                t.lp[0].lp (fs, t.hc, 0.5412);
                t.lp[1].lp (fs, t.hc, 1.3066);
                for (int s = 0; s < 2; ++s)
                {
                    t.hp[s].nettoyer();
                    t.lp[s].nettoyer();
                }
            }
            if (t.vol < 1.0e-6 && cibleVol[v] == 0.0 && t.envoi < 1.0e-6)
                continue;
            double y = t.ret.lire ((double) ecrit - t.retard);
            y = t.lp[1].run (t.lp[0].run (t.hp[1].run (t.hp[0].run (y, 0), 0), 0), 0);
            sVoix[v].ecrire ((float) y);
            y = t.eq.pas (y, rEqVoix[v]);
            y = vox::fini (y) * t.vol;
            t.crete = std::max (t.crete, std::abs (y));
            const double gl = std::cos ((t.pan + 1) * 0.25 * vox::pi), gr = std::sin ((t.pan + 1) * 0.25 * vox::pi);
            h0 += y * gl;
            h1 += y * gr;
            const double e = y * t.envoi; // y porte deja le volume : envoi apres le volume, avant le pan
            rvL += e;
            rvR += e;
        }
        ++ecrit;
        ++compteur;
        o0 += busH * h0;
        o1 += busH * h1;

        double wl = 0, wr = 0;
        reverbe.pas (rvL, rvR, wl, wr, rRv);
        wl *= retourReverbe * rvOn;
        wr *= retourReverbe * rvOn;
        creteRev = std::max (creteRev, std::max (std::abs (wl), std::abs (wr)));
        o0 = (o0 + wl) * gainSortie;
        o1 = (o1 + wr) * gainSortie;

        // limiteur de securite : -3 dBFS, attaque 1 ms, retour 120 ms, puis plafond doux a -1 dBFS
        const double pk = std::max (std::abs (o0), std::abs (o1));
        const double cible = pk > seuilLim ? seuilLim / pk : 1.0;
        limGain += (cible < limGain ? limAtt : limRel) * (cible - limGain);
        o0 *= limGain;
        o1 *= limGain;
        auto plafond = [] (double v) {
            v = vox::fini (v);
            const double a = std::abs (v);
            if (a > 0.8)
                v = vox::sgn (v) * (0.8 + 0.0891 * std::tanh ((a - 0.8) / 0.0891));
            return v;
        };
        o0 = plafond (o0);
        o1 = plafond (o1);
        creteSortie = std::max (creteSortie, std::max (std::abs (o0), std::abs (o1)));
        if (outR != nullptr)
        {
            outL[i] = (float) o0;
            outR[i] = (float) o1;
        }
        else
            outL[i] = (float) (0.5 * (o0 + o1));
    }

    // mesures pour l'interface
    for (size_t k = 0; k < (size_t) vox::nbBandesEq; ++k)
        mesEq[k].store ((float) eq.gainEffectif ((int) k), std::memory_order_relaxed);
    for (size_t k = 0; k < 3; ++k)
        mesComp[k].store ((float) comp.reduction ((int) k), std::memory_order_relaxed);
    for (size_t k = 0; k < (size_t) nbMb; ++k)
    {
        mesMb[k].store ((float) multi.gainBande ((int) k), std::memory_order_relaxed);
        mesMbNiv[k].store ((float) multi.niveauBande ((int) k), std::memory_order_relaxed);
    }
    for (int v = 0; v < 2; ++v)
    {
        mesDerive[(size_t) v][0].store ((float) doubleur.deriveA (v), std::memory_order_relaxed);
        mesDerive[(size_t) v][1].store ((float) doubleur.deriveB (v), std::memory_order_relaxed);
    }
    for (size_t v = 0; v < (size_t) vox::nbHarmonies; ++v)
    {
        mesVoix[v].store ((float) tranches[v].crete, std::memory_order_relaxed);
        tranches[v].crete *= 0.5;
    }
    mesDeEsser.store ((float) deesser.reduction(), std::memory_order_relaxed);
    mesEntree.store ((float) creteEntree, std::memory_order_relaxed);
    mesSortie.store ((float) creteSortie, std::memory_order_relaxed);
    mesReverbe.store ((float) creteRev, std::memory_order_relaxed);
    mesLimiteur.store ((float) -vox::gainToDb (limGain), std::memory_order_relaxed);
    creteEntree *= 0.5;
    creteSortie *= 0.5;
    creteRev *= 0.5;
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);
    state.setProperty ("page", page.load(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // version_etat 1 : format de depart, rien a convertir.
    editorWidth = juce::jlimit (1060, 2200, static_cast<int> (state.getProperty ("largeur", 1180)));
    editorHeight = juce::jlimit (760, 1500, static_cast<int> (state.getProperty ("hauteur", 820)));
    page = juce::jlimit (0, 7, static_cast<int> (state.getProperty ("page", 0)));
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
