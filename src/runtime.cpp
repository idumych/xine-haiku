// runtime.cpp: time display text (xine-ui panel.c, panel_update_runtime_display).
#include "runtime.h"

#include <cstdio>

static const int kNormalSpeed = 1000000;  // XINE_FINE_SPEED_NORMAL

static std::string Secs(unsigned int s)
{
	char b[16];
	snprintf(b, sizeof(b), "%02u:%02u:%02u", s / 3600 % 100, s / 60 % 60, s % 60);
	return b;
}

std::string FormatRuntime(int pos, int msecs, int length, int speed, bool remaining)
{
	if (!(pos || msecs))  // nothing to play
		return "--:--:--";
	unsigned int ms = msecs;
	if (remaining) {
		if (ms > (unsigned int)length)
			return "  :  :  ";
		ms = length - ms;
	}
	if (speed > kNormalSpeed * 3 / 4)
		return Secs((ms + 250) / 1000);  // rounded
	// paused or slow: milliseconds, useful when editing
	char b[8];
	snprintf(b, sizeof(b), ".%03u", ms % 1000);
	return Secs(ms / 1000) + b;
}
