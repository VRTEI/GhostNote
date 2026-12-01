// Theory.h - pure C++17 music logic (no JUCE). Testable on its own.
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace gn
{
inline const char* noteName (int pc)
{
    static const char* n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return n[((pc % 12) + 12) % 12];
}

// ---------------------------------------------------------------- scales
struct ScalePreset
{
    std::string group, name, hint;
    std::vector<int> scale; // intervals from tonic
    std::vector<int> spice; // characteristic notes outside the scale
    std::string slug;       // ASCII id, used for file names
};

inline const std::vector<ScalePreset>& presets()
{
    static const std::vector<ScalePreset> p = {
        { "Арабская", "Хиджаз (фригийский доминантовый)", "Главный арабский колорит: «восточный» полутон вверх от тоники и большая терция.", { 0, 1, 4, 5, 7, 8, 10 }, { 11, 3 }, "hijaz" },
        { "Арабская", "Хиджаз-кяр", "Хиджаз с высокой седьмой ступенью: светлее и торжественнее.", { 0, 1, 4, 5, 7, 8, 11 }, { 10 }, "hijazkar" },
        { "Арабская", "Нахаванд (гармонический минор)", "Минор с вводным тоном, романтичный арабский звук.", { 0, 2, 3, 5, 7, 8, 11 }, { 10, 9 }, "nahawand" },
        { "Арабская", "Курд (фригийский)", "Тёмный минор с пониженной второй ступенью.", { 0, 1, 3, 5, 7, 8, 10 }, { 11 }, "kurd" },
        { "Арабская", "Баяти (приближённо)", "Настоящий баяти использует четвертьтоны, здесь он приближён обычными нотами.", { 0, 2, 3, 5, 7, 8, 10 }, { 1 }, "bayati" },
        { "Арабская", "Раст (приближённо)", "Настоящий раст использует четвертьтоны, здесь он приближён обычными нотами.", { 0, 2, 4, 5, 7, 9, 11 }, { 3, 10 }, "rast" },
        { "Арабская", "Аджам (мажор)", "Обычный мажор в арабской музыке.", { 0, 2, 4, 5, 7, 9, 11 }, { 10 }, "ajam" },
        { "Армянская", "Народный минор (дорийский)", "Минор с приподнятой шестой ступенью: мягкий народный оттенок.", { 0, 2, 3, 5, 7, 9, 10 }, { 11, 8 }, "arm_folk" },
        { "Армянская", "Гармонический минор", "Минор с вводным тоном.", { 0, 2, 3, 5, 7, 8, 11 }, { 10, 6 }, "arm_harm" },
        { "Армянская", "Фригийский доминантовый", "Восточный колорит: пониженная вторая ступень и большая терция.", { 0, 1, 4, 5, 7, 8, 10 }, { 3, 11, 9 }, "arm_phryg" },
        { "Армянская", "Дорийский #4", "Минор с повышенной четвёртой ступенью: звучание Кавказа и Балкан.", { 0, 2, 3, 6, 7, 9, 10 }, { 11, 5 }, "arm_dorian4" },
        { "Русская", "Натуральный минор", "Классический русский минор.", { 0, 2, 3, 5, 7, 8, 10 }, { 11 }, "ru_minor" },
        { "Русская", "Народный дорийский", "Светлый минор, типичный для народных песен.", { 0, 2, 3, 5, 7, 9, 10 }, { 11 }, "ru_dorian" },
        { "Русская", "Цыганский минор (романс)", "Две увеличенные секунды: цыганский романс.", { 0, 2, 3, 6, 7, 8, 11 }, { 10 }, "ru_gypsy" },
        { "Русская", "Мажор (народный)", "Мажор, при желании с пониженной седьмой для народного оттенка.", { 0, 2, 4, 5, 7, 9, 11 }, { 10 }, "ru_major" },
        { "Поп / EDM", "Минор (натуральный)", "Стандартный минор для попа и EDM.", { 0, 2, 3, 5, 7, 8, 10 }, { 11 }, "pop_minor" },
        { "Поп / EDM", "Мажор", "Стандартный мажор.", { 0, 2, 4, 5, 7, 9, 11 }, { 10 }, "pop_major" },
        { "Поп / EDM", "Транс-минор (с b2)", "Минор с фригийской второй ступенью для напряжения.", { 0, 2, 3, 5, 7, 8, 10 }, { 1, 11 }, "trance" },
        { "Трэп / Хип-хоп", "Минорная пентатоника + блюзовая нота", "Простой лад, в котором трудно ошибиться.", { 0, 3, 5, 7, 10 }, { 6, 2, 8 }, "trap_pent" },
        { "Трэп / Хип-хоп", "Фригийский (тёмный)", "Тёмный минор с пониженной второй ступенью.", { 0, 1, 3, 5, 7, 8, 10 }, { 6, 11 }, "trap_phryg" },
        { "Трэп / Хип-хоп", "Гармонический минор (дрилл)", "Тёмный и напряжённый, с вводным тоном.", { 0, 2, 3, 5, 7, 8, 11 }, { 1, 6 }, "drill" },
        { "Джаз / Лоу-фай / Соул", "Дорийский", "Мягкий минор.", { 0, 2, 3, 5, 7, 9, 10 }, { 6, 11 }, "dorian" },
        { "Джаз / Лоу-фай / Соул", "Лидийский", "Мечтательный мажор с повышенной четвёртой.", { 0, 2, 4, 6, 7, 9, 11 }, { 5, 10 }, "lydian" },
        { "Джаз / Лоу-фай / Соул", "Блюзовая гамма", "Пентатоника с блюзовой нотой.", { 0, 3, 5, 6, 7, 10 }, { 2, 4, 9 }, "blues" },
        { "Мировая", "Фламенко (фригийский доминантовый)", "Испанский колорит.", { 0, 1, 4, 5, 7, 8, 10 }, { 3, 11 }, "flamenco" },
        { "Мировая", "Бхайрав (двойной гармонический)", "Индийский лад с двумя увеличенными секундами.", { 0, 1, 4, 5, 7, 8, 11 }, { 10 }, "bhairav" },
        { "Мировая", "Японская хирадзёси", "Японская пентатоника.", { 0, 2, 3, 7, 8 }, { 5, 10 }, "hirajoshi" },
    };
    return p;
}

// ---------------------------------------------------------------- chords
struct Chord
{
    std::string name;
    int root = 0;
    int bass = -1;
    std::vector<int> tones; // intervals from root (0..11)
    double startBeat = 0.0;
    double lengthBeats = 4.0;
};

inline bool parseNoteName (const std::string& s, size_t& i, int& pc)
{
    if (i >= s.size()) return false;
    const char c = (char) std::toupper ((unsigned char) s[i]);
    if (c < 'A' || c > 'G') return false;
    static const int base[7] = { 9, 11, 0, 2, 4, 5, 7 };
    pc = base[c - 'A'];
    ++i;
    while (i < s.size())
    {
        if (s[i] == '#') { ++pc; ++i; }
        else if (s[i] == 'b') { --pc; ++i; }
        else if (s.compare (i, 3, "\xE2\x99\xAF") == 0) { ++pc; i += 3; }
        else if (s.compare (i, 3, "\xE2\x99\xAD") == 0) { --pc; i += 3; }
        else break;
    }
    pc = ((pc % 12) + 12) % 12;
    return true;
}

inline void addTone (std::vector<int>& v, int iv)
{
    iv = ((iv % 12) + 12) % 12;
    if (std::find (v.begin(), v.end(), iv) == v.end()) v.push_back (iv);
}

inline bool parseChordSymbol (const std::string& token, Chord& ch)
{
    std::string s;
    for (char c : token) if (c != '(' && c != ')') s += c;

    size_t i = 0;
    int root = 0;
    if (! parseNoteName (s, i, root)) return false;

    std::string t = s.substr (i);
    int bass = -1;
    const auto slash = t.find ('/');
    if (slash != std::string::npos)
    {
        const std::string b = t.substr (slash + 1);
        t = t.substr (0, slash);
        size_t j = 0;
        int bp = 0;
        if (parseNoteName (b, j, bp)) bass = bp;
        else t += b; // things like 6/9
    }

    auto eat = [&] (const std::string& pat) -> bool
    {
        const auto p = t.find (pat);
        if (p == std::string::npos) return false;
        t.erase (p, pat.size());
        return true;
    };

    bool minor = false, dim = false, aug = false, maj = false, half = false;
    half = eat ("\xC3\xB8");
    if (eat ("\xC2\xB0")) dim = true;
    if (eat ("dim")) dim = true;
    if (eat ("aug")) aug = true;
    const bool sus2 = eat ("sus2");
    bool sus4 = eat ("sus4");
    if (eat ("sus")) sus4 = true;
    const bool add9 = eat ("add9") || eat ("add2");
    const bool add11 = eat ("add11") || eat ("add4");
    const bool add13 = eat ("add13");
    const bool add6 = eat ("add6");
    if (eat ("maj") || eat ("Maj")) maj = true;
    if (eat ("M")) maj = true;
    if (eat ("min")) minor = true;
    if (eat ("m")) minor = true;
    if (eat ("-")) minor = true;
    if (eat ("+")) aug = true;
    const bool fl5 = eat ("b5");
    const bool sh5 = eat ("#5");
    const bool fl9 = eat ("b9");
    const bool sh9 = eat ("#9");
    const bool sh11 = eat ("#11");
    const bool fl13 = eat ("b13") || eat ("b6");
    const bool n13 = eat ("13");
    const bool n11 = eat ("11");
    const bool n9 = eat ("9");
    const bool n7 = eat ("7");
    const bool n6 = eat ("6");
    const bool n5 = eat ("5");

    const bool anySeventh = n7 || n9 || n11 || n13;
    const bool plainPower = n5 && ! minor && ! dim && ! aug && ! maj && ! sus2 && ! sus4 && ! anySeventh && ! half && ! n6;

    std::vector<int> tones;
    addTone (tones, 0);
    if (plainPower)
    {
        addTone (tones, 7);
    }
    else
    {
        int third = sus2 ? 2 : (sus4 ? 5 : ((minor || dim || half) ? 3 : 4));
        int fifth = (dim || half || fl5) ? 6 : ((aug || sh5) ? 8 : 7);
        addTone (tones, third);
        addTone (tones, fifth);
        if (half) addTone (tones, 10);
        else if (dim && anySeventh) addTone (tones, 9);
        else if (maj && anySeventh) addTone (tones, 11);
        else if (anySeventh) addTone (tones, 10);
        if (n6 || add6) addTone (tones, 9);
        if (n9 || add9) addTone (tones, 2);
        if (fl9) addTone (tones, 1);
        if (sh9) addTone (tones, 3);
        if (n11 || add11) addTone (tones, 5);
        if (sh11) addTone (tones, 6);
        if (n13 || add13) addTone (tones, 9);
        if (fl13) addTone (tones, 8);
    }

    ch.name = token;
    ch.root = root;
    ch.bass = bass;
    ch.tones = tones;
    return true;
}

inline std::vector<Chord> parseProgression (const std::string& text, double defaultBeats, std::vector<std::string>& warnings)
{
    std::vector<std::string> tokens;
    std::string cur;
    auto flush = [&] { if (! cur.empty()) { tokens.push_back (cur); cur.clear(); } };
    for (char c : text)
    {
        if (std::isspace ((unsigned char) c) || c == ',' || c == '|' || c == ';') flush();
        else cur += c;
    }
    flush();

    std::vector<Chord> out;
    double pos = 0.0;
    for (const auto& tok : tokens)
    {
        if (out.size() >= 256) { warnings.push_back ("Слишком много аккордов: используются первые 256"); break; }
        if (tok.find_first_not_of ("-:>.\\") == std::string::npos) continue; // separators

        const auto colon = tok.find (':');
        const std::string name = tok.substr (0, colon);
        double len = defaultBeats;
        if (colon != std::string::npos)
        {
            const std::string ls = tok.substr (colon + 1);
            char* end = nullptr;
            double v = std::strtod (ls.c_str(), &end);
            if (end != ls.c_str())
            {
                if (*end == '/')
                {
                    char* end2 = nullptr;
                    const double d = std::strtod (end + 1, &end2);
                    if (d > 0.0) { v /= d; end = end2; }
                }
                std::string unit (end);
                for (auto& c : unit) c = (char) std::tolower ((unsigned char) c);
                if (unit.rfind ("bar", 0) == 0 || unit.rfind ("\xD1\x82\xD0\xB0\xD0\xBA\xD1\x82", 0) == 0) v *= 4.0; // "bar" or "такт"
                if (v > 0.0) len = std::min (v, 64.0);
            }
        }

        Chord ch;
        if (! parseChordSymbol (name, ch))
        {
            warnings.push_back ("Не удалось прочитать: " + tok);
            continue;
        }
        ch.startBeat = pos;
        ch.lengthBeats = len;
        pos += len;
        out.push_back (ch);
    }
    return out;
}

// ---------------------------------------------------------------- settings / result
struct Settings
{
    int key = 4;                       // E
    int presetIndex = 0;
    std::string chords = "Am:4 G:4 F:4 E:4";
    double defaultBeats = 4.0;
    int startMidi = 60;                // FL Studio C5
    int octaves = 2;
    int detail = 2;                    // 0 core, 1 +colour, 2 +spice, 3 +chromatic approach
};

struct GhostNote
{
    double start = 0.0, length = 1.0;
    int pitch = 60;
    int tier = 0; // 0 strong, 1 colour, 2 spice
};

struct Result
{
    std::vector<Chord> chords;
    std::vector<GhostNote> notes;
    std::vector<std::string> warnings;
    double totalBeats = 0.0;
};

inline int clampi (int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

// tier of every pitch class over one chord: -1 none, 0 strong, 1 colour, 2 spice; minDetail needed to show it
inline void classifyChord (const Chord& c, int key, const ScalePreset& sp, int outTier[12], int outMinDetail[12])
{
    bool inG[12] = {}, inS[12] = {}, strong[12] = {};
    for (int iv : sp.scale) inG[(key + iv) % 12] = true;
    for (int iv : sp.spice) inS[(key + iv) % 12] = true;
    std::vector<int> ct;
    bool major3 = false;
    for (int t : c.tones)
    {
        const int pc = (c.root + t) % 12;
        strong[pc] = true;
        ct.push_back (pc);
        if (t == 4) major3 = true;
    }
    if (c.bass >= 0 && ! strong[c.bass]) { strong[c.bass] = true; ct.push_back (c.bass); }

    for (int pc = 0; pc < 12; ++pc)
    {
        outTier[pc] = -1;
        outMinDetail[pc] = 0;
        if (strong[pc]) { outTier[pc] = 0; continue; }

        const bool inW = inG[pc];
        bool halfAbove = false, approach = false;
        for (int cp : ct)
        {
            if ((pc - cp + 12) % 12 == 1) halfAbove = true;
            if ((pc + 1) % 12 == cp || (pc + 11) % 12 == cp) approach = true;
        }
        const bool charB2 = (pc == (c.root + 1) % 12) && inG[pc] && (major3 || c.root == key);

        if (inW && (! halfAbove || charB2)) { outTier[pc] = 1; outMinDetail[pc] = 1; }
        else if ((inW && halfAbove) || inS[pc]) { outTier[pc] = 2; outMinDetail[pc] = 2; }
        else if (approach) { outTier[pc] = 2; outMinDetail[pc] = 3; }
    }
}

inline Result generate (const Settings& s)
{
    Result r;
    const auto& all = presets();
    const auto& sp = all[(size_t) clampi (s.presetIndex, 0, (int) all.size() - 1)];
    r.chords = parseProgression (s.chords, s.defaultBeats, r.warnings);

    const int lo = s.startMidi;
    const int hi = s.startMidi + 12 * clampi (s.octaves, 1, 4);

    for (const auto& c : r.chords)
    {
        int tier[12], minD[12];
        classifyChord (c, ((s.key % 12) + 12) % 12, sp, tier, minD);
        const double len = std::max (0.1, c.lengthBeats - std::min (0.04, c.lengthBeats * 0.2));
        for (int m = lo; m <= hi; ++m)
        {
            const int pc = m % 12;
            if (tier[pc] < 0 || s.detail < minD[pc]) continue;
            GhostNote n;
            n.start = c.startBeat;
            n.length = len;
            n.pitch = m;
            n.tier = tier[pc];
            r.notes.push_back (n);
        }
        r.totalBeats = std::max (r.totalBeats, c.startBeat + c.lengthBeats);
    }
    return r;
}

inline int detectKey (const std::vector<Chord>& chords, const ScalePreset& sp)
{
    if (chords.empty()) return 0;
    int best = 0;
    double bestScore = -1e9;
    for (int key = 0; key < 12; ++key)
    {
        bool inG[12] = {};
        for (int iv : sp.scale) inG[(key + iv) % 12] = true;
        double score = 0.0;
        for (const auto& c : chords)
            for (size_t k = 0; k < c.tones.size(); ++k)
            {
                const int pc = (c.root + c.tones[k]) % 12;
                const double w = (c.tones[k] == 0 ? 3.0 : 1.5) * c.lengthBeats;
                score += inG[pc] ? w : -w * 0.5;
            }
        if (chords.front().root == key) score += 2.0;
        if (chords.back().root == key) score += 1.0;
        if (score > bestScore) { bestScore = score; best = key; }
    }
    return best;
}

// ---------------------------------------------------------------- MIDI file
namespace detail
{
inline void vlq (std::vector<uint8_t>& v, uint32_t x)
{
    uint8_t buf[5];
    int n = 0;
    buf[n++] = (uint8_t) (x & 0x7F);
    while ((x >>= 7) != 0) buf[n++] = (uint8_t) ((x & 0x7F) | 0x80);
    while (n > 0) v.push_back (buf[--n]);
}
inline void be16 (std::vector<uint8_t>& v, uint32_t x) { v.push_back ((uint8_t) (x >> 8)); v.push_back ((uint8_t) x); }
inline void be32 (std::vector<uint8_t>& v, uint32_t x) { be16 (v, x >> 16); be16 (v, x & 0xFFFF); }

struct Ev { uint32_t tick; int order; uint8_t a, b, c; };

inline void trackName (std::vector<uint8_t>& t, const std::string& name)
{
    vlq (t, 0); t.push_back (0xFF); t.push_back (0x03); vlq (t, (uint32_t) name.size());
    for (char ch : name) t.push_back ((uint8_t) ch);
}
inline void endTrack (std::vector<uint8_t>& t) { vlq (t, 0); t.push_back (0xFF); t.push_back (0x2F); t.push_back (0x00); }
inline void tempoAndSig (std::vector<uint8_t>& t, double bpm)
{
    if (bpm < 20.0 || bpm > 400.0) bpm = 120.0;
    const uint32_t us = (uint32_t) std::llround (60000000.0 / bpm);
    vlq (t, 0); t.push_back (0xFF); t.push_back (0x51); t.push_back (0x03);
    t.push_back ((uint8_t) (us >> 16)); t.push_back ((uint8_t) (us >> 8)); t.push_back ((uint8_t) us);
    vlq (t, 0); t.push_back (0xFF); t.push_back (0x58); t.push_back (0x04);
    t.push_back (4); t.push_back (2); t.push_back (24); t.push_back (8);
}
inline void notesToTrack (std::vector<uint8_t>& t, const std::vector<GhostNote>& notes, int tierFilter, int ppq)
{
    std::vector<Ev> ev;
    for (const auto& n : notes)
    {
        if (tierFilter >= 0 && n.tier != tierFilter) continue;
        const uint32_t on = (uint32_t) std::llround (n.start * ppq);
        uint32_t off = (uint32_t) std::llround ((n.start + n.length) * ppq);
        if (off <= on) off = on + 1;
        const uint8_t vel = n.tier == 0 ? 100 : (n.tier == 1 ? 80 : 60);
        ev.push_back ({ on, 1, 0x90, (uint8_t) clampi (n.pitch, 0, 127), vel });
        ev.push_back ({ off, 0, 0x80, (uint8_t) clampi (n.pitch, 0, 127), 0 });
    }
    std::stable_sort (ev.begin(), ev.end(), [] (const Ev& x, const Ev& y)
                      { return x.tick != y.tick ? x.tick < y.tick : x.order < y.order; });
    uint32_t last = 0;
    for (const auto& e : ev)
    {
        vlq (t, e.tick - last);
        last = e.tick;
        t.push_back (e.a); t.push_back (e.b); t.push_back (e.c);
    }
}
inline void chunk (std::vector<uint8_t>& file, const std::vector<uint8_t>& trk)
{
    file.push_back ('M'); file.push_back ('T'); file.push_back ('r'); file.push_back ('k');
    be32 (file, (uint32_t) trk.size());
    file.insert (file.end(), trk.begin(), trk.end());
}
} // namespace detail

inline std::vector<uint8_t> buildMidiFile (const std::vector<GhostNote>& notes, double bpm, bool split)
{
    const int ppq = 480;
    std::vector<uint8_t> f;
    f.push_back ('M'); f.push_back ('T'); f.push_back ('h'); f.push_back ('d');
    detail::be32 (f, 6);

    if (! split)
    {
        detail::be16 (f, 0); detail::be16 (f, 1); detail::be16 (f, (uint32_t) ppq);
        std::vector<uint8_t> t;
        detail::trackName (t, "Ghost Notes");
        detail::tempoAndSig (t, bpm);
        detail::notesToTrack (t, notes, -1, ppq);
        detail::endTrack (t);
        detail::chunk (f, t);
        return f;
    }

    static const char* names[3] = { "GHOST 1 Strong", "GHOST 2 Colour", "GHOST 3 Spice" };
    std::vector<int> used;
    for (int tier = 0; tier < 3; ++tier)
        for (const auto& n : notes) if (n.tier == tier) { used.push_back (tier); break; }

    detail::be16 (f, 1); detail::be16 (f, (uint32_t) (1 + used.size())); detail::be16 (f, (uint32_t) ppq);
    std::vector<uint8_t> t0;
    detail::trackName (t0, "Tempo");
    detail::tempoAndSig (t0, bpm);
    detail::endTrack (t0);
    detail::chunk (f, t0);
    for (int tier : used)
    {
        std::vector<uint8_t> t;
        detail::trackName (t, names[tier]);
        detail::notesToTrack (t, notes, tier, ppq);
        detail::endTrack (t);
        detail::chunk (f, t);
    }
    return f;
}
} // namespace gn
