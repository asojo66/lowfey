#include "Presets.h"

namespace presets
{
    const std::vector<Preset>& getAll()
    {
        // Tape and vinyl are on by default, so the others switch them off when they do not want them.
        static const std::vector<Preset> all {
            { "nothing at all", { { "tape_on", 0 }, { "vinyl_on", 0 } } },
            { "bedroom beats", {} },
            { "sunday mixtape", { { "vinyl_on", 0 }, { "tape_wow", 0.45f }, { "tape_flutter", 0.4f }, { "tape_age", 0.55f }, { "tape_dropouts", 0.15f }, { "clip_on", 1 }, { "clip_shape", 1 }, { "clip_drive", 6 }, { "clip_low", 2 } } },
            { "dusty 45", { { "tape_wow", 0.15f }, { "tape_flutter", 0.1f }, { "tape_age", 0.2f }, { "vinyl_speed", 1 }, { "vinyl_crackle", 0.6f }, { "vinyl_scratches", 0.4f }, { "vinyl_dust", 0.5f }, { "vinyl_rumble", 0.25f }, { "high_cut", 11000 } } },
            { "great grandma", { { "tape_wow", 0.5f }, { "tape_flutter", 0.3f }, { "tape_age", 0.4f }, { "vinyl_speed", 2 }, { "vinyl_crackle", 0.7f }, { "vinyl_scratches", 0.55f }, { "vinyl_dust", 0.7f }, { "vinyl_rumble", 0.3f } } },
            { "12 bit sampler", { { "vinyl_on", 0 }, { "tape_type", 0 }, { "tape_wow", 0.1f }, { "tape_flutter", 0.1f }, { "clip_on", 1 }, { "clip_drive", 8 }, { "clip_low", 3 }, { "clip_high", 2 }, { "bits_on", 1 }, { "bits_type", 1 }, { "bits_bits", 10 }, { "bits_rate", 26000 } } },
            { "game cartridge", { { "tape_on", 0 }, { "vinyl_on", 0 }, { "bits_on", 1 }, { "bits_type", 2 }, { "bits_bits", 3 }, { "bits_rate", 9000 }, { "width", 0.5f } } },
            { "robot cough", { { "tape_on", 0 }, { "vinyl_on", 0 }, { "bits_on", 1 }, { "bits_bits", 5 }, { "bits_rate", 1800 }, { "bits_jitter", 0.35f }, { "clip_on", 1 }, { "clip_shape", 3 }, { "clip_drive", 14 }, { "bits_mix", 0.8f } } },
            { "blown speaker", { { "vinyl_on", 0 }, { "tape_age", 0.5f }, { "clip_on", 1 }, { "clip_shape", 1 }, { "clip_drive", 26 }, { "clip_low", 5 }, { "clip_mid", 3 }, { "clip_high", -4 }, { "high_cut", 7000 } } },
            { "loud but polite", { { "tape_on", 0 }, { "vinyl_on", 0 }, { "clip_on", 1 }, { "clip_drive", 10 }, { "clip_low", 2.5f }, { "clip_mid", -1.5f }, { "clip_high", 2 } } },
            { "downloaded overnight", { { "tape_on", 0 }, { "vinyl_on", 0 }, { "mp3_on", 1 }, { "mp3_kbps", 40 }, { "mp3_swirl", 0.25f } } },
            { "video call", { { "tape_on", 0 }, { "vinyl_on", 0 }, { "mp3_on", 1 }, { "mp3_kbps", 12 }, { "mp3_swirl", 0.6f }, { "mp3_skip", 0.35f }, { "phone_on", 1 }, { "phone_model", 1 }, { "phone_grit", 0.5f }, { "phone_mix", 0.6f } } },
            { "stuck cd", { { "tape_on", 0 }, { "vinyl_on", 0 }, { "mp3_on", 1 }, { "mp3_grid", 2 }, { "mp3_kbps", 128 }, { "mp3_swirl", 0 }, { "mp3_skip", 0.5f } } },
            { "answering machine", { { "vinyl_on", 0 }, { "tape_type", 2 }, { "tape_wow", 0.4f }, { "tape_flutter", 0.5f }, { "tape_age", 0.45f }, { "phone_on", 1 }, { "phone_grit", 0.3f }, { "phone_noise", 0.3f } } },
            { "trucker", { { "tape_on", 0 }, { "vinyl_on", 0 }, { "phone_on", 1 }, { "phone_model", 2 }, { "phone_grit", 0.6f }, { "phone_noise", 0.55f } } },
            { "protest", { { "tape_on", 0 }, { "vinyl_on", 0 }, { "phone_on", 1 }, { "phone_model", 3 }, { "phone_grit", 0.5f }, { "phone_noise", 0.1f } } },
            { "radio at 3 am", { { "tape_wow", 0.35f }, { "tape_age", 0.3f }, { "vinyl_crackle", 0.2f }, { "vinyl_scratches", 0 }, { "phone_on", 1 }, { "phone_model", 4 }, { "phone_tiny", 0 }, { "phone_grit", 0.2f }, { "phone_noise", 0.4f }, { "phone_mix", 0.85f } } },
            { "haunted dictaphone", { { "tape_type", 2 }, { "tape_wow", 0.9f }, { "tape_flutter", 0.6f }, { "tape_age", 0.7f }, { "tape_dropouts", 0.7f }, { "vinyl_crackle", 0.25f }, { "mp3_on", 1 }, { "mp3_kbps", 16 }, { "mp3_swirl", 0.8f }, { "mp3_mix", 0.5f } } } };

        return all;
    }

    Snapshot take (const juce::AudioProcessor& processor)
    {
        Snapshot values;
        for (auto* p : processor.getParameters()) values.push_back (p->getValue());
        return values;
    }

    void restore (juce::AudioProcessor& processor, const Snapshot& values)
    {
        auto& all = processor.getParameters();

        for (int i = 0; i < all.size() && i < (int) values.size(); ++i)
        {
            auto* p = all[i];
            const auto v = values[(std::size_t) i];
            if (juce::approximatelyEqual (p->getValue(), v)) continue;
            p->beginChangeGesture();
            p->setValueNotifyingHost (v);
            p->endChangeGesture();
        }
    }

    namespace
    {
        juce::String getID (const juce::AudioProcessorParameter* p)
        {
            const auto* withID = dynamic_cast<const juce::AudioProcessorParameterWithID*> (p);
            return withID != nullptr ? withID->paramID : juce::String();
        }
    }

    void apply (juce::AudioProcessor& processor, const Preset& preset)
    {
        auto values = take (processor);
        auto& all = processor.getParameters();

        for (int i = 0; i < all.size(); ++i)
        {
            const auto id = getID (all[i]);
            if (id == "bypass" || id == "noise_mode") continue;
            values[(std::size_t) i] = all[i]->getDefaultValue();

            for (auto& [name, value] : preset.values)
                if (id == name) values[(std::size_t) i] = dynamic_cast<juce::RangedAudioParameter*> (all[i])->convertTo0to1 (value);
        }

        restore (processor, values);
    }

    void randomise (juce::AudioProcessor& processor, juce::Random& random)
    {
        auto values = take (processor);
        auto& all = processor.getParameters();
        const auto forced = random.nextInt (6);     // At least one module has to be on.
        int module = -1;

        for (int i = 0; i < all.size(); ++i)
        {
            const auto id = getID (all[i]);
            auto& v = values[(std::size_t) i];

            if (id == "input") break;               // The modules come first.

            if (id.endsWith ("_on"))                v = ++module == forced || random.nextFloat() < 0.4f ? 1.0f : 0.0f;
            else if (id.endsWith ("_mix"))          v = 0.4f + 0.6f * random.nextFloat();
            else if (all[i]->isDiscrete())          v = random.nextFloat();
            else if (id == "bits_bits" || id == "bits_rate" || id == "mp3_kbps")    v = 0.15f + 0.8f * random.nextFloat();
            else if (id.startsWith ("clip_"))       v = 0.2f + 0.6f * random.nextFloat();
            else                                    v = random.nextFloat() * random.nextFloat();
        }

        restore (processor, values);
    }
}
