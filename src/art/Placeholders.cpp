#include "art/Placeholders.h"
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
const QColor kVisor(20, 24, 40);

QPen inkPen(double w = 6) { return QPen(kInk, w, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin); }

QBrush shaded(const QColor &c, QRectF r)
{
    QLinearGradient g(r.topLeft(), r.bottomRight());
    g.setColorAt(0, c.lighter(135));
    g.setColorAt(1, c.darker(140));
    return g;
}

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

void part(QPainter &p, QRectF r, double radius, const QColor &c)
{
    p.setPen(inkPen());
    p.setBrush(shaded(c, r));
    p.drawRoundedRect(r, radius, radius);
}

// ---- Player characters: pixel art, 64x64 drawn at 4x, facing right -----
// Painted at low resolution without antialiasing, outlined one pixel wide,
// then scaled up with hard edges: the look of the 2019 sprites, with art of our own.

QPixmap pixelArt(const std::function<void(QPainter &)> &paint)
{
    constexpr int n = 64, scale = 4;
    QImage img(n, n, QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    {
        QPainter p(&img);
        p.setPen(Qt::NoPen);
        paint(p);
    }
    QImage out = img.copy();
    const QRgb ink = kInk.rgba();
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x) {
            if (qAlpha(img.pixel(x, y)) != 0)
                continue;
            const bool edge = (x > 0 && qAlpha(img.pixel(x - 1, y))) || (x < n - 1 && qAlpha(img.pixel(x + 1, y)))
                           || (y > 0 && qAlpha(img.pixel(x, y - 1))) || (y < n - 1 && qAlpha(img.pixel(x, y + 1)));
            if (edge)
                out.setPixel(x, y, ink);
        }
    return QPixmap::fromImage(out.scaled(n * scale, n * scale, Qt::IgnoreAspectRatio, Qt::FastTransformation));
}

// Filled rectangle in pixel coordinates (inclusive corners, easier to read off a grid).
void px(QPainter &p, int x0, int y0, int x1, int y1, const QColor &c)
{
    p.fillRect(QRect(QPoint(x0, y0), QPoint(x1, y1)), c);
}

void poly(QPainter &p, std::initializer_list<QPoint> pts, const QColor &c)
{
    p.setBrush(c);
    p.drawPolygon(QPolygon(QList<QPoint>(pts)));
}

const QColor kSkin(238, 186, 146), kSkinDark(196, 136, 104);
const QColor kMetal(150, 156, 172), kMetalDark(84, 88, 108), kGun(58, 60, 78);

// A courier: white hair, goggles, a cyan scarf streaming behind, a light pistol.
QPixmap speeder()
{
    return pixelArt([](QPainter &p) {
        const QColor suit(44, 50, 84), suitLit(70, 80, 126), cyan = kSpeeder, cyanDk = kSpeeder.darker(150);
        // scarf, trailing
        px(p, 20, 18, 28, 20, cyan);  px(p, 12, 20, 21, 22, cyan);  px(p, 6, 22, 13, 23, cyan);
        px(p, 20, 20, 28, 20, cyanDk); px(p, 12, 22, 21, 22, cyanDk);
        px(p, 2, 23, 7, 24, cyanDk);
        // back leg, pushing off
        px(p, 26, 36, 31, 44, suit);  px(p, 22, 44, 27, 51, suit);  px(p, 15, 50, 24, 54, kMetal);
        px(p, 15, 53, 24, 54, cyanDk);
        // back arm
        px(p, 24, 21, 27, 31, suit);  px(p, 24, 31, 27, 33, kSkinDark);
        // torso
        px(p, 26, 19, 38, 35, suitLit);
        px(p, 26, 19, 28, 35, suit);
        poly(p, {{29, 19}, {33, 19}, {38, 30}, {38, 34}}, cyan);           // diagonal stripe
        px(p, 26, 34, 38, 36, kGun);  px(p, 31, 34, 33, 36, kMetal);       // belt
        // front leg, striding forward
        px(p, 32, 37, 37, 45, suitLit); px(p, 36, 45, 41, 53, suitLit); px(p, 36, 45, 37, 53, suit);
        px(p, 36, 54, 46, 58, kMetal); px(p, 36, 57, 46, 58, cyanDk); px(p, 43, 54, 46, 55, cyan);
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
QPixmap bomber()
{
    return pixelArt([](QPainter &p) {
        const QColor robe = kBomber.darker(125), robeLit = kBomber, robeDk = kBomber.darker(190);
        const QColor leather(120, 76, 50), leatherDk(84, 52, 36), gold(250, 200, 70);
        // satchel of bombs on the back
        px(p, 12, 26, 22, 40, leather);  px(p, 12, 36, 22, 40, leatherDk);
        p.setBrush(kGun); p.drawEllipse(QRect(13, 20, 8, 8));  px(p, 15, 21, 16, 22, kMetal);
        // robe, flaring out
        poly(p, {{24, 20}, {40, 20}, {47, 56}, {17, 56}}, robe);
        poly(p, {{32, 20}, {40, 20}, {47, 56}, {36, 56}}, robeLit);
        poly(p, {{24, 20}, {27, 20}, {22, 56}, {17, 56}}, robeDk);
        px(p, 17, 54, 47, 56, robeDk);                                     // hem
        px(p, 22, 57, 29, 60, kGun);  px(p, 35, 57, 43, 60, kGun);         // boots
        // belt with buckle, bandolier of vials
        px(p, 21, 37, 44, 39, leatherDk); px(p, 31, 37, 34, 39, gold);
        poly(p, {{26, 21}, {29, 21}, {42, 36}, {39, 36}}, leather);
        px(p, 29, 24, 30, 26, QColor(120, 240, 140)); px(p, 33, 28, 34, 30, QColor(255, 220, 90));
        px(p, 37, 32, 38, 34, QColor(120, 220, 255));
        // hood, with its tip falling back
        p.setBrush(robe); p.drawEllipse(QRect(22, 3, 21, 21));
        poly(p, {{24, 6}, {14, 12}, {16, 14}, {26, 12}}, robe);
        p.setBrush(robeLit); p.drawEllipse(QRect(30, 4, 12, 10));
        p.setBrush(QColor(22, 12, 30)); p.drawEllipse(QRect(30, 9, 12, 12)); // face in shadow
        px(p, 33, 13, 34, 14, gold);  px(p, 38, 13, 39, 14, gold);          // eyes
        px(p, 33, 13, 33, 13, Qt::white); px(p, 38, 13, 38, 13, Qt::white);
        // front sleeve and hand holding the bomb
        poly(p, {{36, 23}, {46, 27}, {46, 32}, {35, 30}}, robeLit);
        px(p, 45, 28, 47, 31, kSkinDark);
        p.setBrush(kGun); p.drawEllipse(QRect(46, 24, 13, 13));
        px(p, 49, 26, 51, 27, kMetal);                                     // shine
        px(p, 52, 21, 53, 24, leather);                                    // fuse
        px(p, 53, 18, 55, 20, QColor(255, 170, 40)); px(p, 54, 17, 54, 17, QColor(255, 250, 180));
        px(p, 56, 17, 56, 17, QColor(255, 120, 40)); px(p, 51, 17, 51, 17, QColor(255, 120, 40));
    });
}

// A heavy walker mech: missile pod on the shoulder, a cannon for an arm.
QPixmap destroyer()
{
    return pixelArt([](QPainter &p) {
        const QColor o = kDestroyer, oLit = kDestroyer.lighter(125), oDk = kDestroyer.darker(150);
        // back leg
        px(p, 18, 40, 26, 48, oDk);   px(p, 17, 48, 27, 55, kMetalDark);  px(p, 13, 55, 29, 60, kGun);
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
        px(p, 32, 42, 41, 49, o);     px(p, 32, 42, 33, 49, oDk);
        px(p, 31, 49, 42, 55, kMetal); px(p, 31, 49, 42, 49, Qt::white);
        px(p, 30, 55, 48, 60, kGun);  px(p, 44, 55, 48, 57, kMetalDark);
        // cannon arm
        px(p, 40, 22, 48, 32, oDk);   px(p, 41, 22, 47, 24, o);
        px(p, 44, 25, 61, 35, kGun);  px(p, 44, 25, 61, 26, kMetalDark);
        px(p, 48, 28, 58, 29, kMetalDark); px(p, 48, 32, 58, 33, kMetalDark);
        px(p, 59, 27, 62, 34, kMetal); px(p, 61, 29, 62, 31, QColor(255, 170, 60));   // muzzle
    });
}

// ---- Enemies, facing down/at the player ---------------------------------

QPixmap smallEnemy()
{
    return canvas(256, 256, [](QPainter &p) {
        const QPointF c(128, 128);
        const QColor col = kSpeeder.darker(115);
        QPainterPath spikes;
        for (int i = 0; i < 16; ++i) {
            const double a = i * M_PI / 8;
            const double r = (i % 2 == 0) ? 118 : 74;
            const QPointF pt = c + QPointF(qCos(a) * r, qSin(a) * r);
            i == 0 ? spikes.moveTo(pt) : spikes.lineTo(pt);
        }
        spikes.closeSubpath();
        p.setPen(inkPen());
        p.setBrush(shaded(col, {10, 10, 236, 236}));
        p.drawPath(spikes);
        p.setBrush(shaded(col.lighter(120), {58, 58, 140, 140}));
        p.drawEllipse(c, 70, 70);
        // eye
        p.setBrush(Qt::white);
        p.drawEllipse(c + QPointF(0, 10), 34, 34);
        p.setBrush(kInk);
        p.drawEllipse(c + QPointF(0, 22), 16, 16);
    });
}

QPixmap mediumEnemy()
{
    return canvas(256, 256, [](QPainter &p) {
        const QColor col = kBomber.darker(110);
        // dome
        p.setPen(inkPen());
        p.setBrush(QColor(200, 240, 255, 200));
        p.drawEllipse(QRectF(78, 40, 100, 96));
        // little pilot
        p.setBrush(col.darker(130));
        p.drawEllipse(QRectF(108, 66, 40, 40));
        p.setBrush(Qt::white);
        p.drawEllipse(QPointF(128, 90), 9, 9);
        // saucer body
        p.setBrush(shaded(col, {10, 100, 236, 90}));
        p.drawEllipse(QRectF(10, 100, 236, 90));
        p.setBrush(shaded(col.darker(130), {40, 150, 176, 50}));
        p.drawEllipse(QRectF(40, 156, 176, 44));
        // lights
        for (int i = 0; i < 5; ++i)
            glow(p, {48.0 + i * 40, 146}, 12, QColor(255, 230, 120));
        // tractor beam hint
        p.setPen(Qt::NoPen);
        QLinearGradient g(128, 196, 128, 256);
        g.setColorAt(0, QColor(col.red(), col.green(), col.blue(), 120));
        g.setColorAt(1, QColor(col.red(), col.green(), col.blue(), 0));
        p.setBrush(g);
        QPainterPath beam;
        beam.moveTo(104, 196); beam.lineTo(152, 196); beam.lineTo(176, 256); beam.lineTo(80, 256);
        p.drawPath(beam);
    });
}

QPixmap bigEnemy()
{
    return canvas(256, 256, [](QPainter &p) {
        const QColor col = kDestroyer.darker(105);
        // legs
        for (int i = 0; i < 3; ++i) {
            part(p, {14.0 + i * 12, 150.0 + i * 26, 50, 18}, 9, col.darker(150));
            part(p, {192.0 - i * 12, 150.0 + i * 26, 50, 18}, 9, col.darker(150));
        }
        // armoured shell
        p.setPen(inkPen(7));
        p.setBrush(shaded(col, {36, 40, 184, 196}));
        p.drawRoundedRect(QRectF(36, 40, 184, 196), 70, 70);
        p.setPen(QPen(kInk, 5));
        p.drawLine(128, 48, 128, 226);
        p.drawArc(QRectF(56, 70, 144, 120), 200 * 16, 140 * 16);
        // horns
        p.setPen(inkPen());
        p.setBrush(QColor(240, 230, 210));
        QPainterPath horns;
        horns.moveTo(70, 70); horns.lineTo(40, 6); horns.lineTo(96, 52);
        horns.moveTo(186, 70); horns.lineTo(216, 6); horns.lineTo(160, 52);
        p.drawPath(horns);
        // angry eyes
        glow(p, {96, 196}, 22, QColor(255, 60, 40));
        glow(p, {160, 196}, 22, QColor(255, 60, 40));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 230, 160));
        p.drawEllipse(QPointF(96, 196), 9, 9);
        p.drawEllipse(QPointF(160, 196), 9, 9);
    });
}

QPixmap bossEnemy()
{
    return canvas(384, 384, [](QPainter &p) {
        // wings
        p.setPen(inkPen(7));
        p.setBrush(shaded(kBoss.darker(150), {0, 60, 384, 220}));
        QPainterPath wings;
        wings.moveTo(192, 120);
        wings.lineTo(10, 60); wings.lineTo(40, 200); wings.lineTo(0, 280); wings.lineTo(150, 240);
        wings.lineTo(234, 240); wings.lineTo(384, 280); wings.lineTo(344, 200); wings.lineTo(374, 60);
        wings.closeSubpath();
        p.drawPath(wings);
        // skull core
        p.setBrush(shaded(kBoss, {92, 50, 200, 250}));
        p.drawRoundedRect(QRectF(92, 50, 200, 250), 90, 90);
        // crown spikes
        p.setBrush(QColor(250, 230, 200));
        QPainterPath crown;
        for (int i = 0; i < 5; ++i) {
            const double x = 118 + i * 37;
            crown.moveTo(x - 14, 72); crown.lineTo(x, i % 2 ? 18 : 30); crown.lineTo(x + 14, 72);
        }
        p.drawPath(crown);
        // eyes and jaw
        glow(p, {150, 180}, 40, QColor(255, 220, 60));
        glow(p, {234, 180}, 40, QColor(255, 220, 60));
        p.setPen(inkPen());
        p.setBrush(kInk);
        p.drawRoundedRect(QRectF(140, 236, 104, 46), 16, 16);
        p.setPen(QPen(QColor(250, 230, 200), 6));
        for (int i = 0; i < 4; ++i)
            p.drawLine(QPointF(160 + i * 22, 240), QPointF(160 + i * 22, 278));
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

QPixmap bossOrb()
{
    return canvas(64, 64, [](QPainter &p) {
        glow(p, {32, 32}, 31, kBoss);
        p.setPen(QPen(QColor(255, 220, 60), 4));
        p.setBrush(QColor(120, 10, 40));
        p.drawEllipse(QPointF(32, 32), 13, 13);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 240, 200));
        p.drawEllipse(QPointF(28, 28), 4, 4);
    });
}

// ---- Background -----------------------------------------------------------

double ridge(double x, double seed, double base, double amp)
{
    return base - amp * (0.55 * qSin(x * 0.0041 + seed) + 0.3 * qSin(x * 0.0113 + seed * 2.1)
                         + 0.15 * qSin(x * 0.031 + seed * 3.7));
}

QPixmap background()
{
    return canvas(1920, 1080, [](QPainter &p) {
        QLinearGradient sky(0, 0, 0, 760);
        sky.setColorAt(0, QColor(34, 20, 58));
        sky.setColorAt(0.6, QColor(92, 56, 104));
        sky.setColorAt(1, QColor(150, 98, 130));
        p.fillRect(0, 0, 1920, 760, sky);

        // stars (deterministic)
        quint32 s = 1234567;
        auto rnd = [&s] { s = s * 1664525u + 1013904223u; return (s >> 8) / double(1 << 24); };
        p.setPen(Qt::NoPen);
        for (int i = 0; i < 180; ++i) {
            p.setBrush(QColor(255, 240, 255, int(80 + rnd() * 150)));
            p.drawEllipse(QPointF(rnd() * 1920, rnd() * 460), 1.2 + rnd() * 1.6, 1.2 + rnd() * 1.6);
        }

        // two moons
        p.setBrush(QColor(236, 210, 220));
        p.drawEllipse(QPointF(520, 300), 130, 130);
        p.setBrush(QColor(200, 160, 185));
        for (QPointF crater : {QPointF(480, 260), QPointF(570, 340), QPointF(530, 380), QPointF(450, 330)})
            p.drawEllipse(crater, 18, 18);
        p.setBrush(QColor(236, 210, 220, 220));
        p.drawEllipse(QPointF(1140, 420), 56, 56);

        // three mountain layers, far to near
        const QColor layers[] = {QColor(128, 92, 128), QColor(96, 66, 104), QColor(74, 52, 84)};
        for (int l = 0; l < 3; ++l) {
            QPainterPath m;
            m.moveTo(0, 1080);
            for (int x = 0; x <= 1920; x += 8)
                m.lineTo(x, ridge(x, 1.3 + l * 2.7, 520 + l * 80, 90 - l * 15));
            m.lineTo(1920, 1080);
            m.closeSubpath();
            p.setBrush(layers[l]);
            p.drawPath(m);
        }

        // ground
        QLinearGradient ground(0, 740, 0, 1080);
        ground.setColorAt(0, QColor(122, 58, 80));
        ground.setColorAt(1, QColor(160, 80, 90));
        p.fillRect(0, 740, 1920, 340, ground);
        for (int i = 0; i < 70; ++i) {
            const double y = 760 + rnd() * 300;
            const double w = 40 + rnd() * 160;
            p.setBrush(rnd() < 0.5 ? QColor(184, 96, 100, 160) : QColor(90, 46, 70, 140));
            p.drawEllipse(QPointF(rnd() * 1920, y), w, w * 0.12);
        }
    });
}

} // namespace

namespace Placeholders {

QStringList names()
{
    return {"speeder", "bomber", "destroyer", "small", "medium", "big", "nemesis",
            "speederbullet", "bomberbullet", "destroyerbullet", "nemesisbullet", "bossorb", "background"};
}

QPixmap draw(const QString &name)
{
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
    if (name == "background")      return background();
    return {};
}

} // namespace Placeholders
