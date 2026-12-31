# Reglages propres a Canopee (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Les effets, leurs doses et la liste des presets sont ceux de Humus, par leur chemin (docs/METHODE.md, 4.1) : toucher
# plugins/humus/src relance donc les tests de Canopee.
set(sources_humus "${CMAKE_SOURCE_DIR}/plugins/humus/src")
target_include_directories(${cible} PRIVATE "${sources_humus}")

# Les huit branches de l'ecran (planches d'herbier du Smithsonian, CC0 : NOTES.md, « Les arbres »).
juce_add_binary_data(canopee_arbres NAMESPACE CanopeeArbres HEADER_NAME CanopeeArbres.h SOURCES
  "${dir}/arbres/chene.png"
  "${dir}/arbres/erable.png"
  "${dir}/arbres/hetre.png"
  "${dir}/arbres/tremble.png"
  "${dir}/arbres/bouleau.png"
  "${dir}/arbres/ginkgo.png"
  "${dir}/arbres/saule.png"
  "${dir}/arbres/sequoia.png")
set_target_properties(canopee_arbres PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
target_link_libraries(${cible} PRIVATE canopee_arbres)

# Dans le plugin : role devine, presets, « Avant », piste de retour, kick recu par Boson, etat.
add_executable(${cible}_plugin_tests "${dir}/tests/plugin_tests.cpp")
target_link_libraries(${cible}_plugin_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_plugin_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_plugin COMMAND ${cible}_plugin_tests)

# Les jeunes arbres et le mode Mix, sans le plugin.
add_executable(${dossier}_arbres_tests "${dir}/tests/arbres_tests.cpp")
target_link_libraries(${dossier}_arbres_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${dossier}_arbres_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${dossier}_arbres_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES> "${dir}/src")
set_target_properties(${dossier}_arbres_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_arbres COMMAND ${dossier}_arbres_tests)

# Meme arithmetique partout (pas de multiplication-addition fusionnee) : sinon un potard au milieu se lit a 0,0000015 au
# lieu de 0, et un effet a zero n'est plus muet au bit pres. Vu sous Linux le 31/12/2026 (NOTES.md).
foreach(t ${cible} ${cible}_plugin_tests ${dossier}_arbres_tests)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${t} PRIVATE -ffp-contract=off)
  endif()
endforeach()
