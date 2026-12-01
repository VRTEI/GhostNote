#pragma once
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "Theory.h"

// All visible text is Russian (UTF-8 in source, compiled with /utf-8 on MSVC).
namespace ghost
{
const juce::Colour kStrong (0xff00E5FF);
const juce::Colour kColour (0xff8A5CFF);
const juce::Colour kSpice (0xffFF9F43);
const juce::Colour kBg (0xff0A0D14);
const juce::Colour kCard (0xff131823);
const juce::Colour kCardLine (0xff252E42);
const juce::Colour kText (0xffE8ECF6);
const juce::Colour kMuted (0xff8791A7);

inline juce::String ru (const char* utf8) { return juce::String::fromUTF8 (utf8); }
inline juce::String ru (const std::string& utf8) { return juce::String::fromUTF8 (utf8.c_str()); }
}

//==============================================================================
class GhostLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GhostLookAndFeel()
    {
        using namespace ghost;
        setColour (juce::ResizableWindow::backgroundColourId, kBg);
        setColour (juce::ComboBox::textColourId, kText);
        setColour (juce::ComboBox::arrowColourId, kStrong);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff161C2A));
        setColour (juce::PopupMenu::textColourId, kText);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, kColour);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::PopupMenu::headerTextColourId, kMuted);
        setColour (juce::TextButton::textColourOffId, kText);
        setColour (juce::TextButton::textColourOnId, kText);
        setColour (juce::Label::textColourId, kMuted);
        setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0F131D));
        setColour (juce::TextEditor::textColourId, kText);
        setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff2D3850));
        setColour (juce::TextEditor::focusedOutlineColourId, kStrong);
        setColour (juce::TextEditor::highlightColourId, kColour.withAlpha (0.5f));
        setColour (juce::CaretComponent::caretColourId, kStrong);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box) override
    {
        juce::ignoreUnused (isButtonDown, buttonX, buttonY, buttonW, buttonH);
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
        const bool hot = box.isMouseOver (true);
        g.setColour (juce::Colour (hot ? 0xff222B40 : 0xff1A2132));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (box.hasKeyboardFocus (true) ? ghost::kStrong : juce::Colour (hot ? 0xff4A5B80 : 0xff2D3850));
        g.drawRoundedRectangle (r, 8.0f, 1.2f);

        juce::Path p;
        const float cx = (float) width - 18.0f, cy = (float) height * 0.5f;
        p.addTriangle (cx - 5.0f, cy - 2.5f, cx + 5.0f, cy - 2.5f, cx, cy + 3.5f);
        g.setColour (ghost::kStrong);
        g.fillPath (p);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bg,
                               bool highlighted, bool down) override
    {
        juce::ignoreUnused (bg);
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const juce::Colour c1 = down ? juce::Colour (0xff2A3A5A) : (highlighted ? juce::Colour (0xff2B3856) : juce::Colour (0xff222C44));
        g.setGradientFill (juce::ColourGradient (c1.brighter (0.15f), 0.0f, r.getY(), c1, 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (highlighted ? ghost::kStrong.withAlpha (0.8f) : juce::Colour (0xff3A4766));
        g.drawRoundedRectangle (r, 8.0f, 1.2f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool down) override
    {
        juce::ignoreUnused (down);
        auto r = b.getLocalBounds().toFloat();
        const float sw = 38.0f, sh = 20.0f;
        juce::Rectangle<float> track (r.getX(), r.getCentreY() - sh * 0.5f, sw, sh);
        const bool on = b.getToggleState();
        g.setColour (on ? ghost::kColour : juce::Colour (0xff2A3248));
        g.fillRoundedRectangle (track, sh * 0.5f);
        g.setColour (juce::Colours::white);
        const float kx = on ? track.getRight() - sh + 2.0f : track.getX() + 2.0f;
        g.fillEllipse (kx, track.getY() + 2.0f, sh - 4.0f, sh - 4.0f);
        g.setColour (highlighted ? juce::Colours::white : juce::Colour (0xffC9D1E3));
        g.setFont (13.0f);
        g.drawText (b.getButtonText(), (int) (r.getX() + sw + 10.0f), 0, (int) (r.getWidth() - sw - 10.0f), (int) r.getHeight(),
                    juce::Justification::centredLeft, true);
    }
};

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
        g.fillRoundedRectangle (b, 8.0f);

        const float labelW = 44.0f, topH = 22.0f;
        auto grid = b.withTrimmedLeft (labelW).withTrimmedTop (topH).reduced (0.0f, 3.0f);
        grid.removeFromRight (6.0f);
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
                g.setColour (pc == 0 ? ghost::kText : ghost::kMuted);
                g.setFont (juce::jmin (12.0f, rowH));
                g.drawText (juce::String (gn::noteName (pc)) + juce::String (m / 12),
                            (int) b.getX() + 2, (int) y, (int) labelW - 6, (int) rowH + 1,
                            juce::Justification::centredRight, false);
            }
        }

        if (result.notes.empty())
        {
            g.setColour (ghost::kMuted);
            g.setFont (16.0f);
            g.drawText (ghost::ru ("Впиши аккорды выше, например:  Am G F E"), grid.toNearestInt(), juce::Justification::centred, false);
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

        g.setFont (13.0f);
        for (const auto& c : result.chords)
        {
            const float x = grid.getX() + (float) c.startBeat * ppb;
            const float w = (float) c.lengthBeats * ppb;
            g.setColour (juce::Colour (0x40ffffff));
            g.drawVerticalLine ((int) x, b.getY(), grid.getBottom());
            g.setColour (juce::Colours::white);
            if (w > 14.0f)
                g.drawText (ghost::ru (c.name), (int) x + 4, (int) b.getY() + 2, (int) w - 4, 18,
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
        const float k = hover ? 0.12f : 0.0f;
        g.setGradientFill (juce::ColourGradient (ghost::kColour.brighter (k), b.getX(), 0.0f,
                                                 ghost::kStrong.darker (0.25f).brighter (k), b.getRight(), 0.0f, false));
        g.fillRoundedRectangle (b, 12.0f);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawRoundedRectangle (b, 12.0f, 1.2f);

        // little piano-roll icon
        const float ix = b.getX() + 16.0f, iy = b.getCentreY() - 16.0f;
        g.setColour (juce::Colours::white.withAlpha (0.95f));
        g.fillRoundedRectangle (ix, iy, 26.0f, 7.0f, 3.0f);
        g.fillRoundedRectangle (ix + 8.0f, iy + 12.0f, 24.0f, 7.0f, 3.0f);
        g.fillRoundedRectangle (ix + 3.0f, iy + 24.0f, 20.0f, 7.0f, 3.0f);

        auto text = getLocalBounds().withTrimmedLeft (66).withTrimmedRight (10);
        g.setColour (juce::Colours::white);
        g.setFont (17.0f);
        g.drawText (ghost::ru ("ПЕРЕТАЩИ СЮДА В FL STUDIO"), text.removeFromTop (getHeight() / 2 + 4), juce::Justification::bottomLeft, true);
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.setFont (12.5f);
        g.drawText (ghost::ru ("Зажми мышью и отпусти в piano roll канала GhostNotes"), text, juce::Justification::topLeft, true);
    }

    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }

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
    bool dragged = false, hover = false;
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
    void drawCard (juce::Graphics&, juce::Rectangle<int> r, int number, const juce::String& title, juce::Colour accent);

    GhostLookAndFeel laf; // declared first: destroyed last
    GhostNotesProcessor& proc;
    gn::Result result;

    juce::ComboBox keyBox, scaleBox, detailBox, startBox, octBox, lenBox, exampleBox;
    juce::Label keyL, scaleL, detailL, startL, octL, lenL, exampleL, chordL, chordHint, scaleHint, status;
    juce::TextEditor chordBox;
    juce::TextButton detectBtn, saveBtn;
    juce::ToggleButton splitBtn;
    DragHandle dragHandle;
    PreviewComponent preview;

    juce::Rectangle<int> card1, card2, card3, cardPreview, legendArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GhostNotesEditor)
};
