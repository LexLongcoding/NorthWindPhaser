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
/** LCD-style preset name. Click to open the preset list. */
class PresetDisplay final : public juce::Component
{
public:
    PresetDisplay() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void setText (const juce::String& name, bool modified, bool open);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (onClick && getLocalBounds().contains (e.getPosition())) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { repaint(); }
    std::function<void()> onClick;

private:
    juce::String text { "INIT" };
    bool isModified = false, isOpen = false;
};

//==============================================================================
/** In-window preset list (a child component, not a desktop pop-up, so it can
    never outlive the editor). */
class PresetBrowser final : public juce::Component,
                            private juce::ListBoxModel
{
public:
    PresetBrowser();
    ~PresetBrowser() override { list.setModel (nullptr); }

    struct Entry { juce::String text; int index; bool header; };
    void setEntries (std::vector<Entry> e, int selectedIndex);
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void (int)> onSelect;

private:
    int getNumRows() override { return (int) entries.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;

    std::vector<Entry> entries;
    int selected = -1;
    juce::ListBox list;
};

/** Transparent layer behind the preset list: a click anywhere else closes it. */
class ClickCatcher final : public juce::Component
{
public:
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    std::function<void()> onClick;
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

    // preset bar
    void updatePresetBar (bool force = false);
    void stepPreset (int delta);
    void showBrowser (bool show);
    void beginSave();
    void finishSave (bool commit);

    NorthWindPhaserProcessor& proc;

    // Declared FIRST so it is destroyed LAST (after every component that uses it).
    nwp::NorthWindLookAndFeel lnf;

    nwp::Background background;
    nwp::WindScene  scene;
    nwp::LcdDisplay lcd;
    nwp::LedStrip   leds;

    juce::Slider intensity, rate, depth, center, feedback, stereo;
    juce::Slider envSens, envSpeed, steps, glide;
    juce::Slider gust, follow;
    juce::Slider windLevel, mix, output;

    juce::OwnedArray<juce::TextButton> modeButtons, densityButtons, colorButtons;
    juce::TextButton syncButton { "SYNC" }, preButton { "INTO PHASER" };
    juce::TextButton divDown { "<" }, divUp { ">" };
    juce::Label divisionLabel;

    nwp::PresetDisplay presetDisplay;
    juce::TextButton presetPrev { "<" }, presetNext { ">" }, presetSave { "SAVE" }, presetDelete { "DELETE" };
    juce::TextEditor presetNameEditor;
    nwp::ClickCatcher browserBackdrop;
    nwp::PresetBrowser presetBrowser;
    int shownPresetVersion = -1, shownPresetIndex = -2, deleteArmTicks = 0;
    bool shownModified = false, saving = false;

    // Attachments declared LAST so they are destroyed FIRST (before their controls).
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttachment, preAttachment;
    std::unique_ptr<juce::ParameterAttachment> modeAttachment, densityAttachment, colorAttachment, divisionAttachment;

    std::vector<std::pair<juce::Slider*, juce::String>> namedSliders;
    juce::Slider* lastTouched = nullptr;
    int lastTouchedTicks = 0, peakHoldTicks = 0;
    int cachedMode = -1, cachedSync = -1;
    double lastTime = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NorthWindPhaserEditor)
};
