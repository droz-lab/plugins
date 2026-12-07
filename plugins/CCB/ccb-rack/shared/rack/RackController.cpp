#include "RackController.h"

namespace ccb
{

namespace
{
    /** Parametres qu'un preset ne touche jamais (reglages de travail, pas de son). */
    bool keptByPresets (const juce::String& id)
    {
        return id == RackEngine::IDs::bypass || id == RackEngine::IDs::zeroLatency || id == RackEngine::IDs::rndAmount || id == RackEngine::IDs::moduleRndAmount
            || id == RackEngine::IDs::compMeterSource || id == RackEngine::IDs::filterAnalyzer;
    }
}

RackController::RackController (juce::AudioProcessorValueTreeState& s, RackEngine& e) : state (s), engine (e) {}

//==============================================================================
void RackController::setOrder (const RackOrder& o)
{
    if (! RackEngine::isValidOrder (o))
        return;
    engine.setOrder (o);
    changed();
}

RackOrder RackController::previewMove (RackSlot s, int newIndex) const
{
    auto order = engine.getOrder();
    if (isModule (s) && isLocked (s))
        return order;
    std::vector<RackSlot> list (order.begin(), order.end());
    if (std::find (list.begin(), list.end(), s) == list.end())
        return order;
    newIndex = juce::jlimit (0, numRackSlots - 1, newIndex);

    // Les modules verrouilles gardent leur index : on deplace parmi les autres
    std::vector<int> freeIdx;
    for (int i = 0; i < numRackSlots; ++i)
        if (! (isModule (list[(size_t) i]) && isLocked (list[(size_t) i])))
            freeIdx.push_back (i);
    std::vector<RackSlot> movable;
    for (int i : freeIdx) movable.push_back (list[(size_t) i]);
    // Position voulue, ramenee a la case libre la plus proche
    int target = 0;
    for (size_t k = 0; k < freeIdx.size(); ++k)
        if (std::abs (freeIdx[k] - newIndex) < std::abs (freeIdx[(size_t) target] - newIndex))
            target = (int) k;
    movable.erase (std::find (movable.begin(), movable.end(), s));
    movable.insert (movable.begin() + juce::jmin ((int) movable.size(), target), s);
    for (size_t k = 0; k < freeIdx.size(); ++k)
        list[(size_t) freeIdx[k]] = movable[k];

    for (int i = 0; i < numRackSlots; ++i) order[(size_t) i] = list[(size_t) i];
    return order;
}

bool RackController::moveSlot (RackSlot s, int newIndex)
{
    const auto order = previewMove (s, newIndex);
    if (order == engine.getOrder())
        return false;
    setOrder (order);
    return true;
}

void RackController::setLocked (RackSlot s, bool locked)
{
    locks[(size_t) s] = locked;
    changed();
}

bool RackController::isSlotOn (RackSlot s) const
{
    const auto& info = rackSlotInfo (s);
    const auto* v = state.getRawParameterValue (info.onID);
    if (v == nullptr) return false;
    return info.onIsBypass ? v->load() < 0.5f : v->load() > 0.5f;
}

void RackController::setSlotOn (RackSlot s, bool on)
{
    const auto& info = rackSlotInfo (s);
    if (auto* p = state.getParameter (info.onID))
    {
        const bool value = info.onIsBypass ? ! on : on;
        p->beginChangeGesture();
        p->setValueNotifyingHost (value ? 1.0f : 0.0f);
        p->endChangeGesture();
    }
}

//==============================================================================
void RackController::randomize (float amount, juce::Random& rng)
{
    amount = juce::jlimit (0.0f, 1.0f, amount);
    for (int i = 0; i < numRackModules; ++i)
    {
        const auto s = (RackSlot) i;
        if (isLocked (s))
            continue;
        Randomizer r;
        RackEngine::addModuleRandomRanges (s, r);
        r.randomize (state, amount, rng);
    }

    // Melange de l'ordre : seuls les modules non verrouilles echangent leurs places
    // (utilitaires et modules verrouilles restent ou ils sont). Plus Amount est
    // faible, moins il y a d'echanges.
    auto order = engine.getOrder();
    std::vector<int> idx;
    for (int i = 0; i < numRackSlots; ++i)
        if (isModule (order[(size_t) i]) && ! isLocked (order[(size_t) i]))
            idx.push_back (i);
    const int swaps = juce::roundToInt (amount * (float) idx.size());
    for (int k = 0; k < swaps && idx.size() > 1; ++k)
    {
        const int a = rng.nextInt ((int) idx.size()), b = rng.nextInt ((int) idx.size());
        std::swap (order[(size_t) idx[(size_t) a]], order[(size_t) idx[(size_t) b]]);
    }
    setOrder (order);
}

//==============================================================================
void RackController::setParam (const juce::String& id, float v)
{
    if (auto* p = state.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (p->getNormalisableRange().start, p->getNormalisableRange().end, v)));
        p->endChangeGesture();
    }
}

void RackController::applyPreset (const RackPreset& preset)
{
    // 1. Tout a son defaut, 2. la base du rack, 3. le preset
    for (auto* p : state.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (! keptByPresets (rp->getParameterID()))
            {
                rp->beginChangeGesture();
                rp->setValueNotifyingHost (rp->getDefaultValue());
                rp->endChangeGesture();
            }
    if (&preset != &initPreset())
        for (const auto& [id, v] : initPreset().values)
            setParam (id, v);
    for (const auto& [id, v] : preset.values)
        setParam (id, v);

    locks.fill (false);
    for (const auto& k : juce::StringArray::fromTokens (preset.locks, ",", ""))
        for (int i = 0; i < numRackSlots; ++i)
            if (k.trim() == rackSlotInfo ((RackSlot) i).key)
                locks[(size_t) i] = true;

    engine.setOrder (preset.order.isEmpty() ? RackEngine::defaultOrder() : RackEngine::orderFromString (preset.order));
    // LFO : ceux du preset, sinon remis a neuf (aucune affectation)
    modulationFromTree (preset.modulation);
    currentPreset = preset.name;
    currentCategory = preset.category;
    changed();
}

RackPreset RackController::capturePreset (const juce::String& category, const juce::String& name) const
{
    RackPreset p;
    p.category = category;
    p.name = name;
    p.order = RackEngine::orderToString (engine.getOrder());
    juce::StringArray l;
    for (int i = 0; i < numRackSlots; ++i)
        if (locks[(size_t) i]) l.add (rackSlotInfo ((RackSlot) i).key);
    p.locks = l.joinIntoString (",");
    p.modulation = modulationToTree();
    for (auto* prm : state.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (! keptByPresets (rp->getParameterID()))
                p.values.push_back ({ rp->getParameterID(), rp->convertFrom0to1 (rp->getValue()) });
    return p;
}

juce::ValueTree RackController::presetToTree (const RackPreset& p)
{
    juce::ValueTree t ("CCBRackPreset");
    t.setProperty ("format", 1, nullptr);
    t.setProperty ("category", p.category, nullptr);
    t.setProperty ("name", p.name, nullptr);
    t.setProperty ("order", p.order, nullptr);
    t.setProperty ("locks", p.locks, nullptr);
    if (p.modulation.isValid())
        t.appendChild (p.modulation.createCopy(), nullptr);
    for (const auto& [id, v] : p.values)
    {
        juce::ValueTree v2 ("P");
        v2.setProperty ("id", id, nullptr);
        v2.setProperty ("v", v, nullptr);
        t.appendChild (v2, nullptr);
    }
    return t;
}

RackPreset RackController::presetFromTree (const juce::ValueTree& t)
{
    RackPreset p;
    p.category = t.getProperty ("category", "User").toString();
    p.name     = t.getProperty ("name", "Sans nom").toString();
    p.order    = t.getProperty ("order").toString();
    p.locks    = t.getProperty ("locks").toString();
    p.modulation = t.getChildWithName ("Modulation").createCopy();
    for (const auto& c : t)
        if (c.hasType ("P"))
            p.values.push_back ({ c.getProperty ("id").toString(), (float) c.getProperty ("v") });
    return p;
}

juce::File RackController::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("CCB").getChildFile ("Rack Presets");
}

bool RackController::saveUserPreset (const juce::String& name, const juce::String& category)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty())
        return false;
    auto folder = userPresetFolder();
    if (! folder.createDirectory())
        return false;
    const auto p = capturePreset (category.isNotEmpty() ? category : "User", name.trim());
    auto xml = presetToTree (p).createXml();
    if (xml == nullptr || ! xml->writeTo (folder.getChildFile (clean + ".ccbrack")))
        return false;
    currentPreset = p.name;
    currentCategory = p.category;
    changed();
    return true;
}

std::vector<RackPreset> RackController::loadUserPresets() const
{
    std::vector<RackPreset> list;
    for (const auto& f : userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.ccbrack"))
        if (auto xml = juce::XmlDocument::parse (f))
        {
            const auto t = juce::ValueTree::fromXml (*xml);
            if (t.hasType ("CCBRackPreset"))
                list.push_back (presetFromTree (t));
        }
    std::sort (list.begin(), list.end(), [] (const RackPreset& a, const RackPreset& b) { return a.name.compareNatural (b.name) < 0; });
    return list;
}

//==============================================================================
// LFO
void RackController::publishAssignments()
{
    previewing = false;
    engine.setAssignments (assignments);
    changed();
}

bool RackController::assign (int lfo, const juce::String& paramID, float amount, bool bipolar)
{
    if (lfo < 0 || lfo >= RackLfo::numLfos || ! engine.isModulatable (paramID))
        return false;
    for (auto& a : assignments)
        if (a.lfo == lfo && a.paramID == paramID)
        {
            a.amount = juce::jlimit (-1.0f, 1.0f, amount);
            a.bipolar = bipolar;
            publishAssignments();
            return true;
        }
    if ((int) assignments.size() >= RackEngine::maxAssignments)
        return false;
    assignments.push_back ({ lfo, paramID, juce::jlimit (-1.0f, 1.0f, amount), bipolar });
    publishAssignments();
    return true;
}

int RackController::setPreview (int lfo, const juce::String& paramID, float amount, bool bipolar)
{
    if (lfo < 0 || lfo >= RackLfo::numLfos || ! engine.isModulatable (paramID))
    {
        clearPreview();
        return -1;
    }
    auto list = assignments;
    int index = -1;
    for (int i = 0; i < (int) list.size(); ++i)
        if (list[(size_t) i].lfo == lfo && list[(size_t) i].paramID == paramID)
            index = i;
    if (index < 0)
    {
        if ((int) list.size() >= RackEngine::maxAssignments) { clearPreview(); return -1; }
        list.push_back ({ lfo, paramID, 0.0f, false });
        index = (int) list.size() - 1;
    }
    list[(size_t) index].amount = juce::jlimit (-1.0f, 1.0f, amount);
    list[(size_t) index].bipolar = bipolar;
    engine.setAssignments (list);
    previewing = true;
    return index;
}

void RackController::clearPreview()
{
    if (! previewing) return;
    previewing = false;
    engine.setAssignments (assignments);
}

void RackController::setAssignmentAmount (int index, float amount)
{
    if (index < 0 || index >= (int) assignments.size()) return;
    assignments[(size_t) index].amount = juce::jlimit (-1.0f, 1.0f, amount);
    publishAssignments();
}

void RackController::removeAssignment (int index)
{
    if (index < 0 || index >= (int) assignments.size()) return;
    assignments.erase (assignments.begin() + index);
    publishAssignments();
}

void RackController::clearAssignments()
{
    assignments.clear();
    publishAssignments();
}

juce::ValueTree RackController::modulationToTree() const
{
    juce::ValueTree t ("Modulation");
    for (auto& l : engine.lfos)
        t.appendChild (l->toTree(), nullptr);
    juce::ValueTree list ("Assignments");
    for (const auto& a : assignments)
    {
        juce::ValueTree e ("A");
        e.setProperty ("lfo", a.lfo, nullptr);
        e.setProperty ("param", a.paramID, nullptr);
        e.setProperty ("amount", a.amount, nullptr);
        e.setProperty ("bipolar", a.bipolar, nullptr);
        list.appendChild (e, nullptr);
    }
    t.appendChild (list, nullptr);
    return t;
}

void RackController::modulationFromTree (const juce::ValueTree& t)
{
    assignments.clear();
    for (auto& l : engine.lfos)
    {
        juce::ValueTree found;
        for (const auto& c : t)
            if (c.hasType ("LFO") && (int) c.getProperty ("index", -1) == l->getIndex())
                found = c;
        if (found.isValid()) l->fromTree (found);
        else                 l->resetPatterns();
    }
    for (const auto& e : t.getChildWithName ("Assignments"))
    {
        const int lfo = e.getProperty ("lfo", 0);
        const auto id = e.getProperty ("param").toString();
        if (lfo >= 0 && lfo < RackLfo::numLfos && engine.isModulatable (id) && (int) assignments.size() < RackEngine::maxAssignments)
            assignments.push_back ({ lfo, id, juce::jlimit (-1.0f, 1.0f, (float) e.getProperty ("amount", 0.5f)),
                                     (bool) e.getProperty ("bipolar", false) });
    }
    publishAssignments();
}

//==============================================================================
void RackController::writeToState (juce::ValueTree& tree) const
{
    tree.setProperty ("chain", RackEngine::orderToString (engine.getOrder()), nullptr);
    juce::StringArray l;
    for (int i = 0; i < numRackSlots; ++i)
        if (locks[(size_t) i]) l.add (rackSlotInfo ((RackSlot) i).key);
    tree.setProperty ("locks", l.joinIntoString (","), nullptr);
    tree.setProperty ("preset", currentPreset, nullptr);
    tree.setProperty ("presetCategory", currentCategory, nullptr);
    tree.removeChild (tree.getChildWithName ("Modulation"), nullptr);
    tree.appendChild (modulationToTree(), nullptr);
}

void RackController::readFromState (const juce::ValueTree& tree)
{
    engine.setOrder (tree.hasProperty ("chain") ? RackEngine::orderFromString (tree.getProperty ("chain").toString())
                                                : RackEngine::defaultOrder());
    locks.fill (false);
    for (const auto& k : juce::StringArray::fromTokens (tree.getProperty ("locks").toString(), ",", ""))
        for (int i = 0; i < numRackSlots; ++i)
            if (k.trim() == rackSlotInfo ((RackSlot) i).key)
                locks[(size_t) i] = true;
    currentPreset = tree.getProperty ("preset", "Init").toString();
    currentCategory = tree.getProperty ("presetCategory").toString();
    modulationFromTree (tree.getChildWithName ("Modulation"));
    changed();
}

} // namespace ccb
