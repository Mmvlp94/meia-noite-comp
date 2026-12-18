#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mncomp;

juce::AudioProcessorValueTreeState::ParameterLayout MeiaNoiteCompProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto db = AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (
        [] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; });
    auto ms = AudioParameterFloatAttributes().withLabel ("ms").withStringFromValueFunction (
        [] (float v, int) { return v < 10.f ? String (v, 1) + " ms" : v < 1000.f ? String (roundToInt (v)) + " ms"
                                                                                  : String (v / 1000.f, 2) + " s"; });
    auto ratio = AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float v, int) { return v >= 19.95f ? String ("20:1") : String (v, 1) + ":1"; });

    auto kneeDb = AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (
        [] (float v, int) { return String (v, 1) + " dB"; });

    NormalisableRange<float> thrR (-60.f, 0.f, 0.1f);
    NormalisableRange<float> ratioR (1.f, 20.f, 0.01f); ratioR.setSkewForCentre (4.f);
    NormalisableRange<float> attR (0.1f, 100.f, 0.01f); attR.setSkewForCentre (10.f);
    NormalisableRange<float> relR (10.f, 1000.f, 0.1f); relR.setSkewForCentre (100.f);
    NormalisableRange<float> kneeR (0.f, 24.f, 0.1f);
    NormalisableRange<float> outR (-18.f, 18.f, 0.1f);

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "threshold", 1 }, "Threshold", thrR, -18.f, db));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "ratio", 1 }, "Ratio", ratioR, 4.f, ratio));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 }, "Attack", attR, 10.f, ms));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release", relR, 120.f, ms));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "knee", 1 }, "Knee", kneeR, 6.f, kneeDb));
    p.push_back (std::make_unique<AudioParameterBool>  (ParameterID { "auto_makeup", 1 }, "Auto Makeup", true));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output", outR, 0.f, db));
    return { p.begin(), p.end() };
}

MeiaNoiteCompProcessor::MeiaNoiteCompProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MeiaNoiteComp", createLayout())
{
    pThr = apvts.getRawParameterValue ("threshold");
    pRatio = apvts.getRawParameterValue ("ratio");
    pAttack = apvts.getRawParameterValue ("attack");
    pRelease = apvts.getRawParameterValue ("release");
    pKnee = apvts.getRawParameterValue ("knee");
    pAuto = apvts.getRawParameterValue ("auto_makeup");
    pOut = apvts.getRawParameterValue ("output");
}

bool MeiaNoiteCompProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void MeiaNoiteCompProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    for (auto* s : { &sThr, &sKnee, &sMakeup, &sOut }) s->reset (sr, 0.03);
    sRatio.reset (sr, 0.03);
    sThr.setCurrentAndTargetValue (*pThr);
    sKnee.setCurrentAndTargetValue (*pKnee);
    sRatio.setCurrentAndTargetValue (*pRatio);
    sOut.setCurrentAndTargetValue (*pOut);
    sMakeup.setCurrentAndTargetValue (*pAuto > 0.5f ? autoMakeup (*pThr, *pRatio, *pKnee) : 0.0);
    grState = 0.0;
}

void MeiaNoiteCompProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)  { processInternal (b); }
void MeiaNoiteCompProcessor::processBlock (juce::AudioBuffer<double>& b, juce::MidiBuffer&) { processInternal (b); }

template <typename T>
void MeiaNoiteCompProcessor::processInternal (juce::AudioBuffer<T>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int n = buffer.getNumSamples();

    const double thrT = *pThr, ratioT = *pRatio, kneeT = *pKnee;
    sThr.setTargetValue (thrT);
    sRatio.setTargetValue (ratioT);
    sKnee.setTargetValue (kneeT);
    sOut.setTargetValue (*pOut);
    sMakeup.setTargetValue (*pAuto > 0.5f ? autoMakeup (thrT, ratioT, kneeT) : 0.0);

    const double aA = timeCoeff (*pAttack, sr);
    const double aR = timeCoeff (*pRelease, sr);

    T* ch[2] = { buffer.getWritePointer (0), numCh > 1 ? buffer.getWritePointer (1) : nullptr };
    double peakIn = 0, peakOut = 0, maxGr = 0;

    for (int i = 0; i < n; ++i)
    {
        const double thr = sThr.getNextValue(), ratio = sRatio.getNextValue(), knee = sKnee.getNextValue();
        const double post = sMakeup.getNextValue() + sOut.getNextValue();

        // deteccao estereo linkada (mesmo ganho nos dois canais: imagem estereo nao se move)
        double level = std::abs ((double) ch[0][i]);
        if (ch[1] != nullptr) level = std::max (level, std::abs ((double) ch[1][i]));
        peakIn = std::max (peakIn, level);

        const double xDb = level > 1e-6 ? 20.0 * std::log10 (level) : -120.0;
        const double target = gainReduction (xDb, thr, ratio, knee);
        const double a = target < grState ? aA : aR;
        grState = a * grState + (1.0 - a) * target;
        maxGr = std::min (maxGr, grState);

        const double g = std::pow (10.0, (grState + post) / 20.0);
        for (int c = 0; c < numCh; ++c)
        {
            const double y = (double) ch[c][i] * g;
            ch[c][i] = (T) y;
            peakOut = std::max (peakOut, std::abs (y));
        }
    }

    for (int c = numCh; c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, n);

    auto toDb = [] (double v) { return v > 1e-5 ? (float) (20.0 * std::log10 (v)) : -100.f; };
    meterIn.store (std::max (meterIn.load(), toDb (peakIn)));    // a tela le e zera
    meterOut.store (std::max (meterOut.load(), toDb (peakOut)));
    meterGr.store (std::max (meterGr.load(), (float) -maxGr));
}

void MeiaNoiteCompProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MeiaNoiteCompProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* MeiaNoiteCompProcessor::createEditor()
{
    return new MeiaNoiteCompEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MeiaNoiteCompProcessor();
}
