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

    // --------------------------------------------------------
    // MAIN HEADER AND DISPLAY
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
    // MOD DIST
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
    // CLASSIC DIST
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
    // METHODS
    // --------------------------------------------------------

    void timerCallback() override;

    void setUiScale(float newScale);
    void changeDisplayPage(int direction);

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