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
    bool copiePossible (int de, int vers) const override;
    void copier (int de, int vers, int marque) override;
    void copieDefaite (int marque) override;
    void copieRefaite (int marque) override;
    juce::String macrosPoussees (bool jeuSeul) const override;
    juce::String texteBuild() const override;
    void copiesOubliees() override { std::erase_if (copies, [] (const Copie& c) { return c.defaite; }); }

    // La piste qu'une copie a ecrasee, pour la rendre quand le sequenceur annule sa moitie
    static constexpr int nbReglages = ddm::nbMacros + 4;
    struct Copie { int marque, de; PluginProcessor::Avant avant; std::array<float, nbReglages> reglages; uint32_t coupees; bool defaite; }; // coupees : les pistes que la piste coupait
    std::vector<Copie> copies;
    void copierSon (int de, int vers);

    PluginProcessor& p;
};
