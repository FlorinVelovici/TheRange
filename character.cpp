#include "character.h"


Character::Character(Types pType, QGraphicsItem *pParent) : QGraphicsPixmapItem(pParent)
{
    PutType(pType);
}

void Character::PutType(Types pType)
{
    parameter_Type= pType;

    switch(pType)
    {
    case Types::bomber:
    {
        QPixmap oPixmap(":/bomber.png");
        setPixmap(oPixmap.scaled(QSize(200,200),Qt::KeepAspectRatio));
        break;
    }
    case Types::speeder:
    {
        QPixmap oPixmap(":/speeder.png");
        setPixmap(oPixmap.scaled(QSize(100,100),Qt::KeepAspectRatio));
        break;
    }

    case Types::destroyer:
    {
        QPixmap oPixmap(":/destroyer.png");
        setPixmap(oPixmap.scaled(QSize(250,250),Qt::KeepAspectRatio));
        break;
    }
    default:
    {

        QPixmap oPixmap(":/speeder.png");
        setPixmap(oPixmap.scaled(QSize(100,100),Qt::KeepAspectRatio));

        parameter_Type = Types::speeder;

    }

    }
}

Types Character::ReachType() const
{
    return parameter_Type;
}



void Character::aim()
{

    Aim* Aiming = new Aim(parameter_Type);

    connect(Aiming, &Aim::IncreseScoreSig, this, &Character::IncreaseScoreSig);
    Aiming->setPos(x()+28, y()-31);
    scene()->addItem(Aiming);


}
void Character::nukeBoss()
{

    Aim* Aiming = new Aim(Types::nemesis);

    connect(Aiming, &Aim::IncreseScoreSig, this, &Character::IncreaseScoreSig);
    connect(Aiming, &Aim::DecreaseBossHealth, this, &Character::DecreaseBossHealth);
    Aiming->setPos(x()+28, y()-31);
    scene()->addItem(Aiming);


}
