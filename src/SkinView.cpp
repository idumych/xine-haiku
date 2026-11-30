// SkinView.cpp: drawing and mouse handling of skinned widgets, after xitk.
#include "SkinView.h"

#include "Keys.h"

#include <cstring>

#include <Application.h>
#include <Bitmap.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <PopUpMenu.h>
#include <Screen.h>
#include <Window.h>

SkinView::SkinView(SkinPainter& painter, BRect frame)
	:
	BView(frame, "skin", B_FOLLOW_ALL, B_WILL_DRAW),
	fPainter(painter),
	fTarget(be_app)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	fCanvas = new BBitmap(Bounds(), B_RGBA32, true);
	fCanvasView = new BView(Bounds(), "canvas", B_FOLLOW_NONE, 0);
	fCanvas->AddChild(fCanvasView);
	fWidgets.reserve(64);  // Widget pointers stay valid
}

SkinView::~SkinView()
{
	delete fAnimation;
	delete fCanvas;
}

Widget& SkinView::Add(Widget::Kind kind, const SkinElement* e, uint32 command)
{
	Widget w;
	w.kind = kind;
	w.element = e;
	w.command = command;
	fWidgets.push_back(w);
	return fWidgets.back();
}

Widget* SkinView::Find(const std::string& element)
{
	for (auto& w : fWidgets)
		if (w.element && w.element->name == element)
			return &w;
	return nullptr;
}

static const uint32 kAnimate = 'sAni';

void SkinView::AttachedToWindow()
{
	// one clock for all scrolling labels; each moves at its own label.timer
	BMessage tick(kAnimate);
	fAnimation = new BMessageRunner(BMessenger(this), &tick, 50000);
}

void SkinView::MessageReceived(BMessage* m)
{
	if (m->what != kAnimate) {
		BView::MessageReceived(m);
		return;
	}
	bigtime_t now = system_time();
	bool changed = false;
	for (auto& w : fWidgets) {
		if (w.kind != Widget::kLabel || w.element->Get("label.animation") != "True")
			continue;
		int length = w.element->GetInt("label.length");
		if (w.text != w.shownText) {
			w.shownText = w.text;
			w.offset = 0;
			w.animated = now;
			changed = true;
			continue;
		}
		if ((int)w.text.size() <= length)
			continue;
		bigtime_t timer = w.element->GetInt("label.timer", 50000);
		if (now - w.animated < timer)
			continue;
		int cw, ch;
		fPainter.LabelCell(*w.element, &cw, &ch);
		w.offset += w.element->GetInt("label.step", 1);
		if (w.offset >= cw * ((int)w.text.size() + 5))
			w.offset = 0;
		w.animated = now;
		changed = true;
	}
	if (changed)
		Changed();
}

void SkinView::Changed()
{
	Invalidate();
}

int SkinView::State(const Widget& w, int index) const
{
	// xitk: 0 normal, 1 mouse over / focus, 2 clicked (or a toggle that is on)
	if (w.toggled || (w.pressed && (w.kind != Widget::kButtonList || index == fPressedIndex)))
		return 2;
	return w.hover == index ? 1 : 0;
}

void SkinView::Render()
{
	fCanvas->Lock();
	memset(fCanvas->Bits(), 0, fCanvas->BitsLength());
	BView* v = fCanvasView;
	for (auto& w : fWidgets) {
		const SkinElement& e = *w.element;
		switch (w.kind) {
			case Widget::kBackground: fPainter.Background(v, e); break;
			case Widget::kButton: fPainter.Button(v, e, State(w), w.dx); break;
			case Widget::kLabelButton:
				fPainter.LabelButton(v, e, w.text.c_str(), State(w), w.dy, w.offset);
				break;
			case Widget::kInput: fPainter.InputText(v, e, w.text, &w == fFocus || w.hover == 0, w.cursor); break;
			case Widget::kLabel: fPainter.Label(v, e, w.text.c_str(), w.hover == 0, w.offset); break;
			case Widget::kSlider:  // disabled: no paddle, as xitk
				fPainter.Slider(v, e, w.value, w.lower, w.enabled ? w.upper : w.lower, State(w));
				break;
			case Widget::kButtonList: {
				std::vector<int> states;
				for (size_t i = 0; i < w.labels.size(); i++)
					states.push_back(State(w, i));
				fPainter.ButtonList(v, e, w.labels, states);
				break;
			}
		}
	}
	v->Sync();
	fCanvas->Unlock();
}

void SkinView::Draw(BRect update)
{
	Render();
	// Haiku windows are rectangular: transparent skin pixels show the desktop colour
	SetHighColor(BScreen(Window()).DesktopColor());
	FillRect(update);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	DrawBitmap(fCanvas);
	SetDrawingMode(B_OP_COPY);
}

BRect SkinView::FrameOf(const Widget& w)
{
	int states = w.kind == Widget::kBackground ? 1 : w.kind == Widget::kInput ? 2 : 3;
	return fPainter.Frame(*w.element, states, w.kind == Widget::kButton).OffsetByCopy(w.dx, w.dy);
}

Widget* SkinView::HitTest(BPoint where, int* index)
{
	*index = 0;
	// topmost first
	for (auto it = fWidgets.rbegin(); it != fWidgets.rend(); ++it) {
		Widget& w = *it;
		if (w.kind == Widget::kBackground || !w.enabled || (w.command == 0 && w.kind != Widget::kSlider))
			continue;
		if (w.kind == Widget::kButtonList) {
			std::vector<BRect> f = fPainter.ButtonListFrames(*w.element, w.labels.size());
			for (size_t i = 0; i < f.size(); i++)
				if (f[i].Contains(where)) {
					*index = i;
					return &w;
				}
			continue;
		}
		BRect f = FrameOf(w);
		if (!f.Contains(where))
			continue;
		if ((w.kind == Widget::kButton || w.kind == Widget::kLabelButton)
			&& !fPainter.Opaque(*w.element, where - BPoint(w.dx, w.dy)))
			continue;
		return &w;
	}
	return nullptr;
}

void SkinView::Send(Widget& w, int index)
{
	BMessage m(w.command);
	if (w.kind == Widget::kSlider)
		m.AddInt32("value", w.value);
	if (w.kind == Widget::kInput)
		m.AddString("text", w.text.c_str());
	if (w.id >= 0)
		m.AddInt32("index", w.id);
	if (w.kind == Widget::kButtonList) {
		std::vector<BRect> f = fPainter.ButtonListFrames(*w.element, w.labels.size());
		if (w.labels.size() > f.size() && index == (int)f.size() - 1) {
			// button_list.c: "..." offers the sources that didn't fit, in a menu
			BPopUpMenu menu("more", false, false);
			for (size_t i = f.size() - 1; i < w.labels.size(); i++)
				menu.AddItem(new BMenuItem(w.labels[i].c_str(), NULL));
			BMenuItem* item = menu.Go(ConvertToScreen(f[index].LeftBottom()), false, true);
			if (!item)
				return;
			m.AddString("label", item->Label());
		} else
			m.AddString("label", w.labels[index].c_str());
	}
	m.AddString("name", w.element->name.c_str());
	fTarget.SendMessage(&m);
}

void SkinView::Focus(Widget* w, int cursor)
{
	if (fFocus && fFocus != w)
		fFocus->cursor = -1;
	fFocus = w;
	if (w) {
		w->cursor = cursor < (int)w->text.size() ? cursor : w->text.size();
		MakeFocus();
	}
	Changed();
}

void SkinView::KeyDown(const char* bytes, int32 count)
{
	if (!fFocus) {
		if (!HandlePlayerKey(Window()->CurrentMessage()))
			BView::KeyDown(bytes, count);
		return;
	}
	Widget& w = *fFocus;
	switch (bytes[0]) {
		case B_ENTER: Send(w, 0); break;
		case B_ESCAPE: Focus(nullptr); return;
		case B_LEFT_ARROW:
			// step over whole UTF-8 characters
			while (w.cursor > 0 && ((uint8)w.text[--w.cursor] & 0xc0) == 0x80) {}
			break;
		case B_RIGHT_ARROW:
			while (w.cursor < (int)w.text.size() && ((uint8)w.text[++w.cursor] & 0xc0) == 0x80) {}
			break;
		case B_HOME: w.cursor = 0; break;
		case B_END: w.cursor = w.text.size(); break;
		case B_BACKSPACE: {
			int end = w.cursor;
			while (w.cursor > 0 && ((uint8)w.text[--w.cursor] & 0xc0) == 0x80) {}
			w.text.erase(w.cursor, end - w.cursor);
			break;
		}
		case B_DELETE: {
			int end = w.cursor;
			while (end < (int)w.text.size() && ((uint8)w.text[++end] & 0xc0) == 0x80) {}
			w.text.erase(w.cursor, end - w.cursor);
			break;
		}
		default:
			if ((uint8)bytes[0] < ' ' || bytes[0] == B_DELETE) {
				BView::KeyDown(bytes, count);
				return;
			}
			w.text.insert(w.cursor, bytes, count);
			w.cursor += count;
	}
	Changed();
}

void SkinView::MouseDown(BPoint where)
{
	int32 buttons = 0;
	Window()->CurrentMessage()->FindInt32("buttons", &buttons);
	if (buttons & B_SECONDARY_MOUSE_BUTTON) {  // xine-ui: the right button opens its menu anywhere
		ShowPlayerMenu(ConvertToScreen(where));
		return;
	}
	int index;
	Widget* w = HitTest(where, &index);
	if (w && w->kind == Widget::kInput) {
		// inputtext.c: the cursor goes before the character clicked
		float x = where.x - FrameOf(*w).left - 2;
		int c = 0;
		while (c < (int)w->text.size()
			&& fPainter.TextWidth(*w->element, w->text.substr(0, c + 1).c_str()) <= x)
			c++;
		Focus(w, c);
		return;
	}
	Focus(nullptr);
	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	if (!w) {
		// xine-ui moves its borderless panel by the background
		fDragging = true;
		fDragOffset = where;
		return;
	}
	if (w->kind == Widget::kSlider) {
		fSlider = w;
		w->pressed = true;
		BRect f = FrameOf(*w);
		w->value = fPainter.SliderValue(*w->element, where - f.LeftTop(), w->lower, w->upper);
		Send(*w, 0);
	} else {
		fPressed = w;
		fPressedIndex = index;
		w->pressed = true;
	}
	Changed();
}

void SkinView::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	if (fDragging) {
		BPoint screen = ConvertToScreen(where);
		Window()->MoveTo(screen - fDragOffset);
		return;
	}
	if (fSlider) {
		BRect f = FrameOf(*fSlider);
		int v = fPainter.SliderValue(*fSlider->element, where - f.LeftTop(), fSlider->lower, fSlider->upper);
		if (v != fSlider->value) {
			fSlider->value = v;
			Send(*fSlider, 0);
			Changed();
		}
		return;
	}
	int index;
	Widget* hit = transit == B_EXITED_VIEW ? nullptr : HitTest(where, &index);
	bool changed = false;
	for (auto& w : fWidgets) {
		int h = (&w == hit) ? index : -1;
		if (fPressed && &w == fPressed)
			w.pressed = (hit == fPressed && index == fPressedIndex);  // xitk: released look outside
		if (w.hover != h) {
			w.hover = h;
			changed = true;
		}
	}
	if (changed || fPressed)
		Changed();
}

void SkinView::MouseUp(BPoint where)
{
	fDragging = false;
	if (fSlider) {
		fSlider->pressed = false;
		fSlider = nullptr;
		Changed();
		return;
	}
	if (!fPressed)
		return;
	int index;
	Widget* hit = HitTest(where, &index);
	Widget* w = fPressed;
	w->pressed = false;
	fPressed = nullptr;
	if (hit == w && index == fPressedIndex)
		Send(*w, index);
	fPressedIndex = -1;
	Changed();
}
