# Plucked Sound VST3

Three things to pluck: a steel wire stretched along a metal plate, a tea chest with a broomstick, and a rubber band. Pull the string and let go, or play it from a keyboard, then treat it as a tape room of the 1960s might have. No recordings are used: every sound is calculated.

![The steel wire, just after a pluck](manual/images/window.jpg)

| Steel wire | Tea chest | Rubber band |
|---|---|---|
| ![A wire along a folded steel plate](manual/images/plate.jpg) | ![Twine from a tea chest to a broomstick](manual/images/chest.jpg) | ![A rubber band round two pegs](manual/images/band.jpg) |

**[The manual (PDF)](manual/Plucked%20Sound%20Manual.pdf)**

An early version. The plan is `IMPLEMENTATION_PLAN.md`.

- **Pluck it:** where you hold the string is the tone, and how far you pull is the force.
- **Two ways to make notes:** one pluck copied on tape at another speed for each key, or each key plucked afresh.
- **Treatments:** ring modulator (in step with the key, or fixed), filter, tape, echo and plate. The razor blade chops notes to length in time with the song, or turns them over.
- **One string** slides between held keys, like leaning on the broomstick.
- **Eight cards** keep whole sounds in the song. **Drag as WAV** takes one pluck to a folder or a track.

The plate follows a description by Dick Mills of the Radiophonic Workshop, [published by Ray White](https://whitefiles.org/rwz/2023_dr_who_bassline.pdf).

## Code
- `dsp/` the strings and treatments, plain C++17, no JUCE · `plugin/` JUCE 9 plugin and window
- `art/` the Blender script for the window's pictures. Blender is needed only to change them: `blender -b --factory-startup -P art/bench.py -- build/art`, then `python art/pack.py build/art` (needs Pillow)
- `manual/` the manual: `python manual/build.py` makes the PDF from `manual.html` (needs Pillow, pypdf, and Chrome or Edge)
- `release/` `Make release.bat` builds, tests, packs and uploads a draft release; with `-NoUpload` it stops at the zip
- `trial/` the first sketches of the sound, in Python; `against.py` compares the engine with them. The scripts that measure need a recording that is not in git
- `tests/` engine, plugin and VST3 host tests; `trial` plays the approved sounds to WAV files

## Building
Visual Studio 2022 C++ tools with CMake. The first build downloads JUCE 9.0.7, unless `-DFETCHCONTENT_SOURCE_DIR_JUCE=` names a copy.

    cmake -S . -B build/full -G "Visual Studio 17 2022" -A x64
    cmake --build build/full --config Release --parallel
    sh tests/check.sh

The last needs pluginval in `tools/pluginval`, which is not in git. The plugin and a program that runs alone are in `build/full/PluckedSound_artefacts/Release`.

## Licence
GNU AGPL, version 3: see `LICENSE` and `NOTICE`. An independent project, not made or endorsed by the BBC.
