# Derive : outil d'apercu (captures avec du son), seulement a la demande. Rien ne change pour le plugin.
option(DERIVE_APERCU "Compiler Derive_apercu (captures de la fenetre avec du son)" OFF)
if(DERIVE_APERCU)
  add_executable(${cible}_apercu "${dir}/tools/apercu.cpp")
  target_link_libraries(${cible}_apercu PRIVATE ${cible})
  target_compile_definitions(${cible}_apercu PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
  target_include_directories(${cible}_apercu PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
endif()

# Test des quartiers (moteur seul, sans JUCE) : lance par ctest avec les tests communs.
add_executable(${cible}_quartiers "${dir}/tools/quartiers.cpp")
target_include_directories(${cible}_quartiers PRIVATE "${dir}/src")
target_compile_features(${cible}_quartiers PRIVATE cxx_std_17)
add_test(NAME ${dossier}_quartiers COMMAND ${cible}_quartiers)
