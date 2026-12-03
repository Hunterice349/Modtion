#pragma once

#include <JuceHeader.h>
#include <atomic>

class MODTIONAudioProcessor : public juce::AudioProcessor
{
public:
    MODTIONAudioProcessor();
    ~MODTIONAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(
        juce::AudioBuffer<float>& buffer,
        juce::MidiBuffer& midiMessages
    ) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;

    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;

    void changeProgramName(
        int index,
        const juce::String& newName
    ) override;

    void getStateInformation(
        juce::MemoryBlock& destData
    ) override;

    void setStateInformation(
        const void* data,
        int sizeInBytes
    ) override;

    juce::AudioProcessorValueTreeState apvts;

    float getOutputPeakLeft() const noexcept;
    float getOutputPeakRight() const noexcept;

    void setUiScale(float newScale) noexcept;
    float getUiScale() const noexcept;

    void setDisplayPage(int page) noexcept;
    int getDisplayPage() const noexcept;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout
    createParameterLayout();

    std::atomic<float>* driveParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    juce::SmoothedValue<
        float,
        juce::ValueSmoothingTypes::Linear
    > driveSmoother;

    juce::SmoothedValue<
        float,
        juce::ValueSmoothingTypes::Linear
    > outputSmoother;

    juce::LinearSmoothedValue<float> bypassSmoother;

    bool lastBypassTargetState = false;

    juce::AudioBuffer<float> dryBuffer;

    // Pitch Pulse delay memory
    juce::AudioBuffer<float> modDelayBuffer;
    int modDelayWritePosition = 0;
    double modLfoPhase = 0.0;

    // Tone filter states
    float modToneState[2] = { 0.0f, 0.0f };
    float classicToneState[2] = { 0.0f, 0.0f };

    // --- NEW SMOOTHERS FOR MOD DIST ---
    std::atomic<float>* modPitchParam = nullptr;
    std::atomic<float>* modRateParam = nullptr;
    std::atomic<float>* modDepthParam = nullptr;
    std::atomic<float>* modDriveParam = nullptr;
    std::atomic<float>* modToneParam = nullptr;
    std::atomic<float>* modMixParam = nullptr;

    juce::LinearSmoothedValue<float> modPitchSmoother;
    juce::LinearSmoothedValue<float> modRateSmoother;
    juce::LinearSmoothedValue<float> modDepthSmoother;
    juce::LinearSmoothedValue<float> modDriveSmoother;
    juce::LinearSmoothedValue<float> modToneSmoother;
    juce::LinearSmoothedValue<float> modMixSmoother;

    // --- NEW SMOOTHERS FOR CLASSIC DIST ---
    std::atomic<float>* clsDriveParam = nullptr;
    std::atomic<float>* clsToneParam = nullptr;
    std::atomic<float>* clsBiasParam = nullptr;
    std::atomic<float>* clsBodyParam = nullptr;
    std::atomic<float>* clsMixParam = nullptr;
    std::atomic<float>* masterOutputParam = nullptr;

    juce::LinearSmoothedValue<float> clsDriveSmoother;
    juce::LinearSmoothedValue<float> clsToneSmoother;
    juce::LinearSmoothedValue<float> clsBiasSmoother;
    juce::LinearSmoothedValue<float> clsBodySmoother;
    juce::LinearSmoothedValue<float> clsMixSmoother;
    juce::LinearSmoothedValue<float> masterOutputSmoother;

    std::atomic<float> outputPeakLeft { 0.0f };
    std::atomic<float> outputPeakRight { 0.0f };

    std::atomic<float> savedUiScale { 1.0f };
    std::atomic<int> savedDisplayPage { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        MODTIONAudioProcessor
    )
};