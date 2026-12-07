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
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/reverb/HallEngine.cpp)
target_include_directories(ccb_dsp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ccb_dsp INTERFACE
    ccb_util
    juce::juce_dsp
    juce::juce_audio_processors)

# --- CCB Granular : projet a part dans l'ecosysteme CCB (pas une brique du Rack) ---
# Moteur de grains, samples, warp. Utilise CCB Filter (ccb_dsp) en fin de chaine.
add_library(ccb_granular INTERFACE)
add_library(ccb::granular ALIAS ccb_granular)
target_sources(ccb_granular INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/granular/GranularParams.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/granular/GranularSample.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/granular/GranularEngine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/granular/GranularWarp.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/granular/GranularTonal.cpp
    # Multibande repris tel quel du CCB Rack (branche claude/sharp-cerf-0wawb0) :
    # a la fusion avec le Rack, ces deux fichiers passeront dans ccb_dsp.
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/EqProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dsp/MultibandProcessor.cpp)
target_link_libraries(ccb_granular INTERFACE ccb_dsp juce::juce_audio_formats)
# Charge aussi les MP3 (decodeur de JUCE).
target_compile_definitions(ccb_granular INTERFACE JUCE_USE_MP3AUDIOFORMAT=1)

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

ccb_add_panel(Tape       TapeScreen)
ccb_add_panel(Distortion DistortionScreen)
ccb_add_panel(Comp       CompScreen)
ccb_add_panel(Noise      NoiseScreen)
ccb_add_panel(Delay      EchoDisplay)
ccb_add_panel(Crush)
ccb_add_panel(Filter     FilterScreen)
ccb_add_panel(Reverb     ReverbScreen)
