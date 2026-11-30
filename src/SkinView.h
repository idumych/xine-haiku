// SkinView.h: a skinned window's content: xitk-style widgets drawn from a skin.
#pragma once

#include <string>
#include <vector>

#include <Messenger.h>
#include <View.h>

#include "SkinPainter.h"

struct Widget {
	enum Kind { kBackground, kButton, kLabel, kSlider, kButtonList, kLabelButton, kInput };
	Kind kind = kButton;
	const SkinElement* element = nullptr;
	uint32 command = 0;          // sent to the target when clicked / moved (Enter for kInput)
	int id = -1;                 // sent as "index" (list rows)
	int dx = 0, dy = 0;          // moved from the skin's place (list rows, combo button)
	int offset = 0;              // text scrolled sideways (list rows)
	bool enabled = true;
	bool toggled = false;        // shown pressed (pause while paused, mute)
	std::string text;            // label, button caption, input text
	int cursor = -1;             // input: byte offset while editing
	std::string shownText;       // label animation restarts when the text changes
	bigtime_t animated = 0;
	int value = 0, lower = 0, upper = 100;
	std::vector<std::string> labels;  // button list
	// interaction state
	int hover = -1;              // button list: index; others: 0 when hovered
	bool pressed = false;
};

class SkinView : public BView {
public:
	SkinView(SkinPainter& painter, BRect frame);
	~SkinView() override;

	Widget& Add(Widget::Kind kind, const SkinElement* e, uint32 command = 0);
	Widget* Find(const std::string& element);
	void Changed();              // redraw
	void SetTarget(BMessenger target) { fTarget = target; }
	BRect FrameOf(const Widget& w);
	SkinPainter& Painter() { return fPainter; }
	// keyboard focus to an input widget (nullptr: none); cursor: byte offset
	void Focus(Widget* w, int cursor = 0);

	void Draw(BRect update) override;
	void MouseDown(BPoint where) override;
	void MouseMoved(BPoint where, uint32 transit, const BMessage* drag) override;
	void MouseUp(BPoint where) override;
	void KeyDown(const char* bytes, int32 count) override;
	void AttachedToWindow() override;
	void MessageReceived(BMessage* message) override;

private:
	Widget* HitTest(BPoint where, int* index);
	void Render();
	void Send(Widget& w, int index);
	int State(const Widget& w, int index = 0) const;

	SkinPainter& fPainter;
	BMessenger fTarget;
	class BMessageRunner* fAnimation = nullptr;
	Widget* fFocus = nullptr;
	std::vector<Widget> fWidgets;
	BBitmap* fCanvas;
	BView* fCanvasView;
	Widget* fPressed = nullptr;
	int fPressedIndex = -1;
	Widget* fSlider = nullptr;
	bool fDragging = false;      // moving the window by its background
	BPoint fDragOffset;
};
