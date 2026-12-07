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

// Background music: short loops, also made in code.
enum class Music { None, Main, Boss };

namespace Synth {

constexpr int kRate = 22050;

std::vector<qint16> render(Sfx sfx);              // mono samples at kRate
QByteArray wav(const std::vector<qint16> &pcm);   // a complete .wav file
const char *name(Sfx sfx);

std::vector<qint16> music(Music track);           // one seamless loop
const char *name(Music track);

} // namespace Synth
