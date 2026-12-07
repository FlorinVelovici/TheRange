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
        "victory", "game_over", "menu_move", "menu_select", "combo",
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

} // namespace Synth
