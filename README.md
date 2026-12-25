# Tenet

A two-oscillator wavetable synth with a built-in pattern generator, made for trance leads, plucks, basses and pads. VST3 and AU on macOS. A Fintonlabs project.

![Tenet, night theme](docs/tenet-night.png)

## What is in v0.4

| Area | What you get |
|---|---|
| Oscillators | 2 wavetable oscillators, up to 256 frames each, band-limited mipmaps, position morph |
| Unison | 1 to 8 voices per oscillator with detune, blend, width and phase scatter |
| Warp | Bend, Sync, and FM from the other oscillator |
| Extras | Sub oscillator (sine, triangle, square) and coloured noise |
| Filter | TPT state variable: LP, BP, HP at 12 and 24 dB, notch, with drive and key tracking |
| Modulation | 3 envelopes, 4 LFOs (7 shapes, tempo sync), 4 macros, 16-slot matrix |
| Voices | 16-voice poly, mono and legato with glide, sustain pedal |
| Effects | Distortion, chorus, delay (sync, ping-pong), reverb |
| Wavetables | 50 built-in tables, 9 computed and 41 sampled, grouped in the menu as Drawn, Instruments, Digital and Analogue, plus WAV import (2048 samples per frame) |
| Pattern | Arp with 7 modes and a 16-step grid: rung of the held chord, accent and tie per step. 100 named patterns, and twelve styles that write new grids on demand |
| Patches | 232 level-matched factory patches, user patches saved as files |
| UI | Every parameter as a labelled value row, wavetables as ribbon maps, Night and Day themes, resizable from 70% to 200%, and full screen |

## Build on a Mac

You need Xcode (with its command line tools) and CMake 3.22 or newer (`brew install cmake`).

```sh
cmake -B build -G Xcode
cmake --build build --config Release
```

The first configure downloads JUCE 8.0.8, so it takes a few minutes. The build copies the plugins to:

- `~/Library/Audio/Plug-Ins/VST3/Tenet.vst3`
- `~/Library/Audio/Plug-Ins/Components/Tenet.component`

A standalone app lands in `build/Tenet_artefacts/Release/Standalone/`. Rescan plugins in your DAW afterwards. If Logic does not list the AU, run `killall -9 AudioComponentRegistrar` and `auval -v aumu Ftrn Fntl`.

For a universal binary add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` to the first command.

## Tests

```sh
ctest --test-dir build -C Release --output-on-failure
```

| Test | Covers |
|---|---|
| `engine` | Pattern playback in every mode, the pattern writer, aliasing, tuning, mip boundaries, filter stability, envelope timing, voice handling, WAV import, every matrix routing |
| `patch_levels` | Every factory patch is audible, under 0 dBFS and inside a 6 dB loudness window |
| `plugin` | State save and reload is bit-identical for every patch, imported tables travel with the state, the editor builds in both themes |

The engine tests and tools have no JUCE dependency, so they also build on their own:

```sh
g++ -O2 -std=c++17 -I core tests/engine_tests.cpp -o engine_tests && ./engine_tests
g++ -O3 -std=c++17 -I core tools/bench.cpp -o bench && ./bench
```

## Layout

| Folder | Holds |
|---|---|
| `core/` | The engine. Plain C++17, header-only, no JUCE |
| `plugin/` | JUCE processor and editor |
| `tests/` | Engine and plugin tests |
| `tools/` | CPU benchmark, patch level calibration and audio tour renderer |
| `assets/` | Typeface and icons, compiled into the binary |

Every parameter is defined once in `core/Params.h`. The JUCE parameter list, the matrix destinations and the factory patches all come from that table. Factory patches live in `core/Presets.h` and `core/MorePresets.h`, patterns in `core/Patterns.h`, and the sampled waves in `core/Waves.inc` (rebuilt by `tools/build_waves.cpp`); after editing one, run `tenet_patch_levels --calibrate core/PresetLevels.inc` to re-match levels.

Tenet was called FinTrance up to v0.2. It keeps the same plugin codes, so projects made with FinTrance open in Tenet.

## The pattern generator

Switch Pattern on and hold a chord. The grid has 16 steps and eight rungs: rung 1 is the lowest held note, rung 2 the next, and past the top of the chord the rungs carry on an octave up. So one grid follows whatever chord you play.

| Control | What it does |
|---|---|
| Mode | Pattern plays the grid's rungs. Up, Down, Up-down, Played and Random walk the chord and use the grid for rhythm only. Chord plays every held note on each step |
| Rate | Step length, from 1/4 to 1/32, with triplets |
| Style and New pattern | Writes a fresh grid: Rolling, Anthem, Pluck, Offbeat, Gated, Random, Triplet, Psy bass, Stabs, Call, Climb or Euclid. Press again for the next one |
| Pattern name | Pick a named pattern, or step through them with the arrows. The sound does not change |
| Keep pattern | On (the default): a new sound plays the pattern you have running. Off: patches bring their own |
| Gate | Note length. At 100% notes overlap, which glides in the Legato voice mode |
| Swing | Delays every second step |
| Octaves | Range for the classic modes |
| Length | Steps before the grid repeats |
| Rise | Lifts the whole figure one chord tone per bar, starting again after this many bars |
| Latch | Keeps playing after you let go, until the next chord |
| acc and tie lanes | Accent a step, or hold the previous note through it |

Click a cell to place a note and click it again for a rest. With the grid focused, the arrow keys move and change the step, `a` toggles accent and `t` toggles tie. With the host transport running the steps lock to song position; stopped, the pattern starts on the first key.

## Importing wavetables

Click the folder icon next to an oscillator's table name and pick a WAV. Tenet reads mono files with 2048 samples per frame and up to 256 frames, at 16, 24 or 32 bit. A file that is not a multiple of 2048 samples is treated as one cycle. Imported tables are stored inside the plugin state and inside saved patches, so projects open on another machine without the original file.

## Known limits in v0.3

- The macOS build passes `auval` and pluginval, but it has not been played in Ableton Live or Logic yet.
- Sync and FM warp alias at extreme settings. The whole voice runs at 2x, which helps, but hard sync is not band-limited.
- A synced LFO follows the host tempo but not the song position, so it does not restart on the bar. The pattern generator does follow song position.
- Pattern steps land on a 16-sample grid, about a third of a millisecond at 48 kHz, not on the exact sample.
- Rise assumes 4/4.
- No wavetable editor, no drag and drop modulation, no MPE.

## Licences

- JUCE is used under its AGPLv3 or commercial terms. Check which applies before distributing binaries.
- Sometype Mono is under the SIL Open Font Licence (`assets/OFL-SometypeMono.txt`).
- The 22 sampled wavetables are built from [Adventure Kid Waveforms](https://github.com/KristofferKarlAxelEkstrand/AKWF-FREE) by Kristoffer Ekstrand, CC0 1.0 (public domain).
- Icons are from Remix Icon, Apache 2.0 licence.
