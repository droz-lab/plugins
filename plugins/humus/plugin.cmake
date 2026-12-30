# Reglages propres a Humus (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Le moteur de son est en C++ pur (src/moteur) : ses tests et son outil de demonstration se passent de JUCE.
add_executable(humus_moteur_tests "${dir}/tests/moteur_tests.cpp")
target_include_directories(humus_moteur_tests PRIVATE "${dir}/src")
set_target_properties(humus_moteur_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME humus_moteur COMMAND humus_moteur_tests)

# Humus_demo rendus <dossier> : les phrases a ecouter (WAV) et a jouer dans un DAW (MIDI). Humus_demo charge : mesure.
add_executable(${cible}_demo "${dir}/outils/demo.cpp")
target_include_directories(${cible}_demo PRIVATE "${dir}/src")
set_target_properties(${cible}_demo PROPERTIES FOLDER "plugins/${dossier}")
