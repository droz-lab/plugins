juce_add_gui_app(banc PRODUCT_NAME "banc")
target_sources(banc PRIVATE "${BANC_DIR}/banc.cpp")
target_compile_definitions(banc PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(banc PRIVATE juce::juce_audio_utils juce::juce_audio_processors)
