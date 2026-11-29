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
    juce::Label statusLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        MODTIONAudioProcessorEditor
    )
};

