// runtime.h: the panel's time display, as xine-ui's panel_update_runtime_display() (portable).
#pragma once

#include <string>

// msecs: stream time, length: stream length (ms), speed: XINE_PARAM_FINE_SPEED
// (normal = 1000000), remaining: show time left. pos: stream position 0..65535.
std::string FormatRuntime(int pos, int msecs, int length, int speed, bool remaining);
