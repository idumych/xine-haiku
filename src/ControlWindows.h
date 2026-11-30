// ControlWindows.h: xine-ui's video control (control.c) and audio control (acontrol.c) windows.
#pragma once

#include <Window.h>

#include "SkinList.h"
#include "SkinView.h"

class Player;

// a titled window whose content is one skin background and its widgets; closing hides it
class SkinWindow : public BWindow {
public:
	SkinWindow(const Skin& skin, SkinPainter& painter, const char* background, const char* title, BPoint where);
	bool QuitRequested() override;

protected:
	Widget* Add(const char* element, Widget::Kind kind, uint32 command = 0, const char* text = NULL);

	const Skin& fSkin;
	SkinView* fView;
};

class VideoControlWindow : public SkinWindow {
public:
	VideoControlWindow(const Skin& skin, SkinPainter& painter, Player* player, BPoint where);
	void Show() override;
	void MessageReceived(BMessage* message) override;

private:
	Player* fPlayer;
	Widget* fSliders[7] = {};
	SkinList fSkins;
};

class AudioControlWindow : public SkinWindow {
public:
	AudioControlWindow(const Skin& skin, SkinPainter& painter, Player* player, BPoint where);
	void Show() override;
	void MessageReceived(BMessage* message) override;

private:
	Player* fPlayer;
	Widget* fSliders[11] = {};   // 10 bands, then amplification
};
