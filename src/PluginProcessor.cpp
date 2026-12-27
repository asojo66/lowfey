#include "PluginProcessor.h"
#include "ui/PluginEditor.h"

LowfeyProcessor::LowfeyProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo())
                                       .withOutput ("Output", juce::AudioChannelSet::stereo())),
      parameters (*this, nullptr, "Lowfey", params::createLayout()),
      reader (parameters)
{
    parameters.addParameterListener ("mp3_on", this);
}

LowfeyProcessor::~LowfeyProcessor()
{
    parameters.removeParameterListener ("mp3_on", this);
    cancelPendingUpdate();
}

void LowfeyProcessor::prepareToPlay (double sampleRate, int longestBlock)
{
    engine.prepare (sampleRate);
    spare.assign ((std::size_t) juce::jmax (longestBlock, lowfey::maxChunk), 0.0f);
    prepared = true;
    handleAsyncUpdate();
}

void LowfeyProcessor::handleAsyncUpdate()
{
    if (prepared) setLatencySamples (engine.getLatency (reader.read().mp3.on));
}

bool LowfeyProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto in = layout.getMainInputChannelSet(), out = layout.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (out == stereo && (in == stereo || in == mono)) || (out == mono && in == mono);
}

void LowfeyProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    run (audio, false);
}

void LowfeyProcessor::processBlockBypassed (juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    run (audio, true);
}

void LowfeyProcessor::run (juce::AudioBuffer<float>& audio, bool bypassed)
{
    const juce::ScopedNoDenormals noDenormals;
    const auto samples = audio.getNumSamples();
    if (! prepared || samples == 0 || audio.getNumChannels() == 0) return;

    auto settings = reader.read();
    settings.bypass = settings.bypass || bypassed;

    lowfey::Transport transport;

    if (auto* head = getPlayHead())
        if (const auto position = head->getPosition())
        {
            transport.playing = position->getIsPlaying() || wrapperType == wrapperType_Standalone;
            transport.bpm = position->getBpm().orFallback (120.0);
            transport.hasPosition = position->getPpqPosition().hasValue();
            transport.ppq = position->getPpqPosition().orFallback (0.0);
        }

    // Hosts may send blocks that are longer than announced, so a single channel is done in pieces.
    const auto hasRight = audio.getNumChannels() > 1;
    const auto piece = hasRight ? samples : (int) spare.size();
    auto* left = audio.getWritePointer (0);
    auto* right = hasRight ? audio.getWritePointer (1) : nullptr;
    if (hasRight && getMainBusNumInputChannels() == 1) std::copy_n (left, samples, right);

    for (int start = 0; start < samples; start += piece)
    {
        const auto n = juce::jmin (piece, samples - start);
        auto* l = left + start;
        auto* r = hasRight ? right + start : spare.data();
        if (! hasRight) std::copy_n (l, n, r);

        engine.process (l, r, n, settings, transport);
        transport.ppq += n * transport.bpm / 60.0 / getSampleRate();

        if (! hasRight)
            for (int i = 0; i < n; ++i) l[i] = 0.5f * (l[i] + r[i]);
    }

    const auto level = audio.getMagnitude (0, samples);
    if (level > peak.load()) peak = level;
}

void LowfeyProcessor::rememberForUndo()
{
    undoValues = presets::take (*this);
    undoName = getPresetName();
}

void LowfeyProcessor::loadPreset (int index)
{
    const auto& all = presets::getAll();
    if (! juce::isPositiveAndBelow (index, (int) all.size())) return;

    rememberForUndo();
    presets::apply (*this, all[(std::size_t) index]);
    parameters.state.setProperty ("preset", all[(std::size_t) index].name, nullptr);
}

void LowfeyProcessor::throwDice()
{
    rememberForUndo();
    presets::randomise (*this, random);
    parameters.state.setProperty ("preset", "dice!", nullptr);
}

void LowfeyProcessor::undo()
{
    if (! canUndo()) return;

    // Undoing twice brings the change back.
    const auto values = std::exchange (undoValues, presets::take (*this));
    const auto name = std::exchange (undoName, getPresetName());
    presets::restore (*this, values);
    parameters.state.setProperty ("preset", name, nullptr);
}

void LowfeyProcessor::getStateInformation (juce::MemoryBlock& block)
{
    if (const auto xml = parameters.copyState().createXml()) copyXmlToBinary (*xml, block);
}

void LowfeyProcessor::setStateInformation (const void* data, int size)
{
    if (const auto xml = getXmlFromBinary (data, size); xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* LowfeyProcessor::createEditor()
{
    return new LowfeyEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LowfeyProcessor();
}
