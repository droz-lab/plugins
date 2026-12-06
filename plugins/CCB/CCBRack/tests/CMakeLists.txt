# Executable de tests DSP (console, sans interface graphique).
juce_add_console_app(CCBTests PRODUCT_NAME "CCB Tests")

target_sources(CCBTests PRIVATE
    Main.cpp
    TapeTests.cpp
    DistortionTests.cpp
    CompTests.cpp
    NoiseTests.cpp
    DelayTests.cpp
    CrushTests.cpp
    FilterTests.cpp
    ReverbTests.cpp
    RackTests.cpp
    RackParamsDump.cpp)

target_compile_definitions(CCBTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

target_link_libraries(CCBTests
    PRIVATE
        ccb::dsp
        ccb::rack
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

add_test(NAME CCBTests COMMAND CCBTests)

# Outil de capture et de verification de l'interface, un executable par plugin :
# CCB<Nom>Snapshot. Le meme code pour tous (gabarit commun CCBModuleLayout) :
# captures (taille de base, minimale, maximale, tiroir ouvert, chaque mode),
# controle des chevauchements, reouverture, taille retrouvee, etat corrompu,
# et rechargement d'un etat sauvegarde avant la refonte (--etat).
function(ccb_add_snapshot name processorClass filePrefix modeParam)
    set(target CCB${name}Snapshot)
    string(TOLOWER ${name} lower)
    juce_add_console_app(${target} PRODUCT_NAME "CCB ${name} Snapshot")
    target_sources(${target} PRIVATE
        Snapshot.cpp
        ${CMAKE_SOURCE_DIR}/plugins/CCB${name}/src/PluginProcessor.cpp
        ${CMAKE_SOURCE_DIR}/plugins/CCB${name}/src/PluginEditor.cpp)
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCB${name}/src)
    target_compile_definitions(${target} PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="CCB ${name}"
        JucePlugin_VersionString="${PROJECT_VERSION}"
        CCB_SNAP_PROCESSOR=${processorClass}Processor
        CCB_SNAP_EDITOR=${processorClass}Editor
        CCB_SNAP_PREFIX="${filePrefix}"
        CCB_SNAP_MODE="${modeParam}")
    target_link_libraries(${target}
        PRIVATE
            ccb::dsp
            ccb::ui
            ccb::util
            ccb::panel_${lower}
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags)

    # Rechargement d'un etat sauvegarde avant la refonte de l'interface
    add_test(NAME Etat_${name} COMMAND ${target} --etat ${CMAKE_SOURCE_DIR}/tests/etats)
endfunction()


# Outil de capture et de verification de l'interface de CCB Rack
juce_add_console_app(CCBRackSnapshot PRODUCT_NAME "CCB Rack Snapshot")
target_sources(CCBRackSnapshot PRIVATE
    RackSnapshot.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBRack/src/PluginProcessor.cpp
    ${CMAKE_SOURCE_DIR}/plugins/CCBRack/src/PluginEditor.cpp)
target_include_directories(CCBRackSnapshot PRIVATE ${CMAKE_SOURCE_DIR}/plugins/CCBRack/src)
target_compile_definitions(CCBRackSnapshot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JucePlugin_Name="CCB Rack"
    JucePlugin_VersionString="${PROJECT_VERSION}")
target_link_libraries(CCBRackSnapshot
    PRIVATE
        ccb::dsp
        ccb::ui
        ccb::util
        ccb::rack
        ccb::rack_ui
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)
