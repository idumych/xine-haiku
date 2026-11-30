// ControlWindows.cpp
#include "ControlWindows.h"

#include <cstring>

#include <xine.h>

#include "Commands.h"
#include "Keys.h"
#include "Player.h"

enum { kSlide = 'wSld', kFlat = 'wFlt', kDismiss = 'wDis' };

SkinWindow::SkinWindow(const Skin& skin, SkinPainter& painter, const char* background, const char* title,
	BPoint where)
	:
	BWindow(BRect(0, 0, 10, 10), title, B_TITLED_WINDOW, B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS),
	fSkin(skin)
{
	const SkinElement* bg = skin.Find(background);
	BRect frame = bg ? painter.Frame(*bg, 1).OffsetToCopy(B_ORIGIN) : BRect(0, 0, 99, 99);
	ResizeTo(frame.Width(), frame.Height());
	MoveTo(where);
	fView = new SkinView(painter, frame);
	fView->SetTarget(BMessenger(this));
	AddChild(fView);
	fView->MakeFocus();
	AddPlayerShortcuts(this);
	Add(background, Widget::kBackground);
}

Widget* SkinWindow::Add(const char* element, Widget::Kind kind, uint32 command, const char* text)
{
	const SkinElement* e = fSkin.Find(element);
	if (!e)
		return nullptr;
	Widget& w = fView->Add(kind, e, command);
	if (text)
		w.text = text;
	return &w;
}

bool SkinWindow::QuitRequested()
{
	if (gAppQuitting)
		return true;
	Hide();  // the close box dismisses, as in xine-ui
	return false;
}

// control.c: hue … noise, 0..65535 each; xine-lib maps that onto what the video driver offers
static const struct {
	int param;
	const char* slider;
	const char* label;
	const char* text;
} kVideo[] = {
	{XINE_PARAM_VO_HUE, "SliderCtlHue", "CtlHueLbl", "Hue"},
	{XINE_PARAM_VO_SATURATION, "SliderCtlSat", "CtlSatLbl", "Sat"},
	{XINE_PARAM_VO_BRIGHTNESS, "SliderCtlBright", "CtlBrightLbl", "Brt"},
	{XINE_PARAM_VO_CONTRAST, "SliderCtlCont", "CtlContLbl", "Ctr"},
	{XINE_PARAM_VO_GAMMA, "SliderCtlGamma", "CtlGammaLbl", "Gam"},
	{XINE_PARAM_VO_SHARPNESS, "SliderCtlSharp", "CtlSharpLbl", "Sha"},
	{XINE_PARAM_VO_NOISE_REDUCTION, "SliderCtlNoise", "CtlNoiseLbl", "Noi"},
};

VideoControlWindow::VideoControlWindow(const Skin& skin, SkinPainter& painter, Player* player, BPoint where)
	:
	SkinWindow(skin, painter, "CtlBG", "xine Control Window", where),
	fPlayer(player)
{
	for (int i = 0; i < 7; i++) {
		fSliders[i] = Add(kVideo[i].slider, Widget::kSlider, kSlide);
		if (fSliders[i]) {
			fSliders[i]->id = i;
			fSliders[i]->upper = 65535;
		}
		Add(kVideo[i].label, Widget::kLabel, 0, kVideo[i].text);
	}
	Add("CtlSkLbl", Widget::kLabel, 0, "Choose a Skin");
	// the skin browser; nothing to scroll with one skin, so the scroll bars show no paddle
	const char* browser[] = {"CtlSkUp", "SliderCtlSk", "CtlSkDn", "CtlSkLeft", "SliderHCtlSk", "CtlSkRight"};
	for (const char* name : browser) {
		Widget* w = Add(name, strstr(name, "Slider") ? Widget::kSlider : Widget::kButton);
		if (w && w->kind == Widget::kSlider)
			w->enabled = false;
	}
	const SkinElement* item = skin.Find("CtlSkItemBtn");
	if (item) {
		int h = painter.Frame(*item).IntegerHeight() + 1;
		for (int i = 0; i < item->GetInt("browser.entries"); i++) {
			Widget* r = Add("CtlSkItemBtn", Widget::kLabelButton);
			r->dy = i * (h + 1);
			// shortcut: only the bundled skin is listed, and choosing it does nothing; list
			// data/skins and re-skin the windows when more skins are shipped
			r->text = i == 0 ? "xinetic" : "";
			r->enabled = false;
		}
	}
	Add("CtlDismiss", Widget::kLabelButton, kDismiss, "Dismiss");
}

void VideoControlWindow::Show()
{
	// control.c (xine-lib 1.1 way): a control works if the driver takes a new value
	for (int i = 0; i < 7; i++) {
		Widget* w = fSliders[i];
		if (!w)
			continue;
		int old = fPlayer->Param(kVideo[i].param);
		int test = old < 65535 / 3 || old > 65535 * 2 / 3 ? 65535 - old : 0;
		fPlayer->SetParam(kVideo[i].param, test);
		w->enabled = fPlayer->Param(kVideo[i].param) != old;
		fPlayer->SetParam(kVideo[i].param, old);
		w->value = old;
	}
	fView->Changed();
	BWindow::Show();
}

void VideoControlWindow::MessageReceived(BMessage* m)
{
	switch (m->what) {
		case kSlide: {
			int i = m->GetInt32("index", 0);
			fPlayer->SetParam(kVideo[i].param, m->GetInt32("value", 0));
			// the driver may snap to coarser steps
			fSliders[i]->value = fPlayer->Param(kVideo[i].param);
			fView->Changed();
			return;
		}
		case kDismiss: Hide(); return;
	}
	BWindow::MessageReceived(m);
}

static const char* kBands[] = {"SliderACtl30", "SliderACtl60", "SliderACtl125", "SliderACtl250",
	"SliderACtl500", "SliderACtl1k", "SliderACtl2k", "SliderACtl4k", "SliderACtl8k", "SliderACtl16k"};

AudioControlWindow::AudioControlWindow(const Skin& skin, SkinPainter& painter, Player* player, BPoint where)
	:
	SkinWindow(skin, painter, "ACtlBG", "xine audio control Window", where),
	fPlayer(player)
{
	// acontrol.c: bands -50..50, amplification 0..200 (100: unchanged)
	for (int i = 0; i < 11; i++) {
		fSliders[i] = Add(i < 10 ? kBands[i] : "SliderACtlAmp", Widget::kSlider, kSlide);
		if (fSliders[i]) {
			fSliders[i]->id = i;
			fSliders[i]->lower = i < 10 ? -50 : 0;
			fSliders[i]->upper = i < 10 ? 50 : 200;
		}
	}
	Add("ACtlFlat", Widget::kLabelButton, kFlat, "----");
	Add("ACtlDismiss", Widget::kLabelButton, kDismiss, "Dismiss");
}

static int Param(int i)
{
	return i < 10 ? XINE_PARAM_EQ_30HZ + i : XINE_PARAM_AUDIO_AMP_LEVEL;
}

void AudioControlWindow::Show()
{
	for (int i = 0; i < 11; i++)
		if (fSliders[i]) {
			int v = fPlayer->Param(Param(i));
			fSliders[i]->value = v < fSliders[i]->lower ? fSliders[i]->lower
				: v > fSliders[i]->upper ? fSliders[i]->upper : v;
		}
	fView->Changed();
	BWindow::Show();
}

void AudioControlWindow::MessageReceived(BMessage* m)
{
	switch (m->what) {
		case kSlide:
			fPlayer->SetParam(Param(m->GetInt32("index", 0)), m->GetInt32("value", 0));
			return;
		case kFlat:
			// "Neutral sound": every band back to 0, amplification left alone
			for (int i = 0; i < 10; i++) {
				fPlayer->SetParam(Param(i), 0);
				if (fSliders[i])
					fSliders[i]->value = 0;
			}
			fView->Changed();
			return;
		case kDismiss: Hide(); return;
	}
	BWindow::MessageReceived(m);
}
