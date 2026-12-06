
#include <QApplication>
#include <QScreen>
#include "launcher.h"
#include "menu.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    Menu menu;

    return a.exec();
}
