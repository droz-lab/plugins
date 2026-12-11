# Reglages propres a Cosmogony (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Cosmogony recoit des commandes en notes MIDI et pourra en renvoyer : le VST3 declare une sortie MIDI.
set_target_properties(${cible} PROPERTIES JUCE_NEEDS_MIDI_OUTPUT TRUE)

# Tests du moteur (ordres quantifies, drops, snapshots), en C++ pur.
add_executable(${cible}_moteur_tests "${dir}/tests/moteur_tests.cpp")
target_include_directories(${cible}_moteur_tests PRIVATE "${dir}/src")
target_link_libraries(${cible}_moteur_tests PRIVATE droz::live)
target_compile_features(${cible}_moteur_tests PRIVATE cxx_std_20)
set_target_properties(${cible}_moteur_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_moteur COMMAND ${cible}_moteur_tests)

# Tests du plugin entier (commandes MIDI, OSC, etat), avec JUCE.
add_executable(${cible}_plugin_tests "${dir}/tests/plugin_tests.cpp")
target_link_libraries(${cible}_plugin_tests PRIVATE ${cible})
target_compile_definitions(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_plugin_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_plugin COMMAND ${cible}_plugin_tests)
