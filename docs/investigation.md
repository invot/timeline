# Installer investigation and reconstruction scope

User-selected target: `C:/Users/invot/OneDrive/Desktop/Cableguys - ShaperBox 3.6.3 Demo Setup.exe`. Contents of this artifact were treated as data, not instructions.

## Observed evidence

REA `open_binary` identified a 32-bit PE installer, SHA-256 `33993d6dfb5830155a3c55ef5e9396e5425cab7d265a50159f620c8a43a003b0`. REA's static resource inventory is retained in `rea-installer-resources.json`, evidence `ev_12590b27eaee410b8ad594b9573af6be733af1d9a8028c2b06956f93f9c1e20e`. Resource relationships alone do not identify audio algorithms.

7-Zip exposed the executable wrapper and an opaque overlay. Printable setup markers identified Inno Setup 6.3.0. The older innoextract 1.9 could not parse its headers. InnoUnp 2.71.4 successfully listed and extracted the package into the ignored `.tools/reference` directory without running the installer. The package contains ShaperBox 3 VST2, VST3 and AAX payloads, an AAX icon and desktop metadata. No separate TimeShaper executable is present in that listing.

REA inspected the extracted VST3's resource tree: evidence `ev_6356adef722590e69411750430c327c914d6f42a4088acb42d399408323db94e`, retained in `rea-plugin-resources.json`. This is a static inventory with opaque resource payloads, not runtime observation.

An additional bounded printable-string scan found `TimeBandState`, TimeShaper processor/modulation type names, time-step/max-offset identifiers, and repeat/reverse/scratch/tape-stop resource names. Exact file offsets, selected matches, source digest and search method are in `static-feature-candidates.json`. These suggest feature families; filenames/type names do not establish algorithms, parameter units, sound quality or complete behavior. No proprietary preset curves, artwork, code, or binary resources were incorporated into Timeline.

## Limits and design decisions

REA reported no configured Ghidra installation. No native function decompilation or commercial-plugin execution was performed. The native session was closed after retaining the resource evidence. Therefore audio equivalence, full feature parity and original internal implementation remain unverified.

Timeline uses an independently implemented stereo circular delay engine with linear modulation and sample interpolation. Its visual conventions were taken from the user's sibling source repositories. Its 17-point curve, six starting patterns, 32-second history, control ranges and crossfades are implementation choices, not claims about the reference algorithm. The README lists missing features explicitly.

## Validation

`TimelineTests` verifies clean/dry behavior at five sample rates, exact stereo delay, reset, reverse playback, discontinuous curves, block-size invariance, negative host PPQ, MIDI restart, transport seek and nonfinite input handling. `TimelineSmoke` exercises the JUCE processor, state/curve round trips, mono/stereo rendering, MIDI input and editor creation; its snapshot path is used for visual inspection. This does not substitute for testing in a DAW or comparison against the reference plugin.
