// playlist.cpp
#include "playlist.h"

#include <sstream>
#include <utility>

void Playlist::Add(const std::string& mrl)
{
	mrls.push_back(mrl);
}

void Playlist::Remove(int i)
{
	if (i < 0 || i >= (int)mrls.size())
		return;
	mrls.erase(mrls.begin() + i);
	if (i < current || current >= (int)mrls.size())
		current--;
}

void Playlist::Clear()
{
	mrls.clear();
	current = -1;
}

int Playlist::Move(int i, int delta)
{
	int j = i + delta;
	if (i < 0 || i >= (int)mrls.size() || j < 0 || j >= (int)mrls.size())
		return i;
	std::swap(mrls[i], mrls[j]);
	if (current == i)
		current = j;
	else if (current == j)
		current = i;
	return j;
}

bool Playlist::Next()
{
	if (current + 1 >= (int)mrls.size())
		return false;
	current++;
	return true;
}

bool Playlist::Prev()
{
	if (current <= 0)
		return false;
	current--;
	return true;
}

const std::string& Playlist::Current() const
{
	static const std::string none;
	return current >= 0 && current < (int)mrls.size() ? mrls[current] : none;
}

Playlist Playlist::ParseM3U(const std::string& text)
{
	Playlist p;
	std::istringstream in(text);
	std::string line;
	while (std::getline(in, line)) {
		while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
			line.pop_back();
		if (!line.empty() && line[0] != '#')
			p.Add(line);
	}
	return p;
}

std::string Playlist::ToM3U() const
{
	std::string s = "#EXTM3U\n";
	for (const auto& m : mrls)
		s += m + "\n";
	return s;
}
