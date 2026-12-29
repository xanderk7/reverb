#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// A small recessed "screen" rendering a low-resolution, chunky pixel grid
// driven by live audio: a log-frequency spectrum with peak-hold in one
// mode, and input/output/gain-reduction pixel meters in another. Click the
// screen to cycle modes. Runs its own juce::Timer at ~45 fps to pull from
// the processor's lock-free visualizer FIFO and poll its metering values;
// the audio thread itself never touches this class.
class PixelVisualizer : public juce::Component, private juce::Timer
{
public:
    explicit PixelVisualizer (KompaktAudioProcessor& processorToUse);
    ~PixelVisualizer() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void updateSpectrum();
    void renderPixelImage();

    enum class Mode { Spectrum, Meters };
    Mode mode = Mode::Spectrum;

    KompaktAudioProcessor& processor;

    static constexpr int gridWidth = 48;
    static constexpr int gridHeight = 20;

    // Pixel brightness grid: 0 = off, 1 = signal colour, 2 = gain-reduction/red colour.
    std::array<float, gridWidth * gridHeight> pixelLevel {};
    std::array<float, gridWidth * gridHeight> pixelIsRed {};

    // FFT analysis.
    static constexpr int fftOrder = 11; // 2048
    static constexpr int fftSize = 1 << fftOrder;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, fftSize * 2> fftData {};
    std::array<float, fftSize> fifoBuffer {};
    int fifoIndex = 0;

    static constexpr int numBars = 24;
    std::array<float, numBars> barLevels {};
    std::array<float, numBars> barPeaks {};

    float idleDecay = 0.0f;

    juce::Image pixelImage;
};
