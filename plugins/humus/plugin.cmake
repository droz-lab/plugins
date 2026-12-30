# Reglages propres a Humus (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Le moteur de son est en C++ pur (src/moteur) : ses tests et son outil de demonstration se passent de JUCE.
add_executable(humus_moteur_tests "${dir}/tests/moteur_tests.cpp")
target_include_directories(humus_moteur_tests PRIVATE "${dir}/src")
set_target_properties(humus_moteur_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME humus_moteur COMMAND humus_moteur_tests)

# Les sons d'usine dans le plugin : pose, retouche, cadenas, message de Compost, etat, ancien projet.
add_executable(${cible}_sons_tests "${dir}/tests/sons_tests.cpp")
target_link_libraries(${cible}_sons_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_sons_tests PRIVATE HUMUS_REPERTOIRE="${CMAKE_SOURCE_DIR}/plugins/compost/recettes/banque/repertoire.json" $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_sons_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_sons_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_sons COMMAND ${cible}_sons_tests)

# Humus_demo rendus <dossier> : les phrases a ecouter (WAV) et a jouer dans un DAW (MIDI). Humus_demo charge : mesure.
add_executable(${cible}_demo "${dir}/outils/demo.cpp")
target_include_directories(${cible}_demo PRIVATE "${dir}/src")
set_target_properties(${cible}_demo PROPERTIES FOLDER "plugins/${dossier}")
