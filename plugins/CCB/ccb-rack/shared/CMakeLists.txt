# Briques partagees de la suite CCB.
#
# Ce sont des bibliotheques "INTERFACE" : leurs sources sont compilees dans
# chaque cible qui les utilise (plugin, tests, futur CCB Rack). C'est la facon
# la plus simple de partager du code qui depend des modules JUCE.

# --- DSP : aucune dependance a l'interface graphique ------------------------
add_library(ccb_dsp INTERFACE)
add_library(ccb::dsp ALIAS ccb_dsp)
target_sources(ccb_dsp INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/TapeProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/DistortionProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/CompProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/CompModels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/NoiseProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/noise/NoiseGenerators.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/DelayProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/CrushProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/FilterProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/ReverbProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/reverb/HallEngine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/EqProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/MultibandProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/XyProcessor.cpp)
target_include_directories(ccb_dsp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_dsp INTERFACE
    ccb_util
    juce::juce_dsp
    juce::juce_audio_processors)

# --- CCB Shaper : coeur (patterns, generateur, moteur) et interface (grille) ----
# Repris du projet autonome standalone/CCBShaper (branche du Shaper) derriere une
# interface d'hote (ShaperHost) : sert aux LFO de CCB Rack.
add_library(ccb_shaper_core INTERFACE)
target_sources(ccb_shaper_core INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/shaper/core/Pattern.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shaper/core/ShaperEngine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shaper/core/Generator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shaper/core/FactoryBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shaper/core/PatternStore.cpp)
target_include_directories(ccb_shaper_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/shaper ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_shaper_core INTERFACE juce::juce_audio_processors juce::juce_dsp)

add_library(ccb_shaper_ui INTERFACE)
target_sources(ccb_shaper_ui INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/shaper/ui/GridView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shaper/ui/ShaperScreen.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shaper/ui/SlotBar.cpp)
target_link_libraries(ccb_shaper_ui INTERFACE ccb_shaper_core ccb_ui ccb_util)

# --- CCB Rack : moteur (chaine reordonnable, presets) ------------------------
add_library(ccb_rack INTERFACE)
add_library(ccb::rack ALIAS ccb_rack)
target_sources(ccb_rack INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/rack/RackEngine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/rack/RackController.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/rack/RackPresets.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/rack/RackLfo.cpp)
target_include_directories(ccb_rack INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_rack INTERFACE ccb_dsp ccb_util ccb_shaper_core)

# --- Utilitaires (randomisation...) ------------------------------------------
add_library(ccb_util INTERFACE)
add_library(ccb::util ALIAS ccb_util)
target_include_directories(ccb_util INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_util INTERFACE juce::juce_audio_processors)

# --- Interface graphique commune (DA CCB) -----------------------------------
add_library(ccb_ui INTERFACE)
add_library(ccb::ui ALIAS ccb_ui)
target_sources(ccb_ui INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBLookAndFeel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBComponents.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBValueReadout.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBModeIcons.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBDrawer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBKnobRow.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBScreen.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBModuleLayout.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBVuMeter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBNoiseScope.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBNoiseIcon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBCrushPad.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBTapeReels.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/CCBSections.cpp)
target_include_directories(ccb_ui INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_ui INTERFACE
    ccb_util
    juce::juce_gui_basics
    juce::juce_audio_processors)

# Polices libres (SIL OFL) embarquees : meme rendu sur Windows et Mac.
juce_add_binary_data(ccb_ui_data
    NAMESPACE ccb_binary
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/ui/fonts/ChakraPetch-SemiBold.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/ui/fonts/ShareTechMono-Regular.ttf)
set_target_properties(ccb_ui_data PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(ccb_ui INTERFACE ccb_ui_data)

# --- Panneaux de module : l'interface complete de chaque plugin ------------
# Un panneau (TapePanel, FilterPanel...) ne connait que l'APVTS et sa brique DSP :
# le plugin l'affiche dans CCBModuleEditor, et CCB Rack pourra l'afficher tel quel.
function(ccb_add_panel name)
    string(TOLOWER ${name} lower)
    add_library(ccb_panel_${lower} INTERFACE)
    add_library(ccb::panel_${lower} ALIAS ccb_panel_${lower})
    set(sources ${CMAKE_CURRENT_SOURCE_DIR}/ui/panels/${name}Panel.cpp)
    foreach(extra ${ARGN})
        list(APPEND sources ${CMAKE_CURRENT_SOURCE_DIR}/ui/panels/${extra}.cpp)
    endforeach()
    target_sources(ccb_panel_${lower} INTERFACE ${sources})
    target_link_libraries(ccb_panel_${lower} INTERFACE ccb_ui ccb_dsp ccb_util juce::juce_dsp)
endfunction()

ccb_add_panel(Tape)
ccb_add_panel(Distortion DistortionScreen)
ccb_add_panel(Comp       CompScreen)
ccb_add_panel(Noise      NoiseScreen)
ccb_add_panel(Delay      EchoDisplay)
ccb_add_panel(Crush)
ccb_add_panel(Filter     FilterScreen)
ccb_add_panel(Reverb     ReverbScreen)

# --- CCB Rack : interface (vue d'ensemble, tranches, utilitaires, vue detaillee) ---
add_library(ccb_rack_ui INTERFACE)
add_library(ccb::rack_ui ALIAS ccb_rack_ui)
target_sources(ccb_rack_ui INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/rack/RackScreen.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/rack/RackSpectrum.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/rack/RackOutput.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/rack/RackLfoUi.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/rack/RackScreens.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/rack/RackStrip.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/rack/RackUtilities.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/rack/RackView.cpp)
target_link_libraries(ccb_rack_ui INTERFACE
    ccb_rack ccb_ui ccb_shaper_ui
    ccb_panel_tape ccb_panel_distortion ccb_panel_comp ccb_panel_noise
    ccb_panel_delay ccb_panel_crush ccb_panel_filter ccb_panel_reverb)
