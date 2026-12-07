juce_add_plugin(CCBRack
    PRODUCT_NAME              "CCB Rack"
    COMPANY_NAME              "CCB"
    BUNDLE_ID                 "com.ccb.rack"
    PLUGIN_MANUFACTURER_CODE  Ccbx      # 4 caracteres, ne plus jamais changer
    PLUGIN_CODE               CRck      # 4 caracteres, unique dans la suite CCB
    FORMATS                   ${CCB_FORMATS}
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES           Fx
    COPY_PLUGIN_AFTER_BUILD   FALSE)

target_sources(CCBRack PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp)

target_compile_definitions(CCBRack PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(CCBRack
    PRIVATE
        ccb::dsp
        ccb::util
        ccb::ui
        ccb::rack
        ccb::rack_ui
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        $<$<BOOL:${CCB_LTO}>:juce::juce_recommended_lto_flags>
        juce::juce_recommended_warning_flags)
