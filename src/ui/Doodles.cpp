#include "Doodles.h"

namespace doodles
{
    namespace
    {
        using namespace ink;
        using Area = juce::Rectangle<float>;
        constexpr auto turn = juce::MathConstants<float>::twoPi;

        float wave (double seconds, double hz)      { return (float) std::sin (seconds * hz * juce::MathConstants<double>::twoPi); }

        void drawTape (Canvas& c, bool on, double t)
        {
            const auto dark = on ? black : white;
            c.polygon ({ { 50, 7 }, { 182, 9 }, { 184, 85 }, { 47, 86 } }, white);
            c.polygon ({ { 59, 16 }, { 172, 17 }, { 173, 60 }, { 58, 59 } }, on ? grey : white);
            c.thickness = 1.6f;
            c.write ("sad songs", { 66, 28 }, 8.5f);
            c.line ({ 124, 28 }, { 166, 27 });
            c.thickness = 2.4f;
            c.polygon ({ { 75, 34 }, { 156, 34 }, { 156, 57 }, { 75, 57 } }, dark);

            for (const auto x : { 90.0f, 141.0f })
            {
                const Point middle (x, 46);
                c.ellipse (middle, 9, 9, white);
                for (int i = 0; i < 3; ++i)
                {
                    const auto a = (float) std::fmod (t * 0.45, 1.0) * turn + turn * (float) i / 3.0f;
                    c.line (middle.getPointOnCircumference (3, a), middle.getPointOnCircumference (8, a));
                }
            }

            c.polygon ({ { 76, 86 }, { 83, 69 }, { 150, 69 }, { 157, 86 } }, white);
            c.ellipse ({ 95, 78 }, 2, 2, dark);
            c.ellipse ({ 137, 78 }, 2, 2, dark);
            c.curve ({ { 157, 84 }, { 190, 90 }, { 204, 72 }, { 194, 62 }, { 190, 74 }, { 210, 82 }, { 222, 62 }, { 214, 50 }, { 224, 38 } });    // The tape that fell out
        }

        void drawVinyl (Canvas& c, bool on, double t)
        {
            const Point middle (104, 47);
            const auto angle = (float) std::fmod (t * 0.55, 1.0) * turn;
            c.ellipse (middle, 43, 42, on ? black : white);

            {
                const juce::ScopedValueSetter<juce::Colour> groove (c.ink, on ? white : c.ink);
                const juce::ScopedValueSetter<float> thin (c.thickness, 1.0f);
                for (const auto r : { 36.0f, 29.0f, 22.0f })
                {
                    c.arc (middle, r, angle + r, angle + r + 1.1f);
                    c.arc (middle, r, angle + r + 3.1f, angle + r + 4.3f);
                }
            }

            c.ellipse (middle, 14, 14, on ? red : white);
            c.line (middle.getPointOnCircumference (6, angle), middle.getPointOnCircumference (11, angle));
            c.ellipse (middle, 1, 1, black);

            c.thickness = 4.0f;
            const auto shake = on ? wave (t, 1.7) * 1.2f : 0.0f;
            c.curve ({ { 188, 16 }, { 184, 44 }, { 166, 62 + shake }, { 142, 66 + shake } });
            c.thickness = 2.4f;
            c.polygon ({ { 146, 60 + shake }, { 134, 62 + shake }, { 135, 73 + shake }, { 148, 70 + shake } }, white);
            c.ellipse ({ 188, 16 }, 8, 8, white);
            c.spray ({ 38, 26 }, 20, 16);
            c.spray ({ 194, 74 }, 22, 16);
        }

        void drawClip (Canvas& c, bool on, double t)
        {
            c.polygon ({ { 72, 4 }, { 160, 6 }, { 163, 90 }, { 70, 89 } }, white);

            const auto scream = on ? 15.0f + 4.0f * wave (t, 3.1) : 7.0f;
            c.ellipse ({ 116, 60 }, 29, 25, on ? grey : white);
            c.ellipse ({ 116, 60 }, scream + 5.0f, scream, on ? black : white);

            if (on)
            {
                c.ellipse ({ 116, 66 + scream * 0.3f }, scream * 0.6f, scream * 0.35f, red);        // tongue
                c.polygon ({ { 107, 61 - scream }, { 112, 68 - scream }, { 116, 61 - scream }, { 120, 68 - scream }, { 125, 61 - scream } }, white);
            }

            for (const auto side : { -1.0f, 1.0f })
            {
                const auto x = 116.0f + side * 21.0f;
                c.ellipse ({ x, 21 }, 8, 7, white);
                c.ellipse ({ x - side * 2.0f, 22 }, 2, 2, on ? black : white);
                if (on) { c.thickness = 3.6f; c.line ({ x + side * 11.0f, 8 }, { x - side * 9.0f, 16 }); c.thickness = 2.4f; }

                if (on)
                    c.polygon ({ { 116 + side * 58, 18 }, { 116 + side * 76, 40 }, { 116 + side * 68, 42 }, { 116 + side * 86, 72 },
                                 { 116 + side * 60, 47 }, { 116 + side * 68, 44 } }, black);
            }
        }

        void drawBits (Canvas& c, bool on, double t)
        {
            const auto blink = on && std::fmod (t, 2.3) < 0.25;
            const char* const cat[] = { "#.......#",
                                        "##.....##",
                                        "#########",
                                        blink ? "#########" : "#..###..#",
                                        blink ? "#..###..#" : "#.####.##",
                                        "####.####",
                                        ".#.#.#.#.",
                                        "..#####.." };

            c.thickness = 1.6f;
            c.shake = 0.6f;
            const auto fill = on ? black : white;

            for (int y = 0; y < 8; ++y)
                for (int x = 0; x < 9; ++x)
                    if (cat[y][x] == '#') c.rectangle (Area ((float) x * 10.0f + 70.0f, (float) y * 10.0f + 8.0f, 9.0f, 9.0f), fill);

            if (! on) return;

            for (int i = 0; i < 6; ++i)     // The pixels that fall off
            {
                const auto fall = (float) std::fmod (t * 0.35 + i * 0.37, 1.0);
                const auto x = i % 2 == 0 ? 56.0f - (float) i * 6.0f : 162.0f + (float) i * 7.0f;
                c.rectangle (Area (x, 14.0f + fall * 66.0f, 7.0f, 7.0f), i == 3 ? red : fill);
            }
        }

        void drawMp3 (Canvas& c, bool on, double t)
        {
            for (const auto side : { -1.0f, 1.0f })     // Earphones
            {
                c.thickness = 1.8f;
                c.curve ({ { 116, 6 }, { 116 + side * 16, 3 }, { 116 + side * 46, 12 }, { 116 + side * 42, 40 }, { 116 + side * 64, 62 }, { 116 + side * 78, 40 } });
                c.thickness = 2.4f;
                c.ellipse ({ 116 + side * 79, 32 }, 8, 9, on ? black : white);
                c.line ({ 116 + side * 79, 40 }, { 116 + side * 78, 52 });
            }

            c.blob ({ { 86, 6 }, { 90, 4 }, { 142, 4 }, { 146, 7 }, { 147, 84 }, { 143, 89 }, { 90, 89 }, { 85, 85 } }, white);
            c.rectangle ({ 92, 11, 48, 33 }, on ? grey : white);
            c.thickness = 1.8f;
            c.write (on ? "loading" : "off", { 116, 24 }, 8.5f, juce::Justification::horizontallyCentred);
            c.rectangle ({ 97, 31, 38, 7 }, white);

            if (on)     // It never gets to the end.
            {
                const auto x = (float) std::fmod (t * 0.17, 1.3);
                c.rectangle ({ 98, 32, 35.0f * juce::jmin (0.92f, x), 5 }, black);
            }

            c.thickness = 2.4f;
            c.ellipse ({ 116, 66 }, 17, 16, white);
            c.ellipse ({ 116, 66 }, 6, 5, on ? black : white);
        }

        void drawPhone (Canvas& c, bool on, double t)
        {
            c.curve ({ { 68, 78 }, { 54, 88 }, { 46, 74 }, { 54, 68 }, { 56, 82 }, { 40, 88 }, { 32, 74 }, { 40, 68 }, { 42, 82 }, { 26, 88 }, { 16, 76 } });
            c.polygon ({ { 90, 26 }, { 142, 26 }, { 166, 86 }, { 66, 86 } }, white);
            c.ellipse ({ 116, 58 }, 22, 21, on ? grey : white);

            for (int i = 0; i < 9; ++i)
                c.ellipse (Point (116, 58).getPointOnCircumference (14.5f, turn * ((float) i + 1.0f) / 11.0f), 1.8f, 1.8f, white);

            c.ellipse ({ 116, 58 }, 6, 6, white);

            const auto ringing = on && std::fmod (t, 2.0) < 1.1;
            const juce::ScopedValueSetter<juce::AffineTransform> old (c.transform, c.transform);
            if (ringing) c.transform = juce::AffineTransform::rotation (0.09f * wave (t, 5.3), 116, 20).followedBy (c.transform);
            c.blob ({ { 60, 26 }, { 58, 12 }, { 72, 5 }, { 116, 3 }, { 160, 5 }, { 174, 12 }, { 172, 26 }, { 172, 27 }, { 150, 27 }, { 146, 17 }, { 116, 15 }, { 86, 17 }, { 82, 27 }, { 60, 27 } }, on ? black : white);

            if (ringing)
                for (const auto side : { -1.0f, 1.0f })
                    for (const auto r : { 14.0f, 24.0f })
                        c.arc ({ 116 + side * 62, 16 }, r, side * 1.0f, side * 2.1f);
        }
    }

    void drawModule (Canvas& c, int module, bool on, double seconds)
    {
        if (! on)
        {
            c.ink = grey;
            seconds = 0.0;
        }

        switch (module)
        {
            case 0:  return drawTape (c, on, seconds);
            case 1:  return drawVinyl (c, on, seconds);
            case 2:  return drawClip (c, on, seconds);
            case 3:  return drawBits (c, on, seconds);
            case 4:  return drawMp3 (c, on, seconds);
            default: return drawPhone (c, on, seconds);
        }
    }

    //==============================================================================
    void drawFey (Canvas& c, Mood mood, float level, double t)
    {
        const auto asleep = mood == Mood::asleep, shocked = mood == Mood::shocked;
        const auto page = juce::AffineTransform::scale (1.2f).translated (-19.0f, 24.0f);
        const auto breath = wave (t, asleep ? 0.22 : 0.4) * 1.5f;
        c.transform = page;
        c.shake = 1.0f;
        c.thickness = 2.8f;

        // Wings
        const auto flap = 0.05f * breath + (asleep ? -0.25f : 0.0f) + 0.35f * level * wave (t, 2.6);

        for (const auto side : { -1.0f, 1.0f })
        {
            c.transform = juce::AffineTransform::rotation (flap).scaled (side, 1.0f).translated (105.0f + side * 14.0f, 190.0f).followedBy (page);
            c.blob ({ { 0, 0 }, { 26, -40 }, { 58, -50 }, { 72, -28 }, { 48, -4 } }, white);
            c.blob ({ { 0, 4 }, { 34, 4 }, { 56, 22 }, { 46, 42 }, { 18, 26 } }, white);
            c.thickness = 1.4f;
            c.curve ({ { 6, -4 }, { 34, -28 }, { 56, -36 } });
            c.curve ({ { 12, -4 }, { 40, -16 }, { 58, -22 } });
            c.curve ({ { 8, 8 }, { 28, 16 }, { 42, 30 } });
            c.thickness = 2.8f;
        }

        c.transform = page;

        // The edge it sits on
        c.thickness = 3.4f;
        c.line ({ 18, 253 }, { 192, 252 });
        c.thickness = 2.8f;

        // Legs and shoes
        for (const auto side : { -1.0f, 1.0f })
        {
            const auto swing = asleep ? 0.0f : 5.0f * wave (t + side * 0.3, 0.45);
            const auto x = 105.0f + side * 15.0f;
            c.polygon ({ { x - 7, 246 }, { x + 7, 246 }, { x + 6 + swing * 0.6f, 288 }, { x + 5 + swing, 318 }, { x - 5 + swing, 318 }, { x - 6 + swing * 0.6f, 288 } }, white);
            c.thickness = 1.6f;
            for (const auto y : { 294.0f, 301.0f }) c.line ({ x - 5 + swing * 0.7f, y }, { x + 5 + swing * 0.7f, y });      // Socks
            c.thickness = 2.8f;
            c.blob ({ { x - 7 + swing, 315 }, { x + 6 + swing, 314 }, { x + 9 + swing + side * 9, 326 }, { x + swing + side * 3, 333 }, { x - 9 + swing + side * 9, 327 } }, black);
        }

        // Hoodie
        c.blob ({ { 88, 166 }, { 105, 160 }, { 122, 166 }, { 134, 200 }, { 138, 250 }, { 138, 251 }, { 72, 251 }, { 72, 250 }, { 76, 200 } }, black);
        c.ink = white;
        c.thickness = 1.8f;
        c.curve ({ { 88, 240 }, { 92, 222 }, { 118, 222 }, { 122, 240 } });
        c.curve ({ { 99, 170 }, { 98, 182 }, { 97, 192 } });
        c.curve ({ { 111, 170 }, { 112, 180 }, { 112, 188 } });
        c.ink = black;
        c.thickness = 2.8f;

        // The wand, which has seen better days
        const auto droop = asleep ? 0.14f : shocked ? -0.35f : 0.12f * breath;
        c.transform = juce::AffineTransform::rotation (droop, 158, 226).followedBy (page);
        c.line ({ 154, 238 }, { 172, 176 });
        Points star;
        for (int i = 0; i < 10; ++i) star.push_back (Point (175, 166).getPointOnCircumference (i % 2 == 0 ? 14.0f : 6.0f, 0.3f + turn * (float) i / 10.0f));
        c.polygon (star, mood == Mood::awake && level > 0.35f ? red : white);
        c.transform = page;

        // Arms
        c.ink = black;
        c.thickness = 13.0f;
        c.shake = 0.5f;
        c.curve ({ { 125, 180 }, { 142, 204 }, { 154, 222 } });
        c.curve ({ { 85, 180 }, { 72, 206 }, { 76, 228 } });
        c.shake = 1.0f;
        c.thickness = 2.8f;
        c.ellipse ({ 157, 226 }, 6, 6, white);
        c.ellipse ({ 78, 235 }, 6, 6, white);

        // Head. It nods with the music, and falls to one side when there is none.
        const auto nod = level * 5.0f * std::abs (wave (t, 1.0));
        c.transform = juce::AffineTransform::rotation (asleep ? 0.11f : 0.03f * wave (t, 0.5), 105, 160).translated (0.0f, breath * 0.6f + nod).followedBy (page);

        for (const auto side : { -1.0f, 1.0f })
            c.polygon ({ { 105 + side * 46, 92 }, { 105 + side * 78, 74 }, { 105 + side * 50, 122 } }, white);

        c.blob ({ { 105, 62 }, { 142, 76 }, { 154, 112 }, { 140, 146 }, { 105, 158 }, { 70, 146 }, { 56, 112 }, { 68, 76 } }, white);

        // Eyes
        for (const auto side : { -1.0f, 1.0f })
        {
            const Point eye (105 + side * 20, 118);
            const auto blinking = std::fmod (t, 4.1) < 0.18;

            if (asleep || (blinking && ! shocked))
            {
                c.curve ({ eye + Point (-9, 0), eye + Point (0, 4), eye + Point (9, 0) });
            }
            else
            {
                const auto open = shocked ? 13.0f : 9.5f;
                c.ellipse (eye, open - 0.5f, open, white);
                c.ellipse (eye + Point (0, shocked ? 0.0f : 4.0f), shocked ? 1.5f : 2.8f, shocked ? 1.5f : 2.8f, black);

                if (! shocked)      // Eyelids: this fairy needs to sleep more.
                {
                    c.polygon ({ eye + Point (-11, -12), eye + Point (11, -12), eye + Point (11, 0), eye + Point (-11, 0) }, white);
                    c.ink = white;
                    c.thickness = 4.0f;
                    c.curve ({ eye + Point (-11, -2), eye + Point (-11, -12), eye + Point (0, -13), eye + Point (11, -12), eye + Point (11, -2) });
                    c.ink = black;
                    c.thickness = 2.8f;
                    c.line (eye + Point (-11, 0), eye + Point (11, 0));
                }
            }

            c.thickness = 1.4f;
            c.curve ({ eye + Point (-7, 15), eye + Point (1, 18), eye + Point (8, 14) });       // Bags
            c.thickness = 2.8f;

            c.ink = red;
            c.spray ({ 105 + side * 34, 136 }, 8, 34);
            c.ink = black;
        }

        // Mouth
        if (shocked)                c.ellipse ({ 105, 145 }, 6, 7, black);
        else if (asleep)            c.ellipse ({ 107, 145 }, 3, 2.5f, white);
        else if (level > 0.3f)      c.ellipse ({ 105, 144 }, 5, 1.5f + 5.0f * level, black);
        else                        c.curve ({ { 98, 144 }, { 105, 142 }, { 113, 145 } });

        // Hair
        c.blob ({ { 58, 116 }, { 54, 84 }, { 74, 58 }, { 105, 50 }, { 136, 58 }, { 156, 84 }, { 152, 116 }, { 152, 116 }, { 142, 88 }, { 142, 88 }, { 134, 104 }, { 134, 104 },
                  { 122, 82 }, { 122, 82 }, { 110, 102 }, { 110, 102 }, { 97, 80 }, { 97, 80 }, { 84, 104 }, { 84, 104 }, { 72, 86 }, { 72, 86 }, { 58, 116 } }, black);
        c.curve ({ { 98, 52 }, { 92, 34 }, { 78, 30 } });
        c.curve ({ { 106, 50 }, { 112, 30 }, { 128, 28 }, { 132, 36 } });

        // Headphones
        c.thickness = 8.0f;
        c.arc ({ 105, 110 }, 59, -1.45f, 1.45f);
        c.ink = white;
        c.thickness = 2.0f;
        c.arc ({ 105, 110 }, 59, -1.3f, 1.3f);
        c.ink = black;
        c.thickness = 2.8f;
        for (const auto side : { -1.0f, 1.0f })
        {
            c.ellipse ({ 105 + side * 53, 114 }, 11, 19, black);
            c.ink = white;
            c.thickness = 1.6f;
            c.arc ({ 105 + side * 54, 114 }, 9, side * 0.6f, side * 2.4f);
            c.ink = black;
            c.thickness = 2.8f;
        }

        c.transform = page;

        if (asleep)
            for (int i = 0; i < 3; ++i)
            {
                const auto rise = (float) std::fmod (t * 0.25 + i / 3.0, 1.0);
                c.write ("z", { 160 + rise * 18.0f + 3.0f * wave (t + i, 0.5), 62 - rise * 50.0f }, 10.0f + rise * 12.0f);
            }
    }

    //==============================================================================
    void drawLogo (Canvas& c, Point position)
    {
        c.thickness = 6.0f;
        c.shake = 1.2f;
        c.write ("lowfey", position, 44.0f);
    }

    void drawDie (Canvas& c, Area r)
    {
        const auto x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
        const Point middle (x + w * 0.46f, y + h * 0.42f);
        c.polygon ({ { x, y + h * 0.25f }, { x + w * 0.5f, y }, { x + w, y + h * 0.22f }, { x + w * 0.96f, y + h * 0.76f }, { x + w * 0.47f, y + h }, { x + w * 0.03f, y + h * 0.78f } }, white);
        c.line ({ x, y + h * 0.25f }, middle);
        c.line (middle, { x + w, y + h * 0.22f });
        c.line (middle, { x + w * 0.47f, y + h });

        const auto pip = [&] (float px, float py) { c.ellipse ({ x + w * px, y + h * py }, 0.7f, 0.7f, black); };
        pip (0.5f, 0.21f);
        pip (0.15f, 0.48f);  pip (0.33f, 0.76f);
        pip (0.6f, 0.76f);   pip (0.73f, 0.58f);  pip (0.86f, 0.42f);
    }

    void drawUndo (Canvas& c, Area r)
    {
        const auto middle = r.getCentre() + Point (0, 2);
        const auto radius = r.getWidth() * 0.36f;
        c.arc (middle, radius, -1.3f, 2.6f);
        const auto tip = middle.getPointOnCircumference (radius, -1.3f);
        c.line (tip, tip + Point (0, -9));
        c.line (tip, tip + Point (9, -1));
    }

    void drawArrow (Canvas& c, Point from, Point to)
    {
        const auto angle = from.getAngleToPoint (to);
        c.curve ({ from, (from + to) * 0.5f + Point (0, 1), to });
        c.line (to, to.getPointOnCircumference (5, angle + 2.5f));
        c.line (to, to.getPointOnCircumference (5, angle - 2.5f));
    }
}
