// SkinPainter.cpp: xitk's drawing rules for skinned widgets (button.c, slider.c,
// label.c, button_list.c in xine-ui 0.99.14), on a BView.
#include "SkinPainter.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <cmath>

#include <Font.h>
#include <Region.h>
#include <TranslationUtils.h>

// app_server opens font files itself, so the path must be absolute
static void LoadFont(BFont& font, const std::string& path, const char* fallbackStyle)
{
	char abs[PATH_MAX];
	status_t st = B_ENTRY_NOT_FOUND;
	if (realpath(path.c_str(), abs) != NULL)
		st = font.LoadFont(abs);
	if (st != B_OK) {
		fprintf(stderr, "skin: can't load %s (%s), using Liberation Sans\n", path.c_str(), strerror(st));
		font.SetFamilyAndStyle("Liberation Sans", fallbackStyle);
	}
	font.SetSize(12);
}

SkinPainter::SkinPainter(const Skin& skin, const std::string& fontDir)
	:
	fSkin(skin)
{
	// xitk turns "*-helvetica-bold-o-*-12-*" into an Xft pattern, and fontconfig answers
	// Nimbus Sans Bold Italic ("*-helvetica-*-o-*": Italic): we ship those files.
	// Liberation Sans (in Haiku) has the same metrics
	LoadFont(fBoldFont, fontDir + "/NimbusSans-BoldItalic.otf", "Bold Italic");
	LoadFont(fFont, fontDir + "/NimbusSans-Italic.otf", "Italic");
}

SkinPainter::~SkinPainter()
{
	for (auto& i : fImages)
		delete i.second;
	for (auto& i : fTexts)
		delete i.second;
}

BBitmap* SkinPainter::Image(const std::string& file)
{
	auto it = fImages.find(file);
	if (it != fImages.end())
		return it->second;
	BBitmap* b = BTranslationUtils::GetBitmapFile(fSkin.Path(file).c_str());
	if (!b)
		fprintf(stderr, "skin: can't load %s\n", file.c_str());
	return fImages[file] = b;
}

void SkinPainter::DrawPart(BView* v, const std::string& file, int sx, int sy, int w, int h, int dx, int dy)
{
	BBitmap* b = Image(file);
	if (!b || w <= 0 || h <= 0)
		return;
	v->SetDrawingMode(B_OP_ALPHA);
	v->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	v->DrawBitmap(b, BRect(sx, sy, sx + w - 1, sy + h - 1), BRect(dx, dy, dx + w - 1, dy + h - 1));
	v->SetDrawingMode(B_OP_COPY);
}

static void Size(BBitmap* b, const PixRef& p, int& w, int& h)
{
	w = p.w >= 0 ? p.w : (b ? b->Bounds().IntegerWidth() + 1 : 0);
	h = p.h >= 0 ? p.h : (b ? b->Bounds().IntegerHeight() + 1 : 0);
}

void SkinPainter::Background(BView* v, const SkinElement& e)
{
	PixRef p = e.Pix("pixmap");
	int w, h;
	Size(Image(p.file), p, w, h);
	DrawPart(v, p.file, p.x, p.y, w, h, e.GetInt("coords.x"), e.GetInt("coords.y"));
}

void SkinPainter::Button(BView* v, const SkinElement& e, int state, int dx)
{
	PixRef p = e.Pix("pixmap");
	int w, h;
	Size(Image(p.file), p, w, h);
	w /= 3;  // normal | focus | clicked, side by side
	DrawPart(v, p.file, p.x + state * w, p.y, w, h, e.GetInt("coords.x") + dx, e.GetInt("coords.y"));
}

void SkinPainter::Label(BView* v, const SkinElement& e, const char* text, bool focus, int offset)
{
	PixRef p = Skin::ParsePix(e.Get(focus ? "label.pixmap_focus" : "label.pixmap"));
	BBitmap* font = Image(p.file);
	if (!font)
		return;
	PixFormat f = fSkin.FormatFor(Skin::ParsePix(e.Get("label.pixmap")).file);
	int rows = (f.Count() + f.charsPerRow - 1) / f.charsPerRow;
	int cw = (font->Bounds().IntegerWidth() + 1) / f.charsPerRow;
	int ch = (font->Bounds().IntegerHeight() + 1) / rows;
	int x = e.GetInt("coords.x"), y = e.GetInt("coords.y");
	int length = e.GetInt("label.length");
	// shortcut: Latin-1 only (one byte per char); decode UTF-8 like label.c when titles need it
	std::string strip = text;
	bool animated = e.Get("label.animation") == "True" && (int)strip.size() > length;
	if (animated)
		strip += " *** " + strip;  // label.c: the text, " *** ", then the text again
	v->PushState();
	BRegion clip(BRect(x, y, x + length * cw - 1, y + ch - 1));
	v->ConstrainClippingRegion(&clip);
	int first = animated ? offset / cw : 0;
	for (int i = first; i <= first + length; i++) {
		int c = i < (int)strip.size() ? (unsigned char)strip[i] : ' ';
		int g = f.Index(c);
		if (g < 0)
			g = f.Index(' ');
		DrawPart(v, p.file, (g % f.charsPerRow) * cw, (g / f.charsPerRow) * ch, cw, ch,
			x + i * cw - (animated ? offset : 0), y);
	}
	v->PopState();
}

void SkinPainter::Slider(BView* v, const SkinElement& e, int value, int lower, int upper, int state)
{
	PixRef bg = e.Pix("pixmap"), pad = e.Pix("slider.pixmap");
	int bw, bh, pw, ph;
	Size(Image(bg.file), bg, bw, bh);
	Size(Image(pad.file), pad, pw, ph);
	pw /= 3;
	int x = e.GetInt("coords.x"), y = e.GetInt("coords.y");
	DrawPart(v, bg.file, bg.x, bg.y, bw, bh, x, y);

	int range = upper - lower, val = value - lower;
	if (range <= 0)
		return;
	if (e.Get("slider.type") == "vertical") {
		bool bar = ph == bh;
		int pos = bh - (bar ? 0 : ph);
		pos -= (val * pos + range / 2) / range;
		if (bar)
			DrawPart(v, pad.file, pad.x + state * pw, pad.y + pos, pw, ph - pos, x, y + pos);
		else
			DrawPart(v, pad.file, pad.x + state * pw, pad.y, pw, ph, x, y + pos);
	} else {
		bool bar = pw == bw;
		int pos = bw - (bar ? 0 : pw);
		pos = (val * pos + range / 2) / range;
		if (bar)
			DrawPart(v, pad.file, pad.x + state * pw, pad.y, pos, ph, x, y);
		else
			DrawPart(v, pad.file, pad.x + state * pw, pad.y, pw, ph, x + pos, y);
	}
}

static rgb_color ParseColor(const std::string& s, rgb_color def)
{
	if (s.size() == 7 && s[0] == '#') {
		unsigned long c = strtoul(s.c_str() + 1, NULL, 16);
		return make_color((c >> 16) & 255, (c >> 8) & 255, c & 255);
	}
	return def;
}

void SkinPainter::Text(BView* v, const BFont& font, const char* text, BPoint at, rgb_color color)
{
	// Xft drew xine-ui's labels with grey antialiasing; Haiku may use subpixel colour fringes.
	// Draw white on black, average the subpixel coverage to one alpha, and paint the colour through it
	std::string key = std::string(text) + (&font == &fBoldFont ? "\1" : "\2")
		+ std::to_string(*(uint32*)&color);
	BBitmap*& img = fTexts[key];
	font_height fh;
	font.GetHeight(&fh);
	const int pad = 3, asc = (int)ceilf(fh.ascent);
	if (!img) {
		BRect r(0, 0, ceilf(font.StringWidth(text)) + 2 * pad, asc + ceilf(fh.descent) + 1);
		BBitmap mask(r, B_RGB32, true);
		BView* mv = new BView(r, "mask", B_FOLLOW_NONE, 0);
		mask.AddChild(mv);
		mask.Lock();
		mv->SetHighColor(0, 0, 0);
		mv->FillRect(r);
		mv->SetHighColor(255, 255, 255);
		mv->SetFont(&font);
		mv->DrawString(text, BPoint(pad, asc));
		mv->Sync();
		mask.Unlock();
		img = new BBitmap(r, B_RGBA32);
		for (int y = 0; y <= r.IntegerHeight(); y++) {
			const uint8* src = (const uint8*)mask.Bits() + y * mask.BytesPerRow();
			uint8* dst = (uint8*)img->Bits() + y * img->BytesPerRow();
			for (int x = 0; x <= r.IntegerWidth(); x++, src += 4, dst += 4) {
				dst[0] = color.blue;
				dst[1] = color.green;
				dst[2] = color.red;
				dst[3] = (src[0] + src[1] + src[2]) / 3;
			}
		}
	}
	v->SetDrawingMode(B_OP_ALPHA);
	v->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	v->DrawBitmap(img, BPoint(at.x - pad, at.y - asc));
}

const BFont& SkinPainter::FontFor(const SkinElement& e) const
{
	// shortcut: only the two faces xinetic uses, picked by weight; other skins may name other fonts
	return e.Get("label.font").find("-bold-") != std::string::npos ? fBoldFont : fFont;
}

int SkinPainter::Baseline(const BFont& font, int h, int yoff, int labelDy) const
{
	// font_x11.c: Xft's integer ascent/descent, tweaked to look like X core fonts;
	// labelbutton.c: origin = ((ysize + asc + des + yoff) >> 1) - des
	font_height fh;
	font.GetHeight(&fh);
	int a = (int)ceilf(fh.ascent), d = (int)ceilf(fh.descent);
	int asc = a - (a - 9) / 2, des = d - d / 2;
	return ((h + asc + des + yoff) >> 1) - des + labelDy;
}

float SkinPainter::TextWidth(const SkinElement& e, const char* text)
{
	return FontFor(e).StringWidth(text);
}

void SkinPainter::ButtonLabel(BView* v, const SkinElement& e, int x, int y, int w, int h, const char* text,
	int state, int offset)
{
	const BFont& font = FontFor(e);
	v->SetFont(&font);
	static const char* kColor[] = {"label.color", "label.color_focus", "label.color_click"};
	v->SetHighColor(ParseColor(e.Get(kColor[state]), ParseColor(e.Get("label.color"), make_color(0, 0, 0))));
	v->SetLowColor(B_TRANSPARENT_COLOR);
	v->SetDrawingMode(B_OP_OVER);
	// clicked (or on): the text moves by (4, 1), unless the skin says label.static
	bool down = state == 2 && e.Get("label.static") != "true";
	int xoff = down ? -4 : 0, yoff = down ? 1 : 0, roff = state == 2 ? 5 : 1;
	int ly = e.GetInt("label.y");
	int labelDy = ly > 0 && ly < h ? ly - (h >> 1) : 0;
	// width = the integer advance (Xft xOff)
	int width = (int)(font.StringWidth(text) + 0.5f);
	std::string align = e.Get("label.align", "center");
	int xx = align == "left" ? roff : align == "right" ? w - width - roff : (w - width - xoff) >> 1;
	v->PushState();
	BRegion clip(BRect(x, y, x + w - 1, y + h - 1));  // xitk clips at the button edge
	v->ConstrainClippingRegion(&clip);
	Text(v, font, text, BPoint(x + xx + offset, y + Baseline(font, h, yoff, labelDy)), v->HighColor());
	v->PopState();
	v->SetDrawingMode(B_OP_COPY);
}

void SkinPainter::LabelButton(BView* v, const SkinElement& e, const char* text, int state, int dy, int offset)
{
	PixRef p = e.Pix("pixmap");
	int w, h;
	Size(Image(p.file), p, w, h);
	w /= 3;
	int x = e.GetInt("coords.x"), y = e.GetInt("coords.y") + dy;
	DrawPart(v, p.file, p.x + state * w, p.y, w, h, x, y);
	if (e.Get("label.printable") != "false" && text[0])
		ButtonLabel(v, e, x, y, w, h, text, state, offset);
}

void SkinPainter::InputText(BView* v, const SkinElement& e, const std::string& text, bool focus, int cursor)
{
	PixRef p = e.Pix("pixmap");
	int w, h;
	Size(Image(p.file), p, w, h);
	w /= 2;  // normal | focus
	int x = e.GetInt("coords.x"), y = e.GetInt("coords.y");
	DrawPart(v, p.file, p.x + (focus ? w : 0), p.y, w, h, x, y);
	const BFont& font = FontFor(e);
	rgb_color fg = ParseColor(e.Get(focus ? "label.color_focus" : "label.color"), make_color(0, 0, 0));
	// the text box: 2 px in from each side
	int boxStart = 2, boxWidth = w - 4;
	int cursorX = cursor >= 0 ? (int)font.StringWidth(text.c_str(), cursor) : 0;
	// shortcut: scrolls so the cursor stays visible, pixel-wise; inputtext.c scrolls by whole characters
	int shift = cursorX > boxWidth - 2 ? boxWidth - 2 - cursorX : 0;
	v->PushState();
	BRegion clip(BRect(x + boxStart, y, x + boxStart + boxWidth - 1, y + h - 1));
	v->ConstrainClippingRegion(&clip);
	v->SetFont(&font);
	v->SetHighColor(fg);
	v->SetLowColor(B_TRANSPARENT_COLOR);
	v->SetDrawingMode(B_OP_OVER);
	Text(v, font, text.c_str(), BPoint(x + boxStart + shift, y + Baseline(font, h, 0, 0)), fg);
	v->PopState();
	if (cursor >= 0) {
		// an I-beam: two short bars and a stem
		int cx = x + boxStart + shift + cursorX;
		v->SetHighColor(fg);
		v->StrokeLine(BPoint(cx - 1, y + 2), BPoint(cx + 1, y + 2));
		v->StrokeLine(BPoint(cx - 1, y + h - 3), BPoint(cx + 1, y + h - 3));
		v->StrokeLine(BPoint(cx, y + 3), BPoint(cx, y + h - 4));
	}
	v->SetDrawingMode(B_OP_COPY);
}

std::vector<BRect> SkinPainter::ButtonListFrames(const SkinElement& e, int count)
{
	PixRef p = e.Pix("pixmap");
	int w, h;
	Size(Image(p.file), p, w, h);
	w /= 3;
	int max = e.GetInt("max_buttons", 10000);
	int visible = count > max ? max : count;  // incl. "..." when it doesn't fit
	int x = e.GetInt("coords.x"), y = e.GetInt("coords.y");
	std::string dir = e.Get("direction", "left");
	int dx = dir == "left" ? -(w + 1) : dir == "right" ? w + 1 : 0;
	int dy = dir == "down" ? h + 1 : dir == "up" ? -(h + 1) : 0;
	std::vector<BRect> r;
	for (int i = 0; i < visible; i++, x += dx, y += dy)
		r.push_back(BRect(x, y, x + w - 1, y + h - 1));
	return r;
}

void SkinPainter::ButtonList(BView* v, const SkinElement& e, const std::vector<std::string>& labels,
	const std::vector<int>& states)
{
	PixRef p = e.Pix("pixmap");
	int w, h;
	Size(Image(p.file), p, w, h);
	w /= 3;
	std::vector<BRect> frames = ButtonListFrames(e, labels.size());
	for (size_t i = 0; i < frames.size(); i++) {
		int st = i < states.size() ? states[i] : 0;
		int x = frames[i].left, y = frames[i].top;
		DrawPart(v, p.file, p.x + st * w, p.y, w, h, x, y);
		bool more = labels.size() > frames.size() && i == frames.size() - 1;
		ButtonLabel(v, e, x, y, w, h, more ? "..." : labels[i].c_str(), st);
	}
}

BRect SkinPainter::Frame(const SkinElement& e, int states, bool pixmap)
{
	int x = e.GetInt("coords.x"), y = e.GetInt("coords.y"), w, h;
	if (!pixmap && !e.Get("label.length").empty()) {
		int cw, ch;
		LabelCell(e, &cw, &ch);
		w = cw * e.GetInt("label.length");
		h = ch;
	} else {
		PixRef p = e.Pix("pixmap");
		Size(Image(p.file), p, w, h);
		if (e.Get("slider.pixmap").empty())
			w /= states;
	}
	return BRect(x, y, x + w - 1, y + h - 1);
}

bool SkinPainter::Opaque(const SkinElement& e, BPoint where)
{
	PixRef p = e.Pix("pixmap");
	BBitmap* b = Image(p.file);
	if (!b || b->ColorSpace() != B_RGBA32)
		return true;
	BRect f = Frame(e, 3, true);
	int x = p.x + (int)(where.x - f.left), y = p.y + (int)(where.y - f.top);
	if (!b->Bounds().Contains(BPoint(x, y)))
		return false;
	const uint8* px = (const uint8*)b->Bits() + y * b->BytesPerRow() + x * 4;
	return px[3] >= 128;
}

void SkinPainter::SliderSizes(const SkinElement& e, int* bw, int* bh, int* pw, int* ph)
{
	PixRef bg = e.Pix("pixmap"), pad = e.Pix("slider.pixmap");
	Size(Image(bg.file), bg, *bw, *bh);
	Size(Image(pad.file), pad, *pw, *ph);
	*pw /= 3;
}

int SkinPainter::SliderValue(const SkinElement& e, BPoint where, int lower, int upper)
{
	int bw, bh, pw, ph, value;
	SliderSizes(e, &bw, &bh, &pw, &ph);
	if (e.Get("slider.type") == "vertical") {
		int y = (int)where.y, height = bh;
		if (ph != bh) {
			y -= ph >> 1;
			height -= ph;
		}
		value = ((upper - lower) * (height - y) + (height >> 1)) / height;
	} else {
		int x = (int)where.x, width = bw;
		if (pw != bw) {
			x -= pw >> 1;
			width -= pw;
		}
		value = ((upper - lower) * x + (width >> 1)) / width;
	}
	value += lower;
	return value < lower ? lower : value > upper ? upper : value;
}

void SkinPainter::LabelCell(const SkinElement& e, int* cw, int* ch)
{
	PixRef p = Skin::ParsePix(e.Get("label.pixmap"));
	BBitmap* font = Image(p.file);
	PixFormat f = fSkin.FormatFor(p.file);
	int rows = (f.Count() + f.charsPerRow - 1) / f.charsPerRow;
	*cw = font ? (font->Bounds().IntegerWidth() + 1) / f.charsPerRow : 0;
	*ch = font ? (font->Bounds().IntegerHeight() + 1) / rows : 0;
}
