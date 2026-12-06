#include "PluginEditor.h"
#include "ui/ShaperPanel.h"

namespace
{
    std::unique_ptr<ccb::CCBModuleLayout> makePanel (CCBShaperProcessor& p)
    {
        using IDs = CCBShaperProcessor::IDs;
        ccb::CCBModuleLayout::Context ctx { p.getState(), IDs::output, IDs::bypass, IDs::chaos,
                                            &p.drawerOpen,
                                            [&p] { return p.getSampleRate(); },
                                            [&p] { return p.getLatencySamples(); } };
        return std::make_unique<shaper::ShaperPanel> (ctx, p, JucePlugin_VersionString);
    }
}

CCBShaperEditor::CCBShaperEditor (CCBShaperProcessor& p)
    : ccb::CCBModuleEditor (p, makePanel (p), p.uiWidth, p.uiHeight)
{
}
