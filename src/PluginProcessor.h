#pragma once

#include "Parameters.h"
#include "Presets.h"
#include "dsp/Engine.h"

class LowfeyProcessor : public juce::AudioProcessor,
                        private juce::AsyncUpdater,
                        private juce::AudioProcessorValueTreeState::Listener
{
public:
    LowfeyProcessor();
    ~LowfeyProcessor() override;

    void prepareToPlay (double sampleRate, int longestBlock) override;
    void releaseResources() override {}
    void reset() override                                               { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorParameter* getBypassParameter() const override  { return parameters.getParameter ("bypass"); }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                                     { return true; }

    const juce::String getName() const override                         { return JucePlugin_Name; }
    bool acceptsMidi() const override                                   { return false; }
    bool producesMidi() const override                                  { return false; }
    double getTailLengthSeconds() const override                        { return 0.5; }

    // Hosts mix up their own programs with ours, so the presets are only in the editor.
    int getNumPrograms() override                                       { return 1; }
    int getCurrentProgram() override                                    { return 0; }
    void setCurrentProgram (int) override                               {}
    const juce::String getProgramName (int) override                    { return "Default"; }
    void changeProgramName (int, const juce::String&) override          {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // For the editor, from the message thread.
    void loadPreset (int index);
    void throwDice();
    void undo();
    lowfey::Order getOrder() const                                      { return unpack (packedOrder); }
    void changeOrder (const lowfey::Order&);
    bool canUndo() const                                                { return ! undoValues.empty(); }
    juce::String getPresetName() const                                  { return parameters.state.getProperty ("preset", "bedroom beats").toString(); }
    float getEditorScale() const                                        { return (float) parameters.state.getProperty ("scale", 1.0); }
    void setEditorScale (float s)                                       { parameters.state.setProperty ("scale", s, nullptr); }

    /** The highest level since the last call. */
    float takePeak()                                                    { return peak.exchange (0.0f); }

    juce::AudioProcessorValueTreeState parameters;

private:
    void run (juce::AudioBuffer<float>&, bool bypassed);
    void rememberForUndo();
    void setOrder (const lowfey::Order&);

    /** The order fits in a number, so that the audio thread never sees half of a change. */
    static std::uint32_t pack (const lowfey::Order&);
    static lowfey::Order unpack (std::uint32_t);

    void handleAsyncUpdate() override;
    void parameterChanged (const juce::String&, float) override         { triggerAsyncUpdate(); }

    params::Reader reader;
    lowfey::Engine engine;
    std::vector<float> spare;       // The right channel, when there is only one.
    std::atomic<float> peak { 0.0f };
    std::atomic<bool> prepared { false };
    std::atomic<std::uint32_t> packedOrder { pack (lowfey::defaultOrder) };
    presets::Snapshot undoValues;
    lowfey::Order undoOrder = lowfey::defaultOrder;
    juce::String undoName;
    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowfeyProcessor)
};
