#pragma once
#include <QString>
#include "fx/Synth.h"

// Plays the synthesised effects. Built with Qt Multimedia when it is
// available (THERANGE_SOUND); otherwise every call does nothing, so the game
// works the same without sound (and in tools and tests).
namespace Sound {

void init();                 // call once from main(); without it play() is silent
void play(Sfx sfx);
void playMusic(Music track);   // loops until another track (or None)
void setIntensity(double level);   // 0..1: how loud the music's drum layer plays
void setMuted(bool muted);   // remembered between runs
void forceMute();            // --mute: silent for this run only, nothing saved
void setSuspended(bool on);  // the app is in the background: silent until it comes back
bool dump(const QString &dir);   // writes every effect as a .wav
bool muted();
// 0..10, remembered between runs.
void setMusicVolume(int v);
void setEffectsVolume(int v);
int musicVolume();
int effectsVolume();
bool available();

} // namespace Sound
