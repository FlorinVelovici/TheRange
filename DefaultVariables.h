#ifndef DEFAULTVARIABLES_H
#define DEFAULTVARIABLES_H
#include<QGraphicsScene>
#include<QTimer>
#include<QSize>
#include<QGraphicsPixmapItem>
#include <QGraphicsTextItem>
#include<QMessageBox>

enum class Types{

    speeder, bomber , destroyer, nemesis

};

enum class Size{

    big ,medium ,small, nemesis
};


QSize const CharacterSize = QSize(75,75);
int const gMissleSpeed = 5;
int const BombBossMissleSpeed = 3;
//int const gEnemySpeed = 50;
int const gHealth = 3;


#endif // DEFAULTVARIABLES_H
