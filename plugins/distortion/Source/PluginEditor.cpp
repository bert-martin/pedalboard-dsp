#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
AudioPluginAudioProcessorEditor::AudioPluginAudioProcessorEditor (AudioPluginAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel(&pedalLookAndFeel);

    // Configure the 4 rotary knobs
    configureKnob(driveSlider, driveLabel, "DRIVE", " dB");
    configureKnob(toneSlider, toneLabel, "TONE", " Hz");
    configureKnob(trimSlider, trimLabel, "TRIM", "dB");
    configureKnob(mixSlider, mixLabel, "MIX", "%");

    // Configure the Clipping Mode dropdown
    modeBox.addItemList({"Soft - tanh", "Soft - tanh (asymmetric)", "Soft - cubic", "Hard"}, 1); // Item IDs in ComboBox must start at 1
    addAndMakeVisible(modeBox);

    modeLabel.setText("MODE", juce::dontSendNotification);
    modeLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(modeLabel);
    
    // Connect UI controls to APVTS parameters
    driveAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "DRIVE", driveSlider);
    toneAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "TONE", toneSlider);
    trimAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "TRIM", trimSlider);
    mixAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "MIX", mixSlider);
    modeAttachment = std::make_unique<ComboBoxAttachment>(processorRef.apvts, "MODE", modeBox);
    
    setSize (400, 300);
}

AudioPluginAudioProcessorEditor::~AudioPluginAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void AudioPluginAudioProcessorEditor::configureKnob(juce::Slider& slider, juce::Label& label, const juce::String& labelText, const juce::String& suffix)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    slider.setTextValueSuffix(suffix);
    addAndMakeVisible(slider);

    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(label);
}

//==============================================================================
void AudioPluginAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Dark pedal-style background
    g.fillAll(juce::Colour(0xff1e1e24));

    // Header title
    g.setColour (juce::Colours::white);
    g.setFont (20.0f);
    g.drawFittedText ("DISTORTION", getLocalBounds().removeFromTop(45), juce::Justification::centred, 1);

    // Subtle divider line under header
    g.setColour(juce::Colours::white.withAlpha(0.15f));
    g.drawHorizontalLine(45, 20.0f, static_cast<float> (getWidth() - 20));
}

void AudioPluginAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().reduced(20);
    bounds.removeFromTop(35); // leave space for painted title

    // Bottom section for the Clipping Mode selector
    auto bottomArea = bounds.removeFromBottom(40);
    auto modeArea = bottomArea.withSizeKeepingCentre(180, 30);
    modeLabel.setBounds(modeArea.removeFromLeft(60));
    modeBox.setBounds(modeArea);

    bounds.removeFromBottom(10); // Padding above mode selector

    // Divide remaining middle space evenly into 4 columns for Drive, Tone, Output, Mix
    const int knobWidth = bounds.getWidth() / 4;

    auto layoutKnobColumn = [](juce::Rectangle<int> column, juce::Label& label, juce::Slider& slider)
        {
            label.setBounds(column.removeFromTop(22));
            slider.setBounds(column);
        };

    layoutKnobColumn(bounds.removeFromLeft(knobWidth), driveLabel, driveSlider);
    layoutKnobColumn(bounds.removeFromLeft(knobWidth), toneLabel, toneSlider);
    layoutKnobColumn(bounds.removeFromLeft(knobWidth), trimLabel, trimSlider);
    layoutKnobColumn(bounds, mixLabel, mixSlider);
}
