// Export audio : le morceau rejoue hors ligne par une copie du plugin, sans toucher a ce qui joue.
#pragma once

#include "PluginProcessor.h"

/** Rend des mesures entieres (a boucler) en WAV 24 bits : tout le kit, ou un fichier par groupe de sons. Une demande a la fois. */
class ExportAudio final : private juce::Thread, private juce::AsyncUpdater
{
public:
    ExportAudio() : juce::Thread ("Droz export audio") {}
    ~ExportAudio() override
    {
        stopThread (-1); // jamais de force (comme le Chargeur)
        cancelPendingUpdate();
    }

    /** Fil des messages. Faux : un export est deja en route. */
    bool lancer (PluginProcessor& source, const juce::File& fichier, int nbMesures, bool parGroupe);
    bool occupe() const { return copie != nullptr; }
    /** Bloque jusqu'a la fin (tests). */
    void attendre()
    {
        waitForThreadToExit (-1);
        handleUpdateNowIfNeeded();
    }
    /** Fil des messages : les fichiers ecrits, vide si rien n'a pu l'etre. */
    std::function<void (const juce::Array<juce::File>&)> fini;

private:
    void run() override;
    bool rendre (const juce::File& f);
    void handleAsyncUpdate() override;

    struct Tete final : juce::AudioPlayHead
    {
        double ppq = 0.0, bpm = 120.0;
        int num = 4, den = 4;
        juce::Optional<PositionInfo> getPosition() const override;
    } tete;
    std::unique_ptr<PluginProcessor> copie;
    juce::File cible;
    juce::Array<juce::File> ecrits;
    std::vector<std::pair<int, juce::String>> groupes; // vide : tout ensemble
    std::vector<int> pistesDuGroupe;                   // groupe de chaque piste, -1 : absente
    int mesures = 4;
    double sr = 48000.0;
};
