# TheRange

[![CI](https://github.com/FlorinVelovici/TheRange/actions/workflows/ci.yml/badge.svg)](https://github.com/FlorinVelovici/TheRange/actions/workflows/ci.yml)

A 2D pixel-art shooter in C++ and Qt 6, remade from my 2019 bachelor's project.

**[Play it in the browser](https://florinvelovici.github.io/TheRange/)**: keyboard, or touch on a phone; sound starts at the first click or tap.

![A bot playing the first level](docs/demo.gif)

You switch between three characters, and each one is the only one that can destroy one kind of enemy:

| Character | Colour | Destroys |
|---|---|---|
| Speeder | cyan | small enemies |
| Bomber | magenta | medium enemies |
| Destroyer | orange | big enemies |

Every enemy is outlined in the colour of the character that can kill it; shots from the wrong character ricochet off. Small enemies zig-zag, medium ones wave and then dive at you (they stop and shake first, so you can react), big ones are slow but take three hits. An enemy that reaches the ground costs you a life (and your combo). Quick kills with the right character build a combo (up to x4); a ricochet or a hit breaks it. Shoot with the wrong character and the game tells you which one would have worked. Every 15 kills in one combo drop a power-up: a shield that takes the next hit, rapid fire, an extra life, or a nuke charge during the boss fight.

Your first game starts with a short tutorial: one kind of enemy at a time, with the character that kills it. You can replay it from the main menu.

![Tutorial](docs/screenshots/tutorial.png)

After enough kills (10 / 15 / 16 by mode) the boss, Nemesis, arrives. Normal shots bounce off it: only the nuke hurts it. You charge nukes by killing its minions with the right character, so the boss fight is the same matching game, taken to the end. It has three phases: it sweeps and summons minions of one colour, then fires orbs at you, then speeds up, summons mixed minions and fires orbs in a fan. Every attack is announced by a glow first, and after it the boss stands still for a moment: that is the time to fire the nuke. It also sinks slowly, a bit faster for every minion that gets past you; if it reaches the line, you lose. At 15 kills, then 37, 67 and so on, the game stops and you **choose 1 of 3 upgrades** for the rest of the run: fire faster, move faster, an extra life, a longer combo window, bigger chain bonuses, wrong shots that don't break the combo, stronger absorbing, or shots that pierce.

Three kills in a row of the same colour make a **chain** (+100); chains in a row double the bonus, but a different colour in the middle of three breaks it.

The **daily challenge** gives everyone the same waves for the day (Normal mode, a seed made from the UTC date), with its own best score per day.

The boss's orbs come in the three colours too: an orb of your current character's colour is **absorbed** instead of hurting you, and charges the nuke. Dodge, or switch and soak it.

Beat it and the **second level** opens: the Frozen Wastes, with faster enemies and the Warden, a boss that fires rings of orbs with a gap aimed at you. After a victory you can also keep going in **endless** mode: health restored, and waves that keep getting faster until you fall.

![Boss](docs/screenshots/boss.png)

Three difficulty modes (Easy, Normal, Hard) change enemy speed, spawn rate, health, score multiplier and the boss (when it comes, how many nukes it takes, how fast it sinks). Pick one in the main menu or with `--difficulty easy|normal|hard`. The high score is kept per mode, along with your last game.

The original 2019 version is kept at the tag [`original-2019`](../../tree/original-2019). [COMPARISON.md](COMPARISON.md) puts the two side by side.

## Controls

| Action | Keys |
|---|---|
| Move | `W` `A` `S` `D` or arrow keys |
| Fire (hold) | `Space` |
| Switch character | `Q` previous, `E` next, or `1` / `2` / `3` |
| Nuke (boss) | `Shift` |
| Pause | `Esc` / `P` |
| Menus | `W` / `S` or arrows, `Enter` / `Space`, `Esc` back; mouse works too |
| Difficulty (main menu) | `A` / `D`, or `1` / `2` / `3` |
| Sound and music on / off | `M` |
| Play again at once (end screen, pause) | `R` |
| Fullscreen / window (remembered) | `F11` |
| Gamepad | stick or D-pad move, X / B / Y = Speeder / Bomber / Destroyer (and fire), A fire, LB / RB switch, trigger = nuke, Start pause |
| Volume, remap fire / nuke / switch | main menu → Settings |
| Colour-blind symbols, game speed (100 / 85 / 70%), screen shake | main menu → Settings |

On a phone or tablet the controls appear on screen at the first touch: a stick anywhere on the left half, and three coloured buttons on the right. Holding a button turns you into that character and fires, so one thumb switches and shoots.
| Debug overlay (FPS) | `F3` |

## Build

Requires CMake 3.21+ and Qt 6 (Widgets, Test; Multimedia for sound, optional).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/TheRange            # fullscreen
./build/TheRange --windowed
./build/TheRange --boss     # straight to the boss fight (for testing)
ctest --test-dir build      # unit tests
```

Browser build (Qt for WebAssembly, single-threaded, with Emscripten active):

```sh
qt-cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DTHERANGE_SOUND=OFF -DTHERANGE_ORIGINAL_ART=OFF
cmake --build build-wasm -j
cp web/index.html build-wasm/          # our page (draws at ~1280x720, the browser scales it)
python3 -m http.server -d build-wasm   # then open http://localhost:8000/ (add ?profile for frame timings)
```

Other options:

| Option | What it does |
|---|---|
| `--difficulty easy\|normal\|hard` | start in that mode |
| `--autoplay` | a bot plays (demo) |
| `--mute` | no sound for this run |
| `--boss` | straight to the boss fight (testing) |
| `--tutorial` | start with the tutorial |
| `--no-vsync` | the old 16 ms timer instead of following the screen |
| `--touch` | show the touch controls on a desktop |
| `--level 2` | start on the second level (testing) |
| `--record <dir> --record-seconds <s>` | save frames at 20 FPS (for the animation above) |
| `--dump-art <dir>` / `--dump-sounds <dir>` | write the art / sound effects and music to files |
| `--shot <file> --shot-at <s>` | save a screenshot after some seconds and exit |

`therange_balance [runs] [skill] [level]` plays many runs headless with the bot and prints, per mode, how often it wins and why it loses. It is how the difficulty was tuned (bot skill 0.85):

| Mode | Level 1: bot wins | Level 2: bot wins |
|---|---|---|
| Easy | 100% | 100% |
| Normal | 45% | 36% |
| Hard | 11% | 0% |


## Roadmap

1. ~~Skeleton: CMake, single game loop, smooth movement, procedural walk animation~~
2. ~~Character/enemy matching, ricochets, distinct enemy movement patterns, Easy/Normal/Hard~~
3. ~~Boss: three phases, nuke charged by kills, health bar, victory~~
4. ~~Menu, pause, game over / victory screens, restart, high score per mode~~
5. ~~Effects, sound, combo, colour outlines, balance (with a bot and a simulation tool)~~
6. ~~Play in the browser (Qt for WebAssembly, published by `.github/workflows/pages.yml`)~~
7. ~~Side-by-side comparison with the 2019 version ([COMPARISON.md](COMPARISON.md))~~
8. ~~Pixel art for everything, walk frames, tutorial, wrong-character help, music, endless mode~~
9. ~~Power-ups, settings (volume, remapping), a second level and boss, polish~~

See [ARCHITECTURE.md](ARCHITECTURE.md) (Romanian) for the design.

## Art

All art in this repository is pixel art drawn in code (`src/art/Placeholders.cpp`), and all sounds and music are synthesised in code (`src/fx/Synth.cpp`). The 2019 version used third-party images, which are not included. If you have local art, put PNGs with the same names in `assets/original/` (ignored by git) and they replace the placeholders.

## License

[MIT](LICENSE). This covers the code and the art drawn in code; it does not cover any local files you put in `assets/original/`.
