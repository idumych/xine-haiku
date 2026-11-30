// PlaylistWindow.cpp: the playlist editor's widgets and the list's scrolling (xitk browser.c).
#include "PlaylistWindow.h"

#include <Application.h>
#include <InterfaceDefs.h>

#include "Commands.h"

enum {
	kMoveUp = 'wMUp', kMoveDown = 'wMDn', kPlay = 'wPly', kDelete = 'wDel', kDismiss = 'wDis', kInput = 'wInp',
};

// xine-ui lists each entry by its "ident": the file name
static std::string Ident(const std::string& mrl)
{
	size_t slash = mrl.find_last_of('/');
	return slash == std::string::npos || slash + 1 == mrl.size() ? mrl : mrl.substr(slash + 1);
}

PlaylistWindow::PlaylistWindow(const Skin& skin, SkinPainter& painter, const std::vector<std::string>& sources,
	BPoint where)
	:
	SkinWindow(skin, painter, "PlBG", "xine Playlist Editor", where)
{
	// playlist.c's creation (= drawing) order
	Add("PlMoveUp", Widget::kButton, kMoveUp);
	Add("PlMoveDn", Widget::kButton, kMoveDown);
	Add("PlPlay", Widget::kButton, kPlay);
	Add("PlDelete", Widget::kButton, kDelete);
	Add("PlDeleteAll", Widget::kButton, kCmdPlDeleteAll);
	Add("PlAdd", Widget::kLabelButton, kCmdPlAdd, "Add");
	Add("PlLoad", Widget::kLabelButton, kCmdPlLoad, "Load");
	Add("PlSave", Widget::kLabelButton, kCmdPlSave, "Save");
	Add("PlDismiss", Widget::kLabelButton, kDismiss, "Dismiss");
	static const char* const kList[] = {"PlItemBtn", "PlUp", "SliderPl", "PlDn", "PlLeft", "SliderHPl", "PlRight"};
	fList.Build(fView, skin, kList);
	Add("AutoPlayLbl", Widget::kLabel, 0, "Scan for:");
	Add("PlInputText", Widget::kInput, kInput);
	if (Widget* w = Add("AutoPlayBG", Widget::kButtonList, kCmdAutoPlay))
		w->labels = sources;
	Layout();
}

void PlaylistWindow::Layout()
{
	fList.items.clear();
	for (const auto& m : fMrls)
		fList.items.push_back(Ident(m));
	fList.Layout();
	Widget* in = fView->Find("PlInputText");
	if (in && in->cursor < 0) {
		int show = fList.selected >= 0 ? fList.selected : fCurrent;
		in->text = show >= 0 && show < (int)fMrls.size() ? fMrls[show] : "";
	}
	fView->Changed();
}

void PlaylistWindow::MessageReceived(BMessage* m)
{
	switch (fList.Handle(m)) {
		case SkinList::kActivated: {
			BMessage play(kCmdPlPlay);
			play.AddInt32("index", fList.selected);
			be_app->PostMessage(&play);
			return;
		}
		case SkinList::kHandled:
			Layout();
			return;
		case SkinList::kNone:
			break;
	}
	int& fSelected = fList.selected;
	switch (m->what) {
		case kMsgPlaylistUpdate: {
			fMrls.clear();
			const char* s;
			for (int32 i = 0; m->FindString("mrl", i, &s) == B_OK; i++)
				fMrls.push_back(s);
			fCurrent = m->GetInt32("current", -1);
			if (fSelected >= (int)fMrls.size())
				fSelected = -1;
			Layout();
			return;
		}
		case kMoveUp:
		case kMoveDown:
		case kPlay:
		case kDelete: {
			if (fSelected < 0)
				return;
			BMessage out(m->what == kPlay ? kCmdPlPlay : m->what == kDelete ? kCmdPlDelete : kCmdPlMove);
			out.AddInt32("index", fSelected);
			if (m->what == kMoveUp || m->what == kMoveDown) {
				int delta = m->what == kMoveUp ? -1 : 1;
				out.AddInt32("delta", delta);
				if (fSelected + delta >= 0 && fSelected + delta < (int)fMrls.size()) {
					fSelected += delta;
					fList.ShowSelected();  // keep the moved entry in view
				}
			}
			if (m->what == kDelete)
				fSelected = -1;
			be_app->PostMessage(&out);
			return;
		}
		case kInput: {
			BMessage out(kCmdPlAddMrl);
			out.AddString("text", m->GetString("text", ""));
			be_app->PostMessage(&out);
			return;
		}
		case kDismiss: Hide(); return;
		case kCmdPlDeleteAll:
			fSelected = -1;
			be_app->PostMessage(m);
			return;
		case kCmdPlAdd:
		case kCmdPlLoad:
		case kCmdPlSave:
		case kCmdAutoPlay:
			be_app->PostMessage(m);
			return;
	}
	BWindow::MessageReceived(m);
}

void PlaylistWindow::Show()
{
	BWindow::Show();
	if (!IsHidden())
		fView->Focus(fView->Find("PlInputText"));  // playlist.c: typing goes to the MRL entry
}
