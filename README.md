# timeline

A Windows VST3 and standalone time-shaping effect, with the charcoal/pastel visual language of voxline, SightLine, and humline. Original C++20/JUCE implementation; the supplied commercial plugin and its resources are not included in the build.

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

Download the Windows installer or VST3 ZIP from the [latest release](https://github.com/invot/timeline/releases/latest). Each successful push to `main` replaces that release and moves the `latest` tag to the built commit. The same packages are also saved as GitHub Actions artifacts.

The default Windows build reuses `../SightLine/.tools/JUCE-8.0.6`, its MinGW compiler, and bundled CMake. From PowerShell:

```powershell
.\build.ps1
.\build.ps1 tests
.\build.ps1 smoke
```

Outputs: `build/Timeline_artefacts/Release/VST3/timeline.vst3` (copy the whole directory into your VST3 folder) and `build/Timeline_artefacts/Release/Standalone/timeline.exe`. The smoke command also creates `docs/screenshots/timeline.png`.

For another toolchain use CMake with `-DTIMELINE_JUCE_DIR=<JUCE source directory>`. The DSP tests can build without JUCE.

## Using the curve

Horizontal position is musical phase; vertical position is delay as a fraction of one cycle. Flat lines preserve playback speed, a rise of one full cycle freezes a source position, and a rise at twice that rate reverses playback. Draw by dragging; Shift-drag makes smaller adjustments; double-click clears the curve. Smoothing rounds sharp transitions. At the default full mix and Clean curve, audio passes through unchanged.

In a playing host, cycle phase follows host PPQ and BPM. When transport is stopped, the engine free-runs. The standalone app uses Free Tempo. In MIDI retrigger mode, note-on events restart a continuously looping cycle at their sample positions. The Restart button restarts this MIDI/free-running cycle; host-synced phase follows the host. Knobs reset on double-click.

## Scope

This is a working single-band prototype, not verified TimeShaper 3 parity. It has linear curve interpolation, a 32-second history, linear sample interpolation, and short transition crossfades. Changing delay changes pitch. It does not yet implement multiband routing, cubic/free-position curve nodes, sidechain/audio triggering, one-shot mode, a waveform background, preset-file browser, or pitch-preserving time stretch. Extreme modulation can alias; smoothing reduces sharp changes but is not an anti-aliasing filter.

See `docs/investigation.md` for the installer findings and evidence boundaries.
