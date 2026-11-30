// MrlWindow.h: xine-ui's MRL browser, skinned (mrl_browser.c, xitk mrlbrowser.c).
#pragma once

#include "ControlWindows.h"
#include "Player.h"
#include "SkinList.h"

class MrlWindow : public SkinWindow {
public:
	MrlWindow(const Skin& skin, SkinPainter& painter, Player* player, BPoint where);
	void MessageReceived(BMessage* message) override;

private:
	void Browse(const std::string& source, const std::string& origin);
	void Refilter();
	void Send(bool play);    // the selected entry to the playlist

	Player* fPlayer;
	SkinList fList;
	std::string fSource, fOrigin;
	std::vector<Player::Entry> fAll, fShown;
	int fFilter = 0;
};
