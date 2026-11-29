#include "PluginEditor.h"

// ==================================================
// CONSTRUCTOR
// ==================================================

MODTIONAudioProcessorEditor::MODTIONAudioProcessorEditor(
    MODTIONAudioProcessor& processor
)
    : juce::AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setSize(600, 360);

    // ----------------------------------------------
    // TITLE
    // ----------------------------------------------

    titleLabel.setText(
        "MODTION",
        juce::dontSendNotification
    );

    titleLabel.setJustificationType(
        juce::Justification::centred
    );

    titleLabel.setFont(
        juce::Font(34.0f, juce::Font::bold)
    );

    titleLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffff3038)
    );

    addAndMakeVisible(titleLabel);

    // ----------------------------------------------
    // MANUFACTURER
    // ----------------------------------------------

    manufacturerLabel.setText(
        "HUNTERICE RECORDS",
        juce::dontSendNotification
    );

    manufacturerLabel.setJustificationType(
        juce::Justification::centred
    );

    manufacturerLabel.setFont(
        juce::Font(12.0f)
    );

    manufacturerLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffc0b8b8)
    );

    addAndMakeVisible(manufacturerLabel);

    // ----------------------------------------------
    // DRIVE LABEL
    // ----------------------------------------------

    driveLabel.setText(
        "DRIVE",
        juce::dontSendNotification
    );

    driveLabel.setJustificationType(
        juce::Justification::centred
    );

    driveLabel.setFont(
        juce::Font(15.0f, juce::Font::bold)
    );

    driveLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffff4545)
    );

    addAndMakeVisible(driveLabel);

    // ----------------------------------------------
    // OUTPUT LABEL
    // ----------------------------------------------

    outputLabel.setText(
        "OUTPUT",
        juce::dontSendNotification
    );

    outputLabel.setJustificationType(
        juce::Justification::centred
    );

    outputLabel.setFont(
        juce::Font(15.0f, juce::Font::bold)
    );

    outputLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffff4545)
    );

    addAndMakeVisible(outputLabel);

    // ----------------------------------------------
    // DRIVE SLIDER
    // ----------------------------------------------

    driveSlider.setSliderStyle(
        juce::Slider::RotaryHorizontalVerticalDrag
    );

    driveSlider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        85,
        22
    );

    driveSlider.setRange(
        0.0,
        10.0,
        0.01
    );

    driveSlider.setDoubleClickReturnValue(
        true,
        0.0
    );

    driveSlider.setColour(
        juce::Slider::rotarySliderFillColourId,
        juce::Colour(0xffd52b35)
    );

    driveSlider.setColour(
        juce::Slider::rotarySliderOutlineColourId,
        juce::Colour(0xff393939)
    );

    driveSlider.setColour(
        juce::Slider::thumbColourId,
        juce::Colour(0xffff7777)
    );

    driveSlider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colour(0xffffeeee)
    );

    driveSlider.setColour(
        juce::Slider::textBoxBackgroundColourId,
        juce::Colour(0xff191919)
    );

    driveSlider.setColour(
        juce::Slider::textBoxOutlineColourId,
        juce::Colour(0xff444444)
    );

    addAndMakeVisible(driveSlider);

    // ----------------------------------------------
    // OUTPUT SLIDER
    // ----------------------------------------------

    outputSlider.setSliderStyle(
        juce::Slider::RotaryHorizontalVerticalDrag
    );

    outputSlider.setTextBoxStyle(
        juce::Slider::TextBoxBelow,
        false,
        85,
        22
    );

    outputSlider.setRange(
        0.0,
        1.0,
        0.001
    );

    outputSlider.setDoubleClickReturnValue(
        true,
        1.0
    );

    outputSlider.setColour(
        juce::Slider::rotarySliderFillColourId,
        juce::Colour(0xffd52b35)
    );

    outputSlider.setColour(
        juce::Slider::rotarySliderOutlineColourId,
        juce::Colour(0xff393939)
    );

    outputSlider.setColour(
        juce::Slider::thumbColourId,
        juce::Colour(0xffff7777)
    );

    outputSlider.setColour(
        juce::Slider::textBoxTextColourId,
        juce::Colour(0xffffeeee)
    );

    outputSlider.setColour(
        juce::Slider::textBoxBackgroundColourId,
        juce::Colour(0xff191919)
    );

    outputSlider.setColour(
        juce::Slider::textBoxOutlineColourId,
        juce::Colour(0xff444444)
    );

    addAndMakeVisible(outputSlider);

    // ----------------------------------------------
    // BYPASS BUTTON
    // ----------------------------------------------

    bypassButton.setButtonText(
        "BYPASS"
    );

    bypassButton.setClickingTogglesState(
        true
    );

    bypassButton.setColour(
        juce::ToggleButton::textColourId,
        juce::Colour(0xffff5555)
    );

    bypassButton.setColour(
        juce::ToggleButton::tickColourId,
        juce::Colour(0xffe52b36)
    );

    bypassButton.setColour(
        juce::ToggleButton::tickDisabledColourId,
        juce::Colour(0xff555555)
    );

    addAndMakeVisible(bypassButton);

    // ----------------------------------------------
    // APVTS CONNECTIONS
    // ----------------------------------------------

    driveAttachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::SliderAttachment
        >(
            audioProcessor.apvts,
            "DRIVE",
            driveSlider
        );

    outputAttachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::SliderAttachment
        >(
            audioProcessor.apvts,
            "OUTPUT",
            outputSlider
        );

    bypassAttachment =
        std::make_unique<
            juce::AudioProcessorValueTreeState::ButtonAttachment
        >(
            audioProcessor.apvts,
            "BYPASS",
            bypassButton
        );

    // ----------------------------------------------
    // STATUS
    // ----------------------------------------------

    statusLabel.setText(
        "AUDIO ENGINE READY",
        juce::dontSendNotification
    );

    statusLabel.setJustificationType(
        juce::Justification::centred
    );

    statusLabel.setFont(
        juce::Font(10.0f)
    );

    statusLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xff888888)
    );

    addAndMakeVisible(statusLabel);
}

// ==================================================
// PAINT
// ==================================================

void MODTIONAudioProcessorEditor::paint(
    juce::Graphics& graphics
)
{
    const auto bounds = getLocalBounds().toFloat();

    // Background.

    graphics.fillAll(
        juce::Colour(0xff101010)
    );

    // Main metallic panel.

    juce::ColourGradient background(
        juce::Colour(0xff292929),
        0.0f,
        0.0f,
        juce::Colour(0xff111111),
        0.0f,
        static_cast<float>(getHeight()),
        false
    );

    graphics.setGradientFill(background);

    graphics.fillRoundedRectangle(
        bounds.reduced(8.0f),
        9.0f
    );

    // Outer frame.

    graphics.setColour(
        juce::Colour(0xff555555)
    );

    graphics.drawRoundedRectangle(
        bounds.reduced(8.0f),
        9.0f,
        1.2f
    );

    // Inner frame.

    graphics.setColour(
        juce::Colour(0xff292929)
    );

    graphics.drawRoundedRectangle(
        bounds.reduced(15.0f),
        6.0f,
        1.0f
    );

    // Red header accent.

    graphics.setColour(
        juce::Colour(0xffd52b35)
    );

    graphics.fillRect(
        25,
        82,
        getWidth() - 50,
        2
    );

    // Control panel.

    graphics.setColour(
        juce::Colour(0xff191919)
    );

    graphics.fillRoundedRectangle(
        juce::Rectangle<float>(
            45.0f,
            105.0f,
            static_cast<float>(getWidth() - 90),
            195.0f
        ),
        8.0f
    );

    graphics.setColour(
        juce::Colour(0xff383838)
    );

    graphics.drawRoundedRectangle(
        juce::Rectangle<float>(
            45.0f,
            105.0f,
            static_cast<float>(getWidth() - 90),
            195.0f
        ),
        8.0f,
        1.0f
    );

    // Bottom accent.

    graphics.setColour(
        juce::Colour(0xff8e2028)
    );

    graphics.fillRect(
        25,
        getHeight() - 38,
        getWidth() - 50,
        1
    );
}

// ==================================================
// RESIZED
// ==================================================

void MODTIONAudioProcessorEditor::resized()
{
    const int width = getWidth();

    titleLabel.setBounds(
        20,
        12,
        width - 40,
        45
    );

    manufacturerLabel.setBounds(
        20,
        55,
        width - 40,
        22
    );

    driveLabel.setBounds(
        105,
        108,
        140,
        25
    );

    outputLabel.setBounds(
        355,
        108,
        140,
        25
    );

    driveSlider.setBounds(
        100,
        135,
        150,
        145
    );

    outputSlider.setBounds(
        350,
        135,
        150,
        145
    );

    bypassButton.setBounds(
        (width - 120) / 2,
        305,
        120,
        25
    );

    statusLabel.setBounds(
        20,
        332,
        width - 40,
        18
    );
}