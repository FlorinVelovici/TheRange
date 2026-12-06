#ifndef CHARACTER_H
#define CHARACTER_H
#include<QGraphicsPixmapItem>
#include<QGraphicsSimpleTextItem>
#include<QGraphicsItem>
#include<QKeyEvent>
#include"DefaultVariables.h"
#include"shootscore.h"


class Character : public  QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    void PutType(Types pType);
    Types ReachType() const;
    Character(Types pType, QGraphicsItem * pParent = nullptr);
    void aim();
    void nukeBoss();

private:
    Types parameter_Type;
signals:
    void IncreaseScoreSig();
    void DecreaseBossHealth();



};

#endif // CHARACTER_H
