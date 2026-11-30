// PanelWindow.h: xine-ui's main control panel, skinned.
#pragma once

#include <string>
#include <vector>

#include <Window.h>

#include "SkinView.h"

class PanelWindow : public BWindow {
public:
	PanelWindow(const Skin& skin, SkinPainter& painter, const std::vector<std::string>& sources, BPoint where);
	void MessageReceived(BMessage* message) override;
	bool QuitRequested() override;

private:
	SkinView* fView;
};
