#include "PatternStore.h"
#include "FactoryBank.h"

namespace shaper
{

PatternStore::PatternStore()
{
    state.patterns[(size_t) editIndex] = FactoryBank::defaultEdit();
    for (int i = 1; i < numBanks; ++i)
        state.patterns[(size_t) i] = FactoryBank::empty();
    state.filled.fill (false);
    state.filled[(size_t) editIndex] = true;
}

void PatternStore::changed()
{
    ++version;
    if (onChanged)
        onChanged (state.patterns);
}

void PatternStore::pushUndo (const State& s)
{
    undoStack.push_back (s);
    if ((int) undoStack.size() > maxHistory)
        undoStack.erase (undoStack.begin());
    redoStack.clear();
}

void PatternStore::beginEdit()
{
    pending = state;
    hasPending = true;
    recorded = false;
}

void PatternStore::commit()
{
    auto& p = edit();
    p.numSteps = juce::jlimit (1, maxSteps, p.numSteps);
    for (auto& s : p.steps)
        s.sanitise();

    // Un meme geste peut valider plusieurs fois (glisser) : une seule entree d'historique
    if (hasPending && ! recorded && pending != state)
    {
        pushUndo (pending);
        recorded = true;
    }
    changed();
}

void PatternStore::set (int index, const Pattern& np)
{
    index = clampIndex (index);
    const auto before = state;
    state.patterns[(size_t) index] = np;
    state.filled[(size_t) index] = true;
    for (auto& s : state.patterns[(size_t) index].steps)
        s.sanitise();
    if (state != before) pushUndo (before);
    hasPending = false;
    changed();
}

void PatternStore::storeTo (int slot)
{
    if (slot < 1 || slot >= numBanks) return;
    set (slot, editPattern());
}

void PatternStore::recall (int slot)
{
    if (slot < 1 || slot >= numBanks || ! isFilled (slot)) return;
    set (editIndex, get (slot));
}

void PatternStore::clear (int slot)
{
    if (slot < 1 || slot >= numBanks) return;
    const auto before = state;
    state.patterns[(size_t) slot] = FactoryBank::empty();
    state.filled[(size_t) slot] = false;
    if (state != before) pushUndo (before);
    hasPending = false;
    changed();
}

void PatternStore::undo()
{
    if (undoStack.empty()) return;
    redoStack.push_back (state);
    state = undoStack.back();
    undoStack.pop_back();
    hasPending = false;
    changed();
}

void PatternStore::redo()
{
    if (redoStack.empty()) return;
    undoStack.push_back (state);
    state = redoStack.back();
    redoStack.pop_back();
    hasPending = false;
    changed();
}

juce::ValueTree PatternStore::toTree() const
{
    juce::ValueTree t ("Patterns");
    t.setProperty ("format", 2, nullptr);
    for (int i = 0; i < numBanks; ++i)
    {
        auto c = state.patterns[(size_t) i].toTree();
        if (! state.filled[(size_t) i]) c.setProperty ("empty", true, nullptr);
        t.appendChild (c, nullptr);
    }
    return t;
}

void PatternStore::fromTree (const juce::ValueTree& t)
{
    if (! t.isValid())
        return;
    const bool v1 = (int) t.getProperty ("format", 1) < 2;   // v0.1 : 8 slots, pas de zone d'edition
    int i = v1 ? 1 : 0;
    for (const auto& c : t)
    {
        if (i >= numBanks) break;
        if (! c.hasType ("Pattern")) continue;
        state.patterns[(size_t) i] = Pattern::fromTree (c);
        state.filled[(size_t) i] = ! (bool) c.getProperty ("empty", false);
        ++i;
    }
    if (v1)
        state.patterns[(size_t) editIndex] = state.patterns[1];
    state.filled[(size_t) editIndex] = true;
    undoStack.clear();
    redoStack.clear();
    hasPending = false;
    changed();
}

} // namespace shaper
