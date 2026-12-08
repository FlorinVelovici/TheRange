#pragma once
#include <QList>
#include <QColor>
#include <QString>
#include "core/Types.h"

class QGraphicsScene;
class QGraphicsSimpleTextItem;
class QGraphicsPixmapItem;
class QGraphicsRectItem;
class QGraphicsItem;
class QGraphicsItemGroup;
class Player;
struct Score;

// Score, health and the current character, with the enemy it can destroy.
class Hud
{
public:
    explicit Hud(QGraphicsScene *scene);

    void reset(int maxHealth, const QString &modeName, bool touch = false);   // at the start of a run
    void setVisible(bool on);                             // hidden in the menus

    void update(const Player &player, const Score &score);

    // Boss fight: health in segments (one per nuke) and how close it is
    // to the line. Hidden while bossMaxHp is 0.
    void updateBoss(int bossHp, int bossMaxHp, double descent01);
    void setBossName(const QString &name);
    // Nukes ready and the charge towards the next one. Hidden if !visible.
    void updateNuke(bool visible, int nukes, double charge01, const QString &key = "SHIFT");
    // Big centred text ("BOSS INCOMING", "VICTORY", ...). Empty hides it.
    void banner(const QString &title, const QString &subtitle = {}, const QColor &color = Qt::white);
    // Smaller text at the top (tutorial). Empty hides it.
    void tip(const QString &title, const QString &subtitle = {}, const QColor &color = Qt::white);
    // A line just above the character card ("wrong character" help). Empty hides it.
    void hint(const QString &text, const QColor &color = Qt::white);
    // Running power-ups ("SHIELD 8s   RAPID 3s"), under the combo.
    void powers(const QString &text);
    // Wave levels: "LEVEL 3  12 / 20" and a bar, top centre. Empty hides it.
    void progress(const QString &text, double fraction01 = 0);
    // Overheat: the heat of each character's gun (0..1), over the card.
    // Hidden unless `visible`.
    void heat(bool visible, const double heat01[3], const bool overheated[3], int current);

private:
    template <typename T>
    T *own(T *item);   // puts a scene item in the HUD group

    QGraphicsScene *m_scene;
    QGraphicsItemGroup *m_root;
    QGraphicsSimpleTextItem *m_score;
    QGraphicsSimpleTextItem *m_mode;
    QGraphicsSimpleTextItem *m_combo;
    QGraphicsRectItem *m_comboBar;
    QList<QGraphicsRectItem *> m_chainPips;   // colour chain: kills towards the next
    QGraphicsSimpleTextItem *m_chainText;
    int m_shownCombo = -1;
    QList<QGraphicsRectItem *> m_pips;
    QGraphicsRectItem *m_card;
    QGraphicsSimpleTextItem *m_ship;
    QGraphicsSimpleTextItem *m_target;
    QGraphicsPixmapItem *m_targetIcon;
    int m_shownShip = -1;

    QGraphicsSimpleTextItem *m_bossName;
    QGraphicsRectItem *m_bossFrame;
    QList<QGraphicsRectItem *> m_bossSegments;
    QGraphicsRectItem *m_descentBack;
    QGraphicsRectItem *m_descent;
    QGraphicsRectItem *m_nukeCard;
    QGraphicsSimpleTextItem *m_nukeText;
    QGraphicsRectItem *m_nukeBarBack;
    QGraphicsRectItem *m_nukeBar;
    QGraphicsSimpleTextItem *m_bannerTitle;
    QGraphicsSimpleTextItem *m_bannerSub;
    QGraphicsRectItem *m_tipBack;
    QGraphicsSimpleTextItem *m_tipTitle;
    QGraphicsSimpleTextItem *m_tipSub;
    QGraphicsRectItem *m_hintBack;
    QGraphicsSimpleTextItem *m_hint;
    QGraphicsSimpleTextItem *m_powers;
    QGraphicsSimpleTextItem *m_progress;
    QGraphicsRectItem *m_progressBack;
    QGraphicsRectItem *m_progressBar;
    QList<QGraphicsRectItem *> m_heatBacks;
    QList<QGraphicsRectItem *> m_heatBars;
    QGraphicsSimpleTextItem *m_heatText;
};
