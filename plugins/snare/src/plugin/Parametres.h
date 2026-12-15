// Droz Snare : parametres de l'hote (automatisables dans Ableton). Identifiants STABLES A VIE apres la premiere
// sortie, prefixes par layer : l1_ a l6_, syn_, prt_ (Parts), mst_ (master), jeu_.
#pragma once

#include "master/ChaineMaster.h"
#include "moteur/Types.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace snare
{
/** Prefixe d'un layer : "l1_" .. "l6_", "syn_". */
juce::String prefixe (int layer);

/** Les reglages de chaque layer, dans l'ordre de la page Layer. */
struct InfoParam
{
    const char* suffixe;   // "vol"
    const char* nom;       // "Volume"
    const char* aide;      // info-bulle
};

juce::AudioProcessorValueTreeState::ParameterLayout creerLayout();

/** Pointeurs vers les valeurs de l'hote, lus a chaque bloc sans verrou. */
class ParamsHote
{
public:
    void attacher (juce::AudioProcessorValueTreeState& apvts);
    void lire (Params& p) const noexcept;
    void lire (ReglagesMaster& m) const noexcept;

private:
    struct Layer
    {
        std::atomic<float>* on = nullptr, * mute = nullptr, * solo = nullptr, * inv = nullptr, * key = nullptr,
            * envp = nullptr, * role = nullptr, * vol = nullptr, * pan = nullptr, * pitch = nullptr, * filtre = nullptr,
            * reso = nullptr, * sat = nullptr, * fin = nullptr, * fout = nullptr, * decal = nullptr, * vvol = nullptr,
            * vpitch = nullptr, * vfiltre = nullptr, * vdep = nullptr;
    } l[nbLayers];
    std::atomic<float>* harm = nullptr, * phase = nullptr;
    std::atomic<float>* hg[nbHarmoniques] {}, * hr[nbHarmoniques] {}, * hd[nbHarmoniques] {}, * hp[nbHarmoniques] {};
    std::atomic<float>* prtOn = nullptr, * f1 = nullptr, * f2 = nullptr, * x1 = nullptr, * x2 = nullptr, * a1 = nullptr,
        * a2 = nullptr, * c1 = nullptr, * c2 = nullptr;
    std::atomic<float>* sens = nullptr, * expr = nullptr, * dose = nullptr, * var = nullptr, * queues = nullptr;
    struct
    {
        std::atomic<float>* trOn, * trAtt, * trSus, * eqOn, * eqLc, * eqB1f, * eqB1g, * eqB2f, * eqB2g, * eqHc, * satOn,
            * satMode, * satDrive, * satTone, * satMix, * cmpOn, * cmpMode, * cmpSeuil, * cmpRatio, * cmpAtt, * cmpRel,
            * cmpGain, * cmpMix, * revOn, * revDecay, * revSize, * revMix, * revDamp, * revPre, * clpOn, * clpIn,
            * clpPlaf, * clpDouc, * out;
    } m {};
};
} // namespace snare
