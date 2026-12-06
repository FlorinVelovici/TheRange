#include "art/Art.h"
#include <QDir>
#include <QFile>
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
    } else {
        s.pixmap = Placeholders::draw(name);
    }
    return *cache.insert(name, s);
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
