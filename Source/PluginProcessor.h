#pragma once

#include <JuceHeader.h>
#include "DSP/CompressorDSP.h"
#include "ParamIDs.h"

// Lock-free single-producer/single-consumer FIFO carrying mono visualizer
// samples from the audio thread to the GUI thread. The audio thread only
// ever writes; the GUI timer only ever reads.
class VisualizerFifo
{
public:
    explicit VisualizerFifo (int capacity) : fifo (capacity), buffer ((size_t) capacity, 0.0f) {}

    void push (const float* samples, int numSamples)
    {
        int start1, size1, start2, size2;
        fifo.prepareToWrite (numSamples, start1, size1, start2, size2);

        if (size1 > 0) std::copy (samples, samples + size1, buffer.begin() + start1);
        if (size2 > 0) std::copy (samples + size1, samples + size1 + size2, buffer.begin() + start2);

        fifo.finishedWrite (size1 + size2);
    }

    int pop (float* dest, int maxSamples)
    {
        int start1, size1, start2, size2;
        fifo.prepareToRead (maxSamples, start1, size1, start2, size2);

        if (size1 > 0) std::copy (buffer.begin() + start1, buffer.begin() + start1 + size1, dest);
        if (size2 > 0) std::copy (buffer.begin() + start2, buffer.begin() + start2 + size2, dest + size1);

        fifo.finishedRead (size1 + size2);
        return size1 + size2;
    }

    int getNumReady() const { return fifo.getNumReady(); }

private:
    juce::AbstractFifo fifo;
    std::vector<float> buffer;
};

class KompaktAudioProcessor final : public juce::AudioProcessor
{
public:
    KompaktAudioProcessor();
    ~KompaktAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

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

    CompressorDSP& getCompressor() { return compressor; }
    VisualizerFifo& getVisualizerFifo() { return visualizerFifo; }

    void loadPreset (int index);
    int getCurrentPresetIndex() const { return currentPresetIndex; }

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    CompressorDSP compressor;
    VisualizerFifo visualizerFifo { 1 << 14 };

    std::atomic<int> currentPresetIndex { 0 };

    juce::AudioParameterFloat* thresholdParam = nullptr;
    juce::AudioParameterFloat* makeupParam = nullptr;
    juce::AudioParameterFloat* attackParam = nullptr;
    juce::AudioParameterFloat* releaseParam = nullptr;
    juce::AudioParameterChoice* ratioParam = nullptr;
    juce::AudioParameterChoice* detectorParam = nullptr;
    juce::AudioParameterFloat* kneeParam = nullptr;
    juce::AudioParameterChoice* scHpfParam = nullptr;
    juce::AudioParameterFloat* mixParam = nullptr;
    juce::AudioParameterBool* saturationParam = nullptr;
    juce::AudioParameterBool* bypassParam = nullptr;
    juce::AudioParameterBool* powerParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KompaktAudioProcessor)
};
