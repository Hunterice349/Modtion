#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

#include <array>
#include <memory>
#include <cstdint>

// ============================================================
// ROTARY LOOK AND FEEL
// ============================================================

class MODTIONRotaryLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(
        juce::Graphics& g,
        int x,
        int y,
        int width,
        int height,
        float sliderPosProportional,
        float rotaryStartAngle,
        float rotaryEndAngle,
        juce::Slider& slider
    ) override;
};

// ============================================================
// FOOTSWITCH LOOK AND FEEL
// ============================================================

class MODTIONFootswitchLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground(
        juce::Graphics& g,
        juce::Button& button,
        const juce::Colour& backgroundColour,
        bool shouldDrawButtonAsHighlighted,
        bool shouldDrawButtonAsDown
    ) override;
};

// ============================================================
// LED BUTTON LOOK AND FEEL
// ============================================================

class MODTIONLedButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground(
        juce::Graphics& g,
        juce::Button& button,
        const juce::Colour& backgroundColour,
        bool shouldDrawButtonAsHighlighted,
        bool shouldDrawButtonAsDown
    ) override;
};

// ============================================================
// MAIN EDITOR
// ============================================================

class MODTIONAudioProcessorEditor
    : public juce::AudioProcessorEditor,
      private juce::Timer
{
public:
    explicit MODTIONAudioProcessorEditor(
        MODTIONAudioProcessor& processor
    );

    ~MODTIONAudioProcessorEditor() override;

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    // --------------------------------------------------------
    // DESIGN
    // --------------------------------------------------------

    static constexpr int designWidth = 1000;
    static constexpr int designHeight = 760;

    static constexpr int universalKnobCount = 10;
    static constexpr int chainSlotCount = 10;

    enum class DisplayPage
    {
        Spectrum,
        Waveform,
        Oscilloscope,
        Modulation,
        Routing,
        VU
    };

    MODTIONAudioProcessor& audioProcessor;

    MODTIONRotaryLookAndFeel rotaryLookAndFeel;
    MODTIONFootswitchLookAndFeel footswitchLookAndFeel;
    MODTIONLedButtonLookAndFeel ledButtonLookAndFeel;

    // --------------------------------------------------------
    // MAIN HEADER
    // --------------------------------------------------------

    juce::Label titleLabel;
    juce::Label manufacturerLabel;

    juce::TextButton previousPageButton;
    juce::TextButton nextPageButton;

    juce::TextButton scale50Button;
    juce::TextButton scale60Button;
    juce::TextButton scale70Button;
    juce::TextButton scale80Button;
    juce::TextButton scale90Button;
    juce::TextButton scale100Button;

    // --------------------------------------------------------
    // UNIVERSAL HARDWARE CONTROLS A-J
    // --------------------------------------------------------

    std::array<juce::Slider, universalKnobCount>
        universalKnobs;

    std::array<juce::Label, universalKnobCount>
        universalKnobLabels;

    std::array<juce::Label, universalKnobCount>
        universalKnobValueLabels;

    std::array<
        std::unique_ptr<
            juce::AudioProcessorValueTreeState::SliderAttachment
        >,
        universalKnobCount
    > universalKnobAttachments;

    // Current selected effect instance.
    std::uint32_t selectedEffectId = 0;

    // Effect instance currently assigned to the universal knobs.
    std::uint32_t assignedEffectId = 0;

    int selectedChainIndex = -1;

    // --------------------------------------------------------
    // EFFECT CHAIN
    // --------------------------------------------------------

    std::array<juce::TextButton, chainSlotCount>
        chainSlotButtons;

    std::array<juce::ToggleButton, chainSlotCount>
        chainEnableButtons;

    std::array<juce::Slider, chainSlotCount>
        chainMixSliders;

    std::array<juce::Label, chainSlotCount>
        chainMixLabels;

    // --------------------------------------------------------
    // CHAIN LIBRARY AND MANAGEMENT
    // --------------------------------------------------------

    juce::TextButton addModDistButton;
    juce::TextButton addClassicDistButton;

    juce::TextButton removeEffectButton;
    juce::TextButton moveEffectUpButton;
    juce::TextButton moveEffectDownButton;

    juce::Label chainStatusLabel;

    // --------------------------------------------------------
    // SELECTED EFFECT DISPLAY
    // --------------------------------------------------------

    juce::Label selectedEffectTitleLabel;
    juce::Label selectedEffectCategoryLabel;

    juce::Label selectedEffectDescriptionLabel;

    // --------------------------------------------------------
    // MASTER CONTROLS
    // --------------------------------------------------------

    juce::TextButton masterBypassButton;
    juce::Label masterBypassLabel;

    // --------------------------------------------------------
    // LEGACY MOD DIST CONTROLS
    //
    // Kept during the transition so the existing parameter
    // attachments and DSP controls can be migrated safely.
    // These are not intended to remain as permanent panels.
    // --------------------------------------------------------

    juce::Slider modDriveSlider;
    juce::Slider modMixSlider;

    juce::Label modDriveLabel;
    juce::Label modMixLabel;
    juce::Label modTitleLabel;

    juce::ComboBox modModeBox;
    juce::ComboBox modCharacterBox;

    juce::Label modModeLabel;
    juce::Label modCharacterLabel;

    juce::TextButton modOnButton;
    juce::TextButton modBypassButton;

    juce::Label modOnLabel;
    juce::Label modBypassLabel;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment
    > modDriveAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment
    > modMixAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment
    > modModeAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment
    > modCharacterAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ButtonAttachment
    > modOnAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ButtonAttachment
    > modBypassAttachment;

    // --------------------------------------------------------
    // LEGACY CLASSIC DIST CONTROLS
    // --------------------------------------------------------

    juce::Slider clsDriveSlider;
    juce::Slider clsMixSlider;

    juce::Label clsDriveLabel;
    juce::Label clsMixLabel;
    juce::Label clsTitleLabel;

    juce::ComboBox clsModeBox;
    juce::ComboBox clsCharacterBox;

    juce::Label clsModeLabel;
    juce::Label clsCharacterLabel;

    juce::TextButton clsOnButton;
    juce::TextButton clsBypassButton;

    juce::Label clsOnLabel;
    juce::Label clsBypassLabel;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment
    > clsDriveAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment
    > clsMixAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment
    > clsModeAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ComboBoxAttachment
    > clsCharacterAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ButtonAttachment
    > clsOnAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ButtonAttachment
    > clsBypassAttachment;

    // --------------------------------------------------------
    // DISPLAY STATE
    // --------------------------------------------------------

    DisplayPage currentPage = DisplayPage::Spectrum;

    float uiScale = 1.0f;

    float displayPeakMono = 0.0f;
    double lastMeterUpdateMs = 0.0;

    // --------------------------------------------------------
    // TIMER AND DISPLAY NAVIGATION
    // --------------------------------------------------------

    void timerCallback() override;

    void setUiScale(float newScale);
    void changeDisplayPage(int direction);

    // --------------------------------------------------------
    // UNIVERSAL KNOB METHODS
    // --------------------------------------------------------

    void setupUniversalKnobs();

    void clearUniversalKnobAttachments();

    void assignUniversalKnobs(
        modtion::EffectType effectType
    );

    void updateUniversalKnobLabels();

    void updateSelectedEffectDisplay();

    // --------------------------------------------------------
    // CHAIN METHODS
    // --------------------------------------------------------

    void setupChainControls();

    void refreshChainControls();

    void selectChainEffect(int index);

    void addChainEffect(
        modtion::EffectType effectType
    );

    void removeSelectedEffect();

    void moveSelectedEffect(int direction);

    void setChainEffectEnabled(
        int index,
        bool enabled
    );

    void setChainEffectMix(
        int index,
        float mix
    );

    // --------------------------------------------------------
    // EXISTING CONTROL SETUP
    // --------------------------------------------------------

    void setupRotary(
        juce::Slider& slider,
        juce::Label& label,
        const juce::String& labelText,
        const juce::String& parameterID,
        std::unique_ptr<
            juce::AudioProcessorValueTreeState::SliderAttachment
        >& attachment
    );

    void setupSelector(
        juce::ComboBox& box,
        juce::Label& label,
        const juce::String& labelText,
        const juce::StringArray& items,
        const juce::String& parameterID,
        std::unique_ptr<
            juce::AudioProcessorValueTreeState::ComboBoxAttachment
        >& attachment
    );

    void setupFootswitch(
        juce::TextButton& button,
        juce::Label& label,
        const juce::String& buttonText,
        const juce::String& labelText,
        const juce::String& parameterID,
        std::unique_ptr<
            juce::AudioProcessorValueTreeState::ButtonAttachment
        >& attachment
    );

    // --------------------------------------------------------
    // DISPLAY DRAWING
    // --------------------------------------------------------

    void drawDisplay(
        juce::Graphics& g,
        const juce::Rectangle<float>& area,
        bool enabled
    );

    void drawDisplayContent(
        juce::Graphics& g,
        const juce::Rectangle<float>& area
    );

    void drawSpectrum(
        juce::Graphics& g,
        const juce::Rectangle<float>& area
    );

    void drawWaveform(
        juce::Graphics& g,
        const juce::Rectangle<float>& area
    );

    void drawOscilloscope(
        juce::Graphics& g,
        const juce::Rectangle<float>& area
    );

    void drawModulation(
        juce::Graphics& g,
        const juce::Rectangle<float>& area
    );

    void drawRouting(
        juce::Graphics& g,
        const juce::Rectangle<float>& area
    );

    void drawVU(
        juce::Graphics& g,
        const juce::Rectangle<float>& area
    );

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        MODTIONAudioProcessorEditor
    )
};