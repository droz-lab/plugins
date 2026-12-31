// Les vingt reglages de Canopee comme parametres de plugin : les memes identifiants, plages et valeurs de depart dans Humus
// et dans Canopee (le plugin seul). Un identifiant ne change jamais apres une sortie.
#pragma once

#include "canopee/Canopee.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

namespace canopee
{
inline void ajouterParametres (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    const auto texte = [] (const char* utf8) { return juce::String::fromUTF8 (utf8); };
    const auto pourcent = [&] (const char* id, const char* nom, float defaut) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, texte (nom), juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), defaut,
            juce::AudioParameterFloatAttributes().withLabel ("%")));
    };
    const auto choix = [&] (const char* id, const char* nom, const juce::StringArray& liste, int defaut = 0) {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, texte (nom), liste, defaut));
    };
    const juce::StringArray durees { "1 mesure", "1/2", texte ("1/4 pointée"), "1/4", texte ("1/8 pointée"), "1/4 triolet", "1/8", texte ("1/16 pointée"), "1/8 triolet", "1/16", "1/32" };
    jassert (durees.size() == canopee::nombreDePas);
    const auto logarithme = [&] (const char* id, const char* nom, float bas, float haut, float defaut, const char* unite, int decimales) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, texte (nom),
            juce::NormalisableRange<float> (
                bas, haut,
                [] (float debut, float fin, float n) { return debut * std::pow (fin / debut, n); },
                [] (float debut, float fin, float v) { return std::log (v / debut) / std::log (fin / debut); },
                [] (float debut, float fin, float v) { return juce::jlimit (debut, fin, v); }),
            defaut,
            juce::AudioParameterFloatAttributes().withLabel (unite).withStringFromValueFunction ([decimales] (float v, int) { return juce::String (v, decimales); })));
    };
    pourcent ("chene_dose", "Chêne", 0.0f);
    pourcent ("chene_couleur", "Chêne couleur", 50.0f);
    choix ("chene_type", "Chêne écorce", { "Chaude", "Dure", texte ("Repliée") });
    pourcent ("tremble_dose", "Tremble", 0.0f);
    logarithme ("tremble_vitesse", "Tremble vitesse", 0.05f, 10.0f, 0.6f, "Hz", 2);
    choix ("tremble_pas", "Tremble durée", durees, 6);
    choix ("tremble_type", "Tremble sorte", { texte ("Chœur"), texte ("Trémolo"), "Phaser" });
    pourcent ("saule_dose", "Saule", 0.0f);
    choix ("saule_pas", "Saule temps", durees, 4);
    pourcent ("saule_retours", "Saule retours", 40.0f);
    pourcent ("saule_couleur", "Saule couleur", 50.0f);
    choix ("saule_type", "Saule sorte", { "Ping-pong", texte ("Stéréo"), "Bande" });
    pourcent ("sequoia_dose", "Séquoia", 0.0f);
    pourcent ("sequoia_taille", "Séquoia taille", 50.0f);
    pourcent ("sequoia_couleur", "Séquoia couleur", 50.0f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sequoia_recul", 1 }, texte ("Séquoia recul"), juce::NormalisableRange<float> (0.0f, 200.0f, 1.0f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));
    pourcent ("pompe_dose", "Pompe", 0.0f);
    logarithme ("pompe_retour", "Pompe retour", 0.125f, 2.0f, 0.5f, "temps", 2);
    choix ("pompe_sur", "Pompe suit", { "Kick", "Chaque temps" });
    choix ("pompe_cible", "Pompe baisse", { "Queues", "Tout" });
}

/** Les memes, lus par le fil audio. */
struct Parametres
{
    using Lu = std::atomic<float>*;
    struct { Lu dose, couleur, sorte; } chene {};
    struct { Lu dose, hertz, pas, sorte; } tremble {};
    struct { Lu dose, retours, couleur, pas, sorte; } saule {};
    struct { Lu dose, taille, couleur, recul; } sequoia {};
    struct { Lu dose, retour, sur, cible; } pompe {};

    void lier (const juce::AudioProcessorValueTreeState& etat)
    {
        const auto lire = [&etat] (const char* id) { return etat.getRawParameterValue (id); };
        chene = { lire ("chene_dose"), lire ("chene_couleur"), lire ("chene_type") };
        tremble = { lire ("tremble_dose"), lire ("tremble_vitesse"), lire ("tremble_pas"), lire ("tremble_type") };
        saule = { lire ("saule_dose"), lire ("saule_retours"), lire ("saule_couleur"), lire ("saule_pas"), lire ("saule_type") };
        sequoia = { lire ("sequoia_dose"), lire ("sequoia_taille"), lire ("sequoia_couleur"), lire ("sequoia_recul") };
        pompe = { lire ("pompe_dose"), lire ("pompe_retour"), lire ("pompe_sur"), lire ("pompe_cible") };
    }

    /** Tout sauf le role, l'espace et l'ouverture, qui sont au plugin. */
    Reglages lire() const noexcept
    {
        const auto part = [] (Lu p) { return 0.01f * p->load(); };
        const auto rang = [] (Lu p) { return juce::roundToInt (p->load()); };
        Reglages e;
        e.chene = { part (chene.dose), part (chene.couleur), rang (chene.sorte) };
        e.tremble = { part (tremble.dose), tremble.hertz->load(), rang (tremble.pas), rang (tremble.sorte) };
        e.saule = { part (saule.dose), part (saule.retours), part (saule.couleur), rang (saule.pas), rang (saule.sorte) };
        e.sequoia = { part (sequoia.dose), part (sequoia.taille), part (sequoia.couleur), 0.001f * sequoia.recul->load() };
        e.pompe = { part (pompe.dose), pompe.retour->load(), pompe.sur->load() > 0.5f, pompe.cible->load() > 0.5f };
        return e;
    }
};

/** Un dosage, en unites des parametres : `mettre (id, valeur)` pour chacun des vingt. */
template <typename Mettre>
void poserDosage (const Reglages& e, Mettre&& mettre)
{
    mettre ("chene_dose", 100.0f * e.chene.dose);
    mettre ("chene_couleur", 100.0f * e.chene.couleur);
    mettre ("chene_type", (float) e.chene.sorte);
    mettre ("tremble_dose", 100.0f * e.tremble.dose);
    mettre ("tremble_vitesse", e.tremble.hertz);
    mettre ("tremble_pas", (float) e.tremble.pas);
    mettre ("tremble_type", (float) e.tremble.sorte);
    mettre ("saule_dose", 100.0f * e.saule.dose);
    mettre ("saule_pas", (float) e.saule.pas);
    mettre ("saule_retours", 100.0f * e.saule.retours);
    mettre ("saule_couleur", 100.0f * e.saule.couleur);
    mettre ("saule_type", (float) e.saule.sorte);
    mettre ("sequoia_dose", 100.0f * e.sequoia.dose);
    mettre ("sequoia_taille", 100.0f * e.sequoia.taille);
    mettre ("sequoia_couleur", 100.0f * e.sequoia.couleur);
    mettre ("sequoia_recul", 1000.0f * e.sequoia.recul);
    mettre ("pompe_dose", 100.0f * e.pompe.dose);
    mettre ("pompe_retour", e.pompe.retour);
    mettre ("pompe_sur", e.pompe.chaqueTemps ? 1.0f : 0.0f);
    mettre ("pompe_cible", e.pompe.tout ? 1.0f : 0.0f);
}
} // namespace canopee
