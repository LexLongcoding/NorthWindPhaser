#pragma once

#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "PhaserDSP.h"

/** Values the audio thread publishes for the UI. Lock-free, read by a 30 Hz timer. */
struct UiTelemetry
{
    std::atomic<float> sweep     { 0.5f };  // current sweep position 0..1 (left)
    std::atomic<float> cornerHz  { 700.0f };// current all-pass corner frequency (left)
    std::atomic<float> amount    { 0.0f };  // effective modulation amount 0..1
    std::atomic<float> motion    { 0.0f };  // how "windy" the effect is (rate * amount)
    std::atomic<float> envelope  { 0.0f };  // input envelope 0..1
    std::atomic<float> windLevel { 0.0f };  // noise RMS-ish 0..1
    std::atomic<float> gust      { 0.0f };  // gust contour 0..1
    std::atomic<float> outPeak   { 0.0f };
    std::atomic<float> effRateHz { 0.35f };
    std::atomic<float> effFeedback { 0.0f };
    std::atomic<float> bpm       { 120.0f };
    std::atomic<int>   step      { 0 };
    std::atomic<int>   stages    { 4 };
    std::atomic<bool>  hostSynced { false };
};

class NorthWindPhaserProcessor final : public juce::AudioProcessor
{
public:
    NorthWindPhaserProcessor();
    ~NorthWindPhaserProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "North Wind Phaser"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    UiTelemetry telemetry;

private:
    struct ChannelState
    {
        nwp::AllpassChain chain;
        nwp::ColouredNoise noise;
        nwp::WindFilter windFilter;
        float lastWet = 0.0f;
        float stepSmoothed = 0.5f;
    };

    void resetState();
    float sweepToFrequency (float sweep, float centre, float depthOctaves) const noexcept;

    std::array<ChannelState, 2> channels;
    nwp::GustGenerator gust;
    nwp::EnvelopeFollower envFollower, noiseFollower;

    double sr = 44100.0;
    double lfoPhase = 0.0;
    int lastMode = -1, lastStages = -1;
    bool firstBlock = true;

    juce::SmoothedValue<float> mixSm, outSm, noiseSm, fbSm, centreSm, depthSm;

    // Cached raw parameter pointers (no string lookups on the audio thread)
    std::atomic<float>* pMode {}; std::atomic<float>* pDensity {}; std::atomic<float>* pIntensity {};
    std::atomic<float>* pRate {}; std::atomic<float>* pSync {}; std::atomic<float>* pDivision {};
    std::atomic<float>* pDepth {}; std::atomic<float>* pCentre {}; std::atomic<float>* pFeedback {};
    std::atomic<float>* pStereo {}; std::atomic<float>* pMix {}; std::atomic<float>* pEnvSens {};
    std::atomic<float>* pEnvSpeed {}; std::atomic<float>* pSteps {}; std::atomic<float>* pGlide {};
    std::atomic<float>* pNoiseColour {}; std::atomic<float>* pNoiseLevel {}; std::atomic<float>* pNoiseGust {};
    std::atomic<float>* pNoiseFollow {}; std::atomic<float>* pNoisePre {}; std::atomic<float>* pOutput {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthWindPhaserProcessor)
};
