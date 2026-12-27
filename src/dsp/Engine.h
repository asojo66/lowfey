#pragma once

#include "Bits.h"
#include "Clip.h"
#include "Common.h"
#include "Mp3.h"
#include "Phone.h"
#include "Settings.h"
#include "Tape.h"
#include "Vinyl.h"

namespace lowfey
{
    /** The whole effect, for two channels. It does not depend on JUCE and does not allocate memory while it plays.

        The six modules, in the order that the settings say, then the filters and the width, and then it is mixed with the original. */
    class Engine
    {
    public:
        void prepare (double sampleRate)
        {
            sr = sampleRate;
            tape.prepare (sr);
            vinyl.prepare (sr);
            clip.prepare (sr);
            bits.prepare (sr);
            mp3.prepare (sr);
            phone.prepare (sr);
            for (auto& d : dry) d.prepare (baseLatency + mp3.getLatency() + maxChunk);
            reset();
        }

        void reset()
        {
            tape.reset();
            vinyl.reset();
            clip.reset();
            bits.reset();
            mp3.reset();
            phone.reset();
            lowCut.reset();
            highCut.reset();
            for (auto& d : dry) d.clear();
            starting = true;
        }

        /** The codec works in frames, so it adds a delay, but only while it is on. */
        int getLatency (bool mp3On) const       { return baseLatency + (mp3On ? mp3.getLatency() : 0); }

        void process (float* l, float* r, int samples, const Settings& target, const Transport& transport)
        {
            if (transport.playing && transport.hasPosition) ppq = transport.ppq;
            const auto beatsPerSample = std::clamp (transport.bpm, 10.0, 1000.0) / 60.0 / sr;

            for (int start = 0; start < samples; start += maxChunk)
            {
                const auto n = std::min (maxChunk, samples - start);
                processChunk (l + start, r + start, n, target, transport.playing, beatsPerSample);
                ppq += n * beatsPerSample;
            }
        }

    private:
        static constexpr int baseLatency = Tape::latency + Clip::latency;

        void processChunk (float* l, float* r, int n, const Settings& target, bool playing, double beatsPerSample)
        {
            updateSettings (target, n);
            float* const channels[] = { l, r };

            float peak = 0.0f;

            for (int i = 0; i < n; ++i)
            {
                const auto g = inputGain.next();

                for (std::size_t c = 0; c < 2; ++c)
                {
                    auto& x = channels[c][i];
                    if (! (std::abs (x) < 100.0f)) x = 0.0f;       // Also catches NaN.
                    dry[c].push (x);
                    x *= g;
                    peak = std::max (peak, std::abs (x));
                }
            }

            const auto noise = updateNoise (peak, playing, n);

            for (const auto module : order) runModule (module, l, r, n, noise, beatsPerSample);

            finish (l, r, n);
        }

        void runModule (int module, float* l, float* r, int n, float noise, double beatsPerSample)
        {
            const auto position = ppq - getLatency (true) * beatsPerSample;

            switch (module)
            {
                case tapeModule:    return tape.process (l, r, n, now.tape, switches[tapeModule], noise);
                case vinylModule:   return insert (module, vinyl, l, r, n, 1.0f, [&] { vinyl.process (l, r, n, now.vinyl, noise); });
                case clipModule:    return clip.process (l, r, n, now.clip, switches[clipModule]);
                case bitsModule:    return insert (module, bits, l, r, n, now.bits.mix, [&] { bits.process (l, r, n, now.bits); });
                case phoneModule:   return insert (module, phone, l, r, n, now.phone.mix, [&] { phone.process (l, r, n, now.phone, noise); });

                case mp3Module:
                    if (switches[mp3Module].isOff()) return warmUpCodec (l, r, n, position, beatsPerSample);
                    return insert (module, mp3, l, r, n, 1.0f, [&] { mp3.process (l, r, n, now.mp3, position, beatsPerSample); });

                default:            return;
            }
        }

        /** Changing the order leaves pieces of audio out of place inside the modules, so the effect goes quiet, waits until
            they have come out and then returns. */
        void updateOrder (const Order& wanted, int n)
        {
            if (starting)
            {
                order = wanted;
                orderFade.snap (1.0f);
                orderWait = 0;
                return;
            }

            if (order != wanted && orderFade.value <= 0.0f)
            {
                order = wanted;
                orderWait = getLatency (now.mp3.on);
            }
            else if (orderWait > 0)
            {
                orderWait -= n;
            }

            const auto step = (float) (n / (0.008 * sr));
            const auto up = order == wanted && orderWait <= 0;
            orderFade.to (clamp01 (orderFade.value + (up ? step : -step)), n);
        }

        /** The codec says nothing until it has read a couple of frames, so it starts in secret and only then it is let in. */
        void warmUpCodec (const float* l, const float* r, int n, double position, double beatsPerSample)
        {
            if (! now.mp3.on)
            {
                warmUp = 0;
                return;
            }

            if (warmUp == 0) mp3.reset();
            warmUp += n;

            std::array<float, maxChunk> unusedL, unusedR;
            std::copy_n (l, n, unusedL.begin());
            std::copy_n (r, n, unusedR.begin());
            mp3.process (unusedL.data(), unusedR.data(), n, now.mp3, position, beatsPerSample);
        }

        /** Runs a module that can be switched off without a click, and mixes it with what went in. */
        template <typename Effect, typename Function>
        void insert (int moduleIndex, Effect& effect, float* l, float* r, int n, float amountOfEffect, Function&& run)
        {
            const auto index = (std::size_t) moduleIndex;
            const auto& sw = switches[index];
            auto& wasRunning = running[index];

            if (sw.isOff())
            {
                if (wasRunning) effect.reset();
                wasRunning = false;
                return;
            }

            if (! wasRunning) mixes[index].snap (amountOfEffect);
            wasRunning = true;
            mixes[index].to (amountOfEffect, n);

            std::array<float, maxChunk> inL, inR;
            std::copy_n (l, n, inL.begin());
            std::copy_n (r, n, inR.begin());
            run();

            for (int i = 0; i < n; ++i)
            {
                const auto amount = mixes[index].next() * lerp (sw.from, sw.value, (float) (i + 1) / (float) n);
                l[i] = lerp (inL[(std::size_t) i], l[i], amount);
                r[i] = lerp (inR[(std::size_t) i], r[i], amount);
            }
        }

        void finish (float* l, float* r, int n)
        {
            lowCut.highPass (sr, now.lowCut);
            highCut.lowPass (sr, now.highCut);
            const auto lowAmount = clamp01 ((now.lowCut - 20.5f) / 5.0f);
            const auto highAmount = clamp01 ((19900.0f - now.highCut) / 500.0f);
            const auto shortDelay = baseLatency - 1;        // The dry sample of a chunk's last position is 0 samples ago.
            const auto longDelay = shortDelay + mp3.getLatency();

            for (int i = 0; i < n; ++i)
            {
                float x[] = { l[i], r[i] };

                for (int ch = 0; ch < 2; ++ch)
                {
                    x[ch] = lerp (x[ch], lowCut.process (ch, x[ch]), lowAmount);
                    x[ch] = lerp (x[ch], highCut.process (ch, x[ch]), highAmount);
                }

                const auto mid = 0.5f * (x[0] + x[1]), side = 0.5f * (x[0] - x[1]) * width.next();
                x[0] = mid + side;
                x[1] = mid - side;

                const auto wet = mix.next(), out = outputGain.next() * orderFade.next();
                const auto late = lerp (switches[mp3Module].from, switches[mp3Module].value, (float) (i + 1) / (float) n);
                float* const channels[] = { l, r };

                for (std::size_t c = 0; c < 2; ++c)
                {
                    const auto age = n - i;     // 1 for the last sample of the chunk
                    const auto original = lerp (dry[c].ago (shortDelay + age), dry[c].ago (longDelay + age), late);
                    channels[c][i] = lerp (original, x[c] * out, wet);
                }
            }
        }

        void updateSettings (const Settings& target, int n)
        {
            // Whatever is not a number that moves is taken as it is.
            const auto previous = now;
            now = target;

            if (! starting)
            {
                const auto a = smoothing (0.015, sr, n);
                const auto smooth = [a] (float& value, float before) { value = before + (value - before) * a; };
                const auto smooth4 = [&smooth] (auto& v, const auto& b, auto... members) { (smooth (v.*members, b.*members), ...); };

                smooth4 (now.tape, previous.tape, &Settings::Tape::wow, &Settings::Tape::flutter, &Settings::Tape::age, &Settings::Tape::dropouts);
                smooth4 (now.vinyl, previous.vinyl, &Settings::Vinyl::crackle, &Settings::Vinyl::scratches, &Settings::Vinyl::dust, &Settings::Vinyl::rumble);
                smooth4 (now.clip, previous.clip, &Settings::Clip::drive, &Settings::Clip::low, &Settings::Clip::mid, &Settings::Clip::high);
                smooth4 (now.bits, previous.bits, &Settings::Bits::bits, &Settings::Bits::rate, &Settings::Bits::jitter, &Settings::Bits::mix);
                smooth4 (now.mp3, previous.mp3, &Settings::Mp3::kbps, &Settings::Mp3::swirl, &Settings::Mp3::mix);
                smooth4 (now.phone, previous.phone, &Settings::Phone::tiny, &Settings::Phone::grit, &Settings::Phone::noise, &Settings::Phone::mix);
                smooth4 (now, previous, &Settings::input, &Settings::output, &Settings::lowCut, &Settings::highCut, &Settings::width, &Settings::mix);
            }

            updateOrder (target.order, n);

            const auto wet = target.bypass ? 0.0f : now.mix;

            if (starting) warmUp = 2 * mp3.getLatency();
            const auto codecReady = warmUp >= 2 * mp3.getLatency();
            const bool on[] = { now.tape.on, now.vinyl.on, now.clip.on, now.bits.on, now.mp3.on && codecReady, now.phone.on };

            if (starting)
            {
                inputGain.snap (dbToGain (now.input));
                outputGain.snap (dbToGain (now.output));
                width.snap (now.width);
                mix.snap (wet);
                for (std::size_t i = 0; i < switches.size(); ++i) switches[i].snap (on[i]);
                starting = false;
            }
            else
            {
                for (std::size_t i = 0; i < switches.size(); ++i) switches[i].advance (on[i], n, sr);
            }

            inputGain.to (dbToGain (now.input), n);
            outputGain.to (dbToGain (now.output), n);
            width.to (now.width, n);
            mix.to (mix.value + std::clamp (wet - mix.value, -0.05f, 0.05f), n);     // Bypass takes a moment too.
        }

        /** Decides whether the noises are heard: nobody wants crackle in a stopped project. */
        float updateNoise (float peak, bool playing, int n)
        {
            if (peak > 0.001f) quietFor = 0;
            else quietFor = std::min (quietFor + n, 1 << 24);

            const auto wanted = now.noiseMode == noiseWhilePlaying ? playing
                              : now.noiseMode == noiseWithSound    ? quietFor < (int) (0.3 * sr)
                                                                   : true;
            noiseLevel += ((wanted ? 1.0f : 0.0f) - noiseLevel) * smoothing (wanted ? 0.03 : 0.15, sr, n);
            if (! wanted && noiseLevel < 1.0e-5f) noiseLevel = 0.0f;
            return noiseLevel;
        }

        double sr = 48000.0, ppq = 0.0;
        Settings now;
        bool starting = true;

        Tape tape;
        Vinyl vinyl;
        Clip clip;
        Bits bits;
        Mp3 mp3;
        Phone phone;
        Biquad lowCut, highCut;

        Order order = defaultOrder;
        std::array<Switch, moduleCount> switches;
        std::array<Ramp, moduleCount> mixes;
        std::array<bool, moduleCount> running {};
        std::array<History, 2> dry;
        Ramp inputGain, outputGain, width, mix, orderFade;
        float noiseLevel = 0.0f;
        int quietFor = 1 << 24, warmUp = 0, orderWait = 0;
    };
}
