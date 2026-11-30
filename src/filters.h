// filters.h: the MRL browser's file filters (xine-ui file_browser.c), portable.
#pragma once

#include <string>
#include <vector>

// "All", "Media", "Audio", "Video", "Images", "Subtitles", "Playlists", then one entry per format
const std::vector<std::string>& FilterNames();
bool FilterMatches(int filter, const std::string& fileName);
