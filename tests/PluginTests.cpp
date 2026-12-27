#include "Check.h"
#include "PluginProcessor.h"
#include "ui/PluginEditor.h"

#include <set>

namespace
{
    constexpr double sr = 48000.0;

    void set (LowfeyProcessor& p, const char* id, float value)
    {
        auto* parameter = p.parameters.getParameter (id);
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    }

    float get (LowfeyProcessor& p, const char* id)      { return p.parameters.getRawParameterValue (id)->load(); }

    /** Plays noise and returns the level that comes out, or -1 if there was something that was not a number. */
    float play (LowfeyProcessor& p, int channels = 2, int blocks = 40, int blockSize = 512, float volume = 0.3f)
    {
        juce::Random random (1);
        juce::AudioBuffer<float> audio (channels, blockSize);
        juce::MidiBuffer midi;
        float level = 0.0f;

        for (int b = 0; b < blocks; ++b)
        {
            for (int ch = 0; ch < channels; ++ch)
                for (int i = 0; i < blockSize; ++i) audio.setSample (ch, i, volume * (random.nextFloat() * 2.0f - 1.0f));

            p.processBlock (audio, midi);

            for (int ch = 0; ch < channels; ++ch)
                for (int i = 0; i < blockSize; ++i)
                    if (! std::isfinite (audio.getSample (ch, i))) return -1.0f;

            level = juce::jmax (level, audio.getMagnitude (0, blockSize));
        }

        return level;
    }

    void testParameters()
    {
        LowfeyProcessor p;
        std::set<juce::String> ids;
        bool texts = true;

        for (auto* parameter : p.getParameters())
        {
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter);
            ids.insert (ranged->paramID);

            // What is written has to be understood when it is typed.
            for (const auto v : { 0.0f, 0.37f, 1.0f })
            {
                const auto text = ranged->getText (v, 100);
                const auto again = ranged->getText (ranged->getValueForText (text), 100);
                if (text != again) { texts = false; std::printf ("       %s: %s, %s\n", ranged->paramID.toRawUTF8(), text.toRawUTF8(), again.toRawUTF8()); }
            }
        }

        check ((int) ids.size() == p.getParameters().size(), "every parameter has its own id");
        check (texts, "values can be typed as they are shown");
        check (p.getBypassParameter() != nullptr, "the host can bypass it");

        set (p, "phone_model", 3.0f);
        set (p, "high_cut", 5000.0f);
        set (p, "noise_mode", 2.0f);
        const auto s = params::Reader (p.parameters).read();
        check (s.phone.model == lowfey::megaphone && std::abs (s.highCut - 5000.0f) < 1.0f && s.noiseMode == lowfey::noiseWithSound && s.tape.on && ! s.bypass,
               "the engine reads the right parameters");
    }

    void testPresets()
    {
        LowfeyProcessor p;
        p.prepareToPlay (sr, 512);
        bool ids = true;

        for (int i = 0; i < (int) presets::getAll().size(); ++i)
        {
            const auto& preset = presets::getAll()[(size_t) i];
            p.loadPreset (i);
            p.reset();

            for (auto& [id, value] : preset.values)
            {
                ids = ids && p.parameters.getParameter (id) != nullptr;
                if (std::abs (get (p, id) - value) > 0.01f * juce::jmax (1.0f, std::abs (value))) { ids = false; std::printf ("       %s: %s\n", preset.name, id); }
            }

            const auto level = play (p);
            std::printf ("       %-22s peak %.2f\n", preset.name, (double) level);
            check (level > 0.02f && level < 1.5f && p.getPresetName() == preset.name, "the preset sounds");
        }

        check (ids, "presets only use parameters that exist, with valid values");

        p.loadPreset (4);
        const auto before = presets::take (p);
        p.throwDice();
        const auto after = presets::take (p);
        check (before != after && p.getPresetName() == "dice!", "the die changes things");
        p.undo();
        check (presets::take (p) == before && p.getPresetName() == presets::getAll()[4].name, "undo");
        p.undo();
        check (presets::take (p) == after, "undo the undo");

        bool alive = true;
        set (p, "output", -3.0f);
        for (int i = 0; i < 100; ++i)
        {
            p.throwDice();
            alive = alive && (get (p, "tape_on") + get (p, "vinyl_on") + get (p, "clip_on") + get (p, "bits_on") + get (p, "mp3_on") + get (p, "phone_on")) > 0.0f
                          && std::abs (get (p, "output") + 3.0f) < 0.01f;
        }
        check (alive, "the die always switches something on, and leaves the volume alone");
    }

    void testState()
    {
        LowfeyProcessor a, b;
        a.throwDice();
        set (a, "clip_drive", 21.0f);
        juce::MemoryBlock saved;
        a.getStateInformation (saved);
        b.setStateInformation (saved.getData(), (int) saved.getSize());

        double difference = 0.0;
        for (int i = 0; i < a.getParameters().size(); ++i)
            difference = juce::jmax (difference, (double) std::abs (a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()));
        check (difference < 1.0e-4 && b.getPresetName() == "dice!", "projects are saved and loaded");

        b.setStateInformation ("rubbish", 7);
        check (std::abs (get (b, "clip_drive") - 21.0f) < 0.01f, "broken projects are ignored");
    }

    void testOrder()
    {
        const lowfey::Order mixed { 5, 1, 0, 4, 2, 3 };
        LowfeyProcessor a, b;
        check (a.getOrder() == lowfey::defaultOrder, "the default order");
        a.changeOrder (mixed);
        juce::MemoryBlock saved;
        a.getStateInformation (saved);
        b.setStateInformation (saved.getData(), (int) saved.getSize());
        check (b.getOrder() == mixed, "the order is saved in the project");

        for (const auto* wrong : { "", "tape", "tape tape clip bits mp3 phone", "tape vinyl clip bits mp3 toaster" })
            check (params::orderFromText (wrong) == lowfey::defaultOrder, "a broken order becomes the default one");

        a.undo();
        check (a.getOrder() == lowfey::defaultOrder, "a move can be undone");
        a.undo();
        a.loadPreset (3);
        check (a.getOrder() == lowfey::defaultOrder, "presets use the default order");
        a.undo();
        check (a.getOrder() == mixed, "and undoing them brings the order back");

        // With the mouse, from the drawing of the tape to the place of the mp3.
        LowfeyProcessor p;
        const std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        auto* page = editor->getChildComponent (0);
        std::vector<ModulePanel*> panels (6);
        for (auto* c : page->getChildren())
            if (auto* m = dynamic_cast<ModulePanel*> (c)) panels[(size_t) m->index] = m;

        auto& tape = *panels[0];
        juce::Component* doodle = nullptr;
        for (auto* c : tape.getChildren()) if (c->getName() == "Tape drawing") doodle = c;
        const auto places = [&] { std::vector<juce::Point<int>> v; for (auto* m : panels) v.push_back (m->getPosition()); return v; };
        const auto start = places();

        const auto send = [&] (void (juce::MouseListener::*what) (const juce::MouseEvent&), juce::Point<float> onPage, juce::Point<float> pressedOnPage)
        {
            const auto now = juce::Time::getCurrentTime();
            const auto at = [&] (juce::Point<float> q) { return doodle->getLocalPoint (page, q); };
            const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), at (onPage), juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0,
                                      doodle, doodle, now, at (pressedOnPage), now, 1, onPage != pressedOnPage);
            (static_cast<juce::MouseListener*> (doodle)->*what) (e);
            (static_cast<juce::MouseListener*> (&tape)->*what) (e);
        };

        const auto press = (tape.getPosition() + juce::Point<int> (120, 90)).toFloat();
        const auto target = press + (start[4] - start[0]).toFloat() + juce::Point<float> (15, -10);
        send (&juce::MouseListener::mouseDown, press, press);
        send (&juce::MouseListener::mouseDrag, target, press);
        check (tape.isBeingDragged() && tape.getPosition() == start[4] + juce::Point<int> (15, -10), "the panel follows the mouse");
        check (panels[1]->getPosition() == start[0] && panels[4]->getPosition() == start[3] && panels[5]->getPosition() == start[5], "the others make room");
        check (p.getOrder() == lowfey::defaultOrder, "the sound does not change until it is dropped");
        send (&juce::MouseListener::mouseUp, target, press);
        check (p.getOrder() == lowfey::Order { 1, 2, 3, 4, 0, 5 } && tape.getPosition() == start[4], "it stays where it is dropped");
        check (get (p, "tape_on") > 0.5f, "dragging a drawing does not switch it off");

        p.undo();
        dynamic_cast<LowfeyEditor&> (*editor).showMoment (1.0, 0.0f);
        check (places() == start, "undo moves it back");
    }

    void testAudio()
    {
        LowfeyProcessor p;
        p.prepareToPlay (sr, 512);
        check (p.getLatencySamples() == 34, "the host knows the delay");
        set (p, "mp3_on", 1.0f);
        p.prepareToPlay (sr, 512);
        check (p.getLatencySamples() == 34 + 1024, "and that the codec adds more");

        const auto stereo = juce::AudioChannelSet::stereo(), mono = juce::AudioChannelSet::mono();
        check (p.checkBusesLayoutSupported ({ { stereo }, { stereo } }) && p.checkBusesLayoutSupported ({ { mono }, { stereo } })
               && p.checkBusesLayoutSupported ({ { mono }, { mono } }) && ! p.checkBusesLayoutSupported ({ { stereo }, { mono } }), "mono and stereo");

        LowfeyProcessor single;
        single.setBusesLayout ({ { mono }, { mono } });
        single.prepareToPlay (sr, 64);
        check (play (single, 1, 20, 1000) > 0.05f, "one channel, with blocks longer than announced");

        set (p, "bypass", 1.0f);
        p.prepareToPlay (sr, 512);
        checkNear (play (p, 2, 40, 512, 0.3f), 0.3, 0.002, "bypass");

        // Speed, with everything on.
        LowfeyProcessor busy;
        for (const auto* id : { "clip_on", "bits_on", "mp3_on", "phone_on" }) set (busy, id, 1.0f);
        busy.prepareToPlay (sr, 512);
        const auto start = juce::Time::getMillisecondCounterHiRes();
        play (busy, 2, 1000);
        const auto took = (juce::Time::getMillisecondCounterHiRes() - start) / 1000.0;
        std::printf ("       with everything on it uses %.1f %% of one core\n", 100.0 * took / (1000 * 512 / sr));
        check (took < 0.5 * 1000 * 512 / sr, "it is fast enough");
    }

    juce::Image draw (LowfeyEditor& editor, float scale)
    {
        return editor.createComponentSnapshot (editor.getLocalBounds(), true, scale);
    }

    void testEditor()
    {
        LowfeyProcessor p;
        p.prepareToPlay (sr, 512);

        for (const auto scale : { 0.6f, 1.0f, 1.5f, 2.0f })
        {
            const std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
            editor->setSize (juce::roundToInt (LowfeyEditor::width * scale), juce::roundToInt (LowfeyEditor::height * scale));
            for (const auto level : { 0.0f, 0.5f, 2.0f }) dynamic_cast<LowfeyEditor&> (*editor).showMoment (3.0, level);
            const auto image = draw (dynamic_cast<LowfeyEditor&> (*editor), 1.0f);

            // Black and white, with a little red.
            int dark = 0, coloured = 0, other = 0;
            for (int y = 0; y < image.getHeight(); y += 2)
                for (int x = 0; x < image.getWidth(); x += 2)
                {
                    const auto c = image.getPixelAt (x, y);
                    if (c.getSaturation() > 0.1f) ++coloured;
                    else if (c.getBrightness() < 0.1f) ++dark;
                    else if (c.getBrightness() < 0.99f) ++other;
                }
            const auto total = image.getWidth() * image.getHeight() / 4;
            check (dark > total / 25 && coloured > 0 && coloured < total / 50 && other < total / 10, "the window is mostly black and white");
            editor->setSize (LowfeyEditor::width, LowfeyEditor::height);
        }
    }

    int takeScreenshot (const juce::StringArray& arguments)
    {
        LowfeyProcessor p;
        p.prepareToPlay (sr, 512);

        // --screenshot file [zoom] [level] [parameter=value...]
        for (int i = 4; i < arguments.size(); ++i)
        {
            const auto id = arguments[i].upToFirstOccurrenceOf ("=", false, false);
            if (p.parameters.getParameter (id) == nullptr) return 1;
            set (p, id.toRawUTF8(), arguments[i].fromFirstOccurrenceOf ("=", false, false).getFloatValue());
        }

        const std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        auto& e = dynamic_cast<LowfeyEditor&> (*editor);
        e.showMoment (7.35, arguments.size() > 3 ? arguments[3].getFloatValue() : 0.4f);

        const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (arguments[1]);
        file.deleteFile();
        juce::FileOutputStream stream (file);
        return stream.openedOk() && juce::PNGImageFormat().writeImageToStream (draw (e, arguments.size() > 2 ? arguments[2].getFloatValue() : 1.0f), stream) ? 0 : 1;
    }
}

int main (int count, char** arguments)
{
    const juce::ScopedJuceInitialiser_GUI juceIsRunning;

    if (const juce::StringArray all (arguments + 1, count - 1); all.size() > 1 && all[0] == "--screenshot")
        return takeScreenshot (all);

    const std::pair<const char*, void (*)()> groups[] = {
        { "parameters", testParameters }, { "presets", testPresets }, { "state", testState }, { "order", testOrder }, { "audio", testAudio }, { "editor", testEditor } };

    for (auto& [name, run] : groups)
        if (count < 2 || juce::String (arguments[1]) == name)
        {
            std::printf ("%s\n", name);
            run();
        }

    std::printf ("%d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
