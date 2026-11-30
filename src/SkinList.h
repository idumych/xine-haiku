// SkinList.h: xitk's skinned browser (browser.c): rows of labelbuttons with arrows and sliders.
#pragma once

#include <string>
#include <vector>

#include <Message.h>

#include "SkinView.h"

class SkinList {
public:
	// names: rows, up, vertical slider, down, left, horizontal slider, right (skin elements);
	// the widgets are added to view in browser.c's order
	void Build(SkinView* view, const Skin& skin, const char* const names[7]);

	enum Event { kNone, kHandled, kActivated };  // kActivated: double-click on Selected()
	Event Handle(BMessage* m);  // scrolling and row clicks
	void Layout();              // after changing items or selection

	std::vector<std::string> items;
	int selected = -1;
	int start = 0;
	void ShowSelected();        // scroll so the selection is visible

private:
	SkinView* fView = nullptr;
	std::vector<Widget*> fRows;
	Widget* fVSlider = nullptr;
	Widget* fHSlider = nullptr;
	int fHPos = 0;
	bigtime_t fLastClick = 0;
};
