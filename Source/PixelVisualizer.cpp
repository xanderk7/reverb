#include "PixelVisualizer.h"
#include "LookAndFeel.h"

PixelVisualizer::PixelVisualizer (KompaktAudioProcessor& processorToUse) : processor (processorToUse)
{
    pixelImage = juce::Image (juce::Image::ARGB, gridWidth, gridHeight, true);
    pixelLevel.fill (0.0f);
    pixelIsRed.fill (0.0f);
    barLevels.fill (0.0f);
    barPeaks.fill (0.0f);
    startTimerHz (45);
}

PixelVisualizer::~PixelVisualizer()
{
    stopTimer();
}

void PixelVisualizer::mouseDown (const juce::MouseEvent&)
{
    mode = (mode == Mode::Spectrum) ? Mode::Meters : Mode::Spectrum;
}

void PixelVisualizer::updateSpectrum()
{
    auto& fifo = processor.getVisualizerFifo();

    bool gotAny = false;
    float tempBlock[512];
    int numRead;

    while ((numRead = fifo.pop (tempBlock, 512)) > 0)
    {
        gotAny = true;
        for (int i = 0; i < numRead; ++i)
        {
            fifoBuffer[(size_t) fifoIndex] = tempBlock[i];
            fifoIndex = (fifoIndex + 1) % fftSize;
        }
    }

    idleDecay = gotAny ? 1.0f : juce::jmax (0.0f, idleDecay - 0.02f);

    // Copy the ring buffer out in chronological order and window it.
    std::array<float, fftSize> ordered {};
    for (int i = 0; i < fftSize; ++i)
        ordered[(size_t) i] = fifoBuffer[(size_t) ((fifoIndex + i) % fftSize)];

    window.multiplyWithWindowingTable (ordered.data(), fftSize);

    std::fill (fftData.begin(), fftData.end(), 0.0f);
    std::copy (ordered.begin(), ordered.end(), fftData.begin());

    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const double sampleRate = 44100.0; // visualizer resolution does not need the exact host rate
    const double minFreq = 30.0;
    const double maxFreq = 18000.0;

    for (int bar = 0; bar < numBars; ++bar)
    {
        const double t0 = (double) bar / (double) numBars;
        const double t1 = (double) (bar + 1) / (double) numBars;
        const double f0 = minFreq * std::pow (maxFreq / minFreq, t0);
        const double f1 = minFreq * std::pow (maxFreq / minFreq, t1);

        int bin0 = juce::jlimit (0, fftSize / 2 - 1, (int) (f0 * fftSize / sampleRate));
        int bin1 = juce::jlimit (bin0 + 1, fftSize / 2, (int) (f1 * fftSize / sampleRate));

        float maxMag = 0.0f;
        for (int b = bin0; b < bin1; ++b)
            maxMag = juce::jmax (maxMag, fftData[(size_t) b]);

        const float db = 20.0f * std::log10 (juce::jmax (maxMag, 1.0e-6f));
        const float normalised = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);

        barLevels[(size_t) bar] = barLevels[(size_t) bar] * 0.55f + normalised * 0.45f;

        if (barLevels[(size_t) bar] > barPeaks[(size_t) bar])
            barPeaks[(size_t) bar] = barLevels[(size_t) bar];
        else
            barPeaks[(size_t) bar] = juce::jmax (0.0f, barPeaks[(size_t) bar] - 0.015f);
    }
}

void PixelVisualizer::renderPixelImage()
{
    pixelLevel.fill (0.0f);
    pixelIsRed.fill (0.0f);

    auto setCell = [this] (int cx, int cy, float level, bool red)
    {
        if (cx < 0 || cx >= gridWidth || cy < 0 || cy >= gridHeight)
            return;
        const int idx = cy * gridWidth + cx;
        pixelLevel[(size_t) idx] = level;
        pixelIsRed[(size_t) idx] = red ? 1.0f : 0.0f;
    };

    if (mode == Mode::Spectrum)
    {
        const int colsPerBar = juce::jmax (1, gridWidth / numBars);

        for (int bar = 0; bar < numBars; ++bar)
        {
            const float lvl = barLevels[(size_t) bar] * idleDecay;
            const float peak = barPeaks[(size_t) bar] * idleDecay;
            const int litHeight = (int) std::round (lvl * gridHeight);
            const int peakRow = gridHeight - 1 - (int) std::round (peak * (gridHeight - 1));

            for (int c = 0; c < colsPerBar; ++c)
            {
                const int cx = bar * colsPerBar + c;
                for (int row = 0; row < gridHeight; ++row)
                {
                    const int fromBottom = gridHeight - 1 - row;
                    if (fromBottom < litHeight)
                        setCell (cx, row, juce::jmap ((float) fromBottom, 0.0f, (float) gridHeight, 0.35f, 1.0f), false);
                }
                if (peak > 0.02f)
                    setCell (cx, peakRow, 1.0f, false);
            }
        }
    }
    else
    {
        const int sectionWidth = gridWidth / 3;
        const float inDb = processor.getCompressor().getCurrentInputLevelDb();
        const float outDb = processor.getCompressor().getCurrentOutputLevelDb();
        const float grDb = processor.getCompressor().getCurrentGainReductionDb();

        const float inNorm = juce::jlimit (0.0f, 1.0f, (inDb + 60.0f) / 60.0f);
        const float outNorm = juce::jlimit (0.0f, 1.0f, (outDb + 60.0f) / 60.0f);
        const float grNorm = juce::jlimit (0.0f, 1.0f, grDb / 24.0f);

        for (int cx = 0; cx < sectionWidth; ++cx)
        {
            const int litHeight = (int) std::round (inNorm * gridHeight);
            for (int row = 0; row < gridHeight; ++row)
                if (gridHeight - 1 - row < litHeight)
                    setCell (cx, row, 0.8f, false);
        }

        for (int cx = sectionWidth; cx < sectionWidth * 2; ++cx)
        {
            const int litHeight = (int) std::round (outNorm * gridHeight);
            for (int row = 0; row < gridHeight; ++row)
                if (gridHeight - 1 - row < litHeight)
                    setCell (cx, row, 0.8f, false);
        }

        for (int cx = sectionWidth * 2; cx < gridWidth; ++cx)
        {
            const int litHeight = (int) std::round (grNorm * gridHeight);
            for (int row = 0; row < litHeight; ++row)
                setCell (cx, row, 1.0f, true);
        }
    }

    for (int y = 0; y < gridHeight; ++y)
    {
        for (int x = 0; x < gridWidth; ++x)
        {
            const int idx = y * gridWidth + x;
            const float lvl = pixelLevel[(size_t) idx];
            const bool red = pixelIsRed[(size_t) idx] > 0.5f;

            juce::Colour colour;
            if (lvl <= 0.001f)
                colour = juce::Colour (0xff0a1412); // faint "off" pixel background
            else
                colour = (red ? VynColours::red : VynColours::pixelOn).withAlpha (juce::jlimit (0.3f, 1.0f, lvl));

            pixelImage.setPixelAt (x, y, colour);
        }
    }
}

void PixelVisualizer::timerCallback()
{
    updateSpectrum();
    renderPixelImage();
    repaint();
}

void PixelVisualizer::resized() {}

void PixelVisualizer::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Recessed bevel around the screen.
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (juce::Colours::black.darker (0.3f));
    g.drawRoundedRectangle (bounds.reduced (1.0f), 3.0f, 2.0f);
    g.setColour (juce::Colour (0xff050505));
    g.fillRoundedRectangle (bounds.reduced (3.0f), 2.0f);

    auto screenBounds = bounds.reduced (5.0f);

    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
    g.drawImage (pixelImage, screenBounds, juce::RectanglePlacement::stretchToFit);

    // Overlay a faint grid to give each pixel a visible 1px gap.
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    const float cellW = screenBounds.getWidth() / (float) gridWidth;
    const float cellH = screenBounds.getHeight() / (float) gridHeight;

    for (int x = 1; x < gridWidth; ++x)
        g.drawVerticalLine ((int) (screenBounds.getX() + x * cellW), screenBounds.getY(), screenBounds.getBottom());
    for (int y = 1; y < gridHeight; ++y)
        g.drawHorizontalLine ((int) (screenBounds.getY() + y * cellH), screenBounds.getX(), screenBounds.getRight());
}
