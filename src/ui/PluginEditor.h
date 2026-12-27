#pragma once

#include "../PluginProcessor.h"
#include "Controls.h"

class LowfeyEditor : public juce::AudioProcessorEditor,
                     private juce::Timer
{
public:
    static constexpr int width = 1080, height = 684;

    explicit LowfeyEditor (LowfeyProcessor&);
    ~LowfeyEditor() override;

    void paint (juce::Graphics& g) override     { g.fillAll (ink::white); }
    void resized() override;

    /** Moves the drawings to a moment, as the timer does. For the screenshots and the tests. */
    void showMoment (double seconds, float level);

private:
    /** A part of the window that is only a drawing. */
    struct Drawing : juce::Component
    {
        std::function<void (Canvas&)> draw;
        int seed = 1;
        void paint (juce::Graphics& g) override     { Canvas::paint (g, getLocalBounds().toFloat(), seed, draw); }
    };

    void timerCallback() override;
    void updateFromProcessor();
    void animate();
    void updateSpeech();
    juce::String findSpeech();
    void showPresets();
    void stepPreset (int direction);

    /** Moves the panels to their places, except the one that is being dragged. */
    void placeModules();
    void makeRoomFor (const ModulePanel&);

    void drawPage (Canvas&) const;
    void drawBubble (Canvas&) const;

    LowfeyProcessor& processor;
    PaintLookAndFeel lookAndFeel;

    juce::Component page;           // Everything is inside, and it is what gets scaled.
    Drawing backdrop, fey, bubble;
    DrawnButton presetButton, previousButton, nextButton, dieButton, undoButton;
    juce::OwnedArray<ModulePanel> modules;
    lowfey::Order order;            // the one on screen, which changes before the real one while a panel is dragged
    juce::OwnedArray<Knob> globals;
    Choice noiseMode;

    double time = 0.0, lastSound = -100.0, lastClip = -100.0;
    float level = 0.0f;
    int ticks = 0;
    bool couldUndo = false;
    juce::String speech, presetName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowfeyEditor)
};
