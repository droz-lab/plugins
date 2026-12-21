# Reglages propres a Orbiter (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Generateur MIDI : le VST3 doit declarer une sortie MIDI (docs/PIEGES.md, MIDI).
set_target_properties(${cible} PROPERTIES JUCE_NEEDS_MIDI_OUTPUT TRUE)

# Moteur de Compost (Fx), lie tel quel, jamais copie ni modifie (FICHE.md, decision de Zomban du 12/12).
# Compost l'ajoute deja quand il est declare avant nous ; sinon on l'ajoute ici.
set(compost_dir "${CMAKE_SOURCE_DIR}/plugins/compost")
if(NOT TARGET compost_moteur)
  add_subdirectory("${compost_dir}/moteur" "${CMAKE_BINARY_DIR}/compost_moteur")
  set_target_properties(compost_moteur PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()
target_link_libraries(${cible} PRIVATE compost::moteur droz::gen)

# La base savoir/ de Compost, embarquee comme Compost le fait (meme table de noms relatifs).
file(GLOB_RECURSE orbiter_savoir CONFIGURE_DEPENDS "${compost_dir}/savoir/*.json")
list(SORT orbiter_savoir)
set(orbiter_savoir_noms "")
foreach(f IN LISTS orbiter_savoir)
  file(RELATIVE_PATH relatif "${compost_dir}/savoir" "${f}")
  get_filename_component(court "${f}" NAME)
  string(APPEND orbiter_savoir_noms "    { \"${relatif}\", \"${court}\" },\n")
endforeach()
juce_add_binary_data(${cible}_savoir NAMESPACE GenSavoir HEADER_NAME GenSavoir.h SOURCES ${orbiter_savoir})
set_target_properties(${cible}_savoir PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/orbiter_savoir/GenSavoirNoms.h" CONTENT "// Fabrique par plugins/orbiter/plugin.cmake : nom relatif a la base, nom du fichier embarque.
#pragma once
static constexpr const char* genSavoirNoms[][2] = {
${orbiter_savoir_noms}};
" @ONLY)
target_include_directories(${cible} PRIVATE "${CMAKE_BINARY_DIR}/orbiter_savoir")
target_link_libraries(${cible} PRIVATE ${cible}_savoir)

# Tests du plugin entier : composition des 8 roles, re-realisation sur une autre grille, note-off, determinisme.
add_executable(${cible}_plugin_tests "${dir}/tests/plugin_tests.cpp")
target_link_libraries(${cible}_plugin_tests PRIVATE ${cible} droz::dsp compost::moteur)
target_compile_definitions(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_plugin_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_plugin COMMAND ${cible}_plugin_tests)
if(MSVC)
  target_link_options(${cible}_plugin_tests PRIVATE "/STACK:8388608")
endif()

# ESSAI TEMPORAIRE (21/12, branche de debug, ne pas fusionner) : Orbiter + Biocycles charges ensemble sur la meme piste.
if(TARGET DrozCourbes)
  add_executable(orbiter_hote_lien "${dir}/tests/hote_lien.cpp")
  target_link_libraries(orbiter_hote_lien PRIVATE juce::juce_audio_processors juce::juce_gui_basics droz::live)
  target_compile_definitions(orbiter_hote_lien PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_STANDALONE_APPLICATION=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0 JUCE_MODAL_LOOPS_PERMITTED=1)
  add_test(NAME orbiter_hote_lien COMMAND orbiter_hote_lien "${CMAKE_BINARY_DIR}/Orbiter_artefacts/Release/VST3/Droz Orbiter.vst3" "${CMAKE_BINARY_DIR}/DrozCourbes_artefacts/Release/VST3/Droz Biocycles.vst3")
  set_tests_properties(orbiter_hote_lien PROPERTIES TIMEOUT 120)
endif()
