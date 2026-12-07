// Plays many runs headless with the Bot and prints how each mode feels:
// how often a run is won, how long until the boss, how long a run lasts.
//   therange_balance [runs] [skill]
#include <QApplication>
#include <QStandardPaths>
#include <cstdio>
#include "core/Game.h"

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);   // never touch the real settings
    app.setApplicationName("TheRangeBalance");
    const int runs = argc > 1 ? atoi(argv[1]) : 20;
    const double skill = argc > 2 ? atof(argv[2]) : 0.85;
    const int level = argc > 3 ? atoi(argv[3]) : 1;   // which level to measure
    constexpr double dt = 1.0 / 60;
    constexpr double maxTime = 15 * 60;

    std::printf("skill %.2f, %d runs per mode, level %d\n", skill, runs, level);
    std::printf("%-7s %6s %9s %9s %9s %8s %8s\n", "mode", "won", "to boss", "reached", "run", "score", "combo");
    std::printf("        (per run: kills / escaped / ricochets)\n");
    for (int m = 0; m < kDifficultyCount; ++m) {
        int line = 0;
        int byEnemies = 0, byOrbs = 0, fightLen = 0, fired = 0, hit = 0;
        int wins = 0, reached = 0, score = 0, combo = 0, escaped = 0, ricochets = 0, kills = 0;
        double toBoss = 0, length = 0;
        for (int r = 0; r < runs; ++r) {
            Game game;
            game.setDifficulty(Difficulty(m));
            game.setAutoplay(skill, 1000 + r * 7919);
            game.setStartLevel(level);
            game.startRunNow(1000 + r * 7919);
            while (!game.runOver() && game.runTime() < maxTime)
                game.simulate(dt);
            wins += game.won();
            line += !game.won() && game.health() > 0 && game.runOver();
            if (game.bossArrivedAt() >= 0) {
                ++reached;
                toBoss += game.bossArrivedAt();
            }
            length += game.runTime();
            score += game.score().points;
            combo += game.score().combo.best();
            escaped += game.score().escaped;
            ricochets += game.score().ricochets;
            kills += game.score().kills;
            byEnemies += game.score().hurtByEnemies;
            byOrbs += game.score().hurtByOrbs;
            fired += game.score().nukesFired;
            hit += game.score().nukeHits;
            if (game.bossArrivedAt() >= 0)
                fightLen += int(game.runTime() - game.bossArrivedAt());
        }
        std::printf("%-7s %5d%% %8.0fs %8d%% %8.0fs %8d %8.1f\n", settingsFor(Difficulty(m)).name,
                    100 * wins / runs, reached ? toBoss / reached : 0.0, 100 * reached / runs, length / runs,
                    score / runs, double(combo) / runs);
        std::printf("        %.1f / %.1f / %.1f   lost to the line: %d\n", double(kills) / runs,
                    double(escaped) / runs, double(ricochets) / runs, line);
        std::printf("        hurt by enemies %.1f, by orbs %.1f; boss fight %.0fs\n", double(byEnemies) / runs,
                    double(byOrbs) / runs, reached ? double(fightLen) / reached : 0.0);
        std::printf("        nukes fired %.1f, hit %.1f\n", double(fired) / runs, double(hit) / runs);
        std::fflush(stdout);
    }
    return 0;
}
