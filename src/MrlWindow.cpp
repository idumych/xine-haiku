// MrlWindow.cpp
#include "MrlWindow.h"

#include <cstdlib>
#include <climits>
#include <unistd.h>

#include <Application.h>
#include <MenuItem.h>
#include <PopUpMenu.h>

#include "Commands.h"
#include "filters.h"

enum { kSource = 'mSrc', kFilter = 'mFlt', kPlay = 'mPly', kSelect = 'mSel', kDismiss = 'mDis' };

MrlWindow::MrlWindow(const Skin& skin, SkinPainter& painter, Player* player, BPoint where)
	:
	SkinWindow(skin, painter, "MrlBG", "xine MRL Browser", where),
	fPlayer(player)
{
	// mrlbrowser.c's creation order
	static const char* const kList[] = {"MrlItemBtn", "MrlUp", "SliderMrl", "MrlDn", "MrlLeft", "SliderHMrl", "MrlRight"};
	fList.Build(fView, skin, kList);
	Add("MrlPlay", Widget::kButton, kPlay);
	Add("MrlSelect", Widget::kLabelButton, kSelect, "Add");
	Add("MrlDismiss", Widget::kLabelButton, kDismiss, "Dismiss");
	Add("MrlCurOrigin", Widget::kLabel);
	Add("MrlPlugLabel", Widget::kLabel, 0, "Source:");
	std::vector<std::string> sources = player->BrowseIds();
	if (Widget* w = Add("MrlPlugNameBG", Widget::kButtonList, kSource))
		w->labels = sources;
	// combo.c: the filter's name in bitmap letters, its drop-down button right after it
	if (Widget* label = Add("MrlFilt", Widget::kLabel, kFilter, "All")) {
		Widget* button = Add("MrlFilt", Widget::kButton, kFilter);
		button->dx = painter.Frame(*label->element).IntegerWidth() + 1;
	}

	// shortcut: starts in the current folder (home when started from Tracker); xine-ui remembers the last one
	char cwd[PATH_MAX];
	std::string start = getcwd(cwd, sizeof(cwd)) && strcmp(cwd, "/") ? cwd : getenv("HOME") ? getenv("HOME") : "/";
	Browse("FILE", start);
}

void MrlWindow::Browse(const std::string& source, const std::string& origin)
{
	fSource = source;
	fOrigin = origin;
	if (source == "FILE") {
		char abs[PATH_MAX];
		if (realpath(origin.c_str(), abs))
			fOrigin = abs;
	}
	fAll = fPlayer->Browse(fSource, fOrigin);
	fList.selected = -1;
	fList.start = 0;
	if (Widget* w = fView->Find("MrlCurOrigin"))
		w->text = fOrigin;
	Refilter();
}

void MrlWindow::Refilter()
{
	fShown.clear();
	fList.items.clear();
	std::string prefix = fOrigin + (fOrigin.size() && fOrigin.back() == '/' ? "" : "/");
	for (const auto& e : fAll) {
		// mrlbrowser.c lists names relative to the origin, folders with a slash
		std::string name = e.mrl.compare(0, prefix.size(), prefix) == 0 ? e.mrl.substr(prefix.size()) : e.mrl;
		if (!e.dir && !FilterMatches(fFilter, name))
			continue;
		if (e.dir && (name.empty() || name.back() != '/'))
			name += "/";
		fShown.push_back(e);
		fList.items.push_back(name);
	}
	fList.Layout();
}

void MrlWindow::Send(bool play)
{
	if (fList.selected < 0 || fList.selected >= (int)fShown.size())
		return;
	const Player::Entry& e = fShown[fList.selected];
	if (e.dir) {
		Browse(fSource, e.mrl);
		return;
	}
	BMessage m(kCmdPlAddMrls);
	m.AddString("mrl", e.mrl.c_str());
	m.AddBool("play", play);
	be_app->PostMessage(&m);
}

void MrlWindow::MessageReceived(BMessage* m)
{
	switch (fList.Handle(m)) {
		case SkinList::kActivated: Send(true); return;  // double-click: open a folder, play a file
		case SkinList::kHandled: return;
		case SkinList::kNone: break;
	}
	switch (m->what) {
		case kSource: Browse(m->GetString("label", "FILE"), fSource == m->GetString("label", "") ? fOrigin : ""); return;
		case kFilter: {
			// shortcut: a menu instead of xitk's drop-down list window
			BPopUpMenu menu("filter", false, false);
			const auto& names = FilterNames();
			for (size_t i = 0; i < names.size(); i++) {
				BMenuItem* item = new BMenuItem(names[i].c_str(), NULL);
				item->SetMarked((int)i == fFilter);
				menu.AddItem(item);
			}
			Widget* label = fView->Find("MrlFilt");
			BRect f = fView->FrameOf(*label);
			BMenuItem* chosen = menu.Go(fView->ConvertToScreen(f.LeftBottom()), false, true);
			if (chosen) {
				fFilter = menu.IndexOf(chosen);
				label->text = names[fFilter];
				Refilter();
			}
			return;
		}
		case kPlay: Send(true); return;
		case kSelect: Send(false); return;
		case kDismiss: Hide(); return;
	}
	BWindow::MessageReceived(m);
}
