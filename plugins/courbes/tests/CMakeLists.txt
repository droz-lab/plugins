# Tests de l'evolution de Droz Courbes (hors CI : longs, ~2 min). A lancer avant chaque version :
#   cmake -S plugins/courbes/tests -B build-tests -DCMAKE_BUILD_TYPE=Release
#   cmake --build build-tests --target evolution && ./build-tests/evolution
cmake_minimum_required(VERSION 3.25)
project(TestsCourbes LANGUAGES C CXX)
set(DROZ_PLUGINS "courbes;biocycles-fx" CACHE STRING "")
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../../.. droz)
add_executable(evolution evolution.cpp)
target_link_libraries(evolution PRIVATE DrozCourbes droz::dsp)
target_compile_definitions(evolution PRIVATE $<TARGET_PROPERTY:DrozCourbes,COMPILE_DEFINITIONS>)
target_include_directories(evolution PRIVATE $<TARGET_PROPERTY:DrozCourbes,INCLUDE_DIRECTORIES>)

# Capture de demonstration (3 courbes, evolution, quelques mesures jouees) : apercu sortie.png [echelle]
add_executable(apercu apercu.cpp)
target_link_libraries(apercu PRIVATE DrozCourbes droz::dsp)
target_compile_definitions(apercu PRIVATE $<TARGET_PROPERTY:DrozCourbes,COMPILE_DEFINITIONS>)
target_include_directories(apercu PRIVATE $<TARGET_PROPERTY:DrozCourbes,INCLUDE_DIRECTORIES>)

# Biocycles FX (memes sources, BIOCYCLES_FX=1) : le son passe sans chaine et traverse les effets charges.
#   DROZ_VST3_ESSAI=<effet .vst3> ./build-tests/fx
add_executable(fx fx.cpp)
target_link_libraries(fx PRIVATE DrozBiocyclesFx droz::dsp)
target_compile_definitions(fx PRIVATE $<TARGET_PROPERTY:DrozBiocyclesFx,COMPILE_DEFINITIONS>)
target_include_directories(fx PRIVATE $<TARGET_PROPERTY:DrozBiocyclesFx,INCLUDE_DIRECTORIES>)

# Cosmogony : l'energie publiee par Boson ouvre ou referme les courbes.
add_executable(cosmogony cosmogony.cpp)
target_link_libraries(cosmogony PRIVATE DrozCourbes droz::dsp)
target_compile_definitions(cosmogony PRIVATE $<TARGET_PROPERTY:DrozCourbes,COMPILE_DEFINITIONS>)
target_include_directories(cosmogony PRIVATE $<TARGET_PROPERTY:DrozCourbes,INCLUDE_DIRECTORIES>)

# 0.14 : l'Orbiter de la meme piste (energie, grille, drops).
add_executable(orbiter orbiter.cpp)
target_link_libraries(orbiter PRIVATE DrozCourbes droz::dsp)
target_compile_definitions(orbiter PRIVATE $<TARGET_PROPERTY:DrozCourbes,COMPILE_DEFINITIONS>)
target_include_directories(orbiter PRIVATE $<TARGET_PROPERTY:DrozCourbes,INCLUDE_DIRECTORIES>)

# 0.19 : courbes relatives au potard, courbes qui pilotent une autre courbe.
add_executable(relatif relatif.cpp)
target_link_libraries(relatif PRIVATE DrozCourbes droz::dsp)
target_compile_definitions(relatif PRIVATE $<TARGET_PROPERTY:DrozCourbes,COMPILE_DEFINITIONS>)
target_include_directories(relatif PRIVATE $<TARGET_PROPERTY:DrozCourbes,INCLUDE_DIRECTORIES>)
