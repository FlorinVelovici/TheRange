# TheRange

A 2D shooter in C++ and Qt 6, remade from my 2019 bachelor's project.

You switch between three characters, and each one is the only one that can destroy one kind of enemy:

| Character | Colour | Destroys |
|---|---|---|
| Speeder | cyan | small enemies |
| Bomber | magenta | medium enemies |
| Destroyer | orange | big enemies |

Every enemy carries the colour of the character that can kill it. Clear the waves, then take down the boss with the nuke.

> Work in progress. The original 2019 version is kept at the tag [`original-2019`](../../tree/original-2019) for a before/after comparison.

## Controls

| Action | Keys |
|---|---|
| Move | `W` `A` `S` `D` or arrow keys |
| Fire | `L` / `J` |
| Switch character | `K` |
| Nuke (boss) | `Space` |
| Debug overlay (FPS) | `F3` |
| Quit | `Esc` |

## Build

Requires CMake 3.21+ and Qt 6 (Widgets, Test).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/TheRange            # fullscreen
./build/TheRange --windowed
ctest --test-dir build      # unit tests
```

## Roadmap

1. ~~Skeleton: CMake, single game loop, smooth movement, procedural walk animation~~
2. Character/enemy matching, ricochets, distinct enemy movement patterns
3. Boss phases, nuke, health bar
4. Menu, game over / victory, restart, high score
5. Effects, sound, polish
6. Play in the browser (WebAssembly)
7. Side-by-side comparison with the 2019 version

See [ARCHITECTURE.md](ARCHITECTURE.md) (Romanian) for the design.

## Art

All art in this repository is drawn in code (`src/art/Placeholders.cpp`). The 2019 version used third-party images, which are not included. If you have local art, put PNGs with the same names in `assets/original/` (ignored by git) and they replace the placeholders.

## License

[MIT](LICENSE). This covers the code and the art drawn in code; it does not cover any local files you put in `assets/original/`.
