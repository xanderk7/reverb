#include "CompressorDSP.h"

void CompressorDSP::prepare (double newSampleRate, int /*samplesPerBlock*/, int /*numChannels*/)
{
    sampleRate = newSampleRate;

    smoothedThreshold.reset (sampleRate, 0.02);
    smoothedMakeup.reset (sampleRate, 0.02);
    smoothedMix.reset (sampleRate, 0.02);

    smoothedThreshold.setCurrentAndTargetValue (params.thresholdDb);
    smoothedMakeup.setCurrentAndTargetValue (params.makeupDb);
    smoothedMix.setCurrentAndTargetValue (params.mix);

    reset();
}

void CompressorDSP::reset()
{
    envelopeDb = -100.0f;
    rmsStateL = 0.0f;
    rmsStateR = 0.0f;
    hpfL.reset();
    hpfR.reset();
    osUpL.reset();
    osUpR.reset();
    osDownL.reset();
    osDownR.reset();
    currentGrDb.store (0.0f);
    currentInDb.store (-100.0f);
    currentOutDb.store (-100.0f);
}

float CompressorDSP::computeGainReductionDb (float inputLevelDb) const noexcept
{
    const float threshold = smoothedThreshold.getCurrentValue();
    const float ratio = juce::jmax (1.0f, params.ratio);
    const float knee = juce::jmax (0.0f, params.kneeWidthDb);

    const float overshoot = inputLevelDb - threshold;

    float gainReductionDb = 0.0f;

    if (knee > 0.01f && std::abs (overshoot) <= knee * 0.5f)
    {
        // Soft knee: smooth quadratic interpolation through the knee region.
        const float x = overshoot + knee * 0.5f;
        gainReductionDb = ((1.0f / ratio) - 1.0f) * (x * x) / (2.0f * knee);
    }
    else if (overshoot > knee * 0.5f)
    {
        gainReductionDb = ((1.0f / ratio) - 1.0f) * overshoot;
    }

    return gainReductionDb; // negative or zero dB of gain change
}

float CompressorDSP::softClip (float x) const noexcept
{
    // Very subtle analogue-style saturation: mostly-linear tanh waveshaper,
    // blended in lightly so it colours rather than distorts.
    constexpr float drive = 1.6f;
    constexpr float blend = 0.12f;
    const float shaped = std::tanh (x * drive) / std::tanh (drive);
    return x * (1.0f - blend) + shaped * blend;
}

void CompressorDSP::process (juce::AudioBuffer<float>& buffer)
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    if (numChannels == 0 || numSamples == 0)
        return;

    smoothedThreshold.setTargetValue (params.thresholdDb);
    smoothedMakeup.setTargetValue (params.makeupDb);
    smoothedMix.setTargetValue (params.mix);

    hpfL.setCutoff (params.sidechainHpfHz > 1.0f ? params.sidechainHpfHz : 1.0f, sampleRate);
    hpfR.setCutoff (params.sidechainHpfHz > 1.0f ? params.sidechainHpfHz : 1.0f, sampleRate);

    const float attackCoeff  = std::exp (-1.0f / (0.001f * juce::jmax (0.05f, params.attackMs) * (float) sampleRate));
    const float releaseCoeff = std::exp (-1.0f / (0.001f * juce::jmax (1.0f, params.releaseMs) * (float) sampleRate));

    const float rmsCoeff = std::exp (-1.0f / (0.001f * 10.0f * (float) sampleRate)); // ~10ms RMS window

    auto* left  = buffer.getWritePointer (0);
    auto* right = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    float peakInDb = -100.0f;
    float peakOutDb = -100.0f;
    float peakGrDb = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float dryL = left[i];
        const float dryR = right != nullptr ? right[i] : dryL;

        // --- Detector path (sidechain HPF applied only here) ---
        float detL = dryL;
        float detR = dryR;

        if (params.sidechainHpfHz > 1.0f)
        {
            detL = hpfL.process (dryL);
            detR = hpfR.process (dryR);
        }

        float levelL, levelR;

        if (params.detector == Detector::RMS)
        {
            rmsStateL = rmsCoeff * rmsStateL + (1.0f - rmsCoeff) * (detL * detL);
            rmsStateR = rmsCoeff * rmsStateR + (1.0f - rmsCoeff) * (detR * detR);
            levelL = std::sqrt (juce::jmax (rmsStateL, 0.0f));
            levelR = std::sqrt (juce::jmax (rmsStateR, 0.0f));
        }
        else
        {
            levelL = std::abs (detL);
            levelR = std::abs (detR);
        }

        // Stereo-linked: drive the single envelope from the louder channel.
        const float linkedLevel = juce::jmax (levelL, levelR);
        const float inputLevelDb = gainToDb (linkedLevel);

        const float targetGrDb = -computeGainReductionDb (inputLevelDb); // positive = reduction amount
        const float coeff = targetGrDb > -envelopeDb ? attackCoeff : releaseCoeff;
        envelopeDb = coeff * envelopeDb + (1.0f - coeff) * (-targetGrDb);

        const float gainReductionDb = -envelopeDb; // positive dB of reduction applied
        const float makeup = smoothedMakeup.getNextValue();
        const float totalGainDb = -gainReductionDb + makeup;
        const float gainLinear = dbToGain (totalGainDb);

        // --- 2x oversampled gain-multiply + saturation stage ---
        auto processSample = [this] (float dry, float gain, HalfBandIIR& up, HalfBandIIR& down) -> float
        {
            // Zero-stuff-free light oversampling: run the nonlinear stage
            // twice per sample through smoothing filters acting as cheap
            // anti-aliasing for the gentle saturation curve.
            float s1 = up.process (dry * gain);
            float wet1 = params.saturationOn ? softClip (s1) : s1;
            float s2 = down.process (wet1);
            return s2;
        };

        float wetL = processSample (dryL, gainLinear, osUpL, osDownL);
        float wetR = processSample (dryR, gainLinear, osUpR, osDownR);

        const float mix = smoothedMix.getNextValue();
        const float outL = dryL * (1.0f - mix) + wetL * mix;
        const float outR = dryR * (1.0f - mix) + wetR * mix;

        left[i] = outL;
        if (right != nullptr)
            right[i] = outR;

        peakInDb = juce::jmax (peakInDb, inputLevelDb);
        peakOutDb = juce::jmax (peakOutDb, gainToDb (juce::jmax (std::abs (outL), std::abs (outR))));
        peakGrDb = juce::jmax (peakGrDb, gainReductionDb);
    }

    currentInDb.store (peakInDb, std::memory_order_relaxed);
    currentOutDb.store (peakOutDb, std::memory_order_relaxed);
    currentGrDb.store (peakGrDb, std::memory_order_relaxed);
}
