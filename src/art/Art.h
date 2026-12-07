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
    bool original = false;    // the local 2019 image (which has no walk frames)
};

const Sprite &get(const QString &name);

// Colour-blind help: a white symbol on everything that belongs to a colour
// (triangle = Speeder / small enemies, square = Bomber / medium, circle =
// Destroyer / big, and the orbs each one absorbs). Changes the sprites made after it.
void setSymbols(bool on);
bool symbols();
QString cacheTag();   // "" or "#sym": part of every cache key built on get()

// The sprite at exactly `size`, with a coloured outline around its shape:
// every enemy wears the colour of the character that destroys it, also when
// the art itself (like the 2019 images) doesn't. Cached.
QPixmap outlined(const QString &name, const QColor &color, QSize size);

// The same image as a flat white shape: the flash when something is hit. Cached.
QPixmap whiteOf(const QPixmap &pixmap);

// Draws every placeholder into dir as PNG (for previewing the art).
bool dumpPlaceholders(const QString &dir);

} // namespace Art
