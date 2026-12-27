#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace presets
{
    struct Preset
    {
        const char* name;
        struct Value { const char* id; float value; };
        std::vector<Value> values;      // in the units of each parameter. The rest take their default.
    };

    const std::vector<Preset>& getAll();

    /** Values from 0 to 1 for every parameter, in order. */
    using Snapshot = std::vector<float>;
    Snapshot take (const juce::AudioProcessor&);
    void restore (juce::AudioProcessor&, const Snapshot&);

    void apply (juce::AudioProcessor&, const Preset&);

    /** Throws the dice for every module. The volumes, the mix and the noise mode are left alone. */
    void randomise (juce::AudioProcessor&, juce::Random&);
}
