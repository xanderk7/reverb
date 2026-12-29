#include "VynLookAndFeel.h"

VynLookAndFeel::VynLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::black);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

juce::Font VynLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (13.0f, juce::Font::bold));
}

void VynLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                        juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // --- Drop shadow under the knob ---------------------------------------
    {
        juce::Path shadow;
        shadow.addEllipse (centre.x - radius + 1.5f, centre.y - radius + 3.0f, radius * 2.0f, radius * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillPath (shadow);
    }

    // --- Knurled grip ring (outer edge) ------------------------------------
    {
        auto ringBounds = juce::Rectangle<float> (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (juce::Colour (0xff050505));
        g.fillEllipse (ringBounds);

        const int numGrooves = 28;
        g.setColour (juce::Colour (0xff2a2a2a));
        for (int i = 0; i < numGrooves; ++i)
        {
            const float a = (float) i / (float) numGrooves * juce::MathConstants<float>::twoPi;
            juce::Line<float> groove (centre.getPointOnCircumference (radius * 0.86f, a),
                                       centre.getPointOnCircumference (radius * 0.98f, a));
            g.drawLine (groove, 0.9f);
        }
    }

    // --- Flat top face (slightly smaller, tapered-cylinder look) ----------
    const float topRadius = radius * 0.78f;
    {
        juce::ColourGradient grad (juce::Colour (0xff3a3a3a), centre.x - topRadius * 0.5f, centre.y - topRadius * 0.6f,
                                    juce::Colour (0xff0c0c0c), centre.x, centre.y + topRadius,
                                    true);
        g.setGradientFill (grad);
        g.fillEllipse (centre.x - topRadius, centre.y - topRadius, topRadius * 2.0f, topRadius * 2.0f);

        g.setColour (juce::Colour (0xff000000));
        g.drawEllipse (centre.x - topRadius, centre.y - topRadius, topRadius * 2.0f, topRadius * 2.0f, 1.0f);
    }

    // --- Soft highlight, top-left -------------------------------------------
    {
        juce::Path highlight;
        highlight.addEllipse (centre.x - topRadius * 0.55f, centre.y - topRadius * 0.75f, topRadius * 0.9f, topRadius * 0.55f);
        g.saveState();
        g.reduceClipRegion (juce::Rectangle<int> ((int) (centre.x - topRadius), (int) (centre.y - topRadius),
                                                    (int) (topRadius * 2.0f), (int) (topRadius * 2.0f)));
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillPath (highlight);
        g.restoreState();
    }

    // --- Tick marks around the knob ----------------------------------------
    g.setColour (juce::Colour (0xff1a1a1a));
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = (float) i / (float) (numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        juce::Line<float> tick (centre.getPointOnCircumference (radius * 1.04f, a),
                                 centre.getPointOnCircumference (radius * 1.16f, a));
        g.drawLine (tick, 1.6f);
    }

    // --- White indicator line, centre to edge -------------------------------
    {
        juce::Path pointer;
        const float pointerThickness = juce::jmax (2.0f, topRadius * 0.12f);
        pointer.addRoundedRectangle (-pointerThickness * 0.5f, -topRadius * 0.92f, pointerThickness, topRadius * 0.78f, pointerThickness * 0.4f);
        g.setColour (juce::Colours::white);
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
    }
}
