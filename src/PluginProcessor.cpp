
#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

namespace
{
    constexpr float pi = 3.14159265358979323846f;

    float clamp01(float value)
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

        const float value =
            parameter->load(std::memory_order_relaxed);

        if (!std::isfinite(value))
            return fallback;

        return juce::jlimit(
            minimum,
            maximum,
            juce::roundToInt(value)
        );
    }

    bool readBoolParameter(
        const std::atomic<float>* parameter,
        bool fallback) noexcept
    {
        if (parameter == nullptr)
            return fallback;

        const float value =
            parameter->load(std::memory_order_relaxed);

        return std::isfinite(value)
            ? value > 0.5f
            : fallback;
    }

    float tubeShape(float input)
    {
        return std::tanh(input * 1.5f) / std::tanh(1.5f);
    }

    float digitalShape(float input)
    {
        return juce::jlimit(-1.0f, 1.0f, input);
    }

    float hybridShape(float input)
    {
        return 0.5f * tubeShape(input)
             + 0.5f * digitalShape(input);
    }

    float applyCharacter(float input, int character)
    {
        switch (character)
        {
            case 0: return tubeShape(input);
            case 1: return digitalShape(input);
            default: return hybridShape(input);
        }
    }

    float applyWavefold(float input, float amount)
    {
        const float drive = 1.0f + amount * 7.0f;
        const float x = input * drive;

        return std::asin(std::sin(x)) * (2.0f / pi);
    }

    float applyFuzz(float input, float amount)
    {
        const float drive = 1.0f + amount * 12.0f;
        return std::tanh(input * drive);
    }

    float onePoleLowPass(
        float input,
        float& state,
        float cutoff,
        float sampleRate)
    {
        cutoff = juce::jlimit(
            20.0f,
            sampleRate * 0.45f,
            cutoff
        );

        const float coefficient =
            1.0f - std::exp(
                -2.0f * pi * cutoff / sampleRate
            );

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

    // MOD DIST parameter pointers.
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

    // CLASSIC DIST parameter pointers.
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

    // Initial chain metadata mirrors the two existing legacy effects.
    // This does not change the actual DSP order or DSP behaviour.
    chainModel.add(
        modtion::EffectType::ModDist,
        nullptr,
        0.0f
    );

    chainModel.add(
        modtion::EffectType::ClassicDist,
        nullptr,
        0.0f
    );
}

// ============================================================
// PARAMETER LAYOUT
// Keep all existing parameter IDs, types, ranges and defaults.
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
        juce::StringArray { "Tube", "Digital", "Hybrid" }, 0));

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
        juce::StringArray { "Tube", "Digital", "Hybrid" }, 0));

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
// PREPARE TO PLAY
// ============================================================

void MODTIONAudioProcessor::prepareToPlay(
    double sampleRate,
    int samplesPerBlock)
{
    const double safeSampleRate = juce::jmax(1.0, sampleRate);

    driveSmoother.reset(safeSampleRate, 0.05);
    outputSmoother.reset(safeSampleRate, 0.05);
    bypassSmoother.reset(safeSampleRate, 0.1);

    driveSmoother.setCurrentAndTargetValue(
        driveParam != nullptr ? driveParam->load() : 0.0f
    );

    outputSmoother.setCurrentAndTargetValue(
        outputParam != nullptr ? outputParam->load() : 1.0f
    );

    const float initialBypass =
        bypassParam != nullptr ? bypassParam->load() : 0.0f;

    bypassSmoother.setCurrentAndTargetValue(initialBypass);
    lastBypassTargetState = initialBypass > 0.5f;

    const double smoothTime = 0.02;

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
        masterOutputSmoother.setCurrentAndTargetValue(masterOutputParam->load());

    const int maxChannels = juce::jmax(
        1,
        juce::jmax(
            getTotalNumInputChannels(),
            getTotalNumOutputChannels()
        )
    );

    const int safeBlockSize = juce::jmax(1, samplesPerBlock + 64);

    dryBuffer.setSize(
        maxChannels,
        safeBlockSize,
        false,
        true,
        false
    );

    const int delayCapacity = juce::jmax(
        64,
        static_cast<int>(safeSampleRate * 0.02) + 16
    );

    modDelayBuffer.setSize(
        maxChannels,
        delayCapacity,
        false,
        true,
        false
    );

    modDelayBuffer.clear();

    modDelayWritePosition = 0;
    modLfoPhase = 0.0;

    for (int ch = 0; ch < 2; ++ch)
    {
        modToneState[ch] = 0.0f;
        classicToneState[ch] = 0.0f;
    }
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
                modDelayBuffer.getNumChannels()
            )
        )
    );

    if (numChannels <= 0)
        return;

    const double sampleRate = juce::jmax(
        1.0,
        getSampleRate()
    );

    // Global controls.
    const float driveTarget =
        driveParam != nullptr ? driveParam->load() : 0.0f;

    const float outputTarget =
        outputParam != nullptr ? outputParam->load() : 1.0f;

    if (std::abs(driveSmoother.getTargetValue() - driveTarget) > 1.0e-5f)
        driveSmoother.setTargetValue(driveTarget);

    if (std::abs(outputSmoother.getTargetValue() - outputTarget) > 1.0e-5f)
        outputSmoother.setTargetValue(outputTarget);

    const bool bypassTarget =
        bypassParam != nullptr && bypassParam->load() > 0.5f;

    if (bypassTarget != lastBypassTargetState)
    {
        bypassSmoother.setTargetValue(
            bypassTarget ? 1.0f : 0.0f
        );

        lastBypassTargetState = bypassTarget;
    }

    // Update smoother targets once per block.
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

    // MOD DIST flags and selectors.
    const bool modEnabled =
        readBoolParameter(modOnParam, true);

    const bool modBypassed =
        readBoolParameter(modBypassParam, false);

    const int modMode = readChoiceParameter(
        modModeParam,
        0,
        0,
        3
    );

    const int modCharacter = readChoiceParameter(
        modCharacterParam,
        0,
        0,
        2
    );

    // CLASSIC DIST flags and selectors.
    const bool classicEnabled =
        readBoolParameter(clsOnParam, true);

    const bool classicBypassed =
        readBoolParameter(clsBypassParam, false);

    const int classicMode = readChoiceParameter(
        clsModeParam,
        0,
        0,
        3
    );

    const int classicCharacter = readChoiceParameter(
        clsCharacterParam,
        0,
        0,
        2
    );

    const int delayCapacity = modDelayBuffer.getNumSamples();

    int samplesProcessed = 0;

    while (samplesProcessed < numSamples)
    {
        const int chunkSize = juce::jmin(
            numSamples - samplesProcessed,
            dryBuffer.getNumSamples()
        );

        for (int ch = 0; ch < numChannels; ++ch)
        {
            dryBuffer.copyFrom(
                ch,
                0,
                buffer,
                ch,
                samplesProcessed,
                chunkSize
            );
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

            const float lfoRate =
                0.1f * std::pow(120.0f, sModRate / 10.0f);

            const double phaseIncrement =
                static_cast<double>(lfoRate / sampleRate);

            const float globalDryGain = bypassMix;
            const float globalWetGain = 1.0f - bypassMix;

            const float lfo = std::sin(
                static_cast<float>(
                    modLfoPhase
                    * 2.0
                    * juce::MathConstants<double>::pi
                )
            );

            // Write all channels before reading the delay line.
            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float input = dryBuffer.getSample(ch, i);

                modDelayBuffer.setSample(
                    ch,
                    modDelayWritePosition,
                    input
                );
            }

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float dry = dryBuffer.getSample(ch, i);

                float signal = dry * (1.0f + globalDrive * 2.0f);

                // ------------------------------------------------
                // MOD DIST
                // ------------------------------------------------

                if (modEnabled && !modBypassed)
                {
                    float modSignal = signal;

                    const float normModDepth = sModDepth / 10.0f;
                    const float normModDrive = sModDrive / 10.0f;
                    const float normModTone = sModTone / 10.0f;
                    const float normModMix = sModMix / 10.0f;

                    switch (modMode)
                    {
                        case 0: // Tonal Drive
                        {
                            const float driven =
                                modSignal * (1.0f + normModDrive * 9.0f);

                            modSignal = applyCharacter(
                                driven,
                                modCharacter
                            );

                            break;
                        }

                        case 1: // Pitch Pulse: pitch + tremolo
                        {
                            const float pitchAmount =
                                std::abs(sModPitch - 5.0f) / 5.0f;

                            const float delayModulation =
                                normModDepth
                                * pitchAmount
                                * static_cast<float>(sampleRate * 0.004);

                            const float baseDelay =
                                static_cast<float>(sampleRate * 0.006);

                            const float delaySamples = juce::jlimit(
                                2.0f,
                                static_cast<float>(delayCapacity - 2),
                                baseDelay + lfo * delayModulation
                            );

                            float readPosition =
                                static_cast<float>(modDelayWritePosition)
                                - delaySamples;

                            while (readPosition < 0.0f)
                                readPosition += static_cast<float>(delayCapacity);

                            while (readPosition >= delayCapacity)
                                readPosition -= static_cast<float>(delayCapacity);

                            const int indexA =
                                static_cast<int>(readPosition);

                            const int indexB =
                                (indexA + 1) % delayCapacity;

                            const float fraction =
                                readPosition - static_cast<float>(indexA);

                            const float sampleA =
                                modDelayBuffer.getSample(ch, indexA);

                            const float sampleB =
                                modDelayBuffer.getSample(ch, indexB);

                            const float pitchSignal =
                                sampleA + (sampleB - sampleA) * fraction;

                            const float tremoloDepth = normModDepth * 0.5f;

                            const float tremoloGain =
                                1.0f - tremoloDepth * (0.5f + 0.5f * lfo);

                            modSignal = pitchSignal * tremoloGain;

                            modSignal = applyCharacter(
                                modSignal,
                                modCharacter
                            );

                            break;
                        }

                        case 2: // Tonal Wavefold
                        {
                            modSignal = applyWavefold(
                                modSignal,
                                normModDrive
                            );

                            modSignal = applyCharacter(
                                modSignal,
                                modCharacter
                            );

                            break;
                        }

                        case 3: // Tonal Fuzz
                        default:
                        {
                            modSignal = applyFuzz(
                                modSignal,
                                normModDrive
                            );

                            modSignal = applyCharacter(
                                modSignal,
                                modCharacter
                            );

                            break;
                        }
                    }

                    const float modCutoff =
                        500.0f + normModTone * 17500.0f;

                    modSignal = onePoleLowPass(
                        modSignal,
                        modToneState[juce::jmin(ch, 1)],
                        modCutoff,
                        static_cast<float>(sampleRate)
                    );

                    signal =
                        signal * (1.0f - normModMix)
                        + modSignal * normModMix;
                }

                // ------------------------------------------------
                // CLASSIC DIST
                // ------------------------------------------------

                if (classicEnabled && !classicBypassed)
                {
                    float classicSignal = signal;

                    const float normClsDrive = sClsDrive / 10.0f;
                    const float normClsTone = sClsTone / 10.0f;
                    const float normClsBias = sClsBias / 10.0f;
                    const float normClsBody = sClsBody / 10.0f;
                    const float normClsMix = sClsMix / 10.0f;

                    const float biasAmount =
                        (normClsBias - 0.5f) * 0.6f;

                    const float bodyGain =
                        0.75f + normClsBody * 0.75f;

                    classicSignal =
                        (classicSignal + biasAmount) * bodyGain;

                    const float classicDriveAmount =
                        1.0f + normClsDrive * 14.0f;

                    classicSignal *= classicDriveAmount;

                    switch (classicMode)
                    {
                        case 0: // Drive
                            classicSignal = std::tanh(classicSignal);
                            break;

                        case 1: // Overdrive
                            classicSignal = applyCharacter(
                                classicSignal * 0.8f,
                                classicCharacter
                            );
                            break;

                        case 2: // Distortion
                            classicSignal = applyCharacter(
                                classicSignal * 1.5f,
                                classicCharacter
                            );
                            break;

                        case 3: // Fuzz
                        default:
                            classicSignal = std::tanh(
                                classicSignal * 2.5f
                            );

                            classicSignal =
                                std::copysign(
                                    std::sqrt(std::abs(classicSignal)),
                                    classicSignal
                                );

                            break;
                    }

                    const float classicCutoff =
                        500.0f + normClsTone * 17500.0f;

                    classicSignal = onePoleLowPass(
                        classicSignal,
                        classicToneState[juce::jmin(ch, 1)],
                        classicCutoff,
                        static_cast<float>(sampleRate)
                    );

                    signal =
                        signal * (1.0f - normClsMix)
                        + classicSignal * normClsMix;
                }

                // ------------------------------------------------
                // OUTPUT
                // ------------------------------------------------

                const float wet =
                    signal * outputGain * sMasterOutput;

                const float finalSample =
                    dry * globalDryGain
                    + wet * globalWetGain;

                buffer.setSample(
                    ch,
                    sampleIndex,
                    std::isfinite(finalSample)
                        ? finalSample
                        : 0.0f
                );
            }

            modDelayWritePosition =
                (modDelayWritePosition + 1) % delayCapacity;

            modLfoPhase += phaseIncrement;

            if (modLfoPhase >= 1.0)
                modLfoPhase -= 1.0;
        }

        samplesProcessed += chunkSize;
    }

    // Output peak metering.
    float leftPeak = 0.0f;
    float rightPeak = 0.0f;

    if (numChannels > 0)
        leftPeak = buffer.getMagnitude(0, 0, numSamples);

    if (numChannels > 1)
        rightPeak = buffer.getMagnitude(1, 0, numSamples);
    else
        rightPeak = leftPeak;

    outputPeakLeft.store(leftPeak);
    outputPeakRight.store(rightPeak);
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
// Existing APVTS state format is intentionally unchanged.
// ============================================================

void MODTIONAudioProcessor::getStateInformation(
    juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, true);
    apvts.state.writeToStream(stream);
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
        false
    );

    auto restoredState =
        juce::ValueTree::readFromStream(stream);

    if (restoredState.isValid()
        && restoredState.hasType(apvts.state.getType()))
    {
        apvts.replaceState(restoredState);
    }
}

// ============================================================
// OUTPUT METERS
// ============================================================

float MODTIONAudioProcessor::getOutputPeakLeft() const noexcept
{
    return outputPeakLeft.load();
}

float MODTIONAudioProcessor::getOutputPeakRight() const noexcept
{
    return outputPeakRight.load();
}

// ============================================================
// UI STATE
// ============================================================

void MODTIONAudioProcessor::setUiScale(float newScale) noexcept
{
    savedUiScale.store(newScale);
}

float MODTIONAudioProcessor::getUiScale() const noexcept
{
    return savedUiScale.load();
}

void MODTIONAudioProcessor::setDisplayPage(int page) noexcept
{
    savedDisplayPage.store(page);
}

int MODTIONAudioProcessor::getDisplayPage() const noexcept
{
    return savedDisplayPage.load();
}

// ============================================================
// CHAIN MODEL API
// Message Thread only. No audio-thread access.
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
        destination
    );
}

bool MODTIONAudioProcessor::addEffectToChain(
    modtion::EffectType type,
    std::uint32_t* newId) noexcept
{
    return chainModel.add(type, newId);
}

bool MODTIONAudioProcessor::removeEffectFromChain(
    std::uint32_t instanceId) noexcept
{
    return chainModel.remove(instanceId);
}

bool MODTIONAudioProcessor::moveEffectInChain(
    std::uint32_t instanceId,
    int newIndex) noexcept
{
    if (newIndex < 0)
        return false;

    return chainModel.move(
        instanceId,
        static_cast<std::size_t>(newIndex)
    );
}

bool MODTIONAudioProcessor::setChainEffectEnabled(
    std::uint32_t instanceId,
    bool enabled) noexcept
{
    return chainModel.setEnabled(instanceId, enabled);
}

bool MODTIONAudioProcessor::setChainEffectMix(
    std::uint32_t instanceId,
    float mix) noexcept
{
    return chainModel.setMix(instanceId, mix);
}

// ============================================================
// PLUGIN FACTORY
// ============================================================

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MODTIONAudioProcessor();
}
