#include "art/Art.h"
#include "art/Skins.h"
#include <QDir>
#include <QFile>
#include <QPainter>
#include <QtMath>
#include <QHash>
#include "art/Placeholders.h"

namespace {

// Facts about the 2019 images (only used when they are present locally).
struct OriginalInfo { bool facesLeft; bool hasShadow; };
OriginalInfo originalInfo(const QString &name)
{
    if (name == "destroyer") return {true, false};
    if (name == "bomber")    return {false, true};
    return {false, false};
}

QString originalAlias(const QString &name)
{
    return name == "background" ? QStringLiteral("backgro22") : name;
}

} // namespace

namespace Art {

namespace {
bool g_symbols = false;
int g_skin = 0;

// Which colour group a sprite belongs to (-1: none).
int symbolGroup(const QString &name)
{
    const QString base = name.section('@', 0, 0);
    // Mechanic enemies take any colour: Art::tinted adds their symbol.
    if (base == "speeder" || base == "small" || base == "orb_speeder" || base == "meteor_speeder")        return 0;
    if (base == "bomber" || base == "medium" || base == "orb_bomber" || base == "meteor_bomber")          return 1;
    if (base == "destroyer" || base == "big" || base == "orb_destroyer" || base == "meteor_destroyer")    return 2;
    return -1;
}

QPixmap withSymbol(const QPixmap &in, int group)
{
    QPixmap out = in;
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    const double b = qMax(12.0, qMin(out.width(), out.height()) * 0.36);
    const QRectF r(out.width() - b - b * 0.08, b * 0.08, b, b);
    p.setPen(QPen(QColor(10, 10, 20), b * 0.16, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::white);
    const QRectF in2 = r.adjusted(b * 0.12, b * 0.12, -b * 0.12, -b * 0.12);
    switch (group) {
    case 0: p.drawPolygon(QPolygonF({QPointF(in2.center().x(), in2.top()), in2.bottomRight(), in2.bottomLeft()})); break;
    case 1: p.drawRect(in2.adjusted(b * 0.05, b * 0.05, -b * 0.05, -b * 0.05)); break;
    default: p.drawEllipse(in2); break;
    }
    return out;
}
} // namespace

void setSymbols(bool on) { g_symbols = on; }
bool symbols() { return g_symbols; }
void setSkin(int skin) { g_skin = qBound(0, skin, Skins::kSkinCount - 1); }
int skin() { return g_skin; }
QPixmap plain(const QString &name)
{
    const int was = g_skin;
    g_skin = 0;
    const QPixmap out = get(name).pixmap;
    g_skin = was;
    return out;
}
QString cacheTag()
{
    QString tag = g_symbols ? QStringLiteral("#sym") : QString();
    if (g_skin > 0)
        tag += QString("#skin%1").arg(g_skin);
    return tag;
}

static bool isCharacter(const QString &name)
{
    const QString base = name.section('@', 0, 0);
    return base == "speeder" || base == "bomber" || base == "destroyer";
}

const Sprite &get(const QString &name)
{
    static QHash<QString, Sprite> cache;
    const int group = g_symbols ? symbolGroup(name) : -1;
    const bool skinned = g_skin > 0 && isCharacter(name);
    const QString key = group >= 0 || skinned ? name + cacheTag() : name;
    auto it = cache.find(key);
    if (it != cache.end())
        return *it;

    Sprite s;
    const QString original = QString(":/original/%1.png").arg(originalAlias(name));
    if (QFile::exists(original)) {
        s.pixmap = QPixmap(original);
        const auto info = originalInfo(name);
        s.facesLeft = info.facesLeft;
        s.hasShadow = info.hasShadow;
        s.original = true;
    } else {
        s.pixmap = Placeholders::draw(name);
    }
    if (skinned)
        s.pixmap = Skins::apply(s.pixmap, Skins::Skin(g_skin));
    if (group >= 0 && !s.pixmap.isNull())
        s.pixmap = withSymbol(s.pixmap, group);
    return *cache.insert(key, s);
}

QPixmap whiteOf(const QPixmap &pixmap)
{
    static QHash<qint64, QPixmap> cache;
    if (auto it = cache.find(pixmap.cacheKey()); it != cache.end())
        return *it;
    QPixmap out(pixmap.size());
    out.fill(Qt::transparent);
    {
        QPainter p(&out);
        p.drawPixmap(0, 0, pixmap);
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(out.rect(), QColor(255, 255, 255));
    }
    return *cache.insert(pixmap.cacheKey(), out);
}

namespace {
// `sprite` (already scaled to fit inside `size` with room for the outline)
// on a transparent `size` canvas, standing on the bottom edge, with an
// outline of `color` around its shape.
QPixmap withOutline(const QPixmap &sprite, const QColor &color, QSize size, int pad)
{
    QPixmap shape(sprite.size());
    shape.fill(Qt::transparent);
    {
        QPainter p(&shape);
        p.drawPixmap(0, 0, sprite);
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(shape.rect(), color);
    }
    QPixmap out(size);
    out.fill(Qt::transparent);
    {
        QPainter p(&out);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        // Same placement Entity uses: centred, standing on the bottom edge.
        const QPointF at((size.width() - sprite.width()) / 2.0, size.height() - pad - sprite.height());
        for (int i = 0; i < 16; ++i) {
            const double a = i * M_PI / 8;
            p.drawPixmap(at + QPointF(qCos(a) * pad, qSin(a) * pad), shape);
        }
        p.drawPixmap(at, sprite);
    }
    return out;
}

int padFor(QSize size) { return qMax(4, size.width() / 18); }

// Greys become shades of `color`; other pixels (eyes, ink) stay as drawn.
// Done on the full-size pixel art, before any smooth scaling blends pixels.
QImage tintImage(const QImage &in, const QColor &color)
{
    QImage img = in.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            const QRgb c = line[x];
            if (qAlpha(c) == 0 || qRed(c) != qGreen(c) || qGreen(c) != qBlue(c))
                continue;
            const double l = qRed(c) / 255.0;
            auto ch = [l](int v) {
                const double base = v * (0.22 + 1.1 * l);
                const double toWhite = qMax(0.0, (l - 0.82) / 0.18);   // highlights go white
                return qBound(0, int(base + (255 - base) * toWhite * 0.85), 255);
            };
            line[x] = qRgba(ch(color.red()), ch(color.green()), ch(color.blue()), qAlpha(c));
        }
    }
    return img;
}

QPixmap symbolAt(const QPixmap &in, int group, bool corner)
{
    if (!g_symbols || group < 0)
        return in;
    if (corner)
        return withSymbol(in, group);
    // A second, smaller badge at the bottom left (the core of an armoured one):
    // withSymbol draws at the top right of a smaller canvas, moved into place.
    QPixmap badge(in.size() * 0.7);
    badge.fill(Qt::transparent);
    badge = withSymbol(badge, group);
    QPixmap out = in;
    QPainter p(&out);
    p.drawPixmap(QPointF(-badge.width() * 0.62, in.height() - badge.height() * 0.42), badge);
    return out;
}
} // namespace

QPixmap outlined(const QString &name, const QColor &color, QSize size)
{
    static QHash<QString, QPixmap> cache;
    const QString key = QString("%1|%2|%3x%4%5").arg(name).arg(color.rgba()).arg(size.width()).arg(size.height())
                            .arg(cacheTag());
    if (auto it = cache.find(key); it != cache.end())
        return *it;

    const int pad = padFor(size);   // outline thickness
    const QPixmap sprite = get(name).pixmap.scaled(size - QSize(2 * pad, 2 * pad), Qt::KeepAspectRatio,
                                                   Qt::SmoothTransformation);
    return *cache.insert(key, withOutline(sprite, color, size, pad));
}

QPixmap tinted(const QString &name, const QColor &color, QSize size, int group)
{
    static QHash<QString, QPixmap> cache;
    const QString key = QString("%1|%2|%3x%4|%5%6").arg(name).arg(color.rgba()).arg(size.width()).arg(size.height())
                            .arg(group).arg(cacheTag());
    if (auto it = cache.find(key); it != cache.end())
        return *it;
    const int pad = padFor(size);
    const QImage img = tintImage(Placeholders::draw(name).toImage(), color);
    const QPixmap sprite = QPixmap::fromImage(img).scaled(size - QSize(2 * pad, 2 * pad), Qt::KeepAspectRatio,
                                                          Qt::SmoothTransformation);
    return *cache.insert(key, symbolAt(withOutline(sprite, color, size, pad), group, true));
}

QPixmap armored(const QColor &shell, const QColor &core, int shellGroup, int coreGroup, QSize size)
{
    static QHash<QString, QPixmap> cache;
    const QString key = QString("%1|%2|%3x%4|%5%6%7").arg(shell.rgba()).arg(core.rgba()).arg(size.width())
                            .arg(size.height()).arg(shellGroup).arg(coreGroup).arg(cacheTag());
    if (auto it = cache.find(key); it != cache.end())
        return *it;
    // The core under the shell, seen through its window.
    QImage coreImg = tintImage(Placeholders::draw("armor_core").toImage(), core);
    QImage shellImg = tintImage(Placeholders::draw("armor").toImage(), shell);
    QImage both(shellImg.size(), QImage::Format_ARGB32);
    both.fill(Qt::transparent);
    {
        QPainter p(&both);
        const QSize cs = shellImg.size() * 0.62;
        p.drawImage(QRect(QPoint((both.width() - cs.width()) / 2, (both.height() - cs.height()) / 2 + both.height() / 32), cs),
                    coreImg);
        p.drawImage(0, 0, shellImg);
    }
    const int pad = padFor(size);
    const QPixmap sprite = QPixmap::fromImage(both).scaled(size - QSize(2 * pad, 2 * pad), Qt::KeepAspectRatio,
                                                           Qt::SmoothTransformation);
    QPixmap out = symbolAt(withOutline(sprite, shell, size, pad), shellGroup, true);
    return *cache.insert(key, symbolAt(out, coreGroup, false));
}

QPixmap shielded(const QPixmap &pixmap)
{
    static QHash<qint64, QPixmap> cache;
    if (auto it = cache.find(pixmap.cacheKey()); it != cache.end())
        return *it;
    QPixmap out = pixmap;
    {
        QPainter p(&out);
        p.setRenderHint(QPainter::Antialiasing);
        const double w = out.width(), h = out.height();
        const QRectF r(w * 0.04, h * 0.04, w * 0.92, h * 0.92);
        p.setBrush(QColor(200, 235, 255, 70));
        p.setPen(QPen(QColor(235, 248, 255, 230), qMax(3.0, w / 28)));
        p.drawEllipse(r);
        p.setPen(QPen(QColor(255, 255, 255, 200), qMax(2.0, w / 40), Qt::SolidLine, Qt::RoundCap));
        p.drawArc(r.adjusted(w * 0.12, h * 0.1, -w * 0.12, -h * 0.1), 100 * 16, 60 * 16);   // a glint
    }
    return *cache.insert(pixmap.cacheKey(), out);
}

QPixmap faded(const QPixmap &pixmap, double opacity)
{
    static QHash<qint64, QPixmap> cache;
    const qint64 key = pixmap.cacheKey() * 101 + qRound(opacity * 100);
    if (auto it = cache.find(key); it != cache.end())
        return *it;
    QPixmap out(pixmap.size());
    out.setDevicePixelRatio(pixmap.devicePixelRatio());
    out.fill(Qt::transparent);
    {
        QPainter p(&out);
        p.setOpacity(opacity);
        p.drawPixmap(0, 0, pixmap);
    }
    return *cache.insert(key, out);
}

QPixmap silhouette(const QString &name, QSize size)
{
    static QHash<QString, QPixmap> cache;
    const QString key = QString("%1|%2x%3").arg(name).arg(size.width()).arg(size.height());
    if (auto it = cache.find(key); it != cache.end())
        return *it;
    const int pad = padFor(size);
    QPixmap sprite = get(name).pixmap.scaled(size - QSize(2 * pad, 2 * pad), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    {
        QPainter p(&sprite);
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(sprite.rect(), QColor(96, 92, 112));
    }
    return *cache.insert(key, withOutline(sprite, QColor(190, 186, 205), size, pad));
}

bool dumpPlaceholders(const QString &dir)
{
    QDir().mkpath(dir);
    bool ok = true;
    for (const QString &name : Placeholders::names())
        ok &= Placeholders::draw(name).save(QDir(dir).filePath(name + ".png"));
    return ok;
}

} // namespace Art
