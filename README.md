# North Wind Phaser

A 4–24-stage phaser VST3 with a colored-noise "wind" generator. The UI shows a mountain horizon, a pine tree that bends in the wind, silver knobs and faders, and a pale-blue LCD.

![North Wind Phaser](docs/images/ui.png)

## Download

Get the latest build from **[Releases](https://github.com/LexLongcoding/NorthWindPhaser/releases/latest)**: Windows (VST3 + standalone), macOS (VST3 + AU + standalone, universal) and Linux.
The **[User Manual (PDF)](docs/NorthWindPhaser-User-Manual.pdf)** covers installation, every control and sound recipes.

Builds and releases are made by GitHub Actions (`.github/workflows/build.yml`). To publish a new release, bump the number in `VERSION`, update `docs/RELEASE_NOTES.md` and push to `main`. The workflow tags the commit and attaches the builds.

## Building on Windows (for Cubase)

Requirements: **Visual Studio 2022** (with the "Desktop development with C++" workload), **CMake 3.22+**, and **Git**.

```bat
cd NorthWindPhaser
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target NorthWindPhaser_VST3
```

CMake downloads JUCE 8.0.9 automatically. If you already have JUCE, add `-DJUCE_DIR=C:/path/to/JUCE`.

The plugin is written to:

```
build\NorthWindPhaser_artefacts\Release\VST3\North Wind Phaser.vst3
```

Copy that `.vst3` folder to `C:\Program Files\Common Files\VST3\`, then in Cubase open **Studio > VST Plug-in Manager** and click **Rescan**. You'll find it under *Modulation* as **North Wind Phaser**.

A standalone app (`--target NorthWindPhaser_Standalone`) is also available for quick testing outside the DAW.

macOS: `cmake -B build -G Xcode` builds VST3, AU and Standalone.

## Controls

| Section | Control | What it does |
|---|---|---|
| Mode | CLASSIC 4 / 8-STAGE / 12-STAGE | Gentle and liquid → pronounced sweep → deep swirl |
| | DENSE (16 / 20 / 24) | Stages are spread across the spectrum, which gives a dense, metallic sound |
| | FEEDBACK | 6 stages with strong, saturated feedback: resonant and aggressive |
| | ENVELOPE | The sweep follows the input level (Env Sens / Env Speed) |
| | STEP | Sample-and-hold sequence (Steps / Glide), can be tempo-synced |
| Main | INTENSITY | Macro from subtle to intense: scales depth and feedback together |
| | RATE / SYNC / DIVISION | LFO speed, either free-running or locked to the host tempo and position. In Step mode the division sets the length of each step |
| | DEPTH, CENTER | Sweep range (up to ±3 octaves) around the center frequency |
| | FEEDBACK | Bipolar. Positive and negative values give different notch patterns |
| | STEREO | Phase offset of the right channel's LFO (0–180°) |
| Wind | WHITE / PINK / BROWN | Noise color (level-matched) |
| | GUST | Random gusts that change the volume and sweep a resonant "whistle" filter |
| | FOLLOW | The wind only blows while you play (it follows the input envelope) |
| | ROUTING | INTO PHASER = the noise is phased with the signal; POST MIX = clean wind added after the phaser |
| Faders | WIND / MIX / OUTPUT | Wind level, dry/wet mix (50% gives the deepest notches), output gain |

## Presets

The preset bar at the top right holds the preset name, `<` / `>` arrows, **SAVE** and **DELETE**. Click the name to open the preset list. A `*` after the name means a control has changed since the preset was loaded.

* **15 factory presets + INIT:** Gentle Breeze, Liquid Glass, Arctic Swirl, Frozen Lake, Steel Aurora, Glacier Grind, Howling Jet, Negative Pole, Snowdrift Envelope, Frostbite Funk, Ice Steps, Crystal Sequencer, Tempo Tide, Blizzard and North Wind.
* **User presets:** click SAVE, type a name, press Enter. They are stored as `.nwpreset` files in `Documents/North Wind Audio/North Wind Phaser/Presets` and are shared by every project. Load a user preset and click DELETE twice to remove it.
* **Cubase:** the preset list is also the plug-in's VST3 program list, so Cubase's preset field always shows the preset selected in the plug-in, and choosing one in Cubase updates the plug-in. The project stores the loaded preset with any later edits. The list has 16 spare user slots (shown as *(empty)*) because Cubase reads the list length when the plug-in loads.

Double-click any control to reset it to its default. The LCD shows the mode, the rate, the feedback, a live frequency-response curve, and the value of whichever control you're touching.

LEDs: LFO, ENV, STEP, SYNC (bright when locked to a playing host), WIND, PEAK (output ≥ 0 dBFS).

## Clean shutdown (no Cubase freeze on exit)

The editor is built to avoid the usual reasons a plugin UI hangs or crashes a host when it closes:

* **No OpenGL context.** This is the most common cause of Cubase hangs on close with JUCE plugins.
* **No background threads, locks, `callAsync`, or modal loops.** The audio thread only writes `std::atomic` values, and the UI reads them.
* **One `juce::Timer` (30 Hz).** It is the first thing stopped in the editor's destructor.
* **Teardown order is fixed.** The destructor stops the timer, releases every parameter attachment explicitly, then detaches the LookAndFeel. The LookAndFeel is declared first among the members, so it is destroyed last.
* **No popup menus, tooltip windows, or value bubbles.** These are desktop-level windows that can outlive the editor. Choices use buttons and a stepper, and the preset list is a child component inside the plug-in window.
* **No parameter listeners in the editor.** Enable/disable state is polled from the parameter atomics, so nothing needs unregistering.
* **No static `Font`/`Typeface`/`Image` objects.** Statics like these can be destroyed after JUCE shuts down when the DLL unloads.
* **Light repainting.** The static artwork is cached (`setBufferedToImage`), and only the small animated regions repaint.

The test harness opens and closes the editor 25 times while audio is processing. The final close takes about 0.1 ms.

## Tests

```bash
cmake -B build -DNWP_BUILD_TESTS=ON
cmake --build build --target NorthWindPhaserTests
./build/NorthWindPhaserTests_artefacts/Release/NorthWindPhaserTests preview.png
```

The harness runs every mode at intensity 0 and 1 and feedback −100/0/+100 with loud input and full wind. It checks that the output stays finite and bounded, that the noise colors are level-matched, and that state saves and restores correctly. It loads and plays every factory preset and checks saving, reloading, deleting and host program changes for user presets. It also stress-tests the editor's open/close cycle and writes UI snapshots.

## License

North Wind Phaser is free software under the **GNU Affero General Public License v3.0 or later** (see [`LICENSE`](LICENSE)).
It is built with [JUCE](https://juce.com), used under the AGPLv3. See [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md)
for JUCE and the other components it uses.
