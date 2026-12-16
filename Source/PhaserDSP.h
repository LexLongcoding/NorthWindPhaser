#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <juce_core/juce_core.h>

namespace nwp
{
static constexpr int maxStages = 24;

//==============================================================================
/** Cascade of first-order all-pass sections with per-sample coefficient ramps. */
struct AllpassChain
{
    std::array<float, maxStages> state {};
    std::array<float, maxStages> coef {};
    std::array<float, maxStages> coefStep {};

    void reset() noexcept
    {
        state.fill (0.0f);
        coefStep.fill (0.0f);
    }

    void setTargets (const float* targets, int numStages, int rampSamples, bool snap) noexcept
    {
        for (int i = 0; i < numStages; ++i)
        {
            if (snap) { coef[(size_t) i] = targets[i]; coefStep[(size_t) i] = 0.0f; }
            else      coefStep[(size_t) i] = (targets[i] - coef[(size_t) i]) / (float) rampSamples;
        }
    }

    inline float process (float x, int numStages) noexcept
    {
        for (int i = 0; i < numStages; ++i)
        {
            auto& a = coef[(size_t) i];
            a += coefStep[(size_t) i];
            auto& s = state[(size_t) i];
            const float y = a * x + s;   // y[n] = a x[n] + x[n-1] - a y[n-1]
            s = x - a * y;
            x = y;
        }
        return x;
    }
};

//==============================================================================
/** Fast decorrelated noise source with white / pink / brown colouring. */
struct ColouredNoise
{
    uint32_t seed = 0x9E3779B9u;
    float b0 = 0, b1 = 0, b2 = 0, brown = 0;

    void reset (uint32_t newSeed) noexcept { seed = newSeed | 1u; b0 = b1 = b2 = brown = 0.0f; }

    inline float white() noexcept
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        return (float) (int32_t) seed * (1.0f / 2147483648.0f);
    }

    // colour: 0 white, 1 pink, 2 brown. Output is roughly RMS-matched (~0.3 RMS).
    inline float next (int colour) noexcept
    {
        const float w = white();
        if (colour == 0)
            return w * 0.52f;

        if (colour == 1)
        {
            b0 = 0.99765f * b0 + w * 0.0990460f;   // Paul Kellet "economy" pink filter
            b1 = 0.96300f * b1 + w * 0.2965164f;
            b2 = 0.57000f * b2 + w * 1.0526913f;
            return (b0 + b1 + b2 + w * 0.1848f) * 0.175f;
        }

        brown = (brown + 0.02f * w) * (1.0f / 1.02f);
        return brown * 5.15f;
    }
};

//==============================================================================
/** Chamberlin state-variable band-pass, used to give the wind its whistle. */
struct WindFilter
{
    float low = 0.0f, band = 0.0f;
    void reset() noexcept { low = band = 0.0f; }

    inline float bandpass (float x, float f, float q) noexcept
    {
        low += f * band;
        const float high = x - low - q * band;
        band += f * high;
        return band;
    }
};

//==============================================================================
/** Slow random "gust" contour: picks a new target every so often and slews to it. */
struct GustGenerator
{
    float value = 0.3f, target = 0.5f, slew = 0.0f;
    int samplesLeft = 0;
    uint32_t seed = 0x1234567u;

    float rand01() noexcept
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        return (float) (seed >> 8) * (1.0f / 16777216.0f);
    }

    void reset() noexcept { value = 0.3f; target = 0.5f; samplesLeft = 0; }

    inline float next (double sampleRate) noexcept
    {
        if (--samplesLeft <= 0)
        {
            target = 0.15f + 0.85f * rand01();
            samplesLeft = (int) (sampleRate * (0.35 + 1.6 * rand01()));
            slew = (target - value) / (float) samplesLeft;
        }
        value += slew;
        return value;
    }
};

//==============================================================================
/** Peak-ish envelope follower with separate attack/release. */
struct EnvelopeFollower
{
    float env = 0.0f, att = 0.01f, rel = 0.001f;

    void setTimes (double sampleRate, float attackMs, float releaseMs) noexcept
    {
        att = 1.0f - std::exp (-1.0f / (float) (sampleRate * attackMs * 0.001));
        rel = 1.0f - std::exp (-1.0f / (float) (sampleRate * releaseMs * 0.001));
    }

    inline float process (float x) noexcept
    {
        const float r = std::abs (x);
        env += (r > env ? att : rel) * (r - env);
        return env;
    }
};

//==============================================================================
/** Step pattern used by step mode: wide, musical jumps rather than a ramp. */
inline float stepPatternValue (int index) noexcept
{
    static constexpr float pattern[16] { 0.05f, 0.70f, 0.35f, 0.95f, 0.20f, 0.80f, 0.50f, 1.00f,
                                         0.10f, 0.60f, 0.30f, 0.85f, 0.15f, 0.75f, 0.45f, 0.90f };
    return pattern[index & 15];
}

/** First-order all-pass coefficient for a corner frequency. */
inline float allpassCoef (float freq, float sampleRate) noexcept
{
    const float t = std::tan (juce::MathConstants<float>::pi * freq / sampleRate);
    return (t - 1.0f) / (t + 1.0f);
}
} // namespace nwp
