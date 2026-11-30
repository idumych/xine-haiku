// filters.cpp
#include "filters.h"

#include <cctype>
#include <sstream>

// file_browser.c's format list, one entry per demuxer family
static const char* const kFormats[] = {
	"4xm", "ac3", "aif aiff", "asf wmv wma wvx wax", "aud", "avi", "cin", "cpk cak film", "dv dif",
	"fli flc", "flv", "mp3 mp2 mpa mpga", "mjpg", "mov qt mp4 mp4a mp4v", "m2p", "mpg mpeg", "mpv",
	"mve mv8", "nsf", "nsv", "ogg ogm spx", "pes", "png mng", "pva", "ra", "rm ram rmvb", "roq",
	"str iki ik2 dps dat xa1 xa2 xas xap xa", "snd au", "ts m2t trp", "vqa", "vob", "voc", "vox", "wav",
	"wve", "y4m",
};
// shortcut: hand-made groups; xine-ui keeps a type mask per format
static const char* const kGroups[] = {
	"ac3 aif aiff aud wma mp3 mp2 mpa mpga mp4a nsf ogg spx ra snd au voc vox wav flac opus m4a",
	"4xm asf wmv wvx avi cin cpk cak film dv dif fli flc flv mjpg mov qt mp4 mp4v m2p mpg mpeg mpv mve mv8 "
		"nsv ogm pes pva rm rmvb roq str iki ik2 ts m2t trp vqa vob wve y4m mkv webm m4v",
	"png mng jpg jpeg",
	"srt sub ssa ass smi txt vtt",
	"m3u m3u8 pls asx tox smil",
};

const std::vector<std::string>& FilterNames()
{
	static std::vector<std::string> names;
	if (names.empty()) {
		names = {"All", "Media", "Audio", "Video", "Images", "Subtitles", "Playlists"};
		for (const char* f : kFormats)
			names.push_back(f);
	}
	return names;
}

static bool InList(const std::string& ext, const char* list)
{
	std::istringstream in(list);
	std::string e;
	while (in >> e)
		if (e == ext)
			return true;
	return false;
}

bool FilterMatches(int filter, const std::string& fileName)
{
	if (filter <= 0)
		return true;
	size_t dot = fileName.find_last_of('.');
	if (dot == std::string::npos)
		return false;
	std::string ext = fileName.substr(dot + 1);
	for (char& c : ext)
		c = tolower((unsigned char)c);
	if (filter == 1) {  // Media: any known format
		for (const char* f : kFormats)
			if (InList(ext, f))
				return true;
		return InList(ext, kGroups[0]) || InList(ext, kGroups[1]);
	}
	if (filter < 7)
		return InList(ext, kGroups[filter - 2]);
	return filter - 7 < (int)(sizeof(kFormats) / sizeof(kFormats[0])) && InList(ext, kFormats[filter - 7]);
}
