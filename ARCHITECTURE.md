# TheRange — arhitectura remake-ului

Versiunea originală (2019) e păstrată în git la tag-ul `original-2019`, iar binarul ei în `../TheRange-original-bin`, pentru comparația de la final.

## Decizii de bază

| Decizie | Alegere | De ce |
|---|---|---|
| Limbaj / framework | C++17, Qt 6 Widgets | Păstrăm codul și stilul tău; Qt 6.12 e deja pe laptop |
| Randare | `QGraphicsView` + `QGraphicsScene` | Le știi deja; ajung pentru un shooter 2D la 60 FPS |
| Build | CMake (în loc de qmake) | qmake e „legacy” în Qt 6; CMake e standardul |
| Rezoluție | Scenă logică fixă 1920×1080, scalată cu `fitInView` | Merge pe orice ecran fără coordonate rescrise |
| Timp | **O singură buclă de joc** la 60 FPS cu `dt` | Înlocuiește zecile de `QTimer` (câte unul pe obiect) |
| Memorie | `World` deține entitățile (`std::unique_ptr`); nimic nu face `delete this` | Elimină crash-urile de tip use-after-free |
| Date de echilibru | Un singur loc (`Balance.h`, apoi JSON) | Schimbi viteze/vieți fără să cauți prin cod |
| Teste | QtTest pe logica pură (reguli, mișcări, spawner) | Logica e separată de grafică, deci testabilă |

## Diagrama

```
                ┌──────────────────────────────────────────┐
                │                 Game                     │
                │  stări: Menu → Playing ⇄ Paused          │
                │         Playing → GameOver | Victory     │
                │  bucla: input → update(dt) → sweep → draw│
                └───────┬───────────────┬──────────────────┘
                        │               │
            ┌───────────▼───┐     ┌─────▼────────────┐
            │    Input      │     │      World       │
            │ taste ținute  │     │ deține entitățile│
            │ (set de taste)│     └──┬────┬────┬─────┘
            └───────────────┘        │    │    │
                     ┌───────────────┘    │    └──────────────┐
              ┌──────▼─────┐       ┌──────▼──────┐     ┌──────▼──────┐
              │   Player   │       │    Enemy    │     │ Projectile  │
              │ ShipType   │       │ EnemyKind   │     │ ShipType    │
              │ cooldown   │       │ hp          │     │ owner       │
              └────────────┘       │ Movement ◄──┼─┐   └─────────────┘
                                   └─────────────┘ │
                       ┌───────────────────────────┴────────────┐
                       │ MovementPattern (interfață)            │
                       │ Straight · ZigZag · SineWave · Dive ·  │
                       │ BossSweep                              │
                       └────────────────────────────────────────┘

  Sisteme (rulează în update):  Spawner · Collision · Score · Fx
  UI (deasupra scenei):         MenuScreen · Hud · EndScreen · Instructions
  Persistență:                  QSettings (highscore, ultimul joc)
```

## Componente

### `core/`
- **Game** — mașina de stări și bucla (`QTimer` la ~16 ms + `QElapsedTimer` pentru `dt`). La fiecare cadru: citește input, apelează `update(dt)` pe sisteme și entități, apoi șterge entitățile marcate `dead`.
- **Input** — ține un set cu tastele apăsate (`keyPress`/`keyRelease`). Rezolvă mișcarea sacadată și bug-ul cu fallthrough din `switch`.
- **Balance** — toate constantele: viteze, vieți, cooldown-uri, mărimi, tabelul de potriviri.

### `entities/`
- **Entity** (bază) — poziție, viteză, hitbox, flag `dead`, `update(dt)`. **Conține** un `QGraphicsPixmapItem` (compoziție), nu moștenește din el și nici din `QObject`.
- **Player** — `ShipType` curent (`Speeder`, `Bomber`, `Destroyer`), schimbare cu tastă, cooldown la tras, vieți, scurtă invincibilitate după lovitură.
- **Enemy** — `EnemyKind` (`Small`, `Medium`, `Big`), `hp`, un `MovementPattern`.
- **Boss** — un `Enemy` cu faze: sweep → trage spre jucător → cheamă inamici mici. Îl rănește doar nuke-ul.
- **Projectile** — glonț sau nuke, ține `ShipType`-ul care l-a tras.

### `movement/` — mișcările diferite ale inamicilor
Interfață `MovementPattern::step(Enemy&, dt, playerPos)`; fiecare inamic primește una la spawn:

| Inamic | Mișcare | Detalii |
|---|---|---|
| Small | **ZigZag** | rapid, schimbă direcția stânga/dreapta des |
| Medium | **SineWave + Dive** | coboară în val; din când în când plonjează spre jucător |
| Big | **Straight** | lent, drept în jos, 3 HP |
| Boss | **BossSweep** | zig-zag-ul tău original, plus fazele de mai sus |

Mișcările noi se adaugă ca o clasă nouă, fără să modifici `Enemy`.

### `systems/`
- **Collision** — regula ta de design într-o singură funcție:

  ```cpp
  bool canDamage(ShipType ship, EnemyKind enemy);
  // Destroyer → Big, Bomber → Medium, Speeder → Small
  ```
  Glonț potrivit → `hp--` (și moare la 0). Glonț nepotrivit → **ricoșează** cu o scânteie și nu face nimic.
- **Spawner** — valuri definite ca date (ce, câți, unde, ce mișcare), dificultate crescătoare, boss **o singură dată** când se atinge pragul.
- **Score** — puncte, kill-uri pe tip, combo pentru navă potrivită schimbată rapid.
- **Fx** — explozii (particule), tremurat de ecran, flash la lovitură, sunete (`QSoundEffect`, necesită `qt6-multimedia`).

### `ui/`
- **MenuScreen** — Play, Instructions, Last game / Highscore, Exit (funcțional).
- **Hud** — scor, vieți, nava curentă și **ce tip de inamic omoară**, viața boss-ului ca bară.
- **EndScreen** — Game Over / Victory cu statistici și Restart.
- Fiecare inamic are un **contur colorat** după nava care îl omoară (aceeași culoare ca nava în HUD), ca să știi pe loc pe ce să schimbi.

## Structura de foldere

```
TheRange/
├── CMakeLists.txt
├── ARCHITECTURE.md
├── assets/            # PNG-urile tale (+ sunete noi), în resources.qrc
├── src/
│   ├── main.cpp
│   ├── core/          # Game, Input, Balance
│   ├── entities/      # Entity, Player, Enemy, Boss, Projectile
│   ├── movement/      # MovementPattern + implementări
│   ├── systems/       # Collision, Spawner, Score, Fx
│   └── ui/            # MenuScreen, Hud, EndScreen
└── tests/             # QtTest: canDamage, mișcări, spawner
```

## Ce se întâmplă cu bugurile din original

| Bug original | Cum dispare |
|---|---|
| Fallthrough la taste (`break` în `if`) | `Input` cu set de taste, fără `switch` |
| Nuke cu două timere | Un singur `update` pe proiectil |
| `delete this` în sloturi | Flag `dead` + ștergere la final de cadru |
| Boss care se dublează | `Spawner` ține minte că boss-ul a apărut |
| LastGameInfo mereu 0 | `Score` + `QSettings` |
| Instrucțiuni inversate | Text generat din aceleași key-binding-uri pe care le folosește jocul |
| 1920×1080 hardcodat | Scenă logică + `fitInVieww` |
| `rand()` neinițializat | `QRandomGenerator` |

## Etape

1. **Schelet** — CMake, structura de foldere, `Game` + `Input` + bucla, jucătorul se mișcă fluid.
2. **Designul tău** — trei nave, `canDamage`, ricoșeu, trei inamici cu mișcări diferite.
3. **Boss** — faze, nuke, bara de viață.
4. **Flux** — meniu, Game Over / Victory, restart, highscore.
5. **Juice** — explozii, sunete, tremurat, contur colorat, echilibrare.
6. **Comparație** — original vs. remake, pus unul lângă altul.
