
#include "PluginEditor.h"

// ==================================================
// CONSTRUCTOR
// ==================================================

MODTIONAudioProcessorEditor::MODTIONAudioProcessorEditor(
    MODTIONAudioProcessor& processor
)
    : AudioProcessorEditor(&processor),
      audioProcessor(processor)
{
    setSize(600, 360);

    titleLabel.setText(
        "MODTION",
        juce::dontSendNotification
    );

    titleLabel.setJustificationType(
        juce::Justification::centred
    );

    titleLabel.setFont(
        juce::Font(42.0f, juce::Font::bold)
    );

    titleLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffff3030)
    );

    addAndMakeVisible(titleLabel);

    manufacturerLabel.setText(
        "HUNTERICE RECORDS",
        juce::dontSendNotification
    );

    manufacturerLabel.setJustificationType(
        juce::Justification::centred
    );

    manufacturerLabel.setFont(
        juce::Font(14.0f)
    );

    manufacturerLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xffb0b0b0)
    );

    addAndMakeVisible(manufacturerLabel);

    statusLabel.setText(
        "AUDIO ENGINE READY",
        juce::dontSendNotification
    );

    statusLabel.setJustificationType(
        juce::Justification::centred
    );

    statusLabel.setFont(
        juce::Font(12.0f)
    );

    statusLabel.setColour(
        juce::Label::textColourId,
        juce::Colour(0xff777777)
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
    graphics.fillAll(
        juce::Colour(0xff101010)
    );

    // Main frame.
    graphics.setColour(
        juce::Colour(0xff333333)
    );

    graphics.drawRoundedRectangle(
        getLocalBounds().toFloat().reduced(8.0f),
        8.0f,
        1.5f
    );

    // Red accent line.
    graphics.setColour(
        juce::Colour(0xffb51f2b)
    );

    graphics.fillRect(
        24,
        105,
        getWidth() - 48,
        2
    );

    // Bottom accent.
    graphics.setColour(
        juce::Colour(0xff44151a)
    );

    graphics.fillRect(
        24,
        getHeight() - 38,
        getWidth() - 48,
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
        115,
        width - 40,
        65
    );

    manufacturerLabel.setBounds(
        20,
        180,
        width - 40,
        30
    );

    statusLabel.setBounds(
        20,
        270,
        width - 40,
        25
    );
}
