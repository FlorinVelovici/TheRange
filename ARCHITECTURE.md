# TheRange — arhitectura remake-ului

Versiunea originală (2019) e păstrată în git la tag-ul `original-2019`, pentru comparația de la final. Imaginile din 2019 erau artă de la terți, așa că nu sunt publicate; vezi secțiunea **Artă**.

## Decizii de bază

| Decizie | Alegere | De ce |
|---|---|---|
| Limbaj / framework | C++17, Qt 6 Widgets | Continuă direct versiunea din 2019 |
| Randare | `QGraphicsView` + `QGraphicsScene` | Folosite și în original; ajung pentru un shooter 2D la 60 FPS |
| Build | CMake (în loc de qmake) | qmake e „legacy” în Qt 6; CMake e standardul |
| Rezoluție | Scenă logică fixă 1920×1080, scalată cu `fitInView` | Merge pe orice ecran fără coordonate rescrise |
| Timp | **O singură buclă de joc** la 60 FPS cu `dt` | Înlocuiește zecile de `QTimer` (câte unul pe obiect) |
| Memorie | `World` deține entitățile (`std::unique_ptr`); nimic nu face `delete this` | Elimină crash-urile de tip use-after-free |
| Date de echilibru | Un singur loc (`Balance.h`, apoi JSON) | Schimbi viteze/vieți fără să cauți prin cod |
| Teste | QtTest pe logica pură (reguli, mișcări, spawner); Playwright pe versiunea web | Logica e separată de grafică, deci testabilă; telefoanele se testează automat, nu de mână |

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

  Sisteme (rulează în update):  Spawner · BossFight · Collision · Score · Fx
  UI (în scenă):                 Overlay + MenuModel (meniu, pauză, final) · Hud
  Persistență:                  QSettings (highscore, ultimul joc)
```

## Componente

### `core/`
- **Game** — mașina de stări și bucla (`QTimer` la ~16 ms + `QElapsedTimer` pentru `dt`). La fiecare cadru: citește input, apelează `update(dt)` pe sisteme și entități, apoi șterge entitățile marcate `dead`.
- **Input** — ține un set cu tastele apăsate (`keyPress`/`keyRelease`). Rezolvă mișcarea sacadată și bug-ul cu fallthrough din `switch`.
- **Balance** — toate constantele: viteze, vieți, cooldown-uri, mărimi, tabelul de potriviri.
- **Difficulty** — modurile Easy / Normal / Hard, ca multiplicatori peste `Balance`: viteza inamicilor, ritmul de spawn, vieți, invulnerabilitate, dacă inamicii scăpați costă viață, proporția de inamici mari, multiplicatorul de scor. Modul ales se salvează în `QSettings`.

### `entities/`
- **Entity** (bază) — poziție, viteză, hitbox, flag `dead`, `update(dt)`. **Conține** un `QGraphicsPixmapItem` (compoziție), nu moștenește din el și nici din `QObject`.
- **Player** — `ShipType` curent (`Speeder`, `Bomber`, `Destroyer`), schimbare cu tastă, cooldown la tras, vieți, scurtă invincibilitate după lovitură.
- **Enemy** — `EnemyKind` (`Small`, `Medium`, `Big`), `hp`, un `MovementPattern`.
- **Boss** — entitate separată (nu e `Enemy`), cu viața egală cu numărul de nuke-uri al modului (4 / 6 / 6). Intră de sus, apoi face zig-zag-ul din original, dar lin, și coboară încet: dacă ajunge la linie, pierzi. Nu creează nimic singur: cere minioni și globuri, iar `Game` le adaugă în `World`. Are trei faze, după viață:

  | Faza | Viață | Ce face |
  |---|---|---|
  | 1 | peste 2/3 | zig-zag, cheamă câte doi minioni de aceeași culoare |
  | 2 | 1/3 – 2/3 | în plus, trage globuri spre jucător |
  | 3 | sub 1/3 | mai rapid, minioni amestecați, câte 3 globuri în evantai |

  Înainte de fiecare atac se oprește și strălucește 0,6 s, ca să ai timp să te ferești. După atac mai stă pe loc 0,8 s: atunci e momentul să tragi nuke-ul. Nu cheamă minioni noi cât timp sunt deja 6 pe ecran. Fiecare minion scăpat îl împinge puțin spre linie (2% din drum), în loc să-ți ia o viață.
- **Nuke** — glonț mare și lent, singurul care rănește boss-ul. Trece prin minioni și distruge globurile din drum.
- **EnemyShot** — globul boss-ului; te rănește la atingere.
- **Projectile** — glonț sau nuke, ține `ShipType`-ul care l-a tras.

### `movement/` — mișcările diferite ale inamicilor
Interfață `MovementPattern::step(Enemy&, dt, playerPos)`; fiecare inamic primește una la spawn:

| Inamic | Mișcare | Detalii |
|---|---|---|
| Small | **ZigZag** | rapid, schimbă direcția stânga/dreapta des |
| Medium | **SineWave + Dive** | coboară în val, mai încet lateral decât Bomber-ul; înainte de plonjon se oprește și tremură 0,35 s; un plonjon evitat nu costă viață |
| Big | **Straight** | lent, drept în jos, 3 HP |
| Boss | **BossSweep** | zig-zag-ul din original, plus fazele de mai sus |

Mișcările noi se adaugă ca o clasă nouă, fără să modifici `Enemy`.

### `systems/`
- **Collision** — regula de design într-o singură funcție:

  ```cpp
  bool canDamage(ShipType ship, EnemyKind enemy);
  // Destroyer → Big, Bomber → Medium, Speeder → Small
  ```
  Glonț potrivit → `hp--` (și moare la 0). Glonț nepotrivit → **ricoșează** cu o scânteie și nu face nimic.
- **BossFight** — fluxul în jurul boss-ului, ca logică pură: valuri → avertisment „BOSS INCOMING” (2 s, fără valuri noi) → luptă → victorie sau înfrângere. Boss-ul apare **o singură dată**. După victorie poți continua în **endless**: viața se reface, valurile revin, iar spawn-ul și viteza inamicilor cresc timp de 150 s, până pierzi. Tot aici se încarcă nuke-ul: începi lupta cu unul, apoi fiecare 2 / 4 / 3 minioni omorâți cu personajul potrivit (Easy / Normal / Hard) dau încă unul (maxim 2 păstrate).
- **Spawner** — valuri definite ca date (ce, câți, unde, ce mișcare), dificultate crescătoare, boss **o singură dată** când se atinge pragul.
- **Score** — puncte, kill-uri, ricoșeuri, inamici scăpați și, pentru echilibrare, ce anume te-a lovit.
- **Combo** — kill-uri rapide (sub 3 s între ele) cu personajul potrivit cresc multiplicatorul: x2 după 4, până la x4. Un ricoșeu sau o lovitură îl rup, deci combo-ul răsplătește exact ideea jocului: schimbat repede și corect.
- **Tutorial** — la primul joc (sau din meniu): câte un singur tip de inamic, cu personajul care îl omoară, până faci 2 kill-uri (sau trec 30 s), apoi „Now they come mixed”. Cât ține, inamicii scăpați nu costă viață, iar kill-urile nu se numără pentru boss. Se ține minte în `QSettings` („tutorialDone”).
- **Ajutor la ricoșeu** — un glonț ricoșat spune cine l-ar fi omorât: deasupra inamicului apare „BOMBER [2]”, iar deasupra cardului personajului apare „Wrong character! Use the BOMBER: press 2”, până schimbi.
- **Semnalele boss-ului** — culorile atacului se aleg la începutul încărcării (`Boss::upcomingColors`) și apar ca puncte colorate sub gura lui. Ai deci 0,6 s să devii personajul potrivit ca să absorbi. Schimbarea de fază vine cu banner („PHASE 2: it attacks now”, „PHASE 3: rage”), sunet, inel și tremurat.
- **Upgrades** (`systems/Upgrades`) — la 15, 37, 67, 105... kill-uri jocul se oprește și alegi 1 din 3 (tastele 1/2/3, Enter, atingere, gamepad). Sunt 8 upgrade-uri, fiecare cu un maxim: foc +25%, viteză +12%, +1 viață, combo cu +1,5 s, lanțuri +50%, ricoșeul nu mai rupe combo-ul, absorbție dublă, gloanțe care străpung. Rămân până la sfârșitul rundei, inclusiv pe nivelul 2. Botul ia mereu prima variantă, ca echilibrarea să rămână reproductibilă.
- **ColorChain** (tot din Ikaruga) — 3 kill-uri la rând de aceeași culoare fac un lanț: +100, apoi 200, 400... până la 3200. O culoare diferită în mijlocul celor trei rupe seria. Combo-ul răsplătește viteza, lanțul răsplătește planificarea. Indicatorul e lângă cartonașul personajului.
- **Absorbție** (ideea din Ikaruga) — globurile boss-ului au culoarea unui personaj. Unul de culoarea ta e absorbit: nu te lovește, dă 5 puncte, iar 5 absorbții încarcă nuke-ul cât un kill. Nemesis trage în faza 2 două globuri de culori diferite și în faza 3 un evantai cu toate trei. Warden-ul trage un inel cu trei arce colorate. Boss-urile atacă mai des decât înainte, ca să compenseze.
- **Cadre sincronizate cu ecranul** — pe desktop, viewport-ul e un `QOpenGLWidget` cu vsync. Jocul face un pas după fiecare cadru afișat (`frameSwapped`), nu la un timer de 16 ms. Timer-ul dădea 62,5 cadre pe secundă pe un ecran de 60 Hz, deci un cadru dublat cam la fiecare 25 (sacadare). Desenarea a scăzut de la ~6,7 ms la ~2 ms. Vederea se mai mută doar când ecranul tremură, ca să nu invalideze fundalul din cache la fiecare cadru. F11 comută fullscreen/fereastră și ține minte alegerea. `THERANGE_PROFILE=1` afișează timpii.
- **Viteza în browser** — în WebAssembly, Qt desenează pe procesor, fără optimizările native, iar costul crește cu pixelii. Un cadru complet dura ~60 ms la 1920×1080. Ce am făcut: (1) `SmartViewportUpdate` redesenează doar zonele schimbate; (2) pagina proprie `web/index.html` raportează un `devicePixelRatio` ales de ea, deci jocul desenează la o lățime fixă, iar browserul mărește imaginea pe placa video; (3) **rezoluție adaptivă**: pornește la 1920; dacă media cadrelor (ale browserului sau ale jocului, numărate în `theRangeTicks`, oricare e mai lentă) trece de 20 ms în două ferestre de 2 s la rând, coboară o treaptă (1600, 1280, 1024, 800), iar dacă e rapidă 10 s, urcă la loc, dar nu peste o treaptă găsită lentă. Treapta se păstrează în localStorage. `?res=1280` fixează lățimea, `?profile` afișează timpii în consolă. Am încercat și WebGL (QOpenGLWidget): pe un Intel UHD integrat a fost mai lent decât desenarea pe procesor, deci browserul nu-l folosește. (4) Ce costa mult, găsit cu profilerul din Chrome: textele cu contur (fiecare e un path desenat din nou la fiecare cadru; cache-ul Qt nu ținea când vederea e scalată) — acum `ui/OutlinedText` le desenează o dată într-un pixmap la scara ecranului; lumina din nivelurile întunecate, desenată scalat — acum e pregătită o dată la scara ecranului și copiată în pixeli reali; HUD-ul și meniurile setau textele la fiecare cadru, chiar fără schimbări; flash-ul pe tot ecranul se stinge în câțiva pași, iar tremuratul ecranului (care redesenează tot) e oprit implicit în browser, dar se poate porni din Settings.
- **Sunet în browser** — Qt Multimedia nu e folosit în varianta web. `fx/Sound.cpp` are acolo un backend propriu pe Web Audio (`EM_JS`): mostrele din Synth devin direct AudioBuffer-e, fără fișiere. Browserul pornește sunetul abia după primul click, atingere sau tastă, așa că contextul audio e reluat atunci.
- **Muzică adaptivă** — `Synth::music` face tema fiecărei lumi, iar `Synth::musicLayer` stratul ei de tobe și bas, exact la fel de lung. Cele două pornesc împreună (în browser, pe același eșantion din Web Audio), iar volumul stratului urmează `Game::updateIntensity`: inamicii de pe ecran, viața pierdută, boss-ul și faza lui, endless. Urcă repede și coboară încet. Buclele se generează abia când sunt cântate prima dată.
- **Provocarea zilei** — seed-ul e un hash FNV-1a al datei UTC (`dailySeed`), deci toți jucătorii primesc aceleași valuri în aceeași zi. Modul e mereu Normal, iar modul tău ales nu se schimbă. Fiecare zi are un record separat (`daily/yyyyMMdd`). Nivelul 2 are tot un seed derivat din zi.
- **Accesibilitate** (Settings) — simboluri pentru daltoniști: un triunghi, pătrat sau cerc alb pe tot ce ține de o culoare (personaj, inamicii lui, globurile pe care le absoarbe). Sunt pictate în `Art::get`, iar cheile de cache primesc `Art::cacheTag()`. Viteza jocului poate fi 100/85/70%: doar `dt`-ul din timpul jocului e scalat, nu și botul. Tremuratul ecranului se poate opri.
- **TouchControls** (`systems/TouchControls`, desenat de `ui/TouchOverlay`) — pe telefon: joystick plutitor în jumătatea stângă și trei butoane colorate în dreapta. Ții apăsat un buton și devii personajul acela și tragi. Mai sunt un buton de nuke și unul de pauză. Atingerile devin apăsări de taste (`Game::applyTouch`), deci restul jocului nu știe de touch. Butoanele au zone de atingere mai mari decât desenul; unde se suprapun, câștigă cel mai apropiat. Degetul poate aluneca de pe un personaj pe altul, iar o atingere mai scurtă decât un cadru tot contează o dată (`TouchControls::take`). În browser, în timpul jocului, degetele vin direct din pagină (`web/index.html` le pune într-o coadă, `Game::readWebTouches` o golește în fiecare cadru), nu prin Qt: în Qt 6.8.3, atingerile anulate de Safari se pierdeau. Pagina blochează și zoom-ul, lupa și tragerea la apăsare lungă. Pe telefoanele mai late decât 16:9, vederea cuprinde și benzile negre de lângă teren (`Game::updateSideRoom`), iar butoanele trec într-o coloană în banda din dreapta (`TouchControls::setSideRoom`). Le desenează `Game::drawForeground`, peste benzile negre, deci nu mai acoperă jocul.
- **Teste pe telefon** (`tests/browser`) — Playwright pornește versiunea web în Chromium (Android) și WebKit (motorul Safari, iPhone) și o joacă prin atingere: meniu, butoanele de personaj (și atingeri scurte), glisare, joystick, Share, pornire fără internet, mesajul de întoarcere a telefonului. Cu `?test` în adresă, jocul publică ce e pe ecran în `globalThis.theRangeState` (`Game::runTestHooks`), deci testele citesc poziții, nu pixeli. Rulează pe GitHub înainte de publicare: o versiune care pică nu ajunge online.
- **Clasamente online** (`systems/Leaderboard`, `net/OnlineScores`, `server/leaderboard`) — un Cloudflare Worker cu o bază D1. Clasamentele sunt `daily:<zi>`, `week:<luni>`, `run:<mod>`, `endless:<mod>` și `level:<n>:<mod>`, cu cel mai bun scor al fiecărui nume de 3 litere. Serverul refuză scorurile prea mari pentru timpul jucat (cam 1500 de puncte pe secundă plus o rezervă) și mai mult de 6 trimiteri pe minut de la același jucător. Jucătorul e un hash al adresei care se schimbă zilnic, deci adresa nu se păstrează. În joc: „Submit online” la final (literele se aleg ca opțiuni stânga/dreapta) și „Online leaderboards” în Records. Cererile merg prin `QNetworkAccessManager` și pe calculator, și în browser. Adresa serverului e `kServer`; pentru teste se schimbă cu `THERANGE_API` sau `?api=`. Testele din browser joacă ele rolul serverului. Jocul folosește serverul real doar când e pornit normal: `main.cpp` apelează `OnlineScores::goLive()`, iar testele (`?test`), unelte ca `therange_balance` și ctest rămân offline. Serverul refuză nume dintr-o listă scurtă de cuvinte urâte, aceeași ca în `Leaderboard::allowedName`. Meniul arată liderul zilei și locul tău (`name=` la GET). `POST /hit` numără jucătorii pe zi și pe dispozitiv (o dată pe zi fiecare, prin același hash) și jocurile pornite; `/stats?key=` le arată, cu cheia ținută ca secret al Worker-ului.
- **Provocări** (`systems/Challenge`) — ecranul Challenges are provocarea zilei și pe cea a săptămânii. Cea săptămânală e o provocare zilnică (`m_daily` e setat și aici, cu aceleași reguli: Normal, fără perk-uri), cu sămânța săptămânii și o „răsucire” care se schimbă luni (`applyTwist` în `levelMode()` și la întuneric). Seria de zile (`streak/*` în QSettings) crește la orice joc terminat într-o zi nouă; la fiecare 7 zile la rând dă o stea bonus, adunată la stelele din Workshop (`workshopStars()`). Provocarea către un prieten vine din link (`?beat=&by=&day=`, verificat de `parseRival`), pornește provocarea zilei din acea zi, iar la final spune cine a câștigat. „Share score” după o provocare zilnică trimite un link cu aceeași provocare. Ziua prietenului poate fi veche: atunci scorul nu se trimite online, pentru că serverul primește doar ziua de azi și de ieri.
- **Vibrații** (`fx/Haptics`) — `navigator.vibrate` pe Android: la lovituri, la moarte și la boss. Se pot opri din Settings; opțiunea apare doar unde există vibrații. Safari pe iPhone nu le permite. Pe telefon, Settings nu mai arată tastele.
- **Skin-uri** (`art/Skins`) — Gold, Frost și Obsidian recolorează doar pixelii gri ai personajelor (saturație mică, dar nu conturul aproape negru). Culoarea de echipă rămâne, deci jocul se citește la fel. `Art::get` le aplică pe `speeder`, `bomber`, `destroyer` și cadrele lor, iar skin-ul intră în `cacheTag()`. Se deschid cu stele (aceleași ca perk-urile, inclusiv cele bonus din serie) pe al doilea rând din Workshop.
- **Erori și feedback** (`web/index.html`, `server/leaderboard`) — pagina prinde `error` și `unhandledrejection`, plus eșecul pornirii, și trimite primele 5 mesaje diferite dintr-o vizită la `POST /error`, ca text simplu (fără cerere preliminară CORS). „Send feedback” din Settings deschide un formular HTML peste joc, ca să meargă tastatura telefonului; tastele din formular nu ajung la joc. Serverul adună erorile identice într-un rând cu un contor. Limitele zilnice (10 erori, 5 mesaje pe jucător) sunt în tabela `quota`. `/errors` și `/feedback` se citesc cu aceeași cheie ca `/stats`.
- **Share** (`systems/Share`) — „Share score” la final: un text cu ce a făcut runda (nivel, stele, endless sau provocarea zilei) și linkul. În browser deschide meniul de partajare al telefonului (`navigator.share`) sau copiază textul; pe calculator, îl copiază în clipboard. În meniuri, Qt transformă atingerea în click. Apare la prima atingere sau cu `--touch`; în browser apare de la început pe ecranele unde degetul e indicatorul principal (`pointer: coarse`). Textele („press 1”) devin „tap the cyan button”, iar meniurile au opțiuni mai mari (`Overlay::setLarge`), fără cardurile cu personaje deasupra.
- **PWA** (`web/manifest.webmanifest`, `web/sw.js`, iconițe din sprite-ul lui Chroma) — varianta web se poate instala ca aplicație: pornește pe tot ecranul și merge offline. Service worker-ul ia întâi de pe rețea (o versiune nouă apare imediat) și folosește copia salvată doar când rețeaua lipsește.
- **PowerUps** — la fiecare 15 kill-uri dintr-un combo neîntrerupt cade un power-up din ultimul inamic: scut (ia următoarea lovitură, nu și inamicii scăpați), foc rapid 8 s, +1 viață (doar dacă lipsește ceva), +1 nuke (doar în lupta cu boss-ul). Cad încet; le iei atingându-le.
- **Niveluri** (`core/Level.h`) — nivelul 1, „The Range”, cu Nemesis; nivelul 2, „Frozen Wastes”: fundal înghețat cu auroră, inamici cu 15% mai rapizi, spawn mai des și **The Warden**, care trage inele de 14 globuri cu o deschidere spre tine (te ferești intrând în ea) și amestecă minionii din faza 2. Scorul trece dintr-un nivel în altul, viața se reface.
- **Setări** — volum 0–10 pentru muzică și efecte; Fire, Nuke, personajul anterior/următor se pot remapa (`Input::rebind`): o tastă luată de altă acțiune remapabilă face schimb, una fixă (mișcare, 1/2/3, M) e refuzată. Totul se salvează în `QSettings`, iar orice text care numește o tastă o ia din binding-uri.
- **Bot** — un jucător simplu: vede ce vede un om (poziții, viteze) și apasă aceleași taste. Alege ținta cea mai aproape de jos, schimbă personajul, se ferește alegând poziția cea mai sigură din apropiere și ține nuke-ul pentru boss. Folosit pentru `--autoplay` și pentru `therange_balance`.

### `fx/` — „juice”
- **Particle** — puncte luminoase pentru explozii și **unde de șoc** (inele desenate la mărimea finală, ca linia să rămână subțire).
- **FloatingText** — „+25 x2” care urcă din locul unde a murit inamicul.
- **Synth** — toate cele 19 sunete și cele două bucle de muzică (meniu și valuri în La minor, boss în Re minor), generate din oscilatoare și zgomot, fără fișiere de la terți; logică pură, testată. Bucla se închide perfect: ce sună după ultima măsură se adună la început. `--dump-sounds <dir>` le scrie ca `.wav`.
- **Sound** — le cântă cu `QSoundEffect` (câte 4 instanțe, ca să se poată suprapune). Merge doar dacă Qt Multimedia există la build (`THERANGE_SOUND`); altfel jocul e identic, dar mut. `M` pornește sau oprește sunetul; `--mute` îl oprește doar pentru o rulare.
- În `Game`: tremurat de ecran, flash, **hit-stop** (câteva cadre de pauză la lovituri mari), flash la țeavă la fiecare foc, contur colorat pe fiecare inamic (`Art::outlined`).

### `ui/`
- **Ecrane** — `Game` are o stare `Screen`: Menu, Instructions, Records, Playing, Paused, Ended. Doar Playing rulează jocul; celelalte sunt meniuri desenate de **Overlay**, în scenă, ca să se scaleze cu jocul și să meargă la fel în browser.
- **Progres între runde** — `systems/Progress`: trofeele (`AchievementLog`, verificate din `LevelOutcome` la finalul fiecărui nivel, doar în rundele adevărate, nu cu botul) și perk-urile din Workshop (`Perks`), deschise de numărul total de stele și pornite implicit. Perk-urile nu se folosesc în daily challenge și nici de bot, deci tabelele de balans rămân cele ale jocului simplu.
- **Inventar** (`ui/Inventory`) — Achievements, Workshop și alegerea upgrade-ului sunt grile de casete cu iconițe, ca un inventar. `m_menu` ține câte o opțiune pe casetă, iar selecția ei e cursorul (`inventoryMove`: săgețile, fără să treacă peste margini). Iconițele (`art/Icons`) sunt pixel art desenat în cod, pe o grilă de 24×24, cu ajutoarele din `art/PixelArt.h`, aceleași ca la sprite-uri: medalie aurie pentru trofee (la boss-uri, cu sprite-ul boss-ului), hexagon cyan pentru perk-uri, carte pentru upgrade-uri. Power-up-urile din joc folosesc aceleași simboluri pe geme. Ce n-ai câștigat încă e gri și are un lacăt.
- **MenuModel** — lista de opțiuni și selecția, ca logică pură (testată). Se navighează cu `W`/`S` sau săgeți, `Enter`/`Space` alege, `Esc` înapoi; merge și cu mouse-ul.
- **Meniul principal** — Play, Mode (`A`/`D`, săgeți sau `1`/`2`/`3`), Instructions, Records, Exit, plus legenda „personaj → inamicul pe care îl omoară”.
- **Instructions** — textul e generat din aceleași key-binding-uri pe care le folosește jocul.
- **Pauză** — `Esc` sau `P`, și automat când fereastra pierde focusul: Resume, Restart, Main menu.
- **Hud** — scor, vieți, nava curentă și **ce tip de inamic omoară**, viața boss-ului ca bară pe segmente (unul pe nuke), cu o bară subțire pentru cât a coborât, contorul de nuke și bannerele („BOSS INCOMING”, „VICTORY”, „GAME OVER”).
- **Ecranul de final** — Game Over / Victory cu scor, highscore-ul modului („NEW HIGH SCORE!”), kill-uri, ricoșeuri, inamici scăpați și timp; Play again sau Main menu.
- **Records** (`systems/`) — highscore pe fiecare mod și ultimul joc, salvate cu `QSettings`. Rundele cu `--boss` nu intră în recorduri.
- Fiecare inamic are un **contur colorat** după nava care îl omoară (aceeași culoare ca nava în HUD), ca jucătorul să știe pe loc pe ce navă să schimbe.

## Structura de foldere

```
TheRange/
├── CMakeLists.txt
├── ARCHITECTURE.md
├── assets/original/   # opțional, local: arta din 2019 (ignorat de git)
├── src/
│   ├── main.cpp
│   ├── art/           # Art (alege imaginea), Placeholders (artă desenată în cod)
│   ├── core/          # Game, Input, Balance
│   ├── entities/      # Entity, Player, Enemy, Boss, Nuke, EnemyShot, Projectile
│   ├── movement/      # MovementPattern + implementări
│   ├── fx/            # Particle, FloatingText, Synth, Sound, Dust, ProceduralAnim
│   ├── systems/       # Rules, Combat, Combo, Spawner, BossFight, Records, Bot, Tutorial
│   └── ui/            # Hud, Overlay, MenuModel
├── tools/balance.cpp  # therange_balance: simulare fără fereastră, cu botul
├── docs/screenshots/  # capturi cu arta desenată în cod
├── .github/workflows/ # CI (build + teste) și Pages (WebAssembly)
└── tests/             # QtTest: reguli, mișcări, spawner, combat, boss, meniu, juice, extras
    └── browser/       # Playwright: jocul web pe un Android (Chromium) și un iPhone (WebKit), jucat prin atingere
```

## Artă

Toate imaginile trec prin `Art::get("nume")`:

- dacă la build există `assets/original/<nume>.png`, se folosește aceea (arta din 2019, păstrată doar local);
- altfel se folosește arta noastră, **pixel-art desenat în cod** (`src/art/Placeholders.cpp`): fiecare sprite se pictează pe o grilă mică (64×64 pentru personaje, 32×32 pentru inamici, 96×96 pentru boss), fără antialiasing, primește automat un contur de un pixel și se mărește cu muchii tari. Fundalul e desenat neted, micșorat la un sfert, cu culorile în trepte și stele de un pixel, apoi mărit la loc.
- Personajele au 4 cadre de mers („speeder@0” … „speeder@3”), alese de `ProceduralAnim` după pas; cu arta din 2019, care nu are cadre, rămâne animația procedurală.

Culorile codifică regula de joc: **Speeder = cyan**, **Bomber = magenta**, **Destroyer = portocaliu**, iar fiecare inamic poartă culoarea navei care îl poate distruge. `TheRange --dump-art <folder>` exportă placeholder-ele ca PNG.

## Ce se întâmplă cu bugurile din original

| Bug original | Cum dispare |
|---|---|
| Fallthrough la taste (`break` în `if`) | `Input` cu set de taste, fără `switch` |
| Nuke cu două timere | Un singur `update` pe proiectil |
| `delete this` în sloturi | Flag `dead` + ștergere la final de cadru |
| Boss care se dublează | `BossFight` trece o singură dată din valuri în luptă |
| Nuke nelimitat, fără cooldown | Nuke-uri încărcate din kill-uri, maxim 2 păstrate |
| Nuke-ul omora și inamicii normali | Nuke-ul trece prin minioni; contează doar pe boss |
| LastGameInfo mereu 0 | `Records` + `QSettings` |
| Instrucțiuni inversate | Text generat din aceleași key-binding-uri pe care le folosește jocul |
| 1920×1080 hardcodat | Scenă logică + `fitInView` |
| `rand()` neinițializat | `QRandomGenerator` |

## Etape

1. **Schelet** — CMake, structura de foldere, `Game` + `Input` + bucla, jucătorul se mișcă fluid.
2. **Designul original** — trei nave, `canDamage`, ricoșeu, trei inamici cu mișcări diferite.
3. **Boss** — faze, nuke, bara de viață.
4. **Flux** — meniu, Game Over / Victory, restart, highscore.
5. **Juice** — explozii, sunete, tremurat, contur colorat, echilibrare.
6. **Comparație** — original vs. remake, pus unul lângă altul (`COMPARISON.md`).
7. **Browser** — Qt for WebAssembly, publicat pe GitHub Pages.
8. **După playtest** — totul pixel-art, cadre de mers, tutorial, ajutor la personajul greșit, muzică, endless, controale noi (Space / Q / E / Shift).
9. **Conținut și finisaje** — power-up-uri, setări, nivelul 2 cu Warden, flash alb la lovitură, inel la schimbarea personajului, explozia jucătorului, GIF în README.
10. **Niveluri** — 25 de niveluri în 5 lumi, grila de alegere cu stele, zece mecanici, trei bossi noi (Hive, Prism, Chroma), fundaluri pentru lumile 3-5.

## Niveluri, mecanici și bossi

Jocul are 30 de niveluri în 6 lumi. Tabelul lor stă în `core/Level.cpp` (`levelInfo(n)`): pentru fiecare nivel, lumea, numele, fundalul, mecanicile (un `unsigned` cu flag-uri `Mechanic`), mecanica pe care o introduce, ținta de kill-uri și multiplicatorii de viteză și ritm. Nivelurile 1-4 dintr-o lume se termină la ținta de kill-uri (`BossFight` primește `bossAfterKills = INT_MAX`, iar `Game::clearLevel()` încheie runda cu victorie); nivelul 5 e bossul lumii (`bossVariant` 1-6). Dificultatea crește încet cu numărul nivelului (`speedAt`, `paceAt`), peste modul Easy/Normal/Hard; restul se reglează pe nivel, cu botul.

Progresul e în `systems/Records` (`LevelProgress`, în QSettings: `levels/unlocked`, `levels/<n>/best`, `levels/<n>/stars`). Stelele vin din `starsFor(health, max)`: 1 = terminat, 2 = cel puțin jumătate din viață, 3 = fără nicio viață pierdută. Grila de alegere e `ui/LevelSelect`: `LevelGridModel` e logică pură (selecție, mutare cu limite, ce se poate juca), `LevelSelectView` doar desenează.

**Culoarea e separată de tip.** Înainte, tipul inamicului (mic/mediu/mare) hotăra și culoarea. Acum `Enemy::color()` e culoarea care îl poate răni, iar `Trait` îi dă comportamentul. Inamicii mecanicilor au sprite-uri gri (`Placeholders.cpp`), colorate la rulare cu `Art::tinted`; ochii și lentilele rămân cum au fost desenate. Simbolurile pentru daltoniști (`symbolGroup`) merg și pe ei.

| Mecanică | Unde e logica | Regula |
|---|---|---|
| Swarm | `Spawner::special` | cinci mici în V, aceeași culoare |
| Shifter | `Enemy` | își schimbă culoarea; clipește întâi în următoarea |
| Shooter | `Enemy`, `MovementPattern::Hover` | stă sus și trage orb-uri de culoarea lui (strălucește întâi); orb-ul de culoarea ta e absorbit |
| Armour | `Enemy::damage` | carapace de o culoare, miez de alta; după ce se sparge carapacea, inamicul ia culoarea miezului |
| Splitter | `Combat` (`ev.splits`) | se sparge în doi mici de culoarea următoare |
| Escort | `Spawner`, `Game::runEnemies` | un generator și doi însoțitori de celelalte culori, scutiți cât trăiește generatorul |
| Wind | `systems/Hazards` (`Wind`) | Calm → Warning (săgeți) → Gust; împinge jucătorul lateral |
| Overheat | `Hazards` (`Heat`) | fiecare armă se încinge când trage și se blochează la plin; se răcește când tragi cu alt personaj |
| Meteors | `Hazards` (`MeteorRain`) | cad pe locuri marcate, colorați; uneori doi de culori diferite |
| Darkness | `Hazards` (`inLight`) | culorile se văd doar lângă lumina jucătorului sau aproape de sol |
| Linked pairs | `Spawner`, `Combat`, `Enemy::fallDormant`, `fx/Tethers` | doi de culori diferite pe un fir; primul ucis doar „adoarme” (gloanțele trec prin el), iar dacă îl omori pe celălalt în `kTwinWindow` (1,6 s) mor amândoi, cu bonus; altfel primul se trezește |

Toate sunt logică pură, testate în `tests/test_mechanics.cpp`. Spawner-ul nu consumă numere aleatoare în plus pe nivelurile fără mecanici, deci provocarea zilnică și seed-urile vechi dau aceleași valuri.

**Bossii.** O singură clasă, `Boss`, cu șase variante. Tiparele de gloanțe sunt geometrie pură în `systems/BossPatterns` (pereche țintită, evantai, inel cu gol, pas de spirală, zid în trei secțiuni colorate, rază care mătură, oglindire), testate în `tests/test_boss.cpp`. Culoarea orb-ului i dintr-un atac e `colorAt(volley + i)`, așa că rândul de culori arătat sub boss în timpul pregătirii (`upcomingColors`) e exact ce vine; la zid, culorile sunt secțiunile, de la stânga la dreapta. Spiralele și razele ies în timp („stream”): bossul încetinește, dar nu se oprește, ca să nu fie o țintă ușoară.

| Boss | Lumea | Faza 1 | Faza 2 | Faza 3 | Minioni |
|---|---|---|---|---|---|
| Nemesis | 1 | doar minioni | perechi țintite | evantai de trei | perechi, apoi amestecați |
| The Warden | 2 | doar minioni | inele cu gol spre tine | inele mai dese și un orb țintit | amestecați din faza 2 |
| The Hive | 3 | spirală, un braț pe culoare | spirală cu patru brațe | spirală dublă, în sensuri opuse | roiuri, apoi splitteri |
| Prism | 4 | ziduri în trei culori | ziduri și o rază | raze și ziduri, mai des | perechi, apoi blindați |
| Chroma | 5 | spirale oglindite din doi gemeni | inele, ziduri, gemeni | totul, mai repede | shifteri, apoi roiuri |
| Gemini | 6 | foc încrucișat: gura stângă, apoi cea dreaptă, în altă culoare | câte două orb-uri pe gură, inele | evantaie din ambele guri, spirale, ziduri | perechi legate |

Bossii noi iau mai multe nuke-uri (`Balance::bossExtraNukes`): Hive +1, Chroma +4. Sprite-urile lor (`hive`, `prism`, `chroma`) și fundalurile lumilor 3-5 (mlaștină, vulcan, Vid) sunt desenate în cod, prin același `Scenery` ca primele două.

**Botul** vede culori, nu tipuri: `Bot::Seen` are culoarea fiecărui lucru (-1 dacă e în întuneric), dacă e scutit și care arme sunt supraîncălzite. Ocolește țintele scutite și armele fierbinți, merge sub inamicii pe care nu-i vede, iar când un orb de altă culoare nu mai poate fi evitat (zid, rază, inel), devine culoarea lui și îl absoarbe.

## Echilibrare

Numerele din `Balance.h` și `Difficulty.h` au fost reglate cu `therange_balance`: botul joacă zeci de runde pe fiecare mod, fără fereastră și cu seed fix, iar tool-ul raportează cât de des câștigă, când ajunge la boss, cât durează lupta, câți inamici scapă și ce l-a lovit. Ținta: un jucător decent câștigă aproape mereu pe Easy, cam o dată din trei pe Normal și rar pe Hard.

Cu nivelurile, ținta s-a mutat pe fiecare nivel (botul la 0.85, 40 de runde, Normal / Hard): pe Normal 70-95% la început, 40-70% la mijloc, 30-60% la bossii lumilor, 15-40% în ultima lume, în general descrescător; pe Hard de la ~60% la ~10%, mereu sub Normal.

| Lumea | 1 | 2 | 3 | 4 | Boss |
|---|---|---|---|---|---|
| 1 The Range | 90% / 62% | 85% / 62% | 90% / 72% | 75% / 47% | 52% / 47% |
| 2 Frozen Wastes | 80% / 60% | 80% / 27% | 72% / 55% | 77% / 45% | 40% / 20% |
| 3 Toxic Swamp | 70% / 40% | 70% / 45% | 60% / 35% | 62% / 17% | 60% / 40% |
| 4 Volcano | 77% / 20% | 50% / 10% | 40% / 22% | 47% / 20% | 37% / 10% |
| 5 The Void | 37% / 20% | 25% / 17% | 30% / 17% | 27% / 7% | 25% / 10% |

Rezultatele au un zgomot de cam ±8%. Pe Easy botul trece 90-100% din fiecare nivel. Hard a trebuit reglat separat: nivelurile cer acum 28-42 de kill-uri (vechiul prag al bossului pe Hard era 16), iar cu inamicii mult mai rapizi decât pe Normal botul pierdea aproape tot (0-10%). Acum Hard are inamici cu ~7% mai rapizi și spawn cu ~4% mai des decât Normal, 5 vieți în loc de 6, invulnerabilitate mai scurtă, iar bossul cere 7 nuke-uri în loc de 6 (ca bossii să rămână mai grei decât pe Normal, deși nuke-ul se încarcă la 3 kill-uri).

Simularea e reproductibilă: aceleași seed-uri dau exact aceleași cifre. (Un timp nu a fost: botul își ținea minte ținta după adresa din memorie a inamicului, iar un inamic nou putea primi aceeași adresă. Acum fiecare inamic are un număr de serie.) Botul nu e un om: e rapid, dar planifică prost. Cifrele sunt bune ca să compari modurile între ele și să vezi efectul unei schimbări; un playtest real rămâne ultimul cuvânt.

## Browser

`.github/workflows/pages.yml` construiește jocul cu Qt for WebAssembly 6.8 (single-thread, Emscripten 3.1.56, fără sunet) și îl publică pe GitHub Pages. În browser nu se construiesc testele și tool-ul, iar „Exit” lipsește din meniu. Build-ul a fost verificat local: jocul pornește și se joacă în Chrome. `qt-cmake` se rulează prin `bash`, fiindcă după instalare poate să nu fie executabil.
