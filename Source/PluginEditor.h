#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "VynLookAndFeel.h"
#include "PixelVisualizer.h"

/**
    AetherisAudioProcessorEditor
    ------------------------------
    The whole pedal GUI: enamel-green body, three knurled black knobs,
    the pixel-screen spectrum visualizer, a silver footswitch with a red
    LED, and the silver IN/OUT jacks. Everything is painted with code
    (gradients, paths, shadows) - no image assets needed.
*/
class AetherisAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit AetherisAudioProcessorEditor (AetherisAudioProcessor&);
    ~AetherisAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // The footswitch: a big silver plate at the bottom of the pedal that
    // toggles bypass when clicked. Drawn entirely in paintButton().
    class Footswitch : public juce::Button
    {
    public:
        Footswitch() : juce::Button ("footswitch") {}
        void paintButton (juce::Graphics&, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    };

    void drawPedalBody (juce::Graphics& g);
    void drawJack (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& label);
    void drawLed (juce::Graphics& g);

    AetherisAudioProcessor& processorRef;
    VynLookAndFeel lookAndFeel;

    juce::Slider decaySlider, toneSlider, mixSlider, preDelaySlider, sizeSlider;
    juce::Label decayLabel, toneLabel, mixLabel, preDelayLabel, sizeLabel;
    juce::Label titleLabel, subtitleLabel, brandLabel;

    Footswitch footswitch;

    PixelVisualizer visualizer;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment, toneAttachment, mixAttachment, preDelayAttachment, sizeAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AetherisAudioProcessorEditor)
};
