#pragma once

#include "Common.h"
#include "Settings.h"

namespace lowfey
{
    /** Four times the sample rate, with a linear phase filter. Going up and coming down delays 32 samples in total. */
    class Oversampler
    {
    public:
        static constexpr int factor = 4, taps = 129, latency = (taps - 1) / factor;

        Oversampler()
        {
            // A sinc that cuts at the original Nyquist frequency, with a Kaiser window.
            const auto bessel = [] (double x)
            {
                double sum = 1.0, term = 1.0;
                for (int k = 1; k < 30; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; }
                return sum;
            };

            double total = 0.0;
            std::array<double, taps> h {};

            for (int i = 0; i < taps; ++i)
            {
                const auto x = i - (taps - 1) / 2;
                const auto w = 2.0 * i / (taps - 1) - 1.0;
                const auto sinc = x == 0 ? 1.0 : std::sin (pi * x / factor) / (pi * x / factor);
                h[(std::size_t) i] = sinc * bessel (7.0 * std::sqrt (std::max (0.0, 1.0 - w * w))) / bessel (7.0);
                total += h[(std::size_t) i];
            }

            for (std::size_t i = 0; i < taps; ++i) filter[i] = (float) (h[i] / total);
        }

        void reset()    { low = {}; high = {}; }

        template <typename Function>
        float process (float x, Function&& f)
        {
            push (low, lowHead, x);
            float result = 0.0f;

            for (int phase = 0; phase < factor; ++phase)
            {
                float y = 0.0f;
                const auto* past = &low[(std::size_t) lowHead];
                for (int k = 0; k * factor + phase < taps; ++k) y += filter[(std::size_t) (k * factor + phase)] * past[k];

                push (high, highHead, f (y * (float) factor));

                if (phase == 0)
                    for (int k = 0; k < taps; ++k) result += filter[(std::size_t) k] * high[(std::size_t) (highHead + k)];
            }

            return result;
        }

    private:
        /** Newest first. Every sample is written twice, so that the last ones can always be read in a row. */
        template <std::size_t size>
        static void push (std::array<float, size>& buffer, int& head, float x)
        {
            constexpr auto half = (int) size / 2;
            head = head == 0 ? half - 1 : head - 1;
            buffer[(std::size_t) head] = buffer[(std::size_t) (head + half)] = x;
        }

        std::array<float, taps> filter {};
        std::array<float, 2 * (latency + 1)> low {};
        std::array<float, 2 * taps> high {};
        int lowHead = 0, highHead = 0;
    };

    /** A clipper with an equaliser on both sides. What is boosted hits the clipper harder and is then brought part of the
        way back, so each band decides what breaks up more than how loud it is. In total, a band changes as much as its knob says. */
    class Clip
    {
    public:
        static constexpr int latency = Oversampler::latency;

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            for (auto& h : history) h.prepare (latency + maxChunk);
            reset();
        }

        void reset()
        {
            for (auto& h : history) h.clear();
            resetEffect();
        }

        void process (float* l, float* r, int n, const Settings::Clip& s, const Switch& sw)
        {
            const auto active = ! sw.isOff();

            if (active)
            {
                setBands (before, s, 1.5);
                setBands (after, s, -0.5);
                const auto g = dbToGain (s.drive);
                const auto makeup = 1.0f / loudness (g, s.shape);
                if (sleeping) { gain.snap (g); level.snap (makeup); }
                gain.to (g, n);
                level.to (makeup, n);
            }
            else if (! sleeping)
            {
                resetEffect();
            }

            sleeping = ! active;
            float* const channels[] = { l, r };

            for (int i = 0; i < n; ++i)
            {
                const auto on = lerp (sw.from, sw.value, (float) (i + 1) / (float) n);
                const auto g = gain.next();
                const auto makeup = level.next();

                for (int ch = 0; ch < 2; ++ch)
                {
                    const auto c = (std::size_t) ch;
                    const auto x = channels[ch][i];
                    history[c].push (x);
                    auto y = history[c].ago (latency);

                    if (active)
                    {
                        auto wet = x;
                        for (auto& b : before) wet = b.process (ch, wet);
                        wet = oversamplers[c].process (wet * g, [&s] (float v) { return shape (v, s.shape); });
                        for (auto& b : after) wet = b.process (ch, wet);
                        wet = blocker.process (ch, wet) * makeup;
                        y = lerp (y, wet, on);
                    }

                    channels[ch][i] = y;
                }
            }
        }

        static float shape (float x, int type)
        {
            switch (type)
            {
                case tubeClip:  return std::tanh (x + 0.45f) - 0.42189901f;     // Uneven, so it adds even harmonics.
                case hardClip:  return std::clamp (x, -1.0f, 1.0f);
                case foldClip:  return std::sin (x * 1.5707963f);
                default:        return std::tanh (x);
            }
        }

    private:
        void resetEffect()
        {
            for (auto& b : before) b.reset();
            for (auto& b : after) b.reset();
            for (auto& o : oversamplers) o.reset();
            blocker.highPass (sr, 8.0);
            blocker.reset();
            sleeping = true;
        }

        void setBands (std::array<Biquad, 3>& bands, const Settings::Clip& s, double scale) const
        {
            bands[0].lowShelf (sr, 160.0, scale * s.low);
            bands[1].bell (sr, 850.0, 0.6, scale * s.mid);
            bands[2].highShelf (sr, 3800.0, scale * s.high);
        }

        /** How much louder a normal signal (a sine at -8 dB) comes out, to undo it. */
        static float loudness (float g, int type)
        {
            constexpr int points = 48;
            constexpr float reference = 0.4f;
            float sum = 0.0f, squares = 0.0f;

            for (int i = 0; i < points; ++i)
            {
                const auto y = shape (g * reference * std::sin ((float) (2.0 * pi) * ((float) i + 0.5f) / points), type);
                sum += y;
                squares += y * y;
            }

            const auto mean = sum / points;
            return std::max (0.1f, std::sqrt (2.0f * std::max (0.0f, squares / points - mean * mean)) / reference);
        }

        double sr = 48000.0;
        std::array<History, 2> history;
        std::array<Oversampler, 2> oversamplers;
        std::array<Biquad, 3> before, after;
        Biquad blocker;
        Ramp gain, level;
        bool sleeping = true;
    };
}
