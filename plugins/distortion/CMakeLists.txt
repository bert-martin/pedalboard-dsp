if(NOT DEFINED VST3_COPY_DIR)
    set(VST3_COPY_DIR "" CACHE PATH "Custom VST3 output directory")
endif()

juce_add_plugin(DistortionPlugin
    COMPANY_NAME "BTM Audio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_COPY_DIR "${VST3_COPY_DIR}"
    PLUGIN_MANUFACTURER_CODE Btma
    PLUGIN_CODE Dist
    FORMATS VST3 Standalone
    PRODUCT_NAME "Guitar Distortion"
)

juce_generate_juce_header(DistortionPlugin)

target_sources(DistortionPlugin
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        ../../common/include/PedalLookAndFeel.h
)

target_compile_definitions(DistortionPlugin
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(DistortionPlugin
    PRIVATE
        PedalboardCommon
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
