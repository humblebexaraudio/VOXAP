# VoxAP — vocal autopilot by Humble Bexar Audio (AU / VST3 / AUv3 for macOS, Windows and iOS)

VoxAP (the AP stands for autopilot) is an original plug-in that rides a vocal's level the way an engineer rides a fader: it pushes up quiet words and pulls back loud ones so the vocal stays at a target level. Because it moves gain smoothly in dB and doesn't touch transients the way a compressor does, it keeps the performance's natural dynamics. It can also write its moves to your DAW as automation, so you can see and edit them.

![VoxAP, Silver finish](docs/images/silver.png)

## Controls
| Control | Range | What it does |
|---|---|---|
| **Target** | −40 to 0 dB | The level you want the vocal to sit at (weighted RMS). The pink dashed line on the graph. |
| **Range Low** | −24 to 0 dB | The most the rider is allowed to turn the vocal down. |
| **Range High** | 0 to +24 dB | The most it's allowed to turn the vocal up. The allowed range is shaded on the fader and graph. |
| **Vocal Sens** | 0–100 % | How quiet a passage can be and still be ridden. Below that, the rider **holds** its position, so breaths, bleed and room noise aren't pushed up. Turn it down if gaps get louder; up if soft phrases get ignored. The **VOCAL** lamp shows when it's riding. |
| **Music Sens** | 0–100 % | Needs a sidechain from your music bus. Raises the vocal target when the music gets louder than its recent average (choruses) and lowers it in quiet parts. At 100 % the target moves as much as the music does (up to ±12 dB). |
| **Speed** | 30 ms to 1.5 s | How fast the fader moves. Fast catches single words; slow rides whole phrases. It cuts at twice the speed it boosts, so it reins in loud words quickly. |
| **Output** | −24 to +24 dB | Output trim. |
| **Lookahead** | on/off | Delays the audio by 10 ms so the fader is already moving when a loud word arrives. Adds 10 ms of latency, which the DAW compensates for. |
| **Mode** | Live, Write, Read | See below. |
| **FINISH** | 8 small round swatches, bottom left | Faceplate finish (see below). |
| **? INSTRUCTIONS** | button, bottom right | Opens the built-in quick instructions. |

It also won't chase the tail of a word as it dies away, so phrase ends don't swell up.

### Modes and automation
- **Live:** rides in real time. Nothing is sent to the DAW.
- **Write:** rides in real time and sends every move to the DAW as the **Ride** parameter. In Logic, set the track's automation to **Touch** or **Latch**, press play, and the moves are recorded. You can then edit the curve like any other automation.
- **Read:** stops detecting and plays back the Ride automation. You can drag the fader by hand (double-click returns it to 0 dB); in Touch or Latch, that's recorded too.

Typical workflow: Write a pass, switch to Read, put the track back to **Read** automation, then fix the odd word by editing the curve.

## The panel
The window is the VoxAP faceplate: a brushed-metal plate, drawn live in code (no image files), with **Humble Bexar Audio** at the top. On it are:
- four slotted screws, bevelled edges and engraved lettering
- machined silver knobs with a knurled edge and a spun-metal face (the light stays fixed as they turn, as on real hardware), each with a printed scale, a thin coloured arc showing its setting, and an amber readout
- dark anodised LIVE / WRITE / READ buttons with indicator lamps, and lamps in chrome bezels for Lookahead, VOCAL and SIDECHAIN
- a recessed **graph** of the last 10 s: grey fill is the input, the pink dashes are the target, teal is the output, and the amber lane below shows the fader moves. Darker stretches are where the rider was holding (no vocal).
- a recessed **rider fader** showing where the fader is right now, with the allowed range shaded. The cap's stripe is amber in Live, red in Write and blue in Read.

### Faceplate finishes
Choose a finish with the eight small round **FINISH** swatches at the **bottom left of the faceplate**: the selected swatch has an amber ring and its name is shown beside the row. Right-clicking the faceplate or clicking the VOXAP logo gives the same choices. "Humble Bexar Audio" is on every finish. Six are brushed metal; the two **Polished Enamel** finishes are smooth gloss paint with a clear-coat sheen and soft reflections, and no brushed grain.

| Finish | Surface | Lettering | Knob caps |
|---|---|---|---|
| **Silver** (default) | Brushed aluminium | Black | Aluminium |
| **Gunmetal Blue** | Brushed dark blued steel | White | Blued steel |
| **Burnt Orange** | Brushed burnt-orange metal | White | Bronze |
| **Vintage** | Brushed champagne brass with darker worn edges and a light patina | Dark brown | Brass |
| **Glacier Blue** | Brushed pale icy-blue metal | Navy | Frosted aluminium |
| **Pecan** | Brushed warm pecan-brown metal | Cream | Copper |
| **Polished Enamel Cream** | Smooth glossy cream enamel (not brushed) | Dark brown | Chrome |
| **Polished Enamel Black** | Smooth glossy black enamel (not brushed) | Cream | Chrome |

| Silver | Gunmetal Blue |
|---|---|
| ![](docs/images/silver.png) | ![](docs/images/gunmetal-blue.png) |
| **Burnt Orange** | **Vintage** |
| ![](docs/images/burnt-orange.png) | ![](docs/images/vintage.png) |
| **Glacier Blue** | **Pecan** |
| ![](docs/images/glacier-blue.png) | ![](docs/images/pecan.png) |
| **Polished Enamel Cream** | **Polished Enamel Black** |
| ![](docs/images/enamel-cream.png) | ![](docs/images/enamel-black.png) |

The finish only changes the look. It's saved with your session (as a number; new finishes are only ever added at the end, so old sessions keep theirs), and the last finish you pick becomes the default for new instances. That default is stored in `~/Library/Application Support/Humble Bexar Audio/VoxAP.settings` (on Windows, `%APPDATA%\Humble Bexar Audio\VoxAP.settings`).

- **Knobs:** drag up or down. Double-click resets to the default. Click the number to type a value.
- **Resizing:** drag the corner. The panel scales from half to double size (980 × 620 at 100 %) and keeps its proportions.
- **Changing the look:** the colours of each finish (plate, lettering, knob caps, and whether it's enamel) are in `vp::finishFor()` in `PluginEditor.cpp`. The brushed texture comes from `vp::makeBrushedMetal()`, the gloss from `makeEnamel()`, and the control positions are in `Content::resized()`.

## User guide
`docs/VoxAP User Guide.pdf` is the guide for people using the plug-in. It covers how VoxAP works, every control, the modes and automation workflow, the finishes, installing on macOS, Windows and iOS, loading it in each DAW, setting up the sidechain, starting settings, troubleshooting and uninstalling. Both installers include it:
- **macOS:** `/Applications/Humble Bexar Audio/VoxAP User Guide.pdf`
- **Windows:** `C:\Program Files\Humble Bexar Audio\VoxAP\`, plus a Start menu shortcut

To change it, edit `docs/make_user_guide.py` and run `python3 docs/make_user_guide.py` (needs `pip install reportlab pillow`). Its screenshots are in `docs/images`.

The plug-in also has quick instructions built in (**? INSTRUCTIONS** on the faceplate). The installers show setup notes too: welcome, readme and conclusion pages on macOS, and before/after pages on Windows.

![Built-in instructions](docs/images/instructions.png)

## Setting up the sidechain (Music Sens)
**Logic:** in the plug-in window header, choose your music bus (or an aux carrying the backing track) from the **Side Chain** menu.
**Ableton / Reaper / Cubase / Studio One:** route the music bus to VoxAP's sidechain input in the usual way for your DAW.
Without a sidechain, Music Sens does nothing; the status row says **NO SIDECHAIN**.

## Build (macOS)
Requirements: Xcode (with its command-line tools), CMake 3.22 or newer (`brew install cmake`), and internet access the first time, because JUCE 8 is downloaded automatically.

```bash
cd VoxAP
cmake -B build -G Xcode
cmake --build build --config Release
```

The build copies the plug-in here automatically:
- `~/Library/Audio/Plug-Ins/Components/VoxAP.component` (AU, used by Logic)
- `~/Library/Audio/Plug-Ins/VST3/VoxAP.vst3` (Ableton, Cubase, Reaper, Studio One, FL Studio, Bitwig…)
- The standalone app is in `build/VoxAP_artefacts/Release/Standalone/`

The binary is universal (Apple Silicon and Intel) and runs on **macOS 10.13 High Sierra or later** (High Sierra, Mojave, Catalina, Big Sur, Monterey, Ventura, Sonoma, Sequoia, Tahoe and newer). That's the oldest macOS current Xcode (14 and later) can build for. With Xcode 13 or older you can go back to 10.11 El Capitan, the oldest JUCE 8 supports, by adding `-DVOXAP_MACOS_MIN=10.11` to the first cmake command. Apple Silicon Macs always run macOS 11 or later, so the Apple Silicon half of the binary targets 11.0 automatically.

**Windows:** the same CMake project builds a VST3 and a standalone app with Visual Studio 2022 (`cmake -B build` then `cmake --build build --config Release`). AU is skipped automatically. To pick formats yourself, pass `-DVOXAP_FORMATS="VST3;Standalone"`.

### Validate and load in Logic
```bash
auval -v aufx Vxap Hmbx
```
1. Restart Logic. If it doesn't show up, go to **Logic Pro → Settings → Plug-in Manager**, select it and click **Reset & Rescan Selection**.
2. On any channel strip, open **Audio FX → Audio Units → Humble Bexar Audio → VoxAP**.

## Building for iPhone and iPad (AUv3)
Requirements: a Mac with Xcode, and an Apple account signed in to Xcode (**Xcode › Settings › Accounts**). A free account works for your own devices; TestFlight and the App Store need a paid Apple Developer Program membership. It runs on **iOS / iPadOS 12 or later**.

```bash
cd VoxAP
cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS
open build-ios/VoxAP.xcodeproj
```

1. In Xcode, select the **VoxAP_Standalone** target, then under **Signing & Capabilities** choose your team. Do the same for **VoxAP_AUv3**. If Xcode says the bundle ID is taken, add a suffix to `BUNDLE_ID` in `CMakeLists.txt` and run the cmake command again.
2. Plug in your iPhone or iPad, pick it as the run destination, choose the **VoxAP_Standalone** scheme and press **Run**.
3. Open VoxAP once on the device. Then add it as an effect in GarageBand, Logic Pro for iPad, AUM, Cubasis or any AUv3 host (**Audio Units › Humble Bexar Audio › VoxAP**).

Or from the command line: `TEAM_ID=ABCDE12345 ./installer/ios/build_ios.sh` makes a development `.ipa` for your devices. Add `METHOD=app-store` to make one for TestFlight or the App Store.

Apps installed with a free account expire after 7 days. For longer, or to share with others, archive it (**Product › Archive**) and upload to TestFlight or the App Store with a paid account. iOS has no installer files like the Mac and Windows ones; apps reach other people only through TestFlight or the App Store.

The GitHub build compiles the iOS version too (unsigned) to check that it builds.

## Starting points
- **Lead vocal, pop:** Target −18, Range −6 / +6, Vocal Sens 50, Speed 40–50, Lookahead on.
- **Spoken word / podcast:** Target −20, Range −9 / +9, Vocal Sens 40, Speed 60–70 (slower moves sound more natural on speech).
- **Live vocal with lots of bleed:** Vocal Sens 25–35 so the band in the mic isn't ridden up; narrow Range to ±4.
- **Sit the vocal in a dynamic mix:** sidechain the music bus, Music Sens 40–60.
- **Before a compressor:** let VoxAP even out phrase-to-phrase level first, so the compressor only has to shape the peaks.

## Tests
The DSP core (`Source/VoxAPDSP.h`) is plain C++ with its own tests: convergence to target, range limits, holding through silence, sensitivity, speed timing, exact lookahead latency, music following, Read-mode playback, output trim, and stability at extreme settings and sample rates.

```bash
cmake -B build-tests -DVOXAP_TESTS_ONLY=ON
cmake --build build-tests
./build-tests/voxap_tests
```

## Making an installer to share
After a Release build, run `./installer/macos/make_installer.sh`. It creates `dist/VoxAP-1.1.0-macOS.pkg`, which installs the AU and VST3 for all users, plus the user guide in `/Applications/Humble Bexar Audio`. **Customize** in the installer lets people pick which of the three to install. It runs on macOS 10.13 or later.

The script is written for the bash 3.2 that comes with every Mac (no arrays, so no "unbound variable" errors), and it adds the `BundleIsRelocatable` setting when newer macOS versions leave it out.

- **Unsigned** (free): works, but macOS blocks it the first time. The other person has to Control-click it and choose Open, or go to **System Settings → Privacy & Security** and click **Open Anyway**.
- **Signed and notarized** (needs a paid Apple Developer account): opens with no warnings. Create "Developer ID Application" and "Developer ID Installer" certificates, run `xcrun notarytool store-credentials voxap-notary` once, then set `APP_CERT`, `INST_CERT` and `NOTARY_PROFILE` (see the top of the script) before running it.

**Windows:** after a Release build, run `iscc installer\windows\VoxAP.iss` ([Inno Setup 6](https://jrsoftware.org/isinfo.php)). It creates `dist\VoxAP-1.1.0-Windows-Setup.exe`, which installs the VST3, the standalone app, the user guide and Start menu shortcuts, and adds an uninstaller.

## Building installers on GitHub (no Mac or PC needed)
Push this folder to a GitHub repository. The workflow in `.github/workflows/build.yml` runs on every push. It runs the DSP tests, publishes the user guide, then builds:
- **VoxAP-1.1.0-macOS.pkg** for macOS (AU + VST3, universal, macOS 10.13+, checked with auval), on GitHub's Mac machines
- **VoxAP-1.1.0-Windows-Setup.exe** for Windows (VST3 + standalone, made with Inno Setup from `installer/windows/VoxAP.iss`)
- the iOS AUv3 and app, unsigned, to check that it compiles

Both installers include the user guide.

When the run finishes, download them from the run's **Artifacts** section on the **Actions** tab. To run it by hand, open **Actions → Build installers → Run workflow**.

The Mac installer is unsigned unless you add your Apple Developer ID certificates and notarization login as repository secrets. The top of the workflow lists the secret names. The Windows installer is unsigned, so Windows SmartScreen will warn the first time: click **More info → Run anyway**.

## Customizing
The company is **Humble Bexar Audio** (manufacturer code `Hmbx`) and the plug-in code is `Vxap`; both are set in `CMakeLists.txt`. Keep these codes the same in every future version, or hosts treat it as a different plug-in and old sessions lose their settings. To distribute to other Macs without warnings, sign and notarize it (see above).

Sound tuning lives in `Source/VoxAPDSP.h`:
- `speedToSeconds()`: the Speed knob's range
- `kDetectorSeconds`, `kFastDetSeconds`: how the level is measured
- the gate line `6.0f + 0.36f * vocalSens`: how far below target Vocal Sens reaches (6 to 42 dB)
- `kPhraseEndDropDb`: how quickly it stops boosting a dying word
- `kMusicFastSeconds`, `kMusicSlowSeconds`, `kMusicMaxOffsetDb`: the music follower
- `Biquad` setup in `prepare()`: the detector weighting (120 Hz high-pass, +4 dB shelf at 1.5 kHz)

## Source layout
| File | Purpose |
|---|---|
| `Source/VoxAPDSP.h` | Rider core: detector, gate, fader, music follower, lookahead (no JUCE dependency) |
| `Source/PluginProcessor.*` | Parameters, sidechain bus, latency, automation writing, finish setting, state save/restore |
| `Source/PluginEditor.*` | The faceplate: brushed metal, four finishes, silver knobs, lamps, screws, graph, rider fader, built-in instructions |
| `docs/make_user_guide.py` | Builds `docs/VoxAP User Guide.pdf` |
| `docs/images/` | Faceplate screenshots used by the guide and this README |
| `installer/macos/` | `make_installer.sh`, `distribution.xml` and the installer's pages |
| `installer/windows/` | Inno Setup script and the installer's pages |
| `installer/ios/` | `build_ios.sh` and `ExportOptions.plist` |
| `tests/core_test.cpp` | DSP tests |

## A note on naming
"Vocal Rider" is a Waves product. VoxAP is an independent design that does the same kind of job. It doesn't use their name, artwork or code and isn't affiliated with them. Keep it that way if you release it publicly.
