#pragma once
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "Theory.h"

namespace ghost
{
const juce::Colour kStrong (0xff00E5FF);
const juce::Colour kColour (0xff8A5CFF);
const juce::Colour kSpice (0xffFF9F43);
}

//==============================================================================
class PreviewComponent : public juce::Component
{
public:
    void setData (const gn::Result& r, int startMidi, int octaves)
    {
        result = r;
        lo = startMidi;
        hi = startMidi + 12 * octaves;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff0B0E14));
        g.fillRoundedRectangle (b, 6.0f);

        const float labelW = 44.0f, topH = 22.0f;
        auto grid = b.withTrimmedLeft (labelW).withTrimmedTop (topH).reduced (0.0f, 2.0f);
        grid.removeFromRight (4.0f);
        const int rows = hi - lo + 1;
        const float rowH = grid.getHeight() / (float) rows;

        for (int m = lo; m <= hi; ++m)
        {
            const int pc = m % 12;
            const bool black = (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10);
            const float y = grid.getBottom() - (float) (m - lo + 1) * rowH;
            g.setColour (black ? juce::Colour (0xff10141D) : juce::Colour (0xff171C28));
            g.fillRect (grid.getX(), y, grid.getWidth(), rowH);
            g.setColour (juce::Colour (0x12ffffff));
            g.drawHorizontalLine ((int) y, grid.getX(), grid.getRight());
            if (! black && rowH >= 9.0f)
            {
                g.setColour (juce::Colour (0xff8791A7));
                g.setFont (juce::jmin (12.0f, rowH));
                g.drawText (juce::String (gn::noteName (pc)) + juce::String (m / 12),
                            (int) b.getX() + 2, (int) y, (int) labelW - 4, (int) rowH + 1,
                            juce::Justification::centredRight, false);
            }
        }

        if (result.notes.empty())
        {
            g.setColour (juce::Colour (0xff8791A7));
            g.setFont (15.0f);
            g.drawText ("Type chords above, e.g.  Am:4 G:4 F:2 E:2", grid.toNearestInt(), juce::Justification::centred, false);
            return;
        }

        const double total = juce::jmax (result.totalBeats, 4.0);
        const float ppb = grid.getWidth() / (float) total;

        for (double beat = 0.0; beat <= total + 0.001; beat += 1.0)
        {
            const bool bar = std::fmod (beat, 4.0) < 0.001;
            if (! bar && ppb < 6.0f) continue;
            g.setColour (bar ? juce::Colour (0x30ffffff) : juce::Colour (0x10ffffff));
            g.drawVerticalLine ((int) (grid.getX() + (float) beat * ppb), grid.getY(), grid.getBottom());
        }

        for (const auto& n : result.notes)
        {
            const float x = grid.getX() + (float) n.start * ppb;
            const float w = juce::jmax (2.0f, (float) n.length * ppb);
            const float y = grid.getBottom() - (float) (n.pitch - lo + 1) * rowH;
            const juce::Colour c = n.tier == 0 ? ghost::kStrong : (n.tier == 1 ? ghost::kColour : ghost::kSpice);
            g.setColour (c.withAlpha (n.tier == 0 ? 0.85f : 0.55f));
            g.fillRoundedRectangle (x + 0.5f, y + 1.0f, w - 1.0f, juce::jmax (2.0f, rowH - 2.0f), 2.0f);
        }

        g.setFont (12.0f);
        for (const auto& c : result.chords)
        {
            const float x = grid.getX() + (float) c.startBeat * ppb;
            const float w = (float) c.lengthBeats * ppb;
            g.setColour (juce::Colour (0x40ffffff));
            g.drawVerticalLine ((int) x, b.getY(), grid.getBottom());
            g.setColour (juce::Colours::white);
            if (w > 14.0f)
                g.drawText (juce::String::fromUTF8 (c.name.c_str()), (int) x + 3, (int) b.getY() + 2, (int) w - 3, 18,
                            juce::Justification::centredLeft, true);
        }
    }

private:
    gn::Result result;
    int lo = 60, hi = 84;
};

//==============================================================================
class DragHandle : public juce::Component
{
public:
    std::function<juce::File()> getFile;

    DragHandle() { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (juce::Colour (0xff8A5CFF));
        g.fillRoundedRectangle (b, 6.0f);
        g.setColour (juce::Colours::white);
        g.setFont (14.0f);
        g.drawText ("DRAG MIDI  ->  FL piano roll", getLocalBounds(), juce::Justification::centred, false);
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        dragged = false;
        file = getFile ? getFile() : juce::File();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragged && e.getDistanceFromDragStart() > 8 && file.existsAsFile())
        {
            dragged = true;
            juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (file.getFullPathName()), false, this, nullptr);
        }
    }

    void mouseUp (const juce::MouseEvent&) override { dragged = false; }

private:
    juce::File file;
    bool dragged = false;
};

//==============================================================================
class GhostNotesEditor : public juce::AudioProcessorEditor
{
public:
    explicit GhostNotesEditor (GhostNotesProcessor&);
    ~GhostNotesEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void refresh();
    juce::File prepareMidiFile();

    GhostNotesProcessor& proc;
    gn::Result result;

    juce::ComboBox keyBox, scaleBox, detailBox, startBox, octBox, lenBox, exampleBox;
    juce::Label keyL, scaleL, detailL, startL, octL, lenL, exampleL, chordL, status;
    juce::TextEditor chordBox;
    juce::TextButton detectBtn { "Detect key" }, saveBtn { "Save .mid" };
    juce::ToggleButton splitBtn { "Split into 3 channels" };
    DragHandle dragHandle;
    PreviewComponent preview;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GhostNotesEditor)
};
