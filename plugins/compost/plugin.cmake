# Reglages propres a Compost (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Generateur MIDI : le VST3 doit declarer une sortie MIDI (docs/PIEGES.md, MIDI).
set_target_properties(${cible} PROPERTIES JUCE_NEEDS_MIDI_OUTPUT TRUE)

# Tests du plugin entier : note-off, taille de bloc, arret, saut, chef et pupitre.
add_executable(${cible}_routage_tests "${dir}/tests/routage_tests.cpp")
target_link_libraries(${cible}_routage_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_routage_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_routage_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_routage_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_routage COMMAND ${cible}_routage_tests)

# Moteur de theorie (palier 1) : bibliotheque sans JUCE, pas encore liee au plugin. Ses tests tournent ici.
add_subdirectory("${dir}/moteur" "${CMAKE_BINARY_DIR}/compost_moteur")
