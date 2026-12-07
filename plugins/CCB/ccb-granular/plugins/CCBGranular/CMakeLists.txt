juce_add_plugin(CCBGranular
    PRODUCT_NAME              "CCB Granular"
    COMPANY_NAME              "CCB"
    BUNDLE_ID                 "com.ccb.granular"
    PLUGIN_MANUFACTURER_CODE  Ccbx      # 4 caracteres, ne plus jamais changer
    PLUGIN_CODE               CGrn      # 4 caracteres, unique dans la suite CCB
    FORMATS                   ${CCB_FORMATS}
    IS_SYNTH                  TRUE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES           Instrument Sampler
    AU_MAIN_TYPE              kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD   FALSE)

target_sources(CCBGranular PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/GranularPanel.cpp
    src/LaneView.cpp
    src/EnvelopeScreen.cpp
    src/GranularWidgets.cpp)

target_compile_definitions(CCBGranular PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(CCBGranular
    PRIVATE
        ccb::dsp
        ccb::granular
        ccb::util
        ccb::ui
        ccb::panel_filter
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
