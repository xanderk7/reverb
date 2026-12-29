#pragma once

#include <JuceHeader.h>
#include "LookAndFeel.h"

// A labelled rotary knob: a juce::Slider styled by VynLookAndFeel plus a
// caption label drawn underneath it, matching the reference layout where
// section names sit below their knobs.
class RotaryKnob : public juce::Component
{
public:
    RotaryKnob (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                const juce::String& caption, const juce::String& suffix = {});

    void resized() override;

    juce::Slider slider;

private:
    juce::Label captionLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// A chunky black flat pointer/lever-style stepped selector, with printed
// white labels around it at each discrete position. Click to advance to
// the next position, right-click (or shift-click) to go back, mouse wheel
// also cycles through positions.
class SelectorSwitch : public juce::Component
{
public:
    SelectorSwitch (juce::RangedAudioParameter& param, juce::StringArray positionLabels,
                     const juce::String& caption);

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override;

private:
    void setIndex (int newIndex);

    juce::RangedAudioParameter& parameter;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    juce::StringArray labels;
    juce::Label captionLabel;
    int currentIndex = 0;
};

// A chrome bat-handle toggle switch mounted on a hex nut, bound to a bool
// parameter. Used for BYPASS and the saturation on/off toggle.
class ToggleSwitch : public juce::Component
{
public:
    ToggleSwitch (juce::RangedAudioParameter& param, const juce::String& caption,
                  const juce::String& offLabel = "OFF", const juce::String& onLabel = "ON");

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::RangedAudioParameter& parameter;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    juce::Label captionLabel;
    juce::String offText, onText;
    bool state = false;
};

// Small black pointer knob with OFF / ON printed labels, used as the power
// switch next to the jewel lamp.
class PowerSwitch : public juce::Component
{
public:
    explicit PowerSwitch (juce::RangedAudioParameter& param);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::RangedAudioParameter& parameter;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    bool state = true;
};

// The round chrome-bezelled red jewel lamp. Purely visual; its brightness
// (0 = unlit, 1 = fully lit) is pushed in from the editor's timer, following
// gain reduction when the plugin is powered on.
class JewelLamp : public juce::Component
{
public:
    void setBrightness (float newBrightness)
    {
        brightness = juce::jlimit (0.0f, 1.0f, newBrightness);
        repaint();
    }

    void paint (juce::Graphics& g) override;

private:
    float brightness = 0.0f;
};
