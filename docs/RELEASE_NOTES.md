**North Wind Phaser 1.1.0** adds presets.

### What's new
- **Presets:** a preset bar at the top of the window with previous/next arrows and a clickable preset list.
- **15 factory presets plus INIT:** Gentle Breeze, Liquid Glass, Arctic Swirl, Frozen Lake, Steel Aurora, Glacier Grind, Howling Jet, Negative Pole, Snowdrift Envelope, Frostbite Funk, Ice Steps, Crystal Sequencer, Tempo Tide, Blizzard and North Wind.
- **User presets:** SAVE stores the current settings under a name of your choice. Presets are `.nwpreset` files in `Documents/North Wind Audio/North Wind Phaser/Presets`, shared by every project. Load one and click DELETE twice to remove it.
- **Cubase preset field follows the plug-in:** the preset list is exposed as the VST3 program list, so Cubase shows the preset you picked in the plug-in, and picking one in Cubase updates the plug-in. Projects remember the loaded preset and any edits made after loading it.
- **US spelling:** "Coloured noise" is now "Colored noise" and the parameter is now named "Wind Color". Its internal ID is unchanged, so existing projects and automation still load.
- The user manual has a new Presets chapter.

### Downloads
| File | Contents |
|---|---|
| `NorthWindPhaser-Windows-VST3.zip` | VST3 + standalone app for Windows 10/11 (64-bit) |
| `NorthWindPhaser-macOS.zip` | VST3, Audio Unit and standalone app, universal (Apple Silicon + Intel), macOS 11+ |
| `NorthWindPhaser-Linux.zip` | VST3 + standalone app (x86-64) |
| `NorthWindPhaser-User-Manual.pdf` | The user manual |

**Windows / Cubase:** copy `North Wind Phaser.vst3` to `C:\Program Files\Common Files\VST3\`, replacing the old version, then rescan in *Studio › VST Plug-in Manager*.
**macOS:** these builds aren't notarized. If macOS blocks them, see the Installation section of the manual.
