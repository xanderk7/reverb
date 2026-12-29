#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
    constexpr const char* ratioChoices[] = { "2:1", "4:1", "8:1", "12:1", "20:1" };
    constexpr float ratioValues[] = { 2.0f, 4.0f, 8.0f, 12.0f, 20.0f };

    constexpr const char* detectorChoices[] = { "Peak", "RMS" };
    constexpr const char* scHpfChoices[] = { "Off", "60 Hz", "100 Hz", "150 Hz" };
    constexpr float scHpfValues[] = { 0.0f, 60.0f, 100.0f, 150.0f };
}

KompaktAudioProcessor::KompaktAudioProcessor()
    : AudioProcessor (BusesProperties()
                           .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                           .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    thresholdParam  = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (ParamIDs::threshold));
    makeupParam     = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (ParamIDs::makeup));
    attackParam     = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (ParamIDs::attack));
    releaseParam    = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (ParamIDs::release));
    ratioParam      = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (ParamIDs::ratio));
    detectorParam   = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (ParamIDs::detector));
    kneeParam       = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (ParamIDs::knee));
    scHpfParam      = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (ParamIDs::scHpf));
    mixParam        = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (ParamIDs::mix));
    saturationParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (ParamIDs::saturation));
    bypassParam     = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (ParamIDs::bypass));
    powerParam      = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (ParamIDs::power));

    setLatencySamples (0);
}

juce::AudioProcessorValueTreeState::ParameterLayout KompaktAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::threshold, 1 }, "Threshold",
        juce::NormalisableRange<float> (-60.0f, 0.0f, 0.01f), -20.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::makeup, 1 }, "Makeup",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.01f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::attack, 1 }, "Attack",
        juce::NormalisableRange<float> (0.1f, 100.0f, 0.01f, 0.35f), 10.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::release, 1 }, "Release",
        juce::NormalisableRange<float> (10.0f, 1500.0f, 0.1f, 0.35f), 150.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::ratio, 1 }, "Ratio",
        juce::StringArray (ratioChoices, (int) std::size (ratioChoices)), 1));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::detector, 1 }, "Detector",
        juce::StringArray (detectorChoices, (int) std::size (detectorChoices)), 1));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::knee, 1 }, "Knee",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::scHpf, 1 }, "Sidechain HPF",
        juce::StringArray (scHpfChoices, (int) std::size (scHpfChoices)), 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::mix, 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::saturation, 1 }, "Saturation", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::bypass, 1 }, "Bypass", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::power, 1 }, "Power", true));

    return { params.begin(), params.end() };
}

void KompaktAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    compressor.prepare (sampleRate, samplesPerBlock, getTotalNumOutputChannels());
}

void KompaktAudioProcessor::releaseResources() {}

bool KompaktAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto set = layouts.getMainOutputChannelSet();
    return set == juce::AudioChannelSet::mono() || set == juce::AudioChannelSet::stereo();
}

void KompaktAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const bool active = powerParam->get() && ! bypassParam->get();

    if (active)
    {
        CompressorDSP::Params p;
        p.thresholdDb     = thresholdParam->get();
        p.ratio            = ratioValues[ratioParam->getIndex()];
        p.attackMs         = attackParam->get();
        p.releaseMs        = releaseParam->get();
        p.makeupDb         = makeupParam->get();
        p.kneeWidthDb      = (1.0f - kneeParam->get()) * 24.0f;
        p.detector          = detectorParam->getIndex() == 0 ? CompressorDSP::Detector::Peak
                                                              : CompressorDSP::Detector::RMS;
        p.sidechainHpfHz   = scHpfValues[scHpfParam->getIndex()];
        p.mix               = mixParam->get() / 100.0f;
        p.saturationOn      = saturationParam->get();

        compressor.setParams (p);
        compressor.process (buffer);
    }
    else
    {
        compressor.reset();
    }

    // Feed the GUI visualizer with a mono downmix of the (possibly bypassed)
    // output signal, post-processing.
    const int numSamples = buffer.getNumSamples();
    if (numSamples > 0)
    {
        std::vector<float> mono ((size_t) numSamples);
        const int numChannels = buffer.getNumChannels();

        for (int i = 0; i < numSamples; ++i)
        {
            float sum = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                sum += buffer.getSample (ch, i);
            mono[(size_t) i] = numChannels > 0 ? sum / (float) numChannels : 0.0f;
        }

        visualizerFifo.push (mono.data(), numSamples);
    }
}

juce::AudioProcessorEditor* KompaktAudioProcessor::createEditor()
{
    return new KompaktAudioProcessorEditor (*this);
}

void KompaktAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentPresetIndex", currentPresetIndex.load(), nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void KompaktAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto newState = juce::ValueTree::fromXml (*xml);
        currentPresetIndex.store (newState.getProperty ("currentPresetIndex", 0));
        apvts.replaceState (newState);
    }
}

void KompaktAudioProcessor::loadPreset (int index)
{
    const auto& presets = getFactoryPresets();
    if (index < 0 || index >= (int) presets.size())
        return;

    const auto& preset = presets[(size_t) index];

    for (const auto& [paramId, value] : preset.values)
    {
        if (auto* param = apvts.getParameter (paramId))
        {
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
                choice->operator= ((int) value);
            else
                param->setValueNotifyingHost (param->convertTo0to1 (value));
        }
    }

    currentPresetIndex.store (index);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KompaktAudioProcessor();
}
