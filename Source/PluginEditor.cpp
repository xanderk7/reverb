#include "PluginEditor.h"

namespace
{
    constexpr int editorWidth = 420;
    constexpr int editorHeight = 640;

    const juce::Colour pedalGreen (0xff2fa33a);
    const juce::Colour pedalGreenDark (0xff1c6c26);
    const juce::Colour pedalGreenLight (0xff55c763);
    const juce::Colour knobBlack (0xff111111);
    const juce::Colour silverLight (0xffe8e8e8);
    const juce::Colour silverDark (0xffb8b8b8);
    const juce::Colour ledRed (0xffff2a2a);
}

//==============================================================================
void AetherisAudioProcessorEditor::Footswitch::paintButton (juce::Graphics& g, bool isHighlighted, bool isDown)
{
    auto bounds = getLocalBounds().toFloat();
    auto plate = bounds.reduced (2.0f);

    // Drop shadow.
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (plate.translated (0.0f, 3.0f), 6.0f);

    // Brushed silver plate with a soft vertical gradient + highlight.
    juce::ColourGradient grad (silverLight, plate.getX(), plate.getY(),
                                silverDark, plate.getX(), plate.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (plate, 6.0f);

    if (isDown)
    {
        g.setColour (juce::Colours::black.withAlpha (0.15f));
        g.fillRoundedRectangle (plate, 6.0f);
    }
    else if (isHighlighted)
    {
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillRoundedRectangle (plate, 6.0f);
    }

    // Fine brushed-metal lines.
    g.setColour (juce::Colours::black.withAlpha (0.06f));
    for (float x = plate.getX() + 4.0f; x < plate.getRight(); x += 3.0f)
        g.drawVerticalLine ((int) x, plate.getY() + 2.0f, plate.getBottom() - 2.0f);

    g.setColour (juce::Colour (0xff6a6a6a));
    g.drawRoundedRectangle (plate, 6.0f, 1.2f);

    // Four screws.
    const float screwR = 3.0f;
    for (auto corner : { plate.getTopLeft(), plate.getTopRight(), plate.getBottomLeft(), plate.getBottomRight() })
    {
        auto c = corner + juce::Point<float> (corner.x < plate.getCentreX() ? 8.0f : -8.0f,
                                               corner.y < plate.getCentreY() ? 8.0f : -8.0f);
        g.setColour (silverDark.darker (0.2f));
        g.fillEllipse (c.x - screwR, c.y - screwR, screwR * 2.0f, screwR * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawLine (c.x - screwR * 0.7f, c.y, c.x + screwR * 0.7f, c.y, 0.8f);
    }
}

//==============================================================================
AetherisAudioProcessorEditor::AetherisAudioProcessorEditor (AetherisAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&lookAndFeel);

    auto setupRotary = [this] (juce::Slider& s, juce::Label& label, const juce::String& text, float textSize, double defaultValue)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        s.setPopupDisplayEnabled (true, true, this); // tooltip bubble while dragging
        s.setRotaryParameters (juce::MathConstants<float>::pi * -0.75f,
                                juce::MathConstants<float>::pi * 0.75f, true); // ~ -135..+135 degrees
        s.setMouseDragSensitivity (180);
        s.setDoubleClickReturnValue (true, defaultValue); // double-click resets to default
        s.setScrollWheelEnabled (true);
        addAndMakeVisible (s);

        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colours::black);
        label.setFont (juce::Font (juce::FontOptions (textSize, juce::Font::bold)));
        addAndMakeVisible (label);
    };

    setupRotary (decaySlider, decayLabel, "DECAY", 15.0f, 45.0);
    setupRotary (toneSlider, toneLabel, "TONE", 15.0f, 55.0);
    setupRotary (mixSlider, mixLabel, "MIX", 15.0f, 35.0);
    setupRotary (preDelaySlider, preDelayLabel, "PRE-DELAY", 10.0f, 10.0);
    setupRotary (sizeSlider, sizeLabel, "SIZE", 10.0f, 50.0);

    auto& apvts = processorRef.getValueTreeState();
    decayAttachment = std::make_unique<SliderAttachment> (apvts, AetherisAudioProcessor::decayId, decaySlider);
    toneAttachment = std::make_unique<SliderAttachment> (apvts, AetherisAudioProcessor::toneId, toneSlider);
    mixAttachment = std::make_unique<SliderAttachment> (apvts, AetherisAudioProcessor::mixId, mixSlider);
    preDelayAttachment = std::make_unique<SliderAttachment> (apvts, AetherisAudioProcessor::preDelayId, preDelaySlider);
    sizeAttachment = std::make_unique<SliderAttachment> (apvts, AetherisAudioProcessor::sizeId, sizeSlider);

    addAndMakeVisible (footswitch);
    footswitch.onClick = [this] { repaint(); };
    footswitch.onStateChange = [this] { repaint(); };
    bypassAttachment = std::make_unique<ButtonAttachment> (apvts, AetherisAudioProcessor::bypassId, footswitch);

    titleLabel.setText ("VYN REVERB", juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::black);
    titleLabel.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
    addAndMakeVisible (titleLabel);

    subtitleLabel.setText ("Pro Reverb Pedal", juce::dontSendNotification);
    subtitleLabel.setJustificationType (juce::Justification::centred);
    subtitleLabel.setColour (juce::Label::textColourId, juce::Colours::black.withAlpha (0.75f));
    subtitleLabel.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::italic)));
    addAndMakeVisible (subtitleLabel);

    brandLabel.setText ("VYN", juce::dontSendNotification);
    brandLabel.setJustificationType (juce::Justification::centred);
    brandLabel.setColour (juce::Label::textColourId, juce::Colours::black.withAlpha (0.85f));
    brandLabel.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
    addAndMakeVisible (brandLabel);

    addAndMakeVisible (visualizer);
    processorRef.setVisualizer (&visualizer);

    setSize (editorWidth, editorHeight);
    setResizable (false, false);
}

AetherisAudioProcessorEditor::~AetherisAudioProcessorEditor()
{
    processorRef.setVisualizer (nullptr);
    setLookAndFeel (nullptr);
}

//==============================================================================
void AetherisAudioProcessorEditor::drawJack (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& label)
{
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (area.expanded (3.0f));

    juce::ColourGradient grad (silverLight, area.getX(), area.getY(), silverDark, area.getRight(), area.getBottom(), true);
    g.setGradientFill (grad);
    g.fillEllipse (area);

    g.setColour (juce::Colour (0xff3a3a3a));
    g.fillEllipse (area.reduced (area.getWidth() * 0.32f));

    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.drawEllipse (area.reduced (1.0f), 1.0f);

    g.setColour (juce::Colours::black);
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    g.drawText (label, area.translated (0.0f, area.getHeight() * 0.9f).withSizeKeepingCentre (area.getWidth() + 20.0f, 14.0f),
                juce::Justification::centred);
}

void AetherisAudioProcessorEditor::drawLed (juce::Graphics& g)
{
    const bool bypassed = footswitch.getToggleState();
    const bool active = ! bypassed;

    auto centre = juce::Point<float> (editorWidth * 0.5f, 505.0f);
    const float r = 7.0f;

    if (active)
    {
        // Soft outer glow.
        juce::ColourGradient glow (ledRed.withAlpha (0.55f), centre.x, centre.y,
                                    ledRed.withAlpha (0.0f), centre.x, centre.y - r * 4.0f, true);
        g.setGradientFill (glow);
        g.fillEllipse (centre.x - r * 4.0f, centre.y - r * 4.0f, r * 8.0f, r * 8.0f);
    }

    g.setColour (active ? ledRed : juce::Colour (0xff4a1414));
    g.fillEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 1.0f);

    if (active)
    {
        g.setColour (juce::Colours::white.withAlpha (0.6f));
        g.fillEllipse (centre.x - r * 0.4f, centre.y - r * 0.5f, r * 0.6f, r * 0.4f);
    }
}

void AetherisAudioProcessorEditor::drawPedalBody (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff232323)); // neutral dark grey backdrop

    juce::Rectangle<float> body (20.0f, 20.0f, (float) editorWidth - 40.0f, (float) editorHeight - 40.0f);

    // Body drop shadow.
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (body.translated (0.0f, 6.0f), 26.0f);

    // Glossy green enamel body: lighter at the top, darker at the edges.
    juce::ColourGradient bodyGrad (pedalGreenLight, body.getCentreX(), body.getY(),
                                    pedalGreenDark, body.getCentreX(), body.getBottom(), false);
    bodyGrad.addColour (0.25, pedalGreen);
    g.setGradientFill (bodyGrad);
    g.fillRoundedRectangle (body, 26.0f);

    // Radial sheen for the glossy highlight.
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.18f), body.getCentreX(), body.getY() + body.getHeight() * 0.18f,
                                 juce::Colours::white.withAlpha (0.0f), body.getCentreX(), body.getY() + body.getHeight() * 0.6f, true);
    g.setGradientFill (sheen);
    g.fillRoundedRectangle (body, 26.0f);

    // A couple of faint scratches / wear marks.
    juce::Random rng (12345);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    for (int i = 0; i < 10; ++i)
    {
        auto x1 = body.getX() + rng.nextFloat() * body.getWidth();
        auto y1 = body.getY() + rng.nextFloat() * body.getHeight();
        auto len = 10.0f + rng.nextFloat() * 30.0f;
        auto angle = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        g.drawLine (x1, y1, x1 + len * std::cos (angle), y1 + len * std::sin (angle), 1.0f);
    }

    // Thin darker-green border.
    g.setColour (pedalGreenDark.darker (0.3f));
    g.drawRoundedRectangle (body.reduced (1.0f), 26.0f, 2.0f);

    // Recessed screen bezel.
    auto screenArea = juce::Rectangle<float> (85.0f, 60.0f, 250.0f, 110.0f).expanded (6.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (screenArea, 8.0f);
    g.setColour (juce::Colour (0xff050505));
    g.drawRoundedRectangle (screenArea, 8.0f, 2.0f);

    // Knob tick-mark backdrops / small recessed rings behind each knob are
    // handled by the LookAndFeel itself, so nothing extra needed here.

    drawLed (g);

    // Left/right jacks.
    drawJack (g, juce::Rectangle<float> (6.0f, 300.0f, 26.0f, 26.0f), "IN");
    drawJack (g, juce::Rectangle<float> (editorWidth - 32.0f, 300.0f, 26.0f, 26.0f), "OUT");
}

void AetherisAudioProcessorEditor::paint (juce::Graphics& g)
{
    drawPedalBody (g);
}

void AetherisAudioProcessorEditor::resized()
{
    visualizer.setBounds (85, 60, 250, 110);

    titleLabel.setBounds (0, 185, editorWidth, 32);
    subtitleLabel.setBounds (0, 216, editorWidth, 18);

    // Main triangle: DECAY centered and higher, TONE/MIX left & right below.
    decaySlider.setBounds (editorWidth / 2 - 48, 268, 96, 96);
    decayLabel.setBounds (decaySlider.getX() - 20, decaySlider.getBottom() + 2, 136, 16);

    toneSlider.setBounds (72, 392, 96, 96);
    toneLabel.setBounds (toneSlider.getX() - 20, toneSlider.getBottom() + 2, 136, 16);

    mixSlider.setBounds (editorWidth - 72 - 96, 392, 96, 96);
    mixLabel.setBounds (mixSlider.getX() - 20, mixSlider.getBottom() + 2, 136, 16);

    // Secondary knobs, smaller, tucked above-outside the main triangle.
    preDelaySlider.setBounds (30, 268, 64, 64);
    preDelayLabel.setBounds (preDelaySlider.getX() - 24, preDelaySlider.getBottom() + 1, 112, 14);

    sizeSlider.setBounds (editorWidth - 30 - 64, 268, 64, 64);
    sizeLabel.setBounds (sizeSlider.getX() - 24, sizeSlider.getBottom() + 1, 112, 14);

    footswitch.setBounds (editorWidth / 2 - 75, 525, 150, 48);

    brandLabel.setBounds (0, 590, editorWidth, 22);
}
