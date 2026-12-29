# Kompakt — VYN Optical Compressor

A VST3 / AU compressor plugin built with JUCE and CMake, styled after
hardware "Bakelite knob" rack units. Feed-forward compressor with
peak/RMS detection, soft/hard knee, sidechain high-pass filter, subtle
analogue-style saturation, parallel (dry/wet) mix, six factory presets,
and a live pixelated spectrum/metering display.

Company: **VYN** · Bundle ID `com.vyn.kompakt` · Manufacturer code `VYN_`

## Project layout

```
CMakeLists.txt
Source/
  PluginProcessor.h/.cpp   — AudioProcessor, parameters, preset loading
  PluginEditor.h/.cpp      — faceplate layout and drawing
  LookAndFeel.h/.cpp       — Bakelite rotary knob drawing
  Controls.h/.cpp          — RotaryKnob, SelectorSwitch, ToggleSwitch,
                              PowerSwitch, JewelLamp components
  PixelVisualizer.h/.cpp   — low-res pixel spectrum / meter display
  Presets.h/.cpp           — factory preset table
  ParamIDs.h               — shared parameter ID strings
  DSP/CompressorDSP.h/.cpp — the actual compressor DSP
```

CMake fetches JUCE itself (tag `7.0.12`) via `FetchContent`, so you do
not need to install JUCE separately — only a C++ toolchain and, on
Linux, the usual GUI/audio development headers.

## Building on Windows (Visual Studio)

1. Install Visual Studio 2022 with the "Desktop development with C++"
   workload, and CMake (bundled with VS, or from cmake.org).
2. Open a "Developer Command Prompt for VS 2022" in the project folder
   and run:

   ```bash
   cmake -B build -G "Visual Studio 17 2022" -A x64
   cmake --build build --config Release --target Kompakt_VST3
   ```

   The first configure step downloads JUCE, which needs internet
   access.
3. The built plugin is copied automatically to your system VST3 folder
   (`C:\Program Files\Common Files\VST3\Kompakt.vst3`) because
   `COPY_PLUGIN_AFTER_BUILD` is enabled. You can also find it directly
   at:

   ```
   build\Kompakt_artefacts\Release\VST3\Kompakt.vst3
   ```

   Open `build\Kompakt.sln` in Visual Studio if you prefer to build
   from the IDE instead of the command line (useful for debugging).

## Building on macOS (Xcode)

1. Install Xcode and its command line tools (`xcode-select --install`).
2. From the project folder:

   ```bash
   cmake -B build -G Xcode
   cmake --build build --config Release --target Kompakt_VST3
   cmake --build build --config Release --target Kompakt_AU
   ```

   Or open `build/Kompakt.xcodeproj` in Xcode and build the
   `Kompakt_VST3` / `Kompakt_AU` schemes there.
3. Built plugins are copied automatically to:

   ```
   ~/Library/Audio/Plug-Ins/VST3/Kompakt.vst3
   ~/Library/Audio/Plug-Ins/Components/Kompakt.component
   ```

   (also present under `build/Kompakt_artefacts/Release/VST3` and
   `.../Release/AU`). If a host doesn't see the AU immediately, run
   `auval -a` once to force a rescan, or restart the host.

## Using it in Ableton Live

After building, restart Live (or trigger a plugin rescan in
Preferences → Plug-Ins) and look for **Kompakt** under VYN in your
VST3 plugin list. Drop it on a track as an insert effect.

## A note on the Standalone build

The CMake project also builds a `Kompakt_Standalone` target — a
self-contained app with its own audio I/O, useful for trying the UI
and processing live input without opening a DAW:

```bash
cmake --build build --config Release --target Kompakt_Standalone
```

## Parameters

| Control | Range | Notes |
|---|---|---|
| Threshold | −60 … 0 dB | |
| Makeup | −12 … +24 dB | |
| Attack | 0.1 … 100 ms | |
| Release | 10 … 1500 ms | |
| Ratio | 2:1, 4:1, 8:1, 12:1, 20:1 | stepped |
| Detector | Peak / RMS | stepped |
| Knee | soft … hard | continuous knee width, 0–24 dB |
| Sidechain HPF | Off, 60, 100, 150 Hz | stepped, detector path only |
| Mix | 0 … 100 % | dry/wet, for parallel compression |
| Saturation | on/off | gentle tube/transformer-style toggle |
| Bypass | on/off | chrome toggle switch |
| Power | on/off | pointer switch; also dims the jewel lamp |

All parameters are exposed through `AudioProcessorValueTreeState`, so
they are automatable and saved with your session/presets.

## Factory presets

Vocals, Drums, Bass, Mix Bus, Parallel Smash, Snare — selectable with
the `<` / `>` arrows either side of the preset name in the bottom
strip.

## Visualizer

Click the small screen under the plugin name to cycle between:

1. **Spectrum** — 24-band log-frequency pixel bars with falling peak
   holds.
2. **Meters** — input level / output level / gain reduction as three
   blocks of pixels, gain reduction falling from the top in red.
