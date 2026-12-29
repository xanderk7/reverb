#pragma once

#include <array>
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_gui_basics/juce_gui_basics.h>

/**
    PixelVisualizer
    ----------------
    A retro, low-resolution "LCD screen" spectrum analyzer.

    The audio thread only ever calls pushAudioData(), which copies samples
    into a lock-free ring buffer (juce::AbstractFifo) - no allocation, no
    locking, safe to call from processBlock(). A juce::Timer on the message
    thread drains that buffer, runs an FFT, and renders 32 chunky bars (with
    slowly-falling peak-hold dots) into a tiny 64x32 juce::Image. That image
    is then stretched up to fill the screen with NO smoothing, so every
    square shows as a hard-edged, pixel-art block - like an old guitar pedal
    tuner display.
*/
class PixelVisualizer : public juce::Component,
                         private juce::Timer
{
public:
    PixelVisualizer();
    ~PixelVisualizer() override = default;

    // Called from the audio thread (processBlock). Lock-free, no allocation.
    void pushAudioData (const float* samples, int numSamples) noexcept;

    // Called from the audio thread once per block to let the visualizer
    // know the current DECAY setting, so the bars + peaks fall at a speed
    // that matches the reverb tail (long decay -> slow fall).
    void setDecayAmount (float decay01) noexcept { decayAmount.store (decay01, std::memory_order_relaxed); }

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void renderLowResImage();

    static constexpr int imageWidth = 64;
    static constexpr int imageHeight = 32;
    static constexpr int numBands = 32;
    static constexpr int fftOrder = 10;              // 1024-point FFT
    static constexpr int fftSize = 1 << fftOrder;

    // --- lock-free audio -> GUI transfer -----------------------------------
    static constexpr int fifoCapacity = 1 << 13;      // 8192 samples
    juce::AbstractFifo abstractFifo { fifoCapacity };
    std::array<float, fifoCapacity> fifoBuffer {};

    // --- FFT analysis (message-thread side) ---------------------------------
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, (size_t) fftSize * 2> fftData {};
    std::array<float, (size_t) fftSize> sampleAccumulator {};
    int accumulatorFill = 0;

    std::array<float, numBands> bandLevels {};        // smoothed 0-1 bar heights
    std::array<float, numBands> peakLevels {};        // slowly falling peak dots
    std::atomic<float> decayAmount { 0.5f };
    int silenceCounter = 0;

    juce::Image lowResImage { juce::Image::ARGB, imageWidth, imageHeight, true };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PixelVisualizer)
};
