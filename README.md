# timeline

A time-shaping effect for Windows and macOS in VST3 and standalone formats, with Audio Unit available on macOS. It uses the charcoal/pastel visual language of voxline, SightLine, and humline. Original C++20/JUCE implementation; the supplied commercial plugin and its resources are not included in the build.

Draw a 17-point delay curve, choose a cycle from 1/16 note to four bars, and adjust depth, wet/dry mix, smoothing, and output. Six starting patterns: Clean, Repeat, Freeze, Reverse, Tape stop, Half shift. MIDI notes can restart the cycle. Curve points and controls support host automation and session recall.

## Screenshots

![timeline standalone editor showing the time curve, starting points, cycle selector, and depth/mix/smooth/output/free tempo controls](docs/screenshots/timeline.png)

The standalone editor with a rising time curve.

| Clean | Freeze | Reverse | Tape stop |
|:---:|:---:|:---:|:---:|
| ![Clean starting pattern: a flat curve across the cycle](docs/screenshots/timeline-clean.png) | ![Freeze starting pattern: a single rise across the cycle](docs/screenshots/timeline-freeze.png) | ![Reverse starting pattern: a two-cycle sawtooth](docs/screenshots/timeline-reverse.png) | ![Tape stop starting pattern: a slow rise easing to a stop](docs/screenshots/timeline-tape-stop.png) |
| Flat line: playback passes through | Full-cycle rise: the source position is held | Two steep rises: playback reverses | Easing rise: playback slows into the stop |

`.\build.ps1 smoke` regenerates this image and the gallery at `docs/screenshots/`.

## Build

Download the Windows installer, VST3 ZIP, or macOS ZIP from the [latest release](https://github.com/invot/timeline/releases/latest). Each successful push to `main` replaces that release and moves the `latest` tag to the built commit. The same packages are also saved as GitHub Actions artifacts.

For a standalone checkout, install JUCE 8.0.6 into the repo's ignored `.tools` directory.

```sh
git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git .tools/JUCE-8.0.6
```

Both scripts also accept a JUCE source path through `TIMELINE_JUCE_DIR` and can reuse `../SightLine/.tools/JUCE-8.0.6`. The `tests` target can build without JUCE.

### Windows

The script uses the sibling SightLine MinGW toolchain when available. For a standalone checkout, install CMake 3.22 or later and Visual Studio with the Desktop development with C++ workload. Pass `-Toolchain MSVC` to select Visual Studio explicitly or `-JuceDir` to override the JUCE source path.

```powershell
.\build.ps1
.\build.ps1 tests
.\build.ps1 smoke
```

The VST3 bundle and standalone executable are under `build/windows-msvc/Timeline_artefacts/Release/` or `build/windows-mingw/Timeline_artefacts/Release/`. The smoke command regenerates the screenshots.

### macOS

Download `timeline-macOS.zip` for macOS 11 or later on Apple Silicon or Intel.
It contains the VST3, Audio Unit, and standalone app. The bundles are ad-hoc
signed. [Latest release](https://github.com/invot/timeline/releases/latest)

- For Logic Pro and GarageBand, copy the complete `timeline.component` to
  `~/Library/Audio/Plug-Ins/Components/`, then reopen the host. To validate the
  installed Audio Unit in Terminal, run `auval -v aumf Tmln Cdbx`.
- For VST3 hosts, copy `timeline.vst3` to `~/Library/Audio/Plug-Ins/VST3/` and rescan.
- To run the standalone app, open `timeline.app` or copy it to `/Applications`.

To build locally, install the Xcode Command Line Tools (`xcode-select --install`),
CMake 3.22 or later, and JUCE 8.0.6. Set `TIMELINE_JUCE_DIR` to an existing JUCE
checkout or use `.tools/JUCE-8.0.6`.

```sh
bash build-macos.sh build       # build and package all three formats
bash build-macos.sh tests       # run the headless checks; JUCE is optional
bash build-macos.sh smoke       # run the editor checks and render screenshots
bash build-macos.sh clean build # remove the macOS build tree before building
```

The bundles are under `build/macos/Timeline_artefacts/Release/` in `VST3/`, `AU/`,
and `Standalone/`. The script copies the Audio Unit to `dist/timeline.component`
and writes `dist/timeline-macOS.zip`. Set `TIMELINE_MACOS_ARCHITECTURES=arm64` or
`x86_64` for a single-architecture build. Set `JOBS` or pass a job count as the
second argument to control build parallelism. `MACOSX_DEPLOYMENT_TARGET` defaults
to `11.0`.

## Using the curve

Horizontal position is musical phase; vertical position is delay as a fraction of one cycle. Flat lines preserve playback speed, a rise of one full cycle freezes a source position, and a rise at twice that rate reverses playback. Draw by dragging; Shift-drag makes smaller adjustments; double-click clears the curve. Smoothing rounds sharp transitions. At the default full mix and Clean curve, audio passes through unchanged.

In a playing host, cycle phase follows host PPQ and BPM. When transport is stopped, the engine free-runs. The standalone app uses Free Tempo. In MIDI retrigger mode, note-on events restart a continuously looping cycle at their sample positions. The Restart button restarts this MIDI/free-running cycle; host-synced phase follows the host. Knobs reset on double-click.

## Scope

This is a working single-band prototype, not verified TimeShaper 3 parity. It has linear curve interpolation, a 32-second history, linear sample interpolation, and short transition crossfades. Changing delay changes pitch. It does not yet implement multiband routing, cubic/free-position curve nodes, sidechain/audio triggering, one-shot mode, a waveform background, preset-file browser, or pitch-preserving time stretch. Extreme modulation can alias; smoothing reduces sharp changes but is not an anti-aliasing filter.

See `docs/investigation.md` for the installer findings and evidence boundaries.
