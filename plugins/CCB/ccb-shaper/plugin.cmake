# Plugin importe de la suite CCB (yoy) : son code est garde tel quel, copie du depot CCB.
# Ce fichier remplace le CMakeLists.txt de CCB dans la chaine Droz : il compile les memes sources dans la
# cible ${cible} (sans les cibles ccb_* de shared/, dont les noms sont les memes dans les trois plugins CCB).
set(ccb_racine "${CMAKE_CURRENT_LIST_DIR}")
set(ccb_src "${ccb_racine}/standalone/CCBShaper/src")
file(GLOB_RECURSE ccb_sources CONFIGURE_DEPENDS "${ccb_racine}/shared/*.cpp" "${ccb_src}/*.cpp")
target_sources(${cible} PRIVATE ${ccb_sources})
target_include_directories(${cible} PRIVATE "${ccb_racine}/shared" "${ccb_src}")
juce_add_binary_data(${cible}_polices_ccb
  NAMESPACE ccb_binary
  SOURCES
    "${ccb_racine}/shared/ui/fonts/ChakraPetch-SemiBold.ttf"
    "${ccb_racine}/shared/ui/fonts/ShareTechMono-Regular.ttf")
set_target_properties(${cible}_polices_ccb PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(${cible} PRIVATE ${cible}_polices_ccb)
set_target_properties(${cible} PROPERTIES JUCE_EDITOR_WANTS_KEYBOARD_FOCUS TRUE) # Ctrl+Z, Ctrl+C / V, Suppr dans la grille

# Tests CCB d'origine (moteur, generateur, etat), lances par ctest avec les tests communs.
juce_add_console_app(${cible}_tests_ccb PRODUCT_NAME "CCB Shaper Tests")
target_sources(${cible}_tests_ccb PRIVATE "${ccb_racine}/standalone/CCBShaper/tests/ShaperTests.cpp" ${ccb_sources})
target_include_directories(${cible}_tests_ccb PRIVATE "${ccb_racine}/shared" "${ccb_src}")
target_compile_definitions(${cible}_tests_ccb PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
  JucePlugin_Name="CCB Shaper" JucePlugin_VersionString="${version}")
target_link_libraries(${cible}_tests_ccb PRIVATE ${cible}_polices_ccb juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags)
add_test(NAME ccb-shaper_tests_ccb COMMAND ${cible}_tests_ccb)
