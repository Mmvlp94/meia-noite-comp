#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../MNKit/MNKit.h"

// Medidor vertical: IN/OUT sobem de baixo (-60..0 dB); GR desce de cima (0..24 dB)
class Meter : public juce::Component
{
public:
    enum class Kind { Level, Reduction };
    Meter (Kind k) : kind (k) {}
    void setValue (float v) { value = v; repaint(); }
    void paint (juce::Graphics&) override;

private:
    Kind kind;
    float value = 0.f;
};

class MeiaNoiteCompEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MeiaNoiteCompEditor (MeiaNoiteCompProcessor&);
    ~MeiaNoiteCompEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::String caption;
        juce::Rectangle<int> captionArea;
        std::unique_ptr<SA> att;
    };
    Knob* addKnob (const juce::String& id, const juce::String& caption);

    mn::LookAndFeel lnf;
    MeiaNoiteCompProcessor& proc;
    std::vector<std::unique_ptr<Knob>> knobs;
    Knob *thr, *ratio, *knee, *attack, *release, *output;
    juce::ToggleButton autoMakeup { "AUTO MAKEUP" };
    std::unique_ptr<BA> autoAtt;

    Meter inMeter { Meter::Kind::Level }, grMeter { Meter::Kind::Reduction }, outMeter { Meter::Kind::Level };
    float inDisp = -100.f, outDisp = -100.f, grDisp = 0.f;

    struct Panel { juce::String title; juce::Rectangle<int> area; };
    Panel pComp { "COMPRESSAO" }, pTime { "TEMPO" }, pOut { "SAIDA" }, pMeters { "MEDIDORES" };
    juce::Rectangle<int> grReadout;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeiaNoiteCompEditor)
};
