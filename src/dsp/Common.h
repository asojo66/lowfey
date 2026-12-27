#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace lowfey
{
    /** The engine works in pieces of at most this many samples, and parameters move once per piece. */
    constexpr int maxChunk = 32;
    constexpr double pi = 3.14159265358979323846;

    inline float dbToGain (float db)                    { return std::pow (10.0f, db * 0.05f); }
    inline float lerp (float a, float b, float t)       { return a + (b - a) * t; }
    inline float clamp01 (float x)                      { return std::clamp (x, 0.0f, 1.0f); }

    /** Coefficient of a one pole smoother that is updated every "samples" samples. */
    inline float smoothing (double seconds, double sampleRate, int samples = 1)
    {
        return (float) (1.0 - std::exp (-samples / (seconds * sampleRate)));
    }

    class Rng
    {
    public:
        explicit Rng (std::uint32_t seed = 0x10f3u) : state (seed | 1u) {}

        std::uint32_t next()
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return state;
        }

        float unit()                        { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
        float bipolar()                     { return unit() * 2.0f - 1.0f; }
        float range (float lo, float hi)    { return lo + (hi - lo) * unit(); }
        int below (int n)                   { return (int) (next() % (std::uint32_t) n); }

    private:
        std::uint32_t state;
    };

    /** A value that moves in a straight line during a chunk. */
    struct Ramp
    {
        float value = 0.0f, step = 0.0f;

        void snap (float v)                 { value = v; step = 0.0f; }
        void to (float target, int samples) { step = (target - value) / (float) samples; }
        float next()                        { return value += step; }
    };

    /** An on/off switch that takes 20 ms to move, so that it does not click. */
    struct Switch
    {
        float from = 0.0f, value = 0.0f;

        void snap (bool on)                 { from = value = on ? 1.0f : 0.0f; }
        bool isOff() const                  { return from <= 0.0f && value <= 0.0f; }

        void advance (bool on, int samples, double sampleRate)
        {
            const auto step = (float) (samples / (0.02 * sampleRate));
            from = value;
            value = on ? std::min (1.0f, value + step) : std::max (0.0f, value - step);
        }
    };

    /** A second order filter for two channels (formulas from Robert Bristow-Johnson's cookbook). */
    class Biquad
    {
    public:
        void reset()    { z1 = {}; z2 = {}; }

        float process (int channel, float x)
        {
            const auto c = (std::size_t) channel;
            const auto y = b0 * x + z1[c];
            z1[c] = b1 * x - a1 * y + z2[c];
            z2[c] = b2 * x - a2 * y;
            return (float) y;
        }

        void lowPass (double sr, double f, double q = 0.7071)
        {
            const Shape s (sr, f, q);
            set ((1 - s.cosw) / 2, 1 - s.cosw, (1 - s.cosw) / 2, 1 + s.alpha, -2 * s.cosw, 1 - s.alpha);
        }

        void highPass (double sr, double f, double q = 0.7071)
        {
            const Shape s (sr, f, q);
            set ((1 + s.cosw) / 2, -(1 + s.cosw), (1 + s.cosw) / 2, 1 + s.alpha, -2 * s.cosw, 1 - s.alpha);
        }

        void bandPass (double sr, double f, double q)
        {
            const Shape s (sr, f, q);
            set (s.alpha, 0, -s.alpha, 1 + s.alpha, -2 * s.cosw, 1 - s.alpha);
        }

        void bell (double sr, double f, double q, double db)
        {
            const Shape s (sr, f, q);
            const auto a = std::pow (10.0, db / 40.0);
            set (1 + s.alpha * a, -2 * s.cosw, 1 - s.alpha * a, 1 + s.alpha / a, -2 * s.cosw, 1 - s.alpha / a);
        }

        void lowShelf (double sr, double f, double db)      { shelf (sr, f, db, 1.0); }
        void highShelf (double sr, double f, double db)     { shelf (sr, f, db, -1.0); }

    private:
        struct Shape
        {
            Shape (double sr, double f, double q)
            {
                const auto w = 2.0 * pi * std::clamp (f, 1.0, sr * 0.49) / sr;
                cosw = std::cos (w);
                alpha = std::sin (w) / (2.0 * q);
            }

            double cosw, alpha;
        };

        /** The high shelf is the low one with the sign of the cosine flipped. */
        void shelf (double sr, double f, double db, double sign)
        {
            const Shape s (sr, f, 0.7071);
            const auto a = std::pow (10.0, db / 40.0);
            const auto c = sign * s.cosw;
            const auto beta = 2.0 * std::sqrt (a) * s.alpha;
            set (a * ((a + 1) - (a - 1) * c + beta), sign * 2 * a * ((a - 1) - (a + 1) * c), a * ((a + 1) - (a - 1) * c - beta),
                 (a + 1) + (a - 1) * c + beta, sign * -2 * ((a - 1) + (a + 1) * c), (a + 1) + (a - 1) * c - beta);
        }

        void set (double nb0, double nb1, double nb2, double na0, double na1, double na2)
        {
            b0 = nb0 / na0;  b1 = nb1 / na0;  b2 = nb2 / na0;
            a1 = na1 / na0;  a2 = na2 / na0;
        }

        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        std::array<double, 2> z1 {}, z2 {};
    };

    /** Remembers the last samples of a channel. */
    class History
    {
    public:
        void prepare (int minimumLength)
        {
            std::size_t size = 1;
            while (size < (std::size_t) minimumLength) size *= 2;
            data.assign (size, 0.0f);
            mask = size - 1;
            head = 0;
        }

        void clear()                        { std::fill (data.begin(), data.end(), 0.0f); }
        void push (float x)                 { data[head & mask] = x; ++head; }

        /** 0 is the last sample that was pushed. */
        float ago (int samples) const       { return data[(head - 1 - (std::size_t) samples) & mask]; }

        /** With cubic interpolation. The delay has to be at least 1. */
        float ago (float samples) const
        {
            const auto whole = (int) samples;
            const auto t = samples - (float) whole;
            const auto a = ago (whole - 1), b = ago (whole), c = ago (whole + 1), d = ago (whole + 2);
            const auto c1 = 0.5f * (c - a);
            const auto c2 = a - 2.5f * b + 2.0f * c - 0.5f * d;
            const auto c3 = 0.5f * (d - a) + 1.5f * (b - c);
            return ((c3 * t + c2) * t + c1) * t + b;
        }

    private:
        std::vector<float> data;
        std::size_t mask = 0, head = 0;
    };

    /** Mu-law companding: gives quiet sounds more of the available steps. */
    inline float compress (float x)     { return std::copysign (std::log1p (255.0f * std::min (std::abs (x), 1.0f)) / std::log (256.0f), x); }
    inline float expand (float y)       { return std::copysign ((std::pow (256.0f, std::abs (y)) - 1.0f) / 255.0f, y); }

    inline float quantise (float x, float levels)   { return std::round (x * levels) / levels; }
}
