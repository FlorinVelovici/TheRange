#ifndef SHOOTSCORE_H
#define SHOOTSCORE_H

#include"DefaultVariables.h"
#include"enemy.h"
#include<QGraphicsPixmapItem>
#include<QGraphicsSimpleTextItem>
#include<QGraphicsItem>
#include<QKeyEvent>



class Aim :  public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    Aim(Types pType, QGraphicsItem * pParent = nullptr);
    void PutType(Types pType);
    Types ReachType() const;
private:
    Types parameter_Type;
signals:
    void IncreseScoreSig();
    void DecreaseScoreSig();
    void DecreaseBossHealth();
public slots:
    void Action();
    void ActionBoss();

};

class Scoreboard : public QGraphicsTextItem
{
public:
    Scoreboard(QGraphicsItem *pParent = nullptr);
    void ScoreInc();
    void HealthDec();
    void BossHealthDec();
    int ReachCounterkills();
    int ReachBossHealth();
    int ReachHealth();
    int ReachScore();

    int *ReachStats();
    int ReachTimePlayed();
    void Timeplayed();

    void Restart();
private:
    int *stats = new int[2];
    int InitialHealth= gHealth;
    int InitialScore= 0;
    int InitialBossHealth = 50 ;
    int initialKills = 0;

};

#endif // SHOOTSCORE_H
