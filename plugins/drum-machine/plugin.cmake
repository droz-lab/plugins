# Reglages propres a la Drum Machine (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).
# Le sequenceur : le Drum Sequencer lui-meme, par son chemin (docs/METHODE.md, 4.1). src/sequenceur/ inclut ses fichiers
# sous un autre nom de classe. Un changement dans plugins/drum-sequencer/src/ change donc aussi ce plugin.
if(NOT MSVC) # le moteur du sequenceur joue exactement les memes patterns partout
  file(GLOB sourcesDs CONFIGURE_DEPENDS "${dir}/src/sequenceur/*.cpp")
  set_source_files_properties(${sourcesDs} PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
endif()
set_target_properties(${cible} PROPERTIES JUCE_NEEDS_MIDI_OUTPUT TRUE) # l'option « Sortie MIDI »
target_compile_definitions(${cible} PRIVATE DROZ_JOUE_SEUL=1) # tests communs : le silence se mesure apres l'arret de la lecture

# Tests du plugin entier. Le meme programme rend les kits sur un groove : <cible>_tests rendus <dossier> [kit].
add_executable(${cible}_tests "${dir}/tests/tests.cpp" "${dir}/tests/tests_fusion.cpp")
target_link_libraries(${cible}_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_plugin COMMAND ${cible}_tests)
