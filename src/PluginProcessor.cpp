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
            juce::ParameterID { "DRIVE", 1 },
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
            juce::ParameterID { "OUTPUT", 1 },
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
            juce::ParameterID { "BYPASS", 1 },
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

    outputPeakLeft.store(0.0f);
    outputPeakRight.store(0.0f);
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

    driveSmoother.setTargetValue(
        juce::jlimit(0.0f, 10.0f, driveTarget)
    );

    outputSmoother.setTargetValue(
        juce::jlimit(0.0f, 1.0f, outputTarget)
    );

    // In bypass, measure the untouched signal.
    if (bypass)
    {
        float leftPeak = 0.0f;
        float rightPeak = 0.0f;

        for (int sample = 0; sample < numSamples; ++sample)
        {
            if (numInputChannels > 0)
            {
                const float value =
                    buffer.getReadPointer(0)[sample];

                if (std::isfinite(value))
                    leftPeak = juce::jmax(leftPeak, std::abs(value));
            }

            if (numInputChannels > 1)
            {
                const float value =
                    buffer.getReadPointer(1)[sample];

                if (std::isfinite(value))
                    rightPeak = juce::jmax(rightPeak, std::abs(value));
            }
            else
            {
                rightPeak = leftPeak;
            }
        }

        outputPeakLeft.store(leftPeak);
        outputPeakRight.store(rightPeak);

        return;
    }

    float leftPeak = 0.0f;
    float rightPeak = 0.0f;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float currentDrive =
            driveSmoother.getNextValue();

        const float currentOutput =
            outputSmoother.getNextValue();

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

            if (!std::isfinite(dry))
            {
                channelData[sample] = 0.0f;
                continue;
            }

            const float wet =
                std::tanh(dry * gainFactor);

            const float mixed =
                dry * (1.0f - wetAmount)
                +
                wet * wetAmount;

            const float processed =
                mixed * currentOutput;

            const float safeOutput =
                std::isfinite(processed)
                    ? processed
                    : 0.0f;

            channelData[sample] = safeOutput;

            if (channel == 0)
                leftPeak = juce::jmax(
                    leftPeak,
                    std::abs(safeOutput)
                );
            else if (channel == 1)
                rightPeak = juce::jmax(
                    rightPeak,
                    std::abs(safeOutput)
                );
        }
    }

    if (numInputChannels == 1)
        rightPeak = leftPeak;

    outputPeakLeft.store(leftPeak);
    outputPeakRight.store(rightPeak);
}

// ==================================================
// OUTPUT PEAK ACCESS
// ==================================================

float MODTIONAudioProcessor::getOutputPeakLeft() const noexcept
{
    return outputPeakLeft.load();
}

float MODTIONAudioProcessor::getOutputPeakRight() const noexcept
{
    return outputPeakRight.load();
}

// ==================================================
// UI PREFERENCES
// ==================================================

void MODTIONAudioProcessor::setUiScale(float newScale) noexcept
{
    savedUiScale.store(
        juce::jlimit(0.5f, 1.0f, newScale)
    );
}

float MODTIONAudioProcessor::getUiScale() const noexcept
{
    return savedUiScale.load();
}

void MODTIONAudioProcessor::setDisplayPage(int page) noexcept
{
    savedDisplayPage.store(
        juce::jlimit(0, 5, page)
    );
}

int MODTIONAudioProcessor::getDisplayPage() const noexcept
{
    return savedDisplayPage.load();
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
        xml->setAttribute(
            "MODTION_UI_SCALE",
            static_cast<double>(savedUiScale.load())
        );

        xml->setAttribute(
            "MODTION_DISPLAY_PAGE",
            savedDisplayPage.load()
        );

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

    const float restoredScale =
        xml->hasAttribute("MODTION_UI_SCALE")
            ? static_cast<float>(
                xml->getDoubleAttribute(
                    "MODTION_UI_SCALE",
                    1.0
                )
            )
            : 1.0f;

    const int restoredPage =
        xml->getIntAttribute(
            "MODTION_DISPLAY_PAGE",
            0
        );

    savedUiScale.store(
        juce::jlimit(0.5f, 1.0f, restoredScale)
    );

    savedDisplayPage.store(
        juce::jlimit(0, 5, restoredPage)
    );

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