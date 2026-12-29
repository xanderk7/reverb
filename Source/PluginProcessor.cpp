#include "PluginProcessor.h"
#include "PluginEditor.h"

AetherisAudioProcessor::AetherisAudioProcessor()
    : AudioProcessor (BusesProperties()
                           .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                           .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    decayParam = apvts.getRawParameterValue (decayId);
    toneParam = apvts.getRawParameterValue (toneId);
    mixParam = apvts.getRawParameterValue (mixId);
    preDelayParam = apvts.getRawParameterValue (preDelayId);
    sizeParam = apvts.getRawParameterValue (sizeId);
    bypassParam = apvts.getRawParameterValue (bypassId);
}

juce::AudioProcessorValueTreeState::ParameterLayout AetherisAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { decayId, 1 }, "Decay",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 45.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { toneId, 1 }, "Tone",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 55.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { mixId, 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 35.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { preDelayId, 1 }, "Pre-Delay",
        juce::NormalisableRange<float> (0.0f, 200.0f, 0.1f), 10.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { sizeId, 1 }, "Size",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.01f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { bypassId, 1 }, "Bypass", false));

    return { params.begin(), params.end() };
}

void AetherisAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels = 2;

    reverbEngine.prepare (spec);

    const double rampSeconds = 0.05;
    smoothedDecay.reset (sampleRate, rampSeconds);
    smoothedTone.reset (sampleRate, rampSeconds);
    smoothedSize.reset (sampleRate, rampSeconds);
    smoothedPreDelayMs.reset (sampleRate, rampSeconds);
    smoothedMix.reset (sampleRate, rampSeconds);
    smoothedBypassGain.reset (sampleRate, 0.08);

    smoothedDecay.setCurrentAndTargetValue (decayParam->load() * 0.01f);
    smoothedTone.setCurrentAndTargetValue (toneParam->load() * 0.01f);
    smoothedSize.setCurrentAndTargetValue (sizeParam->load() * 0.01f);
    smoothedPreDelayMs.setCurrentAndTargetValue (preDelayParam->load());
    smoothedMix.setCurrentAndTargetValue (mixParam->load() * 0.01f);
    smoothedBypassGain.setCurrentAndTargetValue (bypassParam->load() > 0.5f ? 0.0f : 1.0f);

    dryBuffer.setSize (2, samplesPerBlock);

    monoScratch.realloc ((size_t) samplesPerBlock);
    monoScratchSize = samplesPerBlock;
}

void AetherisAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AetherisAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    return mainIn == mainOut;
}
#endif

void AetherisAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();

    // Work in stereo internally; mono in/out is handled by duplicating /
    // summing a single channel so the FDN always sees two channels.
    juce::AudioBuffer<float> stereoBuffer (2, numSamples);
    if (numChannels == 1)
    {
        stereoBuffer.copyFrom (0, 0, buffer, 0, 0, numSamples);
        stereoBuffer.copyFrom (1, 0, buffer, 0, 0, numSamples);
    }
    else
    {
        stereoBuffer.copyFrom (0, 0, buffer, 0, 0, numSamples);
        stereoBuffer.copyFrom (1, 0, buffer, 1, 0, numSamples);
    }

    dryBuffer.setSize (2, numSamples, false, false, true);
    dryBuffer.makeCopyOf (stereoBuffer, true);

    // Update smoothing targets once per block from the current parameter
    // values (cheap, and plenty fine-grained given typical block sizes).
    smoothedDecay.setTargetValue (decayParam->load() * 0.01f);
    smoothedTone.setTargetValue (toneParam->load() * 0.01f);
    smoothedSize.setTargetValue (sizeParam->load() * 0.01f);
    smoothedPreDelayMs.setTargetValue (preDelayParam->load());
    smoothedMix.setTargetValue (mixParam->load() * 0.01f);
    smoothedBypassGain.setTargetValue (bypassParam->load() > 0.5f ? 0.0f : 1.0f);

    reverbEngine.setDecay (smoothedDecay.getNextValue());
    reverbEngine.setTone (smoothedTone.getNextValue());
    reverbEngine.setSize (smoothedSize.getNextValue());
    reverbEngine.setPreDelayMs (smoothedPreDelayMs.getNextValue());

    auto* vis = visualizer.load (std::memory_order_acquire);
    if (vis != nullptr)
        vis->setDecayAmount (smoothedDecay.getCurrentValue());

    juce::dsp::AudioBlock<float> wetBlock (stereoBuffer);
    reverbEngine.process (wetBlock);

    auto* dryL = dryBuffer.getReadPointer (0);
    auto* dryR = dryBuffer.getReadPointer (1);
    auto* wetL = stereoBuffer.getWritePointer (0);
    auto* wetR = stereoBuffer.getWritePointer (1);

    for (int n = 0; n < numSamples; ++n)
    {
        const float mix = smoothedMix.getNextValue();
        const float bypassGain = smoothedBypassGain.getNextValue();
        const float wetAmount = mix * bypassGain;

        wetL[n] = dryL[n] * (1.0f - wetAmount) + wetL[n] * wetAmount;
        wetR[n] = dryR[n] * (1.0f - wetAmount) + wetR[n] * wetAmount;
    }

    if (numChannels == 1)
    {
        for (int n = 0; n < numSamples; ++n)
            buffer.setSample (0, n, 0.5f * (wetL[n] + wetR[n]));
    }
    else if (numChannels >= 2)
    {
        buffer.copyFrom (0, 0, stereoBuffer, 0, 0, numSamples);
        buffer.copyFrom (1, 0, stereoBuffer, 1, 0, numSamples);
    }

    if (vis != nullptr)
    {
        // Feed a mono sum of the final output to the analyzer in one go -
        // lock-free, no allocation, safe to call from the audio thread.
        if (numSamples > monoScratchSize)
        {
            monoScratch.realloc ((size_t) numSamples);
            monoScratchSize = numSamples;
        }
        auto* mono = monoScratch.getData();
        for (int n = 0; n < numSamples; ++n)
            mono[n] = numChannels >= 2 ? 0.5f * (wetL[n] + wetR[n]) : buffer.getSample (0, n);
        vis->pushAudioData (mono, numSamples);
    }
}

juce::AudioProcessorEditor* AetherisAudioProcessor::createEditor()
{
    return new AetherisAudioProcessorEditor (*this);
}

void AetherisAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AetherisAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// This creates the JUCE plugin instance - required by every plugin format.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AetherisAudioProcessor();
}
