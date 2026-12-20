# 2019 vs. remake

TheRange was my bachelor's project in 2019: a Qt top-down shooter where you switch between three characters. The idea was that each character can destroy only one kind of enemy, but the 2019 version never got that far. This remake keeps the idea, the setting and the Qt stack, and builds the game the way I would build it now.

The 2019 code is kept unchanged at the tag [`original-2019`](../../tree/original-2019) (without its images, which were third-party art and are not published).

| | 2019 | Remake |
|---|---|---|
| Main menu | Three small buttons beside the game; the game started at once | Menu inside the game: Play, levels, challenges, mode, workshop, achievements, records, settings; keyboard, mouse, gamepad and touch |
| Screenshot | not published (third-party art) | ![Menu](docs/screenshots/menu.png) |

## The game

| | 2019 | Remake |
|---|---|---|
| Core idea: each character destroys one kind of enemy | Planned, not implemented: any shot killed anything | The rule of the game, in one function (`canDamage`); wrong shots ricochet off |
| Telling which character to use | Nothing on screen | Every enemy is outlined in the colour of its character; the HUD shows what the current one destroys |
| Enemy movement | All straight down; only the speed differed | Small: zig-zag. Medium: wave, then a dive (announced by a shake). Big: slow and straight, three hits |
| Boss | Appeared at a score of 48, 100, 152... only if the 3 s timer caught that exact score; could appear again every 3 s | Six bosses, one per world; each comes once, after a warning, with three phases and its own bullet patterns (spirals, rings with a gap, walls in three colours, sweeping beams, crossfire); every attack shows its colours first |
| Nuke | Unlimited, no cooldown: hold Space. Also killed normal enemies | Charged by killing the boss's minions with the right character; aimed; only hurts the boss |
| Difficulty | One | Easy / Normal / Hard, tuned with a bot that plays thousands of runs |
| Scoring | +4 per kill | Points per enemy, combo up to x4 for quick right-character kills, high score per mode |
| End of the game | The window closed | Game Over / Victory screen with statistics, Play again |
| Pause | None | `Esc` / `P`, and automatically when the window loses focus |
| Learning the game | Nothing | A short tutorial on the first run; a wrong shot says which character would have worked |
| Levels | One endless screen | 30 levels in 6 worlds, each world with its own background, music and mechanics (swarms, shifters, armour, wind, overheating, meteors, darkness, linked pairs); a level select with up to three stars per level |
| After the boss | The window closed, same as on a loss | Victory screen with statistics, the next level, or an optional endless mode |
| Rewards | None | Combo multiplier; long combos drop power-ups; an upgrade to choose during a run; stars open Workshop perks and looks; 18 achievements |
| Playing with others | None | Daily and weekly challenges (the same waves for everyone) with online leaderboards, and a link that dares a friend to beat your score |
| Settings | None | Music and effects volume, remappable controls, colour-blind symbols, a slower game speed, less screen shake, vibration on phones |
| Instructions | Swapped keys (said `K` fires and `L` switches; the game did the opposite) | Generated from the key bindings the game uses |
| "Last game info" | Always 0 (read a new, empty scoreboard) | Last game and high score per mode, saved |
| Sound | None | 20 effects and a music loop for each world and for the boss fights, synthesised in code; the drums come in as the action builds |
| Effects | None | Particles, shockwaves, screen shake, hit-stop, flashes, floating score |

![Boss fight](docs/screenshots/boss.png)

## The code

| | 2019 | Remake |
|---|---|---|
| Build | qmake | CMake |
| Lines of C++ | ~1,040 in 14 files | ~14,000 in 111 files, plus ~2,700 lines of tests |
| Game loop | One `QTimer` per enemy, per bullet and per spawner, each moving its own object | One loop at 60 FPS with `dt`; everything updates in order |
| Object lifetime | `delete this` from timer slots (7 places), so use-after-free crashes | The `World` owns every entity and removes dead ones at the end of the frame |
| Input | One step per key press; `switch` with a missing `break` (fallthrough) | Held keys tracked as a set: smooth movement, several keys at once |
| Screen size | 1920×1080 hard-coded | Fixed logical scene scaled to any window |
| Randomness | `rand()` never seeded: the same game every time | `QRandomGenerator`; seeded runs for tests and the simulation |
| Logic vs. graphics | Mixed: enemies were `QGraphicsPixmapItem`s with timers | Logic separate from sprites, so it is unit-tested |
| Tests | None | 15 QtTest suites with 150+ test functions; 35 browser tests that play the game on emulated Android and iPhone; checks for the leaderboard server |
| Balancing | None | `therange_balance`: plays runs headless with a bot and reports win rate, time to boss and why runs are lost |
| Art | Third-party pixel-art images | Original pixel art drawn in code (`src/art/Placeholders.cpp`), with walk frames; local art can still be dropped in |
| Platforms | Desktop only | Desktop (built and tested on Linux); the browser (Qt for WebAssembly, on GitHub Pages, installable and offline); an Android app |
| Online | None | A small Cloudflare Worker for leaderboards, play counts and crash reports, with nothing personal kept |

## How the difficulty was tuned

A bot (`src/systems/Bot.cpp`) plays the real game: it sees what a player sees and presses the same keys. `therange_balance` runs it many times per mode without a window. The numbers led to changes a playtest would also have found, but faster:

- Medium enemies moved sideways faster than the Bomber could follow them, so they couldn't be tracked: their wave is now slower.
- A medium enemy's dive came without warning and still cost a life after you dodged it. Now it stops and shakes first, and a dodged dive costs nothing.
- Big enemies need three hits, and the Destroyer fired too slowly to keep up later in a run: it fires faster now, and the spawn rate ramps up more gently.
- In the boss fight the nuke was almost impossible to aim at a boss that turns often. The boss now stands still for a moment after each attack.
- Minions that got past you in the boss fight cost lives, on top of everything else. Now they push the boss closer to the line instead.

The same tool tuned each of the 30 levels later (the table per level is in the [README](README.md)). With a bot at the same skill on every mode, after tuning (level 1):

| Mode | Bot wins | Reaches the boss |
|---|---|---|
| Easy | 100% | 100% |
| Normal | 45% | 100% |
| Hard | 11% | 58% |
