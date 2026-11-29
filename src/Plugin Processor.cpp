
#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

// ==================================================
// CONSTRUCTOR
// ==================================================

MODTIONAudioProcessor::MODTIONAudioProcessor()
    : AudioProcessor(
        BusesProperties()
            .withInput(
                "Input",
                juce::AudioChannelSet::stereo(),
                true
            )
            .withOutput(
                "Output",
                juce::AudioChannelSet::stereo(),
                true
            )
    ),
    apvts(
        *this,
        nullptr,
        "PARAMETERS",
        createParameterLayout()
    )
{
    driveParam = apvts.getRawParameterValue("DRIVE");
    outputParam = apvts.getRawParameterValue("OUTPUT");
    bypassParam = apvts.getRawParameterValue("BYPASS");

    jassert(driveParam != nullptr);
    jassert(outputParam != nullptr);
    jassert(bypassParam != nullptr);
}

// ==================================================
// PARAMETER LAYOUT
// ==================================================

juce::AudioProcessorValueTreeState::ParameterLayout
MODTIONAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"DRIVE", 1},
            "Drive",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            0.0f
        )
    );

    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"OUTPUT", 1},
            "Output",
            juce::NormalisableRange<float>(
                0.0f,
                1.0f,
                0.001f
            ),
            1.0f
        )
    );

    layout.add(
        std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{"BYPASS", 1},
            "Bypass",
            false
        )
    );

    return layout;
}

// ==================================================
// PREPARE TO PLAY
// ==================================================

void MODTIONAudioProcessor::prepareToPlay(
    double sampleRate,
    int samplesPerBlock
)
{
    juce::ignoreUnused(samplesPerBlock);

    const double safeSampleRate =
        sampleRate > 0.0
            ? sampleRate
            : 44100.0;

    driveSmoother.reset(safeSampleRate, 0.05);
    outputSmoother.reset(safeSampleRate, 0.05);

    const float initialDrive =
        driveParam != nullptr
            ? driveParam->load()
            : 0.0f;

    const float initialOutput =
        outputParam != nullptr
            ? outputParam->load()
            : 1.0f;

    driveSmoother.setCurrentAndTargetValue(
        juce::jlimit(0.0f, 10.0f, initialDrive)
    );

    outputSmoother.setCurrentAndTargetValue(
        juce::jlimit(0.0f, 1.0f, initialOutput)
    );
}

// ==================================================
// RELEASE RESOURCES
// ==================================================

void MODTIONAudioProcessor::releaseResources()
{
}

// ==================================================
// BUS LAYOUT
// ==================================================

bool MODTIONAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts
) const
{
    const auto inputLayout =
        layouts.getMainInputChannelSet();

    const auto outputLayout =
        layouts.getMainOutputChannelSet();

    if (inputLayout != outputLayout)
        return false;

    return
        inputLayout == juce::AudioChannelSet::mono()
        ||
        inputLayout == juce::AudioChannelSet::stereo();
}

// ==================================================
// PROCESS BLOCK
// ==================================================

void MODTIONAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages
)
{
    juce::ignoreUnused(midiMessages);

    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();

    const int numInputChannels =
        getTotalNumInputChannels();

    const int numOutputChannels =
        getTotalNumOutputChannels();

    // Clear unused output channels.
    for (
        int channel = numInputChannels;
        channel < numOutputChannels;
        ++channel
    )
    {
        buffer.clear(channel, 0, numSamples);
    }

    if (numSamples <= 0)
        return;

    // Read parameter targets.
    const float driveTarget =
        driveParam != nullptr
            ? driveParam->load()
            : 0.0f;

    const float outputTarget =
        outputParam != nullptr
            ? outputParam->load()
            : 1.0f;

    const bool bypass =
        bypassParam != nullptr
            && bypassParam->load() >= 0.5f;

    // Update smoothers.
    driveSmoother.setTargetValue(
        juce::jlimit(0.0f, 10.0f, driveTarget)
    );

    outputSmoother.setTargetValue(
        juce::jlimit(0.0f, 1.0f, outputTarget)
    );

    // Transparent bypass.
    if (bypass)
        return;

    // Process audio.
    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float currentDrive =
            driveSmoother.getNextValue();

        const float currentOutput =
            outputSmoother.getNextValue();

        // Drive controls the wet amount and saturation.
        const float wetAmount =
            juce::jlimit(
                0.0f,
                1.0f,
                currentDrive / 5.0f
            );

        const float gainFactor =
            1.0f
            +
            currentDrive * currentDrive * 0.15f;

        for (
            int channel = 0;
            channel < numInputChannels;
            ++channel
        )
        {
            float* channelData =
                buffer.getWritePointer(channel);

            const float dry =
                channelData[sample];

            // Prevent invalid floating-point values
            // from entering the nonlinear processor.
            if (!std::isfinite(dry))
            {
                channelData[sample] = 0.0f;
                continue;
            }

            // Soft saturation.
            const float wet =
                std::tanh(dry * gainFactor);

            // Dry/wet blend.
            const float mixed =
                dry * (1.0f - wetAmount)
                +
                wet * wetAmount;

            // Output level.
            const float processed =
                mixed * currentOutput;

            channelData[sample] =
                std::isfinite(processed)
                    ? processed
                    : 0.0f;
        }
    }
}

// ==================================================
// EDITOR
// ==================================================

juce::AudioProcessorEditor*
MODTIONAudioProcessor::createEditor()
{
    return new MODTIONAudioProcessorEditor(*this);
}

bool MODTIONAudioProcessor::hasEditor() const
{
    return true;
}

// ==================================================
// PLUGIN INFORMATION
// ==================================================

const juce::String MODTIONAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool MODTIONAudioProcessor::acceptsMidi() const
{
    return false;
}

bool MODTIONAudioProcessor::producesMidi() const
{
    return false;
}

bool MODTIONAudioProcessor::isMidiEffect() const
{
    return false;
}

double MODTIONAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

// ==================================================
// PROGRAMS
// ==================================================

int MODTIONAudioProcessor::getNumPrograms()
{
    return 1;
}

int MODTIONAudioProcessor::getCurrentProgram()
{
    return 0;
}

void MODTIONAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String
MODTIONAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void MODTIONAudioProcessor::changeProgramName(
    int index,
    const juce::String& newName
)
{
    juce::ignoreUnused(index, newName);
}

// ==================================================
// SAVE STATE
// ==================================================

void MODTIONAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData
)
{
    const auto state = apvts.copyState();

    std::unique_ptr<juce::XmlElement> xml(
        state.createXml()
    );

    if (xml != nullptr)
    {
        copyXmlToBinary(*xml, destData);
    }
}

// ==================================================
// RESTORE STATE
// ==================================================

void MODTIONAudioProcessor::setStateInformation(
    const void* data,
    int sizeInBytes
)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    std::unique_ptr<juce::XmlElement> xml(
        getXmlFromBinary(data, sizeInBytes)
    );

    if (xml == nullptr)
        return;

    if (!xml->hasTagName(apvts.state.getType().toString()))
        return;

    const auto restoredState =
        juce::ValueTree::fromXml(*xml);

    if (
        restoredState.isValid()
        &&
        restoredState.hasType(apvts.state.getType())
    )
    {
        apvts.replaceState(restoredState);
    }
}

// ==================================================
// CREATE PLUGIN INSTANCE
// ==================================================

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MODTIONAudioProcessor();
}
