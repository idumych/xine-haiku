// EventSender.h: xine-ui's event sender (event_sender.c): DVD/Blu-ray menu navigation,
// native buttons at the original's places.
#pragma once

#include <string>

#include <Window.h>

class Player;

class EventSender : public BWindow {
public:
	explicit EventSender(Player* player);
	void MessageReceived(BMessage* message) override;
	bool QuitRequested() override;
	void UpdateMenuButtons(const std::string& mrl);  // the menu buttons' names depend on the source

private:
	Player* fPlayer;
	class BButton* fMenus[7];
};
