#include "core/Gamepad.h"

namespace {
enum Button { A, B, X, Y, LB, RB, LT, RT, Back, Start, LS, RS, Up, Down, Left, Right };
constexpr double kDeadZone = 0.35;
} // namespace

QSet<Action> padActions(const PadState &pad)
{
    QSet<Action> out;
    if (!pad.connected)
        return out;
    const auto &b = pad.buttons;
    if (pad.x < -kDeadZone || b[Left])  out.insert(Action::Left);
    if (pad.x > kDeadZone || b[Right])  out.insert(Action::Right);
    if (pad.y < -kDeadZone || b[Up])    out.insert(Action::Up);
    if (pad.y > kDeadZone || b[Down])   out.insert(Action::Down);
    if (b[A]) {
        out.insert(Action::Fire);
        out.insert(Action::Confirm);
    }
    if (b[X]) out.insert(Action::Speeder);
    if (b[B]) {
        out.insert(Action::Bomber);
        out.insert(Action::Back);
    }
    if (b[Y]) out.insert(Action::Destroyer);
    if (b[X] || b[B] || b[Y])
        out.insert(Action::Fire);
    if (b[LB]) out.insert(Action::PrevShip);
    if (b[RB]) out.insert(Action::SwitchShip);
    if (b[LT] || b[RT]) out.insert(Action::Nuke);
    if (b[Start]) out.insert(Action::Pause);
    if (b[Back]) out.insert(Action::Retry);
    return out;
}

#if defined(Q_OS_WASM)
#include <emscripten.h>

// clang-format off
// Packs the first connected standard gamepad into an int: 16 button bits,
// then the stick as two bytes (0..254, 127 = centre); -1 if there is none.
EM_JS(int, tr_pad, (), {
    if (!navigator.getGamepads) return -1;
    const pads = navigator.getGamepads();
    for (const p of pads) {
        if (!p || !p.connected) continue;
        let bits = 0;
        for (let i = 0; i < 16 && i < p.buttons.length; ++i)
            if (p.buttons[i].pressed || p.buttons[i].value > 0.5) bits |= 1 << i;
        const ax = v => Math.max(0, Math.min(254, Math.round((v || 0) * 127 + 127)));
        return (bits & 0xffff) | (ax(p.axes[0]) << 16) | ((ax(p.axes[1]) & 0x7f) << 24) | ((ax(p.axes[1]) >> 7) << 31);
    }
    return -1;
});
// clang-format on

struct Gamepad::Impl {};
Gamepad::Gamepad() : d(nullptr) {}
Gamepad::~Gamepad() = default;

PadState Gamepad::poll()
{
    PadState s;
    const int v = tr_pad();
    if (v == -1)
        return s;
    const unsigned u = unsigned(v);
    s.connected = true;
    for (int i = 0; i < 16; ++i)
        s.buttons[i] = u & (1u << i);
    const int ax = int((u >> 16) & 0xff);
    const int ay = int(((u >> 24) & 0x7f) | (((u >> 31) & 1) << 7));
    s.x = (ax - 127) / 127.0;
    s.y = (ay - 127) / 127.0;
    return s;
}

#elif defined(Q_OS_LINUX)
#include <QElapsedTimer>
#include <fcntl.h>
#include <linux/joystick.h>
#include <unistd.h>
#include <cerrno>

// The Linux joystick API: events for buttons and axes, read without blocking.
// Its numbering (here an Xbox-style pad: A B X Y LB RB Back Start; axes lx ly
// LT rx ry RT, then the D-pad as axes 6 / 7) is turned into the standard one.
struct Gamepad::Impl
{
    int fd = -1;
    QElapsedTimer sinceScan;
    std::array<bool, 16> raw{};
    double axes[8]{};
};

Gamepad::Gamepad() : d(new Impl) {}

Gamepad::~Gamepad()
{
    if (d->fd >= 0)
        ::close(d->fd);
    delete d;
}

PadState Gamepad::poll()
{
    PadState s;
    if (d->fd < 0) {
        // Look for a controller now and then (they can be plugged in later).
        if (d->sinceScan.isValid() && d->sinceScan.elapsed() < 2000)
            return s;
        d->sinceScan.restart();
        for (int i = 0; i < 4 && d->fd < 0; ++i)
            d->fd = ::open(QString("/dev/input/js%1").arg(i).toLocal8Bit().constData(), O_RDONLY | O_NONBLOCK);
        if (d->fd < 0)
            return s;
        d->raw = {};
        for (double &a : d->axes)
            a = 0;
        d->axes[2] = d->axes[5] = -1;   // triggers rest at -1
    }
    js_event e;
    while (::read(d->fd, &e, sizeof e) == sizeof e) {
        const int type = e.type & ~JS_EVENT_INIT;
        if (type == JS_EVENT_BUTTON && e.number < 16)
            d->raw[e.number] = e.value != 0;
        else if (type == JS_EVENT_AXIS && e.number < 8)
            d->axes[e.number] = e.value / 32767.0;
    }
    if (errno == ENODEV) {   // unplugged
        ::close(d->fd);
        d->fd = -1;
        return s;
    }
    s.connected = true;
    auto &b = s.buttons;
    for (int i = 0; i < 6; ++i)   // A B X Y LB RB
        b[i] = d->raw[i];
    b[LT] = d->axes[2] > 0.3;
    b[RT] = d->axes[5] > 0.3;
    b[Back] = d->raw[6];
    b[Start] = d->raw[7];
    b[Up] = d->axes[7] < -0.5;
    b[Down] = d->axes[7] > 0.5;
    b[Left] = d->axes[6] < -0.5;
    b[Right] = d->axes[6] > 0.5;
    s.x = d->axes[0];
    s.y = d->axes[1];
    return s;
}

#else

struct Gamepad::Impl {};
Gamepad::Gamepad() : d(nullptr) {}
Gamepad::~Gamepad() = default;
PadState Gamepad::poll() { return {}; }

#endif
