#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class MODTIONAudioProcessorEditor
    : public juce::AudioProcessorEditor
{
public:
    explicit MODTIONAudioProcessorEditor(
        MODTIONAudioProcessor& processor
    );

    ~MODTIONAudioProcessorEditor() override = default;

    void paint(juce::Graphics& graphics) override;

    void resized() override;

private:
    MODTIONAudioProcessor& audioProcessor;

    juce::Label titleLabel;
    juce::Label manufacturerLabel;
    juce::Label driveLabel;
    juce::Label outputLabel;
    juce::Label statusLabel;

    juce::Slider driveSlider;
    juce::Slider outputSlider;

    juce::ToggleButton bypassButton;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment
    > driveAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::SliderAttachment
    > outputAttachment;

    std::unique_ptr<
        juce::AudioProcessorValueTreeState::ButtonAttachment
    > bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        MODTIONAudioProcessorEditor
    )
};
