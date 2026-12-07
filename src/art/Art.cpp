#include "art/Art.h"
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

const Sprite &get(const QString &name)
{
    static QHash<QString, Sprite> cache;
    auto it = cache.find(name);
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
    return *cache.insert(name, s);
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

QPixmap outlined(const QString &name, const QColor &color, QSize size)
{
    static QHash<QString, QPixmap> cache;
    const QString key = QString("%1|%2|%3x%4").arg(name).arg(color.rgba()).arg(size.width()).arg(size.height());
    if (auto it = cache.find(key); it != cache.end())
        return *it;

    const int pad = qMax(4, size.width() / 18);   // outline thickness
    const QPixmap sprite = get(name).pixmap.scaled(size - QSize(2 * pad, 2 * pad), Qt::KeepAspectRatio,
                                                   Qt::SmoothTransformation);
    // The sprite's shape, filled with the colour.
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
    return *cache.insert(key, out);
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
