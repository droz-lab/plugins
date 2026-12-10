# Derive : outil d'apercu (captures avec du son), seulement a la demande. Rien ne change pour le plugin.
option(DERIVE_APERCU "Compiler Derive_apercu (captures de la fenetre avec du son)" OFF)
if(DERIVE_APERCU)
  add_executable(${cible}_apercu "${dir}/tools/apercu.cpp")
  target_link_libraries(${cible}_apercu PRIVATE ${cible})
  target_compile_definitions(${cible}_apercu PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
  target_include_directories(${cible}_apercu PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
endif()
