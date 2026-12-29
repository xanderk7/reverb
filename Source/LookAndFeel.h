#pragma once

#include <JuceHeader.h>

// Shared colour palette, matched to the reference hardware-style faceplate.
namespace VynColours
{
    const juce::Colour faceplateTop    (0xff3e505a);
    const juce::Colour faceplateBottom (0xff2f3f47);
    const juce::Colour bottomStrip     (0xff1a1a1a);
    const juce::Colour labelText       (0xffe6e6e0);
    const juce::Colour bakelite        (0xff151515);
    const juce::Colour bakeliteHi      (0xff3a3a3a);
    const juce::Colour silver          (0xffd9dadb);
    const juce::Colour chrome          (0xffc9ccd1);
    const juce::Colour red             (0xffe8352b);
    const juce::Colour pixelOn         (0xffdff3f0);
}

// Custom LookAndFeel implementing the Bakelite-style rotary knob with a
// fluted skirt, domed cap and a printed 0-10 arc scale.
class VynLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VynLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                            float sliderPosProportional, float rotaryStartAngle,
                            float rotaryEndAngle, juce::Slider& slider) override;

    juce::Font getLabelFont (juce::Label&) override;

    static void drawKnobScale (juce::Graphics& g, juce::Rectangle<float> bounds,
                                float startAngle, float endAngle, int numDivisions);
};
