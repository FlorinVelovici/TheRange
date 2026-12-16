#include "fx/Haptics.h"
#include <QSettings>
#ifdef Q_OS_WASM
#include <emscripten.h>
#endif
#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniEnvironment>
#include <QJniObject>
#endif

namespace Haptics {

namespace {
int s_enabled = -1;   // -1: not read yet

#ifdef Q_OS_ANDROID
// The phone's Vibrator service (null if it has none).
QJniObject vibrator()
{
    const QJniObject context = QNativeInterface::QAndroidApplication::context();
    const QJniObject name = QJniObject::getStaticObjectField<jstring>("android/content/Context", "VIBRATOR_SERVICE");
    QJniObject v = context.callObjectMethod("getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;", name.object<jstring>());
    if (!v.isValid() || !v.callMethod<jboolean>("hasVibrator"))
        return {};
    return v;
}

// Plays timings (off, on, off, on...) once; Android 8+ (the app's minimum).
void vibrate(std::initializer_list<jlong> timings)
{
    QJniObject v = vibrator();
    if (!v.isValid())
        return;
    QJniEnvironment env;
    jlongArray array = env->NewLongArray(jsize(timings.size()));
    env->SetLongArrayRegion(array, 0, jsize(timings.size()), timings.begin());
    const QJniObject effect = QJniObject::callStaticObjectMethod(
        "android/os/VibrationEffect", "createWaveform", "([JI)Landroid/os/VibrationEffect;", array, jint(-1));
    v.callMethod<void>("vibrate", "(Landroid/os/VibrationEffect;)V", effect.object());
    env->DeleteLocalRef(array);
    env.checkAndClearExceptions();
}
#endif
}

bool available()
{
#ifdef Q_OS_WASM
    return EM_ASM_INT(return typeof navigator.vibrate === "function" && navigator.maxTouchPoints > 0 ? 1 : 0;) != 0;
#elif defined(Q_OS_ANDROID)
    return vibrator().isValid();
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
#elif defined(Q_OS_ANDROID)
    vibrate({0, milliseconds});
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
#elif defined(Q_OS_ANDROID)
    vibrate({0, on, off, again});
#else
    Q_UNUSED(on);
    Q_UNUSED(off);
    Q_UNUSED(again);
#endif
}

} // namespace Haptics
