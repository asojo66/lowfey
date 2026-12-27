#include "Parameters.h"

namespace params
{
    namespace
    {
        enum class Kind { toggle, choice, percent, decibels, hertz, bits, kbps };

        struct Definition
        {
            ParameterInfo info;
            Kind kind;
            float initial, low = 0.0f, high = 1.0f;
            juce::StringArray choices {};
        };

        const std::vector<Definition>& getDefinitions()
        {
            using enum Kind;

            static const std::vector<Definition> definitions {
                { { "tape_on", "Tape", "tape", "wobbly tape. it stretches, it rusts, we love it" }, toggle, 1 },
                { { "tape_type", "Tape Type", "type", "reel is posh. dictaphone is a crime scene" }, choice, 1, 0, 0, { "Reel", "Cassette", "Dictaphone" } },
                { { "tape_wow", "Tape Wow", "wow", "slow pitch drift, like a tired motor" }, percent, 0.3f },
                { { "tape_flutter", "Tape Flutter", "flutter", "fast little shakes of the pitch" }, percent, 0.25f },
                { { "tape_age", "Tape Age", "age", "less treble, more fuzz, more hiss" }, percent, 0.35f },
                { { "tape_dropouts", "Tape Dropouts", "holes", "bits of tape that are just gone" }, percent, 0.0f },

                { { "vinyl_on", "Vinyl", "vinyl", "dust and scratches from a record nobody cleaned" }, toggle, 1 },
                { { "vinyl_speed", "Vinyl Speed", "speed", "how often scratches come back. 78 is your great grandma's" }, choice, 0, 0, 0, { "33 rpm", "45 rpm", "78 rpm" } },
                { { "vinyl_crackle", "Vinyl Crackle", "crackle", "campfire noises" }, percent, 0.35f },
                { { "vinyl_scratches", "Vinyl Scratches", "scratch", "pops that come back on every turn" }, percent, 0.15f },
                { { "vinyl_dust", "Vinyl Dust", "dust", "a soft hiss, like rain far away" }, percent, 0.3f },
                { { "vinyl_rumble", "Vinyl Rumble", "rumble", "the motor under the table. mind your subwoofer" }, percent, 0.1f },

                { { "clip_on", "Clip", "clip", "breaks the speaker, but nicely" }, toggle, 0 },
                { { "clip_shape", "Clip Shape", "shape", "soft is warm, tube is fat, hard is hard, fold is a mess" }, choice, 0, 0, 0, { "Soft", "Tube", "Hard", "Fold" } },
                { { "clip_drive", "Clip Drive", "drive", "more. the volume stays the same, the damage does not" }, decibels, 12.0f, 0.0f, 36.0f },
                { { "clip_low", "Clip Low", "low", "how much the bass breaks up" }, decibels, 0.0f, -12.0f, 12.0f },
                { { "clip_mid", "Clip Mid", "mid", "how much the middle breaks up" }, decibels, 0.0f, -12.0f, 12.0f },
                { { "clip_high", "Clip High", "high", "how much the treble breaks up" }, decibels, 0.0f, -12.0f, 12.0f },

                { { "bits_on", "Bits", "bits", "fewer numbers, more character" }, toggle, 0 },
                { { "bits_type", "Bits Type", "chip", "raw is rude, sampler is round, toy never shuts up" }, choice, 0, 0, 0, { "Raw", "Sampler", "Toy" } },
                { { "bits_bits", "Bits Depth", "bits", "how many steps the sound can stand on" }, bits, 8.0f, 1.0f, 16.0f },
                { { "bits_rate", "Bits Rate", "rate", "samples per second. go low, find robots" }, hertz, 12000.0f, 200.0f, 48000.0f },
                { { "bits_jitter", "Bits Jitter", "jitter", "a clock that cannot count" }, percent, 0.0f },
                { { "bits_mix", "Bits Mix", "mix", "blend it with what came in" }, percent, 1.0f },

                { { "mp3_on", "MP3", "mp3", "downloaded in 2003. took all night. adds some latency" }, toggle, 0 },
                { { "mp3_grid", "MP3 Skip Length", "skips", "how long a skip is: whatever, or in time with the song" }, choice, 0, 0, 0, { "Free", "1/32", "1/16", "1/8", "1/4" } },
                { { "mp3_kbps", "MP3 Bit Rate", "kbps", "under 32 it starts talking under water" }, kbps, 32.0f, 8.0f, 128.0f },
                { { "mp3_swirl", "MP3 Swirl", "swirl", "the codec changes its mind all the time" }, percent, 0.2f },
                { { "mp3_skip", "MP3 Skip", "skip", "the player gets st-st-st-stuck" }, percent, 0.0f },
                { { "mp3_mix", "MP3 Mix", "mix", "blend it with what came in" }, percent, 1.0f },

                { { "phone_on", "Phone", "phone", "hello? hello?? you are breaking up" }, toggle, 0 },
                { { "phone_model", "Phone Model", "model", "five terrible loudspeakers" }, choice, 0, 0, 0, { "Landline", "Mobile", "Walkie", "Megaphone", "AM radio" } },
                { { "phone_tiny", "Phone Tiny", "tiny", "makes the speaker even smaller" }, percent, 0.2f },
                { { "phone_grit", "Phone Grit", "grit", "shouting into it. mobiles lose words too" }, percent, 0.3f },
                { { "phone_noise", "Phone Static", "static", "noise on the line" }, percent, 0.2f },
                { { "phone_mix", "Phone Mix", "mix", "blend it with what came in" }, percent, 1.0f },

                { { "input", "Input", "in", "volume going in. pushes tape and clip harder" }, decibels, 0.0f, -24.0f, 24.0f },
                { { "low_cut", "Low Cut", "lo cut", "takes the bottom away" }, hertz, 20.0f, 20.0f, 2000.0f },
                { { "high_cut", "High Cut", "hi cut", "takes the top away. instant blanket" }, hertz, 20000.0f, 500.0f, 20000.0f },
                { { "width", "Width", "width", "0 is mono, 100 is normal, 200 is too much" }, percent, 1.0f, 0.0f, 2.0f },
                { { "mix", "Mix", "mix", "all the way left is your original sound. boring" }, percent, 1.0f },
                { { "output", "Output", "out", "volume going out" }, decibels, 0.0f, -24.0f, 24.0f },
                { { "noise_mode", "Noise", "noise", "when crackle, hiss and static are heard" }, choice, 1, 0, 0, { "Always", "While playing", "With sound" } },
                { { "bypass", "Bypass", "bypass", "" }, toggle, 0 } };

            return definitions;
        }

        juce::String toText (Kind kind, float v)
        {
            switch (kind)
            {
                case Kind::percent:     return juce::String (juce::roundToInt (v * 100.0f)) + "%";
                case Kind::decibels:    return (v >= 0.05f ? "+" : "") + juce::String (std::abs (v) < 0.05f ? 0.0f : v, 1) + " dB";
                case Kind::hertz:       return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v / 1000.0f, v < 9995.0f ? 2 : 1) + " kHz";
                case Kind::bits:        return juce::String (v, 1) + " bits";
                case Kind::kbps:        return juce::String (juce::roundToInt (v)) + " kbps";
                case Kind::toggle:
                case Kind::choice:      break;
            }

            return juce::String (v);
        }

        float fromText (Kind kind, const juce::String& text)
        {
            const auto v = text.replaceCharacter (',', '.').getFloatValue();
            if (kind == Kind::percent) return v / 100.0f;
            if (kind == Kind::hertz && text.containsIgnoreCase ("k")) return v * 1000.0f;
            return v;
        }

        std::unique_ptr<juce::RangedAudioParameter> create (const Definition& d)
        {
            const juce::ParameterID id (d.info.id, 1);

            if (d.kind == Kind::toggle) return std::make_unique<juce::AudioParameterBool> (id, d.info.name, d.initial > 0.5f);
            if (d.kind == Kind::choice) return std::make_unique<juce::AudioParameterChoice> (id, d.info.name, d.choices, (int) d.initial);

            juce::NormalisableRange<float> range (d.low, d.high);

            // Every octave takes the same part of the knob.
            if (d.kind == Kind::hertz || d.kind == Kind::kbps)
                range = { d.low, d.high,
                          [] (float lo, float hi, float x) { return lo * std::pow (hi / lo, x); },
                          [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); },
                          [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, v); } };

            return std::make_unique<juce::AudioParameterFloat> (id, d.info.name, range, d.initial, juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([kind = d.kind] (float v, int) { return toText (kind, v); })
                .withValueFromStringFunction ([kind = d.kind] (const juce::String& t) { return fromText (kind, t); }));
        }
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (auto& d : getDefinitions()) layout.add (create (d));
        return layout;
    }

    const ParameterInfo& getInfo (const juce::String& id)
    {
        for (auto& d : getDefinitions())
            if (id == d.info.id) return d.info;

        jassertfalse;
        return getDefinitions().front().info;
    }

    const std::array<Module, 6>& getModules()
    {
        static const std::array<Module, 6> modules { {
            { "tape",  { "tape_on", "tape_type", "tape_wow", "tape_flutter", "tape_age", "tape_dropouts" } },
            { "vinyl", { "vinyl_on", "vinyl_speed", "vinyl_crackle", "vinyl_scratches", "vinyl_dust", "vinyl_rumble" } },
            { "clip",  { "clip_on", "clip_shape", "clip_drive", "clip_low", "clip_mid", "clip_high" } },
            { "bits",  { "bits_on", "bits_type", "bits_bits", "bits_rate", "bits_jitter", "bits_mix" } },
            { "mp3",   { "mp3_on", "mp3_grid", "mp3_kbps", "mp3_swirl", "mp3_skip", "mp3_mix" } },
            { "phone", { "phone_on", "phone_model", "phone_tiny", "phone_grit", "phone_noise", "phone_mix" } } } };
        return modules;
    }

    juce::String orderToText (const lowfey::Order& order)
    {
        juce::StringArray names;
        for (const auto module : order) names.add (getModules()[(size_t) module].title);
        return names.joinIntoString (" ");
    }

    lowfey::Order orderFromText (const juce::String& text)
    {
        const auto names = juce::StringArray::fromTokens (text, " ", "");
        if (names.size() != lowfey::moduleCount) return lowfey::defaultOrder;

        lowfey::Order order {};

        for (int module = 0; module < lowfey::moduleCount; ++module)
        {
            const auto position = names.indexOf (getModules()[(size_t) module].title);
            if (position < 0) return lowfey::defaultOrder;
            order[(size_t) position] = module;
        }

        return order;
    }

    Reader::Reader (juce::AudioProcessorValueTreeState& state)
    {
        for (auto& d : getDefinitions()) values.push_back (state.getRawParameterValue (d.info.id));
    }

    lowfey::Settings Reader::read() const
    {
        // In the same order as the definitions.
        auto next = values.begin();
        const auto number = [&next] { return (*next++)->load (std::memory_order_relaxed); };
        const auto module = [&number] (auto& m, auto& choice, auto& a, auto& b, auto& c, auto& d)
        {
            m.on = number() > 0.5f;
            choice = (int) number();
            a = number();  b = number();  c = number();  d = number();
        };

        lowfey::Settings s;
        module (s.tape, s.tape.type, s.tape.wow, s.tape.flutter, s.tape.age, s.tape.dropouts);
        module (s.vinyl, s.vinyl.speed, s.vinyl.crackle, s.vinyl.scratches, s.vinyl.dust, s.vinyl.rumble);
        module (s.clip, s.clip.shape, s.clip.drive, s.clip.low, s.clip.mid, s.clip.high);
        module (s.bits, s.bits.type, s.bits.bits, s.bits.rate, s.bits.jitter, s.bits.mix);
        module (s.mp3, s.mp3.grid, s.mp3.kbps, s.mp3.swirl, s.mp3.skip, s.mp3.mix);
        module (s.phone, s.phone.model, s.phone.tiny, s.phone.grit, s.phone.noise, s.phone.mix);
        s.input = number();
        s.lowCut = number();
        s.highCut = number();
        s.width = number();
        s.mix = number();
        s.output = number();
        s.noiseMode = (int) number();
        s.bypass = number() > 0.5f;
        return s;
    }
}
