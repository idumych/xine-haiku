// PanelWindow.cpp: the main panel's widgets and what each one does (xine-ui panel.c).
#include "PanelWindow.h"

#include <cstring>

#include <Application.h>

#include "Commands.h"
#include "Keys.h"

struct PanelItem {
	const char* element;
	Widget::Kind kind;
	uint32 command;
};

// skin elements of the main panel, in xine-ui's creation (= drawing) order
static const PanelItem kItems[] = {
	{"BackGround", Widget::kBackground, 0},
	{"Close", Widget::kButton, kCmdHidePanel},
	{"Eject", Widget::kButton, kCmdEject},
	{"Nav", Widget::kButton, kCmdNav},
	{"Exit", Widget::kButton, kCmdQuit},
	{"Setup", Widget::kButton, kCmdSetup},
	{"FullScreen", Widget::kButton, kCmdFullScreen},
	{"TitleLabel", Widget::kLabel, 0},
	{"TimeLabel", Widget::kLabel, kCmdToggleRuntime},
	{"AudioNext", Widget::kButton, kCmdAudioNext},
	{"AudioPrev", Widget::kButton, kCmdAudioPrev},
	{"AudioLabel", Widget::kLabel, 0},
	{"SpuNext", Widget::kButton, kCmdSpuNext},
	{"SpuPrev", Widget::kButton, kCmdSpuPrev},
	{"SpuLabel", Widget::kLabel, 0},
	{"PlayFast", Widget::kButton, kCmdFaster},
	{"PlaySlow", Widget::kButton, kCmdSlower},
	{"Next", Widget::kButton, kCmdNext},
	{"Pause", Widget::kButton, kCmdPause},
	{"Play", Widget::kButton, kCmdPlay},
	{"Stop", Widget::kButton, kCmdStop},
	{"Prev", Widget::kButton, kCmdPrev},
	{"Mute", Widget::kButton, kCmdMute},
	{"SliderVol", Widget::kSlider, kCmdVolume},
	{"Snapshot", Widget::kButton, kCmdSnapshot},
	{"AutoPlayGUI", Widget::kButtonList, kCmdAutoPlay},
	{"PlBtn", Widget::kButton, kCmdPlaylist},
	{"CtlBtn", Widget::kButton, kCmdControl},
	{"AudioCtlBtn", Widget::kButton, kCmdAudioControl},
	{"MrlBtn", Widget::kButton, kCmdMrlBrowser},
	{"SliderPlay", Widget::kSlider, kCmdSeek},
};

PanelWindow::PanelWindow(const Skin& skin, SkinPainter& painter, const std::vector<std::string>& sources,
	BPoint where)
	:
	BWindow(BRect(0, 0, 10, 10), "xine Panel", B_NO_BORDER_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS)
{
	const SkinElement* bg = skin.Find("BackGround");
	BRect frame = painter.Frame(*bg, 1).OffsetToCopy(B_ORIGIN);
	ResizeTo(frame.Width(), frame.Height());
	MoveTo(where);
	fView = new SkinView(painter, frame);
	for (const PanelItem& it : kItems) {
		const SkinElement* e = skin.Find(it.element);
		if (!e)
			continue;
		Widget& w = fView->Add(it.kind, e, it.command);
		if (!strcmp(it.element, "SliderPlay"))
			w.upper = 65535;
		if (!strcmp(it.element, "TimeLabel"))
			w.text = "00:00:00";
	}
	Widget* list = fView->Find("AutoPlayGUI");
	if (list)
		list->labels = sources;
	AddChild(fView);
	fView->MakeFocus();
	AddPlayerShortcuts(this);
}

void PanelWindow::MessageReceived(BMessage* m)
{
	if (m->what != kMsgPanelUpdate) {
		BWindow::MessageReceived(m);
		return;
	}
	const char* s;
	int32 v;
	bool b;
	if (m->FindString("title", &s) == B_OK) fView->Find("TitleLabel")->text = s;
	if (m->FindString("time", &s) == B_OK) fView->Find("TimeLabel")->text = s;
	if (m->FindString("audio", &s) == B_OK) fView->Find("AudioLabel")->text = s;
	if (m->FindString("spu", &s) == B_OK) fView->Find("SpuLabel")->text = s;
	if (m->FindInt32("pos", &v) == B_OK) {
		Widget* w = fView->Find("SliderPlay");
		if (!w->pressed)  // not while the user drags it
			w->value = v;
	}
	if (m->FindInt32("volume", &v) == B_OK) {
		Widget* w = fView->Find("SliderVol");
		if (!w->pressed)
			w->value = v;
	}
	if (m->FindBool("paused", &b) == B_OK) fView->Find("Pause")->toggled = b;
	if (m->FindBool("muted", &b) == B_OK) fView->Find("Mute")->toggled = b;
	fView->Changed();
}

bool PanelWindow::QuitRequested()
{
	if (gAppQuitting)
		return true;
	be_app->PostMessage(B_QUIT_REQUESTED);  // closing a xine window quits xine
	return false;
}
