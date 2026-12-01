#pragma once

#include "PluginProcessor.h"
#include <PedalLookAndFeel.h>

//==============================================================================
class AudioPluginAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit AudioPluginAudioProcessorEditor (AudioPluginAudioProcessor&);
    ~AudioPluginAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    AudioPluginAudioProcessor& processorRef;
    PedalLookAndFeel pedalLookAndFeel; // Declared before sliders so it's destroyed after them

    // 1. UI Controls
    juce::Slider driveSlider;
    juce::Slider toneSlider;
    juce::Slider trimSlider;
    juce::Slider mixSlider;
    juce::ComboBox modeBox;

    // 2. Labels
    juce::Label driveLabel;
    juce::Label toneLabel;
    juce::Label trimLabel;
    juce::Label mixLabel;
    juce::Label modeLabel;

    // 3. APVTS Attachments (MUST be declared AFTER the UI controls above!)
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment> driveAttachment;
    std::unique_ptr<SliderAttachment> toneAttachment;
    std::unique_ptr<SliderAttachment> trimAttachment;
    std::unique_ptr<SliderAttachment> mixAttachment;
    std::unique_ptr<ComboBoxAttachment> modeAttachment;

    void configureKnob(juce::Slider& slider, juce::Label& label, const juce::String& labelText, const juce::String& suffix);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPluginAudioProcessorEditor)
};
