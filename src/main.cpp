#include <QApplication>
#include <QTimer>
#include <cstdio>
#include "art/Art.h"
#include "core/Difficulty.h"
#include "core/Game.h"
#include "fx/Sound.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("TheRange");
    app.setOrganizationName("TheRange");

    // --dump-art <dir>: write the placeholder art as PNGs and exit.
    const QStringList args = app.arguments();
    const int dump = args.indexOf("--dump-art");
    if (dump >= 0) {
        const QString dir = dump + 1 < args.size() ? args[dump + 1] : QStringLiteral("art-preview");
        const bool ok = Art::dumpPlaceholders(dir);
        std::printf("%s %s\n", ok ? "Wrote placeholders to" : "Failed writing to", qPrintable(dir));
        return ok ? 0 : 1;
    }

    // --dump-sounds <dir>: write the sound effects as .wav and exit.
    const int sounds = args.indexOf("--dump-sounds");
    if (sounds >= 0) {
        const QString dir = sounds + 1 < args.size() ? args[sounds + 1] : QStringLiteral("sound-preview");
        const bool ok = Sound::dump(dir);
        std::printf("%s %s\n", ok ? "Wrote sounds to" : "Failed writing to", qPrintable(dir));
        return ok ? 0 : 1;
    }

    if (args.contains("--mute"))
        Sound::forceMute();
    Sound::init();
    Game game;
    game.setSkipToBoss(args.contains("--boss"));   // straight to the boss, for testing
    game.setStartWithTutorial(args.contains("--tutorial"));
    const int level = args.indexOf("--level");                // start on a later level, for testing
    if (level >= 0 && level + 1 < args.size())
        game.setStartLevel(args[level + 1].toInt());
    if (args.contains("--autoplay"))                // a bot plays: for demos and testing
        game.setAutoplay(0.85, 1234);
    const int diff = args.indexOf("--difficulty");
    if (diff >= 0 && diff + 1 < args.size())
        game.setDifficulty(difficultyFromKey(args[diff + 1]));
    if (app.arguments().contains("--windowed"))
        game.resize(1280, 720), game.show();
    else
        game.showFullScreen();
    game.start();

    // --shot <file.png> [--shot-at <seconds>]: save a screenshot and exit
    // (used for the README; works with QT_QPA_PLATFORM=offscreen).
    const int shot = args.indexOf("--shot");
    if (shot >= 0 && shot + 1 < args.size()) {
        const int at = args.indexOf("--shot-at");
        const double seconds = at >= 0 && at + 1 < args.size() ? args[at + 1].toDouble() : 8.0;
        const QString file = args[shot + 1];
        QTimer::singleShot(int(seconds * 1000), &app, [&game, file] {
            const bool ok = game.grab().save(file);
            std::printf("%s %s\n", ok ? "Saved" : "Failed saving", qPrintable(file));
            QApplication::quit();
        });
    }

    return app.exec();
}
