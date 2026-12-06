#include "art/Placeholders.h"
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

void visor(QPainter &p, QRectF r, const QColor &light)
{
    p.setPen(inkPen(4));
    p.setBrush(kVisor);
    p.drawRoundedRect(r, r.height() / 2, r.height() / 2);
    p.setPen(QPen(light.lighter(140), 4, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(r.left() + r.width() * 0.35, r.center().y()),
               QPointF(r.right() - r.height() * 0.4, r.center().y()));
}

// ---- Player ships (characters), 256x256, facing right -------------------

QPixmap speeder()
{
    return canvas(256, 256, [](QPainter &p) {
        // speed streaks trailing behind
        p.setPen(QPen(QColor(kSpeeder.red(), kSpeeder.green(), kSpeeder.blue(), 110), 6, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(20, 120, 70, 120);
        p.drawLine(34, 145, 78, 145);
        p.drawLine(26, 170, 66, 170);
        // legs (mid-stride)
        part(p, {98, 176, 26, 74}, 12, kSpeeder.darker(130));
        part(p, {134, 176, 26, 74}, 12, kSpeeder);
        part(p, {92, 236, 40, 16}, 8, kInk.lighter(250));
        part(p, {130, 236, 44, 16}, 8, kInk.lighter(250));
        // back arm
        part(p, {88, 108, 22, 66}, 11, kSpeeder.darker(130));
        // torso
        part(p, {92, 92, 76, 96}, 26, kSpeeder);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 170));
        p.drawEllipse(QPointF(140, 126), 10, 10);   // chest light
        // front arm + blaster
        part(p, {146, 112, 52, 20}, 10, kSpeeder.darker(110));
        part(p, {190, 104, 30, 24}, 6, kInk.lighter(300));
        // head
        p.setPen(inkPen());
        p.setBrush(shaded(kSpeeder.lighter(110), {94, 24, 72, 72}));
        p.drawEllipse(QRectF(94, 24, 72, 72));
        visor(p, {124, 46, 50, 22}, kSpeeder);
        // antenna
        p.setPen(inkPen(4));
        p.drawLine(112, 30, 98, 8);
        glow(p, {98, 8}, 9, kSpeeder);
    });
}

QPixmap bomber()
{
    return canvas(256, 256, [](QPainter &p) {
        // bomb backpack
        p.setPen(inkPen());
        p.setBrush(shaded(kInk.lighter(260), {28, 80, 80, 80}));
        p.drawEllipse(QRectF(28, 80, 80, 80));
        p.setPen(inkPen(4));
        p.drawLine(QPointF(52, 86), QPointF(40, 62));
        glow(p, {40, 60}, 14, QColor(255, 210, 80));
        // stubby legs
        part(p, {92, 200, 30, 50}, 12, kBomber.darker(140));
        part(p, {138, 200, 30, 50}, 12, kBomber.darker(120));
        part(p, {84, 236, 46, 16}, 8, kInk.lighter(250));
        part(p, {132, 236, 46, 16}, 8, kInk.lighter(250));
        // round body
        p.setPen(inkPen());
        p.setBrush(shaded(kBomber, {66, 92, 136, 128}));
        p.drawEllipse(QRectF(66, 92, 136, 128));
        // belt
        p.setPen(inkPen(5));
        p.setBrush(kInk.lighter(200));
        p.drawRoundedRect(QRectF(70, 160, 128, 16), 8, 8);
        // arm holding a bomb
        part(p, {160, 128, 44, 22}, 11, kBomber.darker(115));
        p.setPen(inkPen());
        p.setBrush(shaded(kInk.lighter(260), {196, 116, 44, 44}));
        p.drawEllipse(QRectF(196, 116, 44, 44));
        // head dome
        p.setPen(inkPen());
        p.setBrush(shaded(kBomber.lighter(115), {96, 30, 80, 76}));
        p.drawEllipse(QRectF(96, 30, 80, 76));
        visor(p, {130, 54, 52, 24}, kBomber);
    });
}

QPixmap destroyer()
{
    return canvas(256, 256, [](QPainter &p) {
        // thick legs
        part(p, {72, 172, 40, 70}, 8, kDestroyer.darker(140));
        part(p, {136, 172, 40, 70}, 8, kDestroyer.darker(115));
        part(p, {62, 232, 58, 20}, 6, kInk.lighter(250));
        part(p, {128, 232, 60, 20}, 6, kInk.lighter(250));
        // shoulder pod behind
        part(p, {36, 70, 50, 70}, 10, kDestroyer.darker(130));
        for (int i = 0; i < 3; ++i) {
            p.setPen(Qt::NoPen);
            p.setBrush(kInk);
            p.drawEllipse(QPointF(61, 86 + i * 18), 6, 6);
        }
        // boxy torso with panels
        part(p, {62, 84, 128, 100}, 14, kDestroyer);
        p.setPen(QPen(kInk, 4));
        p.drawLine(82, 150, 170, 150);
        p.drawLine(126, 96, 126, 150);
        glow(p, {104, 122}, 14, QColor(255, 240, 200));
        // cannon arm
        part(p, {150, 118, 64, 34}, 10, kDestroyer.darker(110));
        part(p, {206, 110, 42, 50}, 8, kInk.lighter(280));
        p.setPen(Qt::NoPen);
        p.setBrush(kInk);
        p.drawEllipse(QPointF(242, 135), 9, 14);
        // small head
        part(p, {108, 40, 66, 50}, 14, kDestroyer.lighter(110));
        visor(p, {134, 54, 48, 20}, kDestroyer);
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
