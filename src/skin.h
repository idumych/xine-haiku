// skin.h: reads xine-ui skinconfig files (portable, no Haiku headers).
#pragma once

#include <map>
#include <string>
#include <vector>

// "MainBits2.png|89,45,42,14" or "MainBg.png" (whole image: w = h = -1)
struct PixRef {
	std::string file;
	int x = 0, y = 0, w = -1, h = -1;
	bool Valid() const { return !file.empty(); }
};

// Bitmap font layout, from "(32!32-127!160-255)": chars per row, then code ranges.
struct PixFormat {
	int charsPerRow = 32;
	std::vector<std::pair<int, int>> ranges{{32, 127}};
	int Count() const;
	int Index(int ch) const;  // glyph index, or -1
};

struct SkinElement {
	std::string name;                         // "Play", without "skin."
	std::map<std::string, std::string> kv;    // "coords.x" -> "430", "slider.pixmap" -> …
	std::string Get(const std::string& key, const std::string& def = "") const;
	int GetInt(const std::string& key, int def = 0) const;
	PixRef Pix(const std::string& key) const;
};

class Skin {
public:
	bool Load(const std::string& dir);        // reads dir/skinconfig
	const SkinElement* Find(const std::string& name) const;
	const std::vector<SkinElement>& Elements() const { return fElements; }
	std::string Path(const std::string& file) const { return fDir + "/" + file; }
	std::string Global(const std::string& key) const;
	// pixmap_format is given once per image file and applies to every label using it
	PixFormat FormatFor(const std::string& file) const;

	static PixRef ParsePix(const std::string& s);
	static PixFormat ParseFormat(const std::string& s);

private:
	std::string fDir;
	std::vector<SkinElement> fElements;      // file order (= xitk drawing order)
	std::map<std::string, std::string> fGlobal;
	std::map<std::string, PixFormat> fFormats;
};
