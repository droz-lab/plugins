# Droz Pre-Silence : appli Windows annexe (hors Droz Software Center) qui ajoute un silence avant l'audio d'un WAV.
# Fiche : apps/presilence/FICHE.md. Compilee seulement a la demande : -DDROZ_PRESILENCE=ON.
# Linux : elle compile aussi, pour l'essai automatique et les captures de la fenetre.

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/app.json" presilence_meta)
string(JSON presilence_version GET "${presilence_meta}" version)

# r8brain-free-src (Aleksey Vaneev, licence MIT), fige a la version 6.5 : reechantillonnage de qualite mastering.
include(FetchContent)
FetchContent_Declare(r8brain
  GIT_REPOSITORY https://github.com/avaneev/r8brain-free-src.git
  GIT_TAG 3c930bf6825c0cfea4a813210c83b1a650c820b5) # version-6.5
FetchContent_GetProperties(r8brain)
if(NOT r8brain_POPULATED)
  FetchContent_Populate(r8brain)
endif()
add_library(presilence_r8brain STATIC "${r8brain_SOURCE_DIR}/r8bbase.cpp")
target_include_directories(presilence_r8brain SYSTEM PUBLIC "${r8brain_SOURCE_DIR}")
set_target_properties(presilence_r8brain PROPERTIES FOLDER "apps")

# Le moteur (lecture, conversion, silence, ecriture), sans fenetre : partage par l'appli et l'essai.
set(presilence_moteur "${CMAKE_CURRENT_SOURCE_DIR}/src/Moteur.cpp")

juce_add_gui_app(DrozPreSilence
  PRODUCT_NAME "DrozPreSilence"
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/../centre/icone.png"
  VERSION "${presilence_version}"
  COMPANY_NAME "Droz")
target_sources(DrozPreSilence PRIVATE src/Main.cpp ${presilence_moteur})
target_include_directories(DrozPreSilence PRIVATE src)
target_compile_definitions(DrozPreSilence PRIVATE
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_REPORT_APP_USAGE=0
  JUCE_APPLICATION_NAME_STRING="Droz Pre-Silence"
  JUCE_APPLICATION_VERSION_STRING="${presilence_version}"
  DROZ_PRESILENCE_VERSION="${presilence_version}")
target_link_libraries(DrozPreSilence
  PRIVATE
    presilence_r8brain
    droz::ui
    juce::juce_gui_basics
    juce::juce_audio_formats
    juce::juce_data_structures
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
set_target_properties(DrozPreSilence PROPERTIES FOLDER "apps")

# Essai automatique, sans fenetre : fabrique des WAV, les traite, relit et compare. Lance par ctest.
juce_add_console_app(presilence_essai PRODUCT_NAME "presilence_essai")
target_sources(presilence_essai PRIVATE essai/Essai.cpp ${presilence_moteur})
target_include_directories(presilence_essai PRIVATE src)
target_compile_definitions(presilence_essai PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(presilence_essai
  PRIVATE presilence_r8brain juce::juce_audio_formats
  PUBLIC juce::juce_recommended_config_flags)
set_target_properties(presilence_essai PROPERTIES FOLDER "apps")
add_test(NAME presilence_essai COMMAND presilence_essai "${CMAKE_CURRENT_BINARY_DIR}/essai-fichiers")
