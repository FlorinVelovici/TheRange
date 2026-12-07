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
