#include "LookAndFeel.h"

VynLookAndFeel::VynLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, VynColours::labelText);
    setColour (juce::Label::textColourId, VynColours::labelText);
}

juce::Font VynLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (11.0f, juce::Font::bold);
}

void VynLookAndFeel::drawKnobScale (juce::Graphics& g, juce::Rectangle<float> bounds,
                                     float startAngle, float endAngle, int numDivisions)
{
    const auto centre = bounds.getCentre();
    const float radius = bounds.getWidth() * 0.5f;
    g.setColour (VynColours::labelText);
    g.setFont (juce::Font (juce::jmax (8.0f, radius * 0.16f)));

    for (int i = 0; i <= numDivisions; ++i)
    {
        const float t = (float) i / (float) numDivisions;
        const float angle = startAngle + t * (endAngle - startAngle);
        const float tickR = radius * 1.08f;
        const juce::Point<float> p = centre.getPointOnCircumference (tickR, angle);

        juce::String text (i);
        juce::Rectangle<float> textBox (28.0f, 14.0f);
        textBox.setCentre (p);
        g.drawText (text, textBox, juce::Justification::centred);
    }
}

void VynLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPosProportional, float rotaryStartAngle,
                                        float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();

    // Force a square working area so the knob is always circular, even
    // when the slider component itself is not square.
    const float squareSize = juce::jmin (bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre (squareSize, squareSize);

    // Leave room around the knob body for the printed scale text.
    auto knobBounds = bounds.reduced (bounds.getWidth() * 0.22f);
    const float radius = knobBounds.getWidth() * 0.5f;
    const auto centre = knobBounds.getCentre();

    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Scale + numerals around the outside.
    drawKnobScale (g, knobBounds, rotaryStartAngle, rotaryEndAngle, 10);

    // Drop shadow.
    {
        juce::Path shadowPath;
        shadowPath.addEllipse (knobBounds.translated (radius * 0.08f, radius * 0.12f));
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillPath (shadowPath);
    }

    // Knurled/fluted skirt.
    {
        const int numFlutes = 18;
        for (int i = 0; i < numFlutes; ++i)
        {
            const float fluteAngle = juce::MathConstants<float>::twoPi * (float) i / (float) numFlutes;
            juce::Path flute;
            auto p1 = centre.getPointOnCircumference (radius * 0.86f, fluteAngle);
            auto p2 = centre.getPointOnCircumference (radius * 1.0f, fluteAngle);
            flute.startNewSubPath (p1);
            flute.lineTo (p2);
            const bool lit = std::sin (fluteAngle - juce::MathConstants<float>::pi * 0.25f) > 0.0f;
            g.setColour (lit ? VynColours::bakeliteHi.withAlpha (0.6f) : juce::Colours::black.withAlpha (0.6f));
            g.strokePath (flute, juce::PathStrokeType (juce::jmax (1.2f, radius * 0.05f)));
        }
    }

    // Main body gradient (matte black Bakelite).
    {
        juce::ColourGradient grad (VynColours::bakeliteHi, centre.x - radius * 0.4f, centre.y - radius * 0.4f,
                                    VynColours::bakelite, centre.x + radius * 0.3f, centre.y + radius * 0.5f, true);
        g.setGradientFill (grad);
        g.fillEllipse (knobBounds.reduced (radius * 0.14f));
    }

    // Domed centre cap with concentric ring groove.
    {
        auto capBounds = knobBounds.reduced (radius * 0.42f);
        juce::ColourGradient capGrad (juce::Colour (0xff4a4a4a), capBounds.getX(), capBounds.getY(),
                                       juce::Colour (0xff0d0d0d), capBounds.getRight(), capBounds.getBottom(), false);
        g.setGradientFill (capGrad);
        g.fillEllipse (capBounds);

        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawEllipse (capBounds.reduced (capBounds.getWidth() * 0.18f), 1.2f);
    }

    // Top-left specular highlight.
    {
        juce::ColourGradient hi (juce::Colours::white.withAlpha (0.18f), centre.x - radius * 0.5f, centre.y - radius * 0.5f,
                                  juce::Colours::transparentWhite, centre.x, centre.y, true);
        g.setGradientFill (hi);
        g.fillEllipse (knobBounds.reduced (radius * 0.18f));
    }

    // White indicator line on the skirt edge.
    {
        juce::Path indicator;
        auto p1 = centre.getPointOnCircumference (radius * 0.68f, angle);
        auto p2 = centre.getPointOnCircumference (radius * 0.98f, angle);
        indicator.startNewSubPath (p1);
        indicator.lineTo (p2);
        g.setColour (juce::Colours::white);
        g.strokePath (indicator, juce::PathStrokeType (juce::jmax (1.5f, radius * 0.07f)));
    }
}
