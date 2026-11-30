// Keys.cpp
#include "Keys.h"

#include <Application.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <Window.h>

#include "Commands.h"

static void Post(uint32 what, int32 value = 0, bool hasValue = false)
{
	BMessage m(what);
	if (hasValue)
		m.AddInt32("value", value);
	be_app->PostMessage(&m);
}

bool HandlePlayerKey(const BMessage* msg)
{
	int32 raw = msg->GetInt32("raw_char", 0), mods = msg->GetInt32("modifiers", 0), key = 0;
	const char* bytes = msg->GetString("bytes", "");
	key = (uint8)bytes[0];
	if (mods & (B_COMMAND_KEY | B_OPTION_KEY))
		return false;
	if (mods & B_CONTROL_KEY) {  // Ctrl+M: mute
		if (raw == 'm') {
			Post(kCmdMute);
			return true;
		}
		return false;
	}
	switch (key) {
		case B_ENTER: Post(kCmdPlay); return true;
		case B_SPACE: Post(kCmdPause); return true;
		case 'S': Post(kCmdStop); return true;
		case 't': Post(kCmdSnapshot); return true;
		case B_PAGE_DOWN: Post(kCmdNext); return true;
		case B_PAGE_UP: Post(kCmdPrev); return true;
		case B_LEFT_ARROW: Post(kCmdSeekRelative, -60, true); return true;
		case B_RIGHT_ARROW: Post(kCmdSeekRelative, 60, true); return true;
		case B_UP_ARROW: Post(kCmdFaster); return true;
		case B_DOWN_ARROW: Post(kCmdSlower); return true;
		case 'V': Post(kCmdVolumeStep, 1, true); return true;
		case 'v': Post(kCmdVolumeStep, -1, true); return true;
		case '+': Post(kCmdAudioNext); return true;
		case '.': Post(kCmdSpuNext); return true;
		case 'f': Post(kCmdFullScreen); return true;
		case 'g': Post(kCmdTogglePanel); return true;
		case 'q': Post(kCmdQuit); return true;
	}
	return false;
}

// a shortcut's target must live in the window's looper: this one hands the command to the app
class Forwarder : public BHandler {
public:
	void MessageReceived(BMessage* m) override { be_app->PostMessage(m); }
};

void AddPlayerShortcuts(BWindow* w)
{
	BHandler* toApp = new Forwarder;
	w->AddHandler(toApp);
	w->AddShortcut('O', B_COMMAND_KEY, new BMessage(kCmdOpen), toApp);
	w->AddShortcut('C', B_COMMAND_KEY | B_SHIFT_KEY, new BMessage(kCmdControl), toApp);  // Alt+C is Copy
	w->AddShortcut('M', B_COMMAND_KEY, new BMessage(kCmdMrlBrowser), toApp);
	w->AddShortcut('P', B_COMMAND_KEY, new BMessage(kCmdPlaylist), toApp);
	w->AddShortcut('E', B_COMMAND_KEY, new BMessage(kCmdNav), toApp);
	w->AddShortcut(',', B_COMMAND_KEY, new BMessage(kCmdSetup), toApp);  // Haiku: settings
}
