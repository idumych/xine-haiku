// playlist.h: xine-ui's playlist: entries, the current one, moving and saving (portable).
#pragma once

#include <string>
#include <vector>

struct Playlist {
	std::vector<std::string> mrls;
	int current = -1;            // entry playing or last played, -1: none

	void Add(const std::string& mrl);
	void Remove(int i);
	void Clear();
	int Move(int i, int delta);  // swap with a neighbour; returns where the entry went
	bool Next();                 // advance current; false at the end
	bool Prev();
	const std::string& Current() const;

	// shortcut: M3U only (one MRL per line, '#' comments); xine-ui also reads its TOX format, PLS and ASX
	static Playlist ParseM3U(const std::string& text);
	std::string ToM3U() const;
};
