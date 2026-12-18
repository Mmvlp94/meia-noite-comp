#pragma once
#include <JuceHeader.h>
#include "CompDsp.h"

class MeiaNoiteCompProcessor : public juce::AudioProcessor
{
public:
    MeiaNoiteCompProcessor();
    ~MeiaNoiteCompProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Medidores (lidos pela tela): pico do bloco em dB, reducao maxima do bloco em dB (positivo)
    std::atomic<float> meterIn { -100.f }, meterOut { -100.f }, meterGr { 0.f };

private:
    template <typename T> void processInternal (juce::AudioBuffer<T>& buffer);

    double sr = 44100.0;
    double grState = 0.0; // reducao suavizada (dB, <= 0)

    std::atomic<float> *pThr, *pRatio, *pAttack, *pRelease, *pKnee, *pAuto, *pOut;
    juce::SmoothedValue<double> sThr, sKnee, sMakeup, sOut;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Multiplicative> sRatio;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeiaNoiteCompProcessor)
};
