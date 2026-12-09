#include "fx/Haptics.h"
#include <QSettings>
#ifdef Q_OS_WASM
#include <emscripten.h>
#endif

namespace Haptics {

namespace {
int s_enabled = -1;   // -1: not read yet
}

bool available()
{
#ifdef Q_OS_WASM
    return EM_ASM_INT(return typeof navigator.vibrate === "function" && navigator.maxTouchPoints > 0 ? 1 : 0;) != 0;
#else
    return false;
#endif
}

bool enabled()
{
    if (s_enabled < 0)
        s_enabled = QSettings().value("vibration", true).toBool() ? 1 : 0;
    return s_enabled == 1;
}

void setEnabled(bool on)
{
    s_enabled = on ? 1 : 0;
    QSettings().setValue("vibration", on);
}

void buzz(int milliseconds)
{
    if (!enabled())
        return;
#ifdef Q_OS_WASM
    EM_ASM({ if (typeof navigator.vibrate === "function") navigator.vibrate($0); }, milliseconds);
#else
    Q_UNUSED(milliseconds);
#endif
}

void pattern(int on, int off, int again)
{
    if (!enabled())
        return;
#ifdef Q_OS_WASM
    EM_ASM({ if (typeof navigator.vibrate === "function") navigator.vibrate([$0, $1, $2]); }, on, off, again);
#else
    Q_UNUSED(on);
    Q_UNUSED(off);
    Q_UNUSED(again);
#endif
}

} // namespace Haptics
