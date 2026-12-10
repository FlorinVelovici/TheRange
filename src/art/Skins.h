#pragma once
#include <QPixmap>
#include <QString>

// Looks for the three characters, opened with stars in the Workshop. A skin
// recolours only the grey parts (metal, hair, boots, the bomb): the colour
// that says which enemies a character destroys stays as it is.
namespace Skins {

enum class Skin { Classic, Gold, Frost, Obsidian };
constexpr int kSkinCount = 4;

struct SkinInfo
{
    const char *name;
    int stars;        // stars needed to open it
    double hue;       // 0..1; the greys take this hue
    double saturation;
    double value;     // multiplies the greys' brightness
};
SkinInfo info(Skin skin);

// The image with its greys in the skin's colour (Classic: unchanged).
QPixmap apply(const QPixmap &pixmap, Skin skin);
// The Workshop's picture of a skin: the three characters wearing it.
QPixmap icon(Skin skin);

} // namespace Skins
