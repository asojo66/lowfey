# lowfey

A lo-fi effect that makes your music sound worse, on purpose. Wobbly tapes, dirty records, blown speakers, crushed bits, terrible mp3s and phone calls, all drawn by hand with a mouse.

It runs as a VST3 (Windows, macOS and Linux), an Audio Unit (macOS) and a standalone program.

![The lowfey window: six modules with drawings, a row of knobs and a tired fairy with headphones](docs/screenshot.png)

Downloads are on the [releases page](https://github.com/asojo66/lowfey/releases).

## What it does

The audio goes through six modules. Each one has its own switch, and you can **drag them to change their order**, which changes everything: a scratched record heard through a phone is not the same as a phone call pressed on a record.

| Module | What it does |
|---|---|
| **tape** | Wow, flutter, saturation, hiss and dropouts, on a reel, a cassette or a dictaphone. |
| **vinyl** | Crackle, dust, rumble, and scratches that come back on every turn at 33, 45 or 78 rpm. |
| **clip** | Four kinds of clipping with an equaliser around them, so you choose which part of the sound breaks up. The volume stays the same. |
| **bits** | Fewer bits and a lower sample rate, raw, like an old sampler, or like a toy. |
| **mp3** | An imitation of a codec with a very low bit rate, and a player that gets stuck, in time with the song if you want. |
| **phone** | Landline, mobile, walkie-talkie, megaphone or AM radio, with static on the line. |

After them there is a low cut, a high cut, stereo width and the mix with the original. There are 18 presets, a die that randomises everything, and an undo button for when the die goes too far.

Not sure what something does? Put the mouse over it and the fairy will tell you. Everything is explained in the [manual](docs/manual.md).

## Installing

Unzip the download for your system and copy the plugin to its folder:

- Windows: `Lowfey.vst3` to `C:\Program Files\Common Files\VST3`
- macOS: `Lowfey.vst3` to `~/Library/Audio/Plug-Ins/VST3`, and `Lowfey.component` to `~/Library/Audio/Plug-Ins/Components`
- Linux: `Lowfey.vst3` to `~/.vst3`

It needs 64-bit Windows, macOS 12 or later (Intel and Apple Silicon), or a 64-bit Intel or AMD Linux at least as new as Ubuntu 22.04.

The macOS version is not signed with an Apple certificate. If macOS blocks it, run this in Terminal after copying it:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Lowfey.vst3 ~/Library/Audio/Plug-Ins/Components/Lowfey.component
```

## Building

You need Git, CMake 3.22 or later, and Visual Studio 2022 (Windows), Xcode (macOS) or GCC (Linux). JUCE is downloaded automatically.

On Linux you need a compiler with C++20 (GCC 11 or later) and some libraries. On Ubuntu and Debian:

```
sudo apt install g++ git cmake libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxi-dev libxinerama-dev libxrandr-dev libxrender-dev
```

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --parallel 4
```

The results are in `build/Lowfey_artefacts/Release`.

### Publishing a version

GitHub Actions (`.github/workflows/build.yml`) builds and tests every push on Windows, macOS and Linux, and checks the plugins with [pluginval](https://github.com/Tracktion/pluginval) and Apple's `auval`. To publish a version:

1. Change the number in the `project(Lowfey VERSION ...)` line of `CMakeLists.txt`, add it to `CHANGELOG.md` and push.
2. Create a tag with that same number and push it:

```
git tag v1.0.0
git push origin v1.0.0
```

If everything passes on the three systems, a release appears with a zip for each one. A tag such as `v1.1.0-beta1` is published as a pre-release. The installation text is in `.github/release-notes.md`.

## Code

- `src/dsp`: the sound engine, which does not depend on JUCE. There is a file for each module, and `Engine.h` joins them.
- `src/Parameters`: the list of parameters, with what the fairy says about each one. Their ids are saved in projects, so they must not change.
- `src/Presets`: the presets and the die.
- `src/PluginProcessor`: connects the engine to the DAW and saves the state.
- `src/ui/Canvas`: a tiny paint program, with brushes without soft edges and a hand that shakes.
- `src/ui/Handwriting`: the alphabet, stroke by stroke. No font is used.
- `src/ui/Doodles`: the drawings.
- `src/ui/Controls`, `src/ui/PluginEditor`: the window.
- `tests`: tests for the engine and for the whole plugin.

There are no image files: everything is drawn by the code while the plugin runs. To take the screenshot again:

```
build/Release/PluginTests --screenshot docs/screenshot.png 1.5 0.5 clip_on=1 mp3_on=1
```

On macOS and Linux the program is `build/PluginTests`. The numbers are the zoom and the volume that the fairy hears.

## Use of AI

lowfey was made with generative AI. The idea, the name, the features and the artistic direction come from the author. The source code, the tests, the build workflow, the presets and this documentation were written by Claude, Anthropic's AI model, using Claude Code.

- The drawings do not come from an image generator. They are lines and shapes in `src/ui/Doodles.cpp` and `src/ui/Handwriting.cpp`, which were also written by Claude. No human drew them with a mouse, although they pretend otherwise.
- The noises are synthesised by the plugin while it plays. There are no recordings or samples, and nothing comes from an audio model.
- The plugin itself contains no AI. It does not connect to the internet, and it does not send your audio or any other data anywhere.

## Licence

lowfey is distributed under the [GNU AGPLv3](LICENSE), one of the licences of [JUCE](https://juce.com) 9, which it is built with.

VST is a registered trademark of Steinberg Media Technologies GmbH.
