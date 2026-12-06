#include <QApplication>
#include "core/Game.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("TheRange");
    app.setOrganizationName("TheRange");

    Game game;
    if (app.arguments().contains("--windowed"))
        game.resize(1280, 720), game.show();
    else
        game.showFullScreen();
    game.start();

    return app.exec();
}
