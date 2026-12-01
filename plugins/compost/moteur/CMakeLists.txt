# Moteur de theorie de Compost : C++20 pur, sans JUCE.
# Seul :   cmake -S plugins/compost/moteur -B build-moteur && cmake --build build-moteur && ctest --test-dir build-moteur
# Dans le depot : inclus par plugins/compost/plugin.cmake, ses tests tournent avec ceux du plugin.
cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(CompostMoteur VERSION 0.1.0 LANGUAGES CXX)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
  if(MSVC)
    add_compile_options(/utf-8)
  endif()
  enable_testing()
endif()

include(FetchContent)
# choc (Tracktion, licence ISC) : JSON, puis fichiers MIDI a l'etape 6. En-tetes seuls, fige a un commit.
# Pour reutiliser une copie locale : -DFETCHCONTENT_SOURCE_DIR_CHOC=/chemin/vers/choc
FetchContent_Declare(choc
  GIT_REPOSITORY https://github.com/Tracktion/choc.git
  GIT_TAG 8af031c2ba4f5723f4b0a5ca14e0b4984af15b0e
  SOURCE_SUBDIR aucun) # pas de CMake a lancer chez choc
FetchContent_MakeAvailable(choc)

add_library(compost_moteur STATIC
  src/savoir.cpp
  include/compost/savoir.h
  include/compost/version.h)
add_library(compost::moteur ALIAS compost_moteur)
target_include_directories(compost_moteur PUBLIC include)
target_include_directories(compost_moteur SYSTEM PRIVATE "${choc_SOURCE_DIR}")
target_compile_features(compost_moteur PUBLIC cxx_std_20)
if(MSVC)
  target_compile_options(compost_moteur PRIVATE /W4)
else()
  target_compile_options(compost_moteur PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()
set_target_properties(compost_moteur PROPERTIES FOLDER "plugins/compost")

add_executable(compost_moteur_tests tests/savoir_tests.cpp)
target_link_libraries(compost_moteur_tests PRIVATE compost::moteur)
set_target_properties(compost_moteur_tests PROPERTIES FOLDER "plugins/compost")
# Le test recoit ses dossiers en arguments : les exemples, puis la vraie base.
add_test(NAME compost_moteur
  COMMAND compost_moteur_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/donnees" "${CMAKE_CURRENT_SOURCE_DIR}/../savoir")
