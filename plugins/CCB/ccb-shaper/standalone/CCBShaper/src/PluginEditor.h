#pragma once

#include "PluginProcessor.h"
#include "ui/CCBModuleLayout.h"

/** Interface de CCB Shaper : l'editeur commun de la suite CCB qui affiche le
    panneau shaper::ShaperPanel. */
class CCBShaperEditor : public ccb::CCBModuleEditor
{
public:
    explicit CCBShaperEditor (CCBShaperProcessor&);
};
