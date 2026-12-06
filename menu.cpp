#include "menu.h"
Menu::Menu(QWidget * mainwindow) : QMainWindow(mainwindow)
{


    mainwindow = new QWidget();
    QHBoxLayout* mainlayout = new QHBoxLayout();


    QWidget* MenuWidget1 = new QWidget;
    QVBoxLayout* MenuLayout1 = new QVBoxLayout();

    QPushButton* LastGameInfoBtn = new QPushButton(tr("LastGameInfo"));
    QPushButton* InstructionsBtn = new QPushButton(tr("Instructions"));
    QPushButton* ExitBtn = new QPushButton(tr("Exit"));

    connect(InstructionsBtn,&QPushButton::clicked,this,&Menu::Instructions);
    connect(LastGameInfoBtn,&QPushButton::clicked,this,&Menu::Info);
    connect(ExitBtn, SIGNAL(clicked()), mainwindow, SLOT(close()));

    MenuLayout1->addWidget(LastGameInfoBtn);
    MenuLayout1->addWidget(InstructionsBtn);
    MenuLayout1->addWidget(ExitBtn);

    LastGameInfoBtn->setFixedSize(QSize(100,50));
    InstructionsBtn->setFixedSize(QSize(100,50));
    ExitBtn->setFixedSize(QSize(100,50));

    QWidget* GameWidget = new QWidget;
    QVBoxLayout* GameLayout = new QVBoxLayout;


    Launcher *GameParameter = Launcher::GetInstance(qApp->screens()[0]->size());
    GameParameter->launch();
    GameLayout->addWidget(GameParameter);

    MenuWidget1->setLayout(MenuLayout1);
    GameWidget->setLayout(GameLayout);

    mainlayout->addWidget(MenuWidget1);
    mainlayout->addWidget(GameWidget);

    mainwindow->setLayout(mainlayout);
    mainwindow->setFixedSize(QSize(1920,1080));

    mainwindow->showFullScreen();
    //layout->addWidget(laucher);

}

void Menu::closeApp()
{
    this->close();
}

void Menu::Info()
{
    Scoreboard* score = new Scoreboard();/*
    int scoreP=0;
    int kills =0;
    scoreP = score->ReachScore();
    kills = score->ReachCounterkills();*/

    int array[2] = {};
    array[1] = score->ReachCounterkills();
    array[0] = score->ReachScore();

    QLabel *Labelbox = new QLabel();
    QFont font = Labelbox->font();
    font.setPointSize(16);
    Labelbox->setFont(font);
     Labelbox->setFixedSize(QSize(500,300));
//     Labelbox->setTextFormat();
     Labelbox->setText("----------------------Stats ----------------------  \n\nPoints : "+ tr("%1").arg(score->ReachScore()) +  " \nKills :" + tr("%1").arg(array[1]) );


     Labelbox->showNormal();
     QTimer::singleShot(2000, Labelbox, SLOT(hide()));

}

void Menu::Instructions()
{
    QLabel *Labelbox = new QLabel();
    QFont font = Labelbox->font();
    font.setPointSize(12);
    Labelbox->setFont(font);
     Labelbox->setFixedSize(QSize(650,300));
//     Labelbox->setTextFormat();
     Labelbox->setText("------------------------------------------How to play -------------------------------------  \n"
"\nMovement : W - UP, A - LEFT ,S - DOWN, D- RIGHT "
"\nSHOOT : K - NORMAL, SPACE - NUKE ( WORKS ON BOSS )"
"\nSWITCH : L - SWITCH TYPE OF CHARACTER "
"\n \n                         THE IDEA OF THE GAME : \n\n IS TO DESTROY ENEMYS TILL THE BOSS APPEARS THEN KILL FIGHT \nTO KILL THE BOSS BEFORE YOU LOSE "  );


     Labelbox->showNormal();
     QTimer::singleShot(5000, Labelbox, SLOT(hide()));
}
