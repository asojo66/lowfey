#include "Controls.h"

using Area = juce::Rectangle<float>;

PaintLookAndFeel::PaintLookAndFeel()
{
    setColour (juce::TextEditor::backgroundColourId, ink::white);
    setColour (juce::TextEditor::textColourId, ink::black);
    setColour (juce::TextEditor::highlightColourId, ink::black);
    setColour (juce::TextEditor::highlightedTextColourId, ink::white);
    setColour (juce::TextEditor::outlineColourId, ink::black);
    setColour (juce::TextEditor::focusedOutlineColourId, ink::red);
    setColour (juce::CaretComponent::caretColourId, ink::black);
    setColour (juce::PopupMenu::backgroundColourId, ink::white);
    setColour (juce::PopupMenu::textColourId, ink::black);
    setColour (juce::ResizableWindow::backgroundColourId, ink::white);
}

void PaintLookAndFeel::drawPopupMenuBackgroundWithOptions (juce::Graphics& g, int width, int height, const juce::PopupMenu::Options&)
{
    const Area area (0.0f, 0.0f, (float) width, (float) height);
    g.fillAll (ink::white);
    Canvas::paint (g, area, 5, [&] (Canvas& c) { c.rectangle (area.reduced (2.0f), ink::white); });
}

void PaintLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& bounds, bool isSeparator, bool, bool isHighlighted, bool isTicked, bool,
                                          const juce::String& text, const juce::String&, const juce::Drawable*, const juce::Colour*)
{
    const auto area = bounds.toFloat();

    Canvas::paint (g, area, text.hashCode() & 0xffff, [&] (Canvas& c)
    {
        const auto w = area.getWidth(), h = area.getHeight();
        if (isSeparator) return c.line ({ 8, h / 2 }, { w - 8, h / 2 });

        if (isHighlighted)
        {
            c.rectangle ({ 6, 3, w - 12, h - 6 }, ink::black);
            c.ink = ink::white;
        }

        c.thickness = 1.7f;
        c.write (text, { 24, h * 0.5f + 5 }, 13);
        if (isTicked) { c.thickness = 2.4f; c.ink = ink::red; c.curve ({ { 9, h / 2 }, { 13, h / 2 + 5 }, { 13, h / 2 + 5 }, { 19, h / 2 - 6 } }); }
    });
}

void PaintLookAndFeel::getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int, int& width, int& height)
{
    width = (int) Canvas::getTextWidth (text, 13) + 44;
    height = isSeparator ? 8 : 24;
}

void PaintLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    const Area area (0.0f, 0.0f, (float) width, (float) height);

    Canvas::paint (g, area, box.getName().hashCode() & 0xffff, [&] (Canvas& c)
    {
        const auto over = box.isMouseOver (true) || box.isPopupActive();
        const auto right = area.getWidth();
        c.thickness = over ? 2.8f : 2.0f;
        c.rectangle (area.reduced (2.5f), ink::white);
        c.polygon ({ { right - 17, 9 }, { right - 8, 9 }, { right - 12.5f, 15 } }, ink::black);
        c.thickness = 1.7f;
        c.write (box.getText(), { 8, area.getHeight() - 7.0f }, 12);
    });
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& id)
    : Slider (RotaryHorizontalVerticalDrag, NoTextBox), info (params::getInfo (id)), attachment (state, id, *this)
{
    const auto* parameter = state.getParameter (id);
    setName (info.name);
    setTitle (info.name);
    setTooltip (info.hint);
    setMouseDragSensitivity (180);
    setDoubleClickReturnValue (true, parameter->convertFrom0to1 (parameter->getDefaultValue()));
    setMouseCursor (juce::MouseCursor::NormalCursor);
    setSize (width, height);
}

void Knob::paint (juce::Graphics& g)
{
    Canvas::paint (g, getLocalBounds().toFloat(), getName().hashCode() & 0xffff, [this] (Canvas& c)
    {
        const auto over = isMouseOverOrDragging();
        const Point middle ((float) getWidth() * 0.5f, 25.0f);
        constexpr auto from = -2.4f, to = 2.4f;
        const auto angleOf = [&] (double v) { return from + (to - from) * (float) valueToProportionOfLength (v); };
        const auto angle = angleOf (getValue());

        // Ink from where nothing happens to where the knob is
        const auto twoSided = getMinimum() < 0.0 || juce::approximatelyEqual (getMaximum(), 2.0);
        const auto zero = twoSided ? 0.0f : getName() == "High Cut" ? to : from;
        c.ink = ink::grey;
        c.thickness = 1.0f;
        c.shake = 0.4f;
        c.arc (middle, 20.5f, from, to);
        c.ink = over ? ink::red : ink::black;
        c.thickness = 3.6f;
        if (std::abs (angle - zero) > 0.05f) c.arc (middle, 20.5f, juce::jmin (zero, angle), juce::jmax (zero, angle));

        c.ink = ink::black;
        c.shake = 0.8f;
        c.thickness = over ? 3.0f : 2.4f;
        c.ellipse (middle, 14.0f, 14.0f, ink::white);
        c.shake = 0.3f;
        c.thickness = 3.4f;
        c.line (middle.getPointOnCircumference (4.0f, angle), middle.getPointOnCircumference (12.0f, angle));

        c.shake = 0.8f;
        c.thickness = 1.7f;
        c.write (info.label, { middle.x, (float) getHeight() - 7.0f }, 12.0f, juce::Justification::horizontallyCentred);
    });
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    ignoringDrag = e.mods.isPopupMenu();
    if (ignoringDrag) openTextBox();
    else Slider::mouseDown (e);
}

void Knob::mouseDrag (const juce::MouseEvent& e)    { if (! ignoringDrag) Slider::mouseDrag (e); }
void Knob::mouseUp (const juce::MouseEvent& e)      { if (! ignoringDrag) Slider::mouseUp (e); }

void Knob::openTextBox()
{
    textBox = std::make_unique<juce::TextEditor>();
    addAndMakeVisible (*textBox);
    textBox->setBounds (0, 14, getWidth(), 22);
    textBox->setJustification (juce::Justification::centred);
    textBox->setText (getTextFromValue (getValue()), false);
    textBox->selectAll();
    textBox->grabKeyboardFocus();

    // The box cannot be deleted from inside its own callbacks.
    const auto close = [this] { juce::MessageManager::callAsync ([safe = SafePointer<Knob> (this)] { if (safe != nullptr) safe->textBox.reset(); }); };
    textBox->onEscapeKey = close;
    textBox->onFocusLost = close;
    textBox->onReturnKey = [this, close]
    {
        if (textBox->getText().containsAnyOf ("0123456789"))
        {
            const ScopedDragNotification gesture (*this);
            setValue (getValueFromText (textBox->getText()), juce::sendNotificationSync);
        }

        close();
    };
}

//==============================================================================
Choice::Choice (juce::AudioProcessorValueTreeState& state, const juce::String& id)
{
    const auto& info = params::getInfo (id);
    setName (info.name);
    setTitle (info.name);
    setTooltip (info.hint);
    addItemList (state.getParameter (id)->getAllValueStrings(), 1);
    setScrollWheelEnabled (true);
    attachment.emplace (state, id, *this);
}

//==============================================================================
DrawnButton::DrawnButton (const juce::String& name, const juce::String& hint, Drawing d)
    : Button (name), drawing (std::move (d))
{
    setTooltip (hint);
    setTitle (name);
}

void DrawnButton::paintButton (juce::Graphics& g, bool isOver, bool isDown)
{
    const auto area = getLocalBounds().toFloat();
    Canvas::paint (g, area, seed, [&] (Canvas& c) { drawing (c, area, isOver || isDown, getToggleState()); });
}

void DrawnButton::mouseDrag (const juce::MouseEvent& e)
{
    // Once it is up, letting go of the mouse does nothing.
    if (movesItsPanel && (! isDown() || e.getDistanceFromDragStart() >= ModulePanel::dragThreshold)) setState (buttonNormal);
    else Button::mouseDrag (e);
}

//==============================================================================
ModulePanel::ModulePanel (juce::AudioProcessorValueTreeState& state, int i)
    : index (i),
      title (params::getInfo (params::getModules()[(size_t) i].ids[0]).name, params::getInfo (params::getModules()[(size_t) i].ids[0]).hint,
             [i] (Canvas& c, Area, bool isOver, bool isOn)
             {
                 c.thickness = isOver ? 3.0f : 2.4f;
                 c.rectangle ({ 4, 8, 18, 18 }, ink::white);

                 if (isOn)
                 {
                     c.ink = ink::red;
                     c.thickness = 4.0f;
                     c.curve ({ { 7, 15 }, { 12, 22 }, { 12, 22 }, { 25, 4 } });
                 }

                 c.ink = isOn ? ink::black : ink::darkGrey;
                 c.thickness = 3.0f;
                 c.write (params::getModules()[(size_t) i].title, { 33, 26 }, 22);
             }),
      doodle (title.getName() + " drawing", title.getTooltip(),
              [this] (Canvas& c, Area, bool, bool isOn) { doodles::drawModule (c, index, isOn, time); }),
      choice (state, params::getModules()[(size_t) i].ids[1]),
      titleAttachment (state, params::getModules()[(size_t) i].ids[0], title),
      doodleAttachment (state, params::getModules()[(size_t) i].ids[0], doodle)
{
    title.setClickingTogglesState (true);
    doodle.setClickingTogglesState (true);
    doodle.setAccessible (false);       // It does the same as the title.
    title.seed = 10 + i;
    doodle.seed = 20 + i * doodles::seedsPerDrawing;

    background.seed = 70 + i;
    background.setBufferedToImage (true);
    background.setInterceptsMouseClicks (false, false);
    setTooltip ("drag me somewhere else. the order changes everything");
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);

    for (auto* c : std::initializer_list<juce::Component*> { &background, &doodle, &title, &choice }) addAndMakeVisible (c);

    for (auto* b : { &title, &doodle })
    {
        b->movesItsPanel = true;
        b->addMouseListener (this, false);
        b->setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    choice.setMouseCursor (juce::MouseCursor::NormalCursor);

    for (size_t k = 2; k < 6; ++k)
        addAndMakeVisible (knobs.add (new Knob (state, params::getModules()[(size_t) i].ids[k])));

    setSize (width, height);
}

void ModulePanel::resized()
{
    background.setBounds (getLocalBounds());
    title.setBounds (8, 6, 126, 40);
    choice.setBounds (140, 11, 110, 26);
    doodle.setBounds (14, 48, (int) doodles::width, (int) doodles::height);
    for (int i = 0; i < knobs.size(); ++i) knobs[i]->setTopLeftPosition (11 + i * 60, 158);
}

void ModulePanel::animate (double seconds, int frame)
{
    if (! doodle.getToggleState()) return;
    time = seconds;
    doodle.seed = 20 + index * doodles::seedsPerDrawing + frame;
    doodle.repaint();
}

void ModulePanel::Frame::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();

    Canvas::paint (g, area, seed, [&] (Canvas& c)
    {
        c.thickness = 3.0f;
        c.shake = 1.4f;
        c.rectangle (area.reduced (3.0f), ink::white);
        c.thickness = 1.4f;
        c.line ({ 12, 152 }, { area.getRight() - 12, 151 });
    });
}

void ModulePanel::mouseDown (const juce::MouseEvent& e)
{
    grabbedAt = e.getEventRelativeTo (this).getPosition();
}

void ModulePanel::mouseDrag (const juce::MouseEvent& e)
{
    if (! e.mods.isLeftButtonDown() || getParentComponent() == nullptr) return;

    if (! dragging)
    {
        if (e.getDistanceFromDragStart() < dragThreshold) return;
        dragging = true;
        juce::Desktop::getInstance().getAnimator().cancelAnimation (this, false);
        toFront (false);
    }

    const auto page = getParentComponent()->getLocalBounds();
    setBounds ((getLocalBounds() + e.getEventRelativeTo (getParentComponent()).getPosition() - grabbedAt).constrainedWithin (page));
    if (onDrag) onDrag();
}

void ModulePanel::mouseUp (const juce::MouseEvent&)
{
    if (std::exchange (dragging, false) && onDrop) onDrop();
}
