// filters_test.cpp: host check of the MRL browser's filters.
#include <cassert>
#include <cstdio>

#include "../src/filters.h"

int main()
{
	const auto& n = FilterNames();
	assert(n[0] == "All" && n[1] == "Media" && n[7] == "4xm");
	assert(FilterMatches(0, "README"));
	assert(FilterMatches(1, "a.MP4") && !FilterMatches(1, "notes.txt"));
	assert(FilterMatches(2, "x.mp3") && !FilterMatches(2, "x.avi"));
	assert(FilterMatches(3, "x.avi") && FilterMatches(5, "x.srt") && FilterMatches(6, "list.m3u"));
	int mpg = 0;
	for (size_t i = 0; i < n.size(); i++)
		if (n[i] == "mpg mpeg")
			mpg = i;
	assert(FilterMatches(mpg, "a.mpeg") && !FilterMatches(mpg, "a.mp3") && !FilterMatches(mpg, "noext"));
	puts("filters_test: ok");
	return 0;
}
