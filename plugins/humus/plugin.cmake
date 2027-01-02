# Reglages propres a Humus (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Le moteur de son est en C++ pur (src/moteur) : ses tests et son outil de demonstration se passent de JUCE.
add_executable(humus_moteur_tests "${dir}/tests/moteur_tests.cpp")
target_include_directories(humus_moteur_tests PRIVATE "${dir}/src")
set_target_properties(humus_moteur_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME humus_moteur COMMAND humus_moteur_tests)

# Canopee, les effets (src/canopee), en C++ pur aussi. Le futur plugin seul utilisera ce dossier par son chemin.
add_executable(humus_canopee_tests "${dir}/tests/canopee_tests.cpp")
target_include_directories(humus_canopee_tests PRIVATE "${dir}/src")
target_link_libraries(humus_canopee_tests PRIVATE droz::dsp)
set_target_properties(humus_canopee_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME humus_canopee COMMAND humus_canopee_tests)

# Les roles Batterie et FX (src/frappes) jouent avec les voix, les kits, la reverb et l'echo de la Drum Machine, par leur
# chemin (docs/METHODE.md, 4.1) : un changement dans plugins/drum-machine/src/moteur change donc aussi ce plugin.
set(moteur_batterie "${CMAKE_SOURCE_DIR}/plugins/drum-machine/src/moteur")
set(sources_batterie "${moteur_batterie}/Voix.cpp" "${moteur_batterie}/Moteur.cpp" "${moteur_batterie}/Usine.cpp")
target_sources(${cible} PRIVATE ${sources_batterie})
target_include_directories(${cible} PRIVATE "${CMAKE_SOURCE_DIR}/plugins")
add_executable(humus_frappes_tests "${dir}/tests/frappes_tests.cpp" "${dir}/src/frappes/Batterie.cpp" "${dir}/src/frappes/Fx.cpp" ${sources_batterie})
target_include_directories(humus_frappes_tests PRIVATE "${dir}/src" "${CMAKE_SOURCE_DIR}/plugins" "${moteur_batterie}") # le dossier entier : tools/droz.py y lit le partage
target_link_libraries(humus_frappes_tests PRIVATE droz::live droz::dsp)
target_compile_definitions(humus_frappes_tests PRIVATE HUMUS_EMPREINTES="${dir}/tests/empreintes_batterie.txt")
set_target_properties(humus_frappes_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME humus_frappes COMMAND humus_frappes_tests)

# Les sons d'usine dans le plugin : pose, retouche, cadenas, message de Compost, etat, ancien projet.
add_executable(${cible}_sons_tests "${dir}/tests/sons_tests.cpp")
target_link_libraries(${cible}_sons_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_sons_tests PRIVATE HUMUS_REPERTOIRE="${CMAKE_SOURCE_DIR}/plugins/compost/recettes/banque/repertoire.json" HUMUS_VARIANTES="${CMAKE_SOURCE_DIR}/plugins/compost/recettes/banque/variantes.json" $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_sons_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_sons_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_sons COMMAND ${cible}_sons_tests)

# Humus_demo rendus <dossier> : les phrases a ecouter (WAV) et a jouer dans un DAW (MIDI). Humus_demo charge : mesure.
add_executable(${cible}_demo "${dir}/outils/demo.cpp" "${dir}/src/frappes/Batterie.cpp" "${dir}/src/frappes/Fx.cpp" ${sources_batterie})
target_include_directories(${cible}_demo PRIVATE "${dir}/src" "${CMAKE_SOURCE_DIR}/plugins" "${moteur_batterie}")
target_link_libraries(${cible}_demo PRIVATE droz::live droz::dsp)
set_target_properties(${cible}_demo PROPERTIES FOLDER "plugins/${dossier}")

# Les plantes de l'ecran (planches d'herbier du Smithsonian, CC0 : NOTES.md, « La plante »).
juce_add_binary_data(humus_plantes NAMESPACE HumusPlantes HEADER_NAME HumusPlantes.h SOURCES
  "${dir}/plantes/polypode.png"
  "${dir}/plantes/trefle.png"
  "${dir}/plantes/prele.png"
  "${dir}/plantes/sceau.png"
  "${dir}/plantes/capillaire.png"
  "${dir}/plantes/vesce.png"
  "${dir}/plantes/rhinanthe.png"
  "${dir}/plantes/pissenlit.png"
  "${dir}/plantes/graine.png")
set_target_properties(humus_plantes PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
target_link_libraries(${cible} PRIVATE humus_plantes)

# Le moteur au bout d'un tuyau, pour outils/tailler.py : regler un son de Humus d'apres un extrait. Construit a la demande.
add_executable(${cible}_tailler EXCLUDE_FROM_ALL "${dir}/outils/tailler.cpp")
target_include_directories(${cible}_tailler PRIVATE "${dir}/src")
target_link_libraries(${cible}_tailler PRIVATE droz::dsp)
set_target_properties(${cible}_tailler PROPERTIES FOLDER "plugins/${dossier}")

# Le kick de teuf au bout d'un tuyau, pour outils/tailler_kick.py. Construit a la demande.
add_executable(${cible}_tailler_kick EXCLUDE_FROM_ALL "${dir}/outils/tailler_kick.cpp" "${moteur_batterie}/Voix.cpp")
target_include_directories(${cible}_tailler_kick PRIVATE "${dir}/src" "${CMAKE_SOURCE_DIR}/plugins" "${moteur_batterie}")
target_link_libraries(${cible}_tailler_kick PRIVATE droz::live droz::dsp)
set_target_properties(${cible}_tailler_kick PROPERTIES FOLDER "plugins/${dossier}")
