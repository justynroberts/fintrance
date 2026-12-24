# FinTrance

A two-oscillator wavetable synth plugin in the style of Serum, with a lean towards trance leads, plucks and pads. VST3 and AU on macOS. A Fintonlabs project.

![FinTrance, night theme](docs/fintrance-night.png)

## What is in v0.1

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
| Wavetables | 9 built-in tables, plus import of Serum-format WAVs (2048 samples per frame) |
| Patches | 33 level-matched factory patches, user patches saved as files |
| UI | Night and Day themes, resizable from 70% to 200% |

## Build on a Mac

You need Xcode (with its command line tools) and CMake 3.22 or newer (`brew install cmake`).

```sh
cmake -B build -G Xcode
cmake --build build --config Release
```

The first configure downloads JUCE 8.0.8, so it takes a few minutes. The build copies the plugins to:

- `~/Library/Audio/Plug-Ins/VST3/FinTrance.vst3`
- `~/Library/Audio/Plug-Ins/Components/FinTrance.component`

A standalone app lands in `build/FinTrance_artefacts/Release/Standalone/`. Rescan plugins in your DAW afterwards. If Logic does not list the AU, run `killall -9 AudioComponentRegistrar` and `auval -v aumu Ftrn Fntl`.

For a universal binary add `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` to the first command.

## Tests

```sh
ctest --test-dir build -C Release --output-on-failure
```

| Test | Covers |
|---|---|
| `engine` | Aliasing, tuning, mip boundaries, filter stability, envelope timing, voice handling, WAV import, every matrix routing |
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

Every parameter is defined once in `core/Params.h`. The JUCE parameter list, the matrix destinations and the factory patches all come from that table. Factory patches live in `core/Presets.h`; after editing one, run `fintrance_patch_levels --calibrate core/PresetLevels.inc` to re-match levels.

## Importing wavetables

Click the folder icon next to an oscillator's table name and pick a WAV. FinTrance reads the Serum convention: mono, 2048 samples per frame, up to 256 frames, at 16, 24 or 32 bit. A file that is not a multiple of 2048 samples is treated as one cycle. Imported tables are stored inside the plugin state and inside saved patches, so projects open on another machine without the original file.

## Known limits in v0.1

- Built and tested on Linux only so far. The macOS build is configured, and CI runs it with `auval`, but nobody has opened it in Ableton Live or Logic yet.
- Sync and FM warp alias at extreme settings. The whole voice runs at 2x, which helps, but hard sync is not band-limited.
- A synced LFO follows the host tempo but not the song position, so it does not restart on the bar.
- No wavetable editor, no drag and drop modulation, no MPE.

## Licences

- JUCE is used under its AGPLv3 or commercial terms. Check which applies before distributing binaries.
- Barlow Semi Condensed is under the SIL Open Font Licence (`assets/OFL.txt`).
- Icons are from Tabler Icons, MIT licence.
