# lowfey manual

## The basics

- **Drag** a knob up or down to turn it. The mouse wheel works too. Hold Ctrl (Cmd on macOS) while dragging to move it slowly.
- **Double click** a knob to go back to its default value.
- **Right click** a knob to type a value, such as `40`, `-6` or `2.5k`. Enter accepts it and Escape cancels.
- **Click a drawing**, or the box next to its name, to switch the module on or off.
- **Drag a module** by its drawing, its name or any empty part to put it somewhere else.
- **Drag the bottom right corner** to change the size of the window. It is remembered in the project.
- Put the mouse over anything and the fairy explains it and says its value.

At the top are the presets, with arrows to go through them. The **die** gives random values to the six modules; it does not touch their order or the row at the bottom. The **curved arrow** undoes the last preset, die or move, and clicking it again brings the change back. To keep your own settings, use the presets of your DAW.

The fairy nods when there is sound, falls asleep when there is none and gets scared when the output goes over 0 dB.

## The modules

The audio goes from left to right, first the top row and then the bottom one. Each module works on everything that comes out of the ones before it, so the order matters. At the start, the crackle of the vinyl also goes through the clipper, the mp3 and the phone if they are on. Move the vinyl to the end and the crackle stays clean, on top of everything.

To change the order, drag a module to another place: the rest make room for it, and the sound changes when you drop it. There is a very short silence when that happens, so that it does not click. The order is saved in the project, but it cannot be automated. Presets put the modules back in their original order, which is the one used below.

### tape

| Control | What it does |
|---|---|
| type | **Reel**: bright and steady. **Cassette**: darker, with more hiss. **Dictaphone**: a tiny, unstable and noisy one. |
| wow | Slow changes of pitch. |
| flutter | Fast changes of pitch. |
| age | Less treble, more saturation, more hiss and a bump in the bass. |
| holes | Dropouts: moments in which the sound almost disappears. |

### vinyl

| Control | What it does |
|---|---|
| speed | How often scratches come back. **78 rpm** is also played through a horn: mono, and without bass or treble. |
| crackle | Small random clicks. The higher it is, the more there are and the louder they get. |
| scratch | Louder pops that repeat on every turn. |
| dust | A continuous soft hiss. |
| rumble | The low noise of the motor. |

### clip

| Control | What it does |
|---|---|
| shape | **Soft**: warm. **Tube**: uneven, with even harmonics. **Hard**: everything over the limit is cut. **Fold**: what goes over the limit comes back down, for metallic sounds. |
| drive | How hard the clipper is hit, from 0 to 36 dB. The volume is compensated. |
| low, mid, high | Below 160 Hz, around 850 Hz and above 3.8 kHz. |

The equaliser is on both sides of the clipper. When you turn a band up it goes in even louder, so it breaks up more, and then part of the boost is taken away. Turn **low** down for a tight bass that does not muddy the rest, or up for a fat one.

It works at four times the sample rate, so it does not add harsh digital frequencies. For those, use bits.

### bits

| Control | What it does |
|---|---|
| chip | **Raw**: no filters, and with few bits quiet sounds disappear. **Sampler**: filtered, and quiet sounds keep more detail. **Toy**: the steps adapt to the volume, so it always sounds loud and broken. |
| bits | From 16 down to 1. Values in between are allowed. |
| rate | The sample rate, from 48 kHz down to 200 Hz. |
| jitter | Makes the time between samples irregular, which adds a dirty noise around the sound. |
| mix | The balance with what came into the module. |

### mp3

| Control | What it does |
|---|---|
| skips | How long the piece that repeats is: **free** (random lengths) or a division of the beat. The divisions start on the grid of the project. |
| kbps | The bit rate. 128 is almost clean, 32 is watery and 8 is a cry for help. |
| swirl | Makes the codec more unstable, with moving and smeared artefacts. |
| skip | How often the player gets stuck. At 0 it never does. |
| mix | The balance with what came into the module. |

This module works in frames, so while it is on it adds about 21 ms of latency. The DAW compensates for it, but you will notice it if you are playing live. Switching it on during playback can make some DAWs pause for a moment.

### phone

| Control | What it does |
|---|---|
| model | **Landline**, **Mobile**, **Walkie**, **Megaphone** or **AM radio**. |
| tiny | Makes the speaker smaller: fewer lows and fewer highs. |
| grit | Distortion and lower quality. The mobile and the walkie-talkie also lose bits of the sound. |
| static | Noise on the line. The AM radio also picks up another station's whistle. |
| mix | The balance with what came into the module. At 100% the result is mono. |

## The bottom row

| Control | What it does |
|---|---|
| in | Volume before the modules. It also changes how much tape and clip distort. |
| lo cut, hi cut | Remove the lows and the highs of the result. At the ends of the knob they are off. |
| width | 0% is mono, 100% leaves it as it is and 200% doubles the sides. |
| mix | The balance with the original sound. |
| out | Volume of the processed sound. It does not change the original one. |
| noise when? | When crackle, hiss, rumble and static are heard. **Always**, **while playing** (only when the DAW is playing) or **with sound** (only when something comes in). |

If you play live and do not hear any noise, choose **always** or **with sound**.

With **mix** in the middle, tape wow and flutter work like a chorus, because the original does not wobble.

## Standalone program

It uses the sound card directly. Choose the input and the output in **Options > Audio Settings**. The input starts muted, to avoid feedback between the microphone and the speakers: untick **Mute audio input** in the same place to hear it. There is no project, so the tempo is always 120 and it always counts as playing.

## Technical details

- Mono, mono to stereo, and stereo.
- Latency: 34 samples, plus 1024 while mp3 is on (at 44.1 and 48 kHz; the number grows with the sample rate, but the time stays about the same).
- Every parameter can be automated, but not the order of the modules.
