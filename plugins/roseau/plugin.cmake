# Reglages propres a Roseau (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Le moteur de son est celui de Humus, par son chemin (docs/METHODE.md, 4.1) : toucher plugins/humus/src/moteur
# relance donc les tests de Roseau.
set(moteur_humus "${CMAKE_SOURCE_DIR}/plugins/humus/src/moteur")
target_include_directories(${cible} PRIVATE "${moteur_humus}")

# Le jeu au souffle est en C++ pur : ses tests et sa demonstration se passent de JUCE.
add_executable(roseau_jeu_tests "${dir}/tests/jeu_tests.cpp")
target_include_directories(roseau_jeu_tests PRIVATE "${dir}/src" "${moteur_humus}")
set_target_properties(roseau_jeu_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME roseau_jeu COMMAND roseau_jeu_tests)

# Roseau_demo rendus <dossier> : la phrase a ecouter, gestes simules, pour chaque son. Roseau_demo charge : mesure.
add_executable(${cible}_demo "${dir}/outils/demo.cpp")
target_include_directories(${cible}_demo PRIVATE "${dir}/src" "${moteur_humus}")
set_target_properties(${cible}_demo PROPERTIES FOLDER "plugins/${dossier}")

# Le roseau de l'ecran (planche d'herbier du Smithsonian, CC0 : NOTES.md, « Le roseau »).
juce_add_binary_data(roseau_planche NAMESPACE RoseauPlanche HEADER_NAME RoseauPlanche.h SOURCES "${dir}/planche/roseau.png")
set_target_properties(roseau_planche PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
target_link_libraries(${cible} PRIVATE roseau_planche)

# Dans le plugin : la fenetre d'un ancien projet, le roseau qui suit le souffle. Avec `captures <dossier>` : l'ecran en jeu.
add_executable(${cible}_plugin_tests "${dir}/tests/plugin_tests.cpp")
target_link_libraries(${cible}_plugin_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_plugin_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_plugin COMMAND ${cible}_plugin_tests)
