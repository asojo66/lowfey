#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

using Point = juce::Point<float>;
using Points = std::vector<Point>;

namespace ink
{
    const juce::Colour none (0x00000000), black (0xff000000), white (0xffffffff), grey (0xffc3c3c3), darkGrey (0xff7f7f7f), red (0xffed1c24);
}

/** A drawing made with an old paint program and a mouse: brushes without soft edges and a hand that shakes.
    Coordinates are in the units of the window, whatever the zoom is. */
class Canvas
{
public:
    /** Creates a canvas of that size, draws on it and puts it in the graphics context, with one big pixel for each pixel of
        the drawing. Another seed makes the hand shake in another way. */
    static void paint (juce::Graphics&, juce::Rectangle<float> area, int seed, const std::function<void (Canvas&)>&);

    Canvas (float width, float height, float pixelsPerUnit, int seed);

    // The brush
    juce::Colour ink = ink::black;
    float thickness = 2.4f;
    float shake = 0.8f;                 // how far the hand goes from where it wanted to
    juce::AffineTransform transform;

    void line (Point a, Point b);
    void curve (const Points&);                                     // goes through every point. Repeat one to make a corner.
    void blob (const Points&, juce::Colour fill);                   // the same, but closed
    void polygon (const Points&, juce::Colour fill);                // with straight sides
    void ellipse (Point centre, float rx, float ry, juce::Colour fill);
    void arc (Point centre, float radius, float from, float to);    // clockwise from the top, in radians
    void rectangle (juce::Rectangle<float>, juce::Colour fill);
    void scribble (juce::Rectangle<float>, float gap);              // fills it as someone in a hurry would
    void spray (Point centre, float radius, int dots);

    /** Writes by hand. "size" is the height of a capital letter, and y is the line on which the text stands. */
    void write (const juce::String&, Point position, float size, juce::Justification = juce::Justification::left);
    static float getTextWidth (const juce::String&, float size);

    juce::Image toImage() const;

private:
    Points smooth (const Points&, bool closed) const;
    Points straight (const Points&, bool closed) const;
    void trace (Points path, bool closed, juce::Colour fill);       // shakes the path, fills it and goes over it with the brush
    void drag (Point from, Point to);
    void dot (int x, int y);
    void fill (const Points&, juce::Colour);
    void set (int x, int y, juce::Colour c)
    {
        if (juce::isPositiveAndBelow (x, width) && juce::isPositiveAndBelow (y, height))
            pixels[(size_t) (y * width + x)] = c.getPixelARGB();
    }

    const int width, height;
    const float scale;
    std::uint32_t seed;
    std::vector<juce::PixelARGB> pixels;
};
