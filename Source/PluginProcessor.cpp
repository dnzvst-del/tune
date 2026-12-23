#include "PluginProcessor.h"
#include "PluginEditor.h"

DnZProdexAutoTuneAudioProcessor::DnZProdexAutoTuneAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

DnZProdexAutoTuneAudioProcessor::APVTS::ParameterLayout DnZProdexAutoTuneAudioProcessor::createParameterLayout()
{
    APVTS::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterChoice>("KEY", "Key",
        juce::StringArray{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}, 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>("SCALE", "Scale",
        juce::StringArray{"Major","Minor"}, 0));
    layout.add(std::make_unique<juce::AudioParameterFloat>("RETUNE", "Retune Speed",
        juce::NormalisableRange<float>(5.0f, 100.0f, 0.1f), 20.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("CORRECTION", "Pitch Correction",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("HUMANIZE", "Humanize",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 30.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("TRACKING", "Tracking",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("FORMANT", "Formant",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("DETUNE", "Detune",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("MIX", "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f));
    return layout;
}

float DnZProdexAutoTuneAudioProcessor::getParameter(const char* id) const
{
    if (auto* p = parameters.getRawParameterValue(id)) return p->load();
    return 0.0f;
}

void DnZProdexAutoTuneAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec{sampleRate, static_cast<juce::uint32>(samplesPerBlock), 1};
    for (auto& shifter : shifters) { shifter.reset(); shifter.prepare(spec); shifter.setPitchRatio(1.0f); }
    smoothedRatio = 1.0f;
}

void DnZProdexAutoTuneAudioProcessor::releaseResources() {}

bool DnZProdexAutoTuneAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo()) && in == out;
}

// Lightweight monophonic autocorrelation detector; intended for vocal fundamentals.
float DnZProdexAutoTuneAudioProcessor::detectPitchHz(const float* data, int length) const
{
    if (length < 512) return 0.0f;
    const int minLag = juce::jmax(20, static_cast<int>(currentSampleRate / 1000.0));
    const int maxLag = juce::jmin(length / 2, static_cast<int>(currentSampleRate / 65.0));
    float best = 0.0f;
    int bestLag = 0;
    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        double corr = 0.0, energy = 0.0;
        for (int i = 0; i < length - lag; i += 2)
        {
            corr += static_cast<double>(data[i]) * data[i + lag];
            energy += static_cast<double>(data[i]) * data[i];
        }
        const float score = energy > 1.0e-8 ? static_cast<float>(corr / energy) : 0.0f;
        if (score > best) { best = score; bestLag = lag; }
    }
    return best > 0.35f && bestLag > 0 ? static_cast<float>(currentSampleRate / bestLag) : 0.0f;
}

int DnZProdexAutoTuneAudioProcessor::getTargetMidiNote(float detectedMidi) const
{
    const int key = juce::roundToInt(getParameter("KEY"));
    const bool minor = juce::roundToInt(getParameter("SCALE")) == 1;
    const std::array<int, 7> major{0,2,4,5,7,9,11};
    const std::array<int, 7> minorScale{0,2,3,5,7,8,10};
    int bestNote = juce::roundToInt(detectedMidi);
    float bestDistance = 1000.0f;
    for (int note = juce::roundToInt(detectedMidi) - 12; note <= juce::roundToInt(detectedMidi) + 12; ++note)
    {
        int relative = (note - key) % 12; if (relative < 0) relative += 12;
        bool allowed = false;
        for (int degree = 0; degree < 7; ++degree)
            if (relative == (minor ? minorScale[degree] : major[degree])) allowed = true;
        const float distance = std::abs(detectedMidi - note);
        if (allowed && distance < bestDistance) { bestDistance = distance; bestNote = note; }
    }
    return bestNote;
}

void DnZProdexAutoTuneAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = getTotalNumInputChannels();
    const int samples = buffer.getNumSamples();
    for (int ch = getTotalNumOutputChannels(); ch > channels; --ch) buffer.clear(ch - 1, 0, samples);
    if (samples < 512) return;

    // Use a mono analysis signal so the detected note is shared by both channels.
    juce::AudioBuffer<float> analysis(1, samples);
    for (int i = 0; i < samples; ++i)
    {
        float s = 0.0f;
        for (int ch = 0; ch < channels; ++ch) s += buffer.getSample(ch, i);
        analysis.setSample(0, i, s / static_cast<float>(channels));
    }
    const float hz = detectPitchHz(analysis.getReadPointer(0), samples);
    float ratio = 1.0f;
    if (hz > 0.0f)
    {
        const float midi = 69.0f + 12.0f * std::log2(hz / 440.0f);
        const int target = getTargetMidiNote(midi);
        const float correction = getParameter("CORRECTION") / 100.0f;
        const float cents = (static_cast<float>(target) - midi) * 100.0f * correction + getParameter("DETUNE");
        ratio = std::pow(2.0f, cents / 1200.0f);
    }
    const float retune = getParameter("RETUNE");
    const float smoothing = juce::jlimit(0.002f, 0.25f, retune / 1000.0f);
    smoothedRatio += (ratio - smoothedRatio) * smoothing;
    const float mix = getParameter("MIX") / 100.0f;
    for (int ch = 0; ch < channels; ++ch)
    {
        auto* data = buffer.getWritePointer(ch);
        juce::AudioBuffer<float> wetBuffer(1, samples);
        wetBuffer.copyFrom(0, 0, data, samples);
        shifters[ch].setPitchRatio(smoothedRatio);
        juce::dsp::AudioBlock<float> block(wetBuffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        shifters[ch].process(context);
        for (int i = 0; i < samples; ++i)
            data[i] = data[i] * (1.0f - mix) + wetBuffer.getSample(0, i) * mix;
    }
}

juce::AudioProcessorEditor* DnZProdexAutoTuneAudioProcessor::createEditor()
{
    return new DnZProdexAutoTuneAudioProcessorEditor(*this);
}
void DnZProdexAutoTuneAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}
void DnZProdexAutoTuneAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DnZProdexAutoTuneAudioProcessor();
}
