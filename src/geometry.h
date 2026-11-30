// geometry.h: xitk's integer slider maths and the video window's shape (portable).
#pragma once

// slider.c: where the paddle goes for value. Vertical: its y offset from the top (in bar mode,
// where the bar starts). Horizontal: its x offset (in bar mode, the bar's length).
// bg and pad: the background's and the paddle's length along the slider. -1 when the range is empty
int SliderPos(bool vertical, int bg, int pad, int value, int lower, int upper);
// slider.c: the value for a click at offset at along the slider, clamped to lower..upper
int SliderValueAt(bool vertical, int bg, int pad, int at, int lower, int upper);

// the width to show a w x h picture at, from xine's MPEG aspect code (2 4:3, 3 16:9, 4 2.11:1)
int DisplayWidth(int w, int h, int aspect);
