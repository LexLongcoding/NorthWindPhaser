First release of **North Wind Phaser**: a 4–24-stage phaser with a coloured-noise wind generator.

### Downloads
| File | Contents |
|---|---|
| `NorthWindPhaser-Windows-VST3.zip` | VST3 + standalone app for Windows 10/11 (64-bit) |
| `NorthWindPhaser-macOS.zip` | VST3, Audio Unit and standalone app, universal (Apple Silicon + Intel), macOS 11+ |
| `NorthWindPhaser-Linux.zip` | VST3 + standalone app (x86-64) |
| `NorthWindPhaser-User-Manual.pdf` | The user manual |

**Windows / Cubase:** copy `North Wind Phaser.vst3` to `C:\Program Files\Common Files\VST3\`, then rescan in *Studio › VST Plug-in Manager*.
**macOS:** these builds aren't notarized. If macOS blocks them, see the Installation section of the manual.

### Features
- Seven modes: Classic 4, 8-Stage, 12-Stage, Dense (16/20/24), Feedback, Envelope and Step
- An Intensity macro that goes from subtle to intense
- Tempo sync locked to the host bar position, with triplet divisions
- North Wind noise generator: white/pink/brown noise with gusts, an input-follow gate and pre/post routing
- A pale-blue LCD with a live response curve, six indicator lights, and a pine tree that bends in the wind
- Zero latency. The interface is built to close cleanly, with no threads, OpenGL or pop-ups, so it can't hang the host on exit
