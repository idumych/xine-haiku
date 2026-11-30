// SkinPainter.h: draws xine-ui skin elements the way xitk does.
#pragma once

#include <map>
#include <string>
#include <vector>

#include <Bitmap.h>
#include <Font.h>
#include <View.h>

#include "skin.h"

class SkinPainter {
public:
	// fontDir: holds the bundled Nimbus Sans Bold Italic and Italic (missing: Liberation Sans)
	SkinPainter(const Skin& skin, const std::string& fontDir);
	~SkinPainter();

	BBitmap* Image(const std::string& file);
	// part of an image at dest, alpha-blended
	void DrawPart(BView* v, const std::string& file, int sx, int sy, int w, int h, int dx, int dy);

	void Background(BView* v, const SkinElement& e);
	// state: 0 normal, 1 hover/focus, 2 pressed (thirds of the strip)
	void Button(BView* v, const SkinElement& e, int state = 0, int dx = 0);
	// offset: pixels scrolled into "text *** text" (label.animation, when the text is too long)
	void Label(BView* v, const SkinElement& e, const char* text, bool focus = false, int offset = 0);
	// value in lower..upper, with xitk's integer arithmetic (slider.c)
	void Slider(BView* v, const SkinElement& e, int value, int lower, int upper, int state = 0);
	// labelbutton.c: a button with text (labels set by the program); dy moves it down (list rows),
	// offset scrolls the text sideways
	void LabelButton(BView* v, const SkinElement& e, const char* text, int state, int dy = 0, int offset = 0);
	// inputtext.c: cursor < 0 when not editing (a byte offset otherwise)
	void InputText(BView* v, const SkinElement& e, const std::string& text, bool focus, int cursor);
	float TextWidth(const SkinElement& e, const char* text);
	// labels from the anchor in the skin's direction (left by default), like xitk's button list;
	// the last visible button is "..." when they don't all fit. states: one per frame
	void ButtonList(BView* v, const SkinElement& e, const std::vector<std::string>& labels,
		const std::vector<int>& states);
	std::vector<BRect> ButtonListFrames(const SkinElement& e, int count);

	// geometry, for hit tests and layout
	// states: images side by side in the pixmap (buttons 3, input text 2, backgrounds 1)
	// pixmap: the image's frame even for an element that also has a bitmap label (combo button)
	BRect Frame(const SkinElement& e, int states = 3, bool pixmap = false);
	bool Opaque(const SkinElement& e, BPoint where);  // xitk ignores clicks on transparent pixels
	void SliderSizes(const SkinElement& e, int* bw, int* bh, int* pw, int* ph);
	// slider.c: value for a point inside the slider (where relative to the slider)
	int SliderValue(const SkinElement& e, BPoint where, int lower, int upper);
	// label glyph cell
	void LabelCell(const SkinElement& e, int* cw, int* ch);

private:
	void ButtonLabel(BView* v, const SkinElement& e, int x, int y, int w, int h, const char* text,
		int state, int offset = 0);
	// shortcut: rendered strings are cached for good; fine for a playlist, not for thousands of titles
	void Text(BView* v, const BFont& font, const char* text, BPoint baseline, rgb_color color);
	const BFont& FontFor(const SkinElement& e) const;
	int Baseline(const BFont& font, int h, int yoff, int labelDy) const;

	const Skin& fSkin;
	BFont fBoldFont, fFont;
	std::map<std::string, BBitmap*> fImages;
	std::map<std::string, BBitmap*> fTexts;
};
