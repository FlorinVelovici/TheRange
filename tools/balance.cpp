// Plays many runs headless with the Bot and prints how each mode feels:
// how often a level is won, how long until the boss, how long a run lasts.
//   therange_balance [runs] [skill] [level] [mode]
// level 0 measures every level (one line each); mode is easy, normal, hard
// or all (the default).
#include <QApplication>
#include <QStandardPaths>
#include <cstdio>
#include <cstring>
#include "core/Game.h"

namespace {

struct Totals
{
    int runs = 0, wins = 0, line = 0, reached = 0, score = 0, combo = 0, escaped = 0, ricochets = 0, kills = 0;
    int byEnemies = 0, byOrbs = 0, fightLen = 0, fired = 0, hit = 0;
    double toBoss = 0, length = 0;
};

Totals play(int runs, double skill, int level, Difficulty mode)
{
    constexpr double dt = 1.0 / 60;
    constexpr double maxTime = 15 * 60;
    Totals t;
    t.runs = runs;
    for (int r = 0; r < runs; ++r) {
        Game game;
        game.setDifficulty(mode);
        game.setAutoplay(skill, 1000 + r * 7919);
        game.setStartLevel(level);
        game.startRunNow(1000 + r * 7919);
        while (!game.runOver() && game.runTime() < maxTime)
            game.simulate(dt);
        t.wins += game.won();
        t.line += !game.won() && game.health() > 0 && game.runOver();
        if (game.bossArrivedAt() >= 0) {
            ++t.reached;
            t.toBoss += game.bossArrivedAt();
            t.fightLen += int(game.runTime() - game.bossArrivedAt());
        }
        t.length += game.runTime();
        t.score += game.score().points;
        t.combo += game.score().combo.best();
        t.escaped += game.score().escaped;
        t.ricochets += game.score().ricochets;
        t.kills += game.score().kills;
        t.byEnemies += game.score().hurtByEnemies;
        t.byOrbs += game.score().hurtByOrbs;
        t.fired += game.score().nukesFired;
        t.hit += game.score().nukeHits;
    }
    return t;
}

} // namespace

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);   // never touch the real settings
    app.setApplicationName("TheRangeBalance");
    const int runs = argc > 1 ? atoi(argv[1]) : 20;
    const double skill = argc > 2 ? atof(argv[2]) : 0.85;
    const int level = argc > 3 ? atoi(argv[3]) : 1;   // which level to measure, 0 = all
    const QString which = argc > 4 ? QString(argv[4]) : QString("all");
    std::vector<Difficulty> modes;
    for (int m = 0; m < kDifficultyCount; ++m)
        if (which == "all" || difficultyKey(Difficulty(m)) == which.toLower())
            modes.push_back(Difficulty(m));

    if (level == 0) {
        // One line per level: the table in the README.
        std::printf("skill %.2f, %d runs per level\n", skill, runs);
        std::printf("%-5s %-22s", "level", "name");
        for (Difficulty m : modes)
            std::printf(" %7s", settingsFor(m).name);
        std::printf("   (%s: hurt by enemies / orbs, escaped, run s)\n", settingsFor(modes.back()).name);
        for (int l = 1; l <= kLevelCount; ++l) {
            const LevelInfo &info = levelInfo(l);
            std::printf("%-5d %-22s", l, info.isBoss() ? info.bossName : info.name);
            Totals last;
            for (Difficulty m : modes) {
                last = play(runs, skill, l, m);
                std::printf(" %6d%%", 100 * last.wins / runs);
                std::fflush(stdout);
            }
            std::printf("   %.1f / %.1f, %.1f, %.0f\n", double(last.byEnemies) / runs, double(last.byOrbs) / runs,
                        double(last.escaped) / runs, last.length / runs);
            std::fflush(stdout);
        }
        return 0;
    }

    std::printf("skill %.2f, %d runs per mode, level %d\n", skill, runs, level);
    std::printf("%-7s %6s %9s %9s %9s %8s %8s\n", "mode", "won", "to boss", "reached", "run", "score", "combo");
    std::printf("        (per run: kills / escaped / ricochets)\n");
    for (Difficulty m : modes) {
        const Totals t = play(runs, skill, level, m);
        std::printf("%-7s %5d%% %8.0fs %8d%% %8.0fs %8d %8.1f\n", settingsFor(m).name,
                    100 * t.wins / runs, t.reached ? t.toBoss / t.reached : 0.0, 100 * t.reached / runs, t.length / runs,
                    t.score / runs, double(t.combo) / runs);
        std::printf("        %.1f / %.1f / %.1f   lost to the line: %d\n", double(t.kills) / runs,
                    double(t.escaped) / runs, double(t.ricochets) / runs, t.line);
        std::printf("        hurt by enemies %.1f, by orbs %.1f; boss fight %.0fs\n", double(t.byEnemies) / runs,
                    double(t.byOrbs) / runs, t.reached ? double(t.fightLen) / t.reached : 0.0);
        std::printf("        nukes fired %.1f, hit %.1f\n", double(t.fired) / runs, double(t.hit) / runs);
        std::fflush(stdout);
    }
    return 0;
}
