# TheRange

A 2D shooter in C++ and Qt 6, remade from my 2019 bachelor's project.

You switch between three characters, and each one is the only one that can destroy one kind of enemy:

| Character | Colour | Destroys |
|---|---|---|
| Speeder | cyan | small enemies |
| Bomber | magenta | medium enemies |
| Destroyer | orange | big enemies |

Every enemy carries the colour of the character that can kill it; shots from the wrong character ricochet off. Small enemies zig-zag, medium ones wave and then dive at you, big ones are slow but take three hits.

After enough kills (10 / 15 / 20 by mode) the boss, Nemesis, arrives. Normal shots bounce off it: only the nuke hurts it. You charge nukes by killing its minions with the right character, so the boss fight is the same matching game, taken to the end. It has three phases: it sweeps and summons minions of one colour, then fires orbs at you, then speeds up, summons mixed minions and fires orbs in a fan. Every attack is announced by a glow first. It also sinks slowly; if it reaches the line, you lose.

Three difficulty modes (Easy, Normal, Hard) change enemy speed, spawn rate, health, score multiplier and the boss (when it comes, how many nukes it takes, how fast it sinks). Pick one in the main menu or with `--difficulty easy|normal|hard`. The high score is kept per mode, along with your last game.

> Work in progress. The original 2019 version is kept at the tag [`original-2019`](../../tree/original-2019) for a before/after comparison.

## Controls

| Action | Keys |
|---|---|
| Move | `W` `A` `S` `D` or arrow keys |
| Fire | `L` / `J` |
| Switch character | `K` |
| Nuke (boss) | `Space` |
| Pause | `Esc` / `P` |
| Menus | `W` / `S` or arrows, `Enter` / `Space`, `Esc` back; mouse works too |
| Difficulty (main menu) | `A` / `D`, or `1` / `2` / `3` |
| Debug overlay (FPS) | `F3` |

## Build

Requires CMake 3.21+ and Qt 6 (Widgets, Test).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/TheRange            # fullscreen
./build/TheRange --windowed
./build/TheRange --boss     # straight to the boss fight (for testing)
ctest --test-dir build      # unit tests
```

## Roadmap

1. ~~Skeleton: CMake, single game loop, smooth movement, procedural walk animation~~
2. ~~Character/enemy matching, ricochets, distinct enemy movement patterns, Easy/Normal/Hard~~
3. ~~Boss: three phases, nuke charged by kills, health bar, victory~~
4. ~~Menu, pause, game over / victory screens, restart, high score per mode~~
5. Effects, sound, polish
6. Play in the browser (WebAssembly)
7. Side-by-side comparison with the 2019 version

See [ARCHITECTURE.md](ARCHITECTURE.md) (Romanian) for the design.

## Art

All art in this repository is drawn in code (`src/art/Placeholders.cpp`). The 2019 version used third-party images, which are not included. If you have local art, put PNGs with the same names in `assets/original/` (ignored by git) and they replace the placeholders.

## License

[MIT](LICENSE). This covers the code and the art drawn in code; it does not cover any local files you put in `assets/original/`.
