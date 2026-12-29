#include "Presets.h"
#include "ParamIDs.h"

const std::vector<KompaktPreset>& getFactoryPresets()
{
    static const std::vector<KompaktPreset> presets =
    {
        {
            "Vocals",
            {
                { ParamIDs::threshold,  -18.0f },
                { ParamIDs::makeup,       3.0f },
                { ParamIDs::attack,       8.0f },
                { ParamIDs::release,    180.0f },
                { ParamIDs::ratio,         1.0f }, // 4:1
                { ParamIDs::detector,      1.0f }, // RMS
                { ParamIDs::knee,          0.65f },
                { ParamIDs::scHpf,         1.0f }, // 60 Hz
                { ParamIDs::mix,         100.0f },
                { ParamIDs::saturation,    1.0f },
            }
        },
        {
            "Drums",
            {
                { ParamIDs::threshold,  -22.0f },
                { ParamIDs::makeup,       4.0f },
                { ParamIDs::attack,       2.0f },
                { ParamIDs::release,     90.0f },
                { ParamIDs::ratio,         2.0f }, // 8:1
                { ParamIDs::detector,      0.0f }, // Peak
                { ParamIDs::knee,          0.2f },
                { ParamIDs::scHpf,         0.0f }, // off
                { ParamIDs::mix,         100.0f },
                { ParamIDs::saturation,    1.0f },
            }
        },
        {
            "Bass",
            {
                { ParamIDs::threshold,  -20.0f },
                { ParamIDs::makeup,       2.0f },
                { ParamIDs::attack,      15.0f },
                { ParamIDs::release,    220.0f },
                { ParamIDs::ratio,         1.0f }, // 4:1
                { ParamIDs::detector,      1.0f }, // RMS
                { ParamIDs::knee,          0.7f },
                { ParamIDs::scHpf,         0.0f },
                { ParamIDs::mix,         100.0f },
                { ParamIDs::saturation,    0.0f },
            }
        },
        {
            "Mix Bus",
            {
                { ParamIDs::threshold,   -10.0f },
                { ParamIDs::makeup,        1.5f },
                { ParamIDs::attack,       30.0f },
                { ParamIDs::release,     250.0f },
                { ParamIDs::ratio,          0.0f }, // 2:1
                { ParamIDs::detector,       1.0f }, // RMS
                { ParamIDs::knee,           0.8f },
                { ParamIDs::scHpf,          0.0f },
                { ParamIDs::mix,          100.0f },
                { ParamIDs::saturation,     1.0f },
            }
        },
        {
            "Parallel Smash",
            {
                { ParamIDs::threshold,   -40.0f },
                { ParamIDs::makeup,        6.0f },
                { ParamIDs::attack,        1.0f },
                { ParamIDs::release,      60.0f },
                { ParamIDs::ratio,          4.0f }, // 20:1
                { ParamIDs::detector,       0.0f }, // Peak
                { ParamIDs::knee,           0.1f },
                { ParamIDs::scHpf,          2.0f }, // 100 Hz
                { ParamIDs::mix,           35.0f },
                { ParamIDs::saturation,     1.0f },
            }
        },
        {
            "Snare",
            {
                { ParamIDs::threshold,   -16.0f },
                { ParamIDs::makeup,        3.5f },
                { ParamIDs::attack,        0.3f },
                { ParamIDs::release,      70.0f },
                { ParamIDs::ratio,          2.0f }, // 8:1
                { ParamIDs::detector,       0.0f }, // Peak
                { ParamIDs::knee,           0.15f },
                { ParamIDs::scHpf,          1.0f }, // 60 Hz
                { ParamIDs::mix,           100.0f },
                { ParamIDs::saturation,     1.0f },
            }
        },
    };

    return presets;
}
