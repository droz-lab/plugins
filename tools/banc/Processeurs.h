#pragma once
// Les deux plugins s'appellent PluginProcessor chez eux : ici ils portent chacun leur nom (voir CMakeLists.txt, qui
// donne le meme nom a leurs propres sources).
#define PluginProcessor CompostProcesseur
#include "compost/src/PluginProcessor.h"
#undef PluginProcessor
#define PluginProcessor HumusProcesseur
#include "humus/src/PluginProcessor.h"
#undef PluginProcessor
