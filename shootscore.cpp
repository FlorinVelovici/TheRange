#include "shootscore.h"

Aim::Aim(Types pType, QGraphicsItem *pParent): QGraphicsPixmapItem(pParent)
{
    PutType(pType);
    switch (pType) {
    case::Types::nemesis:
    {
        QTimer* pTimer = new QTimer(this);
        connect(pTimer, &QTimer::timeout,this, &Aim::ActionBoss);
        pTimer->start(BombBossMissleSpeed);
    }
    default:
        QTimer* pTimer = new QTimer(this);
        connect(pTimer, &QTimer::timeout,this, &Aim::Action);
        pTimer->start(gMissleSpeed);

    }


}

void Aim::PutType(Types pType)
{
    parameter_Type = pType;
    switch(pType)
    {
    case Types::bomber:
    {
        QPixmap oPixmap(":/bomberbullet.png");
        setPixmap(oPixmap.scaled(QSize(100,100),Qt::KeepAspectRatio));
        break;
    }
    case Types::speeder:
    {
        QPixmap oPixmap(":/speederbullet.png");
        setPixmap(oPixmap.scaled(QSize(75,75),Qt::KeepAspectRatio));
        break;
    }

    case Types::destroyer:
    {
        QPixmap oPixmap(":/destroyerbullet.png");
        setPixmap(oPixmap.scaled(QSize(200,200),Qt::KeepAspectRatio));
        break;
    }
    case Types::nemesis:
    {
        QPixmap oPixmap(":/nemesisbullet.png");
        setPixmap(oPixmap.scaled(QSize(150,150),Qt::KeepAspectRatio));
        break;
    }

    }
}

Types Aim::ReachType() const
{
    return parameter_Type;
}

void Aim::Action()
{
    QList<QGraphicsItem*> Colliding = collidingItems();
    for (auto const pItem : Colliding)
    {
        Enemy* pEnemy = dynamic_cast<Enemy*>(pItem);
        if(pEnemy != nullptr)
        {
            if(pEnemy->ReachSize() != Size::nemesis)
            {
                scene()->removeItem(pEnemy);
                scene()->removeItem(this);
                emit IncreseScoreSig();
                delete pEnemy;
                delete this;
            }
            else
            {
                scene()->removeItem(this);
                delete this;
            }
            return;
        }
    }
    setPos(x(),y()-10);
    if(pos().y() < 0)
    {
        scene()->removeItem(this);
        delete this;
    }
}

void Aim::ActionBoss()
{
    QList<QGraphicsItem*> Collide = collidingItems();

    for (auto const pItem : Collide)
    {
        Enemy* BEnemy = dynamic_cast<Enemy*>(pItem);
        if(BEnemy != nullptr)
        {

            if(BEnemy->ReachSize() == Size::nemesis)
            {
                emit DecreaseBossHealth();
                scene()->removeItem(this);
                delete this;

            }
            return;
        }
    }
    setPos(x(),y()-10);
    if(pos().y() < 0)
    {
        scene()->removeItem(this);
        delete this;
    }
}



Scoreboard::Scoreboard(QGraphicsItem *pParent) : QGraphicsTextItem(pParent)
{
    setPlainText(QString( QString("Score :" + QString::number(InitialScore))+ "\n" +
                          QString("Health :" + QString::number(InitialHealth))));
    setDefaultTextColor(Qt::cyan);
    setFont(QFont("System", 55));

}

void Scoreboard::ScoreInc()
{
    InitialScore += 4;


    initialKills += 1;
    stats[0] = InitialScore;
    stats[1] = initialKills;
//     Labelbox->setTextFormat();
//    QMessageBox msg;
//    msg.setText(" "+ tr("%1").arg(stats[0]) +" " + tr("%1").arg(stats[1]) );
//    msg.show();


    setPlainText(QString( QString("Score :" + QString::number(InitialScore))+ "\n" +
                          QString("Health :" + QString::number(InitialHealth))+ "\n" +
                          QString("Counter :" + QString::number(initialKills))));

}


void Scoreboard::HealthDec()
{

    InitialHealth --;
    setPlainText(QString( QString("Score :" + QString::number(InitialScore))+ "\n" +
                          QString("Health :" + QString::number(InitialHealth))));
}

void Scoreboard::BossHealthDec()
{
    InitialBossHealth -=5 ;
    setPlainText(QString( QString("Score :" + QString::number(InitialScore))+ "\n" +
                          QString("Health :" + QString::number(InitialHealth))) + '\n'+
                 QString("BOSS HEALTH :" + QString::number(InitialBossHealth)));


}


int Scoreboard::ReachCounterkills()
{
    return initialKills;
}

int Scoreboard::ReachBossHealth()
{
    return InitialBossHealth;
}

int Scoreboard::ReachHealth()
{
    return InitialHealth;
}

int Scoreboard::ReachScore()
{
    return InitialScore;
}



int *Scoreboard::ReachStats()
{
    return stats;
}



void Scoreboard::Restart()
{
    InitialScore=0;
    InitialHealth = gHealth;

    setPlainText(QString( QString("Score :" + QString::number(InitialScore))+ "\n" +
                          QString("Health :" + QString::number(InitialHealth))));
}
