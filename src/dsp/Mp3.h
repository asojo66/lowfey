#pragma once

#include "Common.h"
#include "Settings.h"

#include <complex>

namespace lowfey
{
    /** An imitation of a lossy codec: every frame only keeps the frequencies that stand out the most, as many as the bit
        rate can pay for, and stores them badly. After it comes a player that gets stuck. */
    class Mp3
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            size = 512;
            while (size * 47 < sr) size *= 2;       // 1024 at 44.1 and 48 kHz
            hop = size / 2;

            const auto n = (std::size_t) size;
            window.resize (n);
            twiddles.resize (n / 2);
            reversed.resize (n);
            spectrum.assign (n, {});

            for (std::size_t i = 0; i < n; ++i) window[i] = (float) std::sin (pi * ((double) i + 0.5) / size);
            for (std::size_t i = 0; i < n / 2; ++i) twiddles[i] = std::polar (1.0f, (float) (-2.0 * pi * (double) i / size));

            for (std::size_t i = 1, j = 0; i < n; ++i)
            {
                auto bit = n / 2;
                for (; j & bit; bit /= 2) j ^= bit;
                j ^= bit;
                reversed[i] = j;
            }

            for (auto& c : channels)
            {
                c.input.assign (n, 0.0f);
                c.overlap.assign (n, 0.0f);
                c.magnitude.assign (n / 2, 0.0f);
                c.previous.assign (n / 2, 0.0f);
                c.weight.assign (n / 2, 0.0f);
                c.past.prepare ((int) (4.2 * sr));
            }

            sorted.assign (n / 2, 0.0f);
            reset();
        }

        void reset()
        {
            for (auto& c : channels)
            {
                for (auto* v : { &c.input, &c.overlap, &c.previous }) std::fill (v->begin(), v->end(), 0.0f);
                c.past.clear();
            }

            writeIndex = position = 0;
            repeatsLeft = loopPosition = fadeLeft = 0;
        }

        int getLatency() const      { return size; }

        /** ppq is the position, in quarter notes, of the audio that comes out of the first sample. */
        void process (float* l, float* r, int n, const Settings::Mp3& s, double ppq, double beatsPerSample)
        {
            const auto skipAt = chooseSkip (n, s, ppq, beatsPerSample);

            for (int i = 0; i < n; ++i)
            {
                float in[] = { 0.5f * (l[i] + r[i]), 0.5f * (l[i] - r[i]) };
                float dry[2], wet[2];

                for (std::size_t c = 0; c < 2; ++c)
                {
                    auto& oldest = channels[c].input[(std::size_t) writeIndex];
                    dry[c] = oldest;
                    oldest = in[c];
                    wet[c] = channels[c].overlap[(std::size_t) position];
                }

                writeIndex = (writeIndex + 1) & (size - 1);

                if (++position == hop)
                {
                    position = 0;
                    encodeFrame (s);
                }

                if (i == skipAt) repeatsLeft = nextRepeats;
                playSkips (wet);

                const auto mid = lerp (dry[0], wet[0], s.mix), side = lerp (dry[1], wet[1], s.mix);
                l[i] = mid + side;
                r[i] = mid - side;
            }
        }

    private:
        using Complex = std::complex<float>;

        struct Channel      // The first one is the middle and the second one the sides.
        {
            std::vector<float> input, overlap, magnitude, previous, weight;
            History past;
        };

        void encodeFrame (const Settings::Mp3& s)
        {
            const auto n = (std::size_t) size;

            // Two real signals travel in one complex transform.
            for (std::size_t i = 0; i < n; ++i)
            {
                const auto k = ((std::size_t) writeIndex + i) & (n - 1);
                spectrum[reversed[i]] = { window[i] * channels[0].input[k], window[i] * channels[1].input[k] };
            }

            transform();

            const auto budget = s.kbps * 1000.0f * (float) hop / (float) sr / 3.2f;     // About 3 bits for each number
            float energy[2] = { 1.0e-12f, 0.0f };

            for (std::size_t k = 1; k < n / 2; ++k)
            {
                const auto a = spectrum[k], b = std::conj (spectrum[n - k]);
                channels[0].magnitude[k] = 0.5f * std::abs (a + b);
                channels[1].magnitude[k] = 0.5f * std::abs (a - b);
                for (std::size_t c = 0; c < 2; ++c) energy[c] += channels[c].magnitude[k] * channels[c].magnitude[k];
            }

            const auto sideShare = 0.45f * std::sqrt (energy[1] / (energy[0] + energy[1]));
            const float shares[] = { 1.0f - sideShare, sideShare };
            const auto bandwidth = std::min ((std::size_t) (16000.0f * std::pow (s.kbps / 128.0f, 0.65f) * (float) size / (float) sr), n / 2 - 1);
            const auto coarseness = lerp (1.6f, 0.25f, clamp01 (std::log2 (s.kbps / 8.0f) / 4.0f));    // In octaves of level

            for (std::size_t c = 0; c < 2; ++c)
                chooseGains (channels[c], budget * shares[c], bandwidth, coarseness, s.swirl);

            for (std::size_t k = 1; k < n / 2; ++k)
            {
                const auto a = spectrum[k], b = std::conj (spectrum[n - k]);
                auto mid = 0.5f * (a + b) * channels[0].weight[k];
                auto side = 0.5f * (a - b) * channels[1].weight[k];

                if (s.swirl > 0.0f)
                {
                    const auto turn = std::polar (1.0f, s.swirl * s.swirl * 1.6f * rng.bipolar());
                    mid *= turn;
                    side *= turn;
                }

                spectrum[k] = mid + side;
                spectrum[n - k] = std::conj (mid - side);
            }

            spectrum[0] = spectrum[n / 2] = {};

            // The inverse is the same transform with the conjugate before and after.
            for (auto& z : spectrum) z = std::conj (z);
            for (std::size_t i = 0; i < n; ++i) if (reversed[i] > i) std::swap (spectrum[i], spectrum[reversed[i]]);
            transform();

            for (std::size_t c = 0; c < 2; ++c)
            {
                auto& overlap = channels[c].overlap;
                const auto half = n / 2;

                for (std::size_t i = 0; i < n; ++i)
                {
                    const auto z = spectrum[i];
                    const auto x = (c == 0 ? z.real() : -z.imag()) * window[i] / (float) size;
                    if (i < half) overlap[i] = overlap[i + half] + x;
                    else          overlap[i] = x;
                }
            }
        }

        /** Fills "weight" with what every frequency has to be multiplied by: 0 for the ones that are thrown away. */
        void chooseGains (Channel& c, float budget, std::size_t bandwidth, float coarseness, float swirl)
        {
            const auto bins = c.magnitude.size();
            const auto keep = std::min ((std::size_t) std::max (1.0f, budget), bandwidth);

            // How much each one stands out from its neighbours, which would hide it.
            float around = 0.0f;
            for (std::size_t k = 1; k < bins; ++k) { around += (c.magnitude[k] - around) * 0.12f; c.weight[k] = around; }
            around = 0.0f;

            for (auto k = bins - 1; k > 0; --k)
            {
                around += (c.magnitude[k] - around) * 0.12f;
                const auto neighbours = 0.5f * (around + c.weight[k]) + 1.0e-7f;
                const auto luck = swirl > 0.0f ? 1.0f + 2.5f * swirl * rng.bipolar() * rng.unit() : 1.0f;
                c.weight[k] = k <= bandwidth ? c.magnitude[k] * std::pow (neighbours, -0.55f) * std::max (0.0f, luck) : 0.0f;
            }

            std::copy (c.weight.begin() + 1, c.weight.end(), sorted.begin());
            std::nth_element (sorted.begin(), sorted.begin() + (std::ptrdiff_t) (keep - 1), sorted.end() - 1, std::greater<float>());
            const auto threshold = sorted[keep - 1];

            for (std::size_t k = 1; k < bins; ++k)
            {
                const auto m = c.magnitude[k];
                float gain = 0.0f;

                if (m > 1.0e-6f && k <= bandwidth && c.weight[k] >= threshold)
                {
                    const auto stored = std::exp2 (std::round (std::log2 (m) / coarseness) * coarseness);
                    gain = std::min (4.0f, lerp (stored, c.previous[k], 0.75f * swirl) / m);
                }

                c.previous[k] = gain * m;
                c.weight[k] = gain;
            }
        }

        /** In place, with the input already in bit reversed order. */
        void transform()
        {
            const auto n = (std::size_t) size;

            for (std::size_t length = 2; length <= n; length *= 2)
                for (std::size_t start = 0; start < n; start += length)
                    for (std::size_t k = 0; k < length / 2; ++k)
                    {
                        const auto w = twiddles[k * (n / length)];
                        auto& a = spectrum[start + k];
                        auto& b = spectrum[start + k + length / 2];
                        const Complex t { b.real() * w.real() - b.imag() * w.imag(), b.real() * w.imag() + b.imag() * w.real() };
                        b = a - t;
                        a += t;
                    }
        }

        /** Returns the sample of this chunk in which a repetition starts, or -1. */
        int chooseSkip (int n, const Settings::Mp3& s, double ppq, double beatsPerSample)
        {
            if (repeatsLeft > 0 || fadeLeft > 0 || s.skip <= 0.0f)
                return -1;

            int start = -1;
            double length = 0.0;
            fade = std::max (8, (int) (0.003 * sr));

            if (s.grid == 0)
            {
                if (rng.unit() < 4.0f * s.skip * s.skip * (float) n / (float) sr) start = 0;
                length = rng.range (0.03f, 0.22f) * sr;
            }
            else
            {
                const auto division = 0.0625 * std::exp2 (s.grid);     // 1/32, 1/16, 1/8, 1/4
                const auto line = std::floor ((ppq + n * beatsPerSample) / division);

                if (line > std::floor (ppq / division) && rng.unit() < 0.7f * s.skip)
                    start = std::clamp ((int) std::ceil ((line * division - ppq) / beatsPerSample), 0, n - 1);

                length = division / beatsPerSample;
            }

            if (start >= 0)
            {
                loopLength = std::clamp ((int) std::lround (length), 4 * fade, (int) (2.0 * sr));
                nextRepeats = std::clamp (1 + rng.below (2 + (int) (6.0f * s.skip)), 1, std::max (1, (int) (2.0 * sr) / loopLength));
                loopPosition = 0;
                loopAge = 0;
            }

            return start;
        }

        void playSkips (float* x)
        {
            for (std::size_t c = 0; c < 2; ++c) channels[c].past.push (x[c]);

            // What comes after the end of the loop is blended with its start, and at the end with the live sound.
            if (repeatsLeft > 0)
            {
                const auto blend = std::min (1.0f, (float) loopPosition / (float) fade);
                const auto delay = loopLength + loopAge;

                for (std::size_t c = 0; c < 2; ++c)
                {
                    const auto looped = channels[c].past.ago (delay);
                    x[c] = blend < 1.0f ? lerp (channels[c].past.ago (delay - loopLength), looped, blend) : looped;
                }

                if (++loopPosition == loopLength)
                {
                    loopPosition = 0;
                    loopAge += loopLength;
                    if (--repeatsLeft == 0) fadeLeft = fade;
                }
            }
            else if (fadeLeft > 0)
            {
                const auto old = (float) fadeLeft / (float) fade;
                for (std::size_t c = 0; c < 2; ++c) x[c] = lerp (x[c], channels[c].past.ago (loopAge), old);
                --fadeLeft;
            }
        }

        double sr = 48000.0;
        int size = 1024, hop = 512, writeIndex = 0, position = 0;
        Rng rng { 0x3333 };
        std::array<Channel, 2> channels;
        std::vector<float> window, sorted;
        std::vector<Complex> twiddles, spectrum;
        std::vector<std::size_t> reversed;

        int repeatsLeft = 0, nextRepeats = 0, loopLength = 1, loopPosition = 0, loopAge = 0, fade = 128, fadeLeft = 0;
    };
}
