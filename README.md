# Aetheris

A VST3 / AU / Standalone reverb plugin by **VYN**, styled as a vintage
green overdrive pedal with a chunky pixel-art spectrum screen.

Built with [JUCE](https://juce.com) (C++17) and CMake. The reverb itself is
an 8-line Feedback Delay Network (FDN) - see `Source/ReverbEngine.*`.

## Parameters

| Knob        | Range     | What it does                                             |
|-------------|-----------|-----------------------------------------------------------|
| DECAY       | 0-100%    | Reverb time / room size, mapped to roughly 0.2s-12s RT60   |
| TONE        | 0-100%    | Damping on the tail: dark (low) to bright (high)           |
| MIX         | 0-100%    | Dry/wet balance                                            |
| PRE-DELAY   | 0-200 ms  | Delay before the reverb tail starts (secondary knob)       |
| SIZE        | 0-100%    | Scales the internal delay-line lengths (secondary knob)    |
| Footswitch  | -         | Bypasses the effect (soft crossfade, no clicks)            |

All parameters are smoothed (`juce::SmoothedValue`), and the wet signal
passes through a `tanh`-based soft limiter so the reverb can never clip,
however long the decay or however high the mix.

## Project layout

```
CMakeLists.txt
JUCE/                      <- JUCE framework, as a git submodule
Source/
  PluginProcessor.h/.cpp   <- AudioProcessor, APVTS, smoothing, dry/wet mix
  PluginEditor.h/.cpp      <- the pedal GUI (painted entirely with code)
  VynLookAndFeel.h/.cpp    <- custom LookAndFeel_V4, draws the black knobs
  PixelVisualizer.h/.cpp   <- lock-free FFT spectrum screen (64x32 pixel art)
  ReverbEngine.h/.cpp      <- the FDN reverb DSP itself
```

## Getting the code (including JUCE)

JUCE is included as a git submodule, so after cloning this repository run:

```bash
git submodule update --init --recursive
```

(If you were handed this project without the submodule populated, that's
the one extra step needed before it will configure.)

## Building on Windows (Visual Studio)

Requirements: Visual Studio 2022 (with the "Desktop development with C++"
workload) and CMake 3.22+ (bundled with recent VS, or install separately).

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

The finished plugin ends up at:

- VST3: `build\Aetheris_artefacts\Release\VST3\Aetheris.vst3`
- Standalone: `build\Aetheris_artefacts\Release\Standalone\Aetheris.exe`

JUCE's CMake integration also copies the VST3 into the system plugin folder
automatically (`C:\Program Files\Common Files\VST3`) because
`COPY_PLUGIN_AFTER_BUILD TRUE` is set in `CMakeLists.txt` - just rescan
plugins in your DAW afterwards.

## Building on macOS (Xcode or command line)

Requirements: Xcode (with command line tools) and CMake 3.22+.

```bash
cmake -S . -B build -G Xcode
cmake --build build --config Release
```

(A plain Makefile/Ninja build also works if you prefer:
`cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build`.)

The finished plugins end up at:

- VST3: `build/Aetheris_artefacts/Release/VST3/Aetheris.vst3`
- AU: `build/Aetheris_artefacts/Release/AU/Aetheris.component`
- Standalone: `build/Aetheris_artefacts/Release/Standalone/Aetheris.app`

Because `COPY_PLUGIN_AFTER_BUILD TRUE` is set, JUCE also copies the VST3 to
`~/Library/Audio/Plug-Ins/VST3` and the AU to
`~/Library/Audio/Plug-Ins/Components` automatically. For the AU you may
need to run `auval -v aufx Aeth Vynn` once (or just restart your DAU/DAW)
so the system's AU cache picks it up.

## Building on Linux

Also supported (VST3 + Standalone; AU is Apple-only). Install the usual
JUCE Linux dependencies first, e.g. on Ubuntu/Debian:

```bash
sudo apt-get install libfreetype6-dev libasound2-dev libcurl4-openssl-dev \
    libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev \
    libxcomposite-dev mesa-common-dev libgl1-mesa-dev libglu1-mesa-dev \
    libgtk-3-dev libwebkit2gtk-4.1-dev
```

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

- VST3: `build/Aetheris_artefacts/Release/VST3/Aetheris.vst3`
- Standalone: `build/Aetheris_artefacts/Release/Standalone/Aetheris`

(This exact configuration was built and smoke-tested during development:
the plugin compiles cleanly, the Standalone app launches and renders its
GUI, and the reverb DSP was exercised across several sample
rates/block sizes/channel counts with no NaNs, no clipping, and no
crashes on prepare/sample-rate changes.)

## Notes

- Fixed GUI size: 420x640 logical pixels, DPI-scaled automatically by JUCE.
- State (all parameter values) is saved/restored via
  `AudioProcessorValueTreeState`, so your DAW project recalls settings.
- Mono and stereo buses are both supported; a mono input is internally
  duplicated to stereo for the FDN and summed back down on the way out.
