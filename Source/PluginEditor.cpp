#include "PluginEditor.h"

namespace
{
juce::String u8 (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }

struct Example { const char* label; const char* chords; };
const Example kExamples[] = {
    { "Andalusian: Am G F E",           "Am:4 G:4 F:4 E:4" },
    { "Pop: Am F C G",                  "Am:4 F:4 C:4 G:4" },
    { "Mixed lengths: Am:4 F:2 G:2",    "Am:4 F:2 G:2" },
    { "Only 2 chords: Dm / A",          "Dm:8 A:8" },
    { "3 chords: Cm Ab Bb",             "Cm:4 Ab:4 Bb:8" },
    { "8 short chords (1 beat)",        "Am:1 Am:1 G:1 G:1 F:1 F:1 E:2" },
    { "Trap: Fm Db Eb C",               "Fm:4 Db:4 Eb:4 C:4" },
    { "Jazz: Dm7 G7 Cmaj7",             "Dm7:4 G7:4 Cmaj7:8" },
};

void styleLabel (juce::Label& l, const juce::String& text, juce::Component& attachTo)
{
    l.setText (text, juce::dontSendNotification);
    l.setColour (juce::Label::textColourId, juce::Colour (0xff8791A7));
    l.setFont (12.0f);
    l.setJustificationType (juce::Justification::bottomLeft);
    l.attachToComponent (&attachTo, false);
}
}

GhostNotesEditor::GhostNotesEditor (GhostNotesProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    // ---- combo boxes
    for (int pc = 0; pc < 12; ++pc) keyBox.addItem (gn::noteName (pc), pc + 1);

    {
        std::string lastGroup;
        const auto& list = gn::presets();
        for (size_t i = 0; i < list.size(); ++i)
        {
            if (! lastGroup.empty() && list[i].group != lastGroup) scaleBox.addSeparator();
            lastGroup = list[i].group;
            scaleBox.addItem (u8 (list[i].group + " | " + list[i].name), (int) i + 1);
        }
    }

    detailBox.addItem ("1. Core (chord tones)", 1);
    detailBox.addItem ("2. Smooth (+ safe notes)", 2);
    detailBox.addItem ("3. Colourful (+ tension)", 3);
    detailBox.addItem ("4. Chromatic (+ approach)", 4);

    startBox.addItem ("C3", 1); startBox.addItem ("C4", 2); startBox.addItem ("C5", 3); startBox.addItem ("C6", 4);
    octBox.addItem ("1 octave", 1); octBox.addItem ("2 octaves", 2); octBox.addItem ("3 octaves", 3);
    lenBox.addItem ("1 beat", 1); lenBox.addItem ("2 beats", 2); lenBox.addItem ("4 beats (bar)", 3); lenBox.addItem ("8 beats (2 bars)", 4);

    for (int i = 0; i < (int) (sizeof (kExamples) / sizeof (kExamples[0])); ++i)
        exampleBox.addItem (kExamples[i].label, i + 1);
    exampleBox.setTextWhenNothingSelected ("Pick an example...");

    styleLabel (keyL, "Key (tonic)", keyBox);
    styleLabel (scaleL, "Genre | scale", scaleBox);
    styleLabel (detailL, "Note detail", detailBox);
    styleLabel (startL, "Lowest octave", startBox);
    styleLabel (octL, "Range", octBox);
    styleLabel (lenL, "Chord length if not given", lenBox);
    styleLabel (exampleL, "Examples", exampleBox);

    for (auto* c : { &keyBox, &scaleBox, &detailBox, &startBox, &octBox, &lenBox, &exampleBox })
        addAndMakeVisible (*c);

    // ---- chord text
    chordL.setText ("Chord progression  (any count, any length:  Am:4  F:2  G:1.5  Em:1bar  - separate with space, comma or |)", juce::dontSendNotification);
    chordL.setColour (juce::Label::textColourId, juce::Colour (0xff8791A7));
    chordL.setFont (12.0f);
    addAndMakeVisible (chordL);

    chordBox.setMultiLine (true, true);
    chordBox.setReturnKeyStartsNewLine (true);
    chordBox.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff141923));
    chordBox.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    chordBox.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff2B3447));
    addAndMakeVisible (chordBox);

    // ---- buttons
    addAndMakeVisible (detectBtn);
    addAndMakeVisible (saveBtn);
    addAndMakeVisible (splitBtn);
    addAndMakeVisible (dragHandle);
    addAndMakeVisible (preview);

    status.setColour (juce::Label::textColourId, juce::Colour (0xffC9D1E3));
    status.setFont (13.0f);
    status.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (status);

    // ---- initial values from the processor
    const auto& s = proc.settings;
    keyBox.setSelectedId (s.key + 1, juce::dontSendNotification);
    scaleBox.setSelectedId (s.presetIndex + 1, juce::dontSendNotification);
    detailBox.setSelectedId (s.detail + 1, juce::dontSendNotification);
    startBox.setSelectedId (gn::clampi ((s.startMidi - 36) / 12 + 1, 1, 4), juce::dontSendNotification);
    octBox.setSelectedId (s.octaves, juce::dontSendNotification);
    lenBox.setSelectedId (s.defaultBeats <= 1.0 ? 1 : (s.defaultBeats <= 2.0 ? 2 : (s.defaultBeats <= 4.0 ? 3 : 4)), juce::dontSendNotification);
    chordBox.setText (u8 (s.chords), false);
    splitBtn.setToggleState (proc.splitLayers, juce::dontSendNotification);

    // ---- callbacks
    auto readCombos = [this]
    {
        auto& st = proc.settings;
        st.key = gn::clampi (keyBox.getSelectedId() - 1, 0, 11);
        st.presetIndex = gn::clampi (scaleBox.getSelectedId() - 1, 0, (int) gn::presets().size() - 1);
        st.detail = gn::clampi (detailBox.getSelectedId() - 1, 0, 3);
        st.startMidi = 36 + 12 * gn::clampi (startBox.getSelectedId() - 1, 0, 3);
        st.octaves = gn::clampi (octBox.getSelectedId(), 1, 3);
        static const double lens[4] = { 1.0, 2.0, 4.0, 8.0 };
        st.defaultBeats = lens[gn::clampi (lenBox.getSelectedId() - 1, 0, 3)];
        refresh();
    };
    for (auto* c : { &keyBox, &scaleBox, &detailBox, &startBox, &octBox, &lenBox })
        c->onChange = readCombos;

    exampleBox.onChange = [this]
    {
        const int i = exampleBox.getSelectedId() - 1;
        if (i >= 0 && i < (int) (sizeof (kExamples) / sizeof (kExamples[0])))
        {
            chordBox.setText (kExamples[i].chords, false);
            refresh();
        }
    };

    chordBox.onTextChange = [this] { refresh(); };

    splitBtn.onClick = [this] { proc.splitLayers = splitBtn.getToggleState(); };

    detectBtn.onClick = [this]
    {
        refresh();
        const auto& list = gn::presets();
        const int k = gn::detectKey (result.chords, list[(size_t) proc.settings.presetIndex]);
        proc.settings.key = k;
        keyBox.setSelectedId (k + 1, juce::dontSendNotification);
        refresh();
    };

    saveBtn.onClick = [this]
    {
        auto f = prepareMidiFile();
        if (f.existsAsFile())
        {
            f.revealToUser();
            status.setText ("Saved: " + f.getFullPathName() + "\nDrag it from the folder into the FL Studio piano roll.", juce::dontSendNotification);
        }
        else
        {
            status.setText ("Nothing to save - type a chord progression first.", juce::dontSendNotification);
        }
    };

    dragHandle.getFile = [this] { return prepareMidiFile(); };

    setResizable (false, false);
    setSize (940, 640);
    refresh();
}

GhostNotesEditor::~GhostNotesEditor() = default;

void GhostNotesEditor::refresh()
{
    auto& s = proc.settings;
    s.chords = chordBox.getText().toStdString();
    result = gn::generate (s);
    preview.setData (result, s.startMidi, s.octaves);

    const auto& sp = gn::presets()[(size_t) gn::clampi (s.presetIndex, 0, (int) gn::presets().size() - 1)];
    juce::String text;
    text << (int) result.chords.size() << " chords, " << juce::String (result.totalBeats, 1) << " beats ("
         << juce::String (result.totalBeats / 4.0, 1) << " bars)  |  "
         << gn::noteName (s.key) << " " << u8 (sp.name) << "  |  " << (int) result.notes.size() << " ghost notes\n"
         << u8 (sp.hint);
    for (const auto& w : result.warnings)
        text << "\n!! " << u8 (w);
    status.setText (text, juce::dontSendNotification);
}

juce::File GhostNotesEditor::prepareMidiFile()
{
    if (result.notes.empty())
        return {};

    const auto bytes = gn::buildMidiFile (result.notes, proc.hostBpm.load(), proc.splitLayers);
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("GhostNotes");
    dir.createDirectory();

    const auto& sp = gn::presets()[(size_t) gn::clampi (proc.settings.presetIndex, 0, (int) gn::presets().size() - 1)];
    juce::String name = "GhostNotes_" + juce::String (gn::noteName (proc.settings.key)).replace ("#", "s")
                        + "_" + u8 (sp.name);
    name = juce::File::createLegalFileName (name).replace (" ", "_");
    auto file = dir.getChildFile (name + ".mid");

    if (file.replaceWithData (bytes.data(), bytes.size()))
        return file;
    return {};
}

void GhostNotesEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0E1015));
    g.setColour (juce::Colour (0xff171B24));
    g.fillRect (0, 0, getWidth(), 44);

    g.setColour (ghost::kStrong);
    g.setFont (22.0f);
    g.drawText ("GHOST NOTES GUIDE", 20, 6, 400, 32, juce::Justification::centredLeft, false);

    g.setColour (juce::Colour (0xff8791A7));
    g.setFont (13.0f);
    g.drawText ("palette of notes that fit your chords", 300, 6, 400, 32, juce::Justification::centredLeft, false);

    // legend
    const int y = getHeight() - 26;
    int x = 20;
    auto legend = [&] (juce::Colour c, const juce::String& t, int w)
    {
        g.setColour (c);
        g.fillRoundedRectangle ((float) x, (float) y + 3.0f, 14.0f, 14.0f, 3.0f);
        g.setColour (juce::Colour (0xffC9D1E3));
        g.setFont (13.0f);
        g.drawText (t, x + 20, y, w, 20, juce::Justification::centredLeft, false);
        x += w + 30;
    };
    legend (ghost::kStrong, "Strong: chord tones, always safe", 220);
    legend (ghost::kColour, "Colour: scale notes that do not clash", 250);
    legend (ghost::kSpice, "Spice: tension - resolve by a semitone", 260);
}

void GhostNotesEditor::resized()
{
    auto area = getLocalBounds().reduced (20, 0);
    area.removeFromTop (44 + 22); // header + attached labels

    auto row1 = area.removeFromTop (26);
    const int gap = 10;
    keyBox.setBounds (row1.removeFromLeft (80));        row1.removeFromLeft (gap);
    scaleBox.setBounds (row1.removeFromLeft (290));     row1.removeFromLeft (gap);
    detailBox.setBounds (row1.removeFromLeft (190));    row1.removeFromLeft (gap);
    startBox.setBounds (row1.removeFromLeft (90));      row1.removeFromLeft (gap);
    octBox.setBounds (row1.removeFromLeft (90));        row1.removeFromLeft (gap);
    lenBox.setBounds (row1.removeFromLeft (row1.getWidth()));

    area.removeFromTop (8);
    chordL.setBounds (area.removeFromTop (18));
    auto row2 = area.removeFromTop (64);
    auto exampleCol = row2.removeFromRight (230);
    row2.removeFromRight (gap);
    chordBox.setBounds (row2);
    exampleBox.setBounds (exampleCol.removeFromBottom (26));

    area.removeFromTop (10);
    auto row3 = area.removeFromTop (34);
    detectBtn.setBounds (row3.removeFromLeft (110)); row3.removeFromLeft (gap);
    saveBtn.setBounds (row3.removeFromLeft (110));   row3.removeFromLeft (gap);
    splitBtn.setBounds (row3.removeFromLeft (200));
    dragHandle.setBounds (row3.removeFromRight (260));

    area.removeFromTop (6);
    status.setBounds (area.removeFromTop (54));

    area.removeFromBottom (32); // legend
    preview.setBounds (area);
}
