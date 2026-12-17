#include "fx/Synth.h"
#include <QtEndian>
#include <QtMath>
#include <algorithm>

namespace {

enum class Wave { Sine, Square, Saw, Triangle, Noise };

struct Voice
{
    Wave wave = Wave::Square;
    double f0 = 440, f1 = 440;   // frequency sweeps from f0 to f1 (exponentially)
    double length = 0.1;         // seconds
    double attack = 0.005;
    double volume = 0.5;
    double curve = 2.0;          // decay steepness
    double vibrato = 0;          // Hz
    double start = 0;            // seconds into the sound
};

class Mixer
{
public:
    void add(const Voice &v)
    {
        const int from = int(v.start * Synth::kRate);
        const int n = int(v.length * Synth::kRate);
        if (int(m_buf.size()) < from + n)
            m_buf.resize(from + n, 0.0);
        double phase = 0;
        quint32 noise = 0x12345u ^ quint32(v.f0 * 7);
        double held = 0;
        for (int i = 0; i < n; ++i) {
            const double t = double(i) / n;
            double f = v.f0 * qPow(v.f1 / v.f0, t);
            if (v.vibrato > 0)
                f *= 1.0 + 0.03 * qSin(2 * M_PI * v.vibrato * i / Synth::kRate);
            phase += f / Synth::kRate;
            phase -= qFloor(phase);
            double s = 0;
            switch (v.wave) {
            case Wave::Sine:     s = qSin(2 * M_PI * phase); break;
            case Wave::Square:   s = phase < 0.5 ? 0.6 : -0.6; break;
            case Wave::Saw:      s = 2 * phase - 1; break;
            case Wave::Triangle: s = 4 * qAbs(phase - 0.5) - 1; break;
            case Wave::Noise:
                // Sample-and-hold noise: the pitch of the noise follows f.
                if (phase < f / Synth::kRate) {
                    noise = noise * 1664525u + 1013904223u;
                    held = (noise >> 8) / double(1 << 24) * 2 - 1;
                }
                s = held;
                break;
            }
            const double sec = double(i) / Synth::kRate;
            const double env = (sec < v.attack ? sec / v.attack : 1.0) * qPow(1.0 - t, v.curve);
            m_buf[from + i] += s * env * v.volume;
        }
    }

    // For loops: whatever rings past the end is added back to the start.
    void foldTo(int samples)
    {
        m_buf.resize(qMax(int(m_buf.size()), samples), 0.0);
        for (size_t i = samples; i < m_buf.size(); ++i)
            m_buf[i % samples] += m_buf[i];
        m_buf.resize(samples);
    }

    std::vector<qint16> done() const
    {
        std::vector<qint16> out(m_buf.size());
        for (size_t i = 0; i < m_buf.size(); ++i)
            out[i] = qint16(qBound(-1.0, std::tanh(m_buf[i] * 1.2), 1.0) * 30000);   // soft clip
        return out;
    }

private:
    std::vector<double> m_buf;
};

Voice v(Wave w, double f0, double f1, double len, double vol, double curve = 2.0, double start = 0)
{
    Voice x;
    x.wave = w; x.f0 = f0; x.f1 = f1; x.length = len; x.volume = vol; x.curve = curve; x.start = start;
    return x;
}

} // namespace

namespace Synth {

const char *name(Sfx s)
{
    static const char *names[kSfxCount] = {
        "shoot_speeder", "shoot_bomber", "shoot_destroyer", "ricochet", "hit", "explode", "big_explode",
        "hurt", "switch", "nuke_launch", "nuke_impact", "boss_warning", "boss_charge", "boss_death",
        "victory", "game_over", "menu_move", "menu_select", "combo", "absorb",
    };
    return names[int(s)];
}

std::vector<qint16> render(Sfx sfx)
{
    Mixer m;
    switch (sfx) {
    case Sfx::ShootSpeeder:     // light, high zap
        m.add(v(Wave::Square, 1400, 500, 0.07, 0.22, 2.5));
        break;
    case Sfx::ShootBomber:      // rounder blip
        m.add(v(Wave::Triangle, 700, 260, 0.11, 0.4));
        m.add(v(Wave::Square, 350, 140, 0.08, 0.12));
        break;
    case Sfx::ShootDestroyer:   // heavy thump
        m.add(v(Wave::Saw, 220, 70, 0.16, 0.3));
        m.add(v(Wave::Noise, 2000, 300, 0.10, 0.25, 3));
        break;
    case Sfx::Ricochet:         // metallic ping going up
        m.add(v(Wave::Sine, 1800, 3200, 0.16, 0.3, 1.5));
        m.add(v(Wave::Sine, 2700, 4600, 0.12, 0.15, 1.5));
        break;
    case Sfx::Hit:
        m.add(v(Wave::Noise, 3000, 1200, 0.05, 0.3, 2));
        m.add(v(Wave::Square, 300, 200, 0.05, 0.15));
        break;
    case Sfx::Explode:
        m.add(v(Wave::Noise, 3500, 400, 0.28, 0.5, 2.2));
        m.add(v(Wave::Sine, 160, 50, 0.22, 0.4));
        break;
    case Sfx::BigExplode:
        m.add(v(Wave::Noise, 2200, 150, 0.5, 0.6, 1.8));
        m.add(v(Wave::Sine, 110, 35, 0.45, 0.6, 1.5));
        break;
    case Sfx::Hurt:             // descending buzz
        m.add(v(Wave::Saw, 420, 110, 0.3, 0.35, 1.2));
        m.add(v(Wave::Noise, 1500, 400, 0.15, 0.2));
        break;
    case Sfx::Switch:           // two quick blips
        m.add(v(Wave::Square, 660, 660, 0.04, 0.15, 1));
        m.add(v(Wave::Square, 990, 990, 0.05, 0.15, 1, 0.045));
        break;
    case Sfx::NukeLaunch:       // rising whoosh
        m.add(v(Wave::Noise, 300, 3000, 0.45, 0.35, 1));
        m.add(v(Wave::Saw, 90, 260, 0.4, 0.25, 1));
        break;
    case Sfx::NukeImpact:       // big boom with a ring
        m.add(v(Wave::Noise, 1800, 80, 0.9, 0.75, 1.6));
        m.add(v(Wave::Sine, 90, 30, 0.8, 0.7, 1.3));
        m.add(v(Wave::Sine, 880, 600, 0.6, 0.12, 2, 0.05));
        break;
    case Sfx::BossWarning: {    // two-tone siren, three times
        for (int i = 0; i < 3; ++i) {
            Voice a = v(Wave::Square, 520, 520, 0.22, 0.22, 0.3, i * 0.5);
            Voice b = v(Wave::Square, 390, 390, 0.22, 0.22, 0.3, i * 0.5 + 0.25);
            m.add(a);
            m.add(b);
        }
        break;
    }
    case Sfx::BossCharge: {     // rising hum: the 0.6 s wind-up
        Voice a = v(Wave::Saw, 120, 480, 0.6, 0.25, 0.2);
        a.attack = 0.4;
        a.vibrato = 18;
        m.add(a);
        break;
    }
    case Sfx::BossDeath:
        for (int i = 0; i < 4; ++i)
            m.add(v(Wave::Noise, 2400 - i * 400, 60, 0.9, 0.6, 1.6, i * 0.22));
        m.add(v(Wave::Sine, 70, 25, 1.6, 0.6, 1.2));
        break;
    case Sfx::Victory: {        // little major arpeggio
        const double notes[] = {523.25, 659.25, 783.99, 1046.5};
        for (int i = 0; i < 4; ++i)
            m.add(v(Wave::Square, notes[i], notes[i], i == 3 ? 0.6 : 0.16, 0.22, i == 3 ? 1.5 : 0.8, i * 0.14));
        m.add(v(Wave::Triangle, 261.63, 261.63, 1.0, 0.3, 1.5, 0.42));
        break;
    }
    case Sfx::GameOver: {       // falling minor
        const double notes[] = {392.0, 311.13, 261.63, 196.0};
        for (int i = 0; i < 4; ++i)
            m.add(v(Wave::Triangle, notes[i], notes[i] * (i == 3 ? 0.9 : 1.0), i == 3 ? 0.8 : 0.22, 0.35,
                    i == 3 ? 1.2 : 0.8, i * 0.2));
        break;
    }
    case Sfx::MenuMove:
        m.add(v(Wave::Square, 880, 880, 0.03, 0.12, 1));
        break;
    case Sfx::MenuSelect:
        m.add(v(Wave::Square, 660, 660, 0.05, 0.15, 1));
        m.add(v(Wave::Square, 1320, 1320, 0.09, 0.15, 1.5, 0.05));
        break;
    case Sfx::Combo:            // bright chime
        m.add(v(Wave::Sine, 1568, 1568, 0.25, 0.25, 2));
        m.add(v(Wave::Sine, 2093, 2093, 0.3, 0.2, 2, 0.06));
        break;
    case Sfx::Absorb:           // soft falling "gulp"
        m.add(v(Wave::Sine, 1200, 420, 0.12, 0.3, 1));
        m.add(v(Wave::Triangle, 600, 300, 0.1, 0.15, 1, 0.02));
        break;
    }
    return m.done();
}

QByteArray wav(const std::vector<qint16> &pcm)
{
    QByteArray out;
    auto u32 = [&](quint32 x) { char b[4]; qToLittleEndian(x, b); out.append(b, 4); };
    auto u16 = [&](quint16 x) { char b[2]; qToLittleEndian(x, b); out.append(b, 2); };
    const quint32 bytes = quint32(pcm.size() * 2);
    out.append("RIFF"); u32(36 + bytes); out.append("WAVE");
    out.append("fmt "); u32(16); u16(1); u16(1); u32(kRate); u32(kRate * 2); u16(2); u16(16);
    out.append("data"); u32(bytes);
    for (qint16 s : pcm)
        u16(quint16(s));
    return out;
}

const char *name(Music track)
{
    switch (track) {
    case Music::None: return "none";
    case Music::Main: return "music_main";
    case Music::Boss: return "music_boss";
    case Music::Frozen: return "music_frozen";
    case Music::Swamp: return "music_swamp";
    case Music::Volcano: return "music_volcano";
    case Music::Void: return "music_void";
    case Music::Twins: return "music_twins";
    }
    return "";
}

namespace {

double midi(double m) { return 440.0 * qPow(2.0, (m - 69) / 12.0); }

struct Note { double beat; int pitch; double beats; };

struct Song
{
    double bpm;
    std::vector<int> roots;                // bass root per bar (MIDI)
    std::vector<bool> minor;               // chord quality per bar
    std::vector<Note> lead;
    Wave bass;
    int bassPerBeat;                       // 2 = eighths, 4 = sixteenths
    bool kickEveryBeat;
};

std::vector<qint16> renderSong(const Song &s)
{
    Mixer m;
    const double beat = 60.0 / s.bpm;
    const int bars = int(s.roots.size());
    for (int bar = 0; bar < bars; ++bar) {
        const double t0 = bar * 4 * beat;
        const int root = s.roots[bar];
        const int third = s.minor[bar] ? 3 : 4;
        const int chord[] = {0, third, 7, 12};
        // bass
        const double step = beat / s.bassPerBeat;
        for (int i = 0; i < 4 * s.bassPerBeat; ++i) {
            const int n = root + ((i % 4 == 2) ? 12 : 0);
            m.add(v(s.bass, midi(n), midi(n), step * 0.9, s.bass == Wave::Saw ? 0.16 : 0.34, 1.5, t0 + i * step));
        }
        // arpeggio, two octaves up, sixteenths
        for (int i = 0; i < 16; ++i) {
            const int n = root + 24 + chord[i % 4];
            m.add(v(Wave::Square, midi(n), midi(n), beat / 4 * 0.8, 0.05, 3.0, t0 + i * beat / 4));
        }
        // drums
        for (int b = 0; b < 4; ++b) {
            const double t = t0 + b * beat;
            if (s.kickEveryBeat || b % 2 == 0)
                m.add(v(Wave::Sine, 150, 45, 0.18, 0.55, 2.0, t));
            if (b % 2 == 1)
                m.add(v(Wave::Noise, 5000, 2500, 0.12, 0.16, 2.5, t));
            m.add(v(Wave::Noise, 9000, 9000, 0.03, 0.05, 3.0, t + beat / 2));
        }
    }
    for (const Note &n : s.lead) {
        Voice x = v(Wave::Square, midi(n.pitch), midi(n.pitch), n.beats * beat * 0.95, 0.09, 1.2, n.beat * beat);
        x.vibrato = 5;
        x.attack = 0.01;
        m.add(x);
    }
    m.foldTo(int(bars * 4 * beat * Synth::kRate));
    return m.done();
}

// The intensity layer of a song: kick on every beat, sixteenth hats, a
// snare on 2 and 4 with a fill at the end, and the bass root pulsing an
// octave down. Folded to the very same length as the song.
std::vector<qint16> renderLayer(const Song &s)
{
    Mixer m;
    const double beat = 60.0 / s.bpm;
    const int bars = int(s.roots.size());
    for (int bar = 0; bar < bars; ++bar) {
        const double t0 = bar * 4 * beat;
        for (int b = 0; b < 4; ++b) {
            const double t = t0 + b * beat;
            m.add(v(Wave::Sine, 120, 40, 0.16, 0.5, 2.0, t));
            if (b % 2 == 1)
                m.add(v(Wave::Noise, 6000, 3000, 0.14, 0.22, 2.2, t));
            for (int i = 0; i < 4; ++i)
                m.add(v(Wave::Noise, 10000, 10000, 0.025, i % 2 ? 0.035 : 0.06, 3.0, t + i * beat / 4));
        }
        if (bar % 4 == 3)   // a fill into the next phrase
            for (int i = 0; i < 4; ++i)
                m.add(v(Wave::Noise, 5000 - 600 * i, 2500, 0.09, 0.14 + 0.03 * i, 2.5, t0 + 3 * beat + i * beat / 4));
        for (int i = 0; i < 8; ++i) {
            const double f = midi(s.roots[bar] - 12);
            m.add(v(Wave::Saw, f, f, beat / 2 * 0.7, 0.12, 2.0, t0 + i * beat / 2));
        }
    }
    m.foldTo(int(bars * 4 * beat * Synth::kRate));
    return m.done();
}

Song song(Music track)
{
    switch (track) {
    case Music::None:
        return {};
    case Music::Main:   // A minor, easy-going
        return {112,
                           {45, 41, 48, 43, 45, 41, 43, 40},
                           {true, false, false, false, true, false, false, false},
                           {{0, 76, 1.5}, {1.5, 74, 0.5}, {2, 72, 1}, {3, 69, 1},
                            {4, 72, 1.5}, {5.5, 74, 0.5}, {6, 72, 1}, {7, 69, 1},
                            {8, 67, 1}, {9, 72, 1}, {10, 76, 1.5}, {11.5, 74, 0.5},
                            {12, 74, 2}, {14, 67, 2},
                            {16, 69, 0.5}, {16.5, 72, 0.5}, {17, 76, 1}, {18, 81, 1.5}, {19.5, 79, 0.5},
                            {20, 77, 1}, {21, 76, 1}, {22, 72, 2},
                            {24, 74, 1}, {25, 76, 0.5}, {25.5, 74, 0.5}, {26, 71, 2},
                            {28, 68, 2}, {30, 71, 1}, {31, 76, 1}},
                           Wave::Triangle, 2, false};
    case Music::Boss:   // D minor, driving
        return {144,
                           {38, 38, 34, 34, 31, 31, 33, 33},
                           {true, true, false, false, true, true, false, false},
                           {{0, 74, 1}, {1, 77, 1}, {2, 81, 1}, {3, 77, 1}, {4, 76, 2}, {6, 74, 2},
                            {8, 74, 1}, {9, 77, 1}, {10, 82, 1}, {11, 77, 1}, {12, 81, 2}, {14, 77, 2},
                            {16, 79, 1}, {17, 82, 1}, {18, 86, 1}, {19, 82, 1}, {20, 81, 2}, {22, 79, 2},
                            {24, 76, 1}, {25, 81, 1}, {26, 85, 1}, {27, 81, 1}, {28, 76, 2}, {30, 73, 2}},
                           Wave::Saw, 4, true};
    case Music::Frozen:   // E minor, slow and cold
        return {96,
                {40, 36, 43, 38, 40, 36, 38, 35},
                {true, false, false, false, true, false, false, false},
                {{0, 79, 2}, {2, 76, 2}, {4, 83, 1.5}, {5.5, 81, 0.5}, {6, 79, 2},
                 {8, 74, 1}, {9, 76, 1}, {10, 79, 2}, {12, 78, 4},
                 {16, 79, 2}, {18, 83, 2}, {20, 84, 1.5}, {21.5, 83, 0.5}, {22, 79, 2},
                 {24, 78, 1}, {25, 79, 1}, {26, 81, 2}, {28, 75, 4}},
                Wave::Triangle, 2, false};
    case Music::Swamp:   // D minor, a lazy bounce
        return {104,
                {38, 38, 43, 43, 41, 41, 36, 45},
                {true, true, false, false, false, false, false, false},
                {{0, 74, 1}, {1, 77, 0.5}, {1.5, 79, 0.5}, {2, 77, 1}, {3, 74, 1}, {4, 72, 1}, {5, 74, 3},
                 {8, 79, 1}, {9, 81, 0.5}, {9.5, 79, 0.5}, {10, 77, 1}, {11, 74, 1}, {12, 79, 4},
                 {16, 77, 1}, {17, 76, 1}, {18, 74, 1}, {19, 72, 1}, {20, 77, 2}, {22, 76, 2},
                 {24, 72, 1}, {25, 74, 1}, {26, 76, 2}, {28, 73, 4}},
                Wave::Saw, 2, false};
    case Music::Volcano:   // C minor, fast and hot
        return {132,
                {36, 36, 44, 44, 39, 39, 43, 43},
                {true, true, false, false, false, false, false, false},
                {{0, 72, 0.5}, {0.5, 75, 0.5}, {1, 79, 1}, {2, 77, 1}, {3, 75, 1}, {4, 74, 2}, {6, 72, 2},
                 {8, 80, 1}, {9, 79, 1}, {10, 77, 1}, {11, 75, 1}, {12, 77, 4},
                 {16, 72, 0.5}, {16.5, 75, 0.5}, {17, 79, 1}, {18, 84, 2}, {20, 82, 2}, {22, 79, 2},
                 {24, 83, 1}, {25, 84, 1}, {26, 86, 2}, {28, 83, 4}},
                Wave::Saw, 4, true};
    case Music::Void:   // F# minor, wide and strange
        return {118,
                {42, 38, 45, 40, 42, 38, 40, 37},
                {true, false, false, false, true, false, false, false},
                {{0, 78, 3}, {3, 81, 1}, {4, 80, 2}, {6, 76, 2}, {8, 74, 4}, {12, 73, 4},
                 {16, 78, 2}, {18, 85, 2}, {20, 83, 2}, {22, 81, 2}, {24, 80, 3}, {27, 76, 1}, {28, 77, 4}},
                Wave::Sine, 2, false};
    case Music::Twins:   // G major and its E minor: a phrase, then its answer an octave up
        return {120,
                {43, 40, 36, 38, 43, 40, 36, 38},
                {false, true, false, false, false, true, false, false},
                {{0, 74, 1}, {1, 71, 1}, {2, 74, 1}, {3, 79, 1}, {4, 86, 1}, {5, 83, 1}, {6, 86, 1}, {7, 91, 1},
                 {8, 76, 1}, {9, 72, 1}, {10, 76, 2}, {12, 88, 1}, {13, 84, 1}, {14, 88, 2},
                 {16, 74, 1}, {17, 78, 1}, {18, 81, 2}, {20, 86, 1}, {21, 90, 1}, {22, 93, 2},
                 {24, 79, 2}, {26, 78, 1}, {27, 74, 1}, {28, 79, 4}},
                Wave::Square, 2, false};
    }
    return {};
}

} // namespace

std::vector<qint16> music(Music track)
{
    return track == Music::None ? std::vector<qint16>{} : renderSong(song(track));
}

std::vector<qint16> musicLayer(Music track)
{
    return track == Music::None ? std::vector<qint16>{} : renderLayer(song(track));
}

Music musicForWorld(int world)
{
    const Music byWorld[] = {Music::Main, Music::Frozen, Music::Swamp, Music::Volcano, Music::Void, Music::Twins};
    return byWorld[qBound(1, world, 6) - 1];
}

} // namespace Synth
