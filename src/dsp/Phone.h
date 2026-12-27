#pragma once

#include "Common.h"
#include "Settings.h"

namespace lowfey
{
    /** Small and bad loudspeakers, with the line that leads to them. */
    class Phone
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            echo.prepare ((int) (0.05 * sr));
            reset();
        }

        void reset()
        {
            for (auto& f : filters) f.reset();
            echo.clear();
            phase = 1.0;
            held = 0.0f;
            signal = signalTarget = 1.0f;
            sputter = 0.0f;
        }

        /** The result has a single channel, as in the real thing. */
        void process (float* l, float* r, int n, const Settings::Phone& s, float noiseGain)
        {
            const auto& m = models[(std::size_t) s.model];
            const auto low = m.low * std::exp2 (1.3 * s.tiny), high = m.high * std::exp2 (-0.9 * s.tiny);

            filters[0].highPass (sr, low, 0.8);
            filters[1].highPass (sr, low * 0.8, 0.7);
            filters[2].bell (sr, m.first, 1.4, m.firstGain);
            filters[3].bell (sr, m.second, 2.0, m.secondGain * (1.0 + 0.4 * s.tiny));
            filters[4].lowPass (sr, high, 0.9);
            filters[5].lowPass (sr, high, 0.7);
            filters[6].lowPass (sr, high * 1.1, 0.8);
            filters[7].highPass (sr, low, 0.7);

            const auto drive = m.drive * (1.0f + 9.0f * s.grit * s.grit);
            const auto makeup = m.level / (std::tanh (drive * 0.25f) / 0.25f);
            const auto levels = std::exp2 (m.bits - 1.0f - 3.5f * s.grit);
            const auto noise = s.noise * s.noise * 0.16f * noiseGain;
            const auto fast = smoothing (0.002, sr), slow = smoothing (0.05, sr);

            // Phones lose packets and radios lose reception. Decided 50 times per second.
            sinceFrame += n;

            if (sinceFrame > (int) (0.02 * sr))
            {
                sinceFrame = 0;
                const auto lost = rng.unit() < (s.model == mobile ? 0.22f : s.model == walkie ? 0.08f : 0.0f) * s.grit;
                signalTarget = lost ? 0.05f : 1.0f;
                sputterTarget = rng.unit() < 0.12f ? rng.range (1.5f, 3.0f) : rng.range (0.6f, 1.1f);
            }

            for (int i = 0; i < n; ++i)
            {
                auto x = 0.5f * (l[i] + r[i]);
                for (std::size_t k = 0; k < 4; ++k) x = filters[k].process (0, x);

                x = std::tanh (x * drive) * makeup;
                signal += (signalTarget - signal) * fast;
                sputter += (sputterTarget - sputter) * slow;
                x *= signal;

                if (s.model == megaphone)       // The sound bounces off whatever is in front.
                {
                    x += 0.3f * echo.ago ((int) (0.031 * sr));
                    echo.push (x);
                }

                x = filters[5].process (0, filters[4].process (0, x));

                phase += 8000.0 / sr;

                if (phase >= 1.0)
                {
                    phase -= std::floor (phase);
                    held = expand (quantise (compress (x), levels));
                }

                auto hiss = rng.bipolar() * sputter;

                if (s.model == amRadio)         // Another station, very close to this one.
                {
                    whistle += (1900.0 + 260.0 * std::sin (2.0 * pi * whistleDrift)) / sr;
                    whistle -= std::floor (whistle);
                    whistleDrift += 0.07 / sr;
                    whistleDrift -= std::floor (whistleDrift);
                    hiss += 0.25f * (float) std::sin (2.0 * pi * whistle);
                }

                l[i] = r[i] = filters[6].process (0, held + noise * filters[7].process (0, hiss));
            }
        }

    private:
        struct Model { double low, high, first, firstGain, second, secondGain; float drive, bits, level; };

        static constexpr std::array<Model, 5> models { {
            { 300.0, 3400.0, 1000.0, 3.0, 2500.0, 6.0, 1.6f, 7.5f, 0.85f },      // Landline
            { 240.0, 3500.0,  700.0, 2.0, 2900.0, 4.0, 1.0f, 6.5f, 1.0f },      // Mobile
            { 520.0, 2700.0, 1500.0, 9.0, 2300.0, 4.0, 5.0f, 6.0f, 0.75f },      // Walkie-talkie
            { 380.0, 4200.0, 1000.0, 6.0, 1900.0, 10.0, 4.0f, 9.0f, 0.55f },     // Megaphone
            { 110.0, 4400.0,  450.0, 3.0, 2000.0, 2.0, 1.4f, 9.0f, 1.1f } } };  // AM radio

        double sr = 48000.0, phase = 1.0, whistle = 0.0, whistleDrift = 0.0;
        Rng rng { 0x0112 };
        std::array<Biquad, 8> filters;
        History echo;
        float held = 0.0f, signal = 1.0f, signalTarget = 1.0f, sputter = 0.0f, sputterTarget = 1.0f;
        int sinceFrame = 0;
    };
}
