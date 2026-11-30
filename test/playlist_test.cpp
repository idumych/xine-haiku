// playlist_test.cpp: host check of the playlist model.
#include <cassert>
#include <cstdio>

#include "../src/playlist.h"

int main()
{
	Playlist p = Playlist::ParseM3U("#EXTM3U\r\n/a.mp4\r\n\n# note\nhttp://x/b\n/c.ogg  \n");
	assert(p.mrls.size() == 3 && p.mrls[0] == "/a.mp4" && p.mrls[2] == "/c.ogg");
	assert(p.Current().empty() && !p.Prev());
	assert(p.Next() && p.Current() == "/a.mp4");
	assert(p.Next() && p.Next() && !p.Next() && p.current == 2);
	assert(p.Move(2, -1) == 1 && p.current == 1 && p.mrls[1] == "/c.ogg");
	assert(p.Move(0, -1) == 0);             // already at the top
	p.Remove(0);                            // before current: current follows its entry
	assert(p.current == 0 && p.Current() == "/c.ogg");
	p.Remove(1);
	p.Remove(0);                            // current itself, last one
	assert(p.mrls.empty() && p.current == -1);
	p.Add("/d");
	assert(Playlist::ParseM3U(p.ToM3U()).mrls == p.mrls);
	puts("playlist_test: ok");
	return 0;
}
