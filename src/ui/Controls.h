#pragma once

#include "../Parameters.h"
#include "Doodles.h"

/** Draws menus and text boxes like the rest of the window. */
class PaintLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PaintLookAndFeel();

    void drawPopupMenuBackgroundWithOptions (juce::Graphics&, int width, int height, const juce::PopupMenu::Options&) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool isSeparator, bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
                            const juce::String& text, const juce::String& shortcut, const juce::Drawable*, const juce::Colour*) override;
    void getIdealPopupMenuItemSize (const juce::String& text, bool isSeparator, int standardHeight, int& width, int& height) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isDown, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label& label) override    { label.setBounds ({}); }    // The box writes it.
};

/** Drag it, use the wheel, double click for the default value or right click to type one. */
class Knob : public juce::Slider
{
public:
    static constexpr int width = 58, height = 68;

    Knob (juce::AudioProcessorValueTreeState&, const juce::String& id);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override      { repaint(); }
    void mouseExit (const juce::MouseEvent&) override       { repaint(); }

private:
    void openTextBox();

    const ParameterInfo& info;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    std::unique_ptr<juce::TextEditor> textBox;
    bool ignoringDrag = false;
};

class Choice : public juce::ComboBox
{
public:
    Choice (juce::AudioProcessorValueTreeState&, const juce::String& id);

private:
    std::optional<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

/** A button that is a drawing. */
class DrawnButton : public juce::Button
{
public:
    using Drawing = std::function<void (Canvas&, juce::Rectangle<float>, bool isOver, bool isOn)>;

    DrawnButton (const juce::String& name, const juce::String& hint, Drawing);
    void paintButton (juce::Graphics&, bool isOver, bool isDown) override;
    void mouseDrag (const juce::MouseEvent&) override;

    int seed = 1;
    bool movesItsPanel = false;     // Then, dragging it is not a click.

private:
    Drawing drawing;
};

/** A module: its switch, its choice, its four knobs and a drawing, which is also a switch.
    It can be dragged from anywhere but the knobs and the choice. */
class ModulePanel : public juce::Component,
                    public juce::SettableTooltipClient
{
public:
    static constexpr int width = 260, height = 236;
    static constexpr int dragThreshold = 6;

    ModulePanel (juce::AudioProcessorValueTreeState&, int index);

    void resized() override;
    void animate (double seconds, int frame);

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool isBeingDragged() const     { return dragging; }

    std::function<void()> onDrag, onDrop;
    const int index;

private:
    struct Frame : juce::Component
    {
        int seed = 1;
        void paint (juce::Graphics&) override;
    };

    Frame background;
    juce::Point<int> grabbedAt;
    bool dragging = false;
    double time = 0.0;
    DrawnButton title, doodle;
    Choice choice;
    juce::OwnedArray<Knob> knobs;
    juce::AudioProcessorValueTreeState::ButtonAttachment titleAttachment, doodleAttachment;
};
