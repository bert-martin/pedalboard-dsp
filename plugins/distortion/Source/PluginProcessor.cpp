#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

//==============================================================================
AudioPluginAudioProcessor::AudioPluginAudioProcessor()
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
                     #endif
    apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

AudioPluginAudioProcessor::~AudioPluginAudioProcessor()
{
}

//==============================================================================
const juce::String AudioPluginAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AudioPluginAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AudioPluginAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int AudioPluginAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int AudioPluginAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AudioPluginAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String AudioPluginAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void AudioPluginAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void AudioPluginAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (sampleRate, samplesPerBlock);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32> (getTotalNumOutputChannels());

    toneFilter.prepare(spec);
    toneFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    toneFilter.reset();

    // 20 ms smoothing ramp at the current sample rate
    constexpr double rampDurationSeconds = 0.02;
    smoothedDriveGain.reset(sampleRate, rampDurationSeconds);
    smoothedOutputTrim.reset(sampleRate, rampDurationSeconds);
    smoothedMixPercent.reset(sampleRate, rampDurationSeconds);
    smoothedWetCompensation.reset(sampleRate, rampDurationSeconds);

    // Snap immediately to current knob positions without ramping on startup
    const float initialDriveDb = apvts.getRawParameterValue("DRIVE")->load();
    const float initialTrimDb = apvts.getRawParameterValue("TRIM")->load();
    const float initialMixRatio = apvts.getRawParameterValue("MIX")->load();

    smoothedDriveGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(initialDriveDb));
    smoothedOutputTrim.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(initialTrimDb));
    smoothedMixPercent.setCurrentAndTargetValue(initialMixRatio);
    smoothedWetCompensation.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(-initialDriveDb * 0.45f));
}

void AudioPluginAudioProcessor::releaseResources()
{
}

bool AudioPluginAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}

float AudioPluginAudioProcessor::processSample(int channel, float inputSample, float inputGain, float wetCompensation, float outputTrim, ClipMode clipMode, float mixRatio) noexcept {
    constexpr float clipThreshold = 1.0f;

    // 1. Pre-gain
    float drivenSample = inputSample * inputGain;

    // 2. Clipping
    float clippedSample = 0.0f;

    switch (clipMode)
    {
        case ClipMode::SoftTanh:
            clippedSample = std::tanh(drivenSample);
            break;
        case ClipMode::SoftTanhAsymmetric:
            clippedSample = (std::tanh(drivenSample + bias) - biasOffset) * 0.85f; // ~ -1.4 dB
            break;
        case ClipMode::SoftCubic:
        {
            const float x = juce::jlimit(-1.0f, 1.0f, drivenSample);
            clippedSample = x - (x * x * x) / 3.0f;
            clippedSample *= 1.15f; // ~ -2.3dB
            break;
        }
        case ClipMode::Hard:
            clippedSample = juce::jlimit(-clipThreshold, clipThreshold, drivenSample) * 0.85f; // ~ -1.4dB
            break;
    }    

    // 3. Post-clip low-pass tone filter (requires channel index for stereo state)
    const float filteredSample = toneFilter.processSample(channel, clippedSample);

    // 4. Wet dry mix
    const float levelMatchedWet = filteredSample * wetCompensation;
    const float mixedSample = mixRatio * levelMatchedWet + (1.0f - mixRatio) * inputSample;
    
    // 5. Output trim
    float trimmedSample = mixedSample * outputTrim;
    return trimmedSample;
}

void AudioPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);

    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clears any output channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Get parameter values
    const float driveDb = apvts.getRawParameterValue("DRIVE")->load();
    const float trimDb = apvts.getRawParameterValue("TRIM")->load();
    const int rawModeIndex = static_cast<int>(std::lround(apvts.getRawParameterValue("MODE")->load()));
    const ClipMode clipMode = static_cast<ClipMode>(rawModeIndex);
    const float toneCutoffHz = apvts.getRawParameterValue("TONE")->load();
    const float mixRatio = apvts.getRawParameterValue("MIX")->load();

    // Set target linear gains for this audio block
    smoothedDriveGain.setTargetValue(juce::Decibels::decibelsToGain(driveDb));
    smoothedWetCompensation.setTargetValue(juce::Decibels::decibelsToGain(-driveDb * 0.45f));
    smoothedOutputTrim.setTargetValue(juce::Decibels::decibelsToGain(trimDb));
    smoothedMixPercent.setTargetValue(mixRatio);

    toneFilter.setCutoffFrequency(toneCutoffHz);

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample) {
        const float currentGain = smoothedDriveGain.getNextValue();
        const float currentWetComp = smoothedWetCompensation.getNextValue();
        const float currentTrim = smoothedOutputTrim.getNextValue();
        const float currentMixRatio = smoothedMixPercent.getNextValue();
        
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            auto* channelData = buffer.getWritePointer (channel);
            channelData[sample] = processSample(channel, channelData[sample], currentGain, currentWetComp, currentTrim, clipMode, currentMixRatio);
        }
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout AudioPluginAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Input Drive: 0.0dB (clean) up to +36.0 dB (heavy distortion)
    layout.add(std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID{ "DRIVE", 1 },
        "Drive",
        juce::NormalisableRange<float>(0.0f, 36.0f, 0.1f),
        18.0f, // Default value
        juce::AudioParameterFloatAttributes().withLabel("dB")
    ));

    // Output Trim: -24.0dB to +6.0 dB
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "TRIM", 1 },
        "Output Trim",
        juce::NormalisableRange<float>(-24.0f, 6.0f, 0.1f),
        -12.0f, // Default value
        juce::AudioParameterFloatAttributes().withLabel("dB")
    ));

    // Mode selector
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "MODE", 1 },
        "Clipping Mode",
        juce::StringArray {"Soft - tanh", "Soft - tanh (asymmetric)", "Soft - cubic", "Hard"},
        0 // Default to Soft - tanh
    ));

    // Tone Cutoff: 800 Hz (dark) to 12,000 Hz (bright), default 3500 Hz (guitar cab territory)
    // the 0.3f skew factor gives more resolution in the lower/mid frequencies
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "TONE", 1 },
        "Tone",
        juce::NormalisableRange<float>(800.0f, 12000.0f, 1.0f, 0.3f),
        3500.0f, // Default to 3.5kHz
        juce::AudioParameterFloatAttributes().withLabel("Hz")
    ));

    // Wet-dry mix: 0 (only dry) to 1 (only wet)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "MIX", 1 },
        "Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f, // Default to 0.5%
        juce::AudioParameterFloatAttributes()
            .withLabel("%")
            .withStringFromValueFunction([](float value, int) {
                return juce::String(std::lround(value * 100.f));
            })
            .withValueFromStringFunction([](const juce::String& text) {
                return juce::jlimit(0.0f, 1.0f, text.getFloatValue() * 0.01f);
            })
    ));

    return layout;
}

//==============================================================================
bool AudioPluginAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* AudioPluginAudioProcessor::createEditor()
{
    return new AudioPluginAudioProcessorEditor (*this);
}

//==============================================================================
void AudioPluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void AudioPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginAudioProcessor();
}
