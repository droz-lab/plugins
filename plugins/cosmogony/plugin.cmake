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

# Grilles generees par le moteur de progressions de Compost (Fx, d'accord le 2026-12-11) : la bibliotheque
# compost::moteur et sa base savoir/ sont utilisees telles quelles depuis plugins/compost, sans copie. Compost
# l'ajoute deja quand il est compile (dossiers parcourus dans l'ordre : compost avant cosmogony) ; seul, on l'ajoute ici.
set(cosmo_compost "${CMAKE_SOURCE_DIR}/plugins/compost")
if(NOT TARGET compost_moteur)
  add_subdirectory("${cosmo_compost}/moteur" "${CMAKE_BINARY_DIR}/compost_moteur")
  set_target_properties(compost_moteur PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()
target_link_libraries(${cible} PRIVATE compost::moteur)
file(GLOB_RECURSE cosmo_savoir CONFIGURE_DEPENDS "${cosmo_compost}/savoir/*.json")
list(SORT cosmo_savoir)
set(cosmo_savoir_noms "")
foreach(f IN LISTS cosmo_savoir)
  file(RELATIVE_PATH relatif "${cosmo_compost}/savoir" "${f}")
  get_filename_component(court "${f}" NAME)
  string(APPEND cosmo_savoir_noms "    { \"${relatif}\", \"${court}\" },\n")
endforeach()
juce_add_binary_data(${cible}_savoir NAMESPACE CosmoSavoir HEADER_NAME CosmoSavoir.h SOURCES ${cosmo_savoir})
set_target_properties(${cible}_savoir PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/cosmo_savoir/CosmoSavoirNoms.h" CONTENT "// Fabrique par plugins/cosmogony/plugin.cmake.
#pragma once
static constexpr const char* cosmoSavoirNoms[][2] = {
${cosmo_savoir_noms}};
" @ONLY)
target_include_directories(${cible} PRIVATE "${CMAKE_BINARY_DIR}/cosmo_savoir")
target_link_libraries(${cible} PRIVATE ${cible}_savoir)
