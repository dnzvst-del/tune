#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DnZProdexAutoTuneAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit DnZProdexAutoTuneAudioProcessorEditor(DnZProdexAutoTuneAudioProcessor&);
    ~DnZProdexAutoTuneAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    DnZProdexAutoTuneAudioProcessor& processor;
    juce::ComboBox key, scale;
    juce::TextButton autoMode{"AUTO"}, graphMode{"GRAPH"};
    juce::Slider correction, retune, humanize, tracking, formant, detune, mix;
    juce::Label title, brand, wolf, keyLabel, scaleLabel, correctionLabel, retuneLabel,
                 humanizeLabel, trackingLabel, formantLabel, detuneLabel, mixLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAttach, scaleAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> correctionAttach,
        retuneAttach, humanizeAttach, trackingAttach, formantAttach, detuneAttach, mixAttach;
    void styleSlider(juce::Slider&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DnZProdexAutoTuneAudioProcessorEditor)
};
