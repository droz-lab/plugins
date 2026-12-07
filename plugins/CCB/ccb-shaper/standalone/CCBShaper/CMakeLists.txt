# CCB Shaper : projet autonome.
#
# Volontairement HORS du CMakeLists.txt racine, de build.yml et du zip de la suite :
# il se compile et se telecharge seul (workflow .github/workflows/shaper.yml).
# Il reutilise seulement le look commun de la suite (shared/ui, shared/util).
#
#   cmake -S standalone/CCBShaper -B build-shaper -DCMAKE_BUILD_TYPE=Release
#   cmake --build build-shaper --config Release
cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Architectures macOS")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Version macOS minimale")

project(CCBShaper VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

option(CCB_SHAPER_TESTS "Construire les tests de CCB Shaper" ON)
set(CCB_FORMATS "VST3" CACHE STRING "Formats a produire (VST3 uniquement pour Shaper)")

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.15
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# Look commun de la suite CCB (bibliotheques INTERFACE : rien n'est compile
# tant qu'une cible ne les utilise pas).
set(CCB_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
add_subdirectory(${CCB_ROOT}/shared ${CMAKE_BINARY_DIR}/ccb_shared)

# --- Coeur : modele de pattern, moteur audio, generateur, banque -------------
add_library(shaper_core INTERFACE)
target_sources(shaper_core INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Pattern.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/ShaperEngine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/Generator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/FactoryBank.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core/PatternStore.cpp)
target_include_directories(shaper_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(shaper_core INTERFACE juce::juce_audio_processors juce::juce_dsp)

# --- Interface -----------------------------------------------------------------
add_library(shaper_ui INTERFACE)
target_sources(shaper_ui INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/GridView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/ShaperScreen.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/SlotBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/ShaperPanel.cpp)
target_link_libraries(shaper_ui INTERFACE shaper_core ccb::ui ccb::util)

# --- Plugin ---------------------------------------------------------------------
juce_add_plugin(CCBShaper
    PRODUCT_NAME              "CCB Shaper"
    COMPANY_NAME              "CCB"
    BUNDLE_ID                 "com.ccb.shaper"
    PLUGIN_MANUFACTURER_CODE  Ccbx      # meme fabricant que la suite
    PLUGIN_CODE               CShp      # unique dans la suite CCB
    FORMATS                   ${CCB_FORMATS}
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE    # Ctrl+Z, Ctrl+C / V, Suppr dans la grille
    VST3_CATEGORIES           Fx Dynamics
    COPY_PLUGIN_AFTER_BUILD   FALSE)

target_sources(CCBShaper PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp)

target_compile_definitions(CCBShaper PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(CCBShaper
    PRIVATE
        shaper_ui
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(CCB_SHAPER_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
