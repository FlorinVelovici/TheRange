# TheRange

A 2D shooter in C++ and Qt 6, remade from my 2019 bachelor's project.

![Waves](docs/screenshots/waves.png)

You switch between three characters, and each one is the only one that can destroy one kind of enemy:

| Character | Colour | Destroys |
|---|---|---|
| Speeder | cyan | small enemies |
| Bomber | magenta | medium enemies |
| Destroyer | orange | big enemies |

Every enemy is outlined in the colour of the character that can kill it; shots from the wrong character ricochet off. Small enemies zig-zag, medium ones wave and then dive at you (they stop and shake first, so you can react), big ones are slow but take three hits. An enemy that reaches the ground costs you a life (and your combo). Quick kills with the right character build a combo (up to x4); a ricochet or a hit breaks it.

After enough kills (10 / 15 / 16 by mode) the boss, Nemesis, arrives. Normal shots bounce off it: only the nuke hurts it. You charge nukes by killing its minions with the right character, so the boss fight is the same matching game, taken to the end. It has three phases: it sweeps and summons minions of one colour, then fires orbs at you, then speeds up, summons mixed minions and fires orbs in a fan. Every attack is announced by a glow first, and after it the boss stands still for a moment: that is the time to fire the nuke. It also sinks slowly, a bit faster for every minion that gets past you; if it reaches the line, you lose.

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
| Sound on / off | `M` |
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

Other options:

| Option | What it does |
|---|---|
| `--difficulty easy\|normal\|hard` | start in that mode |
| `--autoplay` | a bot plays (demo) |
| `--mute` | no sound for this run |
| `--boss` | straight to the boss fight (testing) |
| `--dump-art <dir>` / `--dump-sounds <dir>` | write the art / sound effects to files |
| `--shot <file> --shot-at <s>` | save a screenshot after some seconds and exit |

`therange_balance [runs]` plays many runs headless with the bot and prints, per mode, how often it wins and why it loses. It is how the difficulty was tuned:

| Mode | Bot wins | Reaches the boss | Boss fight |
|---|---|---|---|
| Easy | 90% | 100% | ~70 s |
| Normal | 31% | 100% | ~55 s |
| Hard | 5% | 48% | ~30 s |


## Roadmap

1. ~~Skeleton: CMake, single game loop, smooth movement, procedural walk animation~~
2. ~~Character/enemy matching, ricochets, distinct enemy movement patterns, Easy/Normal/Hard~~
3. ~~Boss: three phases, nuke charged by kills, health bar, victory~~
4. ~~Menu, pause, game over / victory screens, restart, high score per mode~~
5. ~~Effects, sound, combo, colour outlines, balance (with a bot and a simulation tool)~~
6. Play in the browser (WebAssembly): workflow ready in `.github/workflows/pages.yml`
7. ~~Side-by-side comparison with the 2019 version ([COMPARISON.md](COMPARISON.md))~~

See [ARCHITECTURE.md](ARCHITECTURE.md) (Romanian) for the design.

## Art

All art in this repository is drawn in code (`src/art/Placeholders.cpp`), and all sounds are synthesised in code (`src/fx/Synth.cpp`). The 2019 version used third-party images, which are not included. If you have local art, put PNGs with the same names in `assets/original/` (ignored by git) and they replace the placeholders.

## License

[MIT](LICENSE). This covers the code and the art drawn in code; it does not cover any local files you put in `assets/original/`.
