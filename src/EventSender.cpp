// EventSender.cpp
#include "EventSender.h"

#include <Button.h>
#include <View.h>
#include <xine.h>

#include "Commands.h"
#include "Player.h"

enum { kEvent = 'eEvt', kClose = 'eCls' };

static const struct {
	int x, y, w, h, event;
	const char* label;
} kButtons[] = {
	{5, 5, 80, 23, XINE_EVENT_INPUT_MENU1, "Menu 1"},
	{5, 28, 80, 23, XINE_EVENT_INPUT_MENU2, "Menu 2"},
	{5, 52, 80, 23, XINE_EVENT_INPUT_MENU3, "Menu 3"},
	{85, 5, 80, 23, XINE_EVENT_INPUT_MENU4, "Menu 4"},
	{165, 5, 80, 23, XINE_EVENT_INPUT_MENU5, "Menu 5"},
	{165, 28, 80, 23, XINE_EVENT_INPUT_MENU6, "Menu 6"},
	{165, 52, 80, 23, XINE_EVENT_INPUT_MENU7, "Menu 7"},
	{57, 124, 23, 23, XINE_EVENT_INPUT_NUMBER_9, "9"},
	{34, 124, 23, 23, XINE_EVENT_INPUT_NUMBER_8, "8"},
	{11, 124, 23, 23, XINE_EVENT_INPUT_NUMBER_7, "7"},
	{57, 147, 23, 23, XINE_EVENT_INPUT_NUMBER_6, "6"},
	{34, 147, 23, 23, XINE_EVENT_INPUT_NUMBER_5, "5"},
	{11, 147, 23, 23, XINE_EVENT_INPUT_NUMBER_4, "4"},
	{57, 170, 23, 23, XINE_EVENT_INPUT_NUMBER_3, "3"},
	{34, 170, 23, 23, XINE_EVENT_INPUT_NUMBER_2, "2"},
	{11, 170, 23, 23, XINE_EVENT_INPUT_NUMBER_1, "1"},
	{11, 193, 23, 23, XINE_EVENT_INPUT_NUMBER_0, "0"},
	{34, 193, 46, 23, XINE_EVENT_INPUT_NUMBER_10_ADD, "+10"},
	{90, 39, 70, 40, XINE_EVENT_INPUT_UP, "Up"},
	{20, 79, 70, 40, XINE_EVENT_INPUT_LEFT, "Left"},
	{95, 84, 60, 30, XINE_EVENT_INPUT_SELECT, "Select"},
	{160, 79, 70, 40, XINE_EVENT_INPUT_RIGHT, "Right"},
	{90, 119, 70, 40, XINE_EVENT_INPUT_DOWN, "Down"},
	{165, 124, 80, 23, XINE_EVENT_INPUT_ANGLE_NEXT, "Angle +"},
	{165, 147, 80, 23, XINE_EVENT_INPUT_ANGLE_PREVIOUS, "Angle -"},
};

// event_sender.c's view: the keys a remote has
class EventView : public BView {
public:
	EventView(BRect r) : BView(r, "events", B_FOLLOW_ALL, B_WILL_DRAW) {}
	void KeyDown(const char* bytes, int32 count) override
	{
		int event = -1;
		switch (bytes[0]) {
			case B_UP_ARROW: event = XINE_EVENT_INPUT_UP; break;
			case B_DOWN_ARROW: event = XINE_EVENT_INPUT_DOWN; break;
			case B_LEFT_ARROW: event = XINE_EVENT_INPUT_LEFT; break;
			case B_RIGHT_ARROW: event = XINE_EVENT_INPUT_RIGHT; break;
			case B_ENTER: event = XINE_EVENT_INPUT_SELECT; break;
			case '+': event = XINE_EVENT_INPUT_NUMBER_10_ADD; break;
			default:
				if (bytes[0] >= '0' && bytes[0] <= '9')
					event = XINE_EVENT_INPUT_NUMBER_0 + bytes[0] - '0';
		}
		if (event < 0) {
			BView::KeyDown(bytes, count);
			return;
		}
		BMessage m(kEvent);
		m.AddInt32("event", event);
		Window()->PostMessage(&m);
	}
};

EventSender::EventSender(Player* player)
	:
	BWindow(BRect(0, 0, 249, 220).OffsetToCopy(200, 100), "xine Event Sender", B_TITLED_WINDOW,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS),
	fPlayer(player)
{
	// shortcut: fixed frames as in the original rather than a layout; fine at the default font size
	EventView* v = new EventView(Bounds());
	v->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	AddChild(v);
	int n = 0;
	for (const auto& b : kButtons) {
		BMessage* m = new BMessage(kEvent);
		m->AddInt32("event", b.event);
		BButton* button = new BButton(BRect(b.x, b.y, b.x + b.w - 1, b.y + b.h - 1), NULL, b.label, m);
		button->SetFlags(button->Flags() & ~B_NAVIGABLE);  // the keys go to the stream, not focus
		v->AddChild(button);
		if (n < 7)
			fMenus[n] = button;
		n++;
	}
	v->AddChild(new BButton(BRect(250 - 70 - 5, 221 - 23 - 5, 250 - 5 - 1, 221 - 5 - 1), NULL, "Close",
		new BMessage(kClose)));
	v->MakeFocus();
}

void EventSender::UpdateMenuButtons(const std::string& mrl)
{
	static const char* const kDvd[] = {"Menu toggle", "Title", "Root", "Subpicture", "Audio", "Angle", "Part"};
	static const char* const kBd[] = {"Top Menu", "Popup Menu", "Menu 3", "Menu 4", "Menu 5", "Menu 6", "Menu 7"};
	static const char* const kVdr[] = {"Menu", "Red", "Green", "Yellow", "Blue", "Menu 6", "Menu 7"};
	const char* const* names = !mrl.compare(0, 5, "dvd:/") || !mrl.compare(0, 8, "dvdnav:/") ? kDvd
		: !mrl.compare(0, 4, "bd:/") ? kBd : !mrl.compare(0, 4, "xvdr") ? kVdr : NULL;
	for (int i = 0; i < 7; i++)
		fMenus[i]->SetLabel(names ? names[i] : kButtons[i].label);
}

void EventSender::MessageReceived(BMessage* m)
{
	switch (m->what) {
		case kEvent: {
			xine_event_t e = {};
			e.type = m->GetInt32("event", 0);
			e.stream = fPlayer->Stream();
			xine_event_send(fPlayer->Stream(), &e);
			return;
		}
		case kClose: Hide(); return;
	}
	BWindow::MessageReceived(m);
}

bool EventSender::QuitRequested()
{
	if (gAppQuitting)
		return true;
	Hide();
	return false;
}
