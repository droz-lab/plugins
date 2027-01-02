# Reglages propres a Droz Riff (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).
target_compile_definitions(${cible} PRIVATE DROZ_JOUE_SEUL=1) # il joue son riff tant que l'hote avance

# Les modules du CCB Rack, compiles tels quels : reference de Zomban pour les effets (FICHE.md). Jamais copies ni modifies ici.
set(ccb_partage "${CMAKE_SOURCE_DIR}/plugins/CCB/ccb-rack/shared")
set(riff_ccb "")
foreach(f CompModels CompProcessor CrushProcessor DelayProcessor DistortionProcessor EqProcessor MultibandProcessor ReverbProcessor TapeProcessor reverb/HallEngine)
  list(APPEND riff_ccb "${ccb_partage}/dsp/${f}.cpp")
endforeach()
target_sources(${cible} PRIVATE ${riff_ccb})
target_include_directories(${cible} PRIVATE "${ccb_partage}")

# Les motifs contre le banc d'essai, les regles, la lecture, l'evolution, les memoires, Cosmogony, l'etat.
add_executable(${cible}_plugin_tests "${dir}/tests/plugin_tests.cpp")
target_link_libraries(${cible}_plugin_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>
  RIFF_REFERENCE="${dir}/tests/reference.txt")
target_include_directories(${cible}_plugin_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_plugin_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_plugin COMMAND ${cible}_plugin_tests)
