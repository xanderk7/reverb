#pragma once

#include <JuceHeader.h>

// A single factory preset: a human-readable name plus the parameter values
// (keyed by APVTS parameter ID) that should be applied when it is selected.
struct KompaktPreset
{
    juce::String name;
    std::map<juce::String, float> values;
};

// Factory preset bank. These are not user-editable; they exist purely as
// sensible starting points reachable from the preset selector in the UI.
const std::vector<KompaktPreset>& getFactoryPresets();
