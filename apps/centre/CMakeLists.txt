# Droz Software Center : l'appli Windows et Mac qui installe, met a jour et desinstalle les plugins Droz.
# Spec : apps/centre/NOTES.md. Compilee seulement a la demande : -DDROZ_CENTRE=ON.
# Linux : elle compile aussi, pour les captures de l'interface et l'essai sans fenetre (pas de reseau https). Elle y suit
# le chemin du Mac (un zip par plugin), ce qui permet de l'essayer sans Mac.

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/app.json" centre_meta)
string(JSON centre_version GET "${centre_meta}" version)

juce_add_gui_app(DrozSoftwareCenter
  PRODUCT_NAME "DrozSoftwareCenter"
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icone.png"
  VERSION "${centre_version}"
  COMPANY_NAME "Droz")

target_sources(DrozSoftwareCenter PRIVATE
  src/Main.cpp
  src/Moteur.cpp
  src/Systeme.cpp
  src/Vignettes.cpp
  src/Essai.cpp)
target_include_directories(DrozSoftwareCenter PRIVATE src)
target_compile_definitions(DrozSoftwareCenter PRIVATE
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_REPORT_APP_USAGE=0
  JUCE_APPLICATION_NAME_STRING="Droz Software Center"
  JUCE_APPLICATION_VERSION_STRING="${centre_version}"
  DROZ_CENTRE_VERSION="${centre_version}")
target_link_libraries(DrozSoftwareCenter
  PRIVATE
    droz::ui
    juce::juce_gui_basics
    juce::juce_cryptography
    juce::juce_data_structures
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
if(WIN32)
  target_link_libraries(DrozSoftwareCenter PRIVATE Rstrtmgr)
endif()
# Fond de la fenetre : un tableau de Clara. Sans le fichier, l'appli compile quand meme, sur le fond uni.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/fond.jpg")
  juce_add_binary_data(centre_images
    NAMESPACE CentreImages
    HEADER_NAME CentreImages.h
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/fond.jpg")
  set_target_properties(centre_images PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "apps")
  target_link_libraries(DrozSoftwareCenter PRIVATE centre_images)
  target_compile_definitions(DrozSoftwareCenter PRIVATE DROZ_CENTRE_FOND=1)
else()
  message(STATUS "Droz Software Center : pas de fond.jpg, fond uni")
  target_compile_definitions(DrozSoftwareCenter PRIVATE DROZ_CENTRE_FOND=0)
endif()
set_target_properties(DrozSoftwareCenter PROPERTIES FOLDER "apps")
