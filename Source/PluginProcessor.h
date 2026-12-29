#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "ReverbEngine.h"
#include "PixelVisualizer.h"

/**
    AetherisAudioProcessor
    -----------------------
    The plugin's DSP/state class. Holds the AudioProcessorValueTreeState
    (all automatable parameters), the ReverbEngine, and does the smoothed
    dry/wet + bypass mixing. processBlock() never allocates and never locks.
*/
class AetherisAudioProcessor : public juce::AudioProcessor
{
public:
    AetherisAudioProcessor();
    ~AetherisAudioProcessor() override = default;

    using AudioProcessor::processBlock; // silences -Woverloaded-virtual: we only handle float buffers

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept { return apvts; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Parameter IDs, shared with the editor.
    static constexpr const char* decayId = "decay";
    static constexpr const char* toneId = "tone";
    static constexpr const char* mixId = "mix";
    static constexpr const char* preDelayId = "predelay";
    static constexpr const char* sizeId = "size";
    static constexpr const char* bypassId = "bypass";

    // The editor polls this to feed the pixel visualizer; it is only ever
    // written to from the audio thread via lock-free pushes inside the
    // visualizer itself, so this pointer is safe to read/share.
    void setVisualizer (PixelVisualizer* v) noexcept { visualizer.store (v, std::memory_order_release); }

private:
    juce::AudioProcessorValueTreeState apvts;

    ReverbEngine reverbEngine;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDecay;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedTone;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedSize;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedPreDelayMs;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedBypassGain;

    std::atomic<float>* decayParam = nullptr;
    std::atomic<float>* toneParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* preDelayParam = nullptr;
    std::atomic<float>* sizeParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    juce::AudioBuffer<float> dryBuffer;
    juce::HeapBlock<float> monoScratch;
    int monoScratchSize = 0;

    // Non-owning: the editor creates/destroys the visualizer component and
    // registers/unregisters itself here so processBlock can feed it.
    std::atomic<PixelVisualizer*> visualizer { nullptr };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AetherisAudioProcessor)
};
