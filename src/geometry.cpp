// geometry.cpp
#include "geometry.h"

int SliderPos(bool vertical, int bg, int pad, int value, int lower, int upper)
{
	int range = upper - lower, val = value - lower;
	if (range <= 0)
		return -1;
	bool bar = pad == bg;  // the paddle as long as the slider: it fills up to the value
	int pos = bg - (bar ? 0 : pad);
	int along = (val * pos + range / 2) / range;
	return vertical ? pos - along : along;
}

int SliderValueAt(bool vertical, int bg, int pad, int at, int lower, int upper)
{
	int length = bg;
	if (pad != bg) {
		at -= pad >> 1;
		length -= pad;
	}
	int value = vertical ? ((upper - lower) * (length - at) + (length >> 1)) / length
		: ((upper - lower) * at + (length >> 1)) / length;
	value += lower;
	return value < lower ? lower : value > upper ? upper : value;
}

int DisplayWidth(int w, int h, int aspect)
{
	switch (aspect) {
		case 2: return (h * 4 + 1) / 3;
		case 3: return (h * 16 + 4) / 9;
		case 4: return (h * 211 + 50) / 100;
		default: return w;  // 1: square pixels, 0: unknown
	}
}
