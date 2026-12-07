#pragma once

#include "Pattern.h"
#include <functional>
#include <vector>

namespace shaper
{

/** Les patterns d'une instance :
      - index 0 : la zone d'edition (ce qu'on dessine / genere dans la grille) ;
      - index 1..8 : les slots de stockage (STORE), vides au depart.
    Annuler / retablir couvre tout (editions, generations, STORE, vider, rappeler).

    Fil de l'interface uniquement. Chaque modification validee (commit) est
    transmise au moteur audio par onChanged. */
class PatternStore
{
public:
    struct State
    {
        std::array<Pattern, numBanks> patterns;
        std::array<bool, numBanks> filled {};
        bool operator== (const State& o) const noexcept { return patterns == o.patterns && filled == o.filled; }
        bool operator!= (const State& o) const noexcept { return ! (*this == o); }
    };

    PatternStore();

    const Pattern& get (int index) const noexcept { return state.patterns[(size_t) clampIndex (index)]; }
    const Pattern& editPattern() const noexcept { return get (editIndex); }
    const std::array<Pattern, numBanks>& all() const noexcept { return state.patterns; }
    /** Un slot (1..8) contient-il un pattern range ? */
    bool isFilled (int index) const noexcept { return state.filled[(size_t) clampIndex (index)]; }

    // --- Edition de la zone d'edition ---------------------------------------------
    /** Debut d'un geste : memorise l'etat pour Annuler. */
    void beginEdit();
    /** Acces en ecriture (apres beginEdit), puis commit(). */
    Pattern& edit() noexcept { return state.patterns[(size_t) editIndex]; }
    /** Valide : nettoie, transmet au moteur. Un geste = une seule entree d'historique. */
    void commit();

    /** Remplace un pattern entier (preset, generation...), annulable. */
    void set (int index, const Pattern& p);

    // --- Slots ------------------------------------------------------------------------
    /** Range la zone d'edition dans un slot (1..8), en ecrasant (annulable). */
    void storeTo (int slot);
    /** Recharge un slot (1..8) dans la zone d'edition (annulable). Sans effet s'il est vide. */
    void recall (int slot);
    /** Vide un slot (annulable). */
    void clear (int slot);

    bool canUndo() const noexcept { return ! undoStack.empty(); }
    bool canRedo() const noexcept { return ! redoStack.empty(); }
    void undo();
    void redo();

    // Presse-papiers des pas
    std::vector<Step> stepClipboard;

    juce::ValueTree toTree() const;
    void fromTree (const juce::ValueTree&);

    /** Incremente a chaque changement (l'interface s'en sert pour se redessiner). */
    int getVersion() const noexcept { return version; }

    std::function<void (const std::array<Pattern, numBanks>&)> onChanged;

    static constexpr int maxHistory = 100;

private:
    static int clampIndex (int s) noexcept { return juce::jlimit (0, numBanks - 1, s); }
    void changed();
    void pushUndo (const State&);

private:
    State state, pending;
    bool hasPending = false, recorded = false;
    std::vector<State> undoStack, redoStack;
    int version = 0;
};

} // namespace shaper
