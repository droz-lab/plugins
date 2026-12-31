# Breath One vient du depot Breath-Plugin- (yoy). Habillage Droz (droz::ui) : rien d'autre a embarquer.

# Tests d'origine (moteur, reperage entre instances, export egal a l'ecoute), lances par ctest avec les tests communs.
add_executable(${cible}_tests_breath "${dir}/tests/Tests.cpp")
target_link_libraries(${cible}_tests_breath PRIVATE ${cible})
target_compile_definitions(${cible}_tests_breath PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_tests_breath PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
add_test(NAME breath-one_tests_breath COMMAND ${cible}_tests_breath)
