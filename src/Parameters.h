#pragma once

#include "dsp/Settings.h"

#include <juce_audio_processors/juce_audio_processors.h>

/** What the editor needs to know about a parameter. The ids are saved in projects, so they must never change. */
struct ParameterInfo
{
    const char* id;
    const char* name;       // what the DAW shows
    const char* label;      // what is written under the knob
    const char* hint;       // what lowfey says about it
};

namespace params
{
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    const ParameterInfo& getInfo (const juce::String& id);

    /** For saving the order of the modules. What is not a valid order becomes the default one. */
    juce::String orderToText (const lowfey::Order&);
    lowfey::Order orderFromText (const juce::String&);

    /** The modules in their default order, and their parameters: the switch, the choice and four knobs. */
    struct Module { const char* title; std::array<const char*, 6> ids; };
    const std::array<Module, 6>& getModules();

    /** Reads the parameters from the audio thread. */
    class Reader
    {
    public:
        explicit Reader (juce::AudioProcessorValueTreeState&);
        lowfey::Settings read() const;

    private:
        std::vector<std::atomic<float>*> values;
    };
}
