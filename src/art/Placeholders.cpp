#include "art/Placeholders.h"
#include "art/PixelArt.h"
#include "art/Icons.h"
#include "art/Skins.h"
#include <QRegularExpression>
#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtMath>
#include <functional>

namespace {

// One colour per ship; each enemy wears the colour of the ship that kills it.
const QColor kSpeeder(54, 214, 255);
const QColor kBomber(224, 76, 255);
const QColor kDestroyer(255, 154, 46);
const QColor kBoss(230, 40, 70);
const QColor kInk(26, 16, 32);       // outlines


QPixmap canvas(int w, int h, const std::function<void(QPainter &)> &paint)
{
    QPixmap pm(w, h);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    paint(p);
    return pm;
}

void glow(QPainter &p, QPointF c, double r, const QColor &col)
{
    QRadialGradient g(c, r);
    QColor a = col; a.setAlpha(200);
    QColor b = col; b.setAlpha(0);
    g.setColorAt(0, a);
    g.setColorAt(1, b);
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    p.drawEllipse(c, r, r);
}

// ---- Player characters: pixel art, 64x64 drawn at 4x, facing right -----
// Painted at low resolution without antialiasing, outlined one pixel wide,
// then scaled up with hard edges: the look of the 2019 sprites, with art of our own.

using PixelArt::pixelArt;

QPixmap pixelArt(const std::function<void(QPainter &)> &paint) { return pixelArt(64, 4, paint); }

using PixelArt::px;
using PixelArt::poly;
using PixelArt::oval;

const QColor kSkin(238, 186, 146), kSkinDark(196, 136, 104);
const QColor kMetal(150, 156, 172), kMetalDark(84, 88, 108), kGun(58, 60, 78);
const QColor kBone(244, 230, 206), kBoneDark(196, 176, 150);

// Walk frames: -1 is standing still, 0..3 one cycle of two steps.
enum class Leg { Back, Mid, Fwd };

// A courier: white hair, goggles, a cyan scarf streaming behind, a light pistol.
QPixmap speeder(int frame = -1)
{
    return pixelArt([frame](QPainter &p) {
        const QColor suit(44, 50, 84), suitLit(70, 80, 126), cyan = kSpeeder, cyanDk = kSpeeder.darker(150);
        auto leg = [&](Leg pose, int dx, const QColor &c) {
            switch (pose) {
            case Leg::Back:
                px(p, 26 + dx, 36, 31 + dx, 44, c); px(p, 22 + dx, 44, 27 + dx, 51, c);
                px(p, 15 + dx, 50, 24 + dx, 54, kMetal); px(p, 15 + dx, 53, 24 + dx, 54, cyanDk);
                break;
            case Leg::Mid:
                px(p, 28 + dx, 36, 32 + dx, 53, c);
                px(p, 27 + dx, 54, 36 + dx, 58, kMetal); px(p, 27 + dx, 57, 36 + dx, 58, cyanDk);
                break;
            case Leg::Fwd:
                px(p, 32 + dx, 37, 37 + dx, 45, c); px(p, 36 + dx, 45, 41 + dx, 53, c);
                px(p, 36 + dx, 54, 46 + dx, 58, kMetal); px(p, 36 + dx, 57, 46 + dx, 58, cyanDk);
                break;
            }
        };
        const bool b = frame == 2;
        const bool mid = frame == -1 || frame == 1 || frame == 3;
        // scarf, trailing (it flutters with the stride)
        const int f = frame == 1 || frame == 3 ? 1 : 0;
        px(p, 20, 18, 28, 20, cyan);  px(p, 12, 20 - f, 21, 22 - f, cyan);  px(p, 6, 22 + f, 13, 23 + f, cyan);
        px(p, 20, 20, 28, 20, cyanDk); px(p, 12, 22 - f, 21, 22 - f, cyanDk);
        px(p, 2, 23 - f, 7, 24 - f, cyanDk);
        // back leg
        leg(mid ? Leg::Mid : b ? Leg::Fwd : Leg::Back, mid ? -3 : 0, suit);
        // back arm
        px(p, 24, 21, 27, 31, suit);  px(p, 24, 31, 27, 33, kSkinDark);
        // torso
        px(p, 26, 19, 38, 35, suitLit);
        px(p, 26, 19, 28, 35, suit);
        poly(p, {{29, 19}, {33, 19}, {38, 30}, {38, 34}}, cyan);           // diagonal stripe
        px(p, 26, 34, 38, 36, kGun);  px(p, 31, 34, 33, 36, kMetal);       // belt
        // front leg
        leg(mid ? Leg::Mid : b ? Leg::Back : Leg::Fwd, mid ? 2 : 0, suitLit);
        // head
        px(p, 29, 6, 39, 17, kSkin);  px(p, 29, 14, 32, 17, kSkinDark);
        px(p, 37, 15, 39, 15, kSkinDark);                                  // mouth line
        // hair: spikes swept back
        px(p, 28, 3, 39, 8, QColor(236, 240, 250));
        poly(p, {{28, 3}, {20, 4}, {28, 9}}, QColor(236, 240, 250));
        poly(p, {{28, 7}, {22, 11}, {29, 12}}, QColor(200, 208, 228));
        px(p, 34, 2, 37, 3, QColor(236, 240, 250));
        px(p, 28, 8, 29, 13, QColor(200, 208, 228));
        // goggles
        px(p, 28, 9, 40, 11, kGun);  px(p, 34, 9, 39, 11, cyan);  px(p, 37, 9, 38, 9, Qt::white);
        // front arm and pistol
        px(p, 35, 21, 45, 24, suitLit); px(p, 35, 24, 45, 24, suit);
        px(p, 45, 21, 47, 24, kSkin);
        px(p, 46, 18, 56, 22, kMetal);  px(p, 46, 18, 56, 18, Qt::white);
        px(p, 47, 23, 49, 26, kGun);    px(p, 55, 19, 57, 21, cyan);
    });
}

// An alchemist in a magenta hood: eyes glowing in the dark, a lit bomb in hand.
QPixmap bomber(int frame = -1)
{
    return pixelArt([frame](QPainter &p) {
        const QColor robe = kBomber.darker(125), robeLit = kBomber, robeDk = kBomber.darker(190);
        const QColor leather(120, 76, 50), leatherDk(84, 52, 36), gold(250, 200, 70);
        // satchel of bombs on the back
        px(p, 12, 26, 22, 40, leather);  px(p, 12, 36, 22, 40, leatherDk);
        oval(p, 13, 20, 8, 8, kGun);  px(p, 15, 21, 16, 22, kMetal);
        // boots under the robe: one lifts and swings with each step
        const int backLift = frame == 0 ? 3 : 0, frontLift = frame == 2 ? 3 : 0;
        px(p, 22 - backLift, 57 - backLift, 29 - backLift, 60 - backLift, kGun);
        px(p, 35 + frontLift, 57 - frontLift, 43 + frontLift, 60 - frontLift, kGun);
        // robe, flaring out; the hem sways
        const int sway = frame == 0 ? -1 : frame == 2 ? 1 : 0;
        poly(p, {{24, 20}, {40, 20}, {47 + sway, 56}, {17 + sway, 56}}, robe);
        poly(p, {{32, 20}, {40, 20}, {47 + sway, 56}, {36 + sway, 56}}, robeLit);
        poly(p, {{24, 20}, {27, 20}, {22 + sway, 56}, {17 + sway, 56}}, robeDk);
        px(p, 17 + sway, 54, 47 + sway, 56, robeDk);                       // hem
        // belt with buckle, bandolier of vials
        px(p, 21, 37, 44, 39, leatherDk); px(p, 31, 37, 34, 39, gold);
        poly(p, {{26, 21}, {29, 21}, {42, 36}, {39, 36}}, leather);
        px(p, 29, 24, 30, 26, QColor(120, 240, 140)); px(p, 33, 28, 34, 30, QColor(255, 220, 90));
        px(p, 37, 32, 38, 34, QColor(120, 220, 255));
        // hood, with its tip falling back
        oval(p, 22, 3, 21, 21, robe);
        poly(p, {{24, 6}, {14, 12}, {16, 14}, {26, 12}}, robe);
        oval(p, 30, 4, 12, 10, robeLit);
        oval(p, 30, 9, 12, 12, QColor(22, 12, 30));                        // face in shadow
        px(p, 33, 13, 34, 14, gold);  px(p, 38, 13, 39, 14, gold);          // eyes
        px(p, 33, 13, 33, 13, Qt::white); px(p, 38, 13, 38, 13, Qt::white);
        // front sleeve and hand holding the bomb
        poly(p, {{36, 23}, {46, 27}, {46, 32}, {35, 30}}, robeLit);
        px(p, 45, 28, 47, 31, kSkinDark);
        oval(p, 46, 24, 13, 13, kGun);
        px(p, 49, 26, 51, 27, kMetal);                                     // shine
        px(p, 52, 21, 53, 24, leather);                                    // fuse
        px(p, 53, 18, 55, 20, QColor(255, 170, 40)); px(p, 54, 17, 54, 17, QColor(255, 250, 180));
        px(p, 56, 17, 56, 17, QColor(255, 120, 40)); px(p, 51, 17, 51, 17, QColor(255, 120, 40));
    });
}

// A heavy walker mech: missile pod on the shoulder, a cannon for an arm.
QPixmap destroyer(int frame = -1)
{
    return pixelArt([frame](QPainter &p) {
        const QColor o = kDestroyer, oLit = kDestroyer.lighter(125), oDk = kDestroyer.darker(150);
        // It stomps: one foot lifts at a time.
        const int b = frame == 0 ? 3 : 0, f = frame == 2 ? 3 : 0;
        // back leg
        px(p, 18, 40 - b, 26, 48 - b, oDk);   px(p, 17, 48 - b, 27, 55 - b, kMetalDark);
        px(p, 13, 55 - b, 29, 60 - b, kGun);
        // missile pod
        px(p, 7, 10, 21, 26, kMetal);  px(p, 7, 22, 21, 26, kMetalDark);
        for (int i = 0; i < 3; ++i) { px(p, 9 + i * 4, 13, 11 + i * 4, 15, kGun); px(p, 9 + i * 4, 17, 11 + i * 4, 19, kGun); }
        px(p, 7, 10, 21, 10, Qt::white);
        // hull
        px(p, 16, 18, 44, 41, o);
        px(p, 16, 18, 44, 20, oLit);  px(p, 16, 36, 44, 41, oDk);  px(p, 16, 18, 18, 41, oDk);
        px(p, 22, 24, 34, 24, oDk);   px(p, 28, 24, 28, 35, oDk);      // panel lines
        for (int i = 0; i < 4; ++i) px(p, 20 + i * 6, 38, 22 + i * 6, 40, kGun);   // vents
        px(p, 31, 27, 35, 31, QColor(255, 236, 190)); px(p, 32, 28, 33, 29, Qt::white);   // core
        // cockpit
        px(p, 25, 7, 40, 18, oLit);   px(p, 25, 15, 40, 18, o);
        px(p, 31, 10, 41, 13, kGun);  px(p, 34, 11, 40, 12, QColor(255, 80, 60)); px(p, 38, 11, 39, 11, QColor(255, 220, 200));
        px(p, 28, 2, 29, 7, kMetalDark); px(p, 27, 1, 30, 2, QColor(255, 80, 60));   // antenna
        // front leg
        px(p, 32, 42 - f, 41, 49 - f, o);     px(p, 32, 42 - f, 33, 49 - f, oDk);
        px(p, 31, 49 - f, 42, 55 - f, kMetal); px(p, 31, 49 - f, 42, 49 - f, Qt::white);
        px(p, 30, 55 - f, 48, 60 - f, kGun);  px(p, 44, 55 - f, 48, 57 - f, kMetalDark);
        // cannon arm
        px(p, 40, 22, 48, 32, oDk);   px(p, 41, 22, 47, 24, o);
        px(p, 44, 25, 61, 35, kGun);  px(p, 44, 25, 61, 26, kMetalDark);
        px(p, 48, 28, 58, 29, kMetalDark); px(p, 48, 32, 58, 33, kMetalDark);
        px(p, 59, 27, 62, 34, kMetal); px(p, 61, 29, 62, 31, QColor(255, 170, 60));   // muzzle
    });
}

// ---- Enemies: pixel art too, 32x32 at 8x --------------------------------

// A spiky little eye, fast and twitchy.
QPixmap smallEnemy()
{
    return pixelArt(32, 8, [](QPainter &p) {
        const QColor c = kSpeeder.darker(115), lit = kSpeeder, dk = kSpeeder.darker(170);
        QPolygon spikes;
        for (int i = 0; i < 16; ++i) {
            const double a = i * M_PI / 8 + M_PI / 16;
            const double r = (i % 2 == 0) ? 14.5 : 9.0;
            spikes << QPoint(qRound(16 + qCos(a) * r), qRound(16 + qSin(a) * r));
        }
        p.setBrush(dk);
        p.drawPolygon(spikes);
        oval(p, 6, 6, 20, 20, c);
        oval(p, 7, 6, 15, 13, lit);                 // light from the top left
        oval(p, 10, 10, 13, 13, Qt::white);         // eye
        oval(p, 13, 14, 7, 7, kInk);                // pupil, looking down at you
        px(p, 14, 15, 15, 16, Qt::white);
        px(p, 9, 8, 11, 9, QColor(220, 250, 255));  // shine on the skin
    });
}

// A little pilot in a magenta saucer.
QPixmap mediumEnemy()
{
    return pixelArt(32, 8, [](QPainter &p) {
        const QColor c = kBomber.darker(110), lit = kBomber.lighter(115), dk = kBomber.darker(170);
        oval(p, 9, 4, 14, 13, QColor(190, 236, 255));        // glass dome
        oval(p, 12, 7, 8, 8, QColor(110, 200, 120));         // the pilot
        px(p, 14, 9, 15, 10, Qt::white); px(p, 17, 9, 18, 10, Qt::white);
        px(p, 15, 10, 15, 10, kInk); px(p, 18, 10, 18, 10, kInk);
        px(p, 11, 5, 13, 6, Qt::white);                       // glint on the glass
        oval(p, 1, 13, 30, 10, c);                            // saucer
        oval(p, 3, 13, 26, 5, lit);
        oval(p, 7, 19, 18, 7, dk);                            // underside
        for (int i = 0; i < 5; ++i)
            px(p, 5 + i * 5, 18, 6 + i * 5, 19, QColor(255, 226, 110));   // lights
        px(p, 14, 26, 17, 27, QColor(255, 140, 220));         // engine glow
    });
}

// An armoured horned beetle: slow, three hits.
QPixmap bigEnemy()
{
    return pixelArt(32, 8, [](QPainter &p) {
        const QColor c = kDestroyer.darker(105), lit = kDestroyer.lighter(120), dk = kDestroyer.darker(160);
        for (int i = 0; i < 3; ++i) {                          // legs
            px(p, 1 + i, 13 + i * 5, 6 + i, 14 + i * 5, dk);
            px(p, 25 - i, 13 + i * 5, 30 - i, 14 + i * 5, dk);
        }
        poly(p, {{8, 7}, {4, 0}, {11, 5}}, kBone);             // horns
        poly(p, {{23, 7}, {27, 0}, {20, 5}}, kBone);
        px(p, 5, 1, 5, 2, kBoneDark); px(p, 26, 1, 26, 2, kBoneDark);
        p.setBrush(c);
        p.drawRoundedRect(QRect(5, 5, 22, 25), 9, 9);          // shell
        p.setBrush(lit);
        p.drawRoundedRect(QRect(7, 6, 8, 16), 4, 4);           // left wing case lit
        px(p, 15, 6, 16, 28, dk);                              // split of the shell
        px(p, 9, 9, 10, 11, QColor(255, 236, 200));            // shine
        px(p, 8, 23, 23, 29, dk);                              // head
        px(p, 10, 25, 12, 26, QColor(255, 70, 50)); px(p, 19, 25, 21, 26, QColor(255, 70, 50));   // eyes
        px(p, 11, 25, 11, 25, QColor(255, 230, 160)); px(p, 20, 25, 20, 25, QColor(255, 230, 160));
        px(p, 13, 28, 13, 30, kBone); px(p, 18, 28, 18, 30, kBone);                                 // mandibles
    });
}

// Nemesis: a winged crowned skull, 96x96 at 4x.
QPixmap bossEnemy()
{
    return pixelArt(96, 4, [](QPainter &p) {
        const QColor wing = kBoss.darker(170), wingLit = kBoss.darker(125), c = kBoss, lit = kBoss.lighter(130);
        const QColor dk = kBoss.darker(160), eye(255, 220, 60);
        poly(p, {{48, 30}, {3, 14}, {10, 50}, {1, 71}, {37, 60}, {59, 60}, {95, 71}, {86, 50}, {93, 14}}, wing);
        poly(p, {{48, 32}, {8, 20}, {16, 46}, {40, 56}}, wingLit);       // membranes
        poly(p, {{48, 32}, {88, 20}, {80, 46}, {56, 56}}, wingLit);
        for (int i = 0; i < 3; ++i) {                                    // wing bones
            poly(p, {{46, 33}, {8 + i * 4, 18 + i * 16}, {9 + i * 4, 20 + i * 16}}, kBoneDark);
            poly(p, {{50, 33}, {88 - i * 4, 18 + i * 16}, {87 - i * 4, 20 + i * 16}}, kBoneDark);
        }
        p.setBrush(c);
        p.drawRoundedRect(QRect(23, 12, 50, 63), 20, 20);               // skull
        p.setBrush(lit);
        p.drawRoundedRect(QRect(27, 14, 26, 24), 10, 10);
        px(p, 30, 17, 33, 19, QColor(255, 200, 200));                   // shine
        for (int i = 0; i < 5; ++i) {                                    // crown
            const int x = 30 + i * 9, top = i % 2 ? 2 : 6;
            poly(p, {{x - 4, 18}, {x, top}, {x + 4, 18}}, kBone);
            px(p, x, top + 2, x, 16, kBoneDark);
        }
        px(p, 25, 15, 71, 18, kBoneDark);                                // crown band
        oval(p, 30, 38, 15, 12, dk);  oval(p, 51, 38, 15, 12, dk);      // eye sockets
        oval(p, 33, 40, 9, 8, eye);   oval(p, 54, 40, 9, 8, eye);
        px(p, 36, 42, 38, 44, Qt::white); px(p, 57, 42, 59, 44, Qt::white);
        poly(p, {{48, 52}, {45, 57}, {51, 57}}, dk);                     // nose
        px(p, 35, 60, 61, 71, kInk);                                     // jaw
        for (int i = 0; i < 5; ++i)
            px(p, 37 + i * 5, 60, 39 + i * 5, 64, kBone);                // teeth
        for (int i = 0; i < 4; ++i)
            px(p, 39 + i * 5, 68, 41 + i * 5, 71, kBone);
    });
}

// The Warden (level 2): a cyclops eye inside an ice crystal, ringed by shards.
QPixmap wardenEnemy()
{
    return pixelArt(96, 4, [](QPainter &p) {
        const QColor ice(120, 200, 236), iceLit(200, 240, 255), iceDk(50, 110, 160), deep(24, 50, 90);
        for (int i = 0; i < 8; ++i) {                                    // shards around it
            const double a = i * M_PI / 4 + M_PI / 8;
            const QPoint c(48 + qRound(qCos(a) * 40), 46 + qRound(qSin(a) * 36));
            const QPoint t(48 + qRound(qCos(a) * 47), 46 + qRound(qSin(a) * 44));
            const QPoint l(c.x() + qRound(qCos(a + 1.6) * 5), c.y() + qRound(qSin(a + 1.6) * 5));
            const QPoint r(c.x() + qRound(qCos(a - 1.6) * 5), c.y() + qRound(qSin(a - 1.6) * 5));
            poly(p, {t, l, r}, i % 2 ? iceDk : ice);
        }
        poly(p, {{48, 6}, {76, 24}, {80, 60}, {48, 88}, {16, 60}, {20, 24}}, iceDk);   // crystal
        poly(p, {{48, 6}, {76, 24}, {72, 56}, {48, 44}}, ice);
        poly(p, {{48, 6}, {20, 24}, {24, 56}, {48, 44}}, iceLit);
        poly(p, {{24, 56}, {48, 44}, {72, 56}, {48, 84}}, iceDk.darker(120));
        px(p, 30, 18, 33, 21, Qt::white);                                 // glints
        px(p, 64, 26, 65, 29, Qt::white);
        oval(p, 30, 32, 36, 28, deep);                                    // the eye
        oval(p, 33, 34, 30, 24, QColor(250, 250, 255));
        oval(p, 41, 37, 14, 18, QColor(230, 40, 90));                     // iris
        oval(p, 45, 41, 6, 10, kInk);                                     // pupil
        px(p, 43, 39, 44, 40, Qt::white);
        px(p, 30, 32, 66, 33, deep);                                      // brow
    });
}

// The Hive (world 3): a queen in her comb, wings of film, a brood glowing in the cells.
QPixmap hiveEnemy()
{
    return pixelArt(96, 4, [](QPainter &p) {
        const QColor wing(196, 236, 186), wingDk(140, 190, 140), amber(200, 160, 62), amberLit(236, 200, 96);
        const QColor amberDk(130, 96, 34), brood(150, 255, 90), queen(58, 88, 42), queenLit(92, 130, 60);
        oval(p, 2, 18, 34, 46, wing);  oval(p, 60, 18, 34, 46, wing);              // wings
        oval(p, 6, 24, 22, 30, wingDk.lighter(115)); oval(p, 68, 24, 22, 30, wingDk.lighter(115));
        for (int i = 0; i < 3; ++i) {                                           // veins
            poly(p, {{30, 40}, {6 + i * 6, 22 + i * 12}, {7 + i * 6, 24 + i * 12}}, wingDk);
            poly(p, {{66, 40}, {90 - i * 6, 22 + i * 12}, {89 - i * 6, 24 + i * 12}}, wingDk);
        }
        poly(p, {{48, 22}, {78, 36}, {80, 70}, {48, 92}, {16, 70}, {18, 36}}, amberDk);   // the comb
        poly(p, {{48, 24}, {76, 37}, {77, 68}, {48, 88}, {19, 68}, {20, 37}}, amber);
        poly(p, {{48, 24}, {20, 37}, {19, 52}, {48, 40}}, amberLit);
        for (int row = 0; row < 5; ++row)                                       // cells
            for (int col = 0; col < 5 - (row % 2); ++col) {
                const int x = 24 + col * 11 + (row % 2) * 5, y = 40 + row * 9;
                if (y > 82 || (row == 4 && (col == 0 || col == 3)))
                    continue;
                poly(p, {{x + 4, y}, {x + 8, y + 2}, {x + 8, y + 6}, {x + 4, y + 8}, {x, y + 6}, {x, y + 2}},
                     (row + col) % 3 == 0 ? brood : amberDk);
                if ((row + col) % 3 == 0)
                    px(p, x + 3, y + 3, x + 4, y + 4, QColor(240, 255, 210));
            }
        oval(p, 32, 2, 32, 28, queen);                                          // the queen's head
        oval(p, 36, 4, 18, 12, queenLit);
        for (int i = 0; i < 3; ++i) {                                           // six red eyes
            oval(p, 37 + i * 3, 12 + i * 3, 5, 4, QColor(255, 60, 60));
            oval(p, 54 - i * 3, 12 + i * 3, 5, 4, QColor(255, 60, 60));
        }
        px(p, 38, 13, 38, 13, Qt::white); px(p, 55, 13, 55, 13, Qt::white);
        poly(p, {{42, 26}, {38, 36}, {44, 30}}, kBone);                          // mandibles
        poly(p, {{54, 26}, {58, 36}, {52, 30}}, kBone);
        poly(p, {{40, 4}, {30, 0}, {38, 6}}, queen.darker(120));                 // antennae
        poly(p, {{56, 4}, {66, 0}, {58, 6}}, queen.darker(120));
        for (int x : {30, 46, 62})                                               // slime dripping
            px(p, x, 84, x + 2, 90 + (x % 4), brood.darker(130));
    });
}

// Prism (world 4): an obsidian triangle around a glass eye, splitting light
// into the three colours.
QPixmap prismEnemy()
{
    return pixelArt(96, 4, [](QPainter &p) {
        const QColor obsidian(44, 30, 44), lit(86, 62, 88), dark(26, 18, 30), lava(255, 130, 40);
        poly(p, {{48, 78}, {34, 95}, {42, 95}}, kSpeeder);                     // the split light
        poly(p, {{48, 78}, {44, 95}, {52, 95}}, kBomber);
        poly(p, {{48, 78}, {54, 95}, {62, 95}}, kDestroyer);
        poly(p, {{48, 2}, {92, 80}, {4, 80}}, obsidian);                        // the frame
        poly(p, {{48, 2}, {4, 80}, {26, 80}, {48, 26}}, lit);
        poly(p, {{48, 2}, {92, 80}, {70, 80}, {48, 26}}, dark);
        poly(p, {{48, 22}, {76, 72}, {20, 72}}, QColor(210, 214, 240));          // glass
        poly(p, {{48, 22}, {20, 72}, {36, 72}, {48, 40}}, QColor(240, 244, 255));
        poly(p, {{48, 22}, {76, 72}, {62, 72}}, QColor(170, 176, 214));
        oval(p, 37, 44, 22, 18, QColor(30, 20, 40));                             // the eye
        oval(p, 40, 46, 16, 14, QColor(250, 250, 255));
        oval(p, 44, 48, 8, 10, QColor(230, 40, 70));
        px(p, 46, 50, 47, 53, kInk);
        px(p, 45, 48, 45, 49, Qt::white);
        for (int i = 0; i < 3; ++i) {                                           // lava in the cracks
            px(p, 14 + i * 4, 74 - i * 8, 15 + i * 4, 76 - i * 8, lava);
            px(p, 78 - i * 4, 74 - i * 8, 79 - i * 4, 76 - i * 8, lava);
        }
        px(p, 47, 6, 48, 10, lava.lighter(130));
        px(p, 24, 79, 72, 80, lava.darker(130));
    });
}

// Chroma (world 5, the last): three colours swirling around a black eye,
// a halo of stars, and two small twins at its sides that fire in mirror image.
QPixmap chromaEnemy()
{
    return pixelArt(96, 4, [](QPainter &p) {
        const QColor halo(230, 220, 255);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(halo, 2));
        p.drawEllipse(QRect(10, 6, 76, 76));                                    // halo
        p.setPen(Qt::NoPen);
        for (int i = 0; i < 8; ++i) {
            const double a = i * M_PI / 4;
            const QPoint c(48 + qRound(qCos(a) * 38), 44 + qRound(qSin(a) * 38));
            px(p, c.x() - 1, c.y(), c.x() + 1, c.y(), Qt::white);
            px(p, c.x(), c.y() - 1, c.x(), c.y() + 1, Qt::white);
        }
        // three swirling thirds
        const QColor thirds[3] = {kSpeeder, kBomber, kDestroyer};
        for (int i = 0; i < 3; ++i) {
            p.setBrush(thirds[i]);
            p.drawPie(QRect(16, 12, 64, 64), (90 + i * 120) * 16, 120 * 16);
            p.setBrush(thirds[i].lighter(130));
            p.drawPie(QRect(22, 18, 52, 52), (90 + i * 120) * 16, 60 * 16);
        }
        for (int i = 0; i < 3; ++i) {                                           // the swirl's curls
            const double a = qDegreesToRadians(90.0 + i * 120 + 100);
            const QPoint c(48 + qRound(qCos(a) * 20), 44 - qRound(qSin(a) * 20));
            oval(p, c.x() - 6, c.y() - 6, 12, 12, thirds[(i + 1) % 3]);
        }
        oval(p, 34, 30, 28, 28, QColor(16, 8, 26));                              // the eye
        oval(p, 40, 36, 16, 16, QColor(250, 246, 255));
        oval(p, 44, 40, 8, 8, kInk);
        px(p, 44, 40, 45, 41, Qt::white);
        for (int side : {-1, 1}) {                                              // the twins
            const int x = 48 + side * 40;
            oval(p, x - 7, 62, 14, 14, QColor(40, 24, 60));
            oval(p, x - 5, 64, 10, 10, side < 0 ? kSpeeder : kDestroyer);
            px(p, x - 2, 66, x - 1, 67, Qt::white);
        }
        poly(p, {{36, 12}, {40, 2}, {44, 10}, {48, 0}, {52, 10}, {56, 2}, {60, 12}}, halo);   // a crown
    });
}

// Gemini (world 6, the last): two masks, one pale and one dark, joined by a
// glowing chain; each has a mouth of its own (the crossfire).
QPixmap geminiEnemy()
{
    return pixelArt(96, 4, [](QPainter &p) {
        const QColor pale(226, 222, 240), paleDk(170, 164, 196), dark(52, 40, 76), darkLit(90, 74, 122);
        const QColor glow(255, 236, 180);
        for (int i = 0; i < 6; ++i)                                             // the chain between them
            oval(p, 38 + i * 4 - (i % 2), 40 + (i % 2) * 2, 6, 5, i % 2 ? glow : glow.darker(130));
        // the pale mask (left)
        oval(p, 4, 18, 40, 46, kInk);
        oval(p, 6, 20, 36, 42, pale);
        oval(p, 8, 22, 18, 20, QColor(246, 244, 252));
        oval(p, 12, 34, 9, 7, kInk);  oval(p, 26, 34, 9, 7, kInk);              // eyes
        px(p, 15, 36, 16, 37, QColor(230, 40, 70)); px(p, 29, 36, 30, 37, QColor(230, 40, 70));
        oval(p, 17, 48, 14, 9, kInk);                                            // mouth
        oval(p, 19, 50, 10, 5, QColor(255, 200, 120));
        px(p, 8, 56, 40, 58, paleDk);
        // the dark mask (right)
        oval(p, 52, 18, 40, 46, kInk);
        oval(p, 54, 20, 36, 42, dark);
        oval(p, 70, 22, 18, 18, darkLit);
        oval(p, 61, 34, 9, 7, QColor(250, 246, 255)); oval(p, 75, 34, 9, 7, QColor(250, 246, 255));
        px(p, 64, 36, 65, 37, kInk); px(p, 78, 36, 79, 37, kInk);
        oval(p, 65, 48, 14, 9, kInk);
        oval(p, 67, 50, 10, 5, QColor(255, 200, 120));
        px(p, 56, 56, 88, 58, dark.darker(140));
        // horns: one up, one down, like a sign of the zodiac
        poly(p, {{14, 22}, {8, 4}, {22, 18}}, paleDk);
        poly(p, {{34, 22}, {40, 4}, {28, 18}}, paleDk);
        poly(p, {{62, 22}, {56, 6}, {70, 18}}, darkLit);
        poly(p, {{82, 22}, {88, 6}, {76, 18}}, darkLit);
        oval(p, 42, 8, 12, 12, glow);                                           // a star above, shared
        px(p, 47, 4, 48, 23, glow.lighter(110));
        px(p, 38, 13, 57, 14, glow.lighter(110));
    });
}

// ---- Mechanic enemies: greys, 32x32 at 8x, tinted at run time -------------
// Pure greys take the enemy's colour (Art::tinted); anything else (eyes,
// lenses) stays as drawn.

QColor grey(int v) { return QColor(v, v, v); }
const QColor kEyeWhite(255, 250, 236), kLens(255, 70, 60), kPupil(30, 20, 40);

// A wasp-like dart: flies in formation.
QPixmap swarmer()
{
    return pixelArt(32, 8, [](QPainter &p) {
        oval(p, 2, 6, 12, 9, grey(225));  oval(p, 18, 6, 12, 9, grey(225));      // wings
        oval(p, 4, 8, 8, 5, grey(250));   oval(p, 20, 8, 8, 5, grey(250));
        oval(p, 10, 5, 12, 20, grey(150));                                     // body
        oval(p, 11, 6, 7, 10, grey(200));
        px(p, 10, 15, 21, 16, grey(80)); px(p, 11, 19, 20, 20, grey(80));      // stripes
        poly(p, {{14, 24}, {18, 24}, {16, 30}}, grey(90));                    // stinger
        px(p, 12, 9, 14, 11, kLens); px(p, 18, 9, 20, 11, kLens);             // eyes
        px(p, 12, 9, 12, 9, kEyeWhite); px(p, 18, 9, 18, 9, kEyeWhite);
    });
}

// A faceted crystal: the colour shifts inside it.
QPixmap shifter()
{
    return pixelArt(32, 8, [](QPainter &p) {
        poly(p, {{16, 1}, {29, 15}, {16, 30}, {3, 15}}, grey(140));
        poly(p, {{16, 1}, {3, 15}, {16, 15}}, grey(225));
        poly(p, {{16, 1}, {29, 15}, {16, 15}}, grey(180));
        poly(p, {{3, 15}, {16, 30}, {16, 15}}, grey(120));
        poly(p, {{16, 6}, {24, 15}, {16, 24}, {8, 15}}, grey(205));           // inner facet
        poly(p, {{16, 9}, {21, 15}, {16, 21}, {11, 15}}, grey(250));
        oval(p, 13, 12, 6, 6, kPupil);                                         // a pupil, watching
        px(p, 14, 13, 15, 14, kEyeWhite);
        px(p, 8, 9, 9, 10, Qt::white);
    });
}

// A gun drone: a lens that glows before it fires.
QPixmap shooter()
{
    return pixelArt(32, 8, [](QPainter &p) {
        poly(p, {{1, 12}, {8, 9}, {8, 18}}, grey(110));                       // fins
        poly(p, {{31, 12}, {24, 9}, {24, 18}}, grey(110));
        oval(p, 6, 4, 20, 20, grey(150));                                     // hull
        oval(p, 8, 5, 14, 10, grey(210));
        px(p, 10, 6, 12, 7, grey(250));
        px(p, 13, 21, 18, 29, grey(90));  px(p, 14, 21, 15, 29, grey(130));   // barrel, pointing down
        px(p, 12, 28, 19, 30, grey(70));
        oval(p, 11, 10, 10, 10, QColor(40, 24, 40));                           // lens
        oval(p, 13, 12, 6, 6, kLens);
        px(p, 14, 13, 14, 13, kEyeWhite);
    });
}

// The shell of an armoured enemy: heavy plates around a window for the core.
QPixmap armorShell()
{
    return pixelArt(32, 8, [](QPainter &p) {
        poly(p, {{6, 4}, {2, 0}, {9, 3}}, grey(230));                         // horns
        poly(p, {{26, 4}, {30, 0}, {23, 3}}, grey(230));
        p.setBrush(grey(140));
        p.drawRoundedRect(QRect(2, 3, 28, 27), 9, 9);
        p.setBrush(grey(185));
        p.drawRoundedRect(QRect(4, 4, 24, 9), 4, 4);                           // top plate, lit
        px(p, 6, 5, 9, 6, grey(245));
        px(p, 2, 16, 4, 18, grey(90)); px(p, 27, 16, 29, 18, grey(90));        // side plates
        for (QPoint r : {QPoint(5, 22), QPoint(25, 22), QPoint(5, 11), QPoint(25, 11), QPoint(15, 27)})
            px(p, r.x(), r.y(), r.x() + 1, r.y() + 1, grey(95));               // rivets
        oval(p, 8, 9, 16, 16, grey(90));                                       // the rim of the window
        p.setCompositionMode(QPainter::CompositionMode_Clear);
        oval(p, 10, 11, 12, 12, Qt::transparent);                               // the window itself
    });
}

// The core of an armoured enemy: a glowing heart with eyes.
QPixmap armorCore()
{
    return pixelArt(32, 8, [](QPainter &p) {
        oval(p, 4, 4, 24, 24, grey(150));
        oval(p, 6, 5, 16, 14, grey(205));
        px(p, 9, 7, 11, 8, grey(250));
        oval(p, 9, 12, 6, 6, kEyeWhite); oval(p, 17, 12, 6, 6, kEyeWhite);
        px(p, 11, 14, 12, 15, kPupil); px(p, 19, 14, 20, 15, kPupil);
        px(p, 12, 21, 19, 22, grey(80));                                       // a grim mouth
    });
}

// A blob about to split: two lobes, a seam, two pairs of eyes.
QPixmap splitter()
{
    return pixelArt(32, 8, [](QPainter &p) {
        oval(p, 1, 6, 18, 21, grey(150));
        oval(p, 13, 6, 18, 21, grey(150));
        oval(p, 3, 7, 11, 9, grey(205));  oval(p, 16, 7, 11, 9, grey(205));
        px(p, 5, 8, 6, 9, grey(250));     px(p, 18, 8, 19, 9, grey(250));
        px(p, 15, 9, 16, 25, grey(80));                                        // the seam
        for (int x : {5, 10, 19, 24}) {
            px(p, x, 15, x + 2, 17, kEyeWhite);
            px(p, x + 1, 16, x + 1, 16, kPupil);
        }
        px(p, 4, 26, 6, 28, grey(110)); px(p, 25, 26, 27, 28, grey(110));      // feet
    });
}

// What a splitter bursts into: small, quick, with legs.
QPixmap spawnling()
{
    return pixelArt(32, 8, [](QPainter &p) {
        for (int i = 0; i < 3; ++i) {                                          // legs
            px(p, 3, 14 + i * 4, 8, 15 + i * 4, grey(90));
            px(p, 24, 14 + i * 4, 29, 15 + i * 4, grey(90));
        }
        oval(p, 6, 7, 20, 19, grey(150));
        oval(p, 8, 8, 13, 9, grey(210));
        px(p, 10, 9, 11, 10, grey(250));
        oval(p, 10, 14, 5, 5, kEyeWhite); oval(p, 17, 14, 5, 5, kEyeWhite);
        px(p, 12, 16, 12, 16, kPupil); px(p, 19, 16, 19, 16, kPupil);
    });
}

// A shield generator: a pylon with an orb on top.
QPixmap generator()
{
    return pixelArt(32, 8, [](QPainter &p) {
        poly(p, {{8, 30}, {24, 30}, {20, 22}, {12, 22}}, grey(100));            // base
        px(p, 13, 12, 18, 22, grey(150));  px(p, 13, 12, 14, 22, grey(200));   // column
        px(p, 10, 16, 21, 17, grey(110));
        oval(p, 8, 1, 16, 14, grey(170));                                      // orb
        oval(p, 10, 2, 10, 8, grey(230));
        px(p, 12, 3, 13, 4, Qt::white);
        oval(p, 13, 6, 6, 6, QColor(255, 255, 220));                            // the light inside
        px(p, 3, 7, 6, 8, grey(200)); px(p, 25, 7, 28, 8, grey(200));          // sparks
        px(p, 1, 10, 3, 10, grey(200)); px(p, 28, 10, 30, 10, grey(200));
    });
}

// An escort drone: a chevron with one eye.
QPixmap escort()
{
    return pixelArt(32, 8, [](QPainter &p) {
        poly(p, {{16, 28}, {2, 8}, {9, 4}, {16, 12}, {23, 4}, {30, 8}}, grey(150));
        poly(p, {{16, 12}, {9, 4}, {2, 8}, {6, 10}}, grey(210));
        poly(p, {{16, 28}, {30, 8}, {26, 10}, {16, 22}}, grey(110));
        oval(p, 12, 12, 9, 9, QColor(40, 24, 40));
        oval(p, 14, 14, 5, 5, kEyeWhite);
        px(p, 15, 15, 16, 16, kPupil);
    });
}

// One of a linked pair: a round seed with a ring on its back for the tether.
QPixmap twin()
{
    return pixelArt(32, 8, [](QPainter &p) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(grey(200), 2));
        p.drawEllipse(QRect(10, 1, 12, 8));                                     // the ring
        p.setPen(Qt::NoPen);
        oval(p, 4, 6, 24, 24, grey(140));
        oval(p, 6, 8, 14, 12, grey(205));
        px(p, 8, 10, 10, 11, grey(250));
        oval(p, 9, 15, 6, 7, kEyeWhite); oval(p, 17, 15, 6, 7, kEyeWhite);
        px(p, 11, 17, 12, 19, kPupil);  px(p, 19, 17, 20, 19, kPupil);
        px(p, 13, 24, 18, 25, grey(80));                                         // a small smile
    });
}

// A ghost of the Void.
QPixmap phantom()
{
    return pixelArt(32, 8, [](QPainter &p) {
        p.setBrush(grey(150));
        p.drawRoundedRect(QRect(5, 2, 22, 26), 10, 10);
        for (int i = 0; i < 4; ++i)                                             // the ragged hem
            poly(p, {{5 + i * 6, 24}, {8 + i * 6, 31}, {11 + i * 6, 24}}, grey(150));
        oval(p, 7, 3, 12, 12, grey(205));
        px(p, 9, 5, 10, 6, grey(250));
        oval(p, 9, 10, 6, 8, kPupil); oval(p, 18, 10, 6, 8, kPupil);            // hollow eyes
        px(p, 11, 13, 12, 14, kEyeWhite); px(p, 20, 13, 21, 14, kEyeWhite);
        oval(p, 13, 20, 6, 4, kPupil);                                           // mouth
    });
}

// A falling rock with a glowing core in a character's colour, flames above.
QPixmap meteor(const QColor &c)
{
    return pixelArt(24, 4, [&c](QPainter &p) {
        poly(p, {{8, 10}, {5, 0}, {11, 6}, {12, 0}, {14, 7}, {19, 1}, {16, 10}}, c.lighter(130));   // flames
        poly(p, {{9, 11}, {8, 4}, {12, 8}, {15, 4}, {15, 11}}, QColor(255, 240, 200));
        oval(p, 4, 8, 16, 15, QColor(96, 70, 62));                               // rock
        oval(p, 5, 9, 9, 7, QColor(140, 108, 92));
        oval(p, 9, 13, 8, 7, c);                                                 // core
        px(p, 11, 15, 12, 16, Qt::white);
        px(p, 5, 18, 7, 19, QColor(70, 50, 46));
    });
}

// ---- Projectiles ----------------------------------------------------------

QPixmap bolt(const QColor &c, double w, double h)
{
    return canvas(64, 64, [=](QPainter &p) {
        glow(p, {32, 32}, 30, c);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        p.drawRoundedRect(QRectF(32 - w / 2, 32 - h / 2, w, h), w / 2, w / 2);
    });
}

QPixmap nuke()
{
    return canvas(128, 128, [](QPainter &p) {
        glow(p, {64, 64}, 62, QColor(255, 80, 40));
        glow(p, {64, 64}, 40, QColor(255, 200, 80));
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        p.drawEllipse(QPointF(64, 64), 18, 18);
    });
}

// Boss orbs in a character's colour (the one that absorbs them).
QPixmap colorOrb(const QColor &c)
{
    return pixelArt(16, 4, [&c](QPainter &p) {
        oval(p, 1, 1, 14, 14, c.lighter(135));
        oval(p, 3, 3, 10, 10, c.darker(170));
        oval(p, 5, 5, 6, 6, c);
        px(p, 5, 5, 2, 2, QColor(255, 255, 255));
    });
}

QPixmap bossOrb()
{
    return pixelArt(16, 4, [](QPainter &p) {
        oval(p, 1, 1, 14, 14, QColor(255, 210, 60));
        oval(p, 3, 3, 10, 10, QColor(150, 16, 48));
        oval(p, 5, 5, 6, 6, kBoss);
        px(p, 5, 5, 6, 6, QColor(255, 240, 200));
    });
}

// ---- Background -----------------------------------------------------------

double ridge(double x, double seed, double base, double amp)
{
    return base - amp * (0.55 * qSin(x * 0.0041 + seed) + 0.3 * qSin(x * 0.0113 + seed * 2.1)
                         + 0.15 * qSin(x * 0.031 + seed * 3.7));
}

// The colours (and a few shapes) of one place.
enum class Place { Range, Frozen, Swamp, Volcano, Void, Twins };

struct Scenery
{
    QColor sky[3];
    QColor moon, crater, smallMoon;
    QColor mountains[3];
    QColor ground[2];
    QColor blobs[2];
    double ridgeSeed;
    Place place;
};

const Scenery kRange{{{34, 20, 58}, {92, 56, 104}, {150, 98, 130}},
                     {236, 210, 220}, {200, 160, 185}, {236, 210, 220, 220},
                     {{128, 92, 128}, {96, 66, 104}, {74, 52, 84}},
                     {{122, 58, 80}, {160, 80, 90}},
                     {{184, 96, 100, 160}, {90, 46, 70, 140}},
                     1.3, Place::Range};

const Scenery kFrozen{{{8, 20, 44}, {26, 62, 96}, {80, 140, 168}},
                      {214, 238, 248}, {168, 204, 222}, {190, 220, 255, 220},
                      {{70, 112, 146}, {48, 86, 118}, {34, 64, 92}},
                      {{120, 160, 182}, {170, 206, 222}},
                      {{214, 236, 246, 170}, {80, 116, 140, 150}},
                      4.1, Place::Frozen};

// Toxic Swamp: a sickly green sky, dead trees, glowing pools.
const Scenery kSwamp{{{10, 24, 20}, {34, 66, 44}, {104, 138, 70}},
                     {214, 236, 150}, {170, 200, 110}, {190, 230, 160, 200},
                     {{44, 72, 52}, {30, 54, 40}, {20, 40, 30}},
                     {{36, 58, 34}, {58, 80, 40}},
                     {{120, 230, 70, 150}, {24, 40, 26, 160}},
                     2.6, Place::Swamp};

// Volcano: a black and red sky, a burning cone, lava in the cracks.
const Scenery kVolcano{{{14, 4, 8}, {60, 14, 16}, {150, 52, 24}},
                       {255, 190, 120}, {230, 130, 80}, {255, 120, 60, 200},
                       {{58, 26, 30}, {40, 18, 22}, {26, 12, 16}},
                       {{34, 20, 22}, {58, 30, 26}},
                       {{255, 110, 30, 170}, {20, 10, 12, 170}},
                       5.3, Place::Volcano};

// The Void: deep space, nebulae, a ringed planet; you stand on floating rock.
const Scenery kVoid{{{4, 2, 12}, {20, 8, 40}, {48, 20, 80}},
                    {170, 140, 255}, {120, 90, 210}, {120, 230, 255, 210},
                    {{40, 24, 70}, {28, 16, 52}, {18, 10, 36}},
                    {{30, 18, 52}, {54, 30, 84}},
                    {{170, 120, 255, 140}, {10, 6, 24, 170}},
                    7.7, Place::Void};

// Twin Moons: a teal night, two moons joined by a bridge of light, and
// pillars standing in pairs on a pale plain.
const Scenery kTwins{{{6, 18, 30}, {20, 58, 74}, {70, 130, 136}},
                     {236, 240, 250}, {190, 200, 222}, {60, 50, 90, 230},
                     {{36, 80, 92}, {26, 60, 72}, {18, 44, 54}},
                     {{120, 150, 150}, {160, 186, 180}},
                     {{220, 240, 236, 150}, {60, 90, 96, 150}},
                     9.4, Place::Twins};

QPixmap smoothBackground(const Scenery &sc)
{
    return canvas(1920, 1080, [&sc](QPainter &p) {
        QLinearGradient sky(0, 0, 0, 760);
        sky.setColorAt(0, sc.sky[0]);
        sky.setColorAt(0.6, sc.sky[1]);
        sky.setColorAt(1, sc.sky[2]);
        p.fillRect(0, 0, 1920, 760, sky);

        quint32 s = 1234567;
        auto rnd = [&s] { s = s * 1664525u + 1013904223u; return (s >> 8) / double(1 << 24); };
        p.setPen(Qt::NoPen);

        if (sc.place == Place::Frozen) {
            // green-blue curtains across the sky
            for (int band = 0; band < 3; ++band) {
                QPainterPath a;
                const double base = 150 + band * 70;
                a.moveTo(0, base);
                for (int x = 0; x <= 1920; x += 16)
                    a.lineTo(x, base + 50 * qSin(x * 0.004 + band * 1.7) + 20 * qSin(x * 0.013 + band));
                for (int x = 1920; x >= 0; x -= 16)
                    a.lineTo(x, base + 90 + 50 * qSin(x * 0.004 + band * 1.7 + 0.4));
                a.closeSubpath();
                QLinearGradient g(0, base - 50, 0, base + 140);
                g.setColorAt(0, QColor(120, 255, 200, 0));
                g.setColorAt(0.4, QColor(110, 255, 190, band == 1 ? 90 : 60));
                g.setColorAt(1, QColor(80, 160, 255, 0));
                p.setBrush(g);
                p.drawPath(a);
            }
        }
        if (sc.place == Place::Void) {
            // nebulae: soft clouds of colour
            const struct { QPointF at; double r; QColor c; } clouds[] = {
                {{420, 260}, 420, QColor(150, 60, 200, 110)}, {{1300, 180}, 360, QColor(40, 120, 220, 100)},
                {{1650, 420}, 300, QColor(220, 70, 150, 90)}, {{800, 480}, 380, QColor(60, 200, 200, 60)}};
            for (const auto &c : clouds) {
                QRadialGradient g(c.at, c.r);
                g.setColorAt(0, c.c);
                g.setColorAt(1, QColor(c.c.red(), c.c.green(), c.c.blue(), 0));
                p.setBrush(g);
                p.drawEllipse(c.at, c.r * 1.3, c.r);
            }
        }
        if (sc.place == Place::Volcano) {
            // smoke rising from the crater, lit from below
            for (int i = 0; i < 14; ++i) {
                const QPointF c(1380 + qSin(i * 0.9) * 40 + i * 26, 300 - i * 26);
                QRadialGradient g(c, 70 + i * 9);
                g.setColorAt(0, QColor(70, 34, 30, 150));
                g.setColorAt(1, QColor(40, 16, 16, 0));
                p.setBrush(g);
                p.drawEllipse(c, 70 + i * 9, 60 + i * 7);
            }
        }

        // moons (a ringed planet in the Void, a red sun behind the volcano)
        const bool right = sc.place == Place::Frozen || sc.place == Place::Swamp;
        const QPointF moon(right ? 1420 : sc.place == Place::Volcano ? 560 : 520, sc.place == Place::Void ? 250 : 300);
        if (sc.place == Place::Volcano) {
            QRadialGradient g(moon, 260);
            g.setColorAt(0, QColor(255, 150, 80, 160));
            g.setColorAt(1, QColor(255, 80, 40, 0));
            p.setBrush(g);
            p.drawEllipse(moon, 260, 260);
        }
        p.setBrush(sc.moon);
        p.drawEllipse(moon, 130, 130);
        p.setBrush(sc.crater);
        for (QPointF crater : {QPointF(-40, -40), QPointF(50, 40), QPointF(10, 80), QPointF(-70, 30)})
            p.drawEllipse(moon + crater, 18, 18);
        if (sc.place == Place::Void) {   // the ring, in front of the planet's lower half
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(200, 180, 255, 200), 14));
            p.drawArc(QRectF(moon.x() - 230, moon.y() - 40, 460, 80), 180 * 16, 180 * 16);
            p.setPen(Qt::NoPen);
        }
        p.setBrush(sc.smallMoon);
        if (sc.place == Place::Twins) {
            // the second moon, as big as the first and dark, and the bridge between them
            const QPointF other(1400, 300);
            // a faint arch of light high above them (not a straight line:
            // that would look like the tethers of the game)
            QPainterPath arch;
            arch.moveTo(moon + QPointF(60, -110));
            arch.quadTo((moon + other) / 2 + QPointF(0, -330), other + QPointF(-60, -110));
            QLinearGradient bridge(moon, other);
            bridge.setColorAt(0, QColor(130, 240, 255, 60));
            bridge.setColorAt(1, QColor(240, 130, 255, 60));
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QBrush(bridge), 46, Qt::SolidLine, Qt::RoundCap));
            p.drawPath(arch);
            p.setPen(QPen(QColor(255, 255, 255, 50), 12, Qt::SolidLine, Qt::RoundCap));
            p.drawPath(arch);
            p.setPen(Qt::NoPen);
            p.setBrush(sc.smallMoon);
            p.drawEllipse(other, 130, 130);
            p.setBrush(QColor(90, 76, 130, 230));
            for (QPointF crater : {QPointF(40, -40), QPointF(-50, 40), QPointF(-10, 80), QPointF(70, 30)})
                p.drawEllipse(other + crater, 18, 18);
        } else {
            p.drawEllipse(QPointF(right ? 640 : 1140, 420), 56, 56);
        }

        // three mountain layers, far to near
        for (int l = 0; l < 3; ++l) {
            QPainterPath m;
            m.moveTo(0, 1080);
            const double amp = sc.place == Place::Void ? 40 - l * 8 : 90 - l * 15;
            for (int x = 0; x <= 1920; x += 8)
                m.lineTo(x, ridge(x, sc.ridgeSeed + l * 2.7, 520 + l * 80, amp));
            m.lineTo(1920, 1080);
            m.closeSubpath();
            p.setBrush(sc.mountains[l]);
            p.drawPath(m);
            if (sc.place == Place::Frozen && l == 0) {   // snow caps on the far range
                p.setBrush(QColor(230, 244, 252, 200));
                for (int x = 0; x <= 1920; x += 8) {
                    const double y = ridge(x, sc.ridgeSeed, 520, 90);
                    if (y < 470)
                        p.drawRect(QRectF(x, y, 8, (470 - y) * 0.6));
                }
            }
            if (sc.place == Place::Volcano && l == 0) {
                // the volcano itself, glowing at the top, lava running down
                p.setBrush(QColor(48, 20, 24));
                p.drawPolygon(QPolygonF({QPointF(1080, 760), QPointF(1340, 330), QPointF(1440, 330), QPointF(1760, 760)}));
                QLinearGradient lava(0, 320, 0, 700);
                lava.setColorAt(0, QColor(255, 220, 120));
                lava.setColorAt(1, QColor(255, 80, 20, 40));
                p.setBrush(lava);
                p.drawEllipse(QPointF(1390, 334), 52, 14);
                for (int i = 0; i < 3; ++i) {
                    QPainterPath r;
                    const double x0 = 1360 + i * 30;
                    r.moveTo(x0, 336);
                    for (int y = 336; y <= 700; y += 12)
                        r.lineTo(x0 + (i - 1) * (y - 336) * 0.55 + 10 * qSin(y * 0.05 + i), y);
                    p.setBrush(Qt::NoBrush);
                    p.setPen(QPen(lava, 9 - i * 2, Qt::SolidLine, Qt::RoundCap));
                    p.drawPath(r);
                    p.setPen(Qt::NoPen);
                }
            }
            if (sc.place == Place::Swamp && l == 1) {
                // dead trees between the hills
                for (int i = 0; i < 9; ++i) {
                    const double x = 80 + i * 215 + rnd() * 80;
                    const double base = ridge(x, sc.ridgeSeed + 2.7, 600, 75) + 20;
                    const double h = 150 + rnd() * 120;
                    p.setPen(QPen(QColor(16, 30, 22), 12, Qt::SolidLine, Qt::RoundCap));
                    p.drawLine(QPointF(x, base), QPointF(x + 6, base - h));
                    p.setPen(QPen(QColor(16, 30, 22), 6, Qt::SolidLine, Qt::RoundCap));
                    p.drawLine(QPointF(x + 4, base - h * 0.6), QPointF(x - 40, base - h * 0.85));
                    p.drawLine(QPointF(x + 5, base - h * 0.75), QPointF(x + 46, base - h * 0.95));
                    p.drawLine(QPointF(x - 40, base - h * 0.85), QPointF(x - 52, base - h * 0.8));
                    p.setPen(Qt::NoPen);
                }
            }
        }

        // ground
        QLinearGradient ground(0, 740, 0, 1080);
        ground.setColorAt(0, sc.ground[0]);
        ground.setColorAt(1, sc.ground[1]);
        if (sc.place == Place::Void) {
            // a floating slab of rock with a lit edge, and space below it
            p.fillRect(0, 760, 1920, 320, sc.sky[0]);
            QPainterPath slab;
            slab.moveTo(0, 750);
            slab.lineTo(1920, 750);
            for (int x = 1920; x >= 0; x -= 40)
                slab.lineTo(x, 1060 + 18 * qSin(x * 0.02) + 10 * qSin(x * 0.07));
            slab.closeSubpath();
            p.setBrush(ground);
            p.drawPath(slab);
            p.setBrush(QColor(170, 130, 255, 120));
            p.drawRect(QRectF(0, 746, 1920, 8));
        } else {
            p.fillRect(0, 740, 1920, 340, ground);
        }
        for (int i = 0; i < 70; ++i) {
            const double y = 760 + rnd() * 300;
            const double w = 40 + rnd() * 160;
            p.setBrush(rnd() < 0.5 ? sc.blobs[0] : sc.blobs[1]);
            p.drawEllipse(QPointF(rnd() * 1920, y), w, w * 0.12);
        }
        if (sc.place == Place::Volcano) {
            // cracks with lava in them
            p.setBrush(Qt::NoBrush);
            for (int i = 0; i < 12; ++i) {
                QPainterPath c;
                double x = rnd() * 1920, y = 780 + rnd() * 280;
                c.moveTo(x, y);
                for (int k = 0; k < 6; ++k) {
                    x += 30 + rnd() * 40;
                    y += (rnd() - 0.5) * 30;
                    c.lineTo(x, y);
                }
                p.setPen(QPen(QColor(255, 120, 30, 120), 10, Qt::SolidLine, Qt::RoundCap));
                p.drawPath(c);
                p.setPen(QPen(QColor(255, 220, 120), 3, Qt::SolidLine, Qt::RoundCap));
                p.drawPath(c);
            }
            p.setPen(Qt::NoPen);
        }
        if (sc.place == Place::Swamp) {
            // bubbles on the pools
            for (int i = 0; i < 40; ++i) {
                p.setBrush(QColor(190, 255, 120, 120 + int(rnd() * 100)));
                p.drawEllipse(QPointF(rnd() * 1920, 770 + rnd() * 290), 4 + rnd() * 6, 4 + rnd() * 6);
            }
        }
        if (sc.place == Place::Twins) {
            // pillars in pairs, joined at the top
            for (int i = 0; i < 5; ++i) {
                const double x = 160 + i * 400 + rnd() * 60, h = 90 + rnd() * 60, y = 790 + rnd() * 30;
                for (int side : {0, 1}) {
                    p.setBrush(side ? QColor(40, 70, 80) : QColor(200, 222, 220));
                    p.drawRect(QRectF(x + side * 70, y - h, 22, h));
                }
                p.setBrush(QColor(255, 236, 180, 200));
                p.drawRect(QRectF(x, y - h - 8, 92, 8));
            }
        }
        if (sc.place == Place::Void) {
            // crystals growing out of the rock
            for (int i = 0; i < 10; ++i) {
                const double x = 60 + i * 190 + rnd() * 60, y = 760 + rnd() * 40, h = 30 + rnd() * 50;
                p.setBrush(i % 2 ? QColor(120, 230, 255, 200) : QColor(200, 140, 255, 200));
                p.drawPolygon(QPolygonF({QPointF(x - 10, y), QPointF(x, y - h), QPointF(x + 10, y)}));
            }
        }
    });
}

// The same landscape as pixel art: drawn smooth, shrunk to a quarter, its
// colours stepped (banding, like a limited palette), stars added as single
// pixels, then blown up with hard edges.
QPixmap background(const Scenery &sc = kRange)
{
    constexpr int k = 4, w = 1920 / k, h = 1080 / k;
    QImage img = smoothBackground(sc).toImage().scaled(w, h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                     .convertToFormat(QImage::Format_RGB32);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const QRgb c = img.pixel(x, y);
            auto step = [](int v) { return qMin(255, (v + 5) / 10 * 10); };
            img.setPixel(x, y, qRgb(step(qRed(c)), step(qGreen(c)), step(qBlue(c))));
        }
    quint32 s = 1234567;
    auto rnd = [&s] { s = s * 1664525u + 1013904223u; return (s >> 8) / double(1 << 24); };
    for (int i = 0; i < 160; ++i) {
        const int x = int(rnd() * w), y = int(rnd() * h * 0.42);
        const int a = int(120 + rnd() * 135);
        const QColor sky = img.pixelColor(x, y);
        img.setPixelColor(x, y, QColor((sky.red() * (255 - a) + 255 * a) / 255, (sky.green() * (255 - a) + 240 * a) / 255,
                                       (sky.blue() * (255 - a) + 255 * a) / 255));
        if (rnd() < 0.12 && x > 0 && x < w - 1 && y > 0 && y < h - 1)   // a few bright ones twinkle as crosses
            for (QPoint d : {QPoint(-1, 0), QPoint(1, 0), QPoint(0, -1), QPoint(0, 1)})
                img.setPixelColor(x + d.x(), y + d.y(), img.pixelColor(x + d.x(), y + d.y()).lighter(150));
    }
    return QPixmap::fromImage(img.scaled(1920, 1080, Qt::IgnoreAspectRatio, Qt::FastTransformation));
}

} // namespace

namespace Placeholders {

static QStringList iconNames()
{
    QStringList out;
    for (int i = 0; i < kAchievementCount; ++i)
        out << QString("icon_achievement%1").arg(i);
    for (int i = 0; i < kPerkCount; ++i)
        out << QString("icon_perk%1").arg(i);
    for (int i = 0; i < kUpgradeCount; ++i)
        out << QString("icon_upgrade%1").arg(i);
    for (int i = 0; i < Skins::kSkinCount; ++i)
        out << QString("icon_skin%1").arg(i);
    return out;
}

QStringList names()
{
    return QStringList{"speeder", "bomber", "destroyer", "speeder@0", "speeder@1", "speeder@2", "speeder@3",
            "bomber@0", "bomber@1", "bomber@2", "bomber@3", "destroyer@0", "destroyer@1", "destroyer@2", "destroyer@3",
            "small", "medium", "big", "nemesis",
            "speederbullet", "bomberbullet", "destroyerbullet", "nemesisbullet", "bossorb", "orb_speeder", "orb_bomber", "orb_destroyer", "background", "background2", "background3", "background4", "background5", "background6", "warden", "hive", "prism", "chroma", "gemini",
            "power_shield", "power_rapid", "power_heal", "power_nuke",
            "swarmer", "shifter", "shooter", "armor", "armor_core", "splitter", "spawnling", "generator", "escort",
            "phantom", "twin", "meteor_speeder", "meteor_bomber", "meteor_destroyer"}
           + iconNames();
}

QPixmap draw(const QString &name)
{
    // Walk frames: "speeder@0" .. "speeder@3".
    if (name.size() > 2 && name[name.size() - 2] == '@') {
        const int f = name.back().digitValue();
        const QString base = name.chopped(2);
        if (f >= 0 && f <= 3) {
            if (base == "speeder")   return speeder(f);
            if (base == "bomber")    return bomber(f);
            if (base == "destroyer") return destroyer(f);
        }
        return {};
    }
    if (name == "speeder")         return speeder();
    if (name == "bomber")          return bomber();
    if (name == "destroyer")       return destroyer();
    if (name == "small")           return smallEnemy();
    if (name == "medium")          return mediumEnemy();
    if (name == "big")             return bigEnemy();
    if (name == "nemesis")         return bossEnemy();
    if (name == "speederbullet")   return bolt(kSpeeder, 10, 40);
    if (name == "bomberbullet")    return bolt(kBomber, 22, 22);
    if (name == "destroyerbullet") return bolt(kDestroyer, 18, 48);
    if (name == "nemesisbullet")   return nuke();
    if (name == "bossorb")         return bossOrb();
    if (name == "orb_speeder")     return colorOrb(kSpeeder);
    if (name == "orb_bomber")      return colorOrb(kBomber);
    if (name == "orb_destroyer")   return colorOrb(kDestroyer);
    if (name == "background")      return background();
    if (name == "background2")     return background(kFrozen);
    if (name == "background3")     return background(kSwamp);
    if (name == "background4")     return background(kVolcano);
    if (name == "background5")     return background(kVoid);
    if (name == "background6")     return background(kTwins);
    if (name == "warden")          return wardenEnemy();
    if (name == "hive")            return hiveEnemy();
    if (name == "prism")           return prismEnemy();
    if (name == "chroma")          return chromaEnemy();
    if (name == "gemini")          return geminiEnemy();
    if (name == "power_shield")    return Icons::powerUp(0);   // the gems share the icons' symbols
    if (name == "power_rapid")     return Icons::powerUp(1);
    if (name == "power_heal")      return Icons::powerUp(2);
    if (name == "power_nuke")      return Icons::powerUp(3);
    // Inventory icons, for previews (--dump-art): icon_achievement3, icon_perk1, icon_upgrade0.
    if (name.startsWith("icon_")) {
        bool ok = false;
        const int n = name.right(name.size() - name.lastIndexOf(QRegularExpression("[^0-9]")) - 1).toInt(&ok);
        if (ok && name.startsWith("icon_achievement") && n < kAchievementCount) return Icons::achievement(Achievement(n));
        if (ok && name.startsWith("icon_perk") && n < kPerkCount)               return Icons::perk(Perk(n));
        if (ok && name.startsWith("icon_upgrade") && n < kUpgradeCount)         return Icons::upgrade(Upgrade(n));
        if (ok && name.startsWith("icon_skin") && n < Skins::kSkinCount)        return Skins::icon(Skins::Skin(n));
        return {};
    }
    if (name == "swarmer")         return swarmer();
    if (name == "shifter")         return shifter();
    if (name == "shooter")         return shooter();
    if (name == "armor")           return armorShell();
    if (name == "armor_core")      return armorCore();
    if (name == "splitter")        return splitter();
    if (name == "spawnling")       return spawnling();
    if (name == "generator")       return generator();
    if (name == "escort")          return escort();
    if (name == "phantom")         return phantom();
    if (name == "twin")            return twin();
    if (name == "meteor_speeder")  return meteor(kSpeeder);
    if (name == "meteor_bomber")   return meteor(kBomber);
    if (name == "meteor_destroyer") return meteor(kDestroyer);
    return {};
}

} // namespace Placeholders
