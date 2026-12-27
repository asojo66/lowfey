#include "PluginEditor.h"

using Area = juce::Rectangle<float>;

namespace
{
    constexpr int framesPerSecond = 24, ticksPerDrawing = 3;
    constexpr int left = 20, top = 80, gap = 18, sideColumn = 848;
    constexpr int footer = top + 2 * ModulePanel::height + gap + 12;

    juce::Point<int> getModulePosition (int i)
    {
        return { left + (i % 3) * (ModulePanel::width + gap), top + (i / 3) * (ModulePanel::height + gap) };
    }

    void drawTriangle (Canvas& c, Area r, float direction, bool isOver)
    {
        const auto m = r.getCentre();
        c.polygon ({ m + Point (-5 * direction, -8), m + Point (6 * direction, 0), m + Point (-5 * direction, 8) }, isOver ? ink::black : ink::white);
    }
}

LowfeyEditor::LowfeyEditor (LowfeyProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      presetButton ("Preset", "ready made disasters. pick one", [this] (Canvas& c, Area r, bool isOver, bool)
      {
          c.thickness = isOver ? 3.0f : 2.4f;
          c.rectangle (r.reduced (3.0f), ink::white);
          c.thickness = 2.0f;
          c.write (presetName, { r.getCentreX(), 25 }, 15, juce::Justification::horizontallyCentred);
      }),
      previousButton ("Previous preset", "the one before", [] (Canvas& c, Area r, bool isOver, bool) { drawTriangle (c, r, -1.0f, isOver); }),
      nextButton ("Next preset", "the one after", [] (Canvas& c, Area r, bool isOver, bool) { drawTriangle (c, r, 1.0f, isOver); }),
      dieButton ("Random", "throw the die. what is the worst that could happen", [] (Canvas& c, Area r, bool isOver, bool)
      {
          if (isOver) c.transform = juce::AffineTransform::rotation (0.25f, r.getCentreX(), r.getCentreY());
          doodles::drawDie (c, r.reduced (5.0f));
      }),
      undoButton ("Undo", "forget the last preset, die or move. again to bring it back", [this] (Canvas& c, Area r, bool isOver, bool)
      {
          c.ink = processor.canUndo() ? ink::black : ink::grey;
          c.thickness = isOver ? 3.4f : 2.6f;
          doodles::drawUndo (c, r.reduced (4.0f));
      }),
      noiseMode (p.parameters, "noise_mode"),
      order (p.getOrder()),
      presetName (p.getPresetName())
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (page);
    page.setSize (width, height);

    backdrop.draw = [this] (Canvas& c) { drawPage (c); };
    backdrop.setBufferedToImage (true);
    backdrop.setBounds (page.getLocalBounds());
    fey.draw = [this] (Canvas& c)
    {
        const auto mood = time - lastClip < 1.0 ? doodles::Mood::shocked : time - lastSound > 4.0 ? doodles::Mood::asleep : doodles::Mood::awake;
        doodles::drawFey (c, mood, juce::jlimit (0.0f, 1.0f, level * 1.4f), time);
    };
    fey.setBounds (sideColumn, 224, (int) doodles::feyWidth, (int) doodles::feyHeight);
    bubble.draw = [this] (Canvas& c) { drawBubble (c); };
    bubble.setBounds (sideColumn, 112, 216, 150);

    for (auto* d : { &backdrop, &fey, &bubble })
    {
        d->setInterceptsMouseClicks (false, false);
        page.addAndMakeVisible (d);
    }

    for (int i = 0; i < 6; ++i)
    {
        auto* m = modules.add (new ModulePanel (p.parameters, i));
        m->onDrag = [this, m] { makeRoomFor (*m); };
        m->onDrop = [this] { processor.changeOrder (order); placeModules(); };
        page.addAndMakeVisible (m);
    }

    placeModules();

    int x = left + 24;
    for (const auto* id : { "input", "low_cut", "high_cut", "width", "mix", "output" })
    {
        auto* knob = globals.add (new Knob (p.parameters, id));
        knob->setTopLeftPosition (x, footer + 10);
        page.addAndMakeVisible (knob);
        x += 92;
    }

    page.addAndMakeVisible (noiseMode);
    noiseMode.setBounds (x + 60, footer + 44, 158, 26);

    previousButton.setBounds (306, 26, 28, 36);
    presetButton.setBounds (336, 24, 262, 38);
    nextButton.setBounds (600, 26, 28, 36);
    dieButton.setBounds (652, 20, 44, 46);
    undoButton.setBounds (704, 24, 40, 40);
    presetButton.onClick = [this] { showPresets(); };
    previousButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    dieButton.onClick = [this] { processor.throwDice(); };
    undoButton.onClick = [this] { processor.undo(); };

    int seed = 60;
    for (auto* b : { &previousButton, &presetButton, &nextButton, &dieButton, &undoButton })
    {
        b->seed = ++seed;
        page.addAndMakeVisible (b);
    }

    const auto scale = juce::jlimit (0.6f, 2.0f, p.getEditorScale());
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) width / height);
    setResizeLimits (width * 6 / 10, height * 6 / 10, width * 2, height * 2);
    setSize (juce::roundToInt (width * scale), juce::roundToInt (height * scale));

    speech = findSpeech();
    startTimerHz (framesPerSecond);
}

LowfeyEditor::~LowfeyEditor()
{
    setLookAndFeel (nullptr);
}

void LowfeyEditor::resized()
{
    const auto scale = (float) getWidth() / (float) width;
    page.setTransform (juce::AffineTransform::scale (scale));
    processor.setEditorScale (scale);
}

//==============================================================================
void LowfeyEditor::timerCallback()
{
    time += 1.0 / framesPerSecond;

    const auto peak = processor.takePeak();
    level = juce::jmax (juce::jmin (peak, 1.0f), level * 0.86f);
    if (peak > 0.002f) lastSound = time;
    if (peak > 1.0f) lastClip = time;

    updateFromProcessor();
    updateSpeech();
    if (++ticks % ticksPerDrawing == 0) animate();
}

void LowfeyEditor::updateFromProcessor()
{
    if (const auto name = processor.getPresetName(); name != presetName)
    {
        presetName = name;
        presetButton.repaint();
    }

    if (couldUndo != processor.canUndo())
    {
        couldUndo = processor.canUndo();
        undoButton.repaint();
    }

    const auto dragging = std::any_of (modules.begin(), modules.end(), [] (auto* m) { return m->isBeingDragged(); });

    if (! dragging && order != processor.getOrder())
    {
        order = processor.getOrder();
        placeModules();
    }
}

void LowfeyEditor::showMoment (double seconds, float newLevel)
{
    stopTimer();
    time = lastSound = seconds;
    if (newLevel <= 0.0f) lastSound = seconds - 100.0;
    level = juce::jmin (1.0f, newLevel);
    if (newLevel > 1.0f) lastClip = seconds;
    updateFromProcessor();
    updateSpeech();
    animate();
}

void LowfeyEditor::animate()
{
    const auto frame = (ticks / ticksPerDrawing) % doodles::seedsPerDrawing;
    for (auto* m : modules) m->animate (time, frame);
    fey.seed = 40 + frame;
    fey.repaint();
}

void LowfeyEditor::updateSpeech()
{
    if (const auto text = findSpeech(); text != speech)
    {
        speech = text;
        bubble.repaint();
    }
}

/** What is under the mouse is explained by the fairy. */
juce::String LowfeyEditor::findSpeech()
{
    for (auto* c = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse(); c != nullptr; c = c->getParentComponent())
        if (auto* client = dynamic_cast<juce::TooltipClient*> (c); client != nullptr && isParentOf (c) && client->getTooltip().isNotEmpty())
        {
            if (auto* knob = dynamic_cast<Knob*> (c)) return knob->getTextFromValue (knob->getValue()) + "\n" + client->getTooltip();
            return client->getTooltip();
        }

    if (time - lastClip < 1.0)      return "ow!\ntoo loud. turn the out knob down";
    if (time - lastSound > 4.0)     return "...";

    static const char* const thoughts[] = { "mmm. crunchy", "this one is about rain", "it sounded worse in my head", "is it broken? good", "one more bar" };
    return thoughts[(size_t) (time / 9.0) % std::size (thoughts)];
}

//==============================================================================
void LowfeyEditor::placeModules()
{
    auto& animator = juce::Desktop::getInstance().getAnimator();

    for (int i = 0; i < modules.size(); ++i)
    {
        auto* m = modules[order[(size_t) i]];
        const auto place = m->getLocalBounds().withPosition (getModulePosition (i));

        if (m->isBeingDragged() || animator.getComponentDestination (m) == place) continue;
        if (isShowing()) animator.animateComponent (m, place, 1.0f, 160, false, 1.0, 0.0);
        else m->setBounds (place);
    }
}

void LowfeyEditor::makeRoomFor (const ModulePanel& panel)
{
    int nearest = 0;
    for (int i = 1; i < modules.size(); ++i)
        if (panel.getPosition().getDistanceFrom (getModulePosition (i)) < panel.getPosition().getDistanceFrom (getModulePosition (nearest))) nearest = i;

    // The ones in between move one place, as the cards in a hand.
    const auto from = std::find (order.begin(), order.end(), panel.index), to = order.begin() + nearest;
    if (from == to) return;
    if (from < to) std::rotate (from, from + 1, to + 1);
    else           std::rotate (to, from, from + 1);
    placeModules();
}

//==============================================================================
void LowfeyEditor::showPresets()
{
    juce::PopupMenu menu;
    int id = 0;
    for (auto& preset : presets::getAll()) menu.addItem (++id, preset.name, true, presetName == preset.name);

    menu.setLookAndFeel (&lookAndFeel);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetButton).withMinimumWidth (presetButton.getWidth()),
                        [safe = SafePointer<LowfeyEditor> (this)] (int result) { if (safe != nullptr && result > 0) safe->processor.loadPreset (result - 1); });
}

void LowfeyEditor::stepPreset (int direction)
{
    const auto& all = presets::getAll();
    const auto count = (int) all.size();
    const auto found = std::find_if (all.begin(), all.end(), [this] (auto& p) { return processor.getPresetName() == p.name; });
    const auto current = found != all.end() ? (int) (found - all.begin()) : direction > 0 ? -1 : 0;
    processor.loadPreset ((current + direction + count) % count);
}

//==============================================================================
void LowfeyEditor::drawPage (Canvas& c) const
{
    doodles::drawLogo (c, { 26, 58 });
    c.thickness = 1.7f;
    c.shake = 0.8f;
    c.write ("makes it worse", { 208, 38 }, 10.5f);
    c.write ("on purpose", { 208, 56 }, 10.5f);
    c.write ("v" JucePlugin_VersionString, { 1058, 36 }, 10, juce::Justification::right);

    // The hole that a panel leaves when it is picked up
    c.ink = ink::grey;
    c.thickness = 2.0f;
    for (int i = 0; i < 6; ++i)
        c.rectangle (juce::Rectangle<int> (ModulePanel::width, ModulePanel::height).withPosition (getModulePosition (i)).toFloat().reduced (9.0f), ink::none);
    c.ink = ink::black;

    // The way the audio goes
    c.thickness = 2.0f;
    c.shake = 0.6f;

    for (const auto i : { 0, 1, 3, 4 })
    {
        const auto p = (getModulePosition (i) + juce::Point<int> (ModulePanel::width, 95)).toFloat();
        doodles::drawArrow (c, p + Point (1, 0), p + Point ((float) gap - 1.0f, 0));
    }

    const auto end = (getModulePosition (2) + juce::Point<int> (130, ModulePanel::height)).toFloat();
    const auto start = (getModulePosition (3) + juce::Point<int> (130, 0)).toFloat();
    const auto middle = (end.y + start.y) * 0.5f;
    c.line ({ end.x, end.y + 1 }, { end.x, middle });
    c.line ({ end.x, middle }, { start.x, middle });
    doodles::drawArrow (c, { start.x, middle }, { start.x, start.y + 4 });

    c.thickness = 3.0f;
    c.shake = 1.4f;
    c.rectangle ({ (float) left + 3, (float) footer + 3, 3.0f * ModulePanel::width + 2.0f * gap - 6, 82 }, ink::white);
    c.thickness = 1.7f;
    c.shake = 0.8f;
    c.write ("noise when?", { 660, (float) footer + 34 }, 12);
}

void LowfeyEditor::drawBubble (Canvas& c) const
{
    c.thickness = 2.6f;
    c.shake = 1.2f;
    c.blob ({ { 8, 14 }, { 30, 5 }, { 108, 4 }, { 188, 5 }, { 208, 16 }, { 211, 62 }, { 206, 108 }, { 186, 117 }, { 136, 118 }, { 136, 118 }, { 118, 143 }, { 118, 143 },
              { 108, 119 }, { 108, 119 }, { 30, 118 }, { 9, 108 }, { 5, 60 } }, ink::white);

    constexpr float size = 12.5f, lineHeight = 20.0f, most = 184.0f;
    juce::StringArray lines;

    for (auto& paragraph : juce::StringArray::fromLines (speech))
    {
        juce::String text;
        for (auto& word : juce::StringArray::fromTokens (paragraph, " ", ""))
        {
            const auto longer = text.isEmpty() ? word : text + " " + word;
            if (Canvas::getTextWidth (longer, size) > most) { lines.add (text); text = word; }
            else text = longer;
        }
        lines.add (text);
    }

    c.thickness = 1.8f;
    c.shake = 0.8f;
    auto y = 66.0f - lineHeight * (float) (lines.size() - 1) * 0.5f;
    for (auto& l : lines) { c.write (l, { 108, y }, size, juce::Justification::horizontallyCentred); y += lineHeight; }
}
