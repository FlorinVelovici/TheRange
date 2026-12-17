#include "art/Icons.h"
#include <QHash>
#include <QtMath>
#include "art/Art.h"
#include "art/PixelArt.h"

using PixelArt::oval;
using PixelArt::pixelArt;
using PixelArt::poly;
using PixelArt::px;

namespace {

constexpr int kGrid = 24;   // icons are drawn on a 24x24 grid
constexpr int kScale = 4;   // and shown at 96x96

const QColor kWhite(250, 246, 255);
const QColor kGold(255, 214, 90), kGoldDark(190, 130, 40);
const QColor kCyan(54, 214, 255), kMagenta(224, 76, 255), kOrange(255, 154, 46);
const QColor kRed(255, 80, 100), kPink(255, 150, 185);

// ---- Symbols, roughly within 5..19 of the grid ----------------------------

void heart(QPainter &p, const QColor &c)
{
    oval(p, 5, 6, 8, 8, c);
    oval(p, 11, 6, 8, 8, c);
    poly(p, {{5, 11}, {19, 11}, {13, 18}, {11, 18}}, c);
    px(p, 7, 8, 8, 9, c.lighter(150));   // shine
}

void shield(QPainter &p, const QColor &c)
{
    poly(p, {{6, 5}, {18, 5}, {18, 11}, {13, 18}, {11, 18}, {6, 11}}, c);
    poly(p, {{12, 5}, {18, 5}, {18, 11}, {13, 18}, {12, 18}}, c.darker(125));
    px(p, 8, 7, 9, 10, c.lighter(140));
}

void bolt(QPainter &p, const QColor &c)
{
    poly(p, {{14, 3}, {6, 13}, {11, 13}, {9, 20}, {18, 9}, {13, 9}, {15, 3}}, c);
    px(p, 12, 5, 12, 7, c.lighter(140));
}

void bomb(QPainter &p, const QColor &spark)
{
    oval(p, 5, 8, 12, 12, QColor(60, 56, 80));
    px(p, 13, 6, 15, 8, QColor(110, 104, 130));    // cap
    px(p, 15, 4, 16, 5, QColor(150, 100, 60));     // fuse
    px(p, 17, 2, 18, 3, spark);                    // spark
    px(p, 16, 1, 16, 1, kWhite);
    px(p, 19, 3, 19, 3, kWhite);
    px(p, 7, 10, 8, 12, QColor(130, 124, 160));    // shine
}

void star(QPainter &p, QPointF c, double r, const QColor &col)
{
    QPolygon pts;
    for (int i = 0; i < 10; ++i) {
        const double a = -M_PI / 2 + i * M_PI / 5;
        const double rr = i % 2 ? r * 0.45 : r;
        pts << QPoint(qRound(c.x() + qCos(a) * rr), qRound(c.y() + qSin(a) * rr));
    }
    p.setBrush(col);
    p.drawPolygon(pts);
}

void ring(QPainter &p, int x, int y, int w, int h, const QColor &c, const QColor &inside)
{
    oval(p, x, y, w, h, c);
    oval(p, x + 2, y + 2, w - 4, h - 4, inside);
}

void crosshair(QPainter &p, const QColor &c, const QColor &disc)
{
    ring(p, 6, 6, 13, 13, c, disc);
    px(p, 12, 3, 12, 8, c);
    px(p, 12, 17, 12, 21, c);
    px(p, 3, 12, 8, 12, c);
    px(p, 17, 12, 21, 12, c);
    px(p, 11, 11, 13, 13, kRed);
}

void flag(QPainter &p, const QColor &c)
{
    px(p, 7, 4, 8, 20, QColor(200, 190, 210));
    poly(p, {{9, 4}, {18, 5}, {16, 8}, {18, 12}, {9, 11}}, c);
    px(p, 10, 5, 12, 6, c.lighter(140));
    px(p, 5, 19, 11, 20, QColor(120, 90, 70));      // the ground it stands in
}

void skull(QPainter &p)
{
    const QColor bone(240, 230, 210), dark(40, 20, 30);
    oval(p, 6, 4, 12, 11, bone);
    px(p, 8, 13, 15, 17, bone);
    px(p, 8, 8, 10, 10, dark);
    px(p, 13, 8, 15, 10, dark);
    px(p, 11, 12, 12, 12, dark);
    px(p, 10, 16, 10, 17, dark);
    px(p, 13, 16, 13, 17, dark);
}

void crown(QPainter &p)
{
    poly(p, {{4, 8}, {8, 12}, {12, 5}, {16, 12}, {20, 8}, {18, 18}, {6, 18}}, kGold);
    px(p, 6, 16, 18, 18, kGoldDark);
    px(p, 11, 12, 12, 13, kRed);
    px(p, 7, 14, 7, 14, kCyan);
    px(p, 16, 14, 16, 14, kMagenta);
}

void hourglass(QPainter &p)
{
    const QColor wood(170, 110, 60), glass(210, 235, 255), sand(255, 210, 120);
    px(p, 6, 4, 17, 5, wood);
    px(p, 6, 18, 17, 19, wood);
    poly(p, {{7, 6}, {16, 6}, {12, 11}, {11, 11}}, glass);
    poly(p, {{11, 12}, {12, 12}, {16, 17}, {7, 17}}, glass);
    poly(p, {{9, 8}, {14, 8}, {12, 10}, {11, 10}}, sand);
    poly(p, {{11, 14}, {12, 14}, {15, 17}, {8, 17}}, sand);
    px(p, 11, 11, 12, 13, sand);
}

void calendar(QPainter &p)
{
    px(p, 5, 6, 18, 19, kWhite);
    px(p, 5, 6, 18, 9, kRed);
    px(p, 8, 4, 8, 7, QColor(120, 110, 140));
    px(p, 15, 4, 15, 7, QColor(120, 110, 140));
    const QColor dark(60, 40, 70);
    px(p, 11, 11, 12, 17, dark);   // "1"
    px(p, 10, 12, 10, 12, dark);
    px(p, 10, 17, 13, 17, dark);
}

void clock(QPainter &p, const QColor &face)
{
    oval(p, 5, 5, 14, 14, face);
    const QColor dark(50, 30, 60);
    px(p, 11, 7, 12, 12, dark);
    px(p, 12, 11, 16, 12, dark);
    px(p, 11, 6, 12, 6, face.darker(140));
}

void flame(QPainter &p)
{
    poly(p, {{12, 3}, {17, 10}, {18, 15}, {15, 20}, {9, 20}, {6, 15}, {7, 10}, {10, 12}}, kOrange);
    poly(p, {{12, 10}, {15, 15}, {14, 19}, {10, 19}, {9, 15}}, QColor(255, 220, 90));
    px(p, 11, 17, 12, 19, kWhite);
}

void threeColours(QPainter &p)
{
    oval(p, 3, 10, 9, 9, kCyan);
    oval(p, 8, 4, 9, 9, kMagenta);
    oval(p, 13, 10, 9, 9, kOrange);
    px(p, 5, 12, 6, 13, kCyan.lighter(140));
    px(p, 10, 6, 11, 7, kMagenta.lighter(140));
    px(p, 15, 12, 16, 13, kOrange.lighter(140));
}

void planet(QPainter &p)
{
    oval(p, 6, 11, 12, 9, QColor(70, 170, 120));
    px(p, 8, 13, 10, 14, QColor(60, 120, 200));
    px(p, 13, 16, 15, 17, QColor(60, 120, 200));
    star(p, {7, 8}, 3, kGold);
    star(p, {12, 6}, 3, kGold);
    star(p, {17, 8}, 3, kGold);
}

void constellation(QPainter &p)
{
    const QPoint pts[] = {{6, 15}, {9, 8}, {14, 11}, {17, 6}, {17, 17}};
    p.setPen(QPen(QColor(200, 210, 255), 1));
    for (int i = 0; i + 1 < 5; ++i)
        p.drawLine(pts[i], pts[i + 1]);
    p.setPen(Qt::NoPen);
    for (const QPoint &s : pts)
        star(p, s, 3, kGold);
}

void bullets(QPainter &p, const QColor &c)
{
    for (const QPoint o : {QPoint(0, 0), QPoint(7, 3)}) {
        poly(p, {{7 + o.x(), 4 + o.y()}, {10 + o.x(), 7 + o.y()}, {10 + o.x(), 15 + o.y()}, {4 + o.x(), 15 + o.y()},
                 {4 + o.x(), 7 + o.y()}}, c);
        px(p, 4 + o.x(), 13 + o.y(), 10 + o.x(), 15 + o.y(), c.darker(140));
        px(p, 5 + o.x(), 7 + o.y(), 5 + o.x(), 10 + o.y(), c.lighter(140));
    }
}

void arrow(QPainter &p, const QColor &c)
{
    poly(p, {{6, 10}, {13, 10}, {13, 6}, {20, 12}, {13, 18}, {13, 14}, {6, 14}}, c);
    px(p, 2, 9, 4, 9, c.darker(120));   // speed lines
    px(p, 1, 12, 4, 12, c.darker(120));
    px(p, 2, 15, 4, 15, c.darker(120));
}

void heartPlus(QPainter &p)
{
    heart(p, kRed);
    px(p, 16, 2, 17, 8, kWhite);
    px(p, 14, 4, 19, 5, kWhite);
}

void chainLinks(QPainter &p, const QColor &c, const QColor &disc)
{
    ring(p, 3, 7, 11, 9, c, disc);
    ring(p, 10, 9, 11, 9, c, disc);
    px(p, 10, 9, 11, 10, c);   // the links pass through each other
}

void undo(QPainter &p, const QColor &c, const QColor &disc)
{
    ring(p, 6, 6, 13, 13, c, disc);
    px(p, 5, 12, 11, 19, disc);   // open at the bottom left
    poly(p, {{3, 11}, {10, 11}, {6, 16}}, c);
}

void absorb(QPainter &p)
{
    oval(p, 10, 6, 11, 11, kOrange);
    px(p, 12, 8, 13, 9, QColor(255, 220, 150));
    oval(p, 2, 4, 5, 5, kCyan);
    oval(p, 2, 15, 5, 5, kMagenta);
    px(p, 7, 7, 9, 8, QColor(180, 230, 255));
    px(p, 7, 16, 9, 17, QColor(240, 180, 255));
}

void pierce(QPainter &p, const QColor &c)
{
    ring(p, 9, 6, 8, 12, kMagenta, QColor(60, 35, 70));
    px(p, 2, 11, 18, 12, c);
    poly(p, {{17, 8}, {22, 12}, {17, 15}}, c);
    px(p, 2, 9, 3, 14, c.darker(130));   // fletching
}

void dynamite(QPainter &p)
{
    px(p, 7, 9, 16, 19, QColor(220, 60, 60));
    px(p, 7, 12, 16, 13, QColor(240, 220, 200));
    px(p, 8, 10, 9, 18, QColor(240, 110, 110));
    px(p, 12, 5, 12, 8, QColor(150, 100, 60));
    px(p, 13, 3, 15, 4, QColor(150, 100, 60));
    px(p, 16, 1, 17, 2, QColor(255, 220, 90));
}

// ---- Frames ---------------------------------------------------------------

QPixmap medal(const QColor &disc, const std::function<void(QPainter &)> &symbol)
{
    return pixelArt(kGrid, kScale, [&](QPainter &p) {
        oval(p, 0, 0, 24, 24, kGoldDark);
        oval(p, 1, 1, 22, 22, kGold);
        oval(p, 3, 3, 18, 18, disc);
        px(p, 6, 3, 9, 3, kGold.lighter(130));   // shine on the rim
        px(p, 3, 7, 3, 9, kGold.lighter(130));
        symbol(p);
    });
}

QPixmap hexBadge(const std::function<void(QPainter &)> &symbol)
{
    const QColor rim(140, 230, 255), inside(30, 50, 84);
    return pixelArt(kGrid, kScale, [&](QPainter &p) {
        poly(p, {{12, 0}, {23, 6}, {23, 17}, {12, 23}, {0, 17}, {0, 6}}, rim.darker(160));
        poly(p, {{12, 1}, {22, 6}, {22, 17}, {12, 22}, {1, 17}, {1, 6}}, rim);
        poly(p, {{12, 3}, {20, 7}, {20, 16}, {12, 20}, {3, 16}, {3, 7}}, inside);
        symbol(p);
    });
}

QPixmap card(const std::function<void(QPainter &)> &symbol)
{
    const QColor rim(255, 200, 90), inside(64, 36, 74);
    return pixelArt(kGrid, kScale, [&](QPainter &p) {
        poly(p, {{3, 0}, {20, 0}, {23, 3}, {23, 20}, {20, 23}, {3, 23}, {0, 20}, {0, 3}}, rim.darker(150));
        poly(p, {{3, 1}, {20, 1}, {22, 3}, {22, 20}, {20, 22}, {3, 22}, {1, 20}, {1, 3}}, rim);
        px(p, 3, 3, 20, 20, inside);
        px(p, 3, 3, 20, 4, inside.lighter(130));
        symbol(p);
    });
}

QPixmap gem(const QColor &c, const std::function<void(QPainter &)> &symbol)
{
    return pixelArt(kGrid, kScale, [&](QPainter &p) {
        poly(p, {{12, 0}, {23, 11}, {23, 12}, {12, 23}, {11, 23}, {0, 12}, {0, 11}, {11, 0}}, c.darker(160));
        poly(p, {{12, 1}, {22, 11}, {12, 21}, {1, 11}}, c);
        poly(p, {{12, 1}, {22, 11}, {12, 11}}, c.lighter(125));   // facets
        poly(p, {{1, 11}, {12, 11}, {12, 21}}, c.darker(115));
        px(p, 7, 6, 8, 7, QColor(255, 255, 255, 220));            // sparkle
        // The symbol over a dark copy of itself, so it stands out on any facet.
        p.save();
        p.translate(1, 1);
        QImage shadow(kGrid, kGrid, QImage::Format_ARGB32);
        shadow.fill(Qt::transparent);
        {
            QPainter sp(&shadow);
            sp.setPen(Qt::NoPen);
            symbol(sp);
            sp.setCompositionMode(QPainter::CompositionMode_SourceIn);
            sp.fillRect(shadow.rect(), c.darker(220));
        }
        p.drawImage(0, 0, shadow);
        p.restore();
        symbol(p);
    });
}

// A sprite of the game (a boss) in the middle of a medal.
QPixmap withSprite(QPixmap frame, const QString &sprite)
{
    const QPixmap s = Art::get(sprite).pixmap;
    if (s.isNull())
        return frame;
    QPainter p(&frame);
    const QSizeF size = QSizeF(s.size()).scaled(QSizeF(58, 58), Qt::KeepAspectRatio);
    p.drawPixmap(QRectF(QPointF(48 - size.width() / 2, 50 - size.height() / 2), size), s, s.rect());
    return frame;
}

template <typename Key>
const QPixmap &cached(QHash<int, QPixmap> &cache, Key key, const std::function<QPixmap()> &make)
{
    auto it = cache.find(int(key));
    if (it == cache.end())
        it = cache.insert(int(key), make());
    return *it;
}

} // namespace

namespace Icons {

QPixmap achievement(Achievement a)
{
    static QHash<int, QPixmap> cache;
    return cached(cache, a, [a]() -> QPixmap {
        const QColor night(36, 26, 62);
        switch (a) {
        case Achievement::FirstClear:    return medal({50, 150, 90}, [](QPainter &p) { flag(p, kWhite); });
        case Achievement::Untouchable:   return medal({150, 50, 90}, [](QPainter &p) { heart(p, kPink); });
        case Achievement::Sharpshooter:  return medal({150, 36, 50}, [](QPainter &p) { crosshair(p, kWhite, {150, 36, 50}); });
        case Achievement::ComboArtist:   return medal({110, 46, 30}, [](QPainter &p) { flame(p); });
        case Achievement::ChainReaction: return medal(night, [](QPainter &p) { threeColours(p); });
        case Achievement::HardBoiled:    return medal({100, 24, 36}, [](QPainter &p) { skull(p); });
        case Achievement::Nemesis:       return withSprite(medal(night, [](QPainter &) {}), "nemesis");
        case Achievement::Warden:        return withSprite(medal({30, 50, 90}, [](QPainter &) {}), "warden");
        case Achievement::Hive:          return withSprite(medal({30, 70, 40}, [](QPainter &) {}), "hive");
        case Achievement::Prism:         return withSprite(medal({90, 36, 30}, [](QPainter &) {}), "prism");
        case Achievement::Chroma:        return withSprite(medal(night, [](QPainter &) {}), "chroma");
        case Achievement::FlawlessBoss:  return medal({80, 44, 120}, [](QPainter &p) { crown(p); });
        case Achievement::StarCollector: return medal({40, 70, 150}, [](QPainter &p) { star(p, {12, 12}, 8, kGold); });
        case Achievement::WorldPerfect:  return medal({28, 52, 96}, [](QPainter &p) { planet(p); });
        case Achievement::AllStars:      return medal({18, 18, 54}, [](QPainter &p) { constellation(p); });
        case Achievement::Survivor:      return medal({28, 100, 104}, [](QPainter &p) { hourglass(p); });
        case Achievement::DailyRun:      return medal({40, 88, 170}, [](QPainter &p) { calendar(p); });
        case Achievement::Gemini:        return withSprite(medal({24, 60, 70}, [](QPainter &) {}), "gemini");
        }
        return medal(night, [](QPainter &) {});
    });
}

QPixmap perk(Perk perkKind)
{
    static QHash<int, QPixmap> cache;
    return cached(cache, perkKind, [perkKind]() -> QPixmap {
        switch (perkKind) {
        case Perk::SpareHeart:    return hexBadge([](QPainter &p) { heart(p, kRed); });
        case Perk::PrimedNuke:    return hexBadge([](QPainter &p) { bomb(p, QColor(255, 200, 80)); });
        case Perk::OpeningShield: return hexBadge([](QPainter &p) { shield(p, QColor(120, 220, 255)); });
        case Perk::LongFuse:      return hexBadge([](QPainter &p) { dynamite(p); });
        }
        return hexBadge([](QPainter &) {});
    });
}

QPixmap upgrade(Upgrade u)
{
    static QHash<int, QPixmap> cache;
    return cached(cache, u, [u]() -> QPixmap {
        const QColor inside(64, 36, 74);
        switch (u) {
        case Upgrade::QuickHands:  return card([](QPainter &p) { bullets(p, QColor(255, 210, 80)); });
        case Upgrade::Swift:       return card([](QPainter &p) { arrow(p, kCyan); });
        case Upgrade::ThickSkin:   return card([](QPainter &p) { heartPlus(p); });
        case Upgrade::SteadyCombo: return card([](QPainter &p) { clock(p, kWhite); });
        case Upgrade::ChainMaster: return card([inside](QPainter &p) { chainLinks(p, QColor(200, 200, 220), inside); });
        case Upgrade::Forgiving:   return card([inside](QPainter &p) { undo(p, QColor(140, 230, 150), inside); });
        case Upgrade::Absorber:    return card([](QPainter &p) { absorb(p); });
        case Upgrade::Piercing:    return card([](QPainter &p) { pierce(p, kWhite); });
        }
        return card([](QPainter &) {});
    });
}

QPixmap powerUp(int kind)
{
    static QHash<int, QPixmap> cache;
    return cached(cache, kind, [kind]() -> QPixmap {
        switch (kind) {
        case 0:  return gem(QColor(110, 200, 255), [](QPainter &p) { shield(p, QColor(40, 96, 200)); });
        case 1:  return gem(QColor(255, 190, 50), [](QPainter &p) { bolt(p, kWhite); });
        case 2:  return gem(QColor(255, 80, 120), [](QPainter &p) { heart(p, kWhite); });
        default: return gem(QColor(255, 130, 50), [](QPainter &p) { bomb(p, QColor(255, 240, 160)); });
        }
    });
}

QPixmap locked(const QPixmap &icon)
{
    static QHash<qint64, QPixmap> cache;
    auto it = cache.find(icon.cacheKey());
    if (it != cache.end())
        return *it;
    QImage img = icon.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            const int g = qGray(line[x]) * 55 / 100 + 20;
            line[x] = qRgba(g, g, g + 8, qAlpha(line[x]));
        }
    }
    return *cache.insert(icon.cacheKey(), QPixmap::fromImage(img));
}

} // namespace Icons
