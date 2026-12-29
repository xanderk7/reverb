#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "LookAndFeel.h"
#include "Controls.h"
#include "PixelVisualizer.h"

class KompaktAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit KompaktAudioProcessorEditor (KompaktAudioProcessor&);
    ~KompaktAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawFaceplate (juce::Graphics& g, juce::Rectangle<float> area);
    void drawBottomStrip (juce::Graphics& g, juce::Rectangle<float> area);
    void drawScrews (juce::Graphics& g, juce::Rectangle<float> faceplateArea);
    void drawRackEars (juce::Graphics& g, juce::Rectangle<float> fullArea);
    void buildNoiseTexture (int w, int h);
    void nextPreset (int direction);

    KompaktAudioProcessor& processor;
    VynLookAndFeel lookAndFeel;

    static constexpr int baseWidth = 980;
    static constexpr int baseHeight = 560;

    juce::Image noiseTexture;
    int noiseTextureKey = -1;

    // --- Controls ---
    RotaryKnob thresholdKnob, makeupKnob, attackKnob, releaseKnob, kneeKnob, mixKnob;
    SelectorSwitch ratioSelector, detectorSelector, scHpfSelector;
    ToggleSwitch bypassSwitch, saturationSwitch;
    PowerSwitch powerSwitch;
    JewelLamp lamp;
    PixelVisualizer visualizer;

    juce::Label nameLabel, subtitleLabel, vynLogoLabel, vynAudioLabel;

    juce::TextButton prevPresetButton { "<" }, nextPresetButton { ">" };
    juce::Label presetNameLabel;

    float smoothedGrForLamp = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KompaktAudioProcessorEditor)
};
