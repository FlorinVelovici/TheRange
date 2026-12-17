#pragma once
#include <QByteArray>
#include <QtGlobal>
#include <vector>

// Every sound effect of the game, made from oscillators and noise in code:
// like the art, nothing third-party. Pure logic, so it is unit-tested.
enum class Sfx {
    ShootSpeeder, ShootBomber, ShootDestroyer, Ricochet, Hit, Explode, BigExplode,
    Hurt, Switch, NukeLaunch, NukeImpact, BossWarning, BossCharge, BossDeath,
    Victory, GameOver, MenuMove, MenuSelect, Combo, Absorb,
};
constexpr int kSfxCount = int(Sfx::Absorb) + 1;

// Background music: short loops, also made in code. Main plays in the menus
// and in the first world; each other world has its own; Boss in every fight.
enum class Music { None, Main, Boss, Frozen, Swamp, Volcano, Void, Twins };
constexpr int kMusicCount = int(Music::Twins) + 1;

namespace Synth {

constexpr int kRate = 22050;

std::vector<qint16> render(Sfx sfx);              // mono samples at kRate
QByteArray wav(const std::vector<qint16> &pcm);   // a complete .wav file
const char *name(Sfx sfx);

std::vector<qint16> music(Music track);           // one seamless loop
// The same loop's intensity layer: driving drums and a pulsing bass, exactly
// as long, played along and faded in when the game gets dangerous.
std::vector<qint16> musicLayer(Music track);
const char *name(Music track);
Music musicForWorld(int world);                   // 1..6

} // namespace Synth
