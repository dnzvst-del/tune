#include "PluginEditor.h"

DnZProdexAutoTuneAudioProcessorEditor::DnZProdexAutoTuneAudioProcessorEditor(DnZProdexAutoTuneAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(1000, 620);
    auto green = juce::Colour(0xff00ef55);
    title.setText("DnZ", juce::dontSendNotification); title.setFont(juce::Font(juce::FontOptions(46.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, green); addAndMakeVisible(title);
    brand.setText("PRODEX  |  REAL TIME PITCH CORRECTION", juce::dontSendNotification);
    brand.setColour(juce::Label::textColourId, juce::Colours::white); brand.setFont(juce::Font(juce::FontOptions(18.0f))); addAndMakeVisible(brand);
    wolf.setText("WOLF  //  DnZ", juce::dontSendNotification); wolf.setFont(juce::Font(juce::FontOptions(20.0f, juce::Font::bold)));
    wolf.setColour(juce::Label::textColourId, green); addAndMakeVisible(wolf);

    key.addItemList(juce::StringArray{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}, 1);
    scale.addItem("Major",1); scale.addItem("Minor",2);
    addAndMakeVisible(key); addAndMakeVisible(scale);
    keyAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"KEY",key);
    scaleAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"SCALE",scale);

    auto setup = [this](juce::Slider& s, juce::Label& l, const juce::String& text, const char* id) {
        l.setText(text,juce::dontSendNotification); l.setColour(juce::Label::textColourId,juce::Colours::white);
        l.setJustificationType(juce::Justification::centred); addAndMakeVisible(l); styleSlider(s); addAndMakeVisible(s);
        return std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,id,s);
    };
    correctionAttach=setup(correction,correctionLabel,"PITCH CORRECTION","CORRECTION");
    retuneAttach=setup(retune,retuneLabel,"RETUNE SPEED (ms)","RETUNE");
    humanizeAttach=setup(humanize,humanizeLabel,"HUMANIZE","HUMANIZE");
    trackingAttach=setup(tracking,trackingLabel,"TRACKING","TRACKING");
    formantAttach=setup(formant,formantLabel,"FORMANT","FORMANT");
    detuneAttach=setup(detune,detuneLabel,"DETUNE (cents)","DETUNE");
    mixAttach=setup(mix,mixLabel,"MIX","MIX");
    for (auto* b : {&autoMode,&graphMode}) { b->setColour(juce::TextButton::buttonColourId,juce::Colour(0xff07150b)); b->setColour(juce::TextButton::textColourOffId,green); addAndMakeVisible(*b); }
}
void DnZProdexAutoTuneAudioProcessorEditor::styleSlider(juce::Slider& s)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,70,22);
    s.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff00e94e));
    s.setColour(juce::Slider::thumbColourId,juce::Colours::white);
    s.setColour(juce::Slider::textBoxTextColourId,juce::Colours::white);
    s.setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff080b09));
}
void DnZProdexAutoTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff050806));
    g.setColour(juce::Colour(0xff092014)); g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(8),12.0f);
    g.setColour(juce::Colour(0xff00e94e)); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8),12.0f,2.0f);
    g.setColour(juce::Colour(0xff102d1b)); g.fillRoundedRectangle(juce::Rectangle<float>(250,95,480,390),18.0f);
    g.setColour(juce::Colour(0xff00e94e)); g.drawEllipse(juce::Rectangle<float>(330,145,320,300),4.0f);
    g.setColour(juce::Colours::white); g.setFont(juce::Font(juce::FontOptions(22.0f)));
    g.drawText("KEY / SCALE",40,95,180,30,juce::Justification::centred);
    g.drawText("AUTO PITCH ENGINE",340,110,300,30,juce::Justification::centred);
    g.setColour(juce::Colour(0xff00e94e)); g.setFont(juce::Font(juce::FontOptions(34.0f,juce::Font::bold)));
    g.drawText(juce::String(juce::roundToInt(processor.getParameter("CORRECTION")))+"%",400,270,180,50,juce::Justification::centred);
    g.setColour(juce::Colours::white); g.setFont(juce::Font(juce::FontOptions(13.0f)));
    g.drawText("INPUT  ▮▮▮▮▮▮▮▮▮▮                     OUTPUT  ▮▮▮▮▮▮▮▮▮▮",30,570,940,25,juce::Justification::centred);
}
void DnZProdexAutoTuneAudioProcessorEditor::resized()
{
    title.setBounds(30,15,180,60); brand.setBounds(220,25,600,40); wolf.setBounds(800,25,170,40);
    keyLabel.setBounds(30,90,150,25); key.setBounds(45,125,150,35); scale.setBounds(45,175,150,35);
    correctionLabel.setBounds(360,145,250,25); correction.setBounds(370,185,230,240);
    retuneLabel.setBounds(40,250,170,25); retune.setBounds(50,280,150,130);
    humanizeLabel.setBounds(740,125,150,25); humanize.setBounds(745,155,130,120);
    trackingLabel.setBounds(740,275,150,25); tracking.setBounds(745,305,130,120);
    formantLabel.setBounds(740,420,150,25); formant.setBounds(745,450,130,100);
    detuneLabel.setBounds(40,430,170,25); detune.setBounds(50,460,150,100);
    mixLabel.setBounds(400,465,150,25); mix.setBounds(410,490,130,70);
    autoMode.setBounds(620,500,100,35); graphMode.setBounds(730,500,100,35);
}
