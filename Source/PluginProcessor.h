#pragma once
#include <JuceHeader.h>
#include <array>

class DnZProdexAutoTuneAudioProcessor : public juce::AudioProcessor
{
public:
    DnZProdexAutoTuneAudioProcessor();
    ~DnZProdexAutoTuneAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DnZ Prodex AutoTune"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default Preset"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    using APVTS = juce::AudioProcessorValueTreeState;
    APVTS parameters;
    float getParameter(const char* id) const;
    int getTargetMidiNote(float detectedMidi) const;
    static APVTS::ParameterLayout createParameterLayout();

private:
    juce::dsp::PitchShifter<float> shifters[2];
    double currentSampleRate = 44100.0;
    float smoothedRatio = 1.0f;
    float detectPitchHz(const float* data, int length) const;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DnZProdexAutoTuneAudioProcessor)
};
