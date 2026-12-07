#include "fx/Sound.h"
#include <QDir>
#include <QFile>
#include <QSettings>

namespace {
bool g_forceMute = false;
int storedVolume(const char *key, int fallback) { return qBound(0, QSettings().value(key, fallback).toInt(), 10); }
} // namespace

int Sound::musicVolume() { return storedVolume("musicVolume", 7); }
int Sound::effectsVolume() { return storedVolume("effectsVolume", 7); }

bool Sound::dump(const QString &dir)
{
    QDir().mkpath(dir);
    bool ok = true;
    for (int i = 0; i < kSfxCount; ++i) {
        QFile f(QDir(dir).filePath(QString("%1.wav").arg(Synth::name(Sfx(i)))));
        ok &= f.open(QIODevice::WriteOnly) && f.write(Synth::wav(Synth::render(Sfx(i)))) > 0;
    }
    for (Music m : {Music::Main, Music::Boss}) {
        QFile f(QDir(dir).filePath(QString("%1.wav").arg(Synth::name(m))));
        ok &= f.open(QIODevice::WriteOnly) && f.write(Synth::wav(Synth::music(m))) > 0;
    }
    return ok;
}

void Sound::forceMute()
{
    g_forceMute = true;
}

#ifdef THERANGE_SOUND
#include <QSoundEffect>
#include <QTemporaryDir>
#include <QUrl>
#include <array>
#include <memory>
#include <vector>

namespace {
constexpr float kMusicMax = 0.40f, kEffectsMax = 0.75f;   // at volume 10
constexpr int kVoices = 4;   // the same effect can overlap this many times

struct Bank
{
    QTemporaryDir dir;
    std::array<std::vector<std::unique_ptr<QSoundEffect>>, kSfxCount> effects;
    std::array<int, kSfxCount> next{};
    std::array<std::unique_ptr<QSoundEffect>, 3> music;   // by Music
    Music track = Music::None;
    bool muted = false;
};
std::unique_ptr<Bank> g_bank;
} // namespace

namespace Sound {

void init()
{
    if (g_bank || g_forceMute)
        return;
    g_bank = std::make_unique<Bank>();
    g_bank->muted = QSettings().value("muted", false).toBool();
    if (!g_bank->dir.isValid())
        return;
    for (int i = 0; i < kSfxCount; ++i) {
        const Sfx s = Sfx(i);
        const QString path = QDir(g_bank->dir.path()).filePath(QString("%1.wav").arg(Synth::name(s)));
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly))
            continue;
        f.write(Synth::wav(Synth::render(s)));
        f.close();
        const int voices = (s == Sfx::BossWarning || s == Sfx::Victory || s == Sfx::GameOver
                            || s == Sfx::BossDeath) ? 1 : kVoices;
        for (int v = 0; v < voices; ++v) {
            auto e = std::make_unique<QSoundEffect>();
            e->setSource(QUrl::fromLocalFile(path));
            e->setVolume(kEffectsMax * effectsVolume() / 10.0f);
            g_bank->effects[i].push_back(std::move(e));
        }
    }
    for (Music m : {Music::Main, Music::Boss}) {
        const QString path = QDir(g_bank->dir.path()).filePath(QString("%1.wav").arg(Synth::name(m)));
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly))
            continue;
        f.write(Synth::wav(Synth::music(m)));
        f.close();
        auto e = std::make_unique<QSoundEffect>();
        e->setSource(QUrl::fromLocalFile(path));
        e->setLoopCount(QSoundEffect::Infinite);
        e->setVolume(kMusicMax * musicVolume() / 10.0f);
        g_bank->music[int(m)] = std::move(e);
    }
}

void playMusic(Music track)
{
    if (!g_bank)
        return;
    const bool same = track == g_bank->track;
    g_bank->track = track;
    for (int i = 0; i < 3; ++i) {
        auto &e = g_bank->music[i];
        if (!e)
            continue;
        const bool want = Music(i) == track && !g_bank->muted;
        if (!want)
            e->stop();
        else if (!same || !e->isPlaying())
            e->play();
    }
}

void play(Sfx sfx)
{
    if (!g_bank || g_bank->muted || g_forceMute)
        return;
    auto &list = g_bank->effects[int(sfx)];
    if (list.empty())
        return;
    int &n = g_bank->next[int(sfx)];
    list[n]->play();
    n = (n + 1) % int(list.size());
}

void setMuted(bool on)
{
    if (g_bank) {
        g_bank->muted = on;
        playMusic(g_bank->track);   // stops or restarts the music
    }
    QSettings().setValue("muted", on);
}

void setMusicVolume(int v)
{
    QSettings().setValue("musicVolume", qBound(0, v, 10));
    if (g_bank)
        for (auto &e : g_bank->music)
            if (e)
                e->setVolume(kMusicMax * musicVolume() / 10.0f);
}

void setEffectsVolume(int v)
{
    QSettings().setValue("effectsVolume", qBound(0, v, 10));
    if (g_bank)
        for (auto &list : g_bank->effects)
            for (auto &e : list)
                e->setVolume(kEffectsMax * effectsVolume() / 10.0f);
}

bool muted() { return g_bank ? g_bank->muted : QSettings().value("muted", false).toBool(); }
bool available() { return true; }

} // namespace Sound

#elif defined(__EMSCRIPTEN__)
// In the browser: Web Audio, fed straight with the synthesised samples.
// Browsers only allow sound after the first click, tap or key, so the
// AudioContext is resumed on the first one.
#include <emscripten.h>
#include <vector>

// clang-format off
EM_JS(void, tr_init, (int rate), {
    const AC = window.AudioContext || window.webkitAudioContext;
    if (!AC || Module.trSound) return;
    const ctx = new AC();
    const sfx = ctx.createGain(), music = ctx.createGain();
    sfx.connect(ctx.destination);
    music.connect(ctx.destination);
    Module.trSound = { ctx: ctx, sfx: sfx, music: music, rate: rate, buffers: [], playing: null };
    window.theRangeSound = Module.trSound;   // for checking from the console
    const resume = () => { if (ctx.state !== "running") ctx.resume(); };
    for (const ev of ["pointerdown", "pointerup", "touchstart", "touchend", "keydown", "keyup", "mousedown", "click"])
        document.addEventListener(ev, resume, { capture: true });
});
EM_JS(void, tr_load, (int id, const short *samples, int count), {
    const s = Module.trSound;
    if (!s) return;
    const buffer = s.ctx.createBuffer(1, Math.max(1, count), s.rate);
    const out = buffer.getChannelData(0);
    const pcm = HEAP16.subarray(samples >> 1, (samples >> 1) + count);
    for (let i = 0; i < count; ++i) out[i] = pcm[i] / 32768;
    s.buffers[id] = buffer;
});
EM_JS(void, tr_play, (int id), {
    const s = Module.trSound;
    if (!s || !s.buffers[id] || s.ctx.state !== "running") return;
    const src = s.ctx.createBufferSource();
    src.buffer = s.buffers[id];
    src.connect(s.sfx);
    src.start();
});
EM_JS(void, tr_music, (int id), {
    const s = Module.trSound;
    if (!s) return;
    if (s.playing) { try { s.playing.stop(); } catch (e) {} s.playing = null; }
    if (id < 0 || !s.buffers[id]) return;
    const src = s.ctx.createBufferSource();
    src.buffer = s.buffers[id];
    src.loop = true;
    src.connect(s.music);
    src.start();
    s.playing = src;
});
EM_JS(void, tr_volume, (double sfx, double music), {
    const s = Module.trSound;
    if (!s) return;
    s.sfx.gain.value = sfx;
    s.music.gain.value = music;
});
// clang-format on

namespace {
constexpr float kMusicMax = 0.40f, kEffectsMax = 0.75f;   // at volume 10
constexpr int kMusicBase = 1000;                           // buffer ids of the tracks
bool g_ready = false;
bool g_muted = false;
Music g_track = Music::None;

void applyVolume()
{
    tr_volume(kEffectsMax * Sound::effectsVolume() / 10.0, kMusicMax * Sound::musicVolume() / 10.0);
}
} // namespace

namespace Sound {

void init()
{
    if (g_ready || g_forceMute)
        return;
    g_ready = true;
    g_muted = QSettings().value("muted", false).toBool();
    tr_init(Synth::kRate);
    for (int i = 0; i < kSfxCount; ++i) {
        const std::vector<qint16> pcm = Synth::render(Sfx(i));
        tr_load(i, pcm.data(), int(pcm.size()));
    }
    for (Music m : {Music::Main, Music::Boss}) {
        const std::vector<qint16> pcm = Synth::music(m);
        tr_load(kMusicBase + int(m), pcm.data(), int(pcm.size()));
    }
    applyVolume();
}

void playMusic(Music track)
{
    if (!g_ready)
        return;
    const bool same = track == g_track;
    g_track = track;
    if (g_muted || track == Music::None)
        tr_music(-1);
    else if (!same)
        tr_music(kMusicBase + int(track));
}

void play(Sfx sfx)
{
    if (g_ready && !g_muted)
        tr_play(int(sfx));
}

void setMuted(bool on)
{
    QSettings().setValue("muted", on);
    if (!g_ready)
        return;
    g_muted = on;
    tr_music(on || g_track == Music::None ? -1 : kMusicBase + int(g_track));
}

void setMusicVolume(int v)
{
    QSettings().setValue("musicVolume", qBound(0, v, 10));
    if (g_ready)
        applyVolume();
}

void setEffectsVolume(int v)
{
    QSettings().setValue("effectsVolume", qBound(0, v, 10));
    if (g_ready)
        applyVolume();
}

bool muted() { return g_ready ? g_muted : QSettings().value("muted", false).toBool(); }
bool available() { return true; }

} // namespace Sound

#else

namespace Sound {
void init() {}
void play(Sfx) {}
void playMusic(Music) {}
void setMusicVolume(int v) { QSettings().setValue("musicVolume", qBound(0, v, 10)); }
void setEffectsVolume(int v) { QSettings().setValue("effectsVolume", qBound(0, v, 10)); }
void setMuted(bool on) { QSettings().setValue("muted", on); }
bool muted() { return QSettings().value("muted", false).toBool(); }
bool available() { return false; }
} // namespace Sound

#endif
