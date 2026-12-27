#pragma once

#include "Common.h"
#include "Settings.h"

namespace lowfey
{
    /** Fewer bits and fewer samples per second. */
    class Bits
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            reset();
        }

        void reset()
        {
            for (auto* f : { &before, &after, &afterAgain }) f->reset();
            held = {};
            phase = 1.0;
            envelope = 0.0f;
        }

        void process (float* l, float* r, int n, const Settings::Bits& s)
        {
            const auto levels = std::exp2 (s.bits - 1.0f);
            const auto everySample = s.rate >= sr;
            const auto step = s.rate / sr;
            const auto release = smoothing (0.15, sr);

            if (s.type == samplerBits)
            {
                before.lowPass (sr, 0.42 * s.rate, 0.8);
                after.lowPass (sr, 0.42 * s.rate, 0.6);
                afterAgain.lowPass (sr, 0.42 * s.rate, 1.3);
            }

            for (int i = 0; i < n; ++i)
            {
                float in[] = { l[i], r[i] };

                if (s.type == samplerBits)
                    for (int ch = 0; ch < 2; ++ch) in[ch] = before.process (ch, in[ch]);

                const auto peak = std::max (std::abs (in[0]), std::abs (in[1]));
                envelope = peak > envelope ? peak : envelope + (peak - envelope) * release;

                phase += step;

                if (everySample || phase >= 1.0)
                {
                    phase = everySample ? 0.0 : phase - std::floor (phase);
                    phase -= s.jitter * rng.unit() * 0.9;       // The next sample comes late.

                    for (int ch = 0; ch < 2; ++ch)
                        held[(std::size_t) ch] = reduce (in[ch], levels, s.type);
                }

                float out[] = { held[0], held[1] };

                if (s.type == samplerBits)
                    for (int ch = 0; ch < 2; ++ch) out[ch] = afterAgain.process (ch, after.process (ch, out[ch]));

                l[i] = out[0];
                r[i] = out[1];
            }
        }

    private:
        float reduce (float x, float levels, int type) const
        {
            if (type == samplerBits)
                return expand (quantise (compress (x), levels));

            if (type == toyBits)        // The steps grow and shrink with the sound, so even one bit is never silent.
                return envelope > 1.0e-5f ? envelope * quantise (x / envelope, levels) : 0.0f;

            return quantise (std::clamp (x, -1.0f, 1.0f), levels);
        }

        double sr = 48000.0, phase = 1.0;
        Rng rng { 0xb175 };
        Biquad before, after, afterAgain;
        std::array<float, 2> held {};
        float envelope = 0.0f;
    };
}
