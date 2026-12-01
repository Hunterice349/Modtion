#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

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

juce::AudioProcessorValueTreeState::ParameterLayout
MODTIONAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // --- LEGACY PARAMETERS (Preserved) ---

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

    // --- NEW GLOBAL PARAMETER ---

    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "master_output", 1 },
            "Master Output",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            10.0f
        )
    );

    // --- MOD DIST PARAMETERS (12 params) ---

    // 1. mod_on
    layout.add(
        std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "mod_on", 1 },
            "Mod On",
            false
        )
    );

    // 2. mod_bypass
    layout.add(
        std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "mod_bypass", 1 },
            "Mod Bypass",
            false
        )
    );

    // 3. mod_mode (Choice)
    {
        juce::StringArray choices;
        choices.add("Tonal Drive");
        choices.add("Pitch Pulse");
        choices.add("Tonal Wavefold");
        choices.add("Tonal Fuzz");

        layout.add(
            std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID { "mod_mode", 1 },
                "Mod Mode",
                choices,
                0 // Default: Tonal Drive
            )
        );
    }

    // 4. mod_char (Choice)
    {
        juce::StringArray choices;
        choices.add("Tube");
        choices.add("Digital");
        choices.add("Hybrid");

        layout.add(
            std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID { "mod_char", 1 },
                "Mod Character",
                choices,
                0 // Default: Tube
            )
        );
    }

    // 5. mod_pitch
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "mod_pitch", 1 },
            "Mod Pitch",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            5.0f // Neutral
        )
    );

    // 6. mod_scale (Choice)
    {
        juce::StringArray choices;
        choices.add("Chromatic");
        choices.add("Major");
        choices.add("Minor");
        choices.add("Pentatonic");
        choices.add("Blues");

        layout.add(
            std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID { "mod_scale", 1 },
                "Mod Scale",
                choices,
                0 // Default: Chromatic
            )
        );
    }

    // 7. mod_root (Choice)
    {
        juce::StringArray choices;
        choices.add("C");
        choices.add("C#");
        choices.add("D");
        choices.add("D#");
        choices.add("E");
        choices.add("F");
        choices.add("F#");
        choices.add("G");
        choices.add("G#");
        choices.add("A");
        choices.add("A#");
        choices.add("B");

        layout.add(
            std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID { "mod_root", 1 },
                "Mod Root",
                choices,
                0 // Default: C
            )
        );
    }

    // 8. mod_rate
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "mod_rate", 1 },
            "Mod Rate",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            0.0f
        )
    );

    // 9. mod_depth
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "mod_depth", 1 },
            "Mod Depth",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            0.0f
        )
    );

    // 10. mod_drive
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "mod_drive", 1 },
            "Mod Drive",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            0.0f
        )
    );

    // 11. mod_tone
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "mod_tone", 1 },
            "Mod Tone",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            5.0f // Neutral center
        )
    );

    // 12. mod_mix
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "mod_mix", 1 },
            "Mod Mix",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            10.0f // Full wet by default for effect slot logic, or adjust as needed. Spec says 0-10.
        )
    );

    // --- CLASSIC DIST PARAMETERS (9 params) ---

    // 1. cls_on
    layout.add(
        std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "cls_on", 1 },
            "Classic On",
            false
        )
    );

    // 2. cls_bypass
    layout.add(
        std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID { "cls_bypass", 1 },
            "Classic Bypass",
            false
        )
    );

    // 3. cls_mode (Choice)
    {
        juce::StringArray choices;
        choices.add("Drive");
        choices.add("Overdrive");
        choices.add("Distortion");
        choices.add("Fuzz");

        layout.add(
            std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID { "cls_mode", 1 },
                "Classic Mode",
                choices,
                0 // Default: Drive
            )
        );
    }

    // 4. cls_char (Choice)
    {
        juce::StringArray choices;
        choices.add("Tube");
        choices.add("Digital");
        choices.add("Hybrid");

        layout.add(
            std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID { "cls_char", 1 },
                "Classic Character",
                choices,
                0 // Default: Tube
            )
        );
    }

    // 5. cls_drive
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "cls_drive", 1 },
            "Classic Drive",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            0.0f
        )
    );

    // 6. cls_tone
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "cls_tone", 1 },
            "Classic Tone",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            5.0f // Neutral center
        )
    );

    // 7. cls_bias
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "cls_bias", 1 },
            "Classic Bias",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            5.0f // Neutral center
        )
    );

    // 8. cls_body
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "cls_body", 1 },
            "Classic Body",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            5.0f // Neutral center
        )
    );

    // 9. cls_mix
    layout.add(
        std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { "cls_mix", 1 },
            "Classic Mix",
            juce::NormalisableRange<float>(
                0.0f,
                10.0f,
                0.01f
            ),
            10.0f // Full wet
        )
    );

    return layout;
}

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

void MODTIONAudioProcessor::releaseResources()
{
}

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

float MODTIONAudioProcessor::getOutputPeakLeft() const noexcept
{
    return outputPeakLeft.load();
}

float MODTIONAudioProcessor::getOutputPeakRight() const noexcept
{
    return outputPeakRight.load();
}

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

juce::AudioProcessorEditor*
MODTIONAudioProcessor::createEditor()
{
    return new MODTIONAudioProcessorEditor(*this);
}

bool MODTIONAudioProcessor::hasEditor() const
{
    return true;
}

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

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MODTIONAudioProcessor();
}