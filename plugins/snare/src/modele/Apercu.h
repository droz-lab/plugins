// Droz Snare : rendu hors temps reel avec le MEME moteur et la meme chaine que le son joue.
// Sert a l'ecran (forme d'onde du resultat, traits des layers), a l'export WAV et aux tests.
#pragma once

#include "master/ChaineMaster.h"
#include "modele/Banque.h"

#include <juce_core/juce_core.h>

#include <atomic>
#include <mutex>

namespace snare
{
/** Un coup complet (moteur + master), sans variation, velocite 1. n echantillons, ou jusqu'au silence si
    jusquAuSilence (10 s au plus). Renvoie un tampon vide si `annule` change en route. */
juce::AudioBuffer<float> rendreSnare (const Params& p, const Modele& m, const ReglagesMaster& r, double sr, int n,
                                      bool jusquAuSilence, bool avecMaster = true,
                                      const std::atomic<std::uint64_t>* annule = nullptr, std::uint64_t generation = 0);

/** Retire le silence du debut (sous -80 dBFS). */
void retirerSilenceDebut (juce::AudioBuffer<float>& b);

struct ResultatApercu
{
    std::vector<float> mix;                 // (L + R) / 2, master compris
    std::vector<float> traces[nbLayers];    // chaque layer seul, sans master (vide si muet)
    double sr = 48000.0;
    std::uint64_t generation = 0;
    float crete = 0.0f;
};

/** Fil de calcul de l'apercu : la demande la plus recente remplace celle en cours. */
class Apercu : private juce::Thread
{
public:
    Apercu();
    ~Apercu() override;

    static constexpr double dureeS = 1.0;      // au moins 1 s a l'ecran
    static constexpr double dureeMaxS = 4.0;   // et jusqu'a la fin du plus long sample (4 s au plus)
    /** Duree a calculer : le bord du plus long layer reste toujours visible (et attrapable) en dezoomant. */
    static double duree (const Params& p, const Modele& m);

    /** `retenus` garde les samples en vie pendant le calcul. */
    void demander (const Params& p, const Modele& m, const ReglagesMaster& r, double sr, std::vector<EchPtr> retenus);
    std::shared_ptr<const ResultatApercu> resultat() const;

private:
    void run() override;

    struct Demande
    {
        Params p;
        Modele m;
        ReglagesMaster r;
        double sr = 48000.0;
        std::vector<EchPtr> retenus;
    };
    mutable std::mutex verrou;
    std::unique_ptr<Demande> enAttente;
    std::shared_ptr<const ResultatApercu> dernier;
    std::atomic<std::uint64_t> generation { 0 };
    juce::WaitableEvent reveil;
};
} // namespace snare
