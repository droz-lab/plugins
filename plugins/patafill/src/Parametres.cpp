#include "Parametres.h"

namespace pf
{
namespace
{
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;

juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

void pourcent (Layout& l, const char* id, const char* nom, float defaut, float mini = 0.0f)
{
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, u8 (nom),
                                                        juce::NormalisableRange<float> (mini, 100.0f, 0.1f), defaut,
                                                        juce::AudioParameterFloatAttributes().withLabel ("%")));
}

void reel (Layout& l, const char* id, const char* nom, float mini, float maxi, float defaut, const char* unite, float centre = 0.0f)
{
    juce::NormalisableRange<float> r (mini, maxi, 0.01f);
    if (centre > 0.0f)
        r.setSkewForCentre (centre);
    auto attributs = juce::AudioParameterFloatAttributes().withLabel (unite);
    if (juce::String (unite) == "Hz") // frequences lisibles : "120 Hz", "4.0 kHz" (unite incluse dans le texte)
        attributs = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                                                           { return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                                                                                 : juce::String (juce::roundToInt (v)) + " Hz"; });
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, u8 (nom), r, defaut, attributs));
}

// Interrupteurs en liste a deux choix (docs/PIEGES.md : AudioParameterBool garde une valeur brute que l'etat perd).
void interrupteur (Layout& l, const char* id, const char* nom, bool defaut)
{
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, u8 (nom),
                                                         juce::StringArray { u8 ("Éteint"), u8 ("Allumé") }, defaut ? 1 : 0));
}

void liste (Layout& l, const char* id, const char* nom, juce::StringArray choix, int defaut)
{
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, u8 (nom), choix, defaut));
}
} // namespace

Layout creerParametres()
{
    Layout l;
    // Generation
    pourcent (l, ids::densite, "Densité", 50.0f);
    pourcent (l, ids::complexite, "Complexité", 40.0f);
    pourcent (l, ids::swing, "Swing", 0.0f);
    liste (l, ids::grille, "Grille", { "1/8", "1/16", "1/32", "1/8T", "1/16T", "Mixte" }, 1);
    liste (l, ids::longueur, "Longueur", { "1 temps", "2 temps", "1 mesure", "2 mesures" }, 2);
    pourcent (l, ids::ratchetProb, "Ratchets", 15.0f);
    liste (l, ids::ratchetMax, "Ratchets max", { "2", "3", "4" }, 2);
    liste (l, ids::mode, "Mode", { u8 ("Nouveau fill à chaque note"), u8 ("Rejouer le fill courant") }, 0);
    interrupteur (l, ids::verrou, "Lock", false);
    pourcent (l, ids::veloSens, "Sensibilité vélocité", 100.0f);
    pourcent (l, ids::mutation, "Intensité mutation", 40.0f);

    // Master
    interrupteur (l, ids::tsOn, "Transient on", false);
    reel (l, ids::tsAttaque, "Transient attaque", -100.0f, 100.0f, 30.0f, "%");
    reel (l, ids::tsMaintien, "Transient maintien", -100.0f, 100.0f, 0.0f, "%");
    interrupteur (l, ids::eqOn, "EQ on", false);
    reel (l, ids::eqCoupeBas, "EQ coupe-bas", 20.0f, 1000.0f, 20.0f, "Hz", 120.0f);
    reel (l, ids::eqB1Freq, "EQ bande 1 fréquence", 30.0f, 16000.0f, 120.0f, "Hz", 700.0f);
    reel (l, ids::eqB1Gain, "EQ bande 1 gain", -15.0f, 15.0f, 0.0f, "dB");
    reel (l, ids::eqB2Freq, "EQ bande 2 fréquence", 30.0f, 16000.0f, 4000.0f, "Hz", 700.0f);
    reel (l, ids::eqB2Gain, "EQ bande 2 gain", -15.0f, 15.0f, 0.0f, "dB");
    reel (l, ids::eqCoupeHaut, "EQ coupe-haut", 1500.0f, 20000.0f, 20000.0f, "Hz", 6000.0f);
    interrupteur (l, ids::compOn, "Comp on", false);
    reel (l, ids::compSeuil, "Comp seuil", -48.0f, 0.0f, -18.0f, "dB");
    reel (l, ids::compRatio, "Comp ratio", 1.0f, 20.0f, 4.0f, ":1", 4.0f);
    reel (l, ids::compAttaque, "Comp attaque", 0.1f, 100.0f, 10.0f, "ms", 10.0f);
    reel (l, ids::compRelache, "Comp relâche", 10.0f, 1000.0f, 120.0f, "ms", 150.0f);
    reel (l, ids::compGain, "Comp gain", 0.0f, 24.0f, 0.0f, "dB");
    interrupteur (l, ids::ottOn, "OTT on", false);
    pourcent (l, ids::ottMix, "OTT mix", 40.0f);
    pourcent (l, ids::ottProfondeur, "OTT profondeur", 80.0f);
    interrupteur (l, ids::satOn, "Saturation on", false);
    reel (l, ids::satDrive, "Saturation drive", 0.0f, 30.0f, 6.0f, "dB");
    pourcent (l, ids::satMix, "Saturation mix", 100.0f);
    interrupteur (l, ids::revOn, "Reverb on", false);
    reel (l, ids::revDuree, "Reverb durée", 0.2f, 10.0f, 1.6f, "s", 2.0f);
    pourcent (l, ids::revTaille, "Reverb taille", 50.0f);
    pourcent (l, ids::revMix, "Reverb mix", 20.0f);
    interrupteur (l, ids::clipOn, "Clipper on", true);
    reel (l, ids::clipDrive, "Clipper drive", 0.0f, 18.0f, 0.0f, "dB");
    interrupteur (l, ids::limOn, "Limiteur on", true);
    reel (l, ids::limPlafond, "Limiteur plafond", -12.0f, 0.0f, -0.3f, "dB");
    pourcent (l, ids::mix, "Mix", 100.0f);
    reel (l, ids::sortie, "Sortie", -24.0f, 12.0f, 0.0f, "dB");
    return l;
}

std::atomic<float>* LecteurParametres::p (const char* id) const
{
    auto* v = state.getRawParameterValue (id);
    jassert (v != nullptr);
    return v;
}

LecteurParametres::LecteurParametres (juce::AudioProcessorValueTreeState& s) : state (s)
{
    densiteP = p (ids::densite);
    complexiteP = p (ids::complexite);
    swingP = p (ids::swing);
    grilleP = p (ids::grille);
    longueurP = p (ids::longueur);
    ratchetP = p (ids::ratchetProb);
    ratchetMaxP = p (ids::ratchetMax);
    modeP = p (ids::mode);
    verrouP = p (ids::verrou);
    veloP = p (ids::veloSens);
    mutationP = p (ids::mutation);
    tsOnP = p (ids::tsOn);
    tsAP = p (ids::tsAttaque);
    tsMP = p (ids::tsMaintien);
    eqOnP = p (ids::eqOn);
    eqLcP = p (ids::eqCoupeBas);
    eqB1fP = p (ids::eqB1Freq);
    eqB1gP = p (ids::eqB1Gain);
    eqB2fP = p (ids::eqB2Freq);
    eqB2gP = p (ids::eqB2Gain);
    eqHcP = p (ids::eqCoupeHaut);
    compOnP = p (ids::compOn);
    compSeuilP = p (ids::compSeuil);
    compRatioP = p (ids::compRatio);
    compAttP = p (ids::compAttaque);
    compRelP = p (ids::compRelache);
    compGainP = p (ids::compGain);
    ottOnP = p (ids::ottOn);
    ottMixP = p (ids::ottMix);
    ottProfP = p (ids::ottProfondeur);
    satOnP = p (ids::satOn);
    satDriveP = p (ids::satDrive);
    satMixP = p (ids::satMix);
    revOnP = p (ids::revOn);
    revDureeP = p (ids::revDuree);
    revTailleP = p (ids::revTaille);
    revMixP = p (ids::revMix);
    clipOnP = p (ids::clipOn);
    clipDriveP = p (ids::clipDrive);
    limOnP = p (ids::limOn);
    limPlafondP = p (ids::limPlafond);
    mixP = p (ids::mix);
    sortieP = p (ids::sortie);
}

ParamsGen LecteurParametres::generation() const noexcept
{
    ParamsGen g;
    g.densite = densiteP->load() * 0.01f;
    g.complexite = complexiteP->load() * 0.01f;
    g.grille = static_cast<int> (grilleP->load());
    g.longueur = static_cast<int> (longueurP->load());
    g.ratchetProb = ratchetP->load() * 0.01f;
    g.ratchetMax = 2 + static_cast<int> (ratchetMaxP->load());
    return g;
}

ReglagesMaster LecteurParametres::master() const noexcept
{
    ReglagesMaster r;
    r.tsOn = tsOnP->load() > 0.5f;
    r.tsAttaque = tsAP->load() * 0.01f;
    r.tsMaintien = tsMP->load() * 0.01f;
    r.eqOn = eqOnP->load() > 0.5f;
    r.eqCoupeBas = eqLcP->load();
    r.eqB1Freq = eqB1fP->load();
    r.eqB1Gain = eqB1gP->load();
    r.eqB2Freq = eqB2fP->load();
    r.eqB2Gain = eqB2gP->load();
    r.eqCoupeHaut = eqHcP->load();
    r.compOn = compOnP->load() > 0.5f;
    r.compSeuil = compSeuilP->load();
    r.compRatio = compRatioP->load();
    r.compAttaque = compAttP->load();
    r.compRelache = compRelP->load();
    r.compGain = compGainP->load();
    r.ottOn = ottOnP->load() > 0.5f;
    r.ottMix = ottMixP->load() * 0.01f;
    r.ottProfondeur = ottProfP->load() * 0.01f;
    r.satOn = satOnP->load() > 0.5f;
    r.satDrive = satDriveP->load();
    r.satMix = satMixP->load() * 0.01f;
    r.revOn = revOnP->load() > 0.5f;
    r.revDuree = revDureeP->load();
    r.revTaille = revTailleP->load() * 0.01f;
    r.revMix = revMixP->load() * 0.01f;
    r.clipOn = clipOnP->load() > 0.5f;
    r.clipDrive = clipDriveP->load();
    r.limOn = limOnP->load() > 0.5f;
    r.limPlafond = limPlafondP->load();
    r.mix = mixP->load() * 0.01f;
    r.sortieDb = sortieP->load();
    return r;
}
} // namespace pf
