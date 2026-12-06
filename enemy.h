#ifndef ENEMY_H
#define ENEMY_H

#include<QGraphicsPixmapItem>
#include<QGraphicsSimpleTextItem>
#include<QGraphicsItem>
#include<QKeyEvent>
#include<QGraphicsScene>
#include<QTimer>
#include"DefaultVariables.h"

class Enemy :  public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    int storedOk=1;
    Size ReachSize() const;
    Enemy(Size pSize, QGraphicsItem * pParent = nullptr);
    void SelectSize(Size pSize);
private:
    Size parameter_Size;

signals:
    void DecreaseHealthSig();
    void GameOverSig();
public slots:
    void Action();
    void ActionBoss();

};

#endif // ENEMY_H
