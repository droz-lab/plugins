# Tests de CCB Shaper : moteur, generateur, etat (console) + captures de l'interface.
juce_add_console_app(ShaperTests PRODUCT_NAME "CCB Shaper Tests")
target_sources(ShaperTests PRIVATE
    ShaperTests.cpp
    ${CMAKE_SOURCE_DIR}/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/src/PluginEditor.cpp)
target_include_directories(ShaperTests PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(ShaperTests PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JucePlugin_Name="CCB Shaper"
    JucePlugin_VersionString="${PROJECT_VERSION}")
target_link_libraries(ShaperTests
    PRIVATE shaper_ui juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
add_test(NAME ShaperTests COMMAND ShaperTests)

juce_add_console_app(ShaperSnapshot PRODUCT_NAME "CCB Shaper Snapshot")
target_sources(ShaperSnapshot PRIVATE
    Snapshot.cpp
    ${CMAKE_SOURCE_DIR}/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/src/PluginEditor.cpp)
target_include_directories(ShaperSnapshot PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(ShaperSnapshot PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JucePlugin_Name="CCB Shaper"
    JucePlugin_VersionString="${PROJECT_VERSION}")
target_link_libraries(ShaperSnapshot
    PRIVATE shaper_ui juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags)
