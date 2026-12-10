#include "art/Skins.h"
#include <QImage>
#include <QPainter>
#include "art/Art.h"
#include <QtMath>

namespace Skins {

SkinInfo info(Skin skin)
{
    switch (skin) {
    case Skin::Classic:  return {"Classic", 0, 0, 0, 1};
    case Skin::Gold:     return {"Gold", 20, 0.12, 0.85, 1.15};
    case Skin::Frost:    return {"Frost", 40, 0.53, 0.60, 1.20};
    case Skin::Obsidian: return {"Obsidian", 60, 0.78, 0.55, 0.60};
    }
    return info(Skin::Classic);
}

QPixmap apply(const QPixmap &pixmap, Skin skin)
{
    if (skin == Skin::Classic || pixmap.isNull())
        return pixmap;
    const SkinInfo s = info(skin);
    QImage image = pixmap.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = QColor::fromRgba(line[x]);
            if (c.alpha() == 0)
                continue;
            const float sat = c.hsvSaturationF();
            const float val = c.valueF();
            // Greys only, and not the near-black ink of the outlines.
            if (sat > 0.28f || val < 0.16f)
                continue;
            // Light greys get less colour (a shine), darker ones more.
            const double v = qBound(0.0, val * s.value, 1.0);
            const double tint = s.saturation * (0.55 + 0.45 * (1.0 - val));
            QColor out = QColor::fromHsvF(float(s.hue), float(qBound(0.0, tint, 1.0)), float(v));
            out.setAlpha(c.alpha());
            line[x] = out.rgba();
        }
    }
    return QPixmap::fromImage(image);
}

QPixmap icon(Skin skin)
{
    const int size = 96;
    QPixmap out(size, size);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    const SkinInfo s = info(skin);
    QColor glow = skin == Skin::Classic ? QColor(150, 150, 170) : QColor::fromHsvF(float(s.hue), 0.5f, 0.85f);
    glow.setAlpha(90);
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawEllipse(QRectF(6, 14, 84, 76));
    // Back to front: Bomber behind, Speeder and Destroyer either side.
    const struct { const char *name; QRectF box; } who[] = {
        {"bomber", QRectF(26, 6, 46, 58)}, {"speeder", QRectF(0, 34, 50, 58)}, {"destroyer", QRectF(44, 34, 52, 58)}};
    for (const auto &w : who) {
        const QPixmap art = apply(Art::plain(w.name), skin)
                                .scaled(w.box.size().toSize(), Qt::KeepAspectRatio, Qt::FastTransformation);
        p.drawPixmap(QPointF(w.box.x() + (w.box.width() - art.width()) / 2, w.box.bottom() - art.height()), art);
    }
    return out;
}

} // namespace Skins
