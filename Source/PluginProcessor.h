#pragma once

#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "PhaserDSP.h"
#include "Presets.h"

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

    //==========================================================================
    // Presets. The host's program list (Cubase's preset field) and the preset
    // bar in the editor are the same list, so selecting in either one updates both.
    //   0 .. numFactoryPresets-1           factory presets (INIT first)
    //   numFactoryPresets .. +userSlots    user presets, alphabetical, then empty slots
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    /** Number of presets that actually exist (factory + user, no empty slots). */
    int getNumPresets() const;
    bool isFactoryPreset (int index) const noexcept { return index >= 0 && index < nwp::numFactoryPresets; }
    bool isUserPreset (int index) const noexcept    { return index >= nwp::numFactoryPresets && index < getNumPresets(); }

    /** Loads a preset from the editor and tells the host, so its preset field follows. */
    void selectPreset (int index);
    /** Saves the current settings as a user preset (overwrites one with the same name). */
    bool saveUserPreset (const juce::String& name);
    /** Deletes a user preset file. The current settings are kept. */
    bool deleteUserPreset (int index);
    /** Re-reads the user preset folder. */
    void rescanUserPresets();

    /** Index of the loaded preset, or -1 when the settings don't come from one. */
    int getCurrentPresetIndex() const noexcept { return currentProgram; }
    /** Name shown in the preset bar: the loaded preset (or "Custom" if none). */
    juce::String getCurrentPresetName() const { return currentPresetName; }
    /** True once any parameter differs from the loaded preset. Cheap enough to poll. */
    bool isPresetModified() const;
    /** Bumped whenever the preset list or the selection changes (polled by the editor). */
    int getPresetListVersion() const noexcept { return presetListVersion; }

    static juce::File getUserPresetFolder();
    static void setUserPresetFolderOverride (const juce::File& folder);   // tests only
    static constexpr const char* presetExtension = ".nwpreset";

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    UiTelemetry telemetry;

private:
    void loadPresetValues (int index);
    void applyValues (const std::vector<float>& normalised);
    std::vector<float> valuesForPreset (int index) const;
    std::vector<float> currentValues() const;
    int indexForName (const juce::String& name) const;
    void notifyHostProgramChanged();

    juce::Array<juce::File> userPresets;      // sorted by name
    int userSlots = 0;                         // fixed per instance (the host's list size can't change)
    int currentProgram = 0;                    // -1 = settings that match no preset
    juce::String currentPresetName { "INIT" };
    std::vector<float> loadedValues;           // normalised values of the loaded preset
    int presetListVersion = 0;

    struct ChannelState
    {
        nwp::AllpassChain chain;
        nwp::ColoredNoise noise;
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
    std::atomic<float>* pNoiseColor {}; std::atomic<float>* pNoiseLevel {}; std::atomic<float>* pNoiseGust {};
    std::atomic<float>* pNoiseFollow {}; std::atomic<float>* pNoisePre {}; std::atomic<float>* pOutput {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthWindPhaserProcessor)
};
