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
// The characters' look (art/Skins): changes the character sprites made after it.
void setSkin(int skin);
int skin();
QPixmap plain(const QString &name);   // the sprite without the skin
QString cacheTag();   // "", "#sym", "#skin2"...: part of every cache key built on get()

// The sprite at exactly `size`, with a coloured outline around its shape:
// every enemy wears the colour of the character that destroys it, also when
// the art itself (like the 2019 images) doesn't. Cached.
QPixmap outlined(const QString &name, const QColor &color, QSize size);

// The same image as a flat white shape: the flash when something is hit. Cached.
QPixmap whiteOf(const QPixmap &pixmap);

// Mechanic enemies are drawn in greys and take any colour: the greys become
// shades of `color`, with an outline in it and (colour-blind mode) the
// symbol of `group` (0..2, the character; -1 none). Cached.
QPixmap tinted(const QString &name, const QColor &color, QSize size, int group);
// An armoured enemy: the shell in one colour, the core showing through in another.
QPixmap armored(const QColor &shell, const QColor &core, int shellGroup, int coreGroup, QSize size);
// A bubble over the sprite: shots bounce off (escorts). Cached.
QPixmap shielded(const QPixmap &pixmap);
// The same sprite, see-through (`opacity` 0..1): a dormant linked enemy. Cached.
QPixmap faded(const QPixmap &pixmap, double opacity);
// Darkness: only the shape, in grey, no colour. Cached.
QPixmap silhouette(const QString &name, QSize size);

// Draws every placeholder into dir as PNG (for previewing the art).
bool dumpPlaceholders(const QString &dir);

} // namespace Art
