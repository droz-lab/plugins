// Le lien entre le sequenceur et les sons : ce que le Drum Sequencer appelle quand il joue dans la Drum Machine.
#pragma once

#include "PluginProcessor.h"
#include "Sequenceur.h"

struct PluginProcessor::Pont final : dds::Integration
{
    explicit Pont (PluginProcessor& q) : p (q) {}

    void coup (int echantillon, int piste, int velocite, int demiTons, float decay, double noires) noexcept override;
    void annonce (int piste, int velocite, bool finDePhrase, float place, double noires) noexcept override;
    void courbe (int echantillon, int numero, int parametre, int cc, uint32_t pistes, int valeur) noexcept override;
    void bascule (int echantillon, int memoire) noexcept override;
    float decalage (int valeur) const noexcept override;

    void memoireRangee (int i, bool avecSons) override;
    void memoireVidee (int i) override;
    void banqueRetiree (int banque, int nbBanques) override;
    bool memoirePrete (int i) override;
    void muetsPrets (uint32_t muets, uint32_t solos) noexcept override { p.muetsAttendus = (uint64_t) solos << 32 | muets; }
    void memoireAppliquee (int i) override;
    juce::String nomPiste (int v) const override;
    void choisirSon (int v, int son) override;
    void choisirGroupe (int v, int groupe) override;
    void changerGroupe (int g, const droz::kit::Groupe& groupe) override;
    void ajouterPiste() override;
    void retirerPiste (int v) override;

    PluginProcessor& p;
};
