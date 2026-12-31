// Ce que Canopee en plugin seul ajoute aux vingt reglages de Humus : les quatre jeunes arbres, le mode Mix, et leurs doses
// dans chaque preset. Un identifiant ne change jamais apres une sortie.
#pragma once

#include "EffetsParametres.h"
#include "canopee/Dosages.h"

#include <array>

namespace canopee
{
using Lu = std::atomic<float>*;

inline void ajouterJeunesArbres (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    const auto texte = [] (const char* utf8) { return juce::String::fromUTF8 (utf8); };
    const auto nombre = [&] (const char* id, const char* nom, float bas, float haut, float defaut) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, texte (nom), juce::NormalisableRange<float> (bas, haut, 0.1f), defaut,
                                                                 juce::AudioParameterFloatAttributes().withLabel ("%")));
    };
    const auto choix = [&] (const char* id, const char* nom, const juce::StringArray& liste, int defaut) {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, texte (nom), liste, defaut));
    };
    const auto bouton = [&] (const char* id, const char* nom, bool defaut) {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, texte (nom), defaut));
    };
    const juce::StringArray durees { "1 mesure", "1/2", texte ("1/4 pointée"), "1/4", texte ("1/8 pointée"), "1/4 triolet", "1/8", texte ("1/16 pointée"), "1/8 triolet", "1/16", "1/32" };
    jassert (durees.size() == nombreDePas);
    const Reglages d;

    nombre ("erable_dose", "Érable", 0.0f, 100.0f, 0.0f);
    choix ("erable_type", "Érable sorte", { "Bits", "Cadence", "Radio" }, 0);
    nombre ("erable_finesse", "Érable finesse", 0.0f, 100.0f, 100.0f * d.erable.finesse);
    nombre ("erable_couleur", "Érable couleur", 0.0f, 100.0f, 50.0f);
    nombre ("hetre_dose", "Hêtre", -100.0f, 100.0f, 0.0f);
    choix ("hetre_type", "Hêtre sorte", { "Doux", texte ("Résonant"), "Voyelle" }, 0);
    nombre ("hetre_resonance", "Hêtre résonance", 0.0f, 100.0f, 100.0f * d.hetre.resonance);
    nombre ("hetre_balayage", "Hêtre balayage", 0.0f, 100.0f, 0.0f);
    choix ("hetre_pas", "Hêtre vitesse", durees, d.hetre.pas);
    nombre ("bouleau_dose", "Bouleau", 0.0f, 100.0f, 0.0f);
    choix ("bouleau_type", "Bouleau motif", { "Droit", "Galop", "Libre" }, 0);
    nombre ("bouleau_longueur", "Bouleau longueur", 5.0f, 100.0f, 100.0f * d.bouleau.longueur);
    nombre ("bouleau_pente", "Bouleau pente", 0.0f, 100.0f, 100.0f * d.bouleau.pente);
    choix ("bouleau_pas", "Bouleau pas", durees, d.bouleau.pas);
    // Les seize pas du motif Libre en un seul nombre : le bit 0 est le premier pas.
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "bouleau_motif", 1 }, texte ("Bouleau seize pas"), 0, 65535, d.bouleau.motif));
    nombre ("ginkgo_dose", "Ginkgo", 0.0f, 100.0f, 0.0f);
    choix ("ginkgo_type", "Ginkgo sorte", { "Boucle", "Grains", "Gel" }, 0);
    choix ("ginkgo_pas", "Ginkgo durée", durees, d.ginkgo.pas);
    nombre ("ginkgo_chute", "Ginkgo chute", 0.0f, 100.0f, 100.0f * d.ginkgo.chute);

    choix ("mode", "Mode", { "Piste", "Mix" }, 0);
    nombre ("mix_chene", "Mix chêne", 0.0f, 100.0f, 0.0f);
    nombre ("mix_erable", "Mix érable", 0.0f, 100.0f, 0.0f);
    nombre ("mix_hetre", "Mix hêtre", -100.0f, 100.0f, 0.0f);
    nombre ("mix_tremble", "Mix tremble", 0.0f, 100.0f, 0.0f);
    nombre ("mix_bouleau", "Mix bouleau", 0.0f, 100.0f, 0.0f);
    nombre ("mix_ginkgo", "Mix ginkgo", 0.0f, 100.0f, 0.0f);
    nombre ("mix_saule", "Mix saule", 0.0f, 100.0f, 0.0f);
    nombre ("mix_sequoia", "Mix séquoia", 0.0f, 100.0f, 0.0f);
    nombre ("mix_pompe", "Mix pompe", 0.0f, 100.0f, 0.0f);
    bouton ("tenir_chene", "Tenir chêne", false);
    bouton ("tenir_erable", "Tenir érable", false);
    bouton ("tenir_hetre", "Tenir hêtre", false);
    bouton ("tenir_tremble", "Tenir tremble", false);
    bouton ("tenir_bouleau", "Tenir bouleau", false);
    bouton ("tenir_ginkgo", "Tenir ginkgo", false);
    bouton ("tenir_saule", "Tenir saule", false);
    bouton ("tenir_sequoia", "Tenir séquoia", false);
    bouton ("relacher", "Tout relâcher", false);
    bouton ("grave_protege", "Grave protégé", true);
    bouton ("volume_compense", "Volume compensé", true);
}

/** Les huit arbres dans l'ordre du signal, celui de Prises. */
constexpr int nombreDArbres = Prises::nombre;
inline const char* nomDArbre (int i) noexcept
{
    static constexpr const char* noms[nombreDArbres] = { "chene", "erable", "hetre", "tremble", "bouleau", "ginkgo", "saule", "sequoia" };
    return noms[std::clamp (i, 0, nombreDArbres - 1)];
}

/** Sur un morceau entier : un geste par arbre, de 0 a 1 (hetre : de -1 a 1). Le reste est choisi pour un mix deja fini. */
struct Mix
{
    std::array<float, nombreDArbres> gestes {};
    float pompe = 0.0f;

    /** Jusqu'ou va « Tenir ». */
    static constexpr std::array<float, nombreDArbres> tenus { 0.8f, 0.75f, -0.7f, 0.9f, 1.0f, 0.3f, 0.8f, 0.8f };

    Reglages reglages (double bpm) const noexcept
    {
        const auto geste = [this] (int i) { return std::clamp (gestes[static_cast<size_t> (i)], i == Prises::hetre ? -1.0f : 0.0f, 1.0f); };
        Reglages r;
        r.role = Role::accords; // les queues laissent le grave au morceau
        r.morceauEntier = true;
        r.chene = { 0.7f * geste (Prises::chene), 0.5f, Chene::chaude };
        // Les premiers pas du potard font entrer l'effet, la suite le durcit.
        const float e = geste (Prises::erable);
        r.erable = { std::min (1.0f, 2.0f * e), 0.8f - 0.65f * e, 0.45f, Erable::cadence };
        r.hetre = { geste (Prises::hetre), 0.5f, 0.0f, 0, Hetre::resonant };
        r.tremble = { geste (Prises::tremble), std::clamp (static_cast<float> (bpm / 480.0), 0.05f, 2.0f), 6, Tremble::phaser }; // un tour en deux mesures
        r.bouleau = { geste (Prises::bouleau), 0.5f, 0.15f, pDouble, Bouleau::libre, 0xffff };
        // Plus on tourne, plus la boucle est courte.
        const float b = geste (Prises::ginkgo);
        r.ginkgo = { std::min (1.0f, 10.0f * b), 0.0f, b < 0.4f ? pNoire : b < 0.6f ? pCroche : b < 0.8f ? pDouble : pTriple, Ginkgo::boucle, true };
        r.saule = { 0.65f * geste (Prises::saule), 0.62f, 0.45f, pCrochePointee, Saule::bande };
        r.sequoia = { 0.7f * geste (Prises::sequoia), 0.75f, 0.45f, 0.02f };
        r.pompe = { std::clamp (pompe, 0.0f, 1.0f), 0.5f, true, true };
        return r;
    }
};

/** Les memes parametres, lus par le fil audio. */
struct ParametresHuit
{
    Parametres premiers;
    struct { Lu dose, finesse, couleur, sorte; } erable {};
    struct { Lu dose, resonance, balayage, pas, sorte; } hetre {};
    struct { Lu dose, longueur, pente, pas, sorte, motif; } bouleau {};
    struct { Lu dose, chute, pas, sorte; } ginkgo {};
    Lu mode = nullptr, relacher = nullptr, graveProtege = nullptr, volumeCompense = nullptr, mixPompe = nullptr;
    std::array<Lu, nombreDArbres> mix {}, tenir {};

    void lier (const juce::AudioProcessorValueTreeState& etat)
    {
        const auto lire = [&etat] (const juce::String& id) { return etat.getRawParameterValue (id); };
        premiers.lier (etat);
        erable = { lire ("erable_dose"), lire ("erable_finesse"), lire ("erable_couleur"), lire ("erable_type") };
        hetre = { lire ("hetre_dose"), lire ("hetre_resonance"), lire ("hetre_balayage"), lire ("hetre_pas"), lire ("hetre_type") };
        bouleau = { lire ("bouleau_dose"), lire ("bouleau_longueur"), lire ("bouleau_pente"), lire ("bouleau_pas"), lire ("bouleau_type"), lire ("bouleau_motif") };
        ginkgo = { lire ("ginkgo_dose"), lire ("ginkgo_chute"), lire ("ginkgo_pas"), lire ("ginkgo_type") };
        mode = lire ("mode");
        relacher = lire ("relacher");
        graveProtege = lire ("grave_protege");
        volumeCompense = lire ("volume_compense");
        mixPompe = lire ("mix_pompe");
        for (int i = 0; i < nombreDArbres; ++i)
        {
            mix[(size_t) i] = lire (juce::String ("mix_") + nomDArbre (i));
            tenir[(size_t) i] = lire (juce::String ("tenir_") + nomDArbre (i));
        }
    }

    bool enMix() const noexcept { return mode->load() > 0.5f; }

    /** Tout sauf le role, l'espace et l'ouverture, qui sont au plugin. */
    Reglages lire (double bpm) const noexcept
    {
        const auto part = [] (Lu p) { return 0.01f * p->load(); };
        const auto rang = [] (Lu p) { return juce::roundToInt (p->load()); };
        const auto allume = [] (Lu p) { return p->load() > 0.5f; };
        if (enMix())
        {
            Mix m;
            if (! allume (relacher)) // tenu, « Tout relacher » rend le morceau tel quel
            {
                for (size_t i = 0; i < m.gestes.size(); ++i)
                    m.gestes[i] = allume (tenir[i]) ? Mix::tenus[i] : part (mix[i]);
                m.pompe = part (mixPompe);
            }
            auto r = m.reglages (bpm);
            r.graveProtege = allume (graveProtege);
            r.volumeCompense = allume (volumeCompense);
            return r;
        }
        auto r = premiers.lire();
        r.erable = { part (erable.dose), part (erable.finesse), part (erable.couleur), rang (erable.sorte) };
        r.hetre = { part (hetre.dose), part (hetre.resonance), part (hetre.balayage), rang (hetre.pas), rang (hetre.sorte) };
        r.bouleau = { part (bouleau.dose), part (bouleau.longueur), part (bouleau.pente), rang (bouleau.pas), rang (bouleau.sorte), rang (bouleau.motif) };
        r.ginkgo = { part (ginkgo.dose), part (ginkgo.chute), rang (ginkgo.pas), rang (ginkgo.sorte), false };
        return r;
    }
};

/** Un dosage des huit arbres, en unites des parametres. Rien du mode Mix. */
template <typename Mettre>
void poserDosageHuit (const Reglages& e, Mettre&& mettre)
{
    poserDosage (e, mettre);
    mettre ("erable_dose", 100.0f * e.erable.dose);
    mettre ("erable_type", (float) e.erable.sorte);
    mettre ("erable_finesse", 100.0f * e.erable.finesse);
    mettre ("erable_couleur", 100.0f * e.erable.couleur);
    mettre ("hetre_dose", 100.0f * e.hetre.dose);
    mettre ("hetre_type", (float) e.hetre.sorte);
    mettre ("hetre_resonance", 100.0f * e.hetre.resonance);
    mettre ("hetre_balayage", 100.0f * e.hetre.balayage);
    mettre ("hetre_pas", (float) e.hetre.pas);
    mettre ("bouleau_dose", 100.0f * e.bouleau.dose);
    mettre ("bouleau_type", (float) e.bouleau.sorte);
    mettre ("bouleau_longueur", 100.0f * e.bouleau.longueur);
    mettre ("bouleau_pente", 100.0f * e.bouleau.pente);
    mettre ("bouleau_pas", (float) e.bouleau.pas);
    mettre ("bouleau_motif", (float) e.bouleau.motif);
    mettre ("ginkgo_dose", 100.0f * e.ginkgo.dose);
    mettre ("ginkgo_type", (float) e.ginkgo.sorte);
    mettre ("ginkgo_pas", (float) e.ginkgo.pas);
    mettre ("ginkgo_chute", 100.0f * e.ginkgo.chute);
}

/** Le dosage de Humus, plus les jeunes arbres la ou le style les appelle. Peu, et jamais sur la basse. */
inline Reglages dosageHuit (std::string_view style, Role role)
{
    auto r = dosage (style, role);
    const auto est = [style] (std::initializer_list<std::string_view> noms) {
        for (const auto n : noms)
            if (n == style)
                return true;
        return false;
    };
    const auto erable = [&r] (int sorte, float dose, float finesse, float couleur = 0.5f) { r.erable = { dose, finesse, couleur, sorte }; };
    const auto hetre = [&r] (int sorte, float dose, float resonance, float balayage, int pas = pMesure) { r.hetre = { dose, resonance, balayage, pas, sorte }; };
    const auto bouleau = [&r] (int sorte, float dose, float longueur, float pente, int pas = pDouble) { r.bouleau.dose = dose; r.bouleau.sorte = sorte; r.bouleau.longueur = longueur; r.bouleau.pente = pente; r.bouleau.pas = pas; };
    const auto ginkgo = [&r] (int sorte, float dose, int pas, float chute) { r.ginkgo = { dose, chute, pas, sorte, false }; };
    const bool nappe = role == Role::nappe, accords = role == Role::accords, melodie = role == Role::melodie, arpege = role == Role::arpege, fx = role == Role::fx,
               batterie = role == Role::batterie;
    if (role == Role::basse)
        return r;
    if (batterie)
    {
        if (est ({ "lofi", "trip-hop", "hip-hop" }))
            erable (Erable::bits, 0.35f, 0.75f, 0.42f); // la batterie passee dans un vieux sampler
        return r;
    }

    // Psychill, ambient : le filtre respire, les effets se dispersent en grains.
    if (est ({ "psychill", "psybient", "ambient", "chillgressive", "chillout" }))
    {
        if (nappe)
            hetre (Hetre::doux, -0.32f, 0.3f, 0.3f);
        else if (fx)
            ginkgo (Ginkgo::grains, 0.35f, pCroche, 0.35f);
    }
    // Psytrance : la nappe hachee, la voyelle, la repetition en fin de mesure.
    else if (est ({ "psytrance", "psy-progressive", "full-on", "goa" }))
    {
        if (nappe)
            bouleau (Bouleau::galop, 0.55f, 0.6f, 0.2f);
        else if (fx)
            hetre (Hetre::voyelle, 0.3f, 0.5f, 0.5f, pBlanche);
    }
    else if (est ({ "forest", "dark-psy", "hitech" }))
    {
        if (melodie)
            ginkgo (Ginkgo::boucle, est ({ "hitech" }) ? 0.7f : 0.5f, pDouble, 0.2f);
        else if (fx)
            ginkgo (Ginkgo::grains, 0.45f, pDouble, 0.4f);
        else if (nappe)
            hetre (Hetre::resonant, -0.35f, 0.4f, 0.35f);
    }
    // Tekno : le grain numerique, et les nappes hachees droit.
    else if (est ({ "mentalcore", "acidcore", "tribe" }))
    {
        if (melodie || arpege)
            erable (Erable::cadence, 0.22f, 0.6f);
        else if (fx)
            ginkgo (Ginkgo::boucle, 0.7f, pDouble, 0.1f);
        else if (nappe)
            bouleau (Bouleau::droit, 0.5f, 0.7f, 0.25f);
    }
    // Dub : l'accord filtre.
    else if (est ({ "dub" }))
    {
        if (accords)
            hetre (Hetre::doux, 0.22f, 0.2f, 0.0f);
        else if (fx)
            hetre (Hetre::resonant, -0.4f, 0.5f, 0.5f, pBlanche);
    }
    else if (est ({ "dub-techno" }))
    {
        if (accords)
            hetre (Hetre::resonant, -0.4f, 0.35f, 0.25f);
    }
    else if (est ({ "deep-house", "house", "techno", "techno-roulante" }))
    {
        if (nappe)
            hetre (Hetre::doux, -0.3f, 0.35f, 0.2f);
        else if (fx)
            ginkgo (Ginkgo::boucle, 0.6f, pCroche, 0.25f);
    }
    else if (est ({ "lofi" }))
    {
        if (accords || melodie)
        {
            erable (Erable::bits, 0.3f, 0.8f, 0.42f);
            hetre (Hetre::doux, -0.3f, 0.1f, 0.0f);
        }
    }
    else if (est ({ "trip-hop" }))
    {
        if (accords || melodie)
            erable (Erable::bits, 0.25f, 0.75f, 0.42f);
        else if (fx)
            erable (Erable::radio, 0.6f, 0.4f);
    }
    else if (est ({ "cloud", "trap" }) && fx)
        ginkgo (Ginkgo::gel, 0.4f, pMesure, 0.3f);
    return r;
}
} // namespace canopee
