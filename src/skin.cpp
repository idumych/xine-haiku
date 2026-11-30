// skin.cpp: xine-ui skinconfig reader (portable).
#include "skin.h"

#include <cstdlib>
#include <fstream>

static std::string Trim(const std::string& s)
{
	size_t a = s.find_first_not_of(" \t\r\n");
	if (a == std::string::npos)
		return "";
	size_t b = s.find_last_not_of(" \t\r\n");
	return s.substr(a, b - a + 1);
}

int PixFormat::Count() const
{
	int n = 0;
	for (auto& r : ranges)
		n += r.second - r.first + 1;
	return n;
}

int PixFormat::Index(int ch) const
{
	int n = 0;
	for (auto& r : ranges) {
		if (ch >= r.first && ch <= r.second)
			return n + ch - r.first;
		n += r.second - r.first + 1;
	}
	return -1;
}

std::string SkinElement::Get(const std::string& key, const std::string& def) const
{
	auto it = kv.find(key);
	return it == kv.end() ? def : it->second;
}

int SkinElement::GetInt(const std::string& key, int def) const
{
	auto it = kv.find(key);
	return it == kv.end() ? def : atoi(it->second.c_str());
}

PixRef SkinElement::Pix(const std::string& key) const
{
	return Skin::ParsePix(Get(key));
}

PixRef Skin::ParsePix(const std::string& s)
{
	PixRef p;
	size_t bar = s.find('|');
	p.file = Trim(s.substr(0, bar));
	if (bar != std::string::npos)
		sscanf(s.c_str() + bar + 1, "%d,%d,%d,%d", &p.x, &p.y, &p.w, &p.h);
	return p;
}

PixFormat Skin::ParseFormat(const std::string& s)
{
	// "(32!32-127!160-255)"
	PixFormat f;
	std::string t = s;
	for (char& c : t)
		if (c == '(' || c == ')')
			c = ' ';
	t = Trim(t);
	size_t bang = t.find('!');
	f.charsPerRow = atoi(t.substr(0, bang).c_str());
	if (f.charsPerRow < 1)  // a garbled number would divide by zero when drawing
		f.charsPerRow = 32;
	f.ranges.clear();
	while (bang != std::string::npos) {
		size_t next = t.find('!', bang + 1);
		std::string r = t.substr(bang + 1, next == std::string::npos ? std::string::npos : next - bang - 1);
		int a = 0, b = 0;
		if (sscanf(r.c_str(), "%d-%d", &a, &b) == 2)
			f.ranges.push_back({a, b});
		bang = next;
	}
	if (f.charsPerRow <= 0 || f.ranges.empty())
		f = PixFormat();
	return f;
}

bool Skin::Load(const std::string& dir)
{
	std::ifstream in(dir + "/skinconfig");
	if (!in)
		return false;
	fDir = dir;
	fElements.clear();

	std::string line, prefix;
	std::vector<std::string> stack;  // nested block names below the element
	SkinElement* cur = nullptr;
	while (std::getline(in, line)) {
		line = Trim(line);
		if (line.empty() || line[0] == '#')  // '#' only starts a comment at line start (colours use it)
			continue;
		if (line.back() == '{') {
			std::string name = Trim(line.substr(0, line.size() - 1));
			if (!cur) {
				fElements.push_back(SkinElement());
				cur = &fElements.back();
				cur->name = name.compare(0, 5, "skin.") == 0 ? name.substr(5) : name;
			} else
				stack.push_back(name);
			continue;
		}
		if (line == "}") {
			if (!stack.empty())
				stack.pop_back();
			else
				cur = nullptr;
			continue;
		}
		size_t eq = line.find('=');
		if (eq == std::string::npos)
			continue;
		std::string key = Trim(line.substr(0, eq)), value = Trim(line.substr(eq + 1));
		if (!cur) {
			fGlobal[key] = value;
			continue;
		}
		std::string full;
		for (auto& s : stack)
			full += s + ".";
		full += key;
		cur->kv[full] = value;
		if (key == "pixmap_format") {
			// applies to the label's font image
			fFormats[ParsePix(cur->Get(full.substr(0, full.size() - 13) + "pixmap")).file] = ParseFormat(value);
		}
	}
	return !fElements.empty();
}

const SkinElement* Skin::Find(const std::string& name) const
{
	for (auto& e : fElements)
		if (e.name == name)
			return &e;
	return nullptr;
}

std::string Skin::Global(const std::string& key) const
{
	auto it = fGlobal.find(key);
	return it == fGlobal.end() ? "" : it->second;
}

PixFormat Skin::FormatFor(const std::string& file) const
{
	auto it = fFormats.find(file);
	return it == fFormats.end() ? PixFormat() : it->second;
}
