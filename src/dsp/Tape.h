#pragma once

#include "Common.h"
#include "Settings.h"

namespace lowfey
{
    /** Wow, flutter, saturation, loss of treble and dropouts. When it is off it only delays the audio by "latency". */
    class Tape
    {
    public:
        static constexpr int latency = 2;

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            for (auto& h : history) h.prepare ((int) (sr * 0.05) + maxChunk);
            reset();
        }

        void reset()
        {
            for (auto& h : history) h.clear();
            for (auto* f : { &lowPass, &highPass, &bump }) f->reset();
            dull = {};
            wowDepth.snap (0.0f);
            flutterDepth.snap (0.0f);
            dropoutLeft = 0;
            dropout = dropoutTarget = 0.0f;
        }

        void process (float* l, float* r, int n, const Settings::Tape& s, const Switch& sw, float noiseGain)
        {
            const auto& t = types[(std::size_t) s.type];

            // Depths are the largest change of speed, turned into milliseconds of delay. They move slowly: a
            // sudden change of delay would be heard as a jump of pitch.
            const auto slow = smoothing (0.15, sr, n);
            const auto speedChange = [] (float amount, float most) { return amount * amount * most; };
            const auto wowTarget = sw.value * speedChange (s.wow, 0.03f) * t.wobble / (float) (2.0 * pi * wowHz) * (float) sr;
            const auto flutterTarget = sw.value * speedChange (s.flutter, 0.014f) * t.wobble / (float) (2.0 * pi * flutterHz) * (float) sr;
            wowDepth.to (lerp (wowDepth.value, wowTarget, slow), n);
            flutterDepth.to (lerp (flutterDepth.value, flutterTarget, slow), n);

            lowPass.lowPass (sr, t.lowPass * std::pow (2.0, -2.2 * s.age), 0.65);
            highPass.highPass (sr, t.highPass);
            bump.bell (sr, 85.0, 0.9, 3.5 * s.age);

            const auto drive = 1.0f + 3.0f * s.age;
            const auto hiss = t.hiss * s.age * noiseGain;
            const auto dullness = smoothing (1.0 / (2.0 * pi * 900.0), sr);
            const auto dropoutSpeed = smoothing (0.006, sr);

            if (dropoutLeft > 0)
            {
                dropoutLeft -= n;
                if (dropoutLeft <= 0) dropoutTarget = 0.0f;
            }
            else if (rng.unit() < 3.0f * s.dropouts * (float) n / (float) sr)
            {
                dropoutLeft = (int) (rng.range (0.03f, 0.28f) * (float) sr);
                dropoutTarget = clamp01 (rng.range (0.35f, 1.0f) * (0.4f + s.dropouts));
            }

            for (int i = 0; i < n; ++i)
            {
                history[0].push (l[i]);
                history[1].push (r[i]);

                const auto delay = (float) latency + wowDepth.next() * (1.0f + nextWow()) + flutterDepth.next() * (1.0f + nextFlutter());
                const auto on = lerp (sw.from, sw.value, (float) (i + 1) / (float) n);
                dropout += (dropoutTarget - dropout) * dropoutSpeed;

                float* const channels[] = { l, r };

                for (int ch = 0; ch < 2; ++ch)
                {
                    const auto clean = history[(std::size_t) ch].ago (delay);
                    channels[ch][i] = clean;
                    if (on <= 0.0f) continue;

                    auto x = clean + hiss * rng.bipolar();
                    x = bump.process (ch, x);
                    x = std::tanh (x * drive) / drive;
                    x = highPass.process (ch, lowPass.process (ch, x));

                    auto& d = dull[(std::size_t) ch];
                    d += (x - d) * dullness;
                    x = lerp (x, d * 0.35f, dropout);

                    channels[ch][i] = lerp (clean, x, on);
                }
            }
        }

    private:
        struct Type { double lowPass, highPass; float wobble, hiss; };
        static constexpr std::array<Type, 3> types { { { 19000.0, 18.0, 0.7f, 0.0022f }, { 13500.0, 30.0, 1.0f, 0.006f }, { 5200.0, 260.0, 1.5f, 0.014f } } };
        static constexpr double wowHz = 0.55, flutterHz = 7.3;

        /** Between -1 and 1: a turn of the reel, plus a drift that never repeats. */
        float nextWow()
        {
            wowPhase += wowHz / sr;
            wowPhase -= std::floor (wowPhase);
            driftPhase += 0.9 / sr;

            if (driftPhase >= 1.0)
            {
                driftPhase -= 1.0;
                driftFrom = driftTo;
                driftTo = rng.bipolar();
            }

            const auto t = (float) driftPhase;
            return 0.6f * (float) std::sin (2.0 * pi * wowPhase) + 0.4f * lerp (driftFrom, driftTo, t * t * (3.0f - 2.0f * t));
        }

        float nextFlutter()
        {
            flutterPhase += flutterHz / sr;
            if (flutterPhase >= 1000.0) flutterPhase -= 1000.0;
            return (float) (0.65 * std::sin (2.0 * pi * flutterPhase) + 0.35 * std::sin (2.0 * pi * 1.618 * flutterPhase));
        }

        double sr = 48000.0;
        Rng rng { 0x7a9e };
        std::array<History, 2> history;
        Biquad lowPass, highPass, bump;
        std::array<float, 2> dull {};
        Ramp wowDepth, flutterDepth;
        double wowPhase = 0.0, driftPhase = 0.0, flutterPhase = 0.0;
        float driftFrom = 0.0f, driftTo = 0.0f, dropout = 0.0f, dropoutTarget = 0.0f;
        int dropoutLeft = 0;
    };
}
