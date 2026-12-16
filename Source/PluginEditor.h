#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "NorthWindLookAndFeel.h"

namespace nwp
{
//==============================================================================
/** Static artwork: sky, mountains, distant pines, panels and labels.
    Buffered to an image so the 30 Hz animation never re-renders it. */
class Background final : public juce::Component
{
public:
    struct Label { juce::String text; juce::Rectangle<int> area; float size; };
    Background() { setBufferedToImage (true); setInterceptsMouseClicks (false, false); setOpaque (true); }
    void setLabels (std::vector<Label> l) { labels = std::move (l); repaint(); }
    void setSections (juce::Rectangle<int> phaser, juce::Rectangle<int> wind) { phaserArea = phaser; windArea = wind; repaint(); }
    void paint (juce::Graphics&) override;
    static constexpr int sceneHeight = 210;

private:
    std::vector<Label> labels;
    juce::Rectangle<int> phaserArea, windArea;
};

//==============================================================================
/** Wind streaks / snow and the little swaying pine. Transparent overlay. */
class WindScene final : public juce::Component
{
public:
    WindScene();
    void advance (float dt, float sweep, float amount, float motion, float wind, float gust);
    void paint (juce::Graphics&) override;

private:
    struct Particle { float x, y, speed, len, alpha, phase; };
    std::vector<Particle> particles;
    juce::Random rng { 20261216 };
    float bend = 0.0f, bendVel = 0.0f, windStrength = 0.0f, time = 0.0f, flutter = 0.0f;
    juce::Rectangle<float> treeArea;

    juce::Path makeTree (float baseX, float baseY, float height, float bendAmount, juce::Path& rim, juce::Path& snowOut) const;
};

//==============================================================================
/** Pale-blue backlit LCD: mode, settings, last-touched control and live response curve. */
class LcdDisplay final : public juce::Component
{
public:
    struct State
    {
        int mode = 0, stages = 4;
        float rateHz = 0.35f, feedback = 0.0f, effFeedback = 0.0f, mix = 0.5f, cornerHz = 700.0f, sweep = 0.5f;
        float bpm = 120.0f;
        bool sync = false, hostSynced = false;
        int step = 0, numSteps = 8;
        juce::String division, focusName, focusValue, windText;
    };

    LcdDisplay() { setInterceptsMouseClicks (false, false); setOpaque (false); }
    void setState (const State& s) { state = s; repaint(); }
    void paint (juce::Graphics&) override;

private:
    State state;
};

//==============================================================================
class LedStrip final : public juce::Component
{
public:
    LedStrip() { setInterceptsMouseClicks (false, false); }
    void setLevels (const std::array<float, 6>& v);
    void paint (juce::Graphics&) override;

private:
    std::array<float, 6> levels {};
};
} // namespace nwp

//==============================================================================
class NorthWindPhaserEditor final : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit NorthWindPhaserEditor (NorthWindPhaserProcessor&);
    ~NorthWindPhaserEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    void timerCallback() override;
    void updateEnablement();
    void setupKnob (juce::Slider&, const char* paramId, bool big = false);
    void setupFader (juce::Slider&, const char* paramId);
    void setupChoiceButtons (juce::OwnedArray<juce::TextButton>&, const juce::StringArray&, int groupId,
                             const char* paramId, std::unique_ptr<juce::ParameterAttachment>&);

    NorthWindPhaserProcessor& proc;

    // Declared FIRST so it is destroyed LAST (after every component that uses it).
    nwp::NorthWindLookAndFeel lnf;

    nwp::Background background;
    nwp::WindScene  scene;
    nwp::LcdDisplay lcd;
    nwp::LedStrip   leds;

    juce::Slider intensity, rate, depth, centre, feedback, stereo;
    juce::Slider envSens, envSpeed, steps, glide;
    juce::Slider gust, follow;
    juce::Slider windLevel, mix, output;

    juce::OwnedArray<juce::TextButton> modeButtons, densityButtons, colourButtons;
    juce::TextButton syncButton { "SYNC" }, preButton { "INTO PHASER" };
    juce::TextButton divDown { "<" }, divUp { ">" };
    juce::Label divisionLabel;

    // Attachments declared LAST so they are destroyed FIRST (before their controls).
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttachment, preAttachment;
    std::unique_ptr<juce::ParameterAttachment> modeAttachment, densityAttachment, colourAttachment, divisionAttachment;

    std::vector<std::pair<juce::Slider*, juce::String>> namedSliders;
    juce::Slider* lastTouched = nullptr;
    int lastTouchedTicks = 0, peakHoldTicks = 0;
    int cachedMode = -1, cachedSync = -1;
    double lastTime = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthWindPhaserEditor)
};
