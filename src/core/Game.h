#pragma once
#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QGraphicsView>
#include <QTimer>
#include <memory>
#include <optional>
#include "core/Difficulty.h"
#include "core/Input.h"
#include "core/Level.h"
#include "systems/TouchControls.h"
#include "systems/Upgrades.h"
#include <QRandomGenerator>
#include <vector>
#include "core/Gamepad.h"
#include "ui/TouchOverlay.h"
#include <QSet>
#include <QDate>
#include "core/World.h"
#include "systems/BossFight.h"
#include "systems/Combat.h"
#include "systems/Bot.h"
#include "systems/Records.h"
#include "ui/MenuModel.h"
#include "ui/LevelSelect.h"
#include "ui/Inventory.h"
#include "net/OnlineScores.h"
#include "systems/Challenge.h"
#include <optional>
#include "systems/Spawner.h"
#include "systems/Tutorial.h"
#include "systems/Hazards.h"

class Boss;
class Player;
class QGraphicsRectItem;
class QGraphicsEllipseItem;
class Hud;
class Overlay;
class QGraphicsSimpleTextItem;
class QGraphicsPixmapItem;
class Enemy;

// The window and the game loop: one timer drives everything at ~60 FPS,
// instead of one QTimer per object like the original.
class Game : public QGraphicsView
{
    Q_OBJECT
public:
    explicit Game(QWidget *parent = nullptr);
    ~Game() override;

    void start();
    // Desktop: an OpenGL viewport, and one game step per frame the screen
    // shows (vsync) instead of a 16 ms timer that drifts against 60 Hz.
    void useVsync();
    void toggleFullScreen();   // F11, remembered                       // opens the main menu (or the boss with --boss)
    void setDifficulty(Difficulty d);   // remembered between runs
    void setSkipToBoss(bool on) { m_skipToBoss = on; }   // --boss: for testing
    void setTouchMode(bool on);   // --touch: show the touch controls without a touch screen
    void setStartLevel(int level) { m_startLevel = qBound(1, level, kLevelCount); }   // --level
    void setOpenLevels(bool on) { m_openLevels = on; }   // --levels: start on the level select
    void setStartWithTutorial(bool on) { m_forceTutorial = m_tutorialAtStart = on; }   // --tutorial
    // --autoplay: a Bot plays (skill 0..1). Runs with a bot are not recorded.
    void setAutoplay(double skill, quint32 seed);

    // For tools (balance simulation): run without the window's timer.
    void startRunNow(quint32 seed = 0) { m_seed = seed; startRun(); m_seed = 0; }
    void simulate(double dt) { if (m_screen == Screen::Playing) tickPlaying(dt); m_input.endFrame(); }
    bool runOver() const { return m_screen != Screen::Playing && m_screen != Screen::Paused; }
    bool won() const { return m_fight && m_fight->stage() == BossFight::Stage::Won; }
    const Score &score() const { return m_score; }
    double runTime() const { return m_runTime; }
    double bossArrivedAt() const { return m_bossAt; }   // -1 if it never came
    int health() const;
    QString debugLine() const;   // player and enemies, for tracing tools

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    bool viewportEvent(QEvent *event) override;   // touch screens
    void paintEvent(QPaintEvent *event) override;   // timed with THERANGE_PROFILE=1

    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    // Two quick clicks or taps (a second tap within the double-click time,
    // anywhere) come as a double click: each still counts as a press.
    void mouseDoubleClickEvent(QMouseEvent *event) override { mousePressEvent(event); }
    void resizeEvent(QResizeEvent *event) override;
    void drawBackground(QPainter *painter, const QRectF &rect) override;
    void drawForeground(QPainter *painter, const QRectF &rect) override;

private:
    // What is on screen. Only Playing runs the game; the others are menus.
    enum class Screen { Menu, Instructions, Records, Settings, Playing, Paused, Ended, Choosing, Levels,
                        Achievements, Workshop, NameEntry, Leaderboards, Challenges };
    enum Option { OptPlay, OptTutorial, OptMode, OptInstructions, OptRecords, OptExit,
                  OptResume, OptRestart, OptMainMenu, OptBack, OptEndless,
                  OptSettings, OptMusicVolume, OptEffectsVolume, OptKeyFire, OptKeyNuke, OptKeyPrev,
                  OptKeyNext, OptResetKeys, OptNextLevel, OptDaily, OptSymbols, OptSpeed, OptShake,
                  OptUpgrade0, OptUpgrade1, OptUpgrade2, OptLevels, OptAchievements, OptWorkshop, OptShare,
                  OptSubmit, OptLeaderboards, OptBoard, OptLetter0, OptLetter1, OptLetter2, OptSend,
                  OptChallenges, OptWeekly, OptRival, OptVibration, OptFeedback,
                  OptPerk0 = 100,     // OptPerk0 + i: the workshop's perk i
                  OptSkin0 = 120 };   // OptSkin0 + i: the workshop's skin i

    void tick();
    void tickPlaying(double dt);
    void tickMenu();
    void activate(int option);
    void startRun();
    void showMenu();
    void showInstructions();
    void showRecords();
    void showAchievements();
    void showWorkshop(int selected = 0);
    // Achievements, Workshop and the upgrade choice are inventory grids:
    // m_menu holds one option per box (its selection is the cursor).
    bool isInventoryScreen() const
    {
        return m_screen == Screen::Achievements || m_screen == Screen::Workshop || m_screen == Screen::Choosing;
    }
    void tickInventory();
    void inventoryActivate(int index);
    int m_inventoryColumns = 1;
    int perkBonusHealth() const;
    void showSettings();
    QString settingsLabel(int option) const;
    void loadBindings();
    void captureKey(int key);   // while waiting for a key to remap
    void pause();
    void resume();
    void showEnd();
    void startEndless();
    void startLevel(quint32 seed, ShipType ship);
    void startNextLevel();
    void showLevels();
    void tickLevels();
    void playLevel(int level);   // from the level select: a new run on that level
    void clearLevel();           // a wave level's kill target reached
    DifficultySettings levelMode() const;
    QString modeLabel() const;
    void driveBot(double dt);
    void spawnEnemies(double dt);
    // Creates the enemies of one batch of spawns (escorts find their generator).
    void spawnBatch(const std::vector<Spawner::Spawn> &spawns, double speed);
    void runEnemies();          // shooters fire, escorts are shielded, darkness hides colours
    void runHazards(double dt); // wind, overheating, meteors
    void splitEnemies(const CombatEvents &ev);
    void spawnBoss();
    void runBoss();
    void fireNuke();
    void react(const CombatEvents &ev);
    void endRun(bool won);
    void explodePlayer();
    void dropPowerUp(const CombatEvents &ev);
    void collectPowerUps();
    void updateOverlay(double dt);
    void updateIntensity(double dt);
    double m_intensity = 0;   // of the music, 0..1
    void fire();
    void spawnStepDust();
    void updateDebugText(double dt);

    QGraphicsScene m_scene;
    QPixmap m_background;
    World m_world;
    Input m_input;
    QTimer m_timer;
    bool m_vsync = false;
    QElapsedTimer m_clock;
    Player *m_player = nullptr;

    std::unique_ptr<Spawner> m_spawner;
    std::unique_ptr<Combat> m_combat;
    Score m_score;
    Difficulty m_difficulty = Difficulty::Normal;
    std::unique_ptr<Hud> m_hud;
    std::unique_ptr<Overlay> m_overlay;
    Screen m_screen = Screen::Menu;
    MenuModel m_menu;
    double m_runTime = 0;
    double m_bossAt = -1;
    quint32 m_seed = 0;   // 0 = random
    int m_lastMultiplier = 1;
    double m_endedAt = 0;
    ShipType m_lastShip = ShipType::Speeder;
    std::unique_ptr<Bot> m_bot;

    std::unique_ptr<BossFight> m_fight;
    Boss *m_boss = nullptr;
    bool m_skipToBoss = false;
    int m_lastKills = 0;
    double m_endTimer = 0;    // counts down on Victory / Game Over, then restarts
    double m_shake = 0;       // screen shake amplitude, px
    double m_flash = 0;       // white flash, seconds left
    double m_hitStop = 0;     // seconds the action stays frozen after a big hit
    bool m_nukeRequested = false;
    double m_time = 0;
    QGraphicsRectItem *m_flashItem = nullptr;
    QGraphicsRectItem *m_escapeItem = nullptr;
    double m_escapeFlash = 0;

    Tutorial m_tutorial;
    bool m_forceTutorial = false;   // chosen from the menu
    bool m_tutorialAtStart = false;
    int m_killsOffset = 0;        // don't count towards the boss
    double m_hintTime = 0;          // "wrong character" help still shown
    ShipType m_hintShip = ShipType::Speeder;
    double m_wrongPopupCooldown = 0;
    QRandomGenerator m_powerRng;
    int m_lastChain = 0;
    QGraphicsEllipseItem *m_shieldItem = nullptr;
    // Touch screens: on-screen stick and buttons, turned into key presses.
    TouchControls m_touch;
    Gamepad m_pad;
    // THERANGE_PROFILE=1: frame timing printed every 2 s.
    bool m_profile = qEnvironmentVariableIsSet("THERANGE_PROFILE");
    QElapsedTimer m_profileClock;
    double m_profTick = 0, m_profPaint = 0, m_profMaxGap = 0, m_profGapSum = 0;
    int m_profFrames = 0, m_profPaints = 0, m_profLate = 0;
    bool m_padActive = false;      // the last input came from the controller
    TouchOverlay *m_touchItem = nullptr;
    bool m_touchMode = false;      // set by the first touch (or --touch)
    QString m_shareText;           // the end screen's "Share score" message
    // Online leaderboards (systems/Leaderboard, net/OnlineScores).
    OnlineScores *m_online = nullptr;
    struct Submission { QString board; int score = 0; };
    QList<Submission> m_submissions;   // what the end screen can send
    double m_submitSeconds = 0;
    bool m_sent = false;
    QString m_name;                    // three letters, remembered
    QString m_submitBody;
    QList<QString> m_boards;           // the Leaderboards screen steps through these
    int m_boardIndex = 0;
    int m_topRequest = 0;              // answers for an older board are dropped
    QString m_boardBody;
    // The end screen as shown, to come back to it from the name entry.
    QString m_endTitle, m_endBody;
    QList<int> m_endMenuIds;
    QStringList m_endMenuLabels;
    QColor m_endColor;
    void showNameEntry(int selected = 0);
    void sendScores();
    void showEndAgain();
    void showLeaderboards();
    void loadBoard();
    void shareScore();
    // In the browser the fingers come straight from the page (web/index.html
    // queues them), not through Qt: Safari's cancelled touches got lost there.
    bool m_webTouch = false;
    void readWebTouches();
    // Phones wider than 16:9 in touch mode: the view takes in the black bars
    // beside the play field, and the touch buttons move there.
    double m_sideRoom = 0;
    // Browser tests (tests/browser): with ?test in the address the game
    // publishes what is on screen as JSON in globalThis.theRangeState, and
    // obeys globalThis.theRangeCommand ("lose:<points>" ends the run,
    // "upgrade" offers an upgrade now).
    bool m_testHooks = false;
    void runTestHooks();
    QRectF viewRect() const;
    void updateSideRoom();
    void applyTouch();
    void releaseTouch();
    QString pressText(ShipType ship) const;   // "press 1" or "tap the cyan button"
    // Accessibility (Settings).
    int m_speedPercent = 100;     // game speed while playing: 100, 85 or 70
    bool m_shakeOn = true;
    void changeAccessibility(int option, int step);
    bool isStepOption(int option) const;
    void stepOption(int option, int step);
    std::optional<Action> m_waitingKey;   // Settings: the action being remapped
    // Daily challenge: fixed seed of the day, Normal mode, its own best score.
    bool m_daily = false;
    QDate m_dailyDay;
    Difficulty m_dailySavedMode = Difficulty::Normal;
    void startDaily(QDate day = {});   // today's, or a friend's day
    void leaveDaily();
    // Weekly challenge (systems/Challenge): a daily-like run with the week's
    // seed and twist; m_daily is set too (same rules: Normal, no perks).
    bool m_weekly = false;
    QDate m_weekStart;
    void startWeekly();
    void showChallenges();
    // A friend's dare from the link (?beat=&by=&day=), and whether this run answers it.
    std::optional<Challenge::Rival> m_rival;
    bool m_rivalRun = false;
    QString m_shareUrl;   // the end screen's link: with the dare after a daily
    int workshopStars() const;   // level stars and streak bonus stars
    quint32 levelSeed() const;   // the daily seed for the current level
    // Upgrades chosen during the run (1 of 3 at kill milestones).
    Upgrades m_upgrades;
    int m_nextUpgrade = 0;             // index of the next milestone
    std::vector<Upgrade> m_offer;
    QRandomGenerator m_upgradeRng;
    void offerUpgrade();
    void chooseUpgrade(int i);
    void applyUpgrades();
    QString m_lastHurtBy;
    int m_bossPhase = 0;          // to announce phase changes
    double m_phaseBanner = 0;   // what took the last life
    int m_level = 1;
    int m_startLevel = 1;
    bool m_openLevels = false;
    int m_levelStartPoints = 0;     // the score when this level began
    int m_levelStartKills = 0;
    int m_levelStartRicochets = 0;
    // Workshop perks in use this run (bits by Perk); none in the daily or for the bot.
    unsigned m_perks = 0;
    bool perkOn(int perk) const { return m_perks & (1u << perk); }
    std::unique_ptr<LevelSelectView> m_levelView;
    std::unique_ptr<InventoryView> m_inventory;
    LevelGridModel m_grid;
    double m_levelTime = 0;
    bool m_endless = false;         // after a victory: waves until you fall
    double m_endlessTime = 0;

    // Level mechanics that are not enemies (null when the level has none).
    std::unique_ptr<Wind> m_wind;
    std::unique_ptr<Heat> m_heat;
    std::unique_ptr<MeteorRain> m_meteors;
    bool m_dark = false;
    class Darkness *m_darkItem = nullptr;
    class Tethers *m_tethers = nullptr;   // linked pairs (world 6)
    double m_windFx = 0;          // time to the next wind streak / arrow
    double m_shieldPopupAt = 0;   // run time when "SHIELDED" may show again

    QGraphicsSimpleTextItem *m_debug = nullptr;   // F3: FPS and counters
    double m_fpsAccum = 0;
    int m_fpsFrames = 0;
    int m_fps = 0;
};
