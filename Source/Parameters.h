#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace nwp
{
namespace ID
{
    inline constexpr const char* mode        = "mode";
    inline constexpr const char* density     = "density";
    inline constexpr const char* intensity   = "intensity";
    inline constexpr const char* rate        = "rate";
    inline constexpr const char* sync        = "sync";
    inline constexpr const char* division    = "division";
    inline constexpr const char* depth       = "depth";
    inline constexpr const char* center      = "centre";   // ID keeps its original spelling (saved projects)
    inline constexpr const char* feedback    = "feedback";
    inline constexpr const char* stereo      = "stereo";
    inline constexpr const char* mix         = "mix";
    inline constexpr const char* envSens     = "envSens";
    inline constexpr const char* envSpeed    = "envSpeed";
    inline constexpr const char* steps       = "steps";
    inline constexpr const char* glide       = "glide";
    // ID string keeps its original spelling so existing projects and automation still load.
    inline constexpr const char* noiseColor  = "noiseColour";
    inline constexpr const char* noiseLevel  = "noiseLevel";
    inline constexpr const char* noiseGust   = "noiseGust";
    inline constexpr const char* noiseFollow = "noiseFollow";
    inline constexpr const char* noisePre    = "noisePre";
    inline constexpr const char* output      = "output";
}

enum Mode
{
    classic4 = 0,
    stage8,
    stage12,
    dense,
    feedbackMode,
    envelopeMode,
    stepMode,
    numModes
};

inline const juce::StringArray& modeNames()
{
    static const juce::StringArray names { "CLASSIC 4", "8-STAGE", "12-STAGE", "DENSE",
                                           "FEEDBACK", "ENVELOPE", "STEP" };
    return names;
}

inline const juce::StringArray& modeTaglines()
{
    static const juce::StringArray names { "gentle, liquid", "pronounced sweep", "deep swirl",
                                           "dense, metallic", "resonant, sharp", "follows dynamics",
                                           "rhythmic sequence" };
    return names;
}

inline const juce::StringArray& densityNames()  { static const juce::StringArray n { "16", "20", "24" }; return n; }
inline const juce::StringArray& colorNames()   { static const juce::StringArray n { "White", "Pink", "Brown" }; return n; }
inline const juce::StringArray& divisionNames()
{
    static const juce::StringArray n { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
    return n;
}

// Length of each division in quarter-note beats
inline double divisionBeats (int index)
{
    static const double beats[] { 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    return beats[juce::jlimit (0, 9, index)];
}

inline int stagesForMode (int mode, int densityIndex)
{
    switch (mode)
    {
        case classic4:     return 4;
        case stage8:       return 8;
        case stage12:      return 12;
        case dense:        return 16 + 4 * juce::jlimit (0, 2, densityIndex);
        case feedbackMode: return 6;
        case envelopeMode: return 8;
        case stepMode:     return 8;
        default:           return 4;
    }
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto pct = [] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + "%"; };

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ID::mode, 1 }, "Mode", modeNames(), 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ID::density, 1 }, "Density", densityNames(), 0));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::intensity, 1 }, "Intensity",
        NormalisableRange<float> (0.0f, 1.0f), 0.5f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::rate, 1 }, "Rate",
        NormalisableRange<float> (0.02f, 10.0f, 0.0f, 0.3f), 0.35f,
        AudioParameterFloatAttributes().withLabel ("Hz")
            .withStringFromValueFunction ([] (float v, int) { return String (v, v < 1.0f ? 2 : 1) + " Hz"; })));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ID::sync, 1 }, "Sync", false));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ID::division, 1 }, "Division", divisionNames(), 4));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::depth, 1 }, "Depth",
        NormalisableRange<float> (0.0f, 1.0f), 0.7f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::center, 1 }, "Center",
        NormalisableRange<float> (150.0f, 4000.0f, 0.0f, 0.35f), 700.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")
            .withStringFromValueFunction ([] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz"
                                                                                  : String (juce::roundToInt (v)) + " Hz"; })));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::feedback, 1 }, "Feedback",
        NormalisableRange<float> (-1.0f, 1.0f), 0.3f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return (v > 0.0f ? "+" : "") + String (juce::roundToInt (v * 100.0f)) + "%"; })));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::stereo, 1 }, "Stereo",
        NormalisableRange<float> (0.0f, 180.0f), 90.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v)) + juce::String::fromUTF8 ("\xc2\xb0"); })));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 1.0f), 0.5f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::envSens, 1 }, "Env Sens",
        NormalisableRange<float> (0.0f, 1.0f), 0.6f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::envSpeed, 1 }, "Env Speed",
        NormalisableRange<float> (0.0f, 1.0f), 0.5f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { ID::steps, 1 }, "Steps", 2, 16, 8));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::glide, 1 }, "Glide",
        NormalisableRange<float> (0.0f, 1.0f), 0.15f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ID::noiseColor, 1 }, "Wind Color", colorNames(), 1));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::noiseLevel, 1 }, "Wind Level",
        NormalisableRange<float> (0.0f, 1.0f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::noiseGust, 1 }, "Wind Gust",
        NormalisableRange<float> (0.0f, 1.0f), 0.5f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::noiseFollow, 1 }, "Wind Follow",
        NormalisableRange<float> (0.0f, 1.0f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ID::noisePre, 1 }, "Wind Into Phaser", true));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ID::output, 1 }, "Output",
        NormalisableRange<float> (-24.0f, 12.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return (v > 0.0f ? "+" : "") + String (v, 1) + " dB"; })));

    return { p.begin(), p.end() };
}
} // namespace nwp
