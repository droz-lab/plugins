# Reglages propres a Droz Transi (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Raccourcis clavier (Ctrl+Z, Suppr, B...) : l'editeur doit pouvoir prendre le clavier. Les autres touches vont a l'hote.
set_target_properties(${cible} PROPERTIES JUCE_EDITOR_WANTS_KEYBOARD_FOCUS TRUE)

# Samples MP3 (WAV, AIFF et FLAC sont deja lus par JUCE).
target_compile_definitions(${cible} PUBLIC JUCE_USE_MP3AUDIOFORMAT=1)

# Effets : les modules du CCB Rack (yoy), compiles tels quels depuis leur dossier.
set(transi_ccb "${CMAKE_SOURCE_DIR}/plugins/CCB/ccb-rack/shared")
target_sources(${cible} PRIVATE
  "${transi_ccb}/dsp/FilterProcessor.cpp"
  "${transi_ccb}/dsp/CrushProcessor.cpp"
  "${transi_ccb}/dsp/DistortionProcessor.cpp"
  "${transi_ccb}/dsp/MultibandProcessor.cpp"
  "${transi_ccb}/dsp/EqProcessor.cpp"  # le multibande se sert de ses filtres
  "${transi_ccb}/dsp/CompModels.cpp"
  "${transi_ccb}/dsp/CompProcessor.cpp"
  "${transi_ccb}/dsp/DelayProcessor.cpp"
  "${transi_ccb}/dsp/ReverbProcessor.cpp"
  "${transi_ccb}/dsp/reverb/HallEngine.cpp")
target_include_directories(${cible} PRIVATE "${transi_ccb}")

# Sons d'usine : enregistres ou fabriques par yoy et pour ce plugin, voir sons-usine/LISEZMOI.md.
file(GLOB transi_usine CONFIGURE_DEPENDS "${dir}/sons-usine/*.flac")
# Presets d'usine faits dans le plugin par yoy (les autres sont dans src/modele/PresetsUsine.h).
file(GLOB transi_presets CONFIGURE_DEPENDS "${dir}/presets-usine/*.transi")
list(APPEND transi_usine ${transi_presets})
list(SORT transi_usine)
juce_add_binary_data(${cible}_usine NAMESPACE TransiUsine HEADER_NAME TransiUsine.h SOURCES ${transi_usine})
set_target_properties(${cible}_usine PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
target_link_libraries(${cible} PRIVATE ${cible}_usine)

# Tests propres au plugin : modele et randoms, moteur, etat. Trois parties independantes, lancees ensemble par ctest -j.
add_executable(${cible}_tests_transi "${dir}/tests/tests.cpp")
target_link_libraries(${cible}_tests_transi PRIVATE ${cible} droz::dsp)
target_compile_definitions(${cible}_tests_transi PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_tests_transi PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_tests_transi PROPERTIES FOLDER "plugins/${dossier}")
foreach(partie modele moteur plugin)
  add_test(NAME ${dossier}_${partie} COMMAND ${cible}_tests_transi ${partie})
endforeach()

# Meme arithmetique partout (pas de multiplication-addition fusionnee) : meme rendu d'une machine a l'autre.
foreach(t ${cible} ${cible}_tests_transi)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${t} PRIVATE -ffp-contract=off)
  endif()
endforeach()
