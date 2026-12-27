#pragma once

#include <array>

namespace lowfey
{
    enum Module { tapeModule, vinylModule, clipModule, bitsModule, mp3Module, phoneModule, moduleCount };

    /** The modules in the order in which the audio goes through them. Each one has to be there exactly once. */
    using Order = std::array<int, moduleCount>;
    constexpr Order defaultOrder { tapeModule, vinylModule, clipModule, bitsModule, mp3Module, phoneModule };

    /** Everything the engine needs to know. */
    struct Settings
    {
        // Amounts go from 0 to 1 unless a unit is given.
        struct Tape  { bool on = false; int type = 1;  float wow = 0.0f, flutter = 0.0f, age = 0.0f, dropouts = 0.0f; } tape;
        struct Vinyl { bool on = false; int speed = 0; float crackle = 0.0f, scratches = 0.0f, dust = 0.0f, rumble = 0.0f; } vinyl;
        struct Clip  { bool on = false; int shape = 0; float drive = 0.0f, low = 0.0f, mid = 0.0f, high = 0.0f; } clip;           // dB
        struct Bits  { bool on = false; int type = 0;  float bits = 16.0f, rate = 48000.0f, jitter = 0.0f, mix = 1.0f; } bits;    // rate in Hz
        struct Mp3   { bool on = false; int grid = 0;  float kbps = 128.0f, swirl = 0.0f, skip = 0.0f, mix = 1.0f; } mp3;
        struct Phone { bool on = false; int model = 0; float tiny = 0.0f, grit = 0.0f, noise = 0.0f, mix = 1.0f; } phone;

        float input = 0.0f, output = 0.0f;              // dB
        float lowCut = 20.0f, highCut = 20000.0f;       // Hz. The ends of the range switch the filters off.
        float width = 1.0f, mix = 1.0f;                 // width: 0 is mono, 1 leaves it as it is, 2 doubles the sides
        int noiseMode = 0;                              // see NoiseMode
        bool bypass = false;
        Order order = defaultOrder;
    };

    enum TapeType   { reel, cassette, dictaphone };
    enum VinylSpeed { rpm33, rpm45, rpm78 };
    enum ClipShape  { softClip, tubeClip, hardClip, foldClip };
    enum BitsType   { rawBits, samplerBits, toyBits };
    enum PhoneModel { landline, mobile, walkie, megaphone, amRadio };
    enum NoiseMode  { noiseAlways, noiseWhilePlaying, noiseWithSound };

    struct Transport
    {
        bool playing = true;
        double bpm = 120.0;
        double ppq = 0.0;       // position in quarter notes at the start of the block
        bool hasPosition = false;
    };
}
