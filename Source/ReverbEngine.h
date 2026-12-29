#pragma once

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

/**
    ReverbEngine
    ------------
    An 8-line Feedback Delay Network (FDN) reverb, stereo in/out.

    Each of the 8 internal delay lines feeds into a Householder feedback
    matrix (a cheap, lossless way to mix N signals so the network doesn't
    blow up or collapse to mono). A one-pole low-pass filter sits in each
    feedback path to darken the tail over time (the TONE control), and the
    feedback gain is derived from the desired RT60 (the DECAY control) so
    decay time stays roughly independent of delay-line length.

    A short pre-delay line (0-200 ms) sits before the network, and a soft
    (tanh) limiter sits after it so the wet signal can never clip even with
    long decay times and high mix settings.
*/
class ReverbEngine
{
public:
    ReverbEngine() = default;

    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();

    // Parameters are set once per block from the smoothed APVTS values.
    void setDecay (float decay01) noexcept;          // 0-1 -> short..very long RT60
    void setTone (float tone01) noexcept;             // 0-1 -> dark..bright
    void setSize (float size01) noexcept;              // 0-1 -> room size scaling
    void setPreDelayMs (float ms) noexcept;

    // Processes one stereo block in place. inputs are read from the block,
    // the fully-wet reverb signal is written back into the same block.
    void process (juce::dsp::AudioBlock<float>& block) noexcept;

private:
    static constexpr int numLines = 8;

    double sampleRate = 44100.0;

    // Delay line lengths in samples at the reference size (size == 1.0),
    // chosen to be mutually prime-ish so early echoes don't line up.
    static constexpr std::array<float, numLines> baseDelaysMs {
        29.7f, 37.1f, 41.3f, 47.9f, 53.6f, 59.3f, 61.7f, 67.1f
    };

    std::array<juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>, numLines> delayLines;
    std::array<float, numLines> delayLengthSamples {};

    // One-pole damping filter state per line (feeds into the feedback path).
    std::array<float, numLines> dampingState {};
    float dampingCoeff = 0.2f;

    // Feedback gain per line, derived from target RT60.
    float feedbackGain = 0.0f;

    float currentDecay01 = 0.5f;
    float currentTone01 = 0.5f;
    float currentSize01 = 0.5f;

    // Pre-delay (shared mono-delayed-per-channel line, stereo).
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> preDelayLineL { 96000 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> preDelayLineR { 96000 };
    float preDelaySamples = 0.0f;

    void updateFeedbackGain() noexcept;
    void updateDelayLengths() noexcept;

    // Applies the Householder reflection (I - 2*v*v^T / N) in place to the
    // 8 feedback values. Cheap: it's just a sum and a subtract, no matrix.
    static void householderMix (std::array<float, numLines>& values) noexcept;

    // Soft limiter: tanh based saturator with a touch of headroom.
    static inline float softLimit (float x) noexcept
    {
        constexpr float drive = 0.9f;
        return std::tanh (x * drive) / std::tanh (drive);
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverbEngine)
};
