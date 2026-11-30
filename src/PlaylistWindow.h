// PlaylistWindow.h: xine-ui's playlist editor, skinned (playlist.c).
#pragma once

#include <string>
#include <vector>

#include "ControlWindows.h"
#include "SkinList.h"

class PlaylistWindow : public SkinWindow {
public:
	PlaylistWindow(const Skin& skin, SkinPainter& painter, const std::vector<std::string>& sources,
		BPoint where);
	void MessageReceived(BMessage* message) override;
	void Show() override;

private:
	void Layout();

	SkinList fList;
	std::vector<std::string> fMrls;
	int fCurrent = -1;
};
