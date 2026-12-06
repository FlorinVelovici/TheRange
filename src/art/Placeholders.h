#pragma once
#include <QPixmap>
#include <QString>
#include <QStringList>

// Simple, original art drawn with QPainter. Every sprite faces right and
// stands on the bottom edge of its image.
namespace Placeholders {

QPixmap draw(const QString &name);   // null pixmap for unknown names
QStringList names();

} // namespace Placeholders
