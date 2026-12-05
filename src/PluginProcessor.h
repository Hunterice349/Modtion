
#pragma once

#include <JuceHeader.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>

// ============================================================
// MODTION CHAIN MODEL
// Metadata only in this stage. It does not route audio.
// ============================================================

namespace modtion
{
    enum class EffectType : std::uint8_t
    {
        ModDist,
        ClassicDist
    };

    struct EffectDefinition
    {
        EffectType type;
        const char* category;
        const char* name;
    };

    inline constexpr std::array<EffectDefinition, 2> effectLibrary {{
        {
            EffectType::ModDist,
            "DISTORTION",
            "MOD DIST"
        },
        {
            EffectType::ClassicDist,
            "DISTORTION",
            "CLASSIC DIST"
        }
    }};

    inline const EffectDefinition* definitionFor(
        EffectType type) noexcept
    {
        for (const auto& definition : effectLibrary)
        {
            if (definition.type == type)
                return &definition;
        }

        return nullptr;
    }

    struct EffectInstance
    {
        std::uint32_t id = 0;
        EffectType type = EffectType::ModDist;
        bool enabled = true;
        float mix = 10.0f;
    };

    class ChainModel
    {
    public:
        static constexpr std::size_t maxEffects = 10;

        std::size_t size() const noexcept
        {
            return count;
        }

        bool empty() const noexcept
        {
            return count == 0;
        }

        bool full() const noexcept
        {
            return count >= maxEffects;
        }

        bool getAt(
            std::size_t index,
            EffectInstance& destination) const noexcept
        {
            if (index >= count)
                return false;

            destination = items[index];
            return true;
        }

        bool add(
            EffectType type,
            std::uint32_t* newId = nullptr,
            float initialMix = 10.0f) noexcept
        {
            if (newId != nullptr)
                *newId = 0;

            if (full()
                || definitionFor(type) == nullptr
                || !std::isfinite(initialMix))
            {
                return false;
            }

            const auto id = allocateId();

            if (id == 0)
                return false;

            const float safeMix = juce::jlimit(
                0.0f,
                10.0f,
                initialMix
            );

            items[count++] = EffectInstance {
                id,
                type,
                true,
                safeMix
            };

            if (newId != nullptr)
                *newId = id;

            return true;
        }

        bool remove(std::uint32_t id) noexcept
        {
            const auto index = indexOf(id);

            if (index == count)
                return false;

            for (auto i = index; i + 1 < count; ++i)
                items[i] = items[i + 1];

            --count;
            items[count] = EffectInstance {};

            return true;
        }

        bool move(
            std::uint32_t id,
            std::size_t destinationIndex) noexcept
        {
            const auto sourceIndex = indexOf(id);

            if (sourceIndex == count || destinationIndex >= count)
                return false;

            if (sourceIndex == destinationIndex)
                return true;

            const auto moving = items[sourceIndex];

            if (sourceIndex < destinationIndex)
            {
                for (auto i = sourceIndex; i < destinationIndex; ++i)
                    items[i] = items[i + 1];
            }
            else
            {
                for (auto i = sourceIndex; i > destinationIndex; --i)
                    items[i] = items[i - 1];
            }

            items[destinationIndex] = moving;

            return true;
        }

        bool setEnabled(
            std::uint32_t id,
            bool enabled) noexcept
        {
            const auto index = indexOf(id);

            if (index == count)
                return false;

            items[index].enabled = enabled;
            return true;
        }

        bool setMix(
            std::uint32_t id,
            float mix) noexcept
        {
            if (!std::isfinite(mix))
                return false;

            const auto index = indexOf(id);

            if (index == count)
                return false;

            items[index].mix = juce::jlimit(
                0.0f,
                10.0f,
                mix
            );

            return true;
        }

    private:
        std::size_t indexOf(std::uint32_t id) const noexcept
        {
            if (id == 0)
                return count;

            for (std::size_t i = 0; i < count; ++i)
            {
                if (items[i].id == id)
                    return i;
            }

            return count;
        }

        std::uint32_t allocateId() noexcept
        {
            for (std::size_t attempt = 0;
                 attempt <= maxEffects;
                 ++attempt)
            {
                if (nextId == 0)
                    nextId = 1;

                const auto candidate = nextId++;

                if (indexOf(candidate) == count)
                    return candidate;
            }

            return 0;
        }

        std::array<EffectInstance, maxEffects> items {};
        std::size_t count = 0;
        std::uint32_t nextId = 1;
    };
}

// ============================================================
// AUDIO PROCESSOR
// ============================================================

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

    // --------------------------------------------------------
    // CHAIN MODEL API
    // Message Thread only.
    // These methods do not change audio processing yet.
    // --------------------------------------------------------

    int getChainSize() const noexcept;

    bool getChainEntry(
        int index,
        modtion::EffectInstance& destination
    ) const noexcept;

    bool addEffectToChain(
        modtion::EffectType type,
        std::uint32_t* newId = nullptr
    ) noexcept;

    bool removeEffectFromChain(
        std::uint32_t instanceId
    ) noexcept;

    bool moveEffectInChain(
        std::uint32_t instanceId,
        int newIndex
    ) noexcept;

    bool setChainEffectEnabled(
        std::uint32_t instanceId,
        bool enabled
    ) noexcept;

    bool setChainEffectMix(
        std::uint32_t instanceId,
        float mix
    ) noexcept;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout
    createParameterLayout();

    // Chain metadata. Do not access from processBlock().
    modtion::ChainModel chainModel;

    // Global parameter pointers.
    std::atomic<float>* driveParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    // Cached MOD DIST switches and selectors.
    std::atomic<float>* modOnParam = nullptr;
    std::atomic<float>* modBypassParam = nullptr;
    std::atomic<float>* modModeParam = nullptr;
    std::atomic<float>* modCharacterParam = nullptr;

    // Cached CLASSIC DIST switches and selectors.
    std::atomic<float>* clsOnParam = nullptr;
    std::atomic<float>* clsBypassParam = nullptr;
    std::atomic<float>* clsModeParam = nullptr;
    std::atomic<float>* clsCharacterParam = nullptr;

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

    // Pitch Pulse delay memory.
    juce::AudioBuffer<float> modDelayBuffer;
    int modDelayWritePosition = 0;
    double modLfoPhase = 0.0;

    // Tone filter states.
    float modToneState[2] = { 0.0f, 0.0f };
    float classicToneState[2] = { 0.0f, 0.0f };

    // MOD DIST smoothers.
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

    // CLASSIC DIST smoothers.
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
