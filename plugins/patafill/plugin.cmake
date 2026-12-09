# Reglages propres a Patafill (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Modules DSP du CCB Rack reutilises tels quels pour la chaine master : EQ 4 bandes, multibande facon OTT, reverb ;
# et son analyseur de spectre (ecran de l'EQ).
# Compiles depuis plugins/CCB/ccb-rack/shared (aucune copie) : une correction la-bas profite a Patafill.
set(patafill_ccb "${CMAKE_SOURCE_DIR}/plugins/CCB/ccb-rack/shared")
target_sources(${cible} PRIVATE
  "${patafill_ccb}/dsp/EqProcessor.cpp"
  "${patafill_ccb}/dsp/MultibandProcessor.cpp"
  "${patafill_ccb}/dsp/ReverbProcessor.cpp"
  "${patafill_ccb}/dsp/reverb/HallEngine.cpp"
  "${patafill_ccb}/ui/rack/RackSpectrum.cpp")
target_include_directories(${cible} PRIVATE "${patafill_ccb}")

# Donnees compilees dans le plugin : kit d'usine (one-shots tires des boucles de yoy, kit/LISEZMOI.md) et
# polices de l'habillage Patafora (SIL OFL, polices/).
# Presets d'usine (presets/<categorie>/*.patafill, faits par yoy avec le kit d'usine) : proposes dans le menu des
# presets, ranges par dossier. Les donnees compilees ne gardent que le nom du fichier : un index (dossier/fichier,
# une ligne par preset) garde la categorie.
file(GLOB patafill_kit CONFIGURE_DEPENDS "${dir}/kit/*.flac")
file(GLOB_RECURSE patafill_presets CONFIGURE_DEPENDS "${dir}/presets/*.patafill")
list(SORT patafill_presets)
set(patafill_index "")
foreach(f IN LISTS patafill_presets)
  file(RELATIVE_PATH r "${dir}/presets" "${f}")
  string(APPEND patafill_index "${r}\n")
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/patafill_presets/index_presets.txt" CONTENT "${patafill_index}" @ONLY)
juce_add_binary_data(patafill_donnees NAMESPACE PatafillDonnees HEADER_NAME PatafillDonnees.h
  SOURCES ${patafill_kit} ${patafill_presets} "${CMAKE_CURRENT_BINARY_DIR}/patafill_presets/index_presets.txt"
  "${dir}/polices/CinzelDecorative-Regular.ttf" "${dir}/polices/Federo-Regular.ttf")
set_target_properties(patafill_donnees PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
target_link_libraries(${cible} PRIVATE patafill_donnees)

# Lecture des MP3 dans le pool (decodeur JUCE), en plus de WAV, AIFF et FLAC.
target_compile_definitions(${cible} PUBLIC JUCE_USE_MP3AUDIOFORMAT=1)

# Tests propres a Patafill (generation, decoupe, rendu hors ligne), lances par ctest avec les tests communs.
add_executable(${cible}_tests "${dir}/tests/tests.cpp")
target_link_libraries(${cible}_tests PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_tests_moteur COMMAND ${cible}_tests)
