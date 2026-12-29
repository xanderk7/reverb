#include "PluginEditor.h"
#include "Presets.h"
#include "ParamIDs.h"

namespace
{
    juce::RangedAudioParameter& param (KompaktAudioProcessor& p, const char* id)
    {
        auto* found = p.apvts.getParameter (id);
        jassert (found != nullptr);
        return *found;
    }
}

KompaktAudioProcessorEditor::KompaktAudioProcessorEditor (KompaktAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      thresholdKnob (p.apvts, ParamIDs::threshold, "THRESHOLD", " dB"),
      makeupKnob (p.apvts, ParamIDs::makeup, "MAKEUP", " dB"),
      attackKnob (p.apvts, ParamIDs::attack, "ATTACK", " ms"),
      releaseKnob (p.apvts, ParamIDs::release, "RELEASE", " ms"),
      kneeKnob (p.apvts, ParamIDs::knee, "KNEE"),
      mixKnob (p.apvts, ParamIDs::mix, "MIX", " %"),
      ratioSelector (param (p, ParamIDs::ratio), { "2:1", "4:1", "8:1", "12:1", "20:1" }, "RATIO"),
      detectorSelector (param (p, ParamIDs::detector), { "PEAK", "RMS" }, "DETECTOR"),
      scHpfSelector (param (p, ParamIDs::scHpf), { "OFF", "60", "100", "150" }, "SC HPF"),
      bypassSwitch (param (p, ParamIDs::bypass), "BYPASS"),
      saturationSwitch (param (p, ParamIDs::saturation), "SATURATION"),
      powerSwitch (param (p, ParamIDs::power)),
      visualizer (p)
{
    setLookAndFeel (&lookAndFeel);

    for (auto* c : { &thresholdKnob, &makeupKnob, &attackKnob, &releaseKnob, &kneeKnob, &mixKnob })
        addAndMakeVisible (c);

    addAndMakeVisible (ratioSelector);
    addAndMakeVisible (detectorSelector);
    addAndMakeVisible (scHpfSelector);

    addAndMakeVisible (bypassSwitch);
    addAndMakeVisible (saturationSwitch);
    addAndMakeVisible (powerSwitch);
    addAndMakeVisible (lamp);
    addAndMakeVisible (visualizer);

    nameLabel.setText ("KOMPAKT", juce::dontSendNotification);
    nameLabel.setFont (juce::Font (22.0f, juce::Font::bold));
    nameLabel.setColour (juce::Label::textColourId, VynColours::labelText);
    nameLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (nameLabel);

    subtitleLabel.setText ("VYN OPTICAL COMPRESSOR", juce::dontSendNotification);
    subtitleLabel.setFont (juce::Font (11.0f));
    subtitleLabel.setColour (juce::Label::textColourId, VynColours::labelText.withAlpha (0.8f));
    subtitleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (subtitleLabel);

    vynLogoLabel.setText ("V Y N", juce::dontSendNotification);
    vynLogoLabel.setFont (juce::Font (16.0f, juce::Font::bold));
    vynLogoLabel.setColour (juce::Label::textColourId, VynColours::labelText.withAlpha (0.9f));
    vynLogoLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (vynLogoLabel);

    vynAudioLabel.setText ("VYN Audio", juce::dontSendNotification);
    vynAudioLabel.setFont (juce::Font (10.0f));
    vynAudioLabel.setColour (juce::Label::textColourId, VynColours::labelText.withAlpha (0.6f));
    vynAudioLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (vynAudioLabel);

    prevPresetButton.onClick = [this] { nextPreset (-1); };
    nextPresetButton.onClick = [this] { nextPreset (1); };
    addAndMakeVisible (prevPresetButton);
    addAndMakeVisible (nextPresetButton);

    presetNameLabel.setJustificationType (juce::Justification::centred);
    presetNameLabel.setColour (juce::Label::textColourId, VynColours::labelText);
    presetNameLabel.setFont (juce::Font (12.0f, juce::Font::bold));
    presetNameLabel.setText (getFactoryPresets()[(size_t) processor.getCurrentPresetIndex()].name,
                              juce::dontSendNotification);
    addAndMakeVisible (presetNameLabel);

    setResizable (true, true);
    if (getConstrainer() == nullptr)
        setConstrainer (new juce::ComponentBoundsConstrainer());
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);
    getConstrainer()->setSizeLimits ((int) (baseWidth * 0.75), (int) (baseHeight * 0.75),
                                      (int) (baseWidth * 2.0), (int) (baseHeight * 2.0));

    setSize (baseWidth, baseHeight);

    startTimerHz (30);
}

KompaktAudioProcessorEditor::~KompaktAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void KompaktAudioProcessorEditor::nextPreset (int direction)
{
    const auto& presets = getFactoryPresets();
    int idx = processor.getCurrentPresetIndex() + direction;
    idx = (idx % (int) presets.size() + (int) presets.size()) % (int) presets.size();
    processor.loadPreset (idx);
    presetNameLabel.setText (presets[(size_t) idx].name, juce::dontSendNotification);
}

void KompaktAudioProcessorEditor::timerCallback()
{
    const bool powered = param (processor, ParamIDs::power).getValue() > 0.5f;
    const float grDb = processor.getCompressor().getCurrentGainReductionDb();
    const float target = powered ? juce::jlimit (0.0f, 1.0f, 0.08f + grDb / 18.0f) : 0.0f;
    smoothedGrForLamp = smoothedGrForLamp * 0.8f + target * 0.2f;
    lamp.setBrightness (smoothedGrForLamp);
}

void KompaktAudioProcessorEditor::buildNoiseTexture (int w, int h)
{
    const int key = w * 10000 + h;
    if (key == noiseTextureKey)
        return;

    noiseTextureKey = key;
    noiseTexture = juce::Image (juce::Image::ARGB, w, h, true);
    juce::Random rng (12345);

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            const float n = rng.nextFloat();
            noiseTexture.setPixelAt (x, y, juce::Colours::white.withAlpha (n * 0.035f));
        }
    }
}

void KompaktAudioProcessorEditor::drawScrews (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto drawScrew = [&g] (juce::Point<float> centre, float radius)
    {
        juce::ColourGradient grad (juce::Colours::white, centre.x - radius * 0.3f, centre.y - radius * 0.3f,
                                    VynColours::silver.darker (0.6f), centre.x + radius * 0.3f, centre.y + radius * 0.3f, false);
        g.setGradientFill (grad);
        g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre));
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre), 1.0f);

        // Phillips cross slot.
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        juce::Line<float> l1 (centre.translated (-radius * 0.5f, 0), centre.translated (radius * 0.5f, 0));
        juce::Line<float> l2 (centre.translated (0, -radius * 0.5f), centre.translated (0, radius * 0.5f));
        g.drawLine (l1, 1.4f);
        g.drawLine (l2, 1.4f);
    };

    const float r = juce::jmax (4.0f, area.getWidth() * 0.009f);
    const float inset = r * 2.2f;
    drawScrew (area.getTopLeft().translated (inset, inset), r);
    drawScrew (area.getTopRight().translated (-inset, inset), r);
    drawScrew (area.getBottomLeft().translated (inset, -inset), r);
    drawScrew (area.getBottomRight().translated (-inset, -inset), r);
}

void KompaktAudioProcessorEditor::drawRackEars (juce::Graphics& g, juce::Rectangle<float> fullArea)
{
    const float earWidth = fullArea.getWidth() * 0.025f;

    for (bool leftEar : { true, false })
    {
        auto ear = leftEar ? fullArea.removeFromLeft (earWidth) : fullArea.removeFromRight (earWidth);
        juce::ColourGradient grad (VynColours::faceplateTop.brighter (0.05f), ear.getX(), ear.getY(),
                                    VynColours::faceplateBottom.darker (0.1f), ear.getX(), ear.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRect (ear);

        const auto centre1 = ear.getCentre().withY (ear.getY() + ear.getHeight() * 0.18f);
        const auto centre2 = ear.getCentre().withY (ear.getY() + ear.getHeight() * 0.82f);
        const float r = earWidth * 0.3f;

        for (auto c : { centre1, centre2 })
        {
            juce::ColourGradient chromeGrad (juce::Colours::white, c.x - r * 0.3f, c.y - r * 0.3f,
                                              VynColours::chrome.darker (0.5f), c.x + r * 0.3f, c.y + r * 0.3f, false);
            g.setGradientFill (chromeGrad);
            g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 0.9f).withCentre (c));
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 0.9f).withCentre (c), 1.0f);
            g.drawLine (c.x - r * 0.6f, c.y, c.x + r * 0.6f, c.y, 1.2f);
        }
    }
}

void KompaktAudioProcessorEditor::drawFaceplate (juce::Graphics& g, juce::Rectangle<float> area)
{
    juce::ColourGradient grad (VynColours::faceplateTop, area.getCentreX(), area.getY(),
                                VynColours::faceplateBottom, area.getCentreX(), area.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRect (area);

    buildNoiseTexture ((int) area.getWidth(), (int) area.getHeight());
    g.setOpacity (1.0f);
    g.drawImageAt (noiseTexture, (int) area.getX(), (int) area.getY());

    g.setColour (juce::Colours::white.withAlpha (0.15f));
    g.drawRect (area.reduced (2.0f), 1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawRect (area, 1.0f);

    drawScrews (g, area);
}

void KompaktAudioProcessorEditor::drawBottomStrip (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setColour (VynColours::bottomStrip);
    g.fillRect (area);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawLine (area.getX(), area.getY(), area.getRight(), area.getY(), 1.0f);
}

void KompaktAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Optional dark starfield background behind the faceplate.
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff05070a), bounds.getCentreX(), bounds.getY(),
                                              juce::Colour (0xff000000), bounds.getCentreX(), bounds.getBottom(), false));
    g.fillRect (bounds);

    juce::Random starRng (99);
    for (int i = 0; i < 80; ++i)
    {
        const float sx = starRng.nextFloat() * bounds.getWidth();
        const float sy = starRng.nextFloat() * bounds.getHeight();
        const float s = starRng.nextFloat() * 1.4f + 0.3f;
        g.setColour (juce::Colours::white.withAlpha (starRng.nextFloat() * 0.5f));
        g.fillEllipse (sx, sy, s, s);
    }

    const float stripHeight = bounds.getHeight() * 0.15f;
    auto faceplateArea = bounds.withTrimmedBottom (stripHeight).reduced (bounds.getWidth() * 0.012f, bounds.getHeight() * 0.012f);
    auto stripArea = bounds.removeFromBottom (stripHeight);

    drawFaceplate (g, faceplateArea);
    drawBottomStrip (g, stripArea);

    auto earArea = faceplateArea;
    drawRackEars (g, earArea);
}

void KompaktAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().toFloat();
    const float stripHeight = bounds.getHeight() * 0.15f;

    auto stripArea = bounds.removeFromBottom (stripHeight).toNearestInt();
    auto faceplateArea = bounds.reduced (bounds.getWidth() * 0.03f, bounds.getHeight() * 0.03f);

    // --- Bottom strip: branding + preset selector ---
    {
        auto strip = stripArea.reduced ((int) (stripArea.getWidth() * 0.02f), (int) (stripArea.getHeight() * 0.15f));
        auto left = strip.removeFromLeft (strip.getWidth() / 3);
        vynLogoLabel.setBounds (left);

        auto right = strip.removeFromRight (strip.getWidth() / 2);
        vynAudioLabel.setBounds (right);

        auto presetArea = strip;
        prevPresetButton.setBounds (presetArea.removeFromLeft (28));
        nextPresetButton.setBounds (presetArea.removeFromRight (28));
        presetNameLabel.setBounds (presetArea.reduced (4, 0));
    }

    // --- Faceplate layout ---
    auto area = faceplateArea;

    const float bypassColWidth = area.getWidth() * 0.07f;
    const float lampColWidth = area.getWidth() * 0.09f;
    const float leftPanelWidth = area.getWidth() * 0.20f;

    auto workArea = area.toNearestInt();
    auto bypassCol = workArea.removeFromLeft ((int) bypassColWidth);
    auto lampCol = workArea.removeFromRight ((int) lampColWidth);
    auto leftPanel = workArea.removeFromLeft ((int) leftPanelWidth);
    auto knobGrid = workArea;

    // Bypass toggle, vertically centred.
    bypassSwitch.setBounds (bypassCol.withSizeKeepingCentre (bypassCol.getWidth(),
                                                               juce::jmin (bypassCol.getHeight() / 2, 140)));

    // Lamp + power switch column.
    {
        auto col = lampCol;
        auto lampBounds = col.removeFromTop (col.getHeight() / 2).withSizeKeepingCentre (
            juce::jmin (col.getWidth(), 70), juce::jmin (col.getWidth(), 70));
        lamp.setBounds (lampBounds);

        auto powerBounds = col.withSizeKeepingCentre (juce::jmin (col.getWidth(), 60), juce::jmin (col.getWidth(), 60));
        powerSwitch.setBounds (powerBounds);
    }

    // Left info panel: name/subtitle on top, pixel visualizer screen below.
    {
        auto panel = leftPanel.reduced (6, 10);
        auto textArea = panel.removeFromTop (panel.getHeight() * 0.3f);
        nameLabel.setBounds (textArea.removeFromTop (textArea.getHeight() * 0.6f));
        subtitleLabel.setBounds (textArea);

        panel.removeFromTop (10);
        auto screenArea = panel.removeFromTop (juce::jmin (panel.getHeight(), (int) (panel.getWidth() * 0.5f)));
        visualizer.setBounds (screenArea);
    }

    // Knob grid: top row of 5 (4 knobs + ratio selector), bottom row of
    // 3 selectors/knee plus a small mix knob and saturation toggle.
    {
        auto grid = knobGrid;
        const int topRowHeight = (int) (grid.getHeight() * 0.42f);
        auto topRow = grid.removeFromTop (topRowHeight);
        grid.removeFromTop ((int) (grid.getHeight() * 0.06f));
        auto bottomRow = grid;

        const int topColWidth = topRow.getWidth() / 5;
        thresholdKnob.setBounds (topRow.removeFromLeft (topColWidth).reduced (6));
        makeupKnob.setBounds (topRow.removeFromLeft (topColWidth).reduced (6));
        attackKnob.setBounds (topRow.removeFromLeft (topColWidth).reduced (6));
        releaseKnob.setBounds (topRow.removeFromLeft (topColWidth).reduced (6));
        ratioSelector.setBounds (topRow.reduced (6));

        const int bottomColWidth = bottomRow.getWidth() / 5;
        detectorSelector.setBounds (bottomRow.removeFromLeft (bottomColWidth).reduced (6));
        kneeKnob.setBounds (bottomRow.removeFromLeft (bottomColWidth).reduced (6));
        scHpfSelector.setBounds (bottomRow.removeFromLeft (bottomColWidth).reduced (6));
        mixKnob.setBounds (bottomRow.removeFromLeft (bottomColWidth).reduced (10));
        saturationSwitch.setBounds (bottomRow.reduced (10));
    }
}
