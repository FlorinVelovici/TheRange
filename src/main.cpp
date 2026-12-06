#include <QApplication>
#include <cstdio>
#include "art/Art.h"
#include "core/Difficulty.h"
#include "core/Game.h"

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

    Game game;
    game.setSkipToBoss(args.contains("--boss"));   // straight to the boss, for testing
    const int diff = args.indexOf("--difficulty");
    if (diff >= 0 && diff + 1 < args.size())
        game.setDifficulty(difficultyFromKey(args[diff + 1]));
    if (app.arguments().contains("--windowed"))
        game.resize(1280, 720), game.show();
    else
        game.showFullScreen();
    game.start();

    return app.exec();
}
