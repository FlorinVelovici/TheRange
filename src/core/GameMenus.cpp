#include "core/Game.h"
#ifdef Q_OS_WASM
#include <emscripten/val.h>
#include <emscripten.h>
#endif
#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniObject>
#endif
#include "fx/Tethers.h"
#include <QClipboard>
#include <QDateTime>
#include <QApplication>
#include <QFont>
#include <QGraphicsRectItem>
#include <QLinearGradient>
#include <QGraphicsSimpleTextItem>
#include <QtMath>
#include <QKeyEvent>
#include <QPainterPath>
#include "art/Art.h"
#include "core/Balance.h"
#include "core/Frame.h"
#include "systems/Rules.h"
#include "entities/Boss.h"
#include "entities/Enemy.h"
#include "entities/EnemyShot.h"
#include "entities/Nuke.h"
#include "fx/FloatingText.h"
#include "fx/Sound.h"
#include "systems/Share.h"
#include "systems/Leaderboard.h"
#include "systems/Challenge.h"
#include "fx/Haptics.h"
#include "art/Skins.h"
#include "art/Icons.h"
#include "fx/Particle.h"
#include "entities/Player.h"
#include "entities/Projectile.h"
#include "entities/PowerUp.h"
#include <QGraphicsEllipseItem>
#include "fx/Dust.h"
#include "ui/Hud.h"
#include "ui/Overlay.h"
#include <QMouseEvent>
#include <QStringList>
#include <QRandomGenerator>
#include <QSettings>
#include <QDesktopServices>
#include <QUrl>
#include "systems/Progress.h"

// Game: the menus and screens around a run (main menu, instructions, records,
// settings, pause, end screen).

QString Game::modeLabel() const
{
    return QString("Mode:   <  %1  >").arg(QString(settingsFor(m_difficulty).name).toUpper());
}

void Game::tickMenu()
{
    // The autoplay demo goes on by itself after a few seconds: to the next
    // level after a win (the first option then), otherwise plays again.
    if (m_bot && m_screen == Screen::Ended && m_time - m_endedAt > 4.0) {
        if (m_menu.selectedId() == OptNextLevel)
            activate(OptNextLevel);
        else
            startRun();
        return;
    }
    if (m_screen == Screen::Levels) {
        tickLevels();
        return;
    }
    if (isInventoryScreen()) {
        tickInventory();
        return;
    }
    if (m_input.pressed(Action::Up)) {
        m_menu.move(-1);
        Sound::play(Sfx::MenuMove);
    }
    if (m_input.pressed(Action::Down)) {
        m_menu.move(1);
        Sound::play(Sfx::MenuMove);
    }
    if (m_input.pressed(Action::Mute))
        Sound::setMuted(!Sound::muted());
    if (m_screen == Screen::Choosing) {   // 1 / 2 / 3 pick directly
        const Action keys[] = {Action::Speeder, Action::Bomber, Action::Destroyer};
        for (int i = 0; i < 3; ++i)
            if (m_input.pressed(keys[i]) && i < m_menu.count()) {
                activate(OptUpgrade0 + i);
                return;
            }
    }

    if (m_screen == Screen::Menu) {
        const int step = int(m_input.pressed(Action::Right)) - int(m_input.pressed(Action::Left));
        if (step != 0)
            stepOption(m_menu.selectedId(), step);
        for (auto [action, mode] : {std::pair{Action::ModeEasy, Difficulty::Easy},
                                    std::pair{Action::ModeNormal, Difficulty::Normal},
                                    std::pair{Action::ModeHard, Difficulty::Hard}})
            if (m_input.pressed(action))
                setDifficulty(mode);
        m_menu.setLabel(OptMode, modeLabel());
    }
    if (m_screen == Screen::Settings || m_screen == Screen::NameEntry || m_screen == Screen::Leaderboards) {
        const int step = int(m_input.pressed(Action::Right)) - int(m_input.pressed(Action::Left));
        if (step != 0)
            stepOption(m_menu.selectedId(), step);
    }
    m_overlay->refresh(m_menu);

    // Space fires during play and confirms in menus: on the end screen, wait a
    // moment so a player still firing doesn't press "Play again" by accident.
    const bool confirmLocked = m_screen == Screen::Ended && m_time - m_endedAt < Balance::kEndInputLock;
    if (m_input.pressed(Action::Retry) && (m_screen == Screen::Ended || m_screen == Screen::Paused)) {
        activate(OptRestart);   // R: straight into a new run
    } else if (m_input.pressed(Action::Confirm) && !confirmLocked) {
        activate(m_menu.selectedId());
    } else if (m_input.pressed(Action::Back)) {
        switch (m_screen) {
        case Screen::Paused:       activate(OptResume); break;
        case Screen::Instructions:
        case Screen::Records:
        case Screen::Achievements:
        case Screen::Workshop:
        case Screen::Settings:
        case Screen::NameEntry:
        case Screen::Challenges:
        case Screen::Leaderboards: activate(OptBack); break;
        case Screen::Ended:        activate(OptMainMenu); break;
        case Screen::Menu:
        case Screen::Playing:
        case Screen::Levels:
        case Screen::Choosing:     break;
        }
    }
}

void Game::activate(int option)
{
    Sound::play(Sfx::MenuSelect);
    m_input.clear();   // the key that chose this must not also act on the next screen
    switch (option) {
    case OptPlay: {       // the highest level you have opened
        leaveDaily();
        QSettings settings;
        m_startLevel = LevelProgress(settings).unlocked();
        startRun();
        break;
    }
    case OptRestart:      if (!m_daily)
                              m_startLevel = m_level;   // retry this level
                          startRun();                   // a daily run restarts as the daily
                          break;
    case OptLevels:       showLevels(); break;
    case OptDaily:        startDaily(); break;
    case OptWeekly:       startWeekly(); break;
    case OptFeedback:
#ifdef Q_OS_WASM
        // A page form (web/index.html): typing works best in a real text box.
        EM_ASM(if (globalThis.theRangeFeedback) globalThis.theRangeFeedback(););
#else
        QDesktopServices::openUrl(QUrl("https://github.com/FlorinVelovici/TheRange/issues"));
#endif
        break;
    case OptChallenges:   showChallenges(); break;
    case OptRival:        startDaily(m_rival->day); m_rivalRun = true; break;
    case OptTutorial:     leaveDaily(); m_forceTutorial = true; m_startLevel = 1; startRun(); break;
    case OptEndless:      startEndless(); break;
    case OptNextLevel:    startNextLevel(); break;
    case OptUpgrade0:
    case OptUpgrade1:
    case OptUpgrade2:     chooseUpgrade(option - OptUpgrade0); break;
    case OptMode:         setDifficulty(Difficulty((int(m_difficulty) + 1) % kDifficultyCount));
                          m_menu.setLabel(OptMode, modeLabel());
                          m_overlay->refresh(m_menu);
                          break;
    case OptInstructions: showInstructions(); break;
    case OptRecords:      showRecords(); break;
    case OptAchievements: showAchievements(); break;
    case OptWorkshop:     showWorkshop(); break;
    case OptExit:         close(); break;
    case OptResume:       resume(); break;
    case OptMainMenu:     showMenu(); break;
    case OptShare:        shareScore(); break;
    case OptSubmit:       showNameEntry(); break;
    case OptSend:         sendScores(); break;
    case OptLetter0:
    case OptLetter1:
    case OptLetter2:      m_menu.move(1); m_overlay->refresh(m_menu); break;   // Enter: on to the next letter
    case OptLeaderboards: showLeaderboards(); break;
    case OptBoard:        stepOption(OptBoard, 1); break;
    case OptSettings:     showSettings(); break;
    case OptMusicVolume:  Sound::setMusicVolume(Sound::musicVolume() >= 10 ? 0 : Sound::musicVolume() + 1);
                          m_menu.setLabel(option, settingsLabel(option));
                          m_overlay->refresh(m_menu);
                          break;
    case OptEffectsVolume: Sound::setEffectsVolume(Sound::effectsVolume() >= 10 ? 0 : Sound::effectsVolume() + 1);
                          m_menu.setLabel(option, settingsLabel(option));
                          m_overlay->refresh(m_menu);
                          break;
    case OptSymbols:
    case OptSpeed:
    case OptShake:
    case OptVibration:    changeAccessibility(option, 1);
                          m_menu.setLabel(option, settingsLabel(option));
                          m_overlay->refresh(m_menu);
                          break;
    case OptKeyFire:
    case OptKeyNuke:
    case OptKeyPrev:
    case OptKeyNext: {
        const Action a = option == OptKeyFire ? Action::Fire : option == OptKeyNuke ? Action::Nuke
                       : option == OptKeyPrev ? Action::PrevShip : Action::SwitchShip;
        m_waitingKey = a;
        m_menu.setLabel(option, settingsLabel(option));
        m_overlay->refresh(m_menu);
        break;
    }
    case OptResetKeys: {
        m_input.resetBindings();
        QSettings settings;
        settings.remove("keys");
        const int selected = m_menu.selectedIndex();
        showSettings();
        m_menu.select(selected);
        m_overlay->refresh(m_menu);
        break;
    }
    case OptBack: {
        if (m_screen == Screen::NameEntry) {
            showEndAgain();
            break;
        }
        if (m_screen == Screen::Challenges) {
            showMenu();
            m_menu.selectId(OptChallenges);
            m_overlay->refresh(m_menu);
            break;
        }
        if (m_screen == Screen::Leaderboards) {
            showRecords();
            m_menu.selectId(OptLeaderboards);
            m_overlay->refresh(m_menu);
            break;
        }
        const int from = m_screen == Screen::Records ? OptRecords
                       : m_screen == Screen::Achievements ? OptAchievements
                       : m_screen == Screen::Workshop ? OptWorkshop
                       : m_screen == Screen::Settings ? OptSettings
                       : m_screen == Screen::Levels ? OptLevels : OptInstructions;
        m_inventory->hide();
        showMenu();
        m_menu.selectId(from);
        m_overlay->refresh(m_menu);
        break;
    }
    default:
        if (option >= OptPerk0 && option < OptPerk0 + kPerkCount) {   // workshop: on / off
            QSettings settings;
            Perks perks(settings);
            const Perk p = Perk(option - OptPerk0);
            if (perks.isOpen(p, workshopStars()))
                perks.setOn(p, !perks.isOn(p));
            else
                Sound::play(Sfx::Ricochet);   // locked
            showWorkshop(m_menu.selectedIndex());
        } else if (option >= OptSkin0 && option < OptSkin0 + Skins::kSkinCount) {   // workshop: wear a skin
            const int skin = option - OptSkin0;
            if (workshopStars() >= Skins::info(Skins::Skin(skin)).stars) {
                Art::setSkin(skin);
                QSettings().setValue("skin", skin);
                Sound::play(Sfx::MenuSelect);
            } else {
                Sound::play(Sfx::Ricochet);   // locked
            }
            showWorkshop(m_menu.selectedIndex());
        }
        break;
    }
}

void Game::showMenu()
{
    m_screen = Screen::Menu;
    m_world.clear();
    if (m_tethers)
        m_tethers->setLinks({}, 0);
    m_player = nullptr;
    m_boss = nullptr;
    m_shake = 0;
    m_flash = 0;
    m_flashItem->setOpacity(0);
    m_escapeItem->setOpacity(0);
    m_shieldItem->setVisible(false);
    setSceneRect(viewRect());
    fitInView(sceneRect(), Qt::KeepAspectRatio);
    m_hud->setVisible(false);
    m_levelView->hide();
    Sound::playMusic(Music::Main);
    leaveDaily();
    QSettings settings;
    const int streak = Challenge::streakDays(settings, QDateTime::currentDateTimeUtc().date());
    const int open = LevelProgress(settings).unlocked();
    std::vector<MenuModel::Option> options{{OptPlay, open > 1 ? QString("Play  (level %1)").arg(open) : QString("Play")},
                                           {OptLevels, "Levels"},
                                           {OptChallenges, streak > 0 ? QString("Challenges  (%1-day streak)").arg(streak)
                                                                      : QString("Challenges  (daily, weekly)")},
                                           {OptTutorial, "Tutorial"}, {OptMode, modeLabel()},
                                           {OptWorkshop, QString("Workshop  (%1 stars)").arg(workshopStars())},
                                           {OptAchievements, QString("Achievements  (%1 / %2)")
                                                                 .arg(AchievementLog(settings).count()).arg(kAchievementCount)},
                                           {OptInstructions, "Instructions"}, {OptRecords, "Records"},
                                           {OptSettings, "Settings"}};
#ifndef Q_OS_WASM
    options.push_back({OptExit, "Exit"});   // a web page can't close itself
#endif
    // A friend's dare from the link comes first.
    if (m_rival)
        options.insert(options.begin(), {OptRival, m_rival->name.isEmpty()
                                                       ? QString("A friend dares you: beat %1").arg(m_rival->score)
                                                       : QString("%1 dares you: beat %2").arg(m_rival->name).arg(m_rival->score)});
    m_menu = MenuModel(std::move(options));
    m_overlay->show("THERANGE", QColor(255, 200, 90),
                    {}, m_menu, true);
}

// Daily and weekly challenge, today's online leaders, the streak.
void Game::showChallenges()
{
    m_screen = Screen::Challenges;
    QSettings settings;
    const QDate today = QDateTime::currentDateTimeUtc().date();
    const QDate monday = Challenge::weekStart(today);
    const Challenge::Twist twist = Challenge::twistFor(monday);
    const int daily = Records(settings).dailyBest(today);
    const int weekly = settings.value("weekly/" + monday.toString("yyyy-MM-dd"), 0).toInt();
    m_menu = MenuModel({{OptDaily, daily > 0 ? QString("Daily challenge  (best today %1)").arg(daily) : QString("Daily challenge")},
                        {OptWeekly, weekly > 0 ? QString("Weekly: %1  (best %2)").arg(Challenge::twistName(twist)).arg(weekly)
                                               : QString("Weekly: %1").arg(Challenge::twistName(twist))},
                        {OptBack, "Back"}});
    const QStringList lines{
        "Daily: the same waves for everyone today.",
        QString("Weekly, until Sunday: %1 - %2.").arg(Challenge::twistName(twist), Challenge::twistText(twist)),
        "Normal mode, no Workshop perks: fair for all.",
        "",
        Challenge::streakLine(Challenge::streakDays(settings, today))};
    m_overlay->show("CHALLENGES", QColor(255, 200, 90), lines.join('\n'), m_menu);
    // Today's online leaders, and your place if you sent a score.
    const QString you = settings.contains("online/name") ? m_name : QString();
    auto leader = [this](int option, QString label) {
        return [this, option, label](bool ok, const QByteArray &body, const QString &) {
            const auto top = ok ? Leaderboard::parseTop(body) : std::nullopt;
            if (!top || m_screen != Screen::Challenges)
                return;
            QString line = Leaderboard::dailyLine(*top, Leaderboard::parseYou(body));
            if (option == OptWeekly)
                line.replace("today", "this week");
            m_menu.setLabel(option, QString("%1  (%2)").arg(label, line));
            m_overlay->refresh(m_menu);
        };
    };
    m_online->top(Leaderboard::dailyBoard(today), 1, leader(OptDaily, "Daily challenge"), you);
    m_online->top(Leaderboard::weekBoard(monday), 1, leader(OptWeekly, "Weekly: " + Challenge::twistName(twist)), you);
}

void Game::showInstructions()
{
    m_screen = Screen::Instructions;
    // Built from the real bindings: the 2019 text had Fire and Switch swapped.
    auto first = [this](Action a) { return m_input.keysFor(a).section(" / ", 0, 0); };
    auto line = [this](const char *what, Action a) {
        return QString("%1%2").arg(QString(what), -20).arg(m_input.keysFor(a));
    };
    const QString body =
        QString("Each character destroys one kind of enemy,\n"
                "the one wearing its colour. Wrong shots bounce off.\n"
                "After enough kills the boss comes: only the NUKE hurts it.\n"
                "Charge nukes by killing its minions with the right character.\n\n")
        + QStringList{QString("Move").leftJustified(20) + first(Action::Up) + " " + first(Action::Left) + " "
                          + first(Action::Down) + " " + first(Action::Right) + " / arrow keys",
                      line("Fire", Action::Fire), QString("Switch character").leftJustified(20) + m_input.keysFor(Action::SwitchShip) + " next,  "
                          + m_input.keysFor(Action::PrevShip) + " back",
                      QString("Pick character").leftJustified(20) + "1 Speeder  2 Bomber  3 Destroyer",
                      line("Nuke (boss)", Action::Nuke), line("Pause", Action::Pause), line("Sound on / off", Action::Mute)}
              .join("\n");
    m_menu = MenuModel({{OptBack, "Back"}});
    m_overlay->show("HOW TO PLAY", QColor(120, 220, 255), body, m_menu);
}

void Game::showRecords()
{
    m_screen = Screen::Records;
    QSettings settings;
    Records records(settings);
    QStringList lines;
    lines << "High scores";
    for (int i = 0; i < kDifficultyCount; ++i)
        lines << QString("  %1%2").arg(QString(settingsFor(Difficulty(i)).name), -10).arg(records.best(Difficulty(i)), 7);
    lines << "";
    if (records.hasLast()) {
        const RunResult r = records.last();
        lines << QString("Last game  (%1, %2)").arg(settingsFor(r.mode).name, r.won ? "victory" : "defeat")
              << QString("Score %1    Kills %2    Time %3").arg(r.points).arg(r.kills).arg(formatTime(r.time))
              << QString("Ricochets %1    Escaped %2    Best combo %3").arg(r.ricochets).arg(r.escaped).arg(r.bestCombo);
    } else {
        lines << "No game played yet.";
    }
    m_menu = m_online->enabled() ? MenuModel({{OptLeaderboards, "Online leaderboards"}, {OptBack, "Back"}})
                                 : MenuModel({{OptBack, "Back"}});
    m_overlay->show("RECORDS", QColor(255, 200, 90), lines.join("\n"), m_menu);
}

void Game::showAchievements()
{
    m_screen = Screen::Achievements;
    QSettings settings;
    AchievementLog log(settings);
    std::vector<MenuModel::Option> options;
    QList<InventoryTile> tiles;
    for (int i = 0; i < kAchievementCount; ++i) {
        const Achievement a = Achievement(i);
        const AchievementInfo info = achievementInfo(a);
        const bool got = log.has(a);
        options.push_back({-1, info.name});   // nothing to activate: Enter does nothing
        InventoryTile tile;
        tile.icon = got ? Icons::achievement(a) : Icons::locked(Icons::achievement(a));
        tile.name = info.name;
        tile.locked = !got;
        tile.owned = got;
        tile.detail = info.name;
        tile.detail2 = got ? QString("%1  -  unlocked").arg(info.text) : QString("to unlock: %1").arg(info.text);
        tiles << tile;
    }
    m_menu = MenuModel(std::move(options));
    m_overlay->hide();
    m_inventoryColumns = 6;
    m_inventory->show("ACHIEVEMENTS", QColor(255, 220, 90),
                      QString("%1 of %2 unlocked").arg(log.count()).arg(kAchievementCount), tiles,
                      m_inventoryColumns, 0, true);
}

// Perks bought with nothing but stars: each opens at a number of them and is
// then on, unless turned off here.
void Game::showWorkshop(int selected)
{
    m_screen = Screen::Workshop;
    QSettings settings;
    const int stars = workshopStars();
    Perks perks(settings);
    std::vector<MenuModel::Option> options;
    QList<InventoryTile> tiles;
    for (int i = 0; i < kPerkCount; ++i) {
        const Perk p = Perk(i);
        const PerkInfo info = perkInfo(p);
        const bool open = perks.isOpen(p, stars);
        const bool on = open && perks.isOn(p);
        options.push_back({OptPerk0 + i, info.name});
        InventoryTile tile;
        tile.icon = open ? Icons::perk(p) : Icons::locked(Icons::perk(p));
        tile.name = info.name;
        tile.locked = !open;
        tile.owned = on;
        tile.badge = !open ? QString("%1 %2").arg(QChar(0x2605)).arg(info.stars) : on ? QString("ON") : QString("OFF");
        tile.badgeColor = !open ? QColor(255, 215, 90) : on ? QColor(140, 255, 160) : QColor(170, 160, 185);
        tile.detail = QString("%1: %2").arg(info.name, info.text);
        tile.detail2 = !open ? QString("opens at %1 stars (you have %2)").arg(info.stars).arg(stars)
                     : on    ? QString("on in every run  -  %1 to turn it off").arg(m_touchMode ? "tap" : "Enter")
                             : QString("off  -  %1 to turn it on").arg(m_touchMode ? "tap" : "Enter");
        tiles << tile;
    }
    // The second row: looks for the characters.
    for (int i = 0; i < Skins::kSkinCount; ++i) {
        const Skins::Skin skin = Skins::Skin(i);
        const Skins::SkinInfo info = Skins::info(skin);
        const bool open = stars >= info.stars;
        const bool worn = Art::skin() == i;
        options.push_back({OptSkin0 + i, QString("%1 look").arg(info.name)});
        InventoryTile tile;
        tile.icon = open ? Skins::icon(skin) : Icons::locked(Skins::icon(skin));
        tile.name = QString("%1 look").arg(info.name);
        tile.locked = !open;
        tile.owned = worn;
        tile.badge = !open ? QString("%1 %2").arg(QChar(0x2605)).arg(info.stars) : worn ? QString("WORN") : QString("WEAR");
        tile.badgeColor = !open ? QColor(255, 215, 90) : worn ? QColor(140, 255, 160) : QColor(170, 160, 185);
        tile.detail = QString("%1 look: the characters' metal and hair in a new colour").arg(info.name);
        tile.detail2 = !open ? QString("opens at %1 stars (you have %2)").arg(info.stars).arg(stars)
                     : worn  ? QString("worn now: their own colours stay, so you still see who destroys what")
                             : QString("%1 to wear it").arg(m_touchMode ? "tap" : "Enter");
        tiles << tile;
    }
    m_menu = MenuModel(std::move(options), qBound(0, selected, kPerkCount + Skins::kSkinCount - 1));
    m_overlay->hide();
    m_inventoryColumns = 4;   // perks on the first row, looks on the second
    m_inventory->show("WORKSHOP", QColor(140, 230, 255),
                      QString("%1 stars  -  stars open perks (not in challenges) and looks for good").arg(stars),
                      tiles, m_inventoryColumns, m_menu.selectedIndex(), true);
}

void Game::tickInventory()
{
    const int dx = int(m_input.pressed(Action::Right)) - int(m_input.pressed(Action::Left));
    const int dy = int(m_input.pressed(Action::Down)) - int(m_input.pressed(Action::Up));
    if (dx != 0 || dy != 0) {
        const int to = inventoryMove(m_menu.selectedIndex(), m_menu.count(), m_inventoryColumns, dx, dy);
        if (to != m_menu.selectedIndex()) {
            m_menu.select(to);
            m_inventory->refresh(to);
            Sound::play(Sfx::MenuMove);
        }
    }
    if (m_input.pressed(Action::Mute))
        Sound::setMuted(!Sound::muted());
    if (m_screen == Screen::Choosing) {   // 1 / 2 / 3 pick directly
        const Action keys[] = {Action::Speeder, Action::Bomber, Action::Destroyer};
        for (int i = 0; i < 3; ++i)
            if (m_input.pressed(keys[i]) && i < m_menu.count()) {
                inventoryActivate(i);
                return;
            }
    }
    if (m_input.pressed(Action::Confirm))
        inventoryActivate(m_menu.selectedIndex());
    else if (m_input.pressed(Action::Back) && m_screen != Screen::Choosing)
        activate(OptBack);
}

void Game::inventoryActivate(int index)
{
    if (index < 0 || index >= m_menu.count())
        return;
    m_menu.select(index);
    m_inventory->refresh(index);
    const int id = m_menu.selectedId();
    if (id >= 0)   // achievements have nothing to do
        activate(id);
}

void Game::loadBindings()
{
    QSettings settings;
    for (Action a : Input::rebindableActions()) {
        const int key = settings.value("keys/" + Input::settingsKey(a), 0).toInt();
        if (key != 0)
            m_input.rebind(a, key);
    }
}

// "<  value  >" options: left / right (or a click on either half) step them.
bool Game::isStepOption(int option) const
{
    return option == OptMode || option == OptMusicVolume || option == OptEffectsVolume || option == OptSymbols
           || option == OptSpeed || option == OptShake || option == OptBoard || option == OptVibration
           || (option >= OptLetter0 && option <= OptLetter2);
}

void Game::stepOption(int option, int step)
{
    switch (option) {
    case OptLetter0:
    case OptLetter1:
    case OptLetter2:
        if (m_sent)
            return;
        m_name[option - OptLetter0] = Leaderboard::stepLetter(m_name[option - OptLetter0], step);
        m_menu.setLabel(option, QString("<   %1   >").arg(m_name[option - OptLetter0]));
        Sound::play(Sfx::MenuMove);
        break;
    case OptBoard:
        m_boardIndex = (m_boardIndex + step + int(m_boards.size())) % int(m_boards.size());
        m_menu.setLabel(OptBoard, QString("<  %1  >").arg(Leaderboard::boardTitle(m_boards[m_boardIndex])));
        Sound::play(Sfx::MenuMove);
        loadBoard();
        break;
    case OptMode:
        setDifficulty(Difficulty((int(m_difficulty) + step + kDifficultyCount) % kDifficultyCount));
        m_menu.setLabel(OptMode, modeLabel());
        Sound::play(Sfx::MenuMove);
        break;
    case OptMusicVolume:
        Sound::setMusicVolume(Sound::musicVolume() + step);
        m_menu.setLabel(option, settingsLabel(option));
        Sound::play(Sfx::MenuMove);
        break;
    case OptEffectsVolume:
        Sound::setEffectsVolume(Sound::effectsVolume() + step);
        m_menu.setLabel(option, settingsLabel(option));
        Sound::play(Sfx::ShootBomber);   // hear the new level
        break;
    case OptSymbols:
    case OptSpeed:
    case OptShake:
    case OptVibration:
        changeAccessibility(option, step);
        m_menu.setLabel(option, settingsLabel(option));
        Sound::play(Sfx::MenuMove);
        break;
    default:
        return;
    }
    m_overlay->refresh(m_menu);
}

void Game::changeAccessibility(int option, int step)
{
    QSettings settings;
    switch (option) {
    case OptSymbols:
        Art::setSymbols(!Art::symbols());
        settings.setValue("symbols", Art::symbols());
        break;
    case OptSpeed: {
        static const int kSpeeds[] = {70, 85, 100};
        int i = m_speedPercent == 70 ? 0 : m_speedPercent == 85 ? 1 : 2;
        i = (i + (step > 0 ? 1 : 2)) % 3;
        m_speedPercent = kSpeeds[i];
        settings.setValue("gameSpeed", m_speedPercent);
        break;
    }
    case OptShake:
        m_shakeOn = !m_shakeOn;
        settings.setValue("shake", m_shakeOn);
        break;
    case OptVibration:
        Haptics::setEnabled(!Haptics::enabled());
        Haptics::buzz(40);   // feel it when turned on
        break;
    default:
        break;
    }
}

QString Game::settingsLabel(int option) const
{
    auto volume = [](const char *what, int v) {
        return QString("%1:   <  %2 / 10  >").arg(what).arg(v);
    };
    auto key = [this](const char *what, Action a, int opt) {
        const bool waiting = m_waitingKey && *m_waitingKey == a && m_menu.selectedId() == opt;
        return QString("%1:   %2").arg(what, waiting ? QString("press a key...") : m_input.keysFor(a));
    };
    switch (option) {
    case OptMusicVolume:   return volume("Music", Sound::musicVolume());
    case OptEffectsVolume: return volume("Effects", Sound::effectsVolume());
    case OptKeyFire:       return key("Fire", Action::Fire, option);
    case OptKeyNuke:       return key("Nuke", Action::Nuke, option);
    case OptKeyPrev:       return key("Previous character", Action::PrevShip, option);
    case OptKeyNext:       return key("Next character", Action::SwitchShip, option);
    case OptSymbols:       return QString("Colour-blind symbols:   <  %1  >").arg(Art::symbols() ? "On" : "Off");
    case OptSpeed:         return QString("Game speed:   <  %1%  >").arg(m_speedPercent);
    case OptShake:         return QString("Screen shake:   <  %1  >").arg(m_shakeOn ? "On" : "Off");
    case OptVibration:     return QString("Vibration:   <  %1  >").arg(Haptics::enabled() ? "On" : "Off");
    default:               return {};
    }
}

void Game::showSettings()
{
    m_screen = Screen::Settings;
    m_waitingKey.reset();
    std::vector<MenuModel::Option> options;
    for (int id : {OptMusicVolume, OptEffectsVolume, OptSymbols, OptSpeed, OptShake})
        options.push_back({id, settingsLabel(id)});
    if (Haptics::available())
        options.push_back({OptVibration, settingsLabel(OptVibration)});
    if (!m_touchMode) {   // keys mean nothing on a phone
        for (int id : {OptKeyFire, OptKeyNuke, OptKeyPrev, OptKeyNext})
            options.push_back({id, settingsLabel(id)});
        options.push_back({OptResetKeys, "Reset controls"});
    }
    options.push_back({OptFeedback, "Send feedback"});
    options.push_back({OptBack, "Back"});
    m_menu = MenuModel(std::move(options));
    const QString help = Sound::available()
        ? "A / D changes a value; Enter on a control, then the new key."
        : "Enter on a control, then press the new key.\n"
          "Moving, 1 / 2 / 3 and the menus keep their keys. (No sound in this build.)";
    m_overlay->show("SETTINGS", QColor(120, 220, 255), help, m_menu);
}

void Game::captureKey(int key)
{
    const Action a = *m_waitingKey;
    m_waitingKey.reset();
    if (key != Qt::Key_Escape) {
        if (m_input.rebind(a, key)) {
            QSettings settings;
            for (Action b : Input::rebindableActions())   // a swap may have moved another one
                settings.setValue("keys/" + Input::settingsKey(b), m_input.primaryKey(b));
            Sound::play(Sfx::MenuSelect);
        } else {
            Sound::play(Sfx::Ricochet);   // a fixed key: refused
        }
    }
    m_input.clear();
    const int selected = m_menu.selectedIndex();
    showSettings();
    m_menu.select(selected);
    m_overlay->refresh(m_menu);
}

void Game::pause()
{
    m_screen = Screen::Paused;
    m_hud->tip({});    // the menu goes where the tips are
    m_hud->hint({});
    m_menu = MenuModel({{OptResume, "Resume"}, {OptRestart, m_touchMode ? "Restart" : "Restart  (R)"},
                        {OptMainMenu, "Main menu"}});
    m_overlay->show("PAUSED", Qt::white, {}, m_menu);
}

void Game::resume()
{
    m_overlay->hide();
    m_input.clear();
    m_clock.restart();   // no jump for the time spent paused
    m_screen = Screen::Playing;
}

void Game::showEnd()
{
    m_screen = Screen::Ended;
    m_endedAt = m_time;
    const bool won = m_fight->stage() == BossFight::Stage::Won;
    RunResult run;
    run.mode = m_difficulty;
    run.won = won || m_endless;   // endless comes after beating the boss
    run.points = m_score.points;
    run.kills = m_score.kills;
    run.ricochets = m_score.ricochets;
    run.escaped = m_score.escaped;
    run.time = m_runTime;
    run.bestCombo = m_score.combo.best();
    QSettings settings;
    Records records(settings);
    const bool counts = !m_skipToBoss && !m_bot;   // test runs are not records
    const LevelInfo &level = levelInfo(m_level);
    QStringList lines;
    // A cleared level (not the endless that may follow a boss) earns stars
    // by the health left, and opens the next one.
    const bool cleared = won && !m_endless;
    int stars = 0;
    bool opened = false;
    if (cleared) {
        stars = starsFor(m_player ? m_player->health() : 0, m_player ? m_player->maxHealth() : 1);
        LevelProgress progress(settings);
        const int levelPoints = m_score.points - m_levelStartPoints;
        const int levelBest = progress.best(m_level);
        if (counts && !m_daily)
            opened = progress.clear(m_level, levelPoints, stars);
        QString starText;
        for (int i = 1; i <= 3; ++i)
            starText += QString(i <= stars ? QChar(0x2605) : QChar(0x2606)) + ' ';   // filled / empty star
        lines << QString("Level %1: %2   %3").arg(m_level).arg(level.isBoss() ? QString(level.bossName) : QString(level.name))
                     .arg(starText.trimmed());
        if (!m_daily)
            lines << (counts && levelPoints > levelBest && levelBest > 0
                          ? QString("NEW LEVEL BEST!  %1  (was %2)").arg(levelPoints).arg(levelBest)
                          : m_levelStartPoints > 0   // a run carried over: this level's share of the score
                                ? QString("This level  %1    best  %2").arg(levelPoints).arg(qMax(levelBest, counts ? levelPoints : 0))
                                : QString("Level best  %1").arg(qMax(levelBest, counts ? levelPoints : 0)));
        lines << (stars == 3 ? QString("3 stars: no life lost") : stars == 2 ? QString("2 stars: half your health or more left")
                                                                              : QString("1 star: cleared - lose less health for more"));
        if (opened && m_level < kLevelCount)
            lines << QString("Level %1 is open!").arg(m_level + 1);
        lines << "";
    }
    lines << QString("Score  %1").arg(run.points);
    if (m_weekly) {
        const QString key = "weekly/" + m_weekStart.toString("yyyy-MM-dd");
        const int previous = settings.value(key, 0).toInt();
        if (counts && run.points > previous)
            settings.setValue(key, run.points);
        lines << (counts && run.points > previous && previous > 0
                      ? QString("BEST THIS WEEK!  (was %1)").arg(previous)
                      : QString("Weekly: %1  best this week %2").arg(Challenge::twistName(Challenge::twistFor(m_weekStart)))
                            .arg(qMax(previous, counts ? run.points : 0)));
    } else if (m_daily) {
        const int previous = records.dailyBest(m_dailyDay);
        const bool record = counts && records.submitDaily(m_dailyDay, run.points);
        lines << (record && previous > 0 ? QString("BEST TODAY!  (was %1)").arg(previous)
                         : QString("Daily %1  best today %2").arg(m_dailyDay.toString("yyyy-MM-dd"))
                               .arg(records.dailyBest(m_dailyDay)));
    } else {
        const int previous = records.best(m_difficulty);
        const bool record = counts && records.submit(run);
        lines << (record ? QString("NEW HIGH SCORE!  (was %1)").arg(previous)
                         : QString("High score (%1)  %2").arg(settingsFor(m_difficulty).name).arg(records.best(m_difficulty)));
    }
    if (m_rivalRun && m_rival)
        lines << Challenge::rivalResult(*m_rival, run.points);
    // The streak: days in a row with a game.
    if (counts) {
        const Challenge::Streak streak = Challenge::played(settings, QDateTime::currentDateTimeUtc().date());
        if (streak.newStar)
            lines << QString("%1 DAYS IN A ROW: a bonus star for the Workshop!").arg(streak.days);
        else if (streak.days > 1)
            lines << Challenge::streakLine(streak.days);
    }
    m_hud->banner({});
    lines << "";
    lines << QString("Kills %1    Ricochets %2    Escaped %3").arg(run.kills).arg(run.ricochets).arg(run.escaped);
    lines << QString("Best combo %1    Best chain %2    Time %3").arg(run.bestCombo).arg(m_score.chain.best())
                 .arg(formatTime(run.time));
    if (m_endless)
        lines << QString("Lasted %1 in endless").arg(formatTime(m_endlessTime));
    else if (won && m_level == kLevelCount)
        lines << QString("Every level cleared!");
    if (!won && !m_endless) {
        if (m_player && m_player->health() > 0)
            lines << "Lost to: the boss reached the line";
        else if (!m_lastHurtBy.isEmpty())
            lines << QString("Lost to: %1").arg(m_lastHurtBy);
    }
    // Achievements: only real runs earn them, like records.
    if (counts) {
        LevelOutcome o;
        o.level = m_level;
        o.cleared = cleared;
        o.boss = level.isBoss();
        o.bossVariant = level.bossVariant;
        o.mode = m_difficulty;
        o.stars = stars;
        o.ricochets = m_score.ricochets - m_levelStartRicochets;
        o.bestCombo = run.bestCombo;
        o.bestChain = m_score.chain.best();
        o.endlessTime = m_endless ? m_endlessTime : 0;
        o.daily = m_daily;
        LevelProgress progress(settings);
        o.totalStars = progress.totalStars();
        o.worldPerfect = true;
        for (int i = (level.world - 1) * kLevelsPerWorld + 1; i <= level.world * kLevelsPerWorld; ++i)
            o.worldPerfect = o.worldPerfect && progress.stars(i) == 3;
        const std::vector<Achievement> fresh = AchievementLog(settings).record(o);
        if (fresh.size() == 1)
            lines << QString("ACHIEVEMENT: %1 - %2").arg(achievementInfo(fresh[0]).name, achievementInfo(fresh[0]).text);
        else if (!fresh.empty()) {
            QStringList names;
            for (Achievement a : fresh)
                names << achievementInfo(a).name;
            lines << QString("ACHIEVEMENTS: %1").arg(names.join(", "));
        }
    }
    if (!m_touchMode)
        lines << "R: play again at once";
    std::vector<MenuModel::Option> options;
    if (won && m_level < kLevelCount)
        options.push_back({OptNextLevel, QString("Next level: %1").arg(levelInfo(m_level + 1).name)});
    if (won && level.isBoss())
        options.push_back({OptEndless, "Keep going: endless"});
    options.push_back({OptRestart, m_daily ? QString("Play again") : QString("Play level %1 again").arg(m_level)});
    if (!m_daily)
        options.push_back({OptLevels, "Levels"});
    if (counts && run.points > 0) {   // nothing to boast about at 0
        ShareInfo share;
        share.points = run.points;
        share.level = m_level;
        share.levelName = level.isBoss() ? QString(level.bossName) : QString(level.name);
        share.stars = stars;
        share.daily = m_daily && !m_weekly;
        share.day = m_dailyDay;
        share.weekly = m_weekly;
        share.twist = m_weekly ? Challenge::twistName(Challenge::twistFor(m_weekStart)) : QString();
        share.endlessTime = m_endless ? m_endlessTime : 0;
        m_shareText = shareMessage(share);
        // After a daily the link carries the dare: it opens on that day's waves.
        m_shareUrl = kShareUrl;
        if (share.daily)
            m_shareUrl += Challenge::rivalQuery({settings.contains("online/name") ? m_name : QString(), run.points, m_dailyDay});
        // Online: the daily has its own board; otherwise the run, and the
        // level when it was cleared (its own share of the points).
        m_submissions.clear();
        m_sent = false;
        m_submitSeconds = qMax(1.0, run.time);
        const QDate today = QDateTime::currentDateTimeUtc().date();
        if (m_weekly) {
            m_submissions << Submission{Leaderboard::weekBoard(m_weekStart), run.points};
        } else if (m_daily) {
            if (m_dailyDay.daysTo(today) <= 1)   // a friend's older day has no board any more
                m_submissions << Submission{Leaderboard::dailyBoard(m_dailyDay), run.points};
        } else {
            m_submissions << Submission{Leaderboard::runBoard(m_difficulty), run.points};
            if (m_endless)
                m_submissions << Submission{Leaderboard::endlessBoard(m_difficulty), run.points};
            if (cleared && m_score.points - m_levelStartPoints > 0)
                m_submissions << Submission{Leaderboard::levelBoard(m_level, m_difficulty),
                                            m_score.points - m_levelStartPoints};
        }
        if (m_online->enabled() && !m_submissions.isEmpty())
            options.push_back({OptSubmit, "Submit online"});
        options.push_back({OptShare, "Share score"});
    }
    options.push_back({OptMainMenu, "Main menu"});
    m_menu = MenuModel(std::move(options));
    const QString title = m_endless ? "ENDLESS OVER" : won ? (level.isBoss() ? "VICTORY" : "LEVEL CLEAR") : "GAME OVER";
    m_endTitle = title;
    m_endMenuIds.clear();
    m_endMenuLabels.clear();
    for (int i = 0; i < m_menu.count(); ++i) {
        m_endMenuIds << m_menu.idAt(i);
        m_endMenuLabels << m_menu.labelAt(i);
    }
    m_endColor = won || m_endless ? QColor(255, 220, 90) : QColor(255, 80, 100);
    m_endBody = lines.join("\n");
    m_overlay->show(m_endTitle, m_endColor, m_endBody, m_menu);
}

// The phone's own share sheet in the browser (WhatsApp, Messages...), else
// the message and the link are copied, ready to paste.
void Game::shareScore()
{
    const QString full = m_shareText + ' ' + m_shareUrl;
    QString done = "Copied! Paste it anywhere";
#ifdef Q_OS_WASM
    using emscripten::val;
    val navigator = val::global("navigator");
    if (!navigator["share"].isUndefined()) {
        val data = val::object();
        data.set("title", std::string("TheRange"));
        data.set("text", m_shareText.toStdString());
        data.set("url", m_shareUrl.toStdString());
        // The answer comes later (or never, if the sheet is closed): nothing waits for it.
        navigator.call<val>("share", data).call<val>("catch", val::global("Function").new_(std::string("")));
        done = "Share score";
    } else if (!navigator["clipboard"].isUndefined()) {
        navigator["clipboard"].call<val>("writeText", full.toStdString())
            .call<val>("catch", val::global("Function").new_(std::string("")));
    } else {
        done = "Could not share here";
    }
#elif defined(Q_OS_ANDROID)
    // Android's share sheet: an ACTION_SEND chooser with the text and link.
    QJniObject intent("android/content/Intent");
    const QJniObject action = QJniObject::getStaticObjectField<jstring>("android/content/Intent", "ACTION_SEND");
    const QJniObject extra = QJniObject::getStaticObjectField<jstring>("android/content/Intent", "EXTRA_TEXT");
    intent.callObjectMethod("setAction", "(Ljava/lang/String;)Landroid/content/Intent;", action.object<jstring>());
    intent.callObjectMethod("setType", "(Ljava/lang/String;)Landroid/content/Intent;",
                            QJniObject::fromString("text/plain").object<jstring>());
    intent.callObjectMethod("putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;",
                            extra.object<jstring>(), QJniObject::fromString(full).object<jstring>());
    const QJniObject chooser = QJniObject::callStaticObjectMethod(
        "android/content/Intent", "createChooser",
        "(Landroid/content/Intent;Ljava/lang/CharSequence;)Landroid/content/Intent;",
        intent.object(), QJniObject::fromString("Share score").object<jstring>());
    const QJniObject activity = QNativeInterface::QAndroidApplication::context();
    activity.callMethod<void>("startActivity", "(Landroid/content/Intent;)V", chooser.object());
    done = "Share score";
#else
    QApplication::clipboard()->setText(full);
#endif
    m_menu.setLabel(OptShare, done);
    m_overlay->refresh(m_menu);
}

// ---- Online leaderboards --------------------------------------------------------

void Game::showNameEntry(int selected)
{
    m_screen = Screen::NameEntry;
    m_name = Leaderboard::cleanName(m_name);
    std::vector<MenuModel::Option> options;
    for (int i = 0; i < 3; ++i)
        options.push_back({OptLetter0 + i, QString("<   %1   >").arg(m_name[i])});
    options.push_back({OptSend, m_sent ? QString("Sent") : QString("Send")});
    options.push_back({OptBack, "Back"});
    m_menu = MenuModel(std::move(options), selected);
    if (!m_sent) {
        QStringList lines{"Your name: three letters.", ""};
        for (const Submission &s : m_submissions)
            lines << QString("%1   %2").arg(Leaderboard::boardTitle(s.board), -22).arg(s.score, 8);
        m_submitBody = lines.join('\n');
    }
    m_overlay->show("ONLINE", QColor(140, 230, 255), m_submitBody, m_menu);
}

void Game::sendScores()
{
    if (m_sent || m_submissions.isEmpty())
        return;
    if (!Leaderboard::allowedName(m_name)) {
        m_submitBody = "Pick another name, please.";
        m_overlay->show("ONLINE", QColor(140, 230, 255), m_submitBody, m_menu);
        return;
    }
    m_sent = true;
    QSettings().setValue("online/name", m_name);
    m_menu.setLabel(OptSend, "Sending...");
    m_overlay->refresh(m_menu);
    // Every board answers on its own; the screen shows them as they come.
    auto results = std::make_shared<QStringList>();
    auto left = std::make_shared<int>(int(m_submissions.size()));
    for (const Submission &s : std::as_const(m_submissions)) {
        const QString title = Leaderboard::boardTitle(s.board);
        m_online->submit(s.board, m_name, s.score, m_submitSeconds,
                         [this, title, results, left](bool ok, const QByteArray &body, const QString &problem) {
            const auto placed = ok ? Leaderboard::parsePlaced(body) : std::nullopt;
            *results << (placed ? QString("%1   #%2 of %3").arg(title, -22).arg(placed->rank).arg(placed->total)
                                : QString("%1   not sent: %2").arg(title, -22).arg(problem.isEmpty() ? "offline" : problem));
            if (--*left > 0)
                return;
            m_submitBody = QString("%1, your places:\n\n").arg(m_name) + results->join('\n');
            if (m_screen == Screen::NameEntry) {
                m_menu.setLabel(OptSend, "Sent");
                m_overlay->show("ONLINE", QColor(140, 230, 255), m_submitBody, m_menu);
            }
        });
    }
}

void Game::showEndAgain()
{
    m_screen = Screen::Ended;
    std::vector<MenuModel::Option> options;
    // The end screen's options as they were, with Submit marked when done.
    if (m_endMenuIds.isEmpty())
        return showMenu();
    for (int i = 0; i < m_endMenuIds.size(); ++i)
        options.push_back({m_endMenuIds[i], m_endMenuIds[i] == OptSubmit && m_sent ? QString("Submitted")
                                                                                   : m_endMenuLabels[i]});
    m_menu = MenuModel(std::move(options));
    m_menu.selectId(OptSubmit);
    m_overlay->show(m_endTitle, m_endColor, m_endBody, m_menu);
}

void Game::showLeaderboards()
{
    m_screen = Screen::Leaderboards;
    m_boards = Leaderboard::browseBoards(QDateTime::currentDateTimeUtc().date(), m_difficulty);
    m_boardIndex = qBound(0, m_boardIndex, int(m_boards.size()) - 1);
    m_menu = MenuModel({{OptBoard, QString("<  %1  >").arg(Leaderboard::boardTitle(m_boards[m_boardIndex]))},
                        {OptBack, "Back"}});
    loadBoard();
}

void Game::loadBoard()
{
    const int request = ++m_topRequest;
    const QString board = m_boards.value(m_boardIndex);
    m_boardBody = "Loading...";
    m_overlay->show("LEADERBOARDS", QColor(140, 230, 255), m_boardBody, m_menu);
    m_online->top(board, 10, [this, request](bool ok, const QByteArray &body, const QString &) {
        if (request != m_topRequest || m_screen != Screen::Leaderboards)
            return;   // another board was chosen meanwhile, or the screen left
        const auto top = ok ? Leaderboard::parseTop(body) : std::nullopt;
        m_boardBody = top ? Leaderboard::table(*top, QSettings().value("online/name").toString())
                          : QString("Could not reach the leaderboards.\nAre you online?");
        m_overlay->show("LEADERBOARDS", QColor(140, 230, 255), m_boardBody, m_menu);
    });
}

// ---- Level select --------------------------------------------------------------

void Game::showLevels()
{
    m_screen = Screen::Levels;
    m_world.clear();
    if (m_tethers)
        m_tethers->setLinks({}, 0);
    m_player = nullptr;
    m_boss = nullptr;
    m_shake = 0;
    m_flash = 0;
    m_flashItem->setOpacity(0);
    m_escapeItem->setOpacity(0);
    m_shieldItem->setVisible(false);
    setSceneRect(viewRect());
    fitInView(sceneRect(), Qt::KeepAspectRatio);
    m_overlay->hide();
    m_hud->setVisible(false);
    Sound::playMusic(Music::Main);
    QSettings settings;
    LevelProgress progress(settings);
    const int selected = m_grid.selected() > 1 && progress.isUnlocked(m_grid.selected()) ? m_grid.selected()
                                                                                         : progress.unlocked();
    m_grid = LevelGridModel(progress.unlocked(), selected);
    QList<LevelSelectView::CellInfo> cells;
    for (int i = 1; i <= kLevelCount; ++i)
        cells << LevelSelectView::CellInfo{progress.stars(i), progress.best(i)};
    m_levelView->setTouch(m_touchMode);
    m_levelView->show(m_grid, cells, progress.totalStars());
}

void Game::tickLevels()
{
    const int dx = int(m_input.pressed(Action::Right)) - int(m_input.pressed(Action::Left));
    const int dy = int(m_input.pressed(Action::Down)) - int(m_input.pressed(Action::Up));
    if (dx != 0 || dy != 0) {
        m_grid.move(dx, dy);
        m_levelView->refresh(m_grid);
        Sound::play(Sfx::MenuMove);
    }
    if (m_input.pressed(Action::Mute))
        Sound::setMuted(!Sound::muted());
    if (m_input.pressed(Action::Confirm))
        playLevel(m_grid.selected());
    else if (m_input.pressed(Action::Back))
        activate(OptBack);
}

void Game::playLevel(int level)
{
    if (!m_grid.canPlay(level)) {
        Sound::play(Sfx::Ricochet);   // locked
        return;
    }
    Sound::play(Sfx::MenuSelect);
    leaveDaily();
    m_levelView->hide();
    m_startLevel = level;
    startRun();
}
