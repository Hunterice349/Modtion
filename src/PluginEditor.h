#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// ============================================================
// CUSTOM MECHANICAL SWITCH COMPONENT
// ============================================================

class MODTIONMechanicalSwitch : public juce::Component
{
public:
    MODTIONMechanicalSwitch(int numPositions);
    ~MODTIONMechanicalSwitch() override = default;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    void setCurrentPosition(int pos);
    int getCurrentPosition() const noexcept { return currentPosition; }

    std::function<void(int)> onPositionChanged;

private:
    void updatePositionFromMouse(juce::Point<float> localPos);

    int numPositions;
    int currentPosition;
    bool isMouseOver = false;
    bool isMouseDown = false;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MODTIONMechanicalSwitch)
};

// ============================================================
// LOOK AND FEEL CLASSES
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

// Special LookAndFeel for Active/Bypass buttons with colored LEDs
class MODTIONLedButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MODTIONLedButtonLookAndFeel(juce::Colour ledColor) : ledColour(ledColor) {}

    void drawButtonBackground(
        juce::Graphics& g,
        juce::Button& button,
        const juce::Colour& backgroundColour,
        bool shouldDrawButtonAsHighlighted,
        bool shouldDrawButtonAsDown
    ) override;

private:
    juce::Colour ledColour;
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
    static constexpr int designWidth = 1000;
    static constexpr int designHeight = 760;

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
    
    // LED LookAndFeels
    MODTIONLedButtonLookAndFeel activeLedLookAndFeel { juce::Colours::green };
    MODTIONLedButtonLookAndFeel bypassLedLookAndFeel { juce::Colours::red };

    // --- LEGACY CONTROLS (HIDDEN BUT ATTACHED) ---
    juce::Slider driveSlider;
    juce::Slider outputSlider;
    juce::TextButton bypassButton;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    // --- COMMON UI ELEMENTS ---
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

    // --- MOD DIST SECTION ---
    juce::Slider modPitchSlider;
    juce::Slider modRateSlider;
    juce::Slider modDepthSlider;
    juce::Slider modDriveSlider;
    juce::Slider modToneSlider;
    juce::Slider modMixSlider;
    
    juce::ComboBox modScaleCombo;
    juce::ComboBox modRootCombo;

    juce::Label modPitchLabel;
    juce::Label modRateLabel;
    juce::Label modDepthLabel;
    juce::Label modDriveLabel;
    juce::Label modToneLabel;
    juce::Label modMixLabel;
    juce::Label modScaleLabel;
    juce::Label modRootLabel;
    juce::Label modSectionLabel;

    MODTIONMechanicalSwitch modModeSwitch;
    MODTIONMechanicalSwitch modCharSwitch;
    juce::Label modModeLabel;
    juce::Label modCharLabel;

    juce::TextButton modActiveButton;
    juce::TextButton modBypassButton;
    juce::Label modActiveLabel;
    juce::Label modBypassLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modPitchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modRateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modDepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modDriveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modToneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modMixAttachment;
    
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modScaleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modRootAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> modActiveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> modBypassAttachment;
    std::unique_ptr<juce::ParameterAttachment> modModeAttachment;
    std::unique_ptr<juce::ParameterAttachment> modCharAttachment;

    // --- CLASSIC DIST SECTION ---
    juce::Slider clsDriveSlider;
    juce::Slider clsToneSlider;
    juce::Slider clsBiasSlider;
    juce::Slider clsBodySlider;
    juce::Slider clsMixSlider;

    juce::Label clsDriveLabel;
    juce::Label clsToneLabel;
    juce::Label clsBiasLabel;
    juce::Label clsBodyLabel;
    juce::Label clsMixLabel;
    juce::Label clsSectionLabel;

    MODTIONMechanicalSwitch clsModeSwitch;
    MODTIONMechanicalSwitch clsCharSwitch;
    juce::Label clsModeLabel;
    juce::Label clsCharLabel;

    juce::TextButton clsActiveButton;
    juce::TextButton clsBypassButton;
    juce::Label clsActiveLabel;
    juce::Label clsBypassLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clsDriveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clsToneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clsBiasAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clsBodyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clsMixAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> clsActiveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> clsBypassAttachment;
    std::unique_ptr<juce::ParameterAttachment> clsModeAttachment;
    std::unique_ptr<juce::ParameterAttachment> clsCharAttachment;

    // --- MASTER OUTPUT ---
    juce::Slider masterOutputSlider;
    juce::Label masterOutputLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterOutputAttachment;

    DisplayPage currentPage = DisplayPage::Spectrum;
    float uiScale = 1.0f;

    // VU meter fields
    float displayPeakLeft = 0.0f;
    float displayPeakRight = 0.0f;
    float displayPeakMono = 0.0f;
    double lastMeterUpdateMs = 0.0;

    void timerCallback() override;
    void setUiScale(float newScale);
    void changeDisplayPage(int direction);

    // Drawing helpers
    void drawDisplay(juce::Graphics& g, const juce::Rectangle<float>& area, bool pedalEnabled);
    void drawDisplayContent(juce::Graphics& g, const juce::Rectangle<float>& area);
    void drawSpectrum(juce::Graphics& g, const juce::Rectangle<float>& area);
    void drawWaveform(juce::Graphics& g, const juce::Rectangle<float>& area);
    void drawOscilloscope(juce::Graphics& g, const juce::Rectangle<float>& area);
    void drawModulation(juce::Graphics& g, const juce::Rectangle<float>& area);
    void drawRouting(juce::Graphics& g, const juce::Rectangle<float>& area);
    void drawVU(juce::Graphics& g, const juce::Rectangle<float>& area);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MODTIONAudioProcessorEditor)
};