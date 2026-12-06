#ifndef LAUNCHER_H
#define LAUNCHER_H

#include "character.h"
#include"enemy.h"
#include"shootscore.h"
#include <QPointer>
#include <QGraphicsView>
#include <QKeyEvent>
#include <QTimer>
#include<QLabel>
#include<QGraphicsItem>

class Launcher :  public QGraphicsView
{

    Q_OBJECT
public:


    void Points();
    void BossHealth();
    void launch();
private:
    Launcher(QSize ScreenSizeParameter, QWidget* pWidget= nullptr);
    Character * pCharacter = nullptr;
    Scoreboard* Score = nullptr;
    QSize   m_oScreenSize;
    static Launcher* launcher;
public:
    static Launcher *GetInstance(QSize ScreenSizeParameter, QWidget* pWidget= nullptr);
    void ActiveBossEnemy();
    void ActiveCEnemy();
    void ActiveIncreseScore();
    void ActiveDecreaseHealth();
    void ActiveDecreaseBossHealth();
    void ActiveGameOver();
    void ActiveGameWin();
    void ActiveCounterKils();


protected:
    void keyPressEvent(QKeyEvent* pEvent) override;

};

#endif // LAUNCHER_H
