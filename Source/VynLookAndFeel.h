#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/**
    VynLookAndFeel
    --------------
    Draws every rotary knob as a matte-black, slightly tapered cylinder with
    a knurled rim, a white indicator line, and tick marks around it -
    matching the look of the knobs on the pedal artwork. Everything is drawn
    with juce::Graphics paths/gradients, no image assets required.
*/
class VynLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VynLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                            float sliderPosProportional, float rotaryStartAngle,
                            float rotaryEndAngle, juce::Slider& slider) override;

    juce::Font getLabelFont (juce::Label&) override;

private:
    static constexpr int numTicks = 11;
};
