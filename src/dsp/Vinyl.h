#pragma once

#include "Common.h"
#include "Settings.h"

namespace lowfey
{
    /** Adds the noises of a record. Scratches come back on every turn, as they do on a real one. */
    class Vinyl
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            for (std::size_t i = 0; i < ticks.size(); ++i) ticks[i].bandPass (sr, 1700.0 * std::pow (1.9, (double) i), 1.1);
            thump.bandPass (sr, 190.0, 1.4);
            rumbleFilter.lowPass (sr, 42.0, 1.6);
            hornLow.highPass (sr, 230.0, 0.9);
            hornHigh.lowPass (sr, 4600.0, 1.1);
            for (auto& s : scratches) s = newScratch();
            reset();
        }

        void reset()
        {
            for (auto& t : ticks) t.reset();
            for (auto* f : { &thump, &rumbleFilter, &hornLow, &hornHigh }) f->reset();
            dustState = {};
        }

        /** A turn of the record, from 0 to 1. */
        double getAngle() const     { return angle; }

        void process (float* l, float* r, int n, const Settings::Vinyl& s, float noiseGain)
        {
            const auto turnsPerSample = rpm[(std::size_t) s.speed] / 60.0 / sr;
            const auto old = s.speed == rpm78;
            const auto crackleChance = (0.5f + 55.0f * s.crackle * s.crackle) * (old ? 1.8f : 1.0f) / (float) sr;
            const auto crackleGain = s.crackle > 0.0f ? 0.5f + 1.6f * s.crackle : 0.0f;
            const auto scratchGain = s.scratches * 4.5f;
            const auto scratchCount = (int) std::ceil (s.scratches * (float) scratches.size());
            const auto dustGain = 0.055f * s.dust * s.dust * (old ? 1.7f : 1.0f);
            const auto rumbleGain = 2.6f * s.rumble * s.rumble;
            const auto dustSmoothing = smoothing (1.0 / (2.0 * pi * 5200.0), sr);

            for (int i = 0; i < n; ++i)
            {
                std::array<std::array<float, 2>, 3> tick {};
                float thumpLeft = 0.0f, thumpRight = 0.0f;

                if (rng.unit() < crackleChance)
                {
                    // Most are tiny and a few are large.
                    const auto size = std::pow (rng.unit(), 5.0f) + 0.05f;
                    const auto pan = rng.unit();
                    auto& t = tick[(std::size_t) rng.below (3)];
                    t[0] += crackleGain * size * pan * sign();
                    t[1] += crackleGain * size * (1.0f - pan) * sign();
                }

                const auto previous = angle;
                angle += turnsPerSample;

                for (int k = 0; k < scratchCount; ++k)
                {
                    auto& scratch = scratches[(std::size_t) k];

                    if (previous < scratch.angle && angle >= scratch.angle)
                    {
                        const auto g = scratchGain * scratch.size * rng.range (0.7f, 1.0f);
                        thumpLeft += g * 3.0f * scratch.pan;
                        thumpRight += g * 3.0f * (1.0f - scratch.pan);
                        tick[1][0] += g * 0.4f * scratch.pan;
                        tick[1][1] += g * 0.4f * (1.0f - scratch.pan);
                        if (rng.unit() < 0.04f) scratch = newScratch();     // The needle moves on to another part.
                    }
                }

                if (angle >= 1.0) angle -= 1.0;

                const auto turning = 0.8f + 0.2f * (float) std::sin (2.0 * pi * angle);
                const auto rumble = rumbleGain * turning * rumbleFilter.process (0, rng.bipolar());

                float* const channels[] = { l, r };

                for (int ch = 0; ch < 2; ++ch)
                {
                    const auto c = (std::size_t) ch;
                    auto noise = thump.process (ch, ch == 0 ? thumpLeft : thumpRight) + rumble;
                    for (std::size_t k = 0; k < ticks.size(); ++k) noise += ticks[k].process (ch, tick[k][c]);

                    dustState[c] += (rng.bipolar() - dustState[c]) * dustSmoothing;
                    noise += dustState[c] * dustGain * turning;

                    channels[ch][i] += noise * noiseGain;
                }

                if (old)    // Shellac: one channel, heard through a horn.
                    l[i] = r[i] = 1.3f * hornHigh.process (0, hornLow.process (0, 0.5f * (l[i] + r[i])));
            }
        }

    private:
        struct Scratch { double angle; float size, pan; };

        float sign()            { return rng.next() & 0x100 ? 1.0f : -1.0f; }
        Scratch newScratch()    { return { rng.unit(), rng.range (0.25f, 1.0f), rng.range (0.2f, 0.8f) }; }

        static constexpr std::array<double, 3> rpm { 100.0 / 3.0, 45.0, 78.0 };

        double sr = 48000.0, angle = 0.0;
        Rng rng { 0x33d7 };
        std::array<Biquad, 3> ticks;
        Biquad thump, rumbleFilter, hornLow, hornHigh;
        std::array<Scratch, 6> scratches {};
        std::array<float, 2> dustState {};
    };
}
