# Reglages propres a la Drum Machine (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).
# Le sequenceur : le Drum Sequencer lui-meme, par son chemin (docs/METHODE.md, 4.1). src/sequenceur/ inclut ses fichiers
# sous un autre nom de classe. Un changement dans plugins/drum-sequencer/src/ change donc aussi ce plugin.
if(NOT MSVC) # le moteur du sequenceur joue exactement les memes patterns partout
  file(GLOB sourcesDs CONFIGURE_DEPENDS "${dir}/src/sequenceur/*.cpp")
  set_source_files_properties(${sourcesDs} PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
endif()
set_target_properties(${cible} PROPERTIES JUCE_NEEDS_MIDI_OUTPUT TRUE) # l'option « Sortie MIDI »
target_compile_definitions(${cible} PRIVATE DROZ_JOUE_SEUL=1) # tests communs : le silence se mesure apres l'arret de la lecture

# La snare de YoY : Droz Snare lui-meme, par son chemin (docs/METHODE.md, 4.1). Un changement dans plugins/snare/src/ change
# donc aussi ce plugin. Ses fichiers portent les memes noms que les notres (moteur/Types.h) : chacun se compile avec les
# dossiers de la snare en tete, et src/yoy/SnareYoy.h est la seule porte entre les deux.
set(yoy_snare "${CMAKE_SOURCE_DIR}/plugins/snare")
set(yoy_ccb "${CMAKE_SOURCE_DIR}/plugins/CCB/ccb-rack/shared")
file(GLOB yoy_sources CONFIGURE_DEPENDS "${yoy_snare}/src/modele/*.cpp" "${yoy_snare}/src/moteur/*.cpp"
  "${yoy_snare}/src/master/*.cpp" "${yoy_snare}/src/vue/*.cpp" "${yoy_snare}/src/plugin/*.cpp")
list(APPEND yoy_sources
  "${yoy_ccb}/dsp/EqProcessor.cpp" "${yoy_ccb}/dsp/MultibandProcessor.cpp" "${yoy_ccb}/dsp/ReverbProcessor.cpp"
  "${yoy_ccb}/dsp/reverb/HallEngine.cpp" "${yoy_ccb}/ui/rack/RackSpectrum.cpp")
set_property(SOURCE ${yoy_sources} "${dir}/src/yoy/SnareYoy.cpp" APPEND PROPERTY INCLUDE_DIRECTORIES "${yoy_snare}/src" "${yoy_ccb}")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  set_property(SOURCE ${yoy_sources} APPEND PROPERTY COMPILE_OPTIONS "-ffp-contract=off")
endif()
target_sources(${cible} PRIVATE ${yoy_sources})
target_compile_definitions(${cible} PUBLIC JUCE_USE_MP3AUDIOFORMAT=1)
file(GLOB yoy_sons CONFIGURE_DEPENDS "${yoy_snare}/sons-usine/*.wav")
list(SORT yoy_sons)
juce_add_binary_data(${cible}_sons_yoy NAMESPACE SnareUsine HEADER_NAME SnareUsine.h SOURCES ${yoy_sons})
set_target_properties(${cible}_sons_yoy PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
target_link_libraries(${cible} PRIVATE ${cible}_sons_yoy)

# Tests du plugin entier. Le meme programme rend les kits sur un groove : <cible>_tests rendus <dossier> [kit].
add_executable(${cible}_tests "${dir}/tests/tests.cpp" "${dir}/tests/tests_fusion.cpp")
target_link_libraries(${cible}_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_plugin COMMAND ${cible}_tests)
