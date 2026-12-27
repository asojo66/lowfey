#pragma once

#include "Canvas.h"

/** An alphabet drawn by hand, stroke by stroke. There are no capitals: they are written small. */
namespace handwriting
{
    struct Glyph
    {
        float width = 3.0f;
        std::vector<Points> strokes;
    };

    constexpr float capitalHeight = 8.0f, gap = 1.35f;

    const Glyph& getGlyph (juce::juce_wchar);
}
