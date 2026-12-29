#include "PixelVisualizer.h"
#include <cstring>
#include <vector>

PixelVisualizer::PixelVisualizer()
{
    setOpaque (true);
    bandLevels.fill (0.0f);
    peakLevels.fill (0.0f);
    sampleAccumulator.fill (0.0f);
    startTimerHz (30); // ~30 fps, as specified
}

void PixelVisualizer::pushAudioData (const float* samples, int numSamples) noexcept
{
    // Lock-free write into the ring buffer. If the GUI thread falls behind
    // and the fifo is full we simply drop the oldest-pending samples rather
    // than block - correctness of the visual display matters far less than
    // never stalling the audio thread.
    int start1, size1, start2, size2;
    abstractFifo.prepareToWrite (numSamples, start1, size1, start2, size2);

    if (size1 > 0)
        std::memcpy (fifoBuffer.data() + start1, samples, (size_t) size1 * sizeof (float));
    if (size2 > 0)
        std::memcpy (fifoBuffer.data() + start2, samples + size1, (size_t) size2 * sizeof (float));

    abstractFifo.finishedWrite (size1 + size2);
}

void PixelVisualizer::timerCallback()
{
    const int ready = abstractFifo.getNumReady();

    if (ready > 0)
    {
        silenceCounter = 0;

        int start1, size1, start2, size2;
        abstractFifo.prepareToRead (ready, start1, size1, start2, size2);
        const int total = size1 + size2;

        // Copy everything newly available out of the fifo (message thread,
        // so a brief heap buffer here is fine - the audio thread never
        // touches this).
        std::vector<float> newData ((size_t) total);
        if (size1 > 0) std::memcpy (newData.data(), fifoBuffer.data() + start1, (size_t) size1 * sizeof (float));
        if (size2 > 0) std::memcpy (newData.data() + size1, fifoBuffer.data() + start2, (size_t) size2 * sizeof (float));
        abstractFifo.finishedRead (total);

        const int accSize = (int) sampleAccumulator.size();

        if (total >= accSize)
        {
            // Plenty of fresh data: the accumulator becomes just its tail.
            std::memcpy (sampleAccumulator.data(), newData.data() + (total - accSize), (size_t) accSize * sizeof (float));
        }
        else
        {
            // Slide the existing contents left and append the new samples.
            const int keep = accSize - total;
            std::memmove (sampleAccumulator.data(), sampleAccumulator.data() + total, (size_t) keep * sizeof (float));
            std::memcpy (sampleAccumulator.data() + keep, newData.data(), (size_t) total * sizeof (float));
        }
    }
    else
    {
        ++silenceCounter;
    }

    const bool idle = silenceCounter > 45; // ~1.5s of no new audio

    if (! idle)
    {
        // Window + forward FFT on the most recent fftSize samples.
        fftData.fill (0.0f);
        std::memcpy (fftData.data(), sampleAccumulator.data(), (size_t) fftSize * sizeof (float));
        window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        // Group the lower half of the bins into 32 log-spaced bands.
        const int numUsableBins = fftSize / 2;
        const float minBin = 1.0f;
        const float maxBin = (float) numUsableBins;

        const float decay = decayAmount.load (std::memory_order_relaxed);
        // Longer DECAY -> slower bar fall and slower peak fall, matching the
        // visible length of the reverb tail.
        const float riseSpeed = 0.55f;
        const float fallSpeed = juce::jmap (decay, 0.35f, 0.04f);
        const float peakFallSpeed = juce::jmap (decay, 0.02f, 0.003f);

        for (int band = 0; band < numBands; ++band)
        {
            const float t0 = (float) band / (float) numBands;
            const float t1 = (float) (band + 1) / (float) numBands;
            const int bin0 = juce::jlimit (1, numUsableBins - 1, (int) (minBin * std::pow (maxBin / minBin, t0)));
            const int bin1 = juce::jlimit (bin0 + 1, numUsableBins, (int) (minBin * std::pow (maxBin / minBin, t1)));

            float magnitude = 0.0f;
            for (int bin = bin0; bin < bin1; ++bin)
                magnitude = juce::jmax (magnitude, fftData[(size_t) bin]);

            // Convert to a rough dB scale then normalise to 0-1 for drawing.
            const float db = juce::Decibels::gainToDecibels (magnitude, -60.0f);
            const float level = juce::jlimit (0.0f, 1.0f, juce::jmap (db, -54.0f, 6.0f, 0.0f, 1.0f));

            auto& current = bandLevels[(size_t) band];
            const float speed = level > current ? riseSpeed : fallSpeed;
            current += (level - current) * speed;

            auto& peak = peakLevels[(size_t) band];
            if (current > peak)
                peak = current;
            else
                peak = juce::jmax (0.0f, peak - peakFallSpeed);
        }
    }
    else
    {
        // Idle: flat, dim pattern - gently breathing so the screen doesn't
        // look dead, matching "idle pattern" from the spec.
        for (int band = 0; band < numBands; ++band)
        {
            bandLevels[(size_t) band] *= 0.9f;
            peakLevels[(size_t) band] *= 0.9f;
        }
    }

    renderLowResImage();
    repaint();
}

void PixelVisualizer::renderLowResImage()
{
    const juce::Colour bg (0xff081c0c);
    const juce::Colour dim (0xff123018);
    const juce::Colour barDark (0xff1f7a33);
    const juce::Colour barBright (0xff5cff6a);
    const juce::Colour peakColour (0xfff2ffcf);

    juce::Graphics g (lowResImage);
    g.fillAll (bg);

    const int barWidth = imageWidth / numBands; // 2px per band at 64/32
    const bool idle = silenceCounter > 45;

    for (int band = 0; band < numBands; ++band)
    {
        const float level = bandLevels[(size_t) band];
        const int barHeightPx = idle ? 1 : juce::jlimit (0, imageHeight - 1, (int) (level * (float) (imageHeight - 1)));
        const int x = band * barWidth;

        for (int yPix = 0; yPix < imageHeight; ++yPix)
        {
            const int fromBottom = imageHeight - 1 - yPix;
            juce::Colour pixelColour = dim;

            if (fromBottom <= barHeightPx && barHeightPx > 0)
            {
                const float frac = barHeightPx > 0 ? (float) fromBottom / (float) barHeightPx : 0.0f;
                pixelColour = barDark.interpolatedWith (barBright, frac);
            }

            for (int px = 0; px < barWidth - 1; ++px) // 1px gap between bars
                lowResImage.setPixelAt (x + px, yPix, pixelColour);
        }

        // Peak-hold dot.
        const int peakHeightPx = juce::jlimit (0, imageHeight - 1, (int) (peakLevels[(size_t) band] * (float) (imageHeight - 1)));
        const int peakY = imageHeight - 1 - peakHeightPx;
        if (peakHeightPx > 0)
            for (int px = 0; px < barWidth - 1; ++px)
                lowResImage.setPixelAt (x + px, peakY, peakColour);
    }

    // Faint scanlines for the CRT/LCD feel.
    for (int y = 0; y < imageHeight; y += 2)
        for (int x = 0; x < imageWidth; ++x)
        {
            auto c = lowResImage.getPixelAt (x, y);
            lowResImage.setPixelAt (x, y, c.darker (0.15f));
        }
}

void PixelVisualizer::resized() {}

void PixelVisualizer::paint (juce::Graphics& g)
{
    g.setColour (juce::Colour (0xff030a04));
    g.fillRect (getLocalBounds());

    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality); // hard-edged, blocky pixels
    g.drawImage (lowResImage, getLocalBounds().toFloat());

    // Thin inset bezel so the screen looks recessed into the pedal body.
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRect (getLocalBounds(), 2);
}
