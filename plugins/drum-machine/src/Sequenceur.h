// Le Drum Sequencer dans la Drum Machine : ses propres fichiers, sans copie. Ses deux classes s'appellent aussi
// PluginProcessor et PluginEditor : elles sont compilees ici sous d'autres noms (src/sequenceur/).
#pragma once

#define PluginProcessor SeqProcessor
#define PluginEditor SeqEditor
#include "../../drum-sequencer/src/PluginEditor.h"
#include "../../drum-sequencer/src/Presets.h"
#undef PluginProcessor
#undef PluginEditor
