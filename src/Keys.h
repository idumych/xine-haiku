// Keys.h: xine-ui's default key bindings (kbindings_common.c), shared by every player window.
#pragma once

class BMessage;
class BPoint;
class BWindow;

// a B_KEY_DOWN message: true if it was a player key (sent on to the app)
bool HandlePlayerKey(const BMessage* keyDown);
// xine-ui's Meta bindings as Alt shortcuts (Haiku's command key), plus Alt+O to open a file
void AddPlayerShortcuts(BWindow* window);
// xine-ui's right-click menu (menus.c), with the entries this port has, plus About
void ShowPlayerMenu(BPoint screenWhere);
