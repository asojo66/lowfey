#include "Check.h"
#include "dsp/Engine.h"

#include <cstring>
#include <functional>
#include <limits>
#include <string>

using namespace lowfey;

namespace
{
    constexpr double sr = 48000.0;
    using Signal = std::function<float (int)>;

    struct Stereo { std::vector<float> l, r; };

    Signal sine (double hz, float amplitude, double rate = sr)
    {
        return [=] (int i) { return amplitude * (float) std::sin (2.0 * pi * hz * i / rate); };
    }

    Signal noise (float amplitude)
    {
        return [amplitude, rng = Rng (77)] (int) mutable { return amplitude * rng.bipolar(); };
    }

    const Signal silence = [] (int) { return 0.0f; };

    Stereo render (const Settings& s, const Signal& input, double seconds, Transport t = {}, int block = 512, double rate = sr)
    {
        Engine engine;
        engine.prepare (rate);
        Stereo out;
        const auto total = (int) (seconds * rate);
        for (int i = 0; i < total; ++i) out.l.push_back (input (i));
        out.r = out.l;

        for (int i = 0; i < total; i += block)
        {
            const auto n = std::min (block, total - i);
            t.ppq = i / rate * t.bpm / 60.0;
            engine.process (out.l.data() + i, out.r.data() + i, n, s, t);
        }

        return out;
    }

    double rms (const std::vector<float>& x, std::size_t from, std::size_t to)
    {
        double sum = 0.0;
        for (auto i = from; i < to; ++i) sum += (double) x[i] * x[i];
        return std::sqrt (sum / (double) (to - from));
    }

    double rms (const std::vector<float>& x)    { return rms (x, x.size() / 4, x.size()); }
    double toDb (double gain)                   { return 20.0 * std::log10 (std::max (gain, 1.0e-12)); }

    /** Amplitude of one frequency in the second half of a signal. */
    double level (const std::vector<float>& x, double hz, double rate = sr)
    {
        double re = 0.0, im = 0.0, total = 0.0;
        const auto from = x.size() / 2;

        for (auto i = from; i < x.size(); ++i)
        {
            const auto t = (double) (i - from) / (double) (x.size() - from);
            const auto w = 0.5 - 0.5 * std::cos (2.0 * pi * t);
            re += w * x[i] * std::cos (2.0 * pi * hz * (double) i / rate);
            im += w * x[i] * std::sin (2.0 * pi * hz * (double) i / rate);
            total += w;
        }

        return 2.0 * std::sqrt (re * re + im * im) / total;
    }

    double largestDifference (const std::vector<float>& x, const Signal& expected, int delay)
    {
        double worst = 0.0;
        std::vector<float> original;
        for (int i = 0; i < (int) x.size(); ++i) original.push_back (expected (i));
        for (std::size_t i = (std::size_t) delay; i < x.size(); ++i)
            worst = std::max (worst, (double) std::abs (x[i] - original[i - (std::size_t) delay]));
        return worst;
    }

    Settings everythingOn()
    {
        Settings s;
        s.tape = { true, cassette, 0.5f, 0.5f, 0.5f, 0.5f };
        s.vinyl = { true, rpm33, 0.5f, 0.5f, 0.5f, 0.5f };
        s.clip = { true, tubeClip, 12.0f, 3.0f, -3.0f, 3.0f };
        s.bits = { true, rawBits, 8.0f, 12000.0f, 0.2f, 1.0f };
        s.mp3 = { true, 0, 32.0f, 0.5f, 0.5f, 1.0f };
        s.phone = { true, landline, 0.3f, 0.3f, 0.3f, 1.0f };
        return s;
    }

    void testLatency()
    {
        Engine engine;
        engine.prepare (sr);
        const auto shortDelay = engine.getLatency (false), longDelay = engine.getLatency (true);
        check (shortDelay == 34 && longDelay == 34 + 1024, "the delay is 34 samples, and a frame more with the codec");

        check (largestDifference (render ({}, noise (0.5f), 0.5).l, noise (0.5f), shortDelay) < 1.0e-6, "with everything off the audio is not touched");

        auto s = everythingOn();
        s.mix = 0.0f;
        check (largestDifference (render (s, noise (0.5f), 0.5).l, noise (0.5f), longDelay) < 1.0e-6, "with the mix at 0 only the original is left, delayed as announced");

        s.mix = 1.0f;
        s.bypass = true;
        const auto bypassed = render (s, noise (0.5f), 0.5).l;
        check (largestDifference (bypassed, noise (0.5f), longDelay) < 1.0e-6, "bypass keeps the same delay");

        s = {};
        s.mp3.on = true;
        s.mp3.mix = 0.0f;
        check (largestDifference (render (s, noise (0.5f), 0.5).l, noise (0.5f), longDelay) < 1.0e-6, "the codec delays its own dry signal");

        s = {};
        s.clip.on = true;
        const auto original = render ({}, sine (5000.0, 0.01f), 0.5).l, clipped = render (s, sine (5000.0, 0.01f), 0.5).l;
        double difference = 0.0;
        for (std::size_t i = 4800; i < clipped.size(); ++i) difference = std::max (difference, (double) std::abs (clipped[i] - original[i]));
        check (difference < 0.0006, "the clipper is in time with the original");
    }

    void testTape()
    {
        Settings s;
        s.tape = { true, reel, 1.0f, 0.0f, 0.0f, 0.0f };
        const auto x = render (s, sine (1000.0, 0.5f), 10.0).l;

        // Speed, measured from one zero crossing to another a few cycles later.
        std::vector<double> crossings;
        for (std::size_t i = 24000; i < x.size(); ++i)
            if (x[i - 1] < 0.0f && x[i] >= 0.0f) crossings.push_back ((double) i - x[i] / (double) (x[i] - x[i - 1]));

        double slowest = 1.0e9, fastest = 0.0;
        for (std::size_t i = 20; i < crossings.size(); ++i)
        {
            const auto hz = 20.0 * sr / (crossings[i] - crossings[i - 20]);
            slowest = std::min (slowest, hz);
            fastest = std::max (fastest, hz);
        }

        std::printf ("       pitch between %.1f and %.1f Hz\n", slowest, fastest);
        check (slowest < 990.0 && slowest > 960.0 && fastest > 1010.0 && fastest < 1040.0, "wow moves the pitch by 1 to 4 %");

        s.tape = { true, dictaphone, 0.0f, 0.0f, 0.8f, 0.0f };
        s.noiseMode = noiseWhilePlaying;
        Transport stopped;
        stopped.playing = false;
        check (toDb (level (render (s, sine (6000.0, 0.2f), 1.0, stopped).l, 6000.0) / 0.2) < -20.0, "an old dictaphone has no treble");
        check (rms (render (s, silence, 1.0, stopped).l) < 1.0e-6, "there is no hiss while the project is stopped");
        check (rms (render (s, silence, 1.0).l) > 1.0e-4, "there is hiss while it plays");

        s.tape = { true, cassette, 0.0f, 0.0f, 0.0f, 1.0f };
        const auto broken = render (s, sine (500.0, 0.3f), 10.0).l;
        double quietest = 1.0, loudest = 0.0;
        for (std::size_t i = 4800; i + 960 < broken.size(); i += 960)
        {
            const auto v = rms (broken, i, i + 960);
            quietest = std::min (quietest, v);
            loudest = std::max (loudest, v);
        }
        check (toDb (quietest / loudest) < -6.0, "dropouts lose the signal for a moment");
    }

    void testVinyl()
    {
        Settings s;
        s.vinyl = { true, rpm33, 0.5f, 0.0f, 0.0f, 0.0f };
        const auto crackle = render (s, silence, 10.0);
        float peak = 0.0f;
        for (auto v : crackle.l) peak = std::max (peak, std::abs (v));
        std::printf ("       crackle: rms %.1f dB, peak %.1f dB\n", toDb (rms (crackle.l)), toDb (peak));
        check (peak > 0.03f && peak < 0.5f && peak / rms (crackle.l) > 10.0, "crackle is made of short clicks");
        check (crackle.l != crackle.r, "crackle is stereo");

        for (auto [name, member] : { std::pair { "dust", &Settings::Vinyl::dust }, std::pair { "rumble", &Settings::Vinyl::rumble }, std::pair { "scratches", &Settings::Vinyl::scratches } })
        {
            s.vinyl = { true, rpm33, 0.0f, 0.0f, 0.0f, 0.0f };
            s.vinyl.*member = 1.0f;
            const auto x = render (s, silence, 10.0).l;
            const auto db = toDb (*std::max_element (x.begin(), x.end()));
            std::printf ("       %s at full: rms %.1f dB, peak %.1f dB\n", name, toDb (rms (x)), db);
            check (db > -30.0 && db < -6.0, "it is audible but it does not cover the music");
        }

        // The same scratch has to come back exactly one turn later.
        s.vinyl = { true, rpm45, 0.0f, 0.1f, 0.0f, 0.0f };
        const auto x = render (s, silence, 12.0).l;
        std::vector<std::size_t> hits;
        for (std::size_t i = 100; i < x.size(); ++i)
            if (std::abs (x[i]) > 0.004f && (hits.empty() || i - hits.back() > 4800)) hits.push_back (i);
        int onTime = 0;
        for (std::size_t i = 1; i < hits.size(); ++i) onTime += std::abs ((double) (hits[i] - hits[i - 1]) - sr * 60.0 / 45.0) < 100.0 ? 1 : 0;
        check (hits.size() >= 6 && onTime >= (int) hits.size() - 3, "a scratch comes back on every turn");

        s.vinyl = { true, rpm33, 1.0f, 1.0f, 1.0f, 1.0f };
        s.noiseMode = noiseWithSound;
        check (rms (render (s, silence, 2.0).l) < 1.0e-6, "\"with sound\" is quiet when there is no sound");
        s.noiseMode = noiseAlways;
        Transport stopped;
        stopped.playing = false;
        check (rms (render (s, silence, 2.0, stopped).l) > 1.0e-3, "\"always\" is heard even when stopped");
    }

    void testClip()
    {
        Settings s;
        s.clip = { true, softClip, 24.0f, 0.0f, 0.0f, 0.0f };
        const auto clipped = render (s, sine (1000.0, 0.4f), 1.0).l;
        check (toDb (level (clipped, 3000.0) / level (clipped, 1000.0)) > -15.0, "drive adds harmonics");

        for (int shape = softClip; shape <= foldClip; ++shape)
            for (auto drive : { 0.0f, 18.0f, 36.0f })
            {
                s.clip = { true, shape, drive, 0.0f, 0.0f, 0.0f };
                checkNear (toDb (rms (render (s, sine (300.0, 0.4f), 0.5).l) / (0.4 / std::sqrt (2.0))), 0.0, 1.0, "the loudness is kept");
            }

        // 7 kHz has its 5th harmonic at 35 kHz, which without oversampling would fold back to 13 kHz.
        s.clip = { true, hardClip, 24.0f, 0.0f, 0.0f, 0.0f };
        const auto x = render (s, sine (7000.0, 0.4f), 1.0).l;
        const auto alias = toDb (level (x, 13000.0) / level (x, 7000.0));
        std::printf ("       alias at %.1f dB\n", alias);
        check (alias < -50.0, "oversampling keeps aliasing away");

        // Too quiet to distort, so that only the equaliser is left.
        for (auto [hz, member] : { std::pair { 30.0, &Settings::Clip::low }, std::pair { 850.0, &Settings::Clip::mid }, std::pair { 15000.0, &Settings::Clip::high } })
        {
            s.clip = { true, softClip, 0.0f, 0.0f, 0.0f, 0.0f };
            const auto flat = level (render (s, sine (hz, 0.001f), 1.0).l, hz);
            s.clip.*member = 9.0f;
            checkNear (toDb (level (render (s, sine (hz, 0.001f), 1.0).l, hz) / flat), 9.0, 0.7, "a band changes as much as its knob says");
        }

        s.clip = { true, tubeClip, 30.0f, 0.0f, 0.0f, 0.0f };
        const auto tube = render (s, sine (200.0, 0.4f), 2.0).l;
        double mean = 0.0;
        for (auto i = tube.size() - 48000; i < tube.size(); ++i) mean += tube[i] / 48000.0;
        check (std::abs (mean) < 0.002, "the uneven clipper leaves no constant voltage");
    }

    void testBits()
    {
        const auto countLevels = [] (const std::vector<float>& x)
        {
            auto sorted = std::vector<float> (x.begin() + 4800, x.end());
            std::sort (sorted.begin(), sorted.end());
            int count = 1;
            for (std::size_t i = 1; i < sorted.size(); ++i) count += sorted[i] - sorted[i - 1] > 1.0e-4f ? 1 : 0;
            return count;
        };

        Settings s;
        s.bits = { true, rawBits, 3.0f, 48000.0f, 0.0f, 1.0f };
        check (countLevels (render (s, sine (110.0, 1.0f), 0.5).l) == 9, "3 bits leave 4 steps on each side of zero");

        s.bits = { true, rawBits, 16.0f, 8000.0f, 0.0f, 1.0f };
        const auto held = render (s, sine (110.0, 0.5f), 0.5).l;
        int changes = 0;
        for (std::size_t i = 4801; i < held.size(); ++i) changes += held[i] != held[i - 1] ? 1 : 0;
        checkNear (changes / ((double) (held.size() - 4801) / sr), 8000.0, 150.0, "the sample rate is the one of the knob");

        s.bits = { true, rawBits, 2.0f, 48000.0f, 0.0f, 1.0f };
        check (rms (render (s, sine (110.0, 0.05f), 0.5).l) < 1.0e-6, "raw: quiet sounds disappear with few bits");
        s.bits.type = toyBits;
        check (rms (render (s, sine (110.0, 0.05f), 0.5).l) > 0.02, "toy: quiet sounds survive");
        s.bits.type = samplerBits;
        s.bits.rate = 8000.0f;
        const auto sampler = render (s, sine (3000.0, 0.3f), 1.0).l;
        s.bits.type = rawBits;
        s.bits.bits = 12.0f;
        const auto raw = render (s, sine (3000.0, 0.3f), 1.0).l;
        s.bits.type = samplerBits;
        const auto filtered = render (s, sine (3000.0, 0.3f), 1.0).l;
        check (level (raw, 5000.0) > 3.0 * level (filtered, 5000.0), "sampler: the images are filtered");
        check (rms (sampler) > 0.05, "sampler: still sounds with few bits");
    }

    void testMp3()
    {
        Settings s;
        s.mp3 = { true, 0, 128.0f, 0.0f, 0.0f, 1.0f };
        const auto good = render (s, sine (1000.0, 0.4f), 1.0).l;
        checkNear (toDb (level (good, 1000.0) / 0.4), 0.0, 1.0, "a sine survives at 128 kbps");

        const auto noisyLevel = [&s] (float kbps, double from, double to)
        {
            s.mp3.kbps = kbps;
            const auto x = render (s, noise (0.3f), 1.0).l;
            double sum = 0.0;
            for (auto hz = from; hz < to; hz += 97.0) sum += level (x, hz);
            return sum;
        };

        check (noisyLevel (16.0f, 8000.0, 12000.0) < 0.05 * noisyLevel (128.0f, 8000.0, 12000.0), "16 kbps loses the treble");
        check (noisyLevel (8.0f, 300.0, 2000.0) > 0.0, "8 kbps still sounds");

        // The two channels go through the middle and the sides.
        Engine engine;
        engine.prepare (sr);
        std::vector<float> l (48000), r (48000);
        for (int i = 0; i < 48000; ++i) l[(std::size_t) i] = sine (440.0, 0.4f) (i);
        s.mp3.kbps = 128.0f;
        engine.process (l.data(), r.data(), 48000, s, {});
        check (level (l, 440.0) > 0.3 && level (r, 440.0) < 0.1, "left stays on the left");

        // Every repetition of an eighth has to be equal to the previous one.
        s.mp3 = { true, 3, 128.0f, 0.0f, 1.0f, 1.0f };
        const auto x = render (s, noise (0.3f), 12.0).l;
        const auto eighth = (std::size_t) (sr / 4.0);
        double longest = 0.0;
        int same = 0;
        for (std::size_t i = 48000; i < x.size(); ++i)
        {
            same = std::abs (x[i] - x[i - eighth]) < 1.0e-6f ? same + 1 : 0;
            longest = std::max (longest, (double) same);
        }
        check (longest > 0.9 * (double) eighth, "skips repeat a whole eighth note");

        double jump = 0.0;
        const auto smoothTone = render (s, sine (200.0, 0.3f), 12.0).l;
        for (std::size_t i = 4800; i < smoothTone.size(); ++i) jump = std::max (jump, (double) std::abs (smoothTone[i] - smoothTone[i - 1]));
        check (jump < 0.03, "skips do not click");
    }

    void testPhone()
    {
        for (int model = landline; model <= amRadio; ++model)
        {
            Settings s;
            s.phone = { true, model, 0.0f, 0.0f, 0.0f, 1.0f };
            const auto middle = level (render (s, sine (1000.0, 0.2f), 1.0).l, 1000.0);
            const auto low = level (render (s, sine (40.0, 0.2f), 1.0).l, 40.0);
            const auto high = level (render (s, sine (9000.0, 0.2f), 1.0).l, 9000.0);
            std::printf ("       model %d: %.1f dB at 1 kHz\n", model, toDb (middle / 0.2));
            check (toDb (low / middle) < -18.0 && toDb (high / middle) < -24.0, "only the middle gets through");
            check (std::abs (toDb (middle / 0.2)) < 9.0, "the volume is reasonable");

            const auto quiet = rms (render (s, silence, 1.0).l);
            s.phone.noise = 1.0f;
            const auto loud = toDb (rms (render (s, silence, 1.0).l));
            check (quiet < 1.0e-6 && loud > -45.0 && loud < -14.0, "static is only heard when asked for");
        }
    }

    void testOutput()
    {
        Settings s;
        s.lowCut = 500.0f;
        s.highCut = 2000.0f;
        check (toDb (level (render (s, sine (60.0, 0.4f), 1.0).l, 60.0) / 0.4) < -30.0, "low cut");
        check (toDb (level (render (s, sine (15000.0, 0.4f), 1.0).l, 15000.0) / 0.4) < -30.0, "high cut");

        s = {};
        s.output = -6.0f;
        checkNear (toDb (level (render (s, sine (1000.0, 0.4f), 1.0).l, 1000.0) / 0.4), -6.0, 0.05, "output volume");

        Engine engine;
        engine.prepare (sr);
        std::vector<float> l (4800, 0.5f), r (4800, -0.5f);
        s = {};
        s.width = 0.0f;
        engine.process (l.data(), r.data(), 4800, s, {});
        check (std::abs (l.back()) < 1.0e-6f && std::abs (r.back()) < 1.0e-6f, "width at 0 is mono");

        // Switching everything on and off in the middle of a slow sine must not click.
        for (int module = 0; module < 6; ++module)
        {
            engine.prepare (sr);
            s = {};
            s.noiseMode = noiseWhilePlaying;
            Transport stopped;
            stopped.playing = false;
            s.phone.mix = 0.0f;
            s.clip.drive = 6.0f;
            s.bits.bits = 14.0f;
            double jump = 0.0;
            float last = 0.0f;

            for (int b = 0; b < 200; ++b)
            {
                bool* const switches[] = { &s.tape.on, &s.vinyl.on, &s.clip.on, &s.bits.on, &s.mp3.on, &s.phone.on };
                *switches[module] = (b / 20) % 2 == 1;
                std::array<float, 512> a, c;
                for (int i = 0; i < 512; ++i) a[(std::size_t) i] = c[(std::size_t) i] = sine (100.0, 0.5f) (b * 512 + i);
                engine.process (a.data(), c.data(), 512, s, stopped);
                for (auto v : a) { jump = std::max (jump, (double) std::abs (v - last)); last = v; }
            }

            check (jump < 0.02, "a switch does not click");
        }
    }

    void testOrder()
    {
        // The latency has to be the same in any order.
        auto s = everythingOn();
        s.mix = 0.0f;
        Settings off;
        bool same = true;

        for (auto order : { Order { 5, 4, 3, 2, 1, 0 }, Order { 4, 0, 2, 1, 5, 3 }, Order { 2, 5, 0, 3, 1, 4 } })
        {
            s.order = off.order = order;
            same = same && largestDifference (render (s, noise (0.5f), 0.2).l, noise (0.5f), 34 + 1024) < 1.0e-6
                        && largestDifference (render (off, noise (0.5f), 0.2).l, noise (0.5f), 34) < 1.0e-6;
        }

        check (same, "the delay does not depend on the order");

        // The phone removes the treble of the dust, but only if it comes later.
        s = {};
        s.vinyl = { true, rpm33, 0.0f, 0.0f, 1.0f, 0.0f };
        s.phone = { true, landline, 0.0f, 0.0f, 0.0f, 1.0f };
        const auto treble = [&s]
        {
            const auto x = render (s, silence, 1.0).l;
            double sum = 0.0;
            for (auto hz = 7000.0; hz < 9000.0; hz += 97.0) sum += level (x, hz);
            return sum;
        };
        const auto before = treble();
        s.order = { 5, 0, 2, 3, 4, 1 };
        check (treble() > 5.0 * before, "the order changes the sound");

        // Moving things while they play goes quiet for a moment, without clicks.
        for (const auto codec : { false, true })
        {
            Engine engine;
            engine.prepare (sr);
            s = {};
            s.clip = { true, softClip, 6.0f, 0.0f, 0.0f, 0.0f };
            s.mp3 = { codec, 0, 128.0f, 0.0f, 0.0f, 1.0f };
            double jump = 0.0;
            float last = 0.0f;
            int quiet = 0;

            for (int b = 0; b < 200; ++b)
            {
                if (b % 40 == 20) std::reverse (s.order.begin(), s.order.end());
                std::array<float, 512> a, c;
                for (int i = 0; i < 512; ++i) a[(std::size_t) i] = c[(std::size_t) i] = sine (100.0, 0.5f) (b * 512 + i);
                engine.process (a.data(), c.data(), 512, s, {});
                for (auto v : a) { if (b > 5) { jump = std::max (jump, (double) std::abs (v - last)); quiet += std::abs (v) < 1.0e-6f ? 1 : 0; } last = v; }
            }

            std::printf ("       each move is silent for %.0f ms\n", quiet / 5.0 / sr * 1000.0);
            check (jump < 0.02 && quiet / 5.0 / sr < 0.04, "changing the order does not click");
        }
    }

    void testAbuse()
    {
        Rng rng (4321);
        bool finite = true;
        double peak = 0.0;

        for (auto rate : { 8000.0, 22050.0, 44100.0, 96000.0, 192000.0, 384000.0 })
        {
            Engine engine;
            engine.prepare (rate);

            for (int b = 0; b < 300; ++b)
            {
                Settings s;
                const auto on = [&rng] { return rng.below (3) > 0; };
                s.tape = { on(), rng.below (3), rng.unit(), rng.unit(), rng.unit(), rng.unit() };
                s.vinyl = { on(), rng.below (3), rng.unit(), rng.unit(), rng.unit(), rng.unit() };
                s.clip = { on(), rng.below (4), rng.range (0.0f, 36.0f), rng.range (-12.0f, 12.0f), rng.range (-12.0f, 12.0f), rng.range (-12.0f, 12.0f) };
                s.bits = { on(), rng.below (3), rng.range (1.0f, 16.0f), rng.range (200.0f, 48000.0f), rng.unit(), rng.unit() };
                s.mp3 = { on(), rng.below (5), rng.range (8.0f, 128.0f), rng.unit(), rng.unit(), rng.unit() };
                s.phone = { on(), rng.below (5), rng.unit(), rng.unit(), rng.unit(), rng.unit() };
                s.lowCut = rng.range (20.0f, 2000.0f);
                s.highCut = rng.range (500.0f, 20000.0f);
                s.width = rng.range (0.0f, 2.0f);
                s.noiseMode = rng.below (3);
                for (int i = moduleCount - 1; i > 0; --i) std::swap (s.order[(std::size_t) i], s.order[(std::size_t) rng.below (i + 1)]);

                Transport t { on(), rng.range (0.0f, 400.0f), rng.range (-10.0f, 1000.0f), on() };
                std::vector<float> l ((std::size_t) rng.below (1500)), r (l.size());

                for (std::size_t i = 0; i < l.size(); ++i)
                {
                    l[i] = rng.bipolar();
                    r[i] = b % 10 == 0 && i % 50 == 0 ? std::numeric_limits<float>::quiet_NaN()
                         : b % 10 == 1 && i % 50 == 0 ? std::numeric_limits<float>::infinity() : rng.bipolar();
                }

                engine.process (l.data(), r.data(), (int) l.size(), s, t);

                for (std::size_t i = 0; i < l.size(); ++i)
                {
                    finite = finite && std::isfinite (l[i]) && std::isfinite (r[i]);
                    peak = std::max ({ peak, (double) std::abs (l[i]), (double) std::abs (r[i]) });
                }
            }
        }

        std::printf ("       largest peak: %.1f dB\n", toDb (peak));
        check (finite, "nothing breaks with random settings and broken input");
        check (peak < 30.0, "nothing explodes");

        auto s = everythingOn();
        const auto a = render (s, noise (0.3f), 2.0, {}, 512).l, b = render (s, noise (0.3f), 2.0, {}, 64).l;
        check (a == b, "the size of the blocks does not change the sound");
    }
}

int main (int count, char** arguments)
{
    const std::pair<const char*, void (*)()> groups[] = {
        { "latency", testLatency }, { "tape", testTape }, { "vinyl", testVinyl }, { "clip", testClip }, { "bits", testBits },
        { "mp3", testMp3 }, { "phone", testPhone }, { "output", testOutput }, { "order", testOrder }, { "abuse", testAbuse } };

    for (auto& [name, run] : groups)
        if (count < 2 || std::strcmp (arguments[1], name) == 0)
        {
            std::printf ("%s\n", name);
            run();
        }

    std::printf ("%d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
