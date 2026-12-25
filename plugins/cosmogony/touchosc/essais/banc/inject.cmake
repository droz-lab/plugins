# Ajoute le banc a la compilation du depot sans rien y modifier :
#   cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PROJECT_INCLUDE=$PWD/plugins/cosmogony/touchosc/essais/banc/inject.cmake
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR AND NOT BANC_FAIT)
  set(BANC_FAIT ON)
  set(BANC_DIR "${CMAKE_CURRENT_LIST_DIR}")
  cmake_language(DEFER CALL include "${BANC_DIR}/cibles.cmake")
endif()
