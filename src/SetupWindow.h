// SetupWindow.h: xine-ui's setup window (setup.c) with native controls: xine's configuration,
// one tab per section, filtered by the experience level.
#pragma once

#include <string>
#include <vector>

#include <Window.h>
#include <xine.h>

class BButton;
class BTabView;

class SetupWindow : public BWindow {
public:
	SetupWindow(xine_t* xine, const std::string& configFile);
	void MessageReceived(BMessage* message) override;
	bool QuitRequested() override;

private:
	struct Control {
		std::string key;
		int type;
		BView* view;
	};
	void Build();               // tabs and controls from the current configuration
	void Apply();
	void SetDirty(bool dirty);

	xine_t* fXine;
	std::string fConfigFile;
	BTabView* fTabs;
	BButton* fApply;
	BButton* fRevert;
	std::vector<Control> fControls;
};
