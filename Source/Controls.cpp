#include "Controls.h"

//==============================================================================
RotaryKnob::RotaryKnob (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                         const juce::String& caption, const juce::String& suffix)
{
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                 juce::MathConstants<float>::pi * 2.8f, true);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setPopupDisplayEnabled (true, true, this);
    slider.setTextValueSuffix (suffix);
    slider.setDoubleClickReturnValue (true, apvts.getParameter (paramId)->getDefaultValue()
                                                 * (apvts.getParameterRange (paramId).end
                                                    - apvts.getParameterRange (paramId).start)
                                             + apvts.getParameterRange (paramId).start);
    addAndMakeVisible (slider);

    captionLabel.setText (caption, juce::dontSendNotification);
    captionLabel.setJustificationType (juce::Justification::centred);
    captionLabel.setColour (juce::Label::textColourId, VynColours::labelText);
    addAndMakeVisible (captionLabel);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, slider);
}

void RotaryKnob::resized()
{
    auto bounds = getLocalBounds();
    captionLabel.setBounds (bounds.removeFromBottom (16));
    slider.setBounds (bounds);
}

//==============================================================================
SelectorSwitch::SelectorSwitch (juce::RangedAudioParameter& param, juce::StringArray positionLabels,
                                 const juce::String& caption)
    : parameter (param), labels (std::move (positionLabels))
{
    attachment = std::make_unique<juce::ParameterAttachment> (parameter,
        [this] (float value) { currentIndex = (int) std::round (value); repaint(); }, nullptr);
    attachment->sendInitialUpdate();

    captionLabel.setText (caption, juce::dontSendNotification);
    captionLabel.setJustificationType (juce::Justification::centred);
    captionLabel.setColour (juce::Label::textColourId, VynColours::labelText);
    addAndMakeVisible (captionLabel);
    setWantsKeyboardFocus (false);
}

void SelectorSwitch::resized()
{
    auto bounds = getLocalBounds();
    captionLabel.setBounds (bounds.removeFromBottom (16));
}

void SelectorSwitch::setIndex (int newIndex)
{
    newIndex = juce::jlimit (0, labels.size() - 1, newIndex);
    attachment->setValueAsCompleteGesture ((float) newIndex);
}

void SelectorSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown() || e.mods.isShiftDown())
        setIndex (currentIndex - 1 < 0 ? labels.size() - 1 : currentIndex - 1);
    else
        setIndex ((currentIndex + 1) % labels.size());
}

void SelectorSwitch::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY > 0)
        setIndex ((currentIndex + 1) % labels.size());
    else if (wheel.deltaY < 0)
        setIndex (currentIndex - 1 < 0 ? labels.size() - 1 : currentIndex - 1);
}

void SelectorSwitch::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    bounds.removeFromBottom (18.0f);
    const float squareSize = juce::jmin (bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre (squareSize, squareSize);
    auto knobBounds = bounds.reduced (bounds.getWidth() * 0.28f);
    const auto centre = knobBounds.getCentre();
    const float radius = knobBounds.getWidth() * 0.5f;

    const float startAngle = juce::MathConstants<float>::pi * 1.2f;
    const float endAngle = juce::MathConstants<float>::pi * 2.8f;
    const int numPositions = labels.size();

    // Printed position labels around the lever's travel.
    g.setColour (VynColours::labelText);
    g.setFont (juce::Font (juce::jmax (8.0f, radius * 0.22f)));

    for (int i = 0; i < numPositions; ++i)
    {
        const float t = numPositions > 1 ? (float) i / (float) (numPositions - 1) : 0.0f;
        const float angle = startAngle + t * (endAngle - startAngle);
        const auto p = centre.getPointOnCircumference (radius * 1.45f, angle);
        juce::Rectangle<float> textBox (46.0f, 14.0f);
        textBox.setCentre (p);
        g.drawText (labels[i], textBox, juce::Justification::centred);
    }

    // Drop shadow + flat lever body.
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillEllipse (knobBounds.translated (radius * 0.06f, radius * 0.1f));

    juce::ColourGradient bodyGrad (juce::Colour (0xff3a3a3a), centre.x - radius * 0.3f, centre.y - radius * 0.3f,
                                    juce::Colour (0xff0c0c0c), centre.x + radius * 0.3f, centre.y + radius * 0.4f, true);
    g.setGradientFill (bodyGrad);
    g.fillEllipse (knobBounds);

    const float currentT = numPositions > 1 ? (float) currentIndex / (float) (numPositions - 1) : 0.0f;
    const float pointerAngle = startAngle + currentT * (endAngle - startAngle);

    // Flat pointer lever.
    juce::Path pointer;
    auto tip = centre.getPointOnCircumference (radius * 0.95f, pointerAngle);
    auto baseL = centre.getPointOnCircumference (radius * 0.18f, pointerAngle - juce::MathConstants<float>::halfPi * 0.5f);
    auto baseR = centre.getPointOnCircumference (radius * 0.18f, pointerAngle + juce::MathConstants<float>::halfPi * 0.5f);
    pointer.startNewSubPath (baseL);
    pointer.lineTo (tip);
    pointer.lineTo (baseR);
    pointer.closeSubPath();
    g.setColour (juce::Colours::black);
    g.fillPath (pointer);

    juce::Path indicatorLine;
    indicatorLine.startNewSubPath (centre.getPointOnCircumference (radius * 0.3f, pointerAngle));
    indicatorLine.lineTo (tip);
    g.setColour (juce::Colours::white);
    g.strokePath (indicatorLine, juce::PathStrokeType (juce::jmax (1.5f, radius * 0.08f)));

    g.setColour (juce::Colour (0xff050505));
    g.fillEllipse (knobBounds.reduced (radius * 0.6f));
}

//==============================================================================
ToggleSwitch::ToggleSwitch (juce::RangedAudioParameter& param, const juce::String& caption,
                             const juce::String& offLabel, const juce::String& onLabel)
    : parameter (param), offText (offLabel), onText (onLabel)
{
    attachment = std::make_unique<juce::ParameterAttachment> (parameter,
        [this] (float value) { state = value > 0.5f; repaint(); }, nullptr);
    attachment->sendInitialUpdate();

    captionLabel.setText (caption, juce::dontSendNotification);
    captionLabel.setJustificationType (juce::Justification::centred);
    captionLabel.setColour (juce::Label::textColourId, VynColours::labelText);
    addAndMakeVisible (captionLabel);
}

void ToggleSwitch::resized()
{
    auto bounds = getLocalBounds();
    captionLabel.setBounds (bounds.removeFromBottom (16));
}

void ToggleSwitch::mouseDown (const juce::MouseEvent&)
{
    attachment->setValueAsCompleteGesture (state ? 0.0f : 1.0f);
}

void ToggleSwitch::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    bounds.removeFromBottom (18.0f);
    auto centre = bounds.getCentre();
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());

    // Hex nut base.
    juce::Path hex;
    for (int i = 0; i < 6; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / 6.0f;
        auto p = centre.getPointOnCircumference (size * 0.3f, a);
        if (i == 0) hex.startNewSubPath (p); else hex.lineTo (p);
    }
    hex.closeSubPath();
    g.setColour (juce::Colour (0xff202020));
    g.fillPath (hex);
    g.setColour (VynColours::chrome.withAlpha (0.5f));
    g.strokePath (hex, juce::PathStrokeType (1.5f));

    // Chrome bat handle, tilted left (off) or right (on).
    const float tiltAngle = state ? 0.35f : -0.35f;
    juce::Path handle;
    handle.addRoundedRectangle (-size * 0.07f, -size * 0.42f, size * 0.14f, size * 0.42f, size * 0.07f);

    juce::AffineTransform transform = juce::AffineTransform::rotation (tiltAngle)
                                           .translated (centre);
    juce::Path transformed = handle;
    transformed.applyTransform (transform);

    juce::ColourGradient chromeGrad (juce::Colours::white, centre.x - size * 0.1f, centre.y - size * 0.3f,
                                      VynColours::chrome.darker (0.4f), centre.x + size * 0.1f, centre.y, false);
    g.setGradientFill (chromeGrad);
    g.fillPath (transformed);
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.strokePath (transformed, juce::PathStrokeType (1.0f));

    g.setColour (juce::Colours::black);
    g.fillEllipse (juce::Rectangle<float> (size * 0.12f, size * 0.12f).withCentre (centre));

    g.setColour (VynColours::labelText.withAlpha (0.8f));
    g.setFont (juce::Font (10.0f));
    g.drawText (offText, bounds.getX(), (int) bounds.getBottom() - 14, (int) bounds.getWidth() * 0.5f, 14, juce::Justification::centred);
    g.drawText (onText, (int) (bounds.getX() + bounds.getWidth() * 0.5f), (int) bounds.getBottom() - 14, (int) bounds.getWidth() * 0.5f, 14, juce::Justification::centred);
}

//==============================================================================
PowerSwitch::PowerSwitch (juce::RangedAudioParameter& param) : parameter (param)
{
    attachment = std::make_unique<juce::ParameterAttachment> (parameter,
        [this] (float value) { state = value > 0.5f; repaint(); }, nullptr);
    attachment->sendInitialUpdate();
}

void PowerSwitch::mouseDown (const juce::MouseEvent&)
{
    attachment->setValueAsCompleteGesture (state ? 0.0f : 1.0f);
}

void PowerSwitch::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (4.0f);
    auto centre = bounds.getCentre();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    bounds = bounds.withSizeKeepingCentre (radius * 2.0f, radius * 2.0f);

    juce::ColourGradient bodyGrad (juce::Colour (0xff3a3a3a), centre.x - radius * 0.3f, centre.y - radius * 0.3f,
                                    juce::Colour (0xff0a0a0a), centre.x + radius * 0.3f, centre.y + radius * 0.3f, true);
    g.setGradientFill (bodyGrad);
    g.fillEllipse (bounds);

    const float angle = state ? juce::MathConstants<float>::pi * 1.75f : juce::MathConstants<float>::pi * 1.25f;
    juce::Path pointer;
    pointer.startNewSubPath (centre);
    pointer.lineTo (centre.getPointOnCircumference (radius * 0.85f, angle));
    g.setColour (juce::Colours::white);
    g.strokePath (pointer, juce::PathStrokeType (juce::jmax (1.5f, radius * 0.12f)));

    g.setColour (VynColours::labelText);
    g.setFont (juce::Font (9.0f, juce::Font::bold));
    g.drawText ("OFF", bounds.translated (-radius * 0.9f, radius * 0.6f).withSizeKeepingCentre (24, 12),
                juce::Justification::centred);
    g.drawText ("ON", bounds.translated (radius * 0.9f, radius * 0.6f).withSizeKeepingCentre (24, 12),
                juce::Justification::centred);
}

//==============================================================================
void JewelLamp::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (2.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    bounds = bounds.withSizeKeepingCentre (radius * 2.0f, radius * 2.0f);
    auto centre = bounds.getCentre();

    // Soft red glow, scaling with brightness.
    if (brightness > 0.01f)
    {
        juce::ColourGradient glow (VynColours::red.withAlpha (0.55f * brightness), centre.x, centre.y,
                                    VynColours::red.withAlpha (0.0f), centre.x, centre.y - radius * 2.2f, true);
        g.setGradientFill (glow);
        g.fillEllipse (bounds.expanded (radius * 1.2f));
    }

    // Chrome bezel.
    juce::ColourGradient bezelGrad (juce::Colours::white, centre.x - radius * 0.4f, centre.y - radius * 0.4f,
                                     VynColours::chrome.darker (0.5f), centre.x + radius * 0.4f, centre.y + radius * 0.4f, false);
    g.setGradientFill (bezelGrad);
    g.fillEllipse (bounds);

    // Glowing red lens: dim unlit maroon at brightness 0, blooming to a
    // bright glowing red at brightness 1, so the lamp visibly reacts to
    // gain reduction rather than always reading as solid red.
    auto lensBounds = bounds.reduced (radius * 0.38f);
    const juce::Colour unlit (0xff3a0e0c);
    const juce::Colour lit = VynColours::red.brighter (0.3f);
    const juce::Colour lensColour = unlit.interpolatedWith (lit, brightness);

    juce::ColourGradient lensGrad (lensColour.brighter (0.2f + brightness * 0.6f), centre.x - radius * 0.12f, centre.y - radius * 0.18f,
                                    lensColour.darker (0.3f), centre.x, centre.y + radius * 0.2f, true);
    g.setGradientFill (lensGrad);
    g.fillEllipse (lensBounds);

    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (bounds.reduced (1.0f), 1.5f);
}
