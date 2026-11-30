// runtime_test.cpp: host check of the time display rules.
#include <cassert>
#include <cstdio>

#include "../src/runtime.h"

int main()
{
	const int normal = 1000000;
	assert(FormatRuntime(0, 0, 30000, normal, false) == "--:--:--");
	assert(FormatRuntime(100, 2080, 30000, normal, false) == "00:00:02");
	assert(FormatRuntime(100, 2750, 30000, normal, false) == "00:00:03");  // rounds
	assert(FormatRuntime(100, 2080, 30000, 0, false) == "00:00:02.080");  // paused (as the reference shot)
	assert(FormatRuntime(100, 2080, 30000, normal, true) == "00:00:28");
	assert(FormatRuntime(100, 40000, 30000, normal, true) == "  :  :  ");
	assert(FormatRuntime(100, 3723000, 7200000, normal, false) == "01:02:03");
	puts("runtime_test: ok");
	return 0;
}
