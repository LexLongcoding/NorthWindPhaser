// Offline test harness: DSP stability across all modes, noise levels,
// editor open/close stress (teardown safety) and a UI snapshot.
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static void setParam (NorthWindPhaserProcessor& p, const char* id, float plainValue)
{
    auto* param = p.apvts.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

static void fillInput (juce::AudioBuffer<float>& b, double sr, int64_t& pos)
{
    for (int i = 0; i < b.getNumSamples(); ++i, ++pos)
    {
        const double t = (double) pos / sr;
        // gated saw chord: tests envelope mode and stability with loud input
        const float gate = std::fmod (t, 0.5) < 0.3 ? 1.0f : 0.0f;
        float s = 0.0f;
        for (double f : { 110.0, 164.8, 220.0 })
            s += (float) (2.0 * std::fmod (t * f, 1.0) - 1.0) * 0.25f;
        b.setSample (0, i, s * gate);
        b.setSample (1, i, s * gate * 0.9f);
    }
}

static bool dspTests()
{
    bool ok = true;
    const double sr = 48000.0;
    const int block = 512;

    // ---- noise color calibration (wind only, post, gust 0) ----
    for (int color = 0; color < 3; ++color)
    {
        NorthWindPhaserProcessor p;
        p.prepareToPlay (sr, block);
        setParam (p, nwp::ID::noiseColor, (float) color);
        setParam (p, nwp::ID::noiseLevel, 1.0f);
        setParam (p, nwp::ID::noiseGust, 0.0f);
        setParam (p, nwp::ID::noisePre, 0.0f);
        setParam (p, nwp::ID::mix, 0.0f);
        juce::AudioBuffer<float> buf (2, block);
        juce::MidiBuffer midi;
        double sum = 0; int64_t count = 0;
        for (int b = 0; b < 400; ++b)
        {
            buf.clear();
            p.processBlock (buf, midi);
            if (b > 40)
                for (int i = 0; i < block; ++i) { const float v = buf.getSample (0, i); sum += v * v; ++count; }
        }
        std::printf ("noise color %d  RMS %.1f dBFS\n", color, 10.0 * std::log10 (sum / (double) count));
    }

    // ---- every mode at extremes ----
    for (int mode = 0; mode < nwp::numModes; ++mode)
        for (float intensity : { 0.0f, 1.0f })
            for (float fb : { -1.0f, 0.0f, 1.0f })
            {
                NorthWindPhaserProcessor p;
                p.prepareToPlay (sr, block);
                setParam (p, nwp::ID::mode, (float) mode);
                setParam (p, nwp::ID::density, 2.0f);
                setParam (p, nwp::ID::intensity, intensity);
                setParam (p, nwp::ID::feedback, fb);
                setParam (p, nwp::ID::depth, 1.0f);
                setParam (p, nwp::ID::rate, 3.0f);
                setParam (p, nwp::ID::noiseLevel, 0.6f);
                setParam (p, nwp::ID::noiseGust, 1.0f);

                juce::AudioBuffer<float> buf (2, block);
                juce::MidiBuffer midi;
                int64_t pos = 0;
                float peak = 0.0f; double sum = 0; int64_t n = 0;
                bool finite = true;
                for (int b = 0; b < (int) (sr * 6 / block); ++b)
                {
                    fillInput (buf, sr, pos);
                    p.processBlock (buf, midi);
                    for (int ch = 0; ch < 2; ++ch)
                        for (int i = 0; i < block; ++i)
                        {
                            const float v = buf.getSample (ch, i);
                            if (! std::isfinite (v)) finite = false;
                            peak = juce::jmax (peak, std::abs (v));
                            sum += v * v; ++n;
                        }
                }
                const bool pass = finite && peak < 4.0f;
                ok &= pass;
                std::printf ("%-9s I=%.0f fb=%+.0f  peak %5.2f  rms %6.1f dB  %s\n",
                             nwp::modeNames()[mode].toRawUTF8(), intensity, fb, peak,
                             10.0 * std::log10 (sum / (double) n + 1e-20), pass ? "ok" : "FAIL");
            }

    // ---- state round trip ----
    {
        NorthWindPhaserProcessor a, b;
        setParam (a, nwp::ID::mode, 6.0f);
        setParam (a, nwp::ID::steps, 13.0f);
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool pass = (int) b.apvts.getRawParameterValue (nwp::ID::mode)->load() == 6
                       && (int) b.apvts.getRawParameterValue (nwp::ID::steps)->load() == 13;
        std::printf ("state round trip: %s\n", pass ? "ok" : "FAIL");
        ok &= pass;
    }
    return ok;
}

static float plain (NorthWindPhaserProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }

static bool presetTests()
{
    bool ok = true;
    auto check = [&ok] (bool cond, const char* what) { std::printf ("preset: %-58s %s\n", what, cond ? "ok" : "FAIL"); ok &= cond; };

    auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("nwp-preset-test");
    folder.deleteRecursively();
    NorthWindPhaserProcessor::setUserPresetFolderOverride (folder);

    {
        NorthWindPhaserProcessor p;
        check (p.getNumPresets() == 16 && p.getNumPrograms() == 32, "16 factory presets, 16 spare user slots");
        check (p.getProgramName (0) == "INIT" && p.getCurrentProgram() == 0, "INIT is program 0 and selected");
        check (! p.isPresetModified(), "fresh instance is not modified");

        // every factory preset loads, is unmodified afterwards, and plays cleanly
        bool allClean = true;
        juce::StringArray names;
        for (int i = 0; i < nwp::numFactoryPresets; ++i)
        {
            NorthWindPhaserProcessor q;
            q.prepareToPlay (48000.0, 512);
            q.setCurrentProgram (i);
            names.addIfNotAlreadyThere (q.getProgramName (i));
            allClean &= q.getCurrentProgram() == i && ! q.isPresetModified() && q.getCurrentPresetName() == q.getProgramName (i);
            juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi; int64_t pos = 0; float peak = 0.0f;
            for (int b = 0; b < 200; ++b)
            {
                fillInput (buf, 48000.0, pos);
                q.processBlock (buf, midi);
                for (int ch = 0; ch < 2; ++ch)
                    for (int s = 0; s < 512; ++s)
                    {
                        const float v = buf.getSample (ch, s);
                        if (! std::isfinite (v)) allClean = false;
                        peak = juce::jmax (peak, std::abs (v));
                    }
            }
            std::printf ("  %2d %-20s peak %.2f\n", i, q.getProgramName (i).toRawUTF8(), peak);
            allClean &= peak < 4.0f;
        }
        check (allClean && names.size() == 16, "factory presets load, unique names, stable audio");

        p.setCurrentProgram (14);   // Blizzard via the host
        check (p.getCurrentPresetName() == "Blizzard" && (int) plain (p, nwp::ID::noiseColor) == 2, "host program change loads Blizzard");
        p.selectPreset (0);
        check (p.getCurrentProgram() == 0 && std::abs (plain (p, nwp::ID::mix) - 0.5f) < 1e-4f, "UI selects INIT and host index follows");

        setParam (p, nwp::ID::mode, 6.0f);
        setParam (p, nwp::ID::steps, 11.0f);
        check (p.isPresetModified(), "tweaking a knob marks the preset modified");

        check (p.saveUserPreset ("My Steps"), "save user preset");
        check (folder.getChildFile ("My Steps.nwpreset").existsAsFile(), "preset file written");
        check (p.getNumPresets() == 17 && p.getCurrentProgram() == 16 && p.getProgramName (16) == "My Steps"
               && ! p.isPresetModified(), "saved preset is selected in the program list");

        p.selectPreset (0);
        p.selectPreset (16);
        check ((int) plain (p, nwp::ID::mode) == 6 && (int) plain (p, nwp::ID::steps) == 11, "user preset reloads its values");

        setParam (p, nwp::ID::steps, 5.0f);
        juce::MemoryBlock mb;
        p.getStateInformation (mb);
        NorthWindPhaserProcessor r;
        r.setStateInformation (mb.getData(), (int) mb.getSize());
        check (r.getCurrentPresetName() == "My Steps" && r.getCurrentProgram() == 16 && r.isPresetModified()
               && (int) plain (r, nwp::ID::steps) == 5, "project reload keeps preset name, index and edits");

        check (p.saveUserPreset ("Alpha"), "save second preset");
        check (p.getProgramName (16) == "Alpha" && p.getProgramName (17) == "My Steps" && p.getCurrentProgram() == 16,
               "user list stays alphabetical, selection follows");
        check (p.deleteUserPreset (17) && p.getNumPresets() == 17 && p.getCurrentPresetName() == "Alpha"
               && p.getCurrentProgram() == 16, "delete another preset keeps selection");
        check (p.deleteUserPreset (16) && p.getNumPresets() == 16 && p.getCurrentPresetIndex() == -1, "delete current preset");
        p.setCurrentProgram (20);
        check (p.getCurrentPresetIndex() == -1, "empty host slot is ignored");
    }
    folder.deleteRecursively();
    return ok;
}

static bool editorTests (const juce::File& snapshotFile)
{
    auto& mm = *juce::MessageManager::getInstance();
    NorthWindPhaserProcessor proc;
    proc.prepareToPlay (48000.0, 512);

    // Open/close the editor many times while audio runs, as a DAW does when
    // the user toggles the window or closes the project.
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    for (int i = 0; i < 25; ++i)
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditorIfNeeded());
        ed->setVisible (true);
        mm.runDispatchLoopUntil (40);
        proc.editorBeingDeleted (ed.get());
        ed.reset();
        mm.runDispatchLoopUntil (5);   // flush anything queued after deletion
    }
    std::printf ("editor open/close x25: ok (%.0f ms)\n", juce::Time::getMillisecondCounterHiRes() - t0);

    // Snapshot with some motion and wind.
    setParam (proc, nwp::ID::mode, 1.0f);
    setParam (proc, nwp::ID::intensity, 0.8f);
    setParam (proc, nwp::ID::noiseLevel, 0.55f);
    setParam (proc, nwp::ID::rate, 0.8f);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditorIfNeeded());
    ed->setVisible (true);

    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    int64_t pos = 0;
    for (int i = 0; i < 60; ++i)
    {
        fillInput (buf, 48000.0, pos);
        proc.processBlock (buf, midi);
        mm.runDispatchLoopUntil (33);
    }

    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    snapshotFile.deleteFile();
    juce::FileOutputStream os (snapshotFile);
    juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("snapshot written: %s\n", snapshotFile.getFullPathName().toRawUTF8());

    // Storm: dense mode, full intensity, strong wind -> tree should lean hard
    setParam (proc, nwp::ID::mode, 3.0f);
    setParam (proc, nwp::ID::intensity, 1.0f);
    setParam (proc, nwp::ID::noiseLevel, 1.0f);
    setParam (proc, nwp::ID::rate, 5.0f);
    for (int i = 0; i < 60; ++i)
    {
        fillInput (buf, 48000.0, pos);
        proc.processBlock (buf, midi);
        mm.runDispatchLoopUntil (33);
    }
    {
        auto storm = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto f = snapshotFile.getSiblingFile ("preview_storm.png");
        f.deleteFile();
        juce::FileOutputStream so (f);
        juce::PNGImageFormat().writeImageToStream (storm, so);
    }

    // Preset list open (for a visual check of the browser)
    if (auto* nwEd = dynamic_cast<NorthWindPhaserEditor*> (ed.get()))
    {
        proc.selectPreset (14);
        mm.runDispatchLoopUntil (100);
        if (auto* display = dynamic_cast<nwp::PresetDisplay*> (nwEd->findChildWithID ("presetDisplay")))
            if (display->onClick) display->onClick();
        mm.runDispatchLoopUntil (100);
        auto shot = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto f = snapshotFile.getSiblingFile ("preview_presets.png");
        f.deleteFile();
        juce::FileOutputStream po (f);
        juce::PNGImageFormat().writeImageToStream (shot, po);
    }

    const double tClose = juce::Time::getMillisecondCounterHiRes();
    proc.editorBeingDeleted (ed.get());
    ed.reset();
    std::printf ("final editor close took %.2f ms\n", juce::Time::getMillisecondCounterHiRes() - tClose);
    return true;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    bool ok = dspTests();
    ok &= presetTests();
    if (argc > 1)
        ok &= editorTests (juce::File (argv[1]));
    std::printf (ok ? "ALL TESTS PASSED\n" : "TESTS FAILED\n");
    return ok ? 0 : 1;
}
