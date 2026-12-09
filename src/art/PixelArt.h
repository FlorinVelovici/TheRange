#pragma once
#include <QColor>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QPolygon>
#include <functional>
#include <initializer_list>

// Pixel art drawn in code: painted at low resolution without antialiasing,
// outlined one pixel wide in ink, then scaled up with hard edges. Shared by
// the sprites (Placeholders) and the icons (Icons).
namespace PixelArt {

inline const QColor kInk(26, 16, 32);   // outlines

inline QPixmap pixelArt(int n, int scale, const std::function<void(QPainter &)> &paint)
{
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
inline void px(QPainter &p, int x0, int y0, int x1, int y1, const QColor &c)
{
    p.fillRect(QRect(QPoint(x0, y0), QPoint(x1, y1)), c);
}

inline void poly(QPainter &p, std::initializer_list<QPoint> pts, const QColor &c)
{
    p.setBrush(c);
    p.drawPolygon(QPolygon(QList<QPoint>(pts)));
}

inline void oval(QPainter &p, int x, int y, int w, int h, const QColor &c)
{
    p.setBrush(c);
    p.drawEllipse(QRect(x, y, w, h));
}

} // namespace PixelArt
