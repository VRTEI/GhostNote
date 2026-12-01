#include "PluginEditor.h"

using ghost::ru;

namespace
{
struct Example { const char* label; const char* chords; };
const Example kExamples[] = {
    { "Андалусская: Am G F E",             "Am:4 G:4 F:4 E:4" },
    { "Поп: Am F C G",                      "Am:4 F:4 C:4 G:4" },
    { "Разная длина: Am:4 F:2 G:2",         "Am:4 F:2 G:2" },
    { "Всего 2 аккорда: Dm и A",            "Dm:8 A:8" },
    { "3 аккорда: Cm Ab Bb",                "Cm:4 Ab:4 Bb:8" },
    { "8 коротких аккордов",                "Am:2 Am:2 G:2 G:2 F:2 F:2 E:2 E:2" },
    { "Трэп: Fm Db Eb C",                   "Fm:4 Db:4 Eb:4 C:4" },
    { "Джаз: Dm7 G7 Cmaj7",                 "Dm7:4 G7:4 Cmaj7:8" },
};
const int kNumExamples = (int) (sizeof (kExamples) / sizeof (kExamples[0]));

const char* const kKeyNames[12] = {
    "C - до", "C# - до-диез", "D - ре", "D# - ре-диез", "E - ми", "F - фа",
    "F# - фа-диез", "G - соль", "G# - соль-диез", "A - ля", "A# - си-бемоль", "B - си"
};

void styleLabel (juce::Label& l, const juce::String& text, juce::Component& attachTo)
{
    l.setText (text, juce::dontSendNotification);
    l.setColour (juce::Label::textColourId, ghost::kMuted);
    l.setFont (12.5f);
    l.setJustificationType (juce::Justification::bottomLeft);
    l.attachToComponent (&attachTo, false);
}

const char* const kDefaultHint =
    "После двоеточия - длина аккорда в долях: Am:4 = 1 такт, Am:2 = полтакта, Am:8 = 2 такта. "
    "Без числа - длина из списка ниже. Разделяй пробелом или запятой.";
}

GhostNotesEditor::GhostNotesEditor (GhostNotesProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);

    // ---- combo boxes
    for (int pc = 0; pc < 12; ++pc) keyBox.addItem (ru (kKeyNames[pc]), pc + 1);

    {
        std::string lastGroup;
        const auto& list = gn::presets();
        for (size_t i = 0; i < list.size(); ++i)
        {
            if (list[i].group != lastGroup) { scaleBox.addSectionHeading (ru (list[i].group)); lastGroup = list[i].group; }
            scaleBox.addItem (ru (list[i].name), (int) i + 1);
        }
    }

    detailBox.addItem (ru ("1. Только основа аккорда"), 1);
    detailBox.addItem (ru ("2. Мягко (+ безопасные ноты)"), 2);
    detailBox.addItem (ru ("3. Красочно (+ напряжение)"), 3);
    detailBox.addItem (ru ("4. Смело (+ хроматика)"), 4);

    startBox.addItem ("C3", 1); startBox.addItem ("C4", 2); startBox.addItem ("C5", 3); startBox.addItem ("C6", 4);
    octBox.addItem (ru ("1 октава"), 1); octBox.addItem (ru ("2 октавы"), 2); octBox.addItem (ru ("3 октавы"), 3);
    lenBox.addItem (ru ("1 такт (4 доли)"), 1);
    lenBox.addItem (ru ("2 такта (8 долей)"), 2);
    lenBox.addItem (ru ("Полтакта (2 доли)"), 3);
    lenBox.addItem (ru ("1 доля"), 4);

    for (int i = 0; i < kNumExamples; ++i) exampleBox.addItem (ru (kExamples[i].label), i + 1);
    exampleBox.setTextWhenNothingSelected (ru ("Выбери пример..."));

    for (auto* c : { &keyBox, &scaleBox, &detailBox, &startBox, &octBox, &lenBox, &exampleBox })
        addAndMakeVisible (*c);

    styleLabel (keyL, ru ("Тональность"), keyBox);
    styleLabel (scaleL, ru ("Жанр и лад"), scaleBox);
    styleLabel (detailL, ru ("Сколько нот показывать"), detailBox);
    styleLabel (startL, ru ("Нижняя октава"), startBox);
    styleLabel (octL, ru ("Диапазон"), octBox);
    styleLabel (lenL, ru ("Длина аккорда по умолчанию"), lenBox);
    styleLabel (exampleL, ru ("Готовые примеры"), exampleBox);

    // ---- chord text
    chordBox.setMultiLine (true, true);
    chordBox.setReturnKeyStartsNewLine (true);
    chordBox.setTextToShowWhenEmpty (ru ("Например:  Am G F E"), ghost::kMuted);
    addAndMakeVisible (chordBox);
    styleLabel (chordL, ru ("Аккорды по порядку (любое количество)"), chordBox);

    chordHint.setFont (12.5f);
    chordHint.setJustificationType (juce::Justification::topLeft);
    addAndMakeVisible (chordHint);

    scaleHint.setFont (12.5f);
    scaleHint.setJustificationType (juce::Justification::centredRight);
    scaleHint.setColour (juce::Label::textColourId, ghost::kMuted);
    addAndMakeVisible (scaleHint);

    // ---- buttons
    detectBtn.setButtonText (ru ("Подобрать тональность"));
    saveBtn.setButtonText (ru ("Сохранить .mid файл"));
    splitBtn.setButtonText (ru ("Разделить на 3 канала"));
    addAndMakeVisible (detectBtn);
    addAndMakeVisible (saveBtn);
    addAndMakeVisible (splitBtn);
    addAndMakeVisible (dragHandle);
    addAndMakeVisible (preview);

    status.setColour (juce::Label::textColourId, juce::Colour (0xffC9D1E3));
    status.setFont (13.0f);
    status.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (status);

    // ---- initial values from the processor
    const auto& s = proc.settings;
    keyBox.setSelectedId (s.key + 1, juce::dontSendNotification);
    scaleBox.setSelectedId (s.presetIndex + 1, juce::dontSendNotification);
    detailBox.setSelectedId (s.detail + 1, juce::dontSendNotification);
    startBox.setSelectedId (gn::clampi ((s.startMidi - 36) / 12 + 1, 1, 4), juce::dontSendNotification);
    octBox.setSelectedId (s.octaves, juce::dontSendNotification);
    lenBox.setSelectedId (s.defaultBeats == 8.0 ? 2 : (s.defaultBeats == 2.0 ? 3 : (s.defaultBeats == 1.0 ? 4 : 1)), juce::dontSendNotification);
    chordBox.setText (ru (s.chords), false);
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
        static const double lens[4] = { 4.0, 8.0, 2.0, 1.0 };
        st.defaultBeats = lens[gn::clampi (lenBox.getSelectedId() - 1, 0, 3)];
        refresh();
    };
    for (auto* c : { &keyBox, &scaleBox, &detailBox, &startBox, &octBox, &lenBox })
        c->onChange = readCombos;

    exampleBox.onChange = [this]
    {
        const int i = exampleBox.getSelectedId() - 1;
        if (i >= 0 && i < kNumExamples)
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
            status.setText (ru ("Файл сохранён в папке Документы\\GhostNotes.\nПеретащи его в piano roll."), juce::dontSendNotification);
        }
        else
        {
            status.setText (ru ("Сначала впиши аккорды."), juce::dontSendNotification);
        }
    };

    dragHandle.getFile = [this] { return prepareMidiFile(); };

    setResizable (false, false);
    setSize (1000, 770);
    refresh();
}

GhostNotesEditor::~GhostNotesEditor()
{
    setLookAndFeel (nullptr);
}

void GhostNotesEditor::refresh()
{
    auto& s = proc.settings;
    s.chords = chordBox.getText().toStdString();
    result = gn::generate (s);
    preview.setData (result, s.startMidi, s.octaves);

    const auto& sp = gn::presets()[(size_t) gn::clampi (s.presetIndex, 0, (int) gn::presets().size() - 1)];
    scaleHint.setText (ru (sp.hint), juce::dontSendNotification);

    if (result.warnings.empty())
    {
        chordHint.setColour (juce::Label::textColourId, ghost::kMuted);
        chordHint.setText (ru (kDefaultHint), juce::dontSendNotification);
    }
    else
    {
        juce::String w;
        for (const auto& x : result.warnings) w << ru (x) << "   ";
        chordHint.setColour (juce::Label::textColourId, ghost::kSpice);
        chordHint.setText (w + ru ("Пример записи: Am, F#m7, Bb, Cmaj7, G/B"), juce::dontSendNotification);
    }

    const int bars = (int) std::ceil (result.totalBeats / 4.0 - 0.001);
    juce::String text;
    text << ru ("Аккордов: ") << (int) result.chords.size() << "\n"
         << ru ("Длина: ") << juce::String (result.totalBeats, 1) << ru (" долей (~") << bars << ru (" тактов)") << "\n"
         << ru ("Гост-нот: ") << (int) result.notes.size();
    status.setText (text, juce::dontSendNotification);
    repaint();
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
                        + "_" + juce::String (sp.slug);
    auto file = dir.getChildFile (juce::File::createLegalFileName (name) + ".mid");

    if (file.replaceWithData (bytes.data(), bytes.size()))
        return file;
    return {};
}

void GhostNotesEditor::drawCard (juce::Graphics& g, juce::Rectangle<int> r, int number, const juce::String& title, juce::Colour accent)
{
    auto rf = r.toFloat();
    g.setColour (ghost::kCard);
    g.fillRoundedRectangle (rf, 14.0f);
    g.setColour (ghost::kCardLine);
    g.drawRoundedRectangle (rf.reduced (0.5f), 14.0f, 1.0f);

    if (number > 0)
    {
        auto badge = juce::Rectangle<float> ((float) r.getX() + 14.0f, (float) r.getY() + 13.0f, 26.0f, 26.0f);
        g.setGradientFill (juce::ColourGradient (accent, badge.getX(), badge.getY(),
                                                 accent.darker (0.5f), badge.getRight(), badge.getBottom(), false));
        g.fillEllipse (badge);
        g.setColour (juce::Colour (0xff0A0D14));
        g.setFont (15.0f);
        g.drawText (juce::String (number), badge.toNearestInt(), juce::Justification::centred, false);
    }
    g.setColour (ghost::kText);
    g.setFont (17.0f);
    g.drawText (title, r.getX() + 50, r.getY() + 12, r.getWidth() - 64, 28, juce::Justification::centredLeft, true);
}

void GhostNotesEditor::paint (juce::Graphics& g)
{
    // background
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0A0D14), 0.0f, 0.0f,
                                             juce::Colour (0xff111626), 0.0f, (float) getHeight(), false));
    g.fillAll();
    g.setGradientFill (juce::ColourGradient (ghost::kColour.withAlpha (0.18f), (float) getWidth() * 0.85f, 0.0f,
                                             juce::Colours::transparentBlack, (float) getWidth() * 0.85f, 360.0f, true));
    g.fillRect (0, 0, getWidth(), 380);

    // header
    const float lx = 24.0f, ly = 18.0f;
    g.setColour (ghost::kStrong);
    g.fillRoundedRectangle (lx, ly, 30.0f, 8.0f, 4.0f);
    g.setColour (ghost::kColour);
    g.fillRoundedRectangle (lx + 10.0f, ly + 13.0f, 30.0f, 8.0f, 4.0f);
    g.setColour (ghost::kSpice);
    g.fillRoundedRectangle (lx + 4.0f, ly + 26.0f, 24.0f, 8.0f, 4.0f);

    g.setColour (juce::Colours::white);
    g.setFont (28.0f);
    g.drawText ("GHOST NOTES", 76, 10, 260, 40, juce::Justification::centredLeft, false);
    g.setColour (ghost::kStrong);
    g.setFont (13.0f);
    g.drawText ("for FL Studio", 76, 44, 200, 18, juce::Justification::centredLeft, false);

    g.setColour (ghost::kMuted);
    g.setFont (14.0f);
    g.drawText (ru ("Подсказки нот, которые всегда подходят к твоим аккордам"), getWidth() - 520, 14, 496, 40,
                juce::Justification::centredRight, true);

    // cards
    drawCard (g, card1, 1, ru ("Жанр и тональность"), ghost::kStrong);
    drawCard (g, card2, 2, ru ("Аккорды"), ghost::kColour);
    drawCard (g, card3, 0, juce::String(), ghost::kSpice);
    drawCard (g, cardPreview, 0, juce::String(), ghost::kStrong);

    g.setColour (ghost::kText);
    g.setFont (17.0f);
    g.drawText (ru ("Твои подсказки"), cardPreview.getX() + 16, cardPreview.getY() + 10, 200, 28, juce::Justification::centredLeft, false);

    // card 3 badge
    {
        auto badge = juce::Rectangle<float> ((float) card3.getX() + 14.0f, (float) card3.getCentreY() - 13.0f, 26.0f, 26.0f);
        g.setGradientFill (juce::ColourGradient (ghost::kSpice, badge.getX(), badge.getY(),
                                                 ghost::kSpice.darker (0.5f), badge.getRight(), badge.getBottom(), false));
        g.fillEllipse (badge);
        g.setColour (juce::Colour (0xff0A0D14));
        g.setFont (15.0f);
        g.drawText ("3", badge.toNearestInt(), juce::Justification::centred, false);
    }

    // legend
    int x = legendArea.getX();
    const int y = legendArea.getY();
    auto legend = [&] (juce::Colour c, const juce::String& t, int w)
    {
        g.setColour (c);
        g.fillRoundedRectangle ((float) x, (float) y + 4.0f, 14.0f, 14.0f, 4.0f);
        g.setColour (juce::Colour (0xffC9D1E3));
        g.setFont (13.0f);
        g.drawText (t, x + 20, y, w, 22, juce::Justification::centredLeft, false);
        x += w + 34;
    };
    legend (ghost::kStrong, ru ("Голубые - основа аккорда, всегда звучат"), 270);
    legend (ghost::kColour, ru ("Фиолетовые - мягкие ноты лада"), 220);
    legend (ghost::kSpice, ru ("Оранжевые - острые, разрешай на полутон"), 280);
}

void GhostNotesEditor::resized()
{
    auto r = getLocalBounds().reduced (20, 0);
    r.removeFromTop (70);
    r.removeFromBottom (18);

    auto rowA = r.removeFromTop (232);
    card1 = rowA.removeFromLeft (410);
    rowA.removeFromLeft (14);
    card2 = rowA;
    r.removeFromTop (14);
    card3 = r.removeFromBottom (96);
    r.removeFromBottom (14);
    cardPreview = r;

    // ---- card 1
    {
        auto in = card1.reduced (16, 14);
        in.removeFromTop (30);
        in.removeFromTop (18);
        scaleBox.setBounds (in.removeFromTop (30));
        in.removeFromTop (10);
        in.removeFromTop (18);
        auto row = in.removeFromTop (30);
        keyBox.setBounds (row.removeFromLeft (130));
        row.removeFromLeft (10);
        detectBtn.setBounds (row);
        in.removeFromTop (10);
        in.removeFromTop (18);
        detailBox.setBounds (in.removeFromTop (30));
    }

    // ---- card 2
    {
        auto in = card2.reduced (16, 14);
        in.removeFromTop (30);
        in.removeFromTop (18);
        auto row = in.removeFromTop (66);
        exampleBox.setBounds (row.removeFromRight (230).withHeight (30));
        row.removeFromRight (12);
        chordBox.setBounds (row);
        in.removeFromTop (4);
        chordHint.setBounds (in.removeFromTop (34));
        in.removeFromTop (4);
        in.removeFromTop (18);
        auto row3 = in.removeFromTop (30);
        startBox.setBounds (row3.removeFromLeft (120));
        row3.removeFromLeft (12);
        octBox.setBounds (row3.removeFromLeft (130));
        row3.removeFromLeft (12);
        lenBox.setBounds (row3.removeFromLeft (230));
    }

    // ---- card 3
    {
        auto in = card3.reduced (14, 14);
        in.removeFromLeft (40);
        dragHandle.setBounds (in.removeFromLeft (400));
        in.removeFromLeft (18);
        auto col = in.removeFromLeft (200);
        saveBtn.setBounds (col.removeFromTop (32));
        col.removeFromTop (8);
        splitBtn.setBounds (col.removeFromTop (28));
        in.removeFromLeft (18);
        status.setBounds (in);
    }

    // ---- preview card
    {
        auto in = cardPreview.reduced (14, 10);
        auto head = in.removeFromTop (30);
        head.removeFromLeft (200);
        scaleHint.setBounds (head);
        in.removeFromTop (4);
        legendArea = in.removeFromBottom (24);
        in.removeFromBottom (6);
        preview.setBounds (in);
    }
}
