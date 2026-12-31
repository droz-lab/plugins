# Habillage commun des interfaces (couleurs, polices, controles, en-tete). Depend de JUCE : en-tetes seulement.
# Regle complete : docs/HABILLAGE.md.

# Polices du site drozrecordz.com (SIL OFL, licences a cote des fichiers) et logo Droz. Chemins absolus : juce_add_binary_data l'exige.
juce_add_binary_data(droz_ui_polices
  NAMESPACE DrozPolices
  HEADER_NAME DrozPolices.h
  SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/polices/LexendExa-SemiBold.ttf"
    "${CMAKE_CURRENT_SOURCE_DIR}/polices/HankenGrotesk-Medium.ttf"
    "${CMAKE_CURRENT_SOURCE_DIR}/images/droz-logo.png"
    "${CMAKE_CURRENT_SOURCE_DIR}/images/fond-tableau.jpg")
set_target_properties(droz_ui_polices PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "libs")

add_library(droz_ui INTERFACE)
add_library(droz::ui ALIAS droz_ui)
target_include_directories(droz_ui INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(droz_ui INTERFACE droz_ui_polices)

# Planche de tous les controles, pour regler l'habillage sans ouvrir de DAW :
#   cmake -S . -B build -DDROZ_PLANCHE=ON && cmake --build build --target droz_ui_planche droz_ui_planche_vegetal droz_ui_planche_terre
#   xvfb-run -a build/.../droz_ui_planche docs/habillage.png     (xvfb-run : Linux seulement)
#   xvfb-run -a build/.../droz_ui_planche docs/habillage-serie.png --serie   (controles de la serie du live)
#   xvfb-run -a build/.../droz_ui_planche docs/habillage-fond.png --fond     (fond tire des tableaux, sable, papier)
#   xvfb-run -a build/.../droz_ui_planche_vegetal docs/habillage-vegetal.png  (habillage vegetal : Humus)
#   xvfb-run -a build/.../droz_ui_planche_terre docs/habillage-terre.png  (habillage terre : Compost)
option(DROZ_PLANCHE "Compiler la planche de l'habillage (droz_ui_planche)" OFF)
if(DROZ_PLANCHE)
  foreach(planche IN ITEMS droz_ui_planche droz_ui_planche_vegetal droz_ui_planche_terre)
    juce_add_console_app(${planche} PRODUCT_NAME "${planche}")
    target_sources(${planche} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/planche/planche.cpp")
    target_compile_definitions(${planche} PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(${planche} PRIVATE droz::ui juce::juce_gui_basics juce::juce_audio_processors
      PUBLIC juce::juce_recommended_config_flags)
    set_target_properties(${planche} PROPERTIES FOLDER "libs")
  endforeach()
  target_compile_definitions(droz_ui_planche_vegetal PRIVATE DROZ_UI_VEGETAL=1)
  target_compile_definitions(droz_ui_planche_terre PRIVATE DROZ_UI_VEGETAL=1 DROZ_UI_TERRE=1)
endif()
