#pragma once

#include "Canvas.h"

/** Everything that is drawn and moves. The areas are in the units of the window. */
namespace doodles
{
    constexpr float width = 232.0f, height = 94.0f;             // of each module's drawing
    constexpr float feyWidth = 216.0f, feyHeight = 452.0f;

    /** Drawings are redrawn with another seed a few times per second, so that the lines are never still. */
    constexpr int seedsPerDrawing = 3;

    /** The drawing of a module (0 to 5, in the order of the audio). When it is off, it is only an outline. */
    void drawModule (Canvas&, int module, bool on, double seconds);

    enum class Mood { asleep, awake, shocked };

    /** The fairy. "level" goes from 0 to 1. */
    void drawFey (Canvas&, Mood, float level, double seconds);

    void drawLogo (Canvas&, Point position);
    void drawDie (Canvas&, juce::Rectangle<float>);
    void drawUndo (Canvas&, juce::Rectangle<float>);
    void drawArrow (Canvas&, Point from, Point to);
}
