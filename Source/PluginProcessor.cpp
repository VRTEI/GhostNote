#include "PluginProcessor.h"
#include "PluginEditor.h"

GhostNotesProcessor::GhostNotesProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

bool GhostNotesProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void GhostNotesProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    midi.clear();

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 20.0 && *bpm < 400.0)
                    hostBpm.store (*bpm);
}

juce::AudioProcessorEditor* GhostNotesProcessor::createEditor()
{
    return new GhostNotesEditor (*this);
}

void GhostNotesProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement xml ("GHOSTNOTES");
    xml.setAttribute ("key", settings.key);
    xml.setAttribute ("preset", settings.presetIndex);
    xml.setAttribute ("chords", juce::String::fromUTF8 (settings.chords.c_str()));
    xml.setAttribute ("defBeats", settings.defaultBeats);
    xml.setAttribute ("startMidi", settings.startMidi);
    xml.setAttribute ("octaves", settings.octaves);
    xml.setAttribute ("detail", settings.detail);
    xml.setAttribute ("split", splitLayers ? 1 : 0);
    copyXmlToBinary (xml, destData);
}

void GhostNotesProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr || ! xml->hasTagName ("GHOSTNOTES"))
        return;

    const int numPresets = (int) gn::presets().size();
    settings.key = gn::clampi (xml->getIntAttribute ("key", settings.key), 0, 11);
    settings.presetIndex = gn::clampi (xml->getIntAttribute ("preset", settings.presetIndex), 0, numPresets - 1);
    settings.chords = xml->getStringAttribute ("chords", juce::String::fromUTF8 (settings.chords.c_str())).toStdString();
    settings.defaultBeats = xml->getDoubleAttribute ("defBeats", settings.defaultBeats);
    if (settings.defaultBeats <= 0.0 || settings.defaultBeats > 64.0) settings.defaultBeats = 4.0;
    settings.startMidi = gn::clampi (xml->getIntAttribute ("startMidi", settings.startMidi), 24, 96);
    settings.octaves = gn::clampi (xml->getIntAttribute ("octaves", settings.octaves), 1, 3);
    settings.detail = gn::clampi (xml->getIntAttribute ("detail", settings.detail), 0, 3);
    splitLayers = xml->getIntAttribute ("split", 0) != 0;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GhostNotesProcessor();
}
