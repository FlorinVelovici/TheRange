#pragma once

// Short vibrations on phones that have them (Android; Safari on the iPhone
// does not let pages vibrate). Settings can turn them off.
namespace Haptics {

bool available();
bool enabled();
void setEnabled(bool on);
void buzz(int milliseconds);
void pattern(int on, int off, int again);   // buzz, pause, buzz

} // namespace Haptics
