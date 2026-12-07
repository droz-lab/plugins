#pragma once

#include "RackEngine.h"
#include <array>
#include <functional>

namespace ccb
{

/** Un preset de CCB Rack : reglages (en unites reelles), ordre de la chaine, cadenas.
    Les parametres absents reprennent la base du rack (ambiance ~20 %). */
struct RackPreset
{
    juce::String category;     // Pad, Keys, Drums, Percussion, Basse (ou "User")
    juce::String name;
    juce::String order;        // vide = ordre par defaut
    juce::String locks;        // cles des emplacements verrouilles ("tape,comp")
    juce::ValueTree modulation; // LFO (patterns) et affectations ; invalide = aucun LFO affecte
    std::vector<std::pair<juce::String, float>> values;
};

/** Pilotage du rack depuis le fil de l'interface : ordre, cadenas, RND global, presets,
    sauvegarde dans l'etat. Le plugin et les tests l'utilisent tel quel. */
class RackController
{
public:
    RackController (juce::AudioProcessorValueTreeState& state, RackEngine& engine);

    //==========================================================================
    // Ordre et cadenas
    RackOrder getOrder() const { return engine.getOrder(); }
    void setOrder (const RackOrder& o);
    /** Deplace un emplacement a l'index donne (glisser-deposer). Un module verrouille ne bouge pas. */
    bool moveSlot (RackSlot s, int newIndex);
    /** L'ordre qu'on obtiendrait avec moveSlot, sans l'appliquer (apercu du glisser-deposer). */
    RackOrder previewMove (RackSlot s, int newIndex) const;
    bool isLocked (RackSlot s) const noexcept { return locks[(size_t) s]; }
    void setLocked (RackSlot s, bool locked);

    bool isSlotOn (RackSlot s) const;
    void setSlotOn (RackSlot s, bool on);

    //==========================================================================
    /** RND global : nouveaux reglages pour les modules non verrouilles, et melange de leur
        ordre. Jamais les EQ, le Multiband ni le pad XY ; jamais ON / OFF. */
    void randomize (float amount, juce::Random& rng);

    //==========================================================================
    // Presets
    static const std::vector<RackPreset>& factoryPresets();
    static juce::StringArray categories();
    /** Base du rack : toutes les briques a leur defaut + l'ambiance ~20 % (preset "Init"). */
    static const RackPreset& initPreset();
    void applyPreset (const RackPreset& p);
    /** Etat courant en preset (pour la sauvegarde utilisateur). */
    RackPreset capturePreset (const juce::String& category, const juce::String& name) const;

    static juce::File userPresetFolder();
    bool saveUserPreset (const juce::String& name, const juce::String& category);
    std::vector<RackPreset> loadUserPresets() const;
    static juce::ValueTree presetToTree (const RackPreset&);
    static RackPreset presetFromTree (const juce::ValueTree&);

    juce::String getCurrentPresetName() const { return currentPreset; }
    juce::String getCurrentPresetCategory() const { return currentCategory; }

    //==========================================================================
    // LFO : affectations (glisser-deposer de la "main" d'un LFO sur un potard)
    using Assignment = RackEngine::LfoAssignment;
    const std::vector<Assignment>& getAssignments() const noexcept { return assignments; }
    /** Ajoute (ou met a jour si ce LFO vise deja ce potard). Faux si le potard n'est pas modulable. */
    bool assign (int lfo, const juce::String& paramID, float amount, bool bipolar);
    void setAssignmentAmount (int index, float amount);
    void removeAssignment (int index);
    void clearAssignments();
    /** Apercu pendant le glisser d'une main de LFO : l'affectation joue deja (on l'entend et
        on la voit bouger) sans etre enregistree. Renvoie l'index a lire dans
        RackEngine::getModulatedValue, -1 si impossible. */
    int setPreview (int lfo, const juce::String& paramID, float amount, bool bipolar);
    void clearPreview();
    /** Etat complet des LFO (patterns + affectations), pour la sauvegarde et les presets. */
    juce::ValueTree modulationToTree() const;
    void modulationFromTree (const juce::ValueTree&);

    //==========================================================================
    // Etat du projet (ordre, cadenas, preset courant) dans l'arbre de l'APVTS
    void writeToState (juce::ValueTree& tree) const;
    void readFromState (const juce::ValueTree& tree);

    /** Appele quand l'ordre, les cadenas ou le preset changent (interface). */
    std::function<void()> onChange;

private:
    void changed() { if (onChange) onChange(); }
    void setParam (const juce::String& id, float realValue);

    juce::AudioProcessorValueTreeState& state;
    RackEngine& engine;
    std::array<bool, numRackSlots> locks {};
    std::vector<Assignment> assignments;
    bool previewing = false;
    void publishAssignments();
    juce::String currentPreset { "Init" }, currentCategory;
};

} // namespace ccb
