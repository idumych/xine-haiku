// SkinList.cpp
#include "SkinList.h"

#include <InterfaceDefs.h>
#include <OS.h>

enum { kRow = 'lRow', kUp = 'lUp_', kDown = 'lDn_', kVSlider = 'lVSl', kLeft = 'lLft', kRight = 'lRgt', kHSlider = 'lHSl' };

void SkinList::Build(SkinView* view, const Skin& skin, const char* const names[7])
{
	fView = view;
	static const uint32 kCommands[] = {kUp, kVSlider, kDown, kLeft, kHSlider, kRight};
	for (int i = 1; i < 7; i++) {
		const SkinElement* e = skin.Find(names[i]);
		if (!e)
			continue;
		bool slider = i == 2 || i == 5;
		Widget& w = view->Add(slider ? Widget::kSlider : Widget::kButton, e, kCommands[i - 1]);
		if (slider)
			(i == 2 ? fVSlider : fHSlider) = &w;
	}
	// one labelbutton per visible row, 1 px apart
	const SkinElement* item = skin.Find(names[0]);
	if (!item)
		return;
	int h = view->Painter().Frame(*item).IntegerHeight() + 1;
	for (int i = 0; i < item->GetInt("browser.entries"); i++) {
		Widget& r = view->Add(Widget::kLabelButton, item, kRow);
		r.id = i;
		r.dy = i * (h + 1);
		fRows.push_back(&r);
	}
}

void SkinList::ShowSelected()
{
	if (selected < 0)
		return;
	if (selected < start)
		start = selected;
	else if (selected >= start + (int)fRows.size())
		start = selected - fRows.size() + 1;
}

void SkinList::Layout()
{
	if (fRows.empty())
		return;
	int n = fRows.size(), size = items.size();
	int ymax = size - n > 0 ? size - n : 0;
	start = start > ymax ? ymax : start < 0 ? 0 : start;

	// the horizontal range: the widest entry against the row's text area (row width - 4)
	int widest = 0;
	for (const auto& s : items) {
		int w = (int)fView->Painter().TextWidth(*fRows[0]->element, s.c_str());
		widest = w > widest ? w : widest;
	}
	int dw = widest - (fView->FrameOf(*fRows[0]).IntegerWidth() + 1 - 4);
	fHPos = dw <= 0 ? 0 : fHPos > dw ? dw : fHPos;

	for (int i = 0; i < n; i++) {
		int idx = start + i;
		Widget* r = fRows[i];
		r->enabled = idx < size;
		r->text = idx < size ? items[idx] : "";
		r->toggled = idx == selected;
		r->offset = -fHPos;
	}
	// no paddle while everything fits
	if (fVSlider) {
		fVSlider->upper = ymax;
		fVSlider->value = ymax - start;
	}
	if (fHSlider) {
		fHSlider->upper = dw > 0 ? dw : 0;
		fHSlider->value = fHPos;
	}
	fView->Changed();
}

SkinList::Event SkinList::Handle(BMessage* m)
{
	int32 v = m->GetInt32("value", 0);
	switch (m->what) {
		case kRow: {
			int idx = start + m->GetInt32("index", 0);
			bigtime_t now = system_time(), speed = 500000;
			get_click_speed(&speed);
			bool dbl = idx == selected && now - fLastClick < speed;
			fLastClick = now;
			if (!dbl)
				selected = idx == selected ? -1 : idx;  // rows are radio buttons that can be released
			Layout();
			return dbl ? kActivated : kHandled;
		}
		case kUp: start--; break;
		case kDown: start++; break;
		case kVSlider: start = (fVSlider ? fVSlider->upper : 0) - v; break;
		case kLeft: fHPos = fHPos > 0 ? fHPos - 1 : 0; break;
		case kRight: fHPos++; break;
		case kHSlider: fHPos = v; break;
		case B_MOUSE_WHEEL_CHANGED: {
			float dy = m->GetFloat("be:wheel_delta_y", 0);
			start += dy > 0 ? 1 : dy < 0 ? -1 : 0;
			break;
		}
		default: return kNone;
	}
	Layout();
	return kHandled;
}
