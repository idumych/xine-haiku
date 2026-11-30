// geometry_test.cpp: host check of the slider maths (as measured against xine-ui) and window shape.
#include <cassert>
#include <cstdio>

#include "../src/geometry.h"

int main()
{
	// xinetic's seek bar: 342 px background, 17 px knob; xine-ui's shot had the knob at +23 for 4600
	assert(SliderPos(false, 342, 17, 4600, 0, 65535) == 23);
	assert(SliderPos(false, 342, 17, 0, 0, 65535) == 0 && SliderPos(false, 342, 17, 65535, 0, 65535) == 325);
	// the volume: a vertical bar as tall as its background (47 px); full at 100, empty at 0
	assert(SliderPos(true, 47, 47, 100, 0, 100) == 0 && SliderPos(true, 47, 47, 0, 0, 100) == 47);
	assert(SliderPos(true, 47, 47, 50, 0, 100) == 23);
	assert(SliderPos(true, 47, 47, 5, 5, 5) == -1);  // empty range: no paddle
	// clicks: the knob's centre at either end gives the ends, outside clamps
	assert(SliderValueAt(false, 342, 17, 8, 0, 65535) == 0 && SliderValueAt(false, 342, 17, 333, 0, 65535) == 65535);
	assert(SliderValueAt(false, 342, 17, 0, 0, 65535) == 0 && SliderValueAt(false, 342, 17, 341, 0, 65535) == 65535);
	assert(SliderValueAt(true, 47, 47, 0, 0, 100) == 100 && SliderValueAt(true, 47, 47, 47, 0, 100) == 0);
	assert(SliderValueAt(true, 125, 9, 4, -50, 50) == 50);  // an equalizer band, top
	// window shape
	assert(DisplayWidth(720, 576, 3) == 1024 && DisplayWidth(720, 480, 2) == 640);
	assert(DisplayWidth(640, 360, 1) == 640 && DisplayWidth(640, 360, 0) == 640);
	puts("geometry_test: ok");
	return 0;
}
