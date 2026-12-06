#ifndef MENU_H
#define MENU_H
#include <QApplication>
#include"launcher.h"
#include <QWidget>
#include <QMainWindow>
#include <QScreen>
#include <QLayout>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QPointer>
#include <QGraphicsView>
#include <QKeyEvent>
#include <QTimer>
class Menu : public QMainWindow
{
    //Q_OBJECT
public:
    explicit Menu(QWidget *pParent =nullptr);
private slots:
    void closeApp();
    void Info();
    void Instructions();
private:
    QVBoxLayout* layout;
    Launcher *launcher;
};

#endif // MENU_H
