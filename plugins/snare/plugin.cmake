# Reglages propres a Droz Snare (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Raccourcis clavier (Ctrl+Z, Suppr, 1 a 7) : l'editeur doit pouvoir prendre le clavier. Les autres touches
# sont rendues a l'hote (keyPressed renvoie false).
set_target_properties(${cible} PROPERTIES JUCE_EDITOR_WANTS_KEYBOARD_FOCUS TRUE)

# Samples MP3 (WAV, AIFF et FLAC sont deja lus par JUCE).
target_compile_definitions(${cible} PUBLIC JUCE_USE_MP3AUDIOFORMAT=1)

# Chaine master : quatre modules du CCB Rack (yoy), compiles tels quels depuis plugins/CCB/ccb-rack/shared,
# sans leur interface (les panneaux sont faits avec droz::ui). Version de ccb-rack, pas celle de ccb-granular.
set(snare_ccb "${CMAKE_SOURCE_DIR}/plugins/CCB/ccb-rack/shared")
target_sources(${cible} PRIVATE
  "${snare_ccb}/dsp/EqProcessor.cpp"
  "${snare_ccb}/dsp/DistortionProcessor.cpp"
  "${snare_ccb}/dsp/CompProcessor.cpp"
  "${snare_ccb}/dsp/CompModels.cpp"
  "${snare_ccb}/dsp/ReverbProcessor.cpp"
  "${snare_ccb}/dsp/reverb/HallEngine.cpp")
target_include_directories(${cible} PRIVATE "${snare_ccb}")

# Sons de test fabriques par synthese (outils/sons_test.py), embarques : dossier "Sons de test" de la Bibliotheque.
file(GLOB snare_sons CONFIGURE_DEPENDS "${dir}/sons-test/*.wav")
list(SORT snare_sons)
juce_add_binary_data(${cible}_sons NAMESPACE SnareSons HEADER_NAME SnareSons.h SOURCES ${snare_sons})
set_target_properties(${cible}_sons PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
target_link_libraries(${cible} PRIVATE ${cible}_sons)

# Tests du moteur, en C++ pur (sans JUCE) : zones, fondus, defilement, phase, SYNTH, clics, repetabilite.
add_executable(${cible}_moteur_tests "${dir}/tests/moteur_tests.cpp" "${dir}/src/moteur/Moteur.cpp" "${dir}/src/moteur/Analyse.cpp")
target_include_directories(${cible}_moteur_tests PRIVATE "${dir}/src")
target_link_libraries(${cible}_moteur_tests PRIVATE droz::dsp)
target_compile_features(${cible}_moteur_tests PRIVATE cxx_std_20)
set_target_properties(${cible}_moteur_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_moteur COMMAND ${cible}_moteur_tests)

# Tests du plugin entier (ecran et export = son joue, etat sans fichier d'origine, charge), et rendus WAV.
add_executable(${cible}_plugin_tests "${dir}/tests/plugin_tests.cpp")
target_link_libraries(${cible}_plugin_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_plugin_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_plugin COMMAND ${cible}_plugin_tests)

# Meme arithmetique partout (pas de multiplication-addition fusionnee) : le rendu reste identique d'une machine a l'autre.
foreach(t ${cible} ${cible}_moteur_tests ${cible}_plugin_tests)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${t} PRIVATE -ffp-contract=off)
  endif()
endforeach()
