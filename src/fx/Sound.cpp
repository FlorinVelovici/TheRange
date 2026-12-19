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
    for (int i = 1; i < kMusicCount; ++i) {
        const Music m = Music(i);
        QFile f(QDir(dir).filePath(QString("%1.wav").arg(Synth::name(m))));
        ok &= f.open(QIODevice::WriteOnly) && f.write(Synth::wav(Synth::music(m))) > 0;
        QFile l(QDir(dir).filePath(QString("%1_layer.wav").arg(Synth::name(m))));
        ok &= l.open(QIODevice::WriteOnly) && l.write(Synth::wav(Synth::musicLayer(m))) > 0;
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
    // By Music: the loop and its intensity layer, made the first time they play.
    std::array<std::unique_ptr<QSoundEffect>, kMusicCount> music, layer;
    Music track = Music::None;
    double intensity = 0;
    bool muted = false;
    bool suspended = false;   // in the background (not saved)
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
}

namespace {
std::unique_ptr<QSoundEffect> loop(const QString &file, const std::vector<qint16> &pcm)
{
    const QString path = QDir(g_bank->dir.path()).filePath(file);
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return nullptr;
    f.write(Synth::wav(pcm));
    f.close();
    auto e = std::make_unique<QSoundEffect>();
    e->setSource(QUrl::fromLocalFile(path));
    e->setLoopCount(QSoundEffect::Infinite);
    return e;
}

void applyMusicVolume()
{
    const float base = kMusicMax * musicVolume() / 10.0f;
    for (int i = 0; i < kMusicCount; ++i) {
        if (g_bank->music[i])
            g_bank->music[i]->setVolume(base);
        if (g_bank->layer[i])
            g_bank->layer[i]->setVolume(base * float(g_bank->intensity));
    }
}
} // namespace

void playMusic(Music track)
{
    if (!g_bank)
        return;
    const bool same = track == g_bank->track;
    g_bank->track = track;
    const int t = int(track);
    if (track != Music::None && !g_bank->music[t]) {
        g_bank->music[t] = loop(QString("%1.wav").arg(Synth::name(track)), Synth::music(track));
        g_bank->layer[t] = loop(QString("%1_layer.wav").arg(Synth::name(track)), Synth::musicLayer(track));
        applyMusicVolume();
    }
    for (int i = 0; i < kMusicCount; ++i) {
        const bool want = i == t && !g_bank->muted && !g_bank->suspended;
        for (auto *e : {g_bank->music[i].get(), g_bank->layer[i].get()}) {
            if (!e)
                continue;
            if (!want)
                e->stop();
            else if (!same || !e->isPlaying())
                e->play();   // the loop and its layer start together and are as long
        }
    }
}

void setIntensity(double level)
{
    if (!g_bank)
        return;
    level = qBound(0.0, level, 1.0);
    if (qAbs(level - g_bank->intensity) < 0.02)
        return;
    g_bank->intensity = level;
    applyMusicVolume();
}

void play(Sfx sfx)
{
    if (!g_bank || g_bank->muted || g_bank->suspended || g_forceMute)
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

void setSuspended(bool on)
{
    if (!g_bank || g_bank->suspended == on)
        return;
    g_bank->suspended = on;
    playMusic(g_bank->track);   // stops or restarts the music
}

void setMusicVolume(int v)
{
    QSettings().setValue("musicVolume", qBound(0, v, 10));
    if (g_bank)
        applyMusicVolume();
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
    const sfx = ctx.createGain(), music = ctx.createGain(), layer = ctx.createGain();
    sfx.connect(ctx.destination);
    music.connect(ctx.destination);
    layer.gain.value = 0;
    layer.connect(music);
    Module.trSound = { ctx: ctx, sfx: sfx, music: music, layer: layer, rate: rate, buffers: [], playing: [] };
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
EM_JS(void, tr_music, (int id, int layerId), {
    const s = Module.trSound;
    if (!s) return;
    for (const p of s.playing) { try { p.stop(); } catch (e) {} }
    s.playing = [];
    if (id < 0 || !s.buffers[id]) return;
    const at = s.ctx.currentTime + 0.05;   // the loop and its layer start on the same sample
    for (const [b, out] of [[id, s.music], [layerId, s.layer]]) {
        if (!s.buffers[b]) continue;
        const src = s.ctx.createBufferSource();
        src.buffer = s.buffers[b];
        src.loop = true;
        src.connect(out);
        src.start(at);
        s.playing.push(src);
    }
});
EM_JS(void, tr_layer, (double gain), {
    const s = Module.trSound;
    if (!s) return;
    s.layer.gain.setTargetAtTime(gain, s.ctx.currentTime, 0.25);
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
constexpr int kLayerBase = 2000;                           // and of their layers
bool g_ready = false;
bool g_loaded[kMusicCount] = {};   // made the first time they play
double g_intensity = 0;
bool g_muted = false;
bool g_suspended = false;   // in the background (not saved)
Music g_track = Music::None;

void applyVolume()
{
    tr_volume(kEffectsMax * Sound::effectsVolume() / 10.0, kMusicMax * Sound::musicVolume() / 10.0);
}

void startTrack(Music track)
{
    const int t = int(track);
    if (!g_loaded[t]) {
        g_loaded[t] = true;
        const std::vector<qint16> pcm = Synth::music(track), layer = Synth::musicLayer(track);
        tr_load(kMusicBase + t, pcm.data(), int(pcm.size()));
        tr_load(kLayerBase + t, layer.data(), int(layer.size()));
    }
    tr_music(kMusicBase + t, kLayerBase + t);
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
    applyVolume();
}

void playMusic(Music track)
{
    if (!g_ready)
        return;
    const bool same = track == g_track;
    g_track = track;
    if (g_muted || g_suspended || track == Music::None)
        tr_music(-1, -1);
    else if (!same)
        startTrack(track);
}

void setIntensity(double level)
{
    level = qBound(0.0, level, 1.0);
    if (!g_ready || qAbs(level - g_intensity) < 0.02)
        return;
    g_intensity = level;
    tr_layer(level);
}

void play(Sfx sfx)
{
    if (g_ready && !g_muted && !g_suspended)
        tr_play(int(sfx));
}

void setMuted(bool on)
{
    QSettings().setValue("muted", on);
    if (!g_ready)
        return;
    g_muted = on;
    if (on || g_suspended || g_track == Music::None)
        tr_music(-1, -1);
    else
        startTrack(g_track);
}

void setSuspended(bool on)
{
    if (!g_ready || g_suspended == on)
        return;
    g_suspended = on;
    if (on || g_muted || g_track == Music::None)
        tr_music(-1, -1);
    else
        startTrack(g_track);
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
void setIntensity(double) {}
void setMusicVolume(int v) { QSettings().setValue("musicVolume", qBound(0, v, 10)); }
void setEffectsVolume(int v) { QSettings().setValue("effectsVolume", qBound(0, v, 10)); }
void setMuted(bool on) { QSettings().setValue("muted", on); }
void setSuspended(bool) {}
bool muted() { return QSettings().value("muted", false).toBool(); }
bool available() { return false; }
} // namespace Sound

#endif
