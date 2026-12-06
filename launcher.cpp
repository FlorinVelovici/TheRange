#include "launcher.h"

Launcher *Launcher::launcher = nullptr;

Launcher::Launcher(QSize ScreenSizeParameter, QWidget *pWidget): QGraphicsView(pWidget), m_oScreenSize(ScreenSizeParameter)
{

    QGraphicsScene * pScene = new QGraphicsScene();
    setScene(pScene);

    pScene -> setSceneRect(0,0,1800,m_oScreenSize.height());

    setBackgroundBrush(QBrush(QImage(":/backgro22.png")));
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setCursor(Qt::PointingHandCursor);
    setStyleSheet("border-style:none");

}

void Launcher::launch()
{
    scene()->clear();


    pCharacter = new Character(Types::speeder);
    pCharacter->setPos(m_oScreenSize.width() / 2, m_oScreenSize.height() - 3 * CharacterSize.height());
    pCharacter->setFlag(QGraphicsItem::ItemIsFocusable);
    pCharacter->setFocus();
    scene()->addItem(pCharacter);

    connect(pCharacter, &Character::IncreaseScoreSig,this,&Launcher::ActiveIncreseScore);
    connect(pCharacter, &Character::DecreaseBossHealth,this, &Launcher::ActiveDecreaseBossHealth);

    Score = new Scoreboard();
    scene() ->addItem(Score);
    QTimer* pTimer = new QTimer(this);
    QTimer* dTimer = new QTimer(this);
    connect(pTimer, &QTimer::timeout, this, &Launcher::ActiveCEnemy);

    connect(dTimer, &QTimer::timeout, this, &Launcher::ActiveBossEnemy);

    dTimer->start(3000);
    pTimer->start(2000);

    Score->Restart();
}

Launcher *Launcher::GetInstance(QSize ScreenSizeParameter, QWidget *pWidget)
{
    if(launcher == nullptr)
    {
        launcher = new Launcher(ScreenSizeParameter,pWidget);
    }
    return launcher;
}

void Launcher::Points()
{
    if(Score->ReachHealth() <= 0)
    {
        ActiveGameOver();

    }
}

void Launcher::BossHealth()
{
    if(Score->ReachBossHealth() == 0)
    {

        ActiveGameWin();
    }
}

void Launcher::ActiveBossEnemy()
{
    int nPos = rand() % 1550;
    int size = 3;

    if((Score->ReachScore()+4)  % 52 == 0)
    {
        Enemy * EnemyParameter = new Enemy(static_cast<Size>(size++));

        EnemyParameter->setPos(nPos,0);

        scene()->addItem(EnemyParameter);
        connect(EnemyParameter, &Enemy::DecreaseHealthSig,this, &Launcher::ActiveDecreaseHealth);
        connect(EnemyParameter, &Enemy::GameOverSig,this, &Launcher::ActiveGameOver);

    }
}

void Launcher::ActiveCEnemy()
{

    int size;
    int nPos ;

    nPos = rand() %1500;
    size = rand() % 3;

    Enemy * EnemyParameter = new Enemy(static_cast<Size>(size));

    EnemyParameter->setPos(nPos,0);

    scene()->addItem(EnemyParameter);
    connect(EnemyParameter, &Enemy::DecreaseHealthSig,this, &Launcher::ActiveDecreaseHealth);
    connect(EnemyParameter, &Enemy::GameOverSig,this, &Launcher::ActiveGameOver);




}

void Launcher::ActiveIncreseScore()
{
    Score->ScoreInc();

    Points();
}


void Launcher::ActiveDecreaseHealth()
{

    Score->HealthDec();
    Points();
}

void Launcher::ActiveDecreaseBossHealth()
{
    Score->BossHealthDec();
    BossHealth();
}

void Launcher::ActiveGameOver()
{
    close();

}

void Launcher::ActiveGameWin()
{

    close();
}



void Launcher::keyPressEvent(QKeyEvent *pEvent)
{


    if(pCharacter == nullptr)
    {
        return;
    }
    switch(pEvent->key())
    {
    case Qt::Key_A:
    {

        if(pCharacter ->pos().x() > 0)
        {

            pCharacter->setPos(pCharacter->x() - 45 , pCharacter->y() );
            break;

        }
    }

    case Qt::Key_D:
    {


        if((pCharacter ->pos().x() + CharacterSize.width()) <m_oScreenSize.width())
        {
            pCharacter->setPos(pCharacter->x() + 45 , pCharacter->y() );
            break;
        }
    }

    case Qt::Key_W:
    {
        if(pCharacter ->pos().y() >750 )
        {
            pCharacter->setPos(pCharacter->x() , pCharacter->y() - 30);
            break;
        }
    }
    case Qt::Key_S:
    {
        if(pCharacter ->pos().y() < m_oScreenSize.height())
        {
            pCharacter->setPos(pCharacter->x() , pCharacter->y() +30);
            break;
        }
    }
    case Qt::Key_K:
    {
        int pTypes = static_cast<int>(pCharacter->ReachType());

        pCharacter->PutType(static_cast<Types>(++pTypes));
        break;

    }
    case Qt::Key_L:
    {

        pCharacter->aim();
        break;


    }case Qt::Key_Space:
    {

        pCharacter->nukeBoss();
        break;


    }
    }}


