#include <QApplication>
#include <QTimer>
#include <QGuiApplication>
#include <QSettings>
#include <QDir>
#ifdef Q_OS_ANDROID
#include <QFont>
#include <QFontDatabase>
#endif
#include <memory>
#include <cstdio>
#include "art/Art.h"
#include "core/Difficulty.h"
#include "core/Game.h"
#include "fx/Sound.h"
#include "net/OnlineScores.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("TheRange");
    app.setOrganizationName("TheRange");
#ifdef Q_OS_ANDROID
    for (const char *file : {"LiberationSans-Regular", "LiberationSans-Bold", "LiberationMono-Regular"})
        QFontDatabase::addApplicationFont(QString(":/fonts/%1.ttf").arg(file));
    QFont::insertSubstitution("sans-serif", "Liberation Sans");
    QFont::insertSubstitution("monospace", "Liberation Mono");
    app.setFont(QFont("Liberation Sans"));
#endif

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
    // The real leaderboard server, for normal games only: the browser tests
    // (?test) stay offline or bring their own (?api=), and a bot or a run
    // started on a chosen level (--autoplay, --level, --boss) must not reach
    // the boards.
    if (!args.contains("--test") && !args.contains("--autoplay") && !args.contains("--level")
        && !args.contains("--boss"))
        OnlineScores::goLive();
    Game game;
    game.setSkipToBoss(args.contains("--boss"));   // straight to the boss, for testing
    game.setStartWithTutorial(args.contains("--tutorial"));
    game.setOpenLevels(args.contains("--levels"));      // open the level select
    if (args.contains("--touch"))                   // show the touch controls (testing on a desktop)
        game.setTouchMode(true);
    const int level = args.indexOf("--level");                // start on a later level, for testing
    if (level >= 0 && level + 1 < args.size())
        game.setStartLevel(args[level + 1].toInt());
    if (args.contains("--autoplay"))                // a bot plays: for demos and testing
        game.setAutoplay(0.85, 1234);
    const int diff = args.indexOf("--difficulty");
    if (diff >= 0 && diff + 1 < args.size())
        game.setDifficulty(difficultyFromKey(args[diff + 1]));
    if (QGuiApplication::platformName() != "offscreen" && !args.contains("--no-vsync"))
        game.useVsync();
    // Fullscreen unless --windowed, or F11 last turned it off.
    const bool full = !args.contains("--windowed") && QSettings().value("fullscreen", true).toBool();
    if (full)
        game.showFullScreen();
    else
        game.resize(1280, 720), game.show();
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

    // --record <dir> [--record-seconds <s>]: save frames at 20 FPS and exit
    // (turned into the README animation with ffmpeg).
    const int rec = args.indexOf("--record");
    if (rec >= 0 && rec + 1 < args.size()) {
        const int len = args.indexOf("--record-seconds");
        const double seconds = len >= 0 && len + 1 < args.size() ? args[len + 1].toDouble() : 8.0;
        const QString dir = args[rec + 1];
        QDir().mkpath(dir);
        auto *timer = new QTimer(&app);
        auto frame = std::make_shared<int>(0);
        QObject::connect(timer, &QTimer::timeout, &app, [&game, dir, frame, seconds] {
            game.grab().save(QString("%1/frame_%2.png").arg(dir).arg(*frame, 4, 10, QChar('0')));
            if (++*frame >= seconds * 20)
                QApplication::quit();
        });
        timer->start(50);
    }

    return app.exec();
}
