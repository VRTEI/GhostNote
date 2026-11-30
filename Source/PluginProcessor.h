#pragma once
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Theory.h"

// A silent instrument: it exists so the user gets a channel in FL Studio whose piano roll
// holds the "ghost" guide notes. All the work happens in the editor (MIDI file generation).
class GhostNotesProcessor : public juce::AudioProcessor
{
public:
    GhostNotesProcessor();
    ~GhostNotesProcessor() override = default;

    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "GhostNotes"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    gn::Settings settings;      // touched from the message thread only
    bool splitLayers = false;   // message thread only
    std::atomic<double> hostBpm { 120.0 };

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GhostNotesProcessor)
};
