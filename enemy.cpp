#include "enemy.h"
#include "character.h"

Size Enemy::ReachSize() const
{
    return parameter_Size;
}


Enemy::Enemy(Size pSize, QGraphicsItem *parameterPar) : QGraphicsPixmapItem(parameterPar)
{
    SelectSize(pSize);
    switch(pSize)
    {
    case Size::big:
    {
        QTimer* pTimer = new QTimer(this);
        connect(pTimer, &QTimer::timeout,this, &Enemy::Action);
        pTimer->start(60);
        break;

    }
    case Size::medium:
    {
        QTimer* pTimer = new QTimer(this);
        connect(pTimer, &QTimer::timeout,this, &Enemy::Action);
        pTimer->start(40);
        break;
    }
    case Size::small:
    {
        QTimer* pTimer = new QTimer(this);
        connect(pTimer, &QTimer::timeout,this, &Enemy::Action);
        pTimer->start(20);
        break;
    }
    case Size::nemesis:
    {
        QTimer* pTimer = new QTimer(this);
        connect(pTimer, &QTimer::timeout,this, &Enemy::ActionBoss);
        pTimer->start(250);
        break;
    }


    }}

void Enemy::SelectSize(Size pSize)
{
    parameter_Size = pSize;

    switch(pSize)
    {
    case Size::big:
    {
        QPixmap oPixmap(":/big.png");
        setPixmap(oPixmap.scaled(QSize(250,250),Qt::KeepAspectRatio));

        break;

    }
    case Size::medium:
    {
        QPixmap oPixmap(":/medium.png");
        setPixmap(oPixmap.scaled(QSize(150,150),Qt::KeepAspectRatio));

        break;
    }
    case Size::small:
    {
        QPixmap oPixmap(":/small.png");
        setPixmap(oPixmap.scaled(QSize(100,100),Qt::KeepAspectRatio));

        break;
    }
    case Size::nemesis:
    {
        QPixmap oPixmap(":/nemesis.png");
        setPixmap(oPixmap.scaled(QSize(300,300),Qt::KeepAspectRatio));

        break;
    }
    }
}


void Enemy::Action()
{
    setPos(x(), y() + 5);

    QList<QGraphicsItem*> Collide = collidingItems();

    for (auto const pItem : Collide)
    {
        if(dynamic_cast<Character*>(pItem))
        {

            emit DecreaseHealthSig();
            setPos(x(), y() -30);

        }

    }
    if (pos().y() > 1080){
        //decrease the health

        emit DecreaseHealthSig();;

        scene()->removeItem(this);
        delete this;
    }
}

void Enemy::ActionBoss()
{   int ok =1;

    if(storedOk ==1)
    {
        setPos(x() - 35 , y() + 10);
        if(pos().x()<100)
        {
            ok =0;
            storedOk = ok ;
        }}
    else
    {
        setPos(x() + 35 , y() + 10);
        if(pos().x() > 1750 )
        {
            ok=1;
            storedOk = ok ;
        }
    }
    QList<QGraphicsItem*> Collide = collidingItems();

    for (auto const pItem : Collide)
    {
        if(dynamic_cast<Character*>(pItem))
        {

            emit GameOverSig();

        }

    }
    if (pos().y() > 1080){
        //decrease the health

        emit GameOverSig();

        scene()->removeItem(this);
        delete this;
    }
}
