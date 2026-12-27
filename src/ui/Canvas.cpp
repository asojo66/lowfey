#include "Canvas.h"
#include "Handwriting.h"

namespace
{
    std::uint32_t hash (std::uint32_t x)
    {
        x = (x ^ (x >> 16)) * 0x45d9f3bu;
        x = (x ^ (x >> 16)) * 0x45d9f3bu;
        return x ^ (x >> 16);
    }

    /** Smooth noise between -1 and 1. */
    float noise (std::uint32_t seed, float x)
    {
        const auto whole = std::floor (x);
        const auto at = [&] (float n) { return (float) (hash (seed + (std::uint32_t) (int) n * 7919u) & 0xffff) / 32767.5f - 1.0f; };
        const auto t = x - whole;
        return at (whole) + (at (whole + 1.0f) - at (whole)) * t * t * (3.0f - 2.0f * t);
    }
}

void Canvas::paint (juce::Graphics& g, juce::Rectangle<float> area, int seed, const std::function<void (Canvas&)>& draw)
{
    // On dense screens each pixel of the drawing takes several real ones, always a whole number.
    const auto density = g.getInternalContext().getPhysicalPixelScaleFactor();
    const auto pixelsPerUnit = density / std::max (1.0f, std::floor (density + 0.25f));

    Canvas canvas (area.getWidth(), area.getHeight(), pixelsPerUnit, seed);
    draw (canvas);

    const juce::Graphics::ScopedSaveState state (g);
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
    g.setOpacity (1.0f);
    g.drawImageTransformed (canvas.toImage(), juce::AffineTransform::scale (1.0f / pixelsPerUnit).translated (area.getPosition()));
}

Canvas::Canvas (float w, float h, float pixelsPerUnit, int s)
    : width (juce::jmax (1, (int) std::ceil (w * pixelsPerUnit))), height (juce::jmax (1, (int) std::ceil (h * pixelsPerUnit))),
      scale (pixelsPerUnit), seed (hash ((std::uint32_t) s + 1u)), pixels ((size_t) (width * height))
{
}

juce::Image Canvas::toImage() const
{
    juce::Image image (juce::Image::ARGB, width, height, false, juce::SoftwareImageType());

    {
        const juce::Image::BitmapData data (image, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < height; ++y)
            std::copy_n (pixels.data() + y * width, width, reinterpret_cast<juce::PixelARGB*> (data.getLinePointer (y)));
    }

    return juce::NativeImageType().convert (image);
}

//==============================================================================
void Canvas::line (Point a, Point b)                            { trace (straight ({ a, b }, false), false, ink::none); }
void Canvas::curve (const Points& p)                            { trace (smooth (p, false), false, ink::none); }
void Canvas::blob (const Points& p, juce::Colour f)             { trace (smooth (p, true), true, f); }
void Canvas::polygon (const Points& p, juce::Colour f)          { trace (straight (p, true), true, f); }

void Canvas::ellipse (Point centre, float rx, float ry, juce::Colour f)
{
    Points p;
    for (int i = 0; i < 48; ++i)
    {
        const auto a = juce::MathConstants<float>::twoPi * (float) i / 48.0f;
        p.push_back (centre + Point (rx * std::sin (a), -ry * std::cos (a)));
    }
    trace (straight (p, true), true, f);
}

void Canvas::arc (Point centre, float radius, float from, float to)
{
    const auto steps = 2 + (int) (std::abs (to - from) * radius / 3.0f);
    Points p;
    for (int i = 0; i <= steps; ++i) p.push_back (centre.getPointOnCircumference (radius, from + (to - from) * (float) i / (float) steps));
    trace (std::move (p), false, ink::none);
}

void Canvas::rectangle (juce::Rectangle<float> r, juce::Colour f)
{
    polygon ({ r.getTopLeft(), r.getTopRight(), r.getBottomRight(), r.getBottomLeft() }, f);
}

void Canvas::scribble (juce::Rectangle<float> r, float gap)
{
    Points p;
    auto right = false;

    for (auto y = r.getY(); y <= r.getBottom(); y += gap, right = ! right)
        p.push_back ({ right ? r.getRight() : r.getX(), y });

    if (p.size() > 1) trace (straight (p, false), false, ink::none);
}

void Canvas::spray (Point centre, float radius, int dots)
{
    for (int i = 0; i < dots; ++i)
    {
        const auto h = hash (seed + (std::uint32_t) i * 31u);
        const auto p = centre.getPointOnCircumference (radius * std::sqrt ((float) (h & 0xfff) / 4095.0f), (float) (h >> 12) * 0.01f)
                             .transformedBy (transform) * scale;
        set (juce::roundToInt (p.x), juce::roundToInt (p.y), ink);
    }

    seed = hash (seed);
}

//==============================================================================
void Canvas::write (const juce::String& text, Point position, float size, juce::Justification justification)
{
    const auto textWidth = getTextWidth (text, size);
    if (justification.testFlags (juce::Justification::horizontallyCentred)) position.x -= textWidth * 0.5f;
    if (justification.testFlags (juce::Justification::right))               position.x -= textWidth;

    const auto page = transform;
    const juce::ScopedValueSetter<float> oldShake (shake, juce::jmin (shake, size * 0.022f));
    const auto unit = size / handwriting::capitalHeight;

    for (auto c : text)
    {
        const auto& glyph = handwriting::getGlyph (c);
        const auto h = hash (seed + (std::uint32_t) c);     // No two letters are the same.
        const auto tilt = ((float) (h & 0xff) / 255.0f - 0.5f) * 0.09f;
        const auto lift = ((float) ((h >> 8) & 0xff) / 255.0f - 0.5f) * 0.45f;
        transform = juce::AffineTransform::rotation (tilt).translated (0.0f, lift).scaled (unit).translated (position).followedBy (page);

        for (auto& stroke : glyph.strokes) curve (stroke);
        position.x += (glyph.width + handwriting::gap) * unit;
    }

    transform = page;
}

float Canvas::getTextWidth (const juce::String& text, float size)
{
    float total = 0.0f;
    for (auto c : text) total += handwriting::getGlyph (c).width + handwriting::gap;
    return juce::jmax (0.0f, total - handwriting::gap) * size / handwriting::capitalHeight;
}

//==============================================================================
Points Canvas::straight (const Points& corners, bool closed) const
{
    Points path;
    const auto count = corners.size();

    for (size_t i = 0; i + (closed ? 0 : 1) < count; ++i)
    {
        const auto a = corners[i], b = corners[(i + 1) % count];
        const auto steps = juce::jmax (1, (int) (a.getDistanceFrom (b) / 4.0f));
        for (int k = 0; k < steps; ++k) path.push_back (a + (b - a) * ((float) k / (float) steps));
    }

    if (! closed && count > 0) path.push_back (corners.back());
    return path;
}

Points Canvas::smooth (const Points& points, bool closed) const
{
    const auto count = (int) points.size();
    if (count < 3) return straight (points, closed);

    const auto at = [&] (int i) { return points[(size_t) (closed ? (i + count) % count : juce::jlimit (0, count - 1, i))]; };
    Points path;

    for (int i = 0; i < (closed ? count : count - 1); ++i)
    {
        const auto p0 = at (i - 1), p1 = at (i), p2 = at (i + 1), p3 = at (i + 2);
        const auto steps = juce::jlimit (3, 24, (int) p1.getDistanceFrom (p2));

        for (int k = 0; k < steps; ++k)     // Catmull-Rom
        {
            const auto t = (float) k / (float) steps;
            path.push_back ((p1 * 2.0f + (p2 - p0) * t + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * (t * t)
                             + (p1 * 3.0f - p0 - p2 * 3.0f + p3) * (t * t * t)) * 0.5f);
        }
    }

    if (! closed) path.push_back (points.back());
    return path;
}

void Canvas::trace (Points path, bool closed, juce::Colour fillColour)
{
    seed = hash (seed + 1u);

    if (path.empty()) return;

    float distance = 0.0f;
    auto previous = path.front().transformedBy (transform);

    for (auto& p : path)
    {
        p = p.transformedBy (transform);
        distance += p.getDistanceFrom (previous);
        previous = p;
        p = (p + Point (noise (seed, distance / 13.0f), noise (seed + 99u, distance / 13.0f)) * shake) * scale;
    }

    if (closed)
    {
        if (! fillColour.isTransparent()) fill (path, fillColour);
        path.push_back (path.front());
    }

    if (ink.isTransparent()) return;

    drag (path.front(), path.front());
    for (size_t i = 1; i < path.size(); ++i) drag (path[i - 1], path[i]);
}

void Canvas::drag (Point from, Point to)
{
    const auto steps = juce::jmax (1, (int) std::ceil (juce::jmax (std::abs (to.x - from.x), std::abs (to.y - from.y))));

    for (int i = 0; i <= steps; ++i)
    {
        const auto p = from + (to - from) * ((float) i / (float) steps);
        dot (juce::roundToInt (p.x), juce::roundToInt (p.y));
    }
}

void Canvas::dot (int x, int y)
{
    const auto size = juce::jmax (1, juce::roundToInt (thickness * scale));
    const auto middle = (float) (size - 1) * 0.5f;
    const auto reach = size < 3 ? 100.0f : (float) (size * size) * 0.25f + 0.1f;

    for (int j = 0; j < size; ++j)
        for (int i = 0; i < size; ++i)
            if (juce::square ((float) i - middle) + juce::square ((float) j - middle) <= reach)
                set (x + i - size / 2, y + j - size / 2, ink);
}

void Canvas::fill (const Points& path, juce::Colour colour)
{
    std::vector<float> crossings;

    for (int y = 0; y < height; ++y)
    {
        crossings.clear();

        for (size_t i = 0; i < path.size(); ++i)
        {
            const auto a = path[i], b = path[(i + 1) % path.size()];
            const auto level = (float) y;
            if ((a.y <= level) != (b.y <= level)) crossings.push_back (a.x + (b.x - a.x) * (level - a.y) / (b.y - a.y));
        }

        std::sort (crossings.begin(), crossings.end());

        for (size_t i = 0; i + 1 < crossings.size(); i += 2)
            for (auto x = juce::roundToInt (crossings[i]); x <= juce::roundToInt (crossings[i + 1]); ++x)
                set (x, y, colour);
    }
}
