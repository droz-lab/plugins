# Briques du live, C++ pur, sans JUCE : Boson (etat commun et evenements entre plugins, en memoire partagee),
# OSC minimal, dossier de live (Universe), moteur de courbes de Biocycles, Pulsar (gestes enregistres qui bouclent).
add_library(droz_live STATIC src/lien.cpp src/univers.cpp src/bibliotheque.cpp)
add_library(droz::live ALIAS droz_live)
target_include_directories(droz_live PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(droz_live PUBLIC cxx_std_20)
set_target_properties(droz_live PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(UNIX AND NOT APPLE)
  target_link_libraries(droz_live PUBLIC rt)
endif()

add_executable(droz_live_tests tests/tests.cpp)
target_link_libraries(droz_live_tests PRIVATE droz::live)
add_test(NAME droz_live_tests COMMAND droz_live_tests)
