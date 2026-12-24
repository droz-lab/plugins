# Reglages propres a la Drum Machine (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).
# Tests du plugin entier. Le meme programme rend les kits sur un groove : <cible>_tests rendus <dossier> [kit].
add_executable(${cible}_tests "${dir}/tests/tests.cpp")
target_link_libraries(${cible}_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_plugin COMMAND ${cible}_tests)
