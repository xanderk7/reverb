#pragma once

#include <JuceHeader.h>

// Feed-forward VCA-style compressor with a log-domain gain computer,
// selectable peak/RMS detection, soft/hard knee, a sidechain high-pass
// filter on the detector path only, gentle analogue-style saturation,
// and a dry/wet mix for parallel compression.
//
// No lookahead is used, so the processor reports zero added latency.
class CompressorDSP
{
public:
    CompressorDSP() = default;

    void prepare (double sampleRate, int samplesPerBlock, int numChannels);
    void reset();

    enum class Detector { Peak, RMS };

    struct Params
    {
        float thresholdDb   = -20.0f;
        float ratio         = 4.0f;
        float attackMs      = 10.0f;
        float releaseMs     = 150.0f;
        float makeupDb      = 0.0f;
        float kneeWidthDb   = 6.0f;
        Detector detector   = Detector::RMS;
        float sidechainHpfHz = 0.0f; // 0 = off
        float mix            = 1.0f; // 0..1 dry/wet
        bool  saturationOn   = true;
    };

    void setParams (const Params& newParams) { params = newParams; }

    // Processes a block in place. `scratchDetector` is caller-owned scratch
    // space reused across calls to avoid audio-thread allocation.
    void process (juce::AudioBuffer<float>& buffer);

    // Current smoothed gain reduction in dB (positive value = that much
    // reduction), safe to poll from the message thread for metering.
    float getCurrentGainReductionDb() const noexcept { return currentGrDb.load (std::memory_order_relaxed); }
    float getCurrentInputLevelDb() const noexcept { return currentInDb.load (std::memory_order_relaxed); }
    float getCurrentOutputLevelDb() const noexcept { return currentOutDb.load (std::memory_order_relaxed); }

private:
    double sampleRate = 44100.0;
    Params params;

    // Envelope follower state (one per processed/linked channel — we use a
    // single stereo-linked envelope derived from the max of both channels).
    float envelopeDb = -100.0f;

    // Simple one-pole high-pass filters (per channel) used only to shape
    // the signal fed to the level detector, never the audio output.
    struct OnePoleHpf
    {
        float z1 = 0.0f;
        float coeff = 0.0f;

        void setCutoff (float hz, double sr)
        {
            hz = juce::jlimit (1.0f, 2000.0f, hz);
            coeff = std::exp (-2.0f * juce::MathConstants<float>::pi * hz / (float) sr);
        }

        float process (float x)
        {
            // High-pass = input minus a one-pole low-pass of the input.
            float lp = (1.0f - coeff) * x + coeff * z1;
            z1 = lp;
            return x - lp;
        }

        void reset() { z1 = 0.0f; }
    };

    OnePoleHpf hpfL, hpfR;

    // RMS running sum state.
    float rmsStateL = 0.0f;
    float rmsStateR = 0.0f;

    // Lightweight 2x oversampling (simple IIR half-band style filters) used
    // only around the gain-multiply + saturation stage so that fast gain
    // changes and the soft clipper alias less. Zero added latency.
    struct HalfBandIIR
    {
        // Two cascaded one-pole allpass-ish smoothers approximating a
        // half-band low-pass, adequate for this gentle anti-aliasing role.
        float a1 = 0.0f, a2 = 0.0f;
        float coeff = 0.2f;

        float process (float x)
        {
            float y1 = coeff * (x - a1) + a1;
            a1 = y1;
            float y2 = coeff * (y1 - a2) + a2;
            a2 = y2;
            return y2;
        }

        void reset() { a1 = 0.0f; a2 = 0.0f; }
    };

    HalfBandIIR osUpL, osUpR, osDownL, osDownR;

    std::atomic<float> currentGrDb { 0.0f };
    std::atomic<float> currentInDb { -100.0f };
    std::atomic<float> currentOutDb { -100.0f };

    juce::SmoothedValue<float> smoothedThreshold;
    juce::SmoothedValue<float> smoothedMakeup;
    juce::SmoothedValue<float> smoothedMix;

    static float dbToGain (float db) noexcept { return std::pow (10.0f, db / 20.0f); }
    static float gainToDb (float g) noexcept { return 20.0f * std::log10 (juce::jmax (g, 1.0e-6f)); }

    float computeGainReductionDb (float inputLevelDb) const noexcept;
    float softClip (float x) const noexcept;
};
