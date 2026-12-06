#pragma once
#include <QPixmap>
#include <QString>

// Where every image comes from. Each sprite has a name ("speeder", "big",
// "background", ...). If a PNG with that name was found in assets/original/
// at build time it is used; otherwise a placeholder is drawn in code, so the
// published game contains only original art.
namespace Art {

struct Sprite
{
    QPixmap pixmap;
    bool facesLeft = false;   // which way the image looks
    bool hasShadow = false;   // a ground shadow is already drawn in
};

const Sprite &get(const QString &name);

// Draws every placeholder into dir as PNG (for previewing the art).
bool dumpPlaceholders(const QString &dir);

} // namespace Art
