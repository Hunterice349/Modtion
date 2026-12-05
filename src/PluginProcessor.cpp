#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

namespace
{
    constexpr float pi = 3.14159265358979323846f;

    float clamp01(float value) noexcept
    {
        return juce::jlimit(0.0f, 1.0f, value);
    }

    int readChoiceParameter(
        const std::atomic<float>* parameter,
        int fallback,
        int minimum,
        int maximum) noexcept
    {
        if (parameter == nullptr)
            return fallback;

        const float value = parameter->load(
            std::memory_order_relaxed);

        if (!std::isfinite(value))
            return fallback;

        return juce::jlimit(
            minimum,
            maximum,
            juce::roundToInt(value));
    }

    bool readBoolParameter(
        const std::atomic<float>* parameter,
        bool fallback) noexcept
    {
        if (parameter == nullptr)
            return fallback;

        const float value = parameter->load(
            std::memory_order_relaxed);

        return std::isfinite(value)
            ? value > 0.5f
            : fallback;
    }

    float tubeShape(float input) noexcept
    {
        return std::tanh(input * 1.5f) / std::tanh(1.5f);
    }

    float digitalShape(float input) noexcept
    {
        return juce::jlimit(-1.0f, 1.0f, input);
    }

    float hybridShape(float input) noexcept
    {
        return 0.5f * tubeShape(input)
             + 0.5f * digitalShape(input);
    }

    float applyCharacter(float input, int character) noexcept
    {
        switch (character)
        {
            case 0: return tubeShape(input);
            case 1: return digitalShape(input);
            default: return hybridShape(input);
        }
    }

    float applyWavefold(float input, float amount) noexcept
    {
        const float drive = 1.0f + amount * 7.0f;
        const float x = input * drive;

        return std::asin(std::sin(x)) * (2.0f / pi);
    }

    float applyFuzz(float input, float amount) noexcept
    {
        const float drive = 1.0f + amount * 12.0f;
        return std::tanh(input * drive);
    }

    float onePoleLowPass(
        float input,
        float& state,
        float coefficient) noexcept
    {
        state += coefficient * (input - state);
        return state;
    }
}

// ============================================================
// CONSTRUCTOR
// ============================================================

MODTIONAudioProcessor::MODTIONAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(
        BusesProperties()
#if ! JucePlugin_IsMidiEffect
            .withInput("Input", juce::AudioChannelSet::stereo())
            .withOutput("Output", juce::AudioChannelSet::stereo())
#endif
    ),
#endif
    apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    driveParam = apvts.getRawParameterValue("DRIVE");
    outputParam = apvts.getRawParameterValue("OUTPUT");
    bypassParam = apvts.getRawParameterValue("BYPASS");

    modOnParam = apvts.getRawParameterValue("mod_on");
    modBypassParam = apvts.getRawParameterValue("mod_bypass");
    modModeParam = apvts.getRawParameterValue("mod_mode");
    modCharacterParam = apvts.getRawParameterValue("mod_char");

    modPitchParam = apvts.getRawParameterValue("mod_pitch");
    modRateParam = apvts.getRawParameterValue("mod_rate");
    modDepthParam = apvts.getRawParameterValue("mod_depth");
    modDriveParam = apvts.getRawParameterValue("mod_drive");
    modToneParam = apvts.getRawParameterValue("mod_tone");
    modMixParam = apvts.getRawParameterValue("mod_mix");

    clsOnParam = apvts.getRawParameterValue("cls_on");
    clsBypassParam = apvts.getRawParameterValue("cls_bypass");
    clsModeParam = apvts.getRawParameterValue("cls_mode");
    clsCharacterParam = apvts.getRawParameterValue("cls_char");

    clsDriveParam = apvts.getRawParameterValue("cls_drive");
    clsToneParam = apvts.getRawParameterValue("cls_tone");
    clsBiasParam = apvts.getRawParameterValue("cls_bias");
    clsBodyParam = apvts.getRawParameterValue("cls_body");
    clsMixParam = apvts.getRawParameterValue("cls_mix");

    masterOutputParam = apvts.getRawParameterValue("master_output");

    // Start with the two currently implemented effects.
    // Chain Mix starts at 10 so the existing APVTS Mix controls
    // retain their original behaviour.
    chainModel.add(
        modtion::EffectType::ModDist,
        nullptr,
        10.0f);

    chainModel.add(
        modtion::EffectType::ClassicDist,
        nullptr,
        10.0f);

    publishChainSnapshot();
}

// ============================================================
// PARAMETER LAYOUT
// Existing parameter IDs and ranges are preserved.
// ============================================================

juce::AudioProcessorValueTreeState::ParameterLayout
MODTIONAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "DRIVE", "Drive", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "OUTPUT", "Output", 0.0f, 1.0f, 1.0f));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        "BYPASS", "Bypass", false));

    // MOD DIST.
    layout.add(std::make_unique<juce::AudioParameterBool>(
        "mod_on", "Mod On", true));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        "mod_bypass", "Mod Bypass", false));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        "mod_mode", "Mod Mode",
        juce::StringArray {
            "Tonal Drive",
            "Pitch Pulse",
            "Tonal Wavefold",
            "Tonal Fuzz"
        }, 0));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        "mod_char", "Mod Char",
        juce::StringArray {
            "Tube", "Digital", "Hybrid"
        }, 0));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mod_pitch", "Mod Pitch", 0.0f, 10.0f, 5.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mod_scale", "Mod Scale", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mod_root", "Mod Root", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mod_rate", "Mod Rate", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mod_depth", "Mod Depth", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mod_drive", "Mod Drive", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mod_tone", "Mod Tone", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mod_mix", "Mod Mix", 0.0f, 10.0f, 0.0f));

    // CLASSIC DIST.
    layout.add(std::make_unique<juce::AudioParameterBool>(
        "cls_on", "Cls On", true));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        "cls_bypass", "Cls Bypass", false));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        "cls_mode", "Cls Mode",
        juce::StringArray {
            "Drive",
            "Overdrive",
            "Distortion",
            "Fuzz"
        }, 0));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        "cls_char", "Cls Char",
        juce::StringArray {
            "Tube", "Digital", "Hybrid"
        }, 0));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "cls_drive", "Cls Drive", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "cls_tone", "Cls Tone", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "cls_bias", "Cls Bias", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "cls_body", "Cls Body", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "cls_mix", "Cls Mix", 0.0f, 10.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "master_output", "Master Output", 0.0f, 10.0f, 10.0f));

    return layout;
}

// ============================================================
// CHAIN SNAPSHOT
// ============================================================

void MODTIONAudioProcessor::publishChainSnapshot() noexcept
{
    const int count = juce::jlimit(
        0,
        maxAudioChainEffects,
        static_cast<int>(chainModel.size()));

    for (int i = 0; i < count; ++i)
    {
        modtion::EffectInstance entry;

        if (!chainModel.getAt(
                static_cast<std::size_t>(i),
                entry))
        {
            continue;
        }

        audioChainTypes[static_cast<std::size_t>(i)].store(
            static_cast<int>(entry.type),
            std::memory_order_relaxed);

        audioChainMix[static_cast<std::size_t>(i)].store(
            clamp01(entry.mix / 10.0f),
            std::memory_order_relaxed);

        audioChainEnabled[static_cast<std::size_t>(i)].store(
            entry.enabled,
            std::memory_order_relaxed);
    }

    // Publish count after the slot data.
    audioChainCount.store(count, std::memory_order_release);
}

// ============================================================
// PREPARE TO PLAY
// ============================================================

void MODTIONAudioProcessor::prepareToPlay(
    double sampleRate,
    int samplesPerBlock)
{
    const double safeSampleRate = juce::jmax(1.0, sampleRate);
    const double smoothTime = 0.02;

    driveSmoother.reset(safeSampleRate, 0.05);
    outputSmoother.reset(safeSampleRate, 0.05);
    bypassSmoother.reset(safeSampleRate, 0.1);

    driveSmoother.setCurrentAndTargetValue(
        driveParam != nullptr ? driveParam->load() : 0.0f);

    outputSmoother.setCurrentAndTargetValue(
        outputParam != nullptr ? outputParam->load() : 1.0f);

    const float initialBypass =
        bypassParam != nullptr ? bypassParam->load() : 0.0f;

    bypassSmoother.setCurrentAndTargetValue(initialBypass);
    lastBypassTargetState = initialBypass > 0.5f;

    modPitchSmoother.reset(safeSampleRate, smoothTime);
    modRateSmoother.reset(safeSampleRate, smoothTime);
    modDepthSmoother.reset(safeSampleRate, smoothTime);
    modDriveSmoother.reset(safeSampleRate, smoothTime);
    modToneSmoother.reset(safeSampleRate, smoothTime);
    modMixSmoother.reset(safeSampleRate, smoothTime);

    clsDriveSmoother.reset(safeSampleRate, smoothTime);
    clsToneSmoother.reset(safeSampleRate, smoothTime);
    clsBiasSmoother.reset(safeSampleRate, smoothTime);
    clsBodySmoother.reset(safeSampleRate, smoothTime);
    clsMixSmoother.reset(safeSampleRate, smoothTime);
    masterOutputSmoother.reset(safeSampleRate, smoothTime);

    if (modPitchParam)
        modPitchSmoother.setCurrentAndTargetValue(modPitchParam->load());

    if (modRateParam)
        modRateSmoother.setCurrentAndTargetValue(modRateParam->load());

    if (modDepthParam)
        modDepthSmoother.setCurrentAndTargetValue(modDepthParam->load());

    if (modDriveParam)
        modDriveSmoother.setCurrentAndTargetValue(modDriveParam->load());

    if (modToneParam)
        modToneSmoother.setCurrentAndTargetValue(modToneParam->load());

    if (modMixParam)
        modMixSmoother.setCurrentAndTargetValue(modMixParam->load());

    if (clsDriveParam)
        clsDriveSmoother.setCurrentAndTargetValue(clsDriveParam->load());

    if (clsToneParam)
        clsToneSmoother.setCurrentAndTargetValue(clsToneParam->load());

    if (clsBiasParam)
        clsBiasSmoother.setCurrentAndTargetValue(clsBiasParam->load());

    if (clsBodyParam)
        clsBodySmoother.setCurrentAndTargetValue(clsBodyParam->load());

    if (clsMixParam)
        clsMixSmoother.setCurrentAndTargetValue(clsMixParam->load());

    if (masterOutputParam)
        masterOutputSmoother.setCurrentAndTargetValue(
            masterOutputParam->load());

    for (int i = 0; i < maxAudioChainEffects; ++i)
    {
        chainMixSmoothers[static_cast<std::size_t>(i)].reset(
            safeSampleRate,
            smoothTime);

        const float initialMix = audioChainMix[
            static_cast<std::size_t>(i)].load(
                std::memory_order_relaxed);

        chainMixSmoothers[static_cast<std::size_t>(i)]
            .setCurrentAndTargetValue(initialMix);
    }

    const int maxChannels = juce::jmax(
        1,
        juce::jmax(
            getTotalNumInputChannels(),
            getTotalNumOutputChannels()));

    const int safeBlockSize = juce::jmax(1, samplesPerBlock + 64);

    dryBuffer.setSize(
        maxChannels,
        safeBlockSize,
        false,
        true,
        false);

    const int delayCapacity = juce::jmax(
        64,
        static_cast<int>(safeSampleRate * 0.02) + 16);

    modDelayBuffer.setSize(
        maxChannels,
        delayCapacity,
        false,
        true,
        false);

    modDelayBuffer.clear();

    modDelayWritePosition = 0;
    modLfoPhase = 0.0;

    for (int ch = 0; ch < 2; ++ch)
    {
        modToneState[ch] = 0.0f;
        classicToneState[ch] = 0.0f;
    }

    publishChainSnapshot();
}
// ============================================================
// RELEASE RESOURCES
// ============================================================

void MODTIONAudioProcessor::releaseResources()
{
    dryBuffer.setSize(0, 0, false, false, false);
    modDelayBuffer.setSize(0, 0, false, false, false);
}

// ============================================================
// BUS LAYOUT
// ============================================================

bool MODTIONAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    const auto input = layouts.getMainInputChannelSet();

    if (output != juce::AudioChannelSet::mono()
        && output != juce::AudioChannelSet::stereo())
    {
        return false;
    }

    return output == input;
}

// ============================================================
// MOD DIST DSP
// ============================================================

static float processModDistSample(
    float input,
    int channel,
    int mode,
    int character,
    float pitch,
    float depth,
    float drive,
    float toneCoefficient,
    float lfo,
    double sampleRate,
    juce::AudioBuffer<float>& delayBuffer,
    int delayWritePosition,
    float& toneState) noexcept
{
    const int delayCapacity = delayBuffer.getNumSamples();

    if (delayCapacity < 4)
        return input;

    float output = input;

    const float normDepth = clamp01(depth / 10.0f);
    const float normDrive = clamp01(drive / 10.0f);

    switch (mode)
    {
        case 0: // Tonal Drive
        {
            const float driven =
                output * (1.0f + normDrive * 9.0f);

            output = applyCharacter(driven, character);
            break;
        }

        case 1: // Pitch Pulse
        {
            const float pitchAmount =
                std::abs(pitch - 5.0f) / 5.0f;

            const float delayModulation =
                normDepth
                * pitchAmount
                * static_cast<float>(sampleRate * 0.004);

            const float baseDelay =
                static_cast<float>(sampleRate * 0.006);

            const float delaySamples = juce::jlimit(
                2.0f,
                static_cast<float>(delayCapacity - 2),
                baseDelay + lfo * delayModulation);

            float readPosition =
                static_cast<float>(delayWritePosition) - delaySamples;

            while (readPosition < 0.0f)
                readPosition += static_cast<float>(delayCapacity);

            while (readPosition >= delayCapacity)
                readPosition -= static_cast<float>(delayCapacity);

            const int indexA = static_cast<int>(readPosition);
            const int indexB = (indexA + 1) % delayCapacity;
            const float fraction =
                readPosition - static_cast<float>(indexA);

            const float sampleA = delayBuffer.getSample(channel, indexA);
            const float sampleB = delayBuffer.getSample(channel, indexB);

            const float delayed =
                sampleA + (sampleB - sampleA) * fraction;

            const float tremoloDepth = normDepth * 0.5f;

            const float tremoloGain =
                1.0f - tremoloDepth * (0.5f + 0.5f * lfo);

            output = applyCharacter(
                delayed * tremoloGain,
                character);

            break;
        }

        case 2: // Tonal Wavefold
        {
            output = applyWavefold(output, normDrive);
            output = applyCharacter(output, character);
            break;
        }

        case 3: // Tonal Fuzz
        default:
        {
            output = applyFuzz(output, normDrive);
            output = applyCharacter(output, character);
            break;
        }
    }

    return onePoleLowPass(
        output,
        toneState,
        toneCoefficient);
}

// ============================================================
// CLASSIC DIST DSP
// ============================================================

static float processClassicDistSample(
    float input,
    int mode,
    int character,
    float drive,
    float bias,
    float body,
    float toneCoefficient,
    float& toneState) noexcept
{
    float output = input;

    const float normDrive = clamp01(drive / 10.0f);
    const float normBias = clamp01(bias / 10.0f);
    const float normBody = clamp01(body / 10.0f);

    const float biasAmount = (normBias - 0.5f) * 0.6f;
    const float bodyGain = 0.75f + normBody * 0.75f;

    output = (output + biasAmount) * bodyGain;
    output *= 1.0f + normDrive * 14.0f;

    switch (mode)
    {
        case 0: // Drive
            output = std::tanh(output);
            break;

        case 1: // Overdrive
            output = applyCharacter(output * 0.8f, character);
            break;

        case 2: // Distortion
            output = applyCharacter(output * 1.5f, character);
            break;

        case 3: // Fuzz
        default:
            output = std::tanh(output * 2.5f);
            output = std::copysign(
                std::sqrt(std::abs(output)),
                output);
            break;
    }

    return onePoleLowPass(
        output,
        toneState,
        toneCoefficient);
}
// ============================================================
// AUDIO PROCESSING
// ============================================================

void MODTIONAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer,
    juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();

    if (numSamples <= 0)
        return;

    const int inputChannels = getTotalNumInputChannels();
    const int outputChannels = getTotalNumOutputChannels();

    for (int ch = inputChannels; ch < outputChannels; ++ch)
        buffer.clear(ch, 0, numSamples);

    if (dryBuffer.getNumSamples() <= 0
        || modDelayBuffer.getNumSamples() <= 0)
    {
        return;
    }

    const int numChannels = juce::jmin(
        inputChannels,
        juce::jmin(
            buffer.getNumChannels(),
            juce::jmin(
                dryBuffer.getNumChannels(),
                modDelayBuffer.getNumChannels())));

    if (numChannels <= 0)
        return;

    const double sampleRate = juce::jmax(1.0, getSampleRate());
    const float safeRate = static_cast<float>(sampleRate);

    // --------------------------------------------------------
    // Read chain snapshot.
    // --------------------------------------------------------

    const int chainCount = juce::jlimit(
        0,
        maxAudioChainEffects,
        audioChainCount.load(std::memory_order_acquire));

    std::array<int, maxAudioChainEffects> chainTypes {};
    std::array<bool, maxAudioChainEffects> chainEnabled {};
    std::array<float, maxAudioChainEffects> chainMixTargets {};

    for (int i = 0; i < chainCount; ++i)
    {
        const auto index = static_cast<std::size_t>(i);

        chainTypes[index] = audioChainTypes[index].load(
            std::memory_order_relaxed);

        chainEnabled[index] = audioChainEnabled[index].load(
            std::memory_order_relaxed);

        chainMixTargets[index] = clamp01(
            audioChainMix[index].load(
                std::memory_order_relaxed));
    }

    // Update chain Mix targets once per block. The smoother itself
    // advances once per sample below, shared by every audio channel.
    for (int slot = 0; slot < chainCount; ++slot)
    {
        const auto index = static_cast<std::size_t>(slot);
        chainMixSmoothers[index].setTargetValue(chainMixTargets[index]);
    }

    // --------------------------------------------------------
    // Global controls.
    // --------------------------------------------------------

    const float driveTarget =
        driveParam != nullptr ? driveParam->load() : 0.0f;

    const float outputTarget =
        outputParam != nullptr ? outputParam->load() : 1.0f;

    if (std::abs(driveSmoother.getTargetValue() - driveTarget) > 1.0e-5f)
        driveSmoother.setTargetValue(driveTarget);

    if (std::abs(outputSmoother.getTargetValue() - outputTarget) > 1.0e-5f)
        outputSmoother.setTargetValue(outputTarget);

    const bool bypassTarget =
        readBoolParameter(bypassParam, false);

    if (bypassTarget != lastBypassTargetState)
    {
        bypassSmoother.setTargetValue(
            bypassTarget ? 1.0f : 0.0f);

        lastBypassTargetState = bypassTarget;
    }

    // --------------------------------------------------------
    // Update parameter smoother targets.
    // --------------------------------------------------------

    if (modPitchParam)
        modPitchSmoother.setTargetValue(modPitchParam->load());

    if (modRateParam)
        modRateSmoother.setTargetValue(modRateParam->load());

    if (modDepthParam)
        modDepthSmoother.setTargetValue(modDepthParam->load());

    if (modDriveParam)
        modDriveSmoother.setTargetValue(modDriveParam->load());

    if (modToneParam)
        modToneSmoother.setTargetValue(modToneParam->load());

    if (modMixParam)
        modMixSmoother.setTargetValue(modMixParam->load());

    if (clsDriveParam)
        clsDriveSmoother.setTargetValue(clsDriveParam->load());

    if (clsToneParam)
        clsToneSmoother.setTargetValue(clsToneParam->load());

    if (clsBiasParam)
        clsBiasSmoother.setTargetValue(clsBiasParam->load());

    if (clsBodyParam)
        clsBodySmoother.setTargetValue(clsBodyParam->load());

    if (clsMixParam)
        clsMixSmoother.setTargetValue(clsMixParam->load());

    if (masterOutputParam)
        masterOutputSmoother.setTargetValue(masterOutputParam->load());
    // --------------------------------------------------------
    // Effect switches and selectors.
    // --------------------------------------------------------

    const bool modEnabled =
        readBoolParameter(modOnParam, true)
        && !readBoolParameter(modBypassParam, false);

    const int modMode = readChoiceParameter(
        modModeParam, 0, 0, 3);

    const int modCharacter = readChoiceParameter(
        modCharacterParam, 0, 0, 2);

    const bool classicEnabled =
        readBoolParameter(clsOnParam, true)
        && !readBoolParameter(clsBypassParam, false);

    const int classicMode = readChoiceParameter(
        clsModeParam, 0, 0, 3);

    const int classicCharacter = readChoiceParameter(
        clsCharacterParam, 0, 0, 2);

    // --------------------------------------------------------
    // Precalculate filter coefficients once per block.
    // --------------------------------------------------------

    const float modToneValue = modToneParam != nullptr
        ? clamp01(modToneParam->load() / 10.0f)
        : 0.0f;

    const float clsToneValue = clsToneParam != nullptr
        ? clamp01(clsToneParam->load() / 10.0f)
        : 0.0f;

    const float modCutoff =
        juce::jlimit(20.0f, safeRate * 0.45f,
                     500.0f + modToneValue * 17500.0f);

    const float clsCutoff =
        juce::jlimit(20.0f, safeRate * 0.45f,
                     500.0f + clsToneValue * 17500.0f);

    const float modToneCoefficient =
        1.0f - std::exp(-2.0f * pi * modCutoff / safeRate);

    const float clsToneCoefficient =
        1.0f - std::exp(-2.0f * pi * clsCutoff / safeRate);

    const int delayCapacity = modDelayBuffer.getNumSamples();

    int samplesProcessed = 0;

    while (samplesProcessed < numSamples)
    {
        const int chunkSize = juce::jmin(
            numSamples - samplesProcessed,
            dryBuffer.getNumSamples());

        for (int ch = 0; ch < numChannels; ++ch)
        {
            dryBuffer.copyFrom(
                ch,
                0,
                buffer,
                ch,
                samplesProcessed,
                chunkSize);
        }

        for (int i = 0; i < chunkSize; ++i)
        {
            const int sampleIndex = samplesProcessed + i;

            const float globalDrive = driveSmoother.getNextValue();
            const float outputGain = outputSmoother.getNextValue();
            const float bypassMix = bypassSmoother.getNextValue();

            const float sModPitch = modPitchSmoother.getNextValue();
            const float sModRate = modRateSmoother.getNextValue();
            const float sModDepth = modDepthSmoother.getNextValue();
            const float sModDrive = modDriveSmoother.getNextValue();
            const float sModTone = modToneSmoother.getNextValue();
            const float sModMix = modMixSmoother.getNextValue();

            const float sClsDrive = clsDriveSmoother.getNextValue();
            const float sClsTone = clsToneSmoother.getNextValue();
            const float sClsBias = clsBiasSmoother.getNextValue();
            const float sClsBody = clsBodySmoother.getNextValue();
            const float sClsMix = clsMixSmoother.getNextValue();

            const float rawMasterOut = masterOutputSmoother.getNextValue();
            const float sMasterOutput = clamp01(rawMasterOut / 10.0f);

            // Advance each slot Mix smoother exactly once per sample.
            // Both stereo channels then use the same interpolated value.
            std::array<float, maxAudioChainEffects> slotMixValues {};

            for (int slot = 0; slot < chainCount; ++slot)
            {
                const auto index = static_cast<std::size_t>(slot);
                slotMixValues[index] =
                    chainMixSmoothers[index].getNextValue();
            }

            const float lfoRate =
                0.1f * std::pow(120.0f, clamp01(sModRate / 10.0f));

            const double phaseIncrement =
                static_cast<double>(lfoRate / safeRate);

            const float lfo = std::sin(
                static_cast<float>(
                    modLfoPhase
                    * 2.0
                    * juce::MathConstants<double>::pi));

            // Write all channels before reading the delay line.
            for (int ch = 0; ch < numChannels; ++ch)
            {
                modDelayBuffer.setSample(
                    ch,
                    modDelayWritePosition,
                    dryBuffer.getSample(ch, i));
            }

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float dry = dryBuffer.getSample(ch, i);

                float signal =
                    dry * (1.0f + globalDrive * 2.0f);

                // ------------------------------------------------
                // Process effects in the actual chain order.
                // ------------------------------------------------

                for (int slot = 0; slot < chainCount; ++slot)
                {
                    const auto index = static_cast<std::size_t>(slot);

                    if (!chainEnabled[index])
                        continue;

                    const float slotMix = slotMixValues[index];

                    if (slotMix <= 0.00001f)
                        continue;

                    const int effectType = chainTypes[index];

                    // --------------------------------------------
                    // MOD DIST
                    // --------------------------------------------

                    if (effectType
                        == static_cast<int>(
                            modtion::EffectType::ModDist))
                    {
                        if (!modEnabled)
                            continue;

                        const float effectMix =
                            clamp01(sModMix / 10.0f) * slotMix;

                        if (effectMix <= 0.00001f)
                            continue;

                        const float processed = processModDistSample(
                            signal,
                            ch,
                            modMode,
                            modCharacter,
                            sModPitch,
                            sModDepth,
                            sModDrive,
                            modToneCoefficient,
                            lfo,
                            sampleRate,
                            modDelayBuffer,
                            modDelayWritePosition,
                            modToneState[juce::jmin(ch, 1)]);

                        signal =
                            signal * (1.0f - effectMix)
                            + processed * effectMix;
                    }

                    // --------------------------------------------
                    // CLASSIC DIST
                    // --------------------------------------------

                    else if (effectType
                        == static_cast<int>(
                            modtion::EffectType::ClassicDist))
                    {
                        if (!classicEnabled)
                            continue;

                        const float effectMix =
                            clamp01(sClsMix / 10.0f) * slotMix;

                        if (effectMix <= 0.00001f)
                            continue;

                        const float processed = processClassicDistSample(
                            signal,
                            classicMode,
                            classicCharacter,
                            sClsDrive,
                            sClsBias,
                            sClsBody,
                            clsToneCoefficient,
                            classicToneState[juce::jmin(ch, 1)]);

                        signal =
                            signal * (1.0f - effectMix)
                            + processed * effectMix;
                    }
                }

                // ------------------------------------------------
                // OUTPUT
                // ------------------------------------------------

                const float wet =
                    signal * outputGain * sMasterOutput;

                const float globalDryGain = bypassMix;
                const float globalWetGain = 1.0f - bypassMix;

                const float finalSample =
                    dry * globalDryGain
                    + wet * globalWetGain;

                buffer.setSample(
                    ch,
                    sampleIndex,
                    std::isfinite(finalSample)
                        ? finalSample
                        : 0.0f);
            }

            modDelayWritePosition =
                (modDelayWritePosition + 1) % delayCapacity;

            modLfoPhase += phaseIncrement;

            if (modLfoPhase >= 1.0)
                modLfoPhase -= 1.0;
        }

        samplesProcessed += chunkSize;
    }

    // --------------------------------------------------------
    // Output peak metering.
    // --------------------------------------------------------

    float leftPeak = 0.0f;
    float rightPeak = 0.0f;

    if (numChannels > 0)
        leftPeak = buffer.getMagnitude(0, 0, numSamples);

    if (numChannels > 1)
        rightPeak = buffer.getMagnitude(1, 0, numSamples);
    else
        rightPeak = leftPeak;

    outputPeakLeft.store(leftPeak, std::memory_order_relaxed);
    outputPeakRight.store(rightPeak, std::memory_order_relaxed);
}
// ============================================================
// EDITOR
// ============================================================

juce::AudioProcessorEditor* MODTIONAudioProcessor::createEditor()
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

// ============================================================
// MIDI AND TAIL
// ============================================================

bool MODTIONAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool MODTIONAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool MODTIONAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double MODTIONAudioProcessor::getTailLengthSeconds() const
{
    return 0.011;
}

// ============================================================
// PROGRAMS
// ============================================================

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

const juce::String MODTIONAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void MODTIONAudioProcessor::changeProgramName(
    int index,
    const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

// ============================================================
// STATE
// ============================================================

void MODTIONAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();

    juce::ValueTree chainState("EFFECT_CHAIN");

    for (int i = 0; i < getChainSize(); ++i)
    {
        modtion::EffectInstance entry;

        if (!getChainEntry(i, entry))
            continue;

        juce::ValueTree effectState("EFFECT");
        effectState.setProperty(
            "id",
            static_cast<juce::int64>(entry.id),
            nullptr);
        effectState.setProperty(
            "type",
            static_cast<int>(entry.type),
            nullptr);
        effectState.setProperty(
            "enabled",
            entry.enabled,
            nullptr);
        effectState.setProperty(
            "mix",
            entry.mix,
            nullptr);

        chainState.addChild(effectState, -1, nullptr);
    }

    state.addChild(chainState, -1, nullptr);

    juce::MemoryOutputStream stream(destData, true);
    state.writeToStream(stream);
}

void MODTIONAudioProcessor::setStateInformation(
    const void* data,
    int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    juce::MemoryInputStream stream(
        data,
        static_cast<size_t>(sizeInBytes),
        false);

    auto restoredState =
        juce::ValueTree::readFromStream(stream);

    if (!restoredState.isValid()
        || !restoredState.hasType(apvts.state.getType()))
    {
        return;
    }

    const auto chainState =
        restoredState.getChildWithName("EFFECT_CHAIN");

    if (chainState.isValid())
    {
        constexpr auto maxSavedEffects =
            modtion::ChainModel::maxEffects;

        std::array<modtion::EffectInstance, maxSavedEffects> restoredEffects {};
        bool validChain = chainState.getNumChildren()
            <= static_cast<int>(maxSavedEffects);

        const int effectCount = validChain
            ? chainState.getNumChildren()
            : 0;

        for (int i = 0; validChain && i < effectCount; ++i)
        {
            const auto effectState = chainState.getChild(i);

            if (!effectState.hasType("EFFECT"))
            {
                validChain = false;
                break;
            }

            const auto idValue = effectState.getProperty("id", 0);
            const auto typeValue = effectState.getProperty("type", -1);
            const auto enabledValue =
                effectState.getProperty("enabled", true);
            const auto mixValue = effectState.getProperty("mix", 10.0f);

            const auto id = static_cast<std::uint32_t>(
                static_cast<juce::int64>(idValue));

            const int type = static_cast<int>(typeValue);
            const float mix = static_cast<float>(mixValue);

            if (id == 0
                || type < 0
                || type >= static_cast<int>(modtion::effectLibrary.size())
                || !std::isfinite(mix))
            {
                validChain = false;
                break;
            }

            restoredEffects[static_cast<std::size_t>(i)] =
                modtion::EffectInstance {
                    id,
                    static_cast<modtion::EffectType>(type),
                    static_cast<bool>(enabledValue),
                    juce::jlimit(0.0f, 10.0f, mix)
                };
        }

        if (validChain
            && chainModel.restore(
                restoredEffects.data(),
                static_cast<std::size_t>(effectCount)))
        {
            publishChainSnapshot();
        }
    }

    // Keep the custom chain node out of APVTS parameter state.
    auto parameterState = restoredState.createCopy();
    const int chainIndex =
        parameterState.indexOf(parameterState.getChildWithName("EFFECT_CHAIN"));

    if (chainIndex >= 0)
        parameterState.removeChild(chainIndex, nullptr);

    apvts.replaceState(parameterState);
}

// ============================================================
// OUTPUT METERS
// ============================================================

float MODTIONAudioProcessor::getOutputPeakLeft() const noexcept
{
    return outputPeakLeft.load(std::memory_order_relaxed);
}

float MODTIONAudioProcessor::getOutputPeakRight() const noexcept
{
    return outputPeakRight.load(std::memory_order_relaxed);
}

// ============================================================
// UI STATE
// ============================================================

void MODTIONAudioProcessor::setUiScale(float newScale) noexcept
{
    if (std::isfinite(newScale))
        savedUiScale.store(
            juce::jlimit(0.5f, 2.0f, newScale),
            std::memory_order_relaxed);
}

float MODTIONAudioProcessor::getUiScale() const noexcept
{
    return savedUiScale.load(std::memory_order_relaxed);
}

void MODTIONAudioProcessor::setDisplayPage(int page) noexcept
{
    savedDisplayPage.store(
        juce::jmax(0, page),
        std::memory_order_relaxed);
}

int MODTIONAudioProcessor::getDisplayPage() const noexcept
{
    return savedDisplayPage.load(std::memory_order_relaxed);
}

// ============================================================
// CHAIN MODEL API
// Message-thread access.
// ============================================================

int MODTIONAudioProcessor::getChainSize() const noexcept
{
    return static_cast<int>(chainModel.size());
}

bool MODTIONAudioProcessor::getChainEntry(
    int index,
    modtion::EffectInstance& destination) const noexcept
{
    if (index < 0)
        return false;

    return chainModel.getAt(
        static_cast<std::size_t>(index),
        destination);
}

bool MODTIONAudioProcessor::addEffectToChain(
    modtion::EffectType type,
    std::uint32_t* newId) noexcept
{
    const bool added = chainModel.add(
        type,
        newId,
        10.0f);

    if (added)
        publishChainSnapshot();

    return added;
}

bool MODTIONAudioProcessor::removeEffectFromChain(
    std::uint32_t instanceId) noexcept
{
    const bool removed = chainModel.remove(instanceId);

    if (removed)
        publishChainSnapshot();

    return removed;
}

bool MODTIONAudioProcessor::moveEffectInChain(
    std::uint32_t instanceId,
    int newIndex) noexcept
{
    if (newIndex < 0)
        return false;

    const bool moved = chainModel.move(
        instanceId,
        static_cast<std::size_t>(newIndex));

    if (moved)
        publishChainSnapshot();

    return moved;
}

bool MODTIONAudioProcessor::setChainEffectEnabled(
    std::uint32_t instanceId,
    bool enabled) noexcept
{
    const bool changed =
        chainModel.setEnabled(instanceId, enabled);

    if (changed)
        publishChainSnapshot();

    return changed;
}

bool MODTIONAudioProcessor::setChainEffectMix(
    std::uint32_t instanceId,
    float mix) noexcept
{
    const bool changed =
        chainModel.setMix(instanceId, mix);

    if (changed)
        publishChainSnapshot();

    return changed;
}

// ============================================================
// PLUGIN FACTORY
// ============================================================

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MODTIONAudioProcessor();
}