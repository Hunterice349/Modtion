#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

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

// Special LookAndFeel for Global Bypass button with colored LEDs
class MODTIONLedButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MODTIONLedButtonLookAndFeel() {}

    void drawButtonBackground(
        juce::Graphics& g,
        juce::Button& button,
        const juce::Colour& backgroundColour,
        bool shouldDrawButtonAsHighlighted,
        bool shouldDrawButtonAsDown
    ) override;
};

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
    MODTIONLedButtonLookAndFeel ledButtonLookAndFeel;

    // Existing controls (Some hidden/repurposed)
    juce::Slider driveSlider;
    juce::Slider outputSlider;

    juce::Label titleLabel;
    juce::Label manufacturerLabel;
    juce::Label driveLabel;
    juce::Label outputLabel;
    juce::Label bypassLabel;

    juce::TextButton bypassButton; // Now serves as Global Bypass
    juce::TextButton previousPageButton;
    juce::TextButton nextPageButton;

    juce::TextButton scale50Button;
    juce::TextButton scale60Button;
    juce::TextButton scale70Button;
    juce::TextButton scale80Button;
    juce::TextButton scale90Button;
    juce::TextButton scale100Button;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment
    > driveAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment
    > outputAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ButtonAttachment
    > bypassAttachment;

    // --- NEW CONTROLS: MOD DIST ---
    juce::Slider modPitchSlider;
    juce::Slider modRateSlider;
    juce::Slider modDepthSlider;
    juce::Slider modDriveSlider;
    juce::Slider modToneSlider;
    juce::Slider modMixSlider;

    juce::Label modPitchLabel;
    juce::Label modRateLabel;
    juce::Label modDepthLabel;
    juce::Label modDriveLabel;
    juce::Label modToneLabel;
    juce::Label modMixLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modPitchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modRateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modDepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modDriveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modToneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modMixAttachment;

    // --- NEW CONTROLS: CLASSIC DIST ---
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

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clsDriveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clsToneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clsBiasAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clsBodyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> clsMixAttachment;

    // --- MECHANICAL SWITCHES ---
    MODTIONMechanicalSwitch modModeSwitch;
    MODTIONMechanicalSwitch modCharSwitch;
    MODTIONMechanicalSwitch clsModeSwitch;
    MODTIONMechanicalSwitch clsCharSwitch;

    juce::Label modModeLabel;
    juce::Label modCharLabel;
    juce::Label clsModeLabel;
    juce::Label clsCharLabel;

    std::unique_ptr<juce::ParameterAttachment> modModeAttachment;
    std::unique_ptr<juce::ParameterAttachment> modCharAttachment;
    std::unique_ptr<juce::ParameterAttachment> clsModeAttachment;
    std::unique_ptr<juce::ParameterAttachment> clsCharAttachment;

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