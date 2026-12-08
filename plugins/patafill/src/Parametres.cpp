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
    liste (l, ids::mode, "Mode", { u8 ("Nouveau fill à chaque note"), u8 ("Rejouer le fill courant") }, 1);
    interrupteur (l, ids::verrou, "Lock", false);
    pourcent (l, ids::veloSens, "Sensibilité vélocité", 100.0f);
    pourcent (l, ids::mutation, "Intensité mutation", 40.0f);
    l.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { ids::sonsMax, 1 }, u8 ("Sons max"), 2, maxSonsFill, maxSonsFill));

    // Master
    reel (l, ids::entree, "Entrée", -24.0f, 24.0f, 0.0f, "dB");
    interrupteur (l, ids::tsOn, "Transient on", true);
    reel (l, ids::tsAttaque, "Transient attaque", -100.0f, 100.0f, 0.0f, "%");
    reel (l, ids::tsMaintien, "Transient maintien", -100.0f, 100.0f, 0.0f, "%");
    interrupteur (l, ids::eqOn, "EQ on", true);
    reel (l, ids::eqCoupeBas, "EQ coupe-bas", 20.0f, 20000.0f, 20.0f, "Hz", 632.0f);
    reel (l, ids::eqB1Freq, "EQ bande 1 fréquence", 20.0f, 20000.0f, 120.0f, "Hz", 632.0f);
    reel (l, ids::eqB1Gain, "EQ bande 1 gain", -15.0f, 15.0f, 0.0f, "dB");
    reel (l, ids::eqB2Freq, "EQ bande 2 fréquence", 20.0f, 20000.0f, 4000.0f, "Hz", 632.0f);
    reel (l, ids::eqB2Gain, "EQ bande 2 gain", -15.0f, 15.0f, 0.0f, "dB");
    reel (l, ids::eqCoupeHaut, "EQ coupe-haut", 20.0f, 20000.0f, 20000.0f, "Hz", 632.0f);
    reel (l, ids::eqB1Q, "EQ bande 1 Q", 0.3f, 6.0f, 0.8f, "", 1.3f);
    reel (l, ids::eqB2Q, "EQ bande 2 Q", 0.3f, 6.0f, 0.8f, "", 1.3f);
    liste (l, ids::eqPenteBas, "EQ pente coupe-bas", { "12 dB/oct", "24 dB/oct" }, 0);
    liste (l, ids::eqPenteHaut, "EQ pente coupe-haut", { "12 dB/oct", "24 dB/oct" }, 0);
    interrupteur (l, ids::compOn, "Comp on", true);
    reel (l, ids::compSeuil, "Comp seuil", -60.0f, 0.0f, -18.0f, "dB");
    reel (l, ids::compRatio, "Comp ratio", 1.0f, 30.0f, 1.0f, ":1", 4.0f);
    reel (l, ids::compAttaque, "Comp attaque", 0.05f, 300.0f, 10.0f, "ms", 10.0f);
    reel (l, ids::compRelache, "Comp relâche", 5.0f, 3000.0f, 120.0f, "ms", 150.0f);
    reel (l, ids::compGain, "Comp gain", 0.0f, 30.0f, 0.0f, "dB");
    reel (l, ids::compGenou, "Comp genou", 0.0f, 24.0f, 6.0f, "dB");
    interrupteur (l, ids::ottOn, "OTT on", true);
    pourcent (l, ids::ottMix, "OTT amount", 0.0f);
    pourcent (l, ids::ottProfondeur, "OTT style", 80.0f);
    pourcent (l, ids::ottTemps, "OTT temps", 30.0f);
    reel (l, ids::ottEntree, "OTT entrée", -24.0f, 24.0f, 0.0f, "dB");
    reel (l, ids::ottSortie, "OTT sortie", -24.0f, 24.0f, 0.0f, "dB");
    interrupteur (l, ids::satOn, "Saturation on", true);
    reel (l, ids::satDrive, "Saturation drive", 0.0f, 30.0f, 0.0f, "dB");
    pourcent (l, ids::satMix, "Saturation mix", 50.0f);
    interrupteur (l, ids::revOn, "Reverb on", true);
    reel (l, ids::revDuree, "Reverb durée", 0.2f, 1.0f, 0.6f, "s");
    pourcent (l, ids::revTaille, "Reverb taille", 50.0f);
    pourcent (l, ids::revMix, "Reverb mix", 0.0f);
    reel (l, ids::revPredelai, "Reverb prédélai", 0.0f, 200.0f, 10.0f, "ms", 40.0f);
    reel (l, ids::revLargeur, "Reverb largeur", 0.0f, 150.0f, 100.0f, "%");
    reel (l, ids::revAmorti, "Reverb amorti", 1000.0f, 20000.0f, 6500.0f, "Hz", 5000.0f);
    interrupteur (l, ids::haasOn, "Haas on", true);
    reel (l, ids::haasRetard, "Haas retard", -20.0f, 20.0f, 0.0f, "ms");
    interrupteur (l, ids::clipOn, "Clipper on", true);
    reel (l, ids::clipEntree, "Clipper entrée", 0.0f, 24.0f, 0.0f, "dB");
    reel (l, ids::clipSeuil, "Clipper seuil", -24.0f, 0.0f, 0.0f, "dB");
    pourcent (l, ids::clipGenou, "Clipper genou", 0.0f);
    interrupteur (l, ids::limOn, "Limiteur on", true);
    reel (l, ids::limPlafond, "Limiteur plafond", -12.0f, 0.0f, -0.3f, "dB");
    reel (l, ids::limSeuil, "Limiteur seuil", -24.0f, 0.0f, 0.0f, "dB");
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
    sonsMaxP = p (ids::sonsMax);
    entreeP = p (ids::entree);
    revLargP = p (ids::revLargeur);
    revAmortiP = p (ids::revAmorti);
    haasOnP = p (ids::haasOn);
    haasRetP = p (ids::haasRetard);
    clipEntP = p (ids::clipEntree);
    clipSeuilP = p (ids::clipSeuil);
    clipGenouP = p (ids::clipGenou);
    limOnP = p (ids::limOn);
    limPlafondP = p (ids::limPlafond);
    eqB1qP = p (ids::eqB1Q);
    eqB2qP = p (ids::eqB2Q);
    eqPbP = p (ids::eqPenteBas);
    eqPhP = p (ids::eqPenteHaut);
    compGenouP = p (ids::compGenou);
    ottTempsP = p (ids::ottTemps);
    ottEntreeP = p (ids::ottEntree);
    ottSortieP = p (ids::ottSortie);
    revPreP = p (ids::revPredelai);
    limSeuilP = p (ids::limSeuil);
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
    g.sonsMax = std::clamp (static_cast<int> (std::lround (sonsMaxP->load())), 2, maxSonsFill);
    return g;
}

ReglagesMaster LecteurParametres::master (std::uint32_t ordre) const noexcept
{
    ReglagesMaster r;
    r.ordre = ordre;
    r.entreeDb = entreeP->load();
    r.revLargeur = revLargP->load() * 0.01f;
    r.revAmorti = revAmortiP->load();
    r.haasOn = haasOnP->load() > 0.5f;
    r.haasRetard = haasRetP->load();
    r.clipEntree = clipEntP->load();
    r.clipSeuil = clipSeuilP->load();
    r.clipGenou = clipGenouP->load() * 0.01f;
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
    r.limOn = limOnP->load() > 0.5f;
    r.limPlafond = limPlafondP->load();
    r.eqB1Q = eqB1qP->load();
    r.eqB2Q = eqB2qP->load();
    r.eqPenteBas = eqPbP->load() > 0.5f;
    r.eqPenteHaut = eqPhP->load() > 0.5f;
    r.compGenou = compGenouP->load();
    r.ottTemps = ottTempsP->load() * 0.01f;
    r.ottEntree = ottEntreeP->load();
    r.ottSortie = ottSortieP->load();
    r.revPredelai = revPreP->load();
    r.limSeuil = limSeuilP->load();
    r.sortieDb = sortieP->load();
    return r;
}
} // namespace pf
