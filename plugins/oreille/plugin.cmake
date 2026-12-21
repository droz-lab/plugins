# Reglages propres a Oreille (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Tests de l'analyse (note, chroma, attaques, placement, silence), en C++ pur.
add_executable(${cible}_analyse_tests "${dir}/tests/analyse_tests.cpp")
target_include_directories(${cible}_analyse_tests PRIVATE "${dir}/src")
target_link_libraries(${cible}_analyse_tests PRIVATE droz::live)
target_compile_features(${cible}_analyse_tests PRIVATE cxx_std_20)
set_target_properties(${cible}_analyse_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_analyse COMMAND ${cible}_analyse_tests)

# Tests du plugin entier (son identique, publication vers Cosmogony), avec JUCE.
add_executable(${cible}_plugin_tests "${dir}/tests/plugin_tests.cpp")
target_link_libraries(${cible}_plugin_tests PRIVATE ${cible})
target_compile_definitions(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_plugin_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_plugin COMMAND ${cible}_plugin_tests)
