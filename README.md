# TheRange

[![CI](https://github.com/FlorinVelovici/TheRange/actions/workflows/ci.yml/badge.svg)](https://github.com/FlorinVelovici/TheRange/actions/workflows/ci.yml)

A 2D pixel-art shooter in C++ and Qt 6, remade from my 2019 bachelor's project.

**[Play it in the browser](https://therange.pages.dev)** (also at [GitHub Pages](https://florinvelovici.github.io/TheRange/)): keyboard, or touch on a phone; sound starts at the first click or tap.

![Trailer: the bot playing levels from all six worlds and two bosses](docs/trailer.gif)

On a phone, held sideways: touch buttons for the three characters and the nuke sit beside the game.

| Playing on a phone | A boss fight (The Warden) |
|---|---|
| ![On a phone: the touch buttons beside the game](docs/phone.gif) | ![The Warden, boss of the Ice world, on a phone](docs/boss-fight.gif) |

You switch between three characters, and each one is the only one that can destroy one kind of enemy:

| Character | Colour | Destroys |
|---|---|---|
| Speeder | cyan | small enemies |
| Bomber | magenta | medium enemies |
| Destroyer | orange | big enemies |

Every enemy is outlined in the colour of the character that can kill it; shots from the wrong character ricochet off. Small enemies zig-zag, medium ones wave and then dive at you (they stop and shake first, so you can react), big ones are slow but take three hits. An enemy that reaches the ground costs you a life (and your combo). Quick kills with the right character build a combo (up to x4); a ricochet or a hit breaks it. Shoot with the wrong character and the game tells you which one would have worked. Every 15 kills in one combo drop a power-up: a shield that takes the next hit, rapid fire, an extra life, or a nuke charge during the boss fight.

Your first game starts with a short tutorial: one kind of enemy at a time, with the character that kills it. You can replay it from the main menu.

![Tutorial](docs/screenshots/tutorial.png)

At the end of the first world the boss, Nemesis, arrives (after 10 / 15 / 16 kills by mode). Normal shots bounce off it: only the nuke hurts it. You charge nukes by killing its minions with the right character, so the boss fight is the same matching game, taken to the end. It has three phases: it sweeps and summons minions of one colour, then fires orbs at you, then speeds up, summons mixed minions and fires orbs in a fan. Every attack is announced by a glow first, and after it the boss stands still for a moment: that is the time to fire the nuke. It also sinks slowly, a bit faster for every minion that gets past you; if it reaches the line, you lose. At 15 kills, then 37, 67 and so on, the game stops and you **choose 1 of 3 upgrades** for the rest of the run: fire faster, move faster, an extra life, a longer combo window, bigger chain bonuses, wrong shots that don't break the combo, stronger absorbing, or shots that pierce.

Three kills in a row of the same colour make a **chain** (+100); chains in a row double the bonus, but a different colour in the middle of three breaks it.

**Challenges** (from the main menu): the **daily challenge** gives everyone the same waves for the day (Normal mode, a seed made from the UTC date), with its own best score per day. The **weekly challenge** runs Monday to Sunday with a twist that changes every week: fast enemies, a swarm, two hearts for double points, or every level in the dark. Both have online leaderboards. Play at least one game a day to build a **streak**: every 7 days in a row give a bonus star for the Workshop.

**Dare a friend**: "Share score" after a daily sends a link that opens on that day's waves, with your score to beat; their end screen says who won, and their share passes the dare on. On Android phones the game **vibrates** when you are hit, die or kill a boss (Settings turns it off; Safari on the iPhone does not let pages vibrate).

![Challenges](docs/screenshots/challenges.png)

**Looks**: the Workshop's second row dresses the characters in Gold, Frost or Obsidian (20, 40 and 60 stars). A look recolours only their grey parts, metal, hair and boots: the colour that says which enemies a character destroys stays the same.

**Feedback and crash reports**: Settings, "Send feedback" opens a small form (on the desktop, the GitHub issues). If the page hits an error, it sends the message, the kind of device and the browser's name and version to the same server, at most a few a visit; nothing else.

The boss's orbs come in the three colours too: an orb of your current character's colour is **absorbed** instead of hurting you, and charges the nuke. Dodge, or switch and soak it.

![Boss](docs/screenshots/boss.png)

Three difficulty modes (Easy, Normal, Hard) change enemy speed, spawn rate, health, score multiplier and the boss (when it comes, how many nukes it takes, how fast it sinks). Pick one in the main menu or with `--difficulty easy|normal|hard`. The high score is kept per mode, along with your last game.

The original 2019 version is kept at the tag [`original-2019`](../../tree/original-2019). [COMPARISON.md](COMPARISON.md) puts the two side by side.

## Levels

There are **30 levels in 6 worlds**. Levels 1-4 of a world end when you reach a kill target; each one teaches one new idea, or mixes ones you already know. Level 5 of every world is its boss. **Play** starts the highest level you have opened; **Levels** opens a grid of 6 rows of 5 (arrows or mouse, Enter to play). Clearing a level opens the next and gives up to three stars: one for clearing it, two with half your health or more left, three without losing a life. The end screen offers the next level; score and upgrades carry over and health is restored. Later levels are a little faster and denser, on top of the Easy / Normal / Hard mode.

Stars also open **Workshop** perks for good: a spare heart at 10 stars, a half-charged second nuke in boss fights at 20, a 6-second shield at the start of each level at 35, and a longer combo at 50. Each can be turned off; none is used in the daily challenge. **Achievements** (18) reward clearing a level without losing a life or without a single ricochet, long combos and chains, each boss, Hard mode, stars, endless and the daily challenge; they are checked at the end of each level. Achievements, the Workshop and the upgrade you choose during a run are shown like an inventory: a grid of pixel-art icons (a gold medal for each achievement, a cyan badge for each perk, a card for each upgrade), grey with a padlock until earned, with the details of the selected one below.

The **music** is adaptive: every world has its own theme, and a layer of drums and bass under it comes in as the screen fills with enemies, as your health runs low and in boss fights, then fades out when things calm down.

| World | Levels | New ideas | Boss |
|---|---|---|---|
| 1 The Range | 1 First Contact, 2 Swarm, 3 Shifting Colours, 4 Return Fire | swarms, shifters, shooters | 5 **Nemesis**: aimed pairs, then fans of three |
| 2 Frozen Wastes | 6 Blizzard, 7 Ice Armour, 8 Whiteout, 9 Glacier Guard | wind, armour | 10 **The Warden**: rings with a gap aimed at you |
| 3 Toxic Swamp | 11 Spawning Pools, 12 Hive Guard, 13 Brood, 14 Infestation | splitters, escorts | 15 **The Hive**: spirals with one arm per colour |
| 4 Volcano | 16 Overheat, 17 Ashfall, 18 Magma Shells, 19 Eruption | overheating, meteors | 20 **Prism**: walls in three colours, sweeping beams |
| 5 The Void | 21 Lights Out, 22 Phantoms, 23 Event Horizon, 24 Last Stand | darkness | 25 **Chroma**: mirrored spirals, then everything |
| 6 Twin Moons | 26 Bound, 27 Crossed Wires, 28 Mirror Dance, 29 Tangled | linked pairs | 30 **Gemini**: crossfire from two mouths, two colours |

Every mechanic is about the colour switch. The first time a level brings one, a tip says what to do.

- **Swarm**: five small ones in a V, all one colour: stay one character and sweep the line.
- **Shifter**: changes colour every few seconds; it blinks the next colour first.
- **Shooter**: hovers and fires orbs of its own colour (it glows first). Become that colour and the orb is absorbed.
- **Armour**: a shell of one colour around a core of another. Break the shell, then switch.
- **Splitter**: bursts into two small ones of the next colour.
- **Escort**: a generator with two escorts of the other colours; the escorts are shielded until the generator dies.
- **Wind**: gusts push you sideways; arrows show the side first.
- **Overheat**: each character's gun heats up while firing and locks when full. Rotate characters.
- **Meteors**: fall on marked spots in a colour. Dodge, or be that colour and soak them.
- **Darkness**: colours show only near your light or close to the ground.
- **Linked pairs**: two of different colours on a tether. Kill one and it only falls dormant: kill the other one within 1.6 s and both die, with a bonus; too slow and the first one wakes up again.

The bosses follow the same rule as Nemesis: only the nuke hurts them, the nuke is charged by killing their minions with the right character, and orbs of your colour are absorbed. Each has three phases, and every attack shows its colours under the boss before it comes.

- **The Hive** spins out spirals with one arm per colour (a fourth arm from phase 2, two spirals turning both ways in phase 3) and summons swarms and splitters.
- **Prism** drops walls of orbs in three coloured sections, with a gap where two meet: stand under your colour, or switch. From phase 2 it sweeps a beam of one colour across the screen, which you can't dodge, only absorb. It summons armoured minions.
- **Chroma** fires mirrored spirals from two twins, then rings, walls and beams, faster in each phase. It summons shifters, and swarms in phase 3.
- **Gemini** has two mouths: the left one fires first, the right one a moment later in another colour, so you switch from one to the other as they arrive. From phase 2 each mouth fires two orbs, and rings come in between; in phase 3 each fires a fan, with spirals and walls. It summons linked pairs.

After beating a boss you can keep going in **endless** mode: health restored, and waves that keep getting faster until you fall.

![Level select](docs/screenshots/levels.png)

![Prism, the boss of the Volcano](docs/screenshots/prism.png)

![Gemini, the boss of the Twin Moons, with linked pairs](docs/screenshots/gemini.png)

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

On a phone or tablet the controls appear on screen: a stick anywhere on the left half, and three coloured buttons on the right. Holding a button turns you into that character and fires, so one thumb switches and shoots. The menus get bigger for fingers, and a phone held upright is asked to turn sideways.

**Online leaderboards**: at the end of a run, "Submit online" sends your score under three letters, arcade style, to the daily or weekly challenge's board, or to the best-run board of your mode, the endless board when you kept going after a boss, and the board of the level you cleared; you get your place back. Records, then "Online leaderboards", shows the top 10 of each board. The server is a small Cloudflare Worker with a D1 database (`server/leaderboard`): it keeps each name's best score per board, refuses scores too high for the time played and slows down floods. It stores no address: the player is a hash that changes every day. Names from a short list of rude words are refused. The main menu shows today's leader of the daily challenge and your place. The same server counts players per day and device (once a day each, by the same daily hash) and runs played; `/stats?key=…` shows the last 30 days to whoever has the key (a Worker secret).

A link to the game shows a card in chats (`web/og.png` and the page's Open Graph tags). On phones the page asks once to add the game to the home screen: it then runs full screen, and Safari keeps its saves (a site not opened for 7 days loses them otherwise). Saves are Qt's QSettings, kept in the page's localStorage; a browser test checks they survive a reload.

On phones wider than the game, the buttons move into the black bar beside it, so nothing covers the play field. At the end of a run, "Share score" opens the phone's share sheet (WhatsApp, Messages...) with your score and a link; on a computer it copies them.

The browser version can be installed as an app ("Add to Home screen" on a phone, the install button in a desktop browser): it opens full screen, with its own icon, and plays offline once loaded.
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
cp -r web/. build-wasm/                # our page (adaptive resolution), app manifest, icons, service worker
python3 -m http.server -d build-wasm   # then open http://localhost:8000/ (add ?profile for frame timings)
```

Android app (an APK, sideways and full screen, with the same touch controls). It needs Qt 6.8 for Android, the Android SDK and NDK 26, and a clone of [KDAB/android_openssl](https://github.com/KDAB/android_openssl), which supplies the HTTPS support for the leaderboards:

```sh
<qt>/android_arm64_v8a/bin/qt-cmake -S . -B build-android -DCMAKE_BUILD_TYPE=Release -DTHERANGE_ORIGINAL_ART=OFF \
    -DQT_HOST_PATH=<qt>/gcc_64 -DANDROID_SDK_ROOT=<sdk> -DANDROID_NDK_ROOT=<sdk>/ndk/26.1.10909125 \
    -DTHERANGE_ANDROID_OPENSSL=<android_openssl>
cmake --build build-android --target apk   # then zipalign + apksigner with your own key
```

Phone tests on the browser build: Chromium as an Android phone and WebKit (Safari's engine) as an iPhone, played by touch (menus, character buttons, stick, Share, offline). They run on every push before the site is published; screenshots land in `tests/browser/out`.

```sh
tests/browser/run.sh build-wasm        # in Playwright's container (podman)
pip install pytest playwright && python -m playwright install chromium webkit
python -m pytest tests/browser --site=build-wasm   # or directly, where the browsers run
```

Other options:

| Option | What it does |
|---|---|
| `--difficulty easy\|normal\|hard` | start in that mode |
| `--autoplay` | a bot plays (demo) |
| `--mute` | no sound for this run |
| `--boss` | straight to the boss fight of the current world (testing) |
| `--levels` | open the level select |
| `--tutorial` | start with the tutorial |
| `--no-vsync` | the old 16 ms timer instead of following the screen |
| `--touch` | show the touch controls on a desktop |
| `--level 13` | start on that level, 1-30 (testing) |
| `--record <dir> --record-seconds <s>` | save frames at 20 FPS (for the animation above) |
| `--dump-art <dir>` / `--dump-sounds <dir>` | write the art / sound effects and music to files |
| `--shot <file> --shot-at <s>` | save a screenshot after some seconds and exit |

`therange_balance [runs] [skill] [level] [mode]` plays many runs headless with the bot and prints how often it wins and why it loses (level 0: every level, one line each; mode: easy, normal, hard or all). It is how the levels were tuned. Bot (skill 0.85), 40 runs per level, Normal / Hard:

| World | Level 1 | Level 2 | Level 3 | Level 4 | Boss |
|---|---|---|---|---|---|
| 1 The Range | 90% / 62% | 85% / 62% | 90% / 72% | 75% / 47% | Nemesis 52% / 47% |
| 2 Frozen Wastes | 80% / 60% | 80% / 27% | 72% / 55% | 77% / 45% | Warden 40% / 20% |
| 3 Toxic Swamp | 70% / 40% | 70% / 45% | 60% / 35% | 62% / 17% | Hive 60% / 40% |
| 4 Volcano | 77% / 20% | 50% / 10% | 40% / 22% | 47% / 20% | Prism 37% / 10% |
| 5 The Void | 37% / 20% | 25% / 17% | 30% / 17% | 27% / 7% | Chroma 25% / 10% |
| 6 Twin Moons | 62% / 22% | 47% / 15% | 25% / 5% | 32% / 5% | Gemini 22% / 32% |

On Easy the bot clears 90-100% of every level. Results move by about ±8% between changes.
0%).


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
10. ~~25 levels in 5 worlds, level select with stars, ten mechanics, three new bosses (the Hive, Prism, Chroma)~~
11. ~~A sixth world, Twin Moons: linked pairs and a sixth boss, Gemini~~

See [ARCHITECTURE.md](ARCHITECTURE.md) (Romanian) for the design.

## Art

All art in this repository is pixel art drawn in code (`src/art/Placeholders.cpp`), and all sounds and music are synthesised in code (`src/fx/Synth.cpp`). The 2019 version used third-party images, which are not included. If you have local art, put PNGs with the same names in `assets/original/` (ignored by git) and they replace the placeholders.

## License

[MIT](LICENSE). This covers the code and the art drawn in code; it does not cover any local files you put in `assets/original/`.
