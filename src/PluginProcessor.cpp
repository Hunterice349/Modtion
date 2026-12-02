#include "PluginProcessor.h"
#include <cmath>

MODTIONAudioProcessor::MODTIONAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      .withInput  ("Input",  juce::AudioChannelSet::stereo())
                      .withOutput ("Output", juce::AudioChannelSet::stereo())
                     #endif
                       ),
#endif
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    driveParam = apvts.getRawParameterValue("DRIVE");
    outputParam = apvts.getRawParameterValue("OUTPUT");
    bypassParam = apvts.getRawParameterValue("BYPASS");
}

juce::AudioProcessorValueTreeState::ParameterLayout MODTIONAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "DRIVE", "Drive", 0.0f, 10.0f, 0.0f));
    
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "OUTPUT", "Output", 0.0f, 1.0f, 1.0f));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        "BYPASS", "Bypass", false));

    // Legacy / Section Parameters (Preserved for compatibility)
    layout.add(std::make_unique<juce::AudioParameterBool>("mod_on", "Mod On", true));
    layout.add(std::make_unique<juce::AudioParameterBool>("mod_bypass", "Mod Bypass", false));
    layout.add(std::make_unique<juce::AudioParameterChoice>("mod_mode", "Mod Mode", juce::StringArray{"Tonal Drive", "Pitch Pulse", "Tonal Wavefold", "Tonal Fuzz"}, 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>("mod_char", "Mod Char", juce::StringArray{"Tube", "Digital", "Hybrid"}, 0));
    layout.add(std::make_unique<juce::AudioParameterFloat>("mod_pitch", "Mod Pitch", 0.0f, 10.0f, 5.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("mod_scale", "Mod Scale", 0.0f, 10.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("mod_root", "Mod Root", 0.0f, 10.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("mod_rate", "Mod Rate", 0.0f, 10.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("mod_depth", "Mod Depth", 0.0f, 10.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("mod_drive", "Mod Drive", 0.0f, 10.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("mod_tone", "Mod Tone", 0.0f, 10.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("mod_mix", "Mod Mix", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterBool>("cls_on", "Cls On", true));
    layout.add(std::make_unique<juce::AudioParameterBool>("cls_bypass", "Cls Bypass", false));
    layout.add(std::make_unique<juce::AudioParameterChoice>("cls_mode", "Cls Mode", juce::StringArray{"Drive", "Overdrive", "Distortion", "Fuzz"}, 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>("cls_char", "Cls Char", juce::StringArray{"Tube", "Digital", "Hybrid"}, 0));
    layout.add(std::make_unique<juce::AudioParameterFloat>("cls_drive", "Cls Drive", 0.0f, 10.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("cls_tone", "Cls Tone", 0.0f, 10.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("cls_bias", "Cls Bias", 0.0f, 10.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("cls_body", "Cls Body", 0.0f, 10.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("cls_mix", "Cls Mix", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("master_output", "Master Output", 0.0f, 10.0f, 10.0f));

    return layout;
}

void MODTIONAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // Initialize smoothers with current parameter values to avoid startup jumps
    if (driveParam)
        driveSmoother.setCurrentAndTargetValue(driveParam->load());
    else
        driveSmoother.setCurrentAndTargetValue(0.0f);

    if (outputParam)
        outputSmoother.setCurrentAndTargetValue(outputParam->load());
    else
        outputSmoother.setCurrentAndTargetValue(1.0f);

    // Set ramp times
    driveSmoother.reset(sampleRate, 0.05);
    outputSmoother.reset(sampleRate, 0.05);

    // Bypass smoother (100 ms crossfade)
    bypassSmoother.reset(sampleRate, 0.1);
    if (bypassParam) {
        float initialVal = bypassParam->load();
        bypassSmoother.setCurrentAndTargetValue(initialVal);
        lastBypassTargetState = (initialVal > 0.5f);
    } else {
        bypassSmoother.setCurrentAndTargetValue(0.0f);
        lastBypassTargetState = false;
    }

    // Preallocate Dry buffer.
    // Use the maximum of input/output channels to be safe for any bus config.
    const int maxChannels = juce::jmax(
        1,
        juce::jmax(getTotalNumInputChannels(), getTotalNumOutputChannels())
    );
    // Add a small safety margin to samplesPerBlock
    const int safeBlockSize = juce::jmax(1, samplesPerBlock + 64);
    
    // Allocate memory ONCE. Do not call setSize in processBlock.
    dryBuffer.setSize(maxChannels, safeBlockSize, false, true, false);
}

void MODTIONAudioProcessor::releaseResources()
{
    dryBuffer.setSize(0, 0, false, false, false);
}

bool MODTIONAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void MODTIONAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    const int numChannels = juce::jmax(1, totalNumInputChannels);

    // Clear any unused output channels
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    // --- UPDATE SMOOTHERS TARGETS ---
    // Check atomic parameters and update targets if changed
    if (driveParam) {
        float currentDrive = driveParam->load();
        if (std::abs(driveSmoother.getTargetValue() - currentDrive) > 1e-5f) {
            driveSmoother.setTargetValue(currentDrive);
        }
    }

    if (outputParam) {
        float currentOutput = outputParam->load();
        if (std::abs(outputSmoother.getTargetValue() - currentOutput) > 1e-5f) {
            outputSmoother.setTargetValue(currentOutput);
        }
    }

    if (bypassParam) {
        bool currentTarget = (bypassParam->load() > 0.5f);
        if (currentTarget != lastBypassTargetState) {
            bypassSmoother.setTargetValue(currentTarget ? 1.0f : 0.0f);
            lastBypassTargetState = currentTarget;
        }
    }

    // --- PREPARE BUFFERS ---
    const int dryBufferCapacity = dryBuffer.getNumSamples();
    if (dryBufferCapacity <= 0)
        return; 

    // Safety check: if host sends more channels than prepared, we can't safely process without allocation.
    // However, prepareToPlay should have allocated for max channels.
    if (dryBuffer.getNumChannels() < numChannels) {
        // In a real-world scenario, this might require re-allocation which is bad in audio thread.
        // For now, we clamp to available channels to avoid crash, but ideally this shouldn't happen.
        // Note: setSize is NOT called here to avoid allocation. We just process what we have.
        // A robust solution would involve checking this in prepareToPlay only.
    }

    // --- PROCESS IN CHUNKS ---
    int samplesProcessed = 0;
    while (samplesProcessed < numSamples)
    {
        const int chunkSize = juce::jmin(numSamples - samplesProcessed, dryBufferCapacity);

        // 1. Copy input chunk into preallocated dryBuffer (preserves Dry signal)
        for (int ch = 0; ch < numChannels; ++ch)
        {
            if (ch < dryBuffer.getNumChannels()) {
                dryBuffer.copyFrom(
                    ch, 0,
                    buffer, ch,
                    samplesProcessed, chunkSize);
            }
        }

        // 2. Process chunk: outer loop over samples, inner over channels.
        for (int i = 0; i < chunkSize; ++i)
        {
            const int sampleIdx = samplesProcessed + i;

            // Advance smoothers once per sample
            const float drive   = driveSmoother.getNextValue();
            const float outGain = outputSmoother.getNextValue();
            const float mix     = bypassSmoother.getNextValue();

            const float dryGain = mix;
            const float wetGain = 1.0f - mix;

            // Apply to all active channels of this sample
            for (int ch = 0; ch < numChannels; ++ch)
            {
                if (ch >= dryBuffer.getNumChannels()) continue;

                const float drySample = dryBuffer.getSample(ch, i);

                // Existing Distortion formula (preserved exactly)
                const float distorted = std::tanh(drySample * (1.0f + drive * 2.0f));
                const float wetSample = distorted * outGain;

                // Dry/Wet crossfade
                buffer.setSample(ch, sampleIdx, 
                    drySample * dryGain + wetSample * wetGain);
            }
        }

        samplesProcessed += chunkSize;
    }

    // --- PEAK METERING (Final Output) ---
    float leftPeak = 0.0f;
    float rightPeak = 0.0f;

    if (numChannels > 0) {
        leftPeak = buffer.getMagnitude(0, 0, numSamples);
    }
    if (numChannels > 1) {
        rightPeak = buffer.getMagnitude(1, 0, numSamples);
    } else if (numChannels == 1) {
        rightPeak = leftPeak;
    }

    outputPeakLeft.store(leftPeak);
    outputPeakRight.store(rightPeak);
}

juce::AudioProcessorEditor* MODTIONAudioProcessor::createEditor()
{
    return new MODTIONAudioProcessorEditor(*this);
}

bool MODTIONAudioProcessor::hasEditor() const { return true; }
const juce::String MODTIONAudioProcessor::getName() const { return JucePlugin_Name; }
bool MODTIONAudioProcessor::acceptsMidi() const { return true; }
bool MODTIONAudioProcessor::producesMidi() const { return false; }
bool MODTIONAudioProcessor::isMidiEffect() const { return false; }
double MODTIONAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int MODTIONAudioProcessor::getNumPrograms() { return 1; }
int MODTIONAudioProcessor::getCurrentProgram() { return 0; }
void MODTIONAudioProcessor::setCurrentProgram(int index) {}
const juce::String MODTIONAudioProcessor::getProgramName(int index) { return {}; }
void MODTIONAudioProcessor::changeProgramName(int index, const juce::String& newName) {}

void MODTIONAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream mos(destData, true);
    apvts.state.writeToStream(mos);
}

void MODTIONAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    juce::MemoryInputStream mis(data, static_cast<size_t>(sizeInBytes), false);
    apvts.state.readFromStream(mis);
}

float MODTIONAudioProcessor::getOutputPeakLeft() const noexcept { return outputPeakLeft.load(); }
float MODTIONAudioProcessor::getOutputPeakRight() const noexcept { return outputPeakRight.load(); }

void MODTIONAudioProcessor::setUiScale(float newScale) noexcept { savedUiScale.store(newScale); }
float MODTIONAudioProcessor::getUiScale() const noexcept { return savedUiScale.load(); }

void MODTIONAudioProcessor::setDisplayPage(int page) noexcept { savedDisplayPage.store(page); }
int MODTIONAudioProcessor::getDisplayPage() const noexcept { return savedDisplayPage.load(); }