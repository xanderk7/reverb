#include "ReverbEngine.h"

void ReverbEngine::prepare (const juce::dsp::ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    for (auto& line : delayLines)
    {
        line.prepare (spec);
        line.setMaximumDelayInSamples ((int) (sampleRate * 0.25)); // plenty of headroom for big "size" values
    }

    preDelayLineL.prepare (spec);
    preDelayLineR.prepare (spec);

    updateDelayLengths();
    updateFeedbackGain();
    reset();
}

void ReverbEngine::reset()
{
    for (auto& line : delayLines)
        line.reset();

    preDelayLineL.reset();
    preDelayLineR.reset();

    dampingState.fill (0.0f);
}

void ReverbEngine::setDecay (float decay01) noexcept
{
    currentDecay01 = juce::jlimit (0.0f, 1.0f, decay01);
    updateFeedbackGain();
}

void ReverbEngine::setTone (float tone01) noexcept
{
    currentTone01 = juce::jlimit (0.0f, 1.0f, tone01);
    // Map 0..1 to a one-pole coefficient: low tone -> heavy damping (dark),
    // high tone -> almost no damping (bright). Coefficient is for a simple
    // y = y + c*(x - y) low-pass, so c close to 1 lets everything through.
    dampingCoeff = juce::jmap (currentTone01, 0.08f, 1.0f);
}

void ReverbEngine::setSize (float size01) noexcept
{
    currentSize01 = juce::jlimit (0.0f, 1.0f, size01);
    updateDelayLengths();
    updateFeedbackGain();
}

void ReverbEngine::setPreDelayMs (float ms) noexcept
{
    preDelaySamples = (float) (juce::jlimit (0.0f, 200.0f, ms) * 0.001 * sampleRate);
}

void ReverbEngine::updateDelayLengths() noexcept
{
    // SIZE scales the room from about half to double the reference lengths.
    const float sizeScale = juce::jmap (currentSize01, 0.5f, 2.0f);

    for (int i = 0; i < numLines; ++i)
        delayLengthSamples[(size_t) i] = (float) (baseDelaysMs[(size_t) i] * 0.001 * sampleRate * sizeScale);
}

void ReverbEngine::updateFeedbackGain() noexcept
{
    // DECAY maps to a target RT60 between ~0.2s (almost dry) and ~12s (huge hall).
    const float rt60 = juce::jmap (currentDecay01, 0.2f, 12.0f);

    // Average delay length in seconds, used to derive a single feedback gain
    // that gives (approximately) the same RT60 across all 8 lines.
    float avgSamples = 0.0f;
    for (auto d : delayLengthSamples)
        avgSamples += d;
    avgSamples /= (float) numLines;

    const float avgSeconds = juce::jmax (0.001f, avgSamples / (float) sampleRate);

    // Standard feedback-gain-for-target-RT60 formula: g = 10^(-3*delay/RT60)
    feedbackGain = std::pow (10.0f, -3.0f * avgSeconds / rt60);
    feedbackGain = juce::jlimit (0.0f, 0.985f, feedbackGain);
}

void ReverbEngine::householderMix (std::array<float, numLines>& v) noexcept
{
    float sum = 0.0f;
    for (auto x : v)
        sum += x;

    const float factor = (2.0f / (float) numLines) * sum;

    for (auto& x : v)
        x -= factor;
}

void ReverbEngine::process (juce::dsp::AudioBlock<float>& block) noexcept
{
    const auto numChannels = block.getNumChannels();
    const auto numSamples = block.getNumSamples();

    auto* left = block.getChannelPointer (0);
    auto* right = numChannels > 1 ? block.getChannelPointer (1) : left;

    std::array<float, numLines> delayedValues {};
    std::array<float, numLines> feedbackValues {};

    for (size_t n = 0; n < numSamples; ++n)
    {
        const float dryL = left[n];
        const float dryR = right[n];

        preDelayLineL.pushSample (0, dryL);
        preDelayLineR.pushSample (0, dryR);

        const float preL = preDelayLineL.popSample (0, preDelaySamples, true);
        const float preR = preDelayLineR.popSample (0, preDelaySamples, true);

        const float mid = (preL + preR) * 0.5f;
        const float side = (preL - preR) * 0.5f;

        // 1. Read every line's current output and damp it.
        for (int i = 0; i < numLines; ++i)
        {
            const float d = delayLines[(size_t) i].popSample (0, delayLengthSamples[(size_t) i], true);
            delayedValues[(size_t) i] = d;

            auto& damp = dampingState[(size_t) i];
            damp += dampingCoeff * (d - damp);

            feedbackValues[(size_t) i] = damp * feedbackGain;
        }

        // 2. Diffuse the feedback across all lines (Householder reflection).
        householderMix (feedbackValues);

        // 3. Inject the new input (alternating mid/side) and push back into
        //    the lines, advancing each delay by one sample.
        for (int i = 0; i < numLines; ++i)
        {
            const float injection = ((i & 1) == 0 ? mid : side) * 0.5f;
            delayLines[(size_t) i].pushSample (0, feedbackValues[(size_t) i] + injection);
        }

        // 4. Build the stereo output from the (pre-damping) line outputs,
        //    alternating sign per channel so L/R decorrelate.
        float outL = 0.0f, outR = 0.0f;
        for (int i = 0; i < numLines; ++i)
        {
            const float v = delayedValues[(size_t) i];
            if ((i & 1) == 0) { outL += v; outR -= v; }
            else              { outL -= v; outR += v; }
        }

        const float scale = 1.0f / (float) numLines * 2.0f;
        left[n] = softLimit (outL * scale);
        right[n] = softLimit (outR * scale);
    }
}
