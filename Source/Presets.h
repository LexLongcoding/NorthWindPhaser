#pragma once

#include "Parameters.h"

namespace nwp
{
//==============================================================================
/** Factory presets. Every preset starts from the parameter defaults (INIT), and
    only the values listed are changed. Values are plain (not normalized):
    choice/bool parameters use their index, Hz/dB/degree parameters use their unit. */
struct PresetValue { const char* id; float value; };

struct FactoryPreset
{
    const char* name;
    PresetValue values[24];   // terminated by an entry with id == nullptr
};

inline constexpr int numFactoryPresets = 16;

inline const FactoryPreset* factoryPresets() noexcept
{
    // Mode indices: 0 CLASSIC 4, 1 8-STAGE, 2 12-STAGE, 3 DENSE, 4 FEEDBACK, 5 ENVELOPE, 6 STEP
    // Division indices: 0 4 bars, 1 2 bars, 2 1 bar, 3 1/2, 4 1/4, 5 1/8, 6 1/8T, 7 1/16, 8 1/16T, 9 1/32
    // Wind color indices: 0 White, 1 Pink, 2 Brown
    static constexpr FactoryPreset presets[numFactoryPresets] =
    {
        { "INIT", { { nullptr, 0 } } },

        { "Gentle Breeze",
          { { ID::mode, 0 }, { ID::intensity, 0.35f }, { ID::rate, 0.25f }, { ID::depth, 0.6f },
            { ID::feedback, 0.1f }, { ID::stereo, 90 }, { ID::mix, 0.5f }, { nullptr, 0 } } },

        { "Liquid Glass",
          { { ID::mode, 0 }, { ID::intensity, 0.55f }, { ID::rate, 0.45f }, { ID::depth, 0.75f },
            { ID::center, 900 }, { ID::feedback, 0.45f }, { ID::stereo, 120 }, { ID::mix, 0.5f }, { nullptr, 0 } } },

        { "Arctic Swirl",
          { { ID::mode, 2 }, { ID::intensity, 0.7f }, { ID::rate, 0.15f }, { ID::depth, 0.9f },
            { ID::center, 650 }, { ID::feedback, 0.5f }, { ID::stereo, 140 }, { ID::mix, 0.5f }, { nullptr, 0 } } },

        { "Frozen Lake",
          { { ID::mode, 1 }, { ID::intensity, 0.6f }, { ID::rate, 0.08f }, { ID::depth, 0.8f },
            { ID::center, 500 }, { ID::feedback, 0.35f }, { ID::stereo, 100 }, { ID::mix, 0.55f },
            { ID::noiseColor, 1 }, { ID::noiseLevel, 0.12f }, { ID::noiseGust, 0.4f }, { ID::noisePre, 1 }, { nullptr, 0 } } },

        { "Steel Aurora",
          { { ID::mode, 3 }, { ID::density, 2 }, { ID::intensity, 0.85f }, { ID::rate, 0.2f }, { ID::depth, 0.85f },
            { ID::center, 1200 }, { ID::feedback, 0.6f }, { ID::stereo, 90 }, { ID::mix, 0.5f }, { nullptr, 0 } } },

        { "Glacier Grind",
          { { ID::mode, 3 }, { ID::density, 1 }, { ID::intensity, 0.8f }, { ID::sync, 1 }, { ID::division, 1 },
            { ID::depth, 0.9f }, { ID::center, 900 }, { ID::feedback, -0.6f }, { ID::stereo, 60 }, { ID::mix, 0.5f }, { nullptr, 0 } } },

        { "Howling Jet",
          { { ID::mode, 4 }, { ID::intensity, 0.85f }, { ID::rate, 0.12f }, { ID::depth, 0.75f },
            { ID::center, 1200 }, { ID::feedback, 0.8f }, { ID::stereo, 90 }, { ID::mix, 0.55f }, { nullptr, 0 } } },

        { "Negative Pole",
          { { ID::mode, 4 }, { ID::intensity, 0.75f }, { ID::rate, 0.6f }, { ID::depth, 0.7f },
            { ID::center, 1500 }, { ID::feedback, -0.8f }, { ID::stereo, 45 }, { ID::mix, 0.5f }, { nullptr, 0 } } },

        { "Snowdrift Envelope",
          { { ID::mode, 5 }, { ID::intensity, 0.7f }, { ID::envSens, 0.7f }, { ID::envSpeed, 0.4f },
            { ID::depth, 0.8f }, { ID::center, 600 }, { ID::feedback, 0.4f }, { ID::stereo, 90 }, { ID::mix, 0.55f }, { nullptr, 0 } } },

        { "Frostbite Funk",
          { { ID::mode, 5 }, { ID::intensity, 0.8f }, { ID::envSens, 0.85f }, { ID::envSpeed, 0.8f },
            { ID::depth, 0.9f }, { ID::center, 500 }, { ID::feedback, 0.55f }, { ID::stereo, 30 }, { ID::mix, 0.6f }, { nullptr, 0 } } },

        { "Ice Steps",
          { { ID::mode, 6 }, { ID::intensity, 0.8f }, { ID::sync, 1 }, { ID::division, 7 }, { ID::steps, 8 },
            { ID::glide, 0.1f }, { ID::depth, 0.8f }, { ID::feedback, 0.4f }, { ID::stereo, 90 }, { ID::mix, 0.5f }, { nullptr, 0 } } },

        { "Crystal Sequencer",
          { { ID::mode, 6 }, { ID::intensity, 0.7f }, { ID::sync, 1 }, { ID::division, 5 }, { ID::steps, 16 },
            { ID::glide, 0.35f }, { ID::depth, 0.85f }, { ID::center, 1100 }, { ID::feedback, 0.3f }, { ID::stereo, 150 },
            { ID::mix, 0.5f }, { nullptr, 0 } } },

        { "Tempo Tide",
          { { ID::mode, 1 }, { ID::intensity, 0.65f }, { ID::sync, 1 }, { ID::division, 2 }, { ID::depth, 0.8f },
            { ID::center, 800 }, { ID::feedback, 0.4f }, { ID::stereo, 180 }, { ID::mix, 0.5f }, { nullptr, 0 } } },

        { "Blizzard",
          { { ID::mode, 2 }, { ID::intensity, 0.8f }, { ID::rate, 1.2f }, { ID::depth, 0.9f }, { ID::center, 900 },
            { ID::feedback, 0.5f }, { ID::stereo, 120 }, { ID::mix, 0.6f },
            { ID::noiseColor, 2 }, { ID::noiseLevel, 0.45f }, { ID::noiseGust, 0.85f }, { ID::noisePre, 1 },
            { ID::output, -2 }, { nullptr, 0 } } },

        { "North Wind",
          { { ID::mode, 1 }, { ID::intensity, 0.55f }, { ID::rate, 0.15f }, { ID::depth, 0.75f }, { ID::center, 700 },
            { ID::feedback, 0.3f }, { ID::stereo, 90 }, { ID::mix, 0.65f },
            { ID::noiseColor, 1 }, { ID::noiseLevel, 0.35f }, { ID::noiseGust, 0.7f }, { ID::noiseFollow, 0.6f },
            { ID::noisePre, 1 }, { nullptr, 0 } } },
    };
    return presets;
}
} // namespace nwp
