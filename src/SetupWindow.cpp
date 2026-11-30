// SetupWindow.cpp: layout as in the approved mockup: each setting is a titled box with its control
// and, at the right, its configuration key.
#include "SetupWindow.h"

#include <cctype>
#include <cstdlib>
#include <set>

#include <Box.h>
#include <Button.h>
#include <CheckBox.h>
#include <GroupView.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <ScrollView.h>
#include <Slider.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <TabView.h>
#include <TextControl.h>

#include "Commands.h"

enum { kChanged = 'sChg', kLevel = 'sLvl', kOK = 'sOK_', kApplyMsg = 'sApl', kRevertMsg = 'sRev' };

static BStringView* KeyLabel(const char* key)
{
	BStringView* v = new BStringView(NULL, key);
	BFont f(be_plain_font);
	f.SetSize(f.Size() * 0.85);
	v->SetFont(&f);
	v->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_2_TINT);
	return v;
}

static BBox* Entry(const char* title, BView* control, const char* key)
{
	BBox* box = new BBox((const char*)NULL);
	box->SetLabel(title);
	// a BBox lays out exactly one child below its label
	BGroupView* inner = new BGroupView(B_HORIZONTAL, B_USE_DEFAULT_SPACING);
	BLayoutBuilder::Group<>(inner)
		.SetInsets(B_USE_SMALL_SPACING, 0, B_USE_SMALL_SPACING, B_USE_SMALL_SPACING)
		.Add(control)
		.AddGlue()
		.Add(KeyLabel(key));
	box->AddChild(inner);
	return box;
}

SetupWindow::SetupWindow(xine_t* xine, const std::string& configFile)
	:
	BWindow(BRect(80, 80, 709, 609), "xine setup", B_TITLED_WINDOW, B_ASYNCHRONOUS_CONTROLS),
	fXine(xine),
	fConfigFile(configFile)
{
	fTabs = new BTabView("tabs", B_WIDTH_FROM_LABEL);
	fTabs->SetBorder(B_NO_BORDER);
	BStringView* note = new BStringView(NULL, "(*) Takes effect after xine is restarted.");
	BButton* ok = new BButton("OK", new BMessage(kOK));
	fApply = new BButton("Apply", new BMessage(kApplyMsg));
	fRevert = new BButton("Revert", new BMessage(kRevertMsg));
	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fTabs)
		.AddGroup(B_VERTICAL, B_USE_SMALL_SPACING)
			.SetInsets(B_USE_WINDOW_SPACING)
			.Add(note)
			.AddGroup(B_HORIZONTAL)
				.Add(fRevert)
				.AddGlue()
				.Add(fApply)
				.Add(ok)
			.End()
		.End();
	ok->MakeDefault(true);
	Build();
	// shortcut: opens at xine-ui's size; remember the frame in the settings when asked for
	ResizeTo(629, 529);
}

void SetupWindow::SetDirty(bool dirty)
{
	fApply->SetEnabled(dirty);
	fRevert->SetEnabled(dirty);
}

void SetupWindow::Build()
{
	int selected = fTabs->Selection();
	while (fTabs->CountTabs() > 0)
		delete fTabs->RemoveTab(0);
	fControls.clear();

	xine_cfg_entry_t level;
	const int exp = xine_config_lookup_entry(fXine, "gui.experience_level", &level) ? level.num_value * 10 : 0;

	// copy the entries first: xine's iterator shares one cursor with every lookup in the engine and
	// starts over when it runs off the end, so stop when the first key comes round again
	struct Item {
		std::string key, description, str;
		int type, num, min, max;
		std::vector<std::string> values;
		bool restart;
	};
	std::vector<Item> items;
	std::set<std::string> seen;  // another thread's lookup may move the cursor back
	xine_cfg_entry_t e;
	for (int ok = xine_config_get_first_entry(fXine, &e); ok && items.size() < 10000;
		ok = xine_config_get_next_entry(fXine, &e)) {
		if (!items.empty() && items[0].key == e.key)
			break;
		if (!seen.insert(e.key).second)
			continue;
		Item it{e.key, e.description ? e.description : "", e.str_value ? e.str_value : "", e.type, e.num_value,
			e.range_min, e.range_max, {}, e.callback_data == NULL};
		for (int i = 0; e.type == XINE_CONFIG_TYPE_ENUM && e.enum_values && e.enum_values[i]; i++)
			it.values.push_back(e.enum_values[i]);
		if (e.exp_level <= exp && e.description && e.type != XINE_CONFIG_TYPE_UNKNOWN)
			items.push_back(it);
		else if (items.empty())
			items.push_back(Item{e.key, "", "", XINE_CONFIG_TYPE_UNKNOWN, 0, 0, 0, {}, false});  // marks the start
	}

	// sections in order of first appearance ("audio.output.x" -> "audio")
	std::vector<std::string> sections;
	std::vector<BGroupView*> pages;
	for (const Item& it : items) {
		if (it.type == XINE_CONFIG_TYPE_UNKNOWN)
			continue;
		std::string key = it.key, section = key.substr(0, key.find('.'));
		size_t s = 0;
		while (s < sections.size() && sections[s] != section)
			s++;
		if (s == sections.size()) {
			sections.push_back(section);
			BGroupView* page = new BGroupView(B_VERTICAL, B_USE_SMALL_SPACING);
			page->GroupLayout()->SetInsets(B_USE_WINDOW_SPACING);
			pages.push_back(page);
		}
		BView* control;
		BMessage* changed = new BMessage(it.key == "gui.experience_level" ? kLevel : kChanged);
		bool restart = it.restart;
		switch (it.type) {
			case XINE_CONFIG_TYPE_BOOL: {
				BCheckBox* c = new BCheckBox(NULL, restart ? "Enabled (*)" : "Enabled", changed);
				c->SetValue(it.num ? B_CONTROL_ON : B_CONTROL_OFF);
				control = c;
				break;
			}
			case XINE_CONFIG_TYPE_ENUM: {
				BPopUpMenu* m = new BPopUpMenu("");
				for (size_t i = 0; i < it.values.size(); i++) {
					BMenuItem* item = new BMenuItem(it.values[i].c_str(), new BMessage(*changed));
					item->SetMarked((int)i == it.num);
					m->AddItem(item);
				}
				delete changed;
				control = new BMenuField(NULL, restart ? "(*)" : NULL, m);
				break;
			}
			case XINE_CONFIG_TYPE_RANGE: {
				BSlider* sl = new BSlider(NULL, restart ? "(*)" : NULL, changed, it.min, it.max,
					B_HORIZONTAL);
				sl->SetValue(it.num);
				sl->SetLimitLabels(std::to_string(it.min).c_str(), std::to_string(it.max).c_str());
				sl->SetExplicitMinSize(BSize(200, B_SIZE_UNSET));
				control = sl;
				break;
			}
			default: {  // string, number
				std::string v = it.type == XINE_CONFIG_TYPE_STRING ? it.str : std::to_string(it.num);
				BTextControl* t = new BTextControl(NULL, restart ? "(*)" : NULL, v.c_str(), NULL);
				t->SetModificationMessage(changed);
				t->SetExplicitMinSize(BSize(it.type == XINE_CONFIG_TYPE_NUM ? 80 : 260, B_SIZE_UNSET));
				control = t;
				break;
			}
		}
		fControls.push_back({it.key, it.type, control});
		pages[s]->AddChild(Entry(it.description.c_str(), control, it.key.c_str() + section.size() + 1));
	}
	for (size_t s = 0; s < sections.size(); s++) {
		pages[s]->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		BScrollView* scroll = new BScrollView(NULL, pages[s], 0, false, true, B_NO_BORDER);
		scroll->SetExplicitMinSize(BSize(B_SIZE_UNSET, 100));
		scroll->SetExplicitPreferredSize(BSize(B_SIZE_UNSET, 100));
		// "gui" -> "GUI", "audio" -> "Audio"
		std::string name = sections[s] == "gui" ? "GUI" : sections[s];
		name[0] = toupper((unsigned char)name[0]);
		scroll->SetName(name.c_str());
		fTabs->AddTab(scroll);
	}
	if (selected >= 0 && selected < fTabs->CountTabs())
		fTabs->Select(selected);
	fTabs->Invalidate();  // the tab strip doesn't redraw itself after tabs change
	SetDirty(false);
}

void SetupWindow::Apply()
{
	for (const Control& c : fControls) {
		xine_cfg_entry_t e;
		if (!xine_config_lookup_entry(fXine, c.key.c_str(), &e))
			continue;
		std::string str;
		switch (c.type) {
			case XINE_CONFIG_TYPE_BOOL: e.num_value = ((BCheckBox*)c.view)->Value() == B_CONTROL_ON; break;
			case XINE_CONFIG_TYPE_ENUM: {
				BMenu* m = ((BMenuField*)c.view)->Menu();
				e.num_value = m->IndexOf(m->FindMarked());
				break;
			}
			case XINE_CONFIG_TYPE_RANGE: e.num_value = ((BSlider*)c.view)->Value(); break;
			case XINE_CONFIG_TYPE_NUM: e.num_value = atoi(((BTextControl*)c.view)->Text()); break;
			case XINE_CONFIG_TYPE_STRING:
				str = ((BTextControl*)c.view)->Text();
				e.str_value = (char*)str.c_str();
				break;
		}
		xine_config_update_entry(fXine, &e);
	}
	xine_config_save(fXine, fConfigFile.c_str());
	SetDirty(false);
}

void SetupWindow::MessageReceived(BMessage* m)
{
	switch (m->what) {
		case kChanged: SetDirty(true); return;
		case kLevel:  // more or fewer settings at once, as xine-ui
			Apply();
			Build();
			return;
		case kApplyMsg: Apply(); return;
		case kRevertMsg: Build(); return;
		case kOK:
			Apply();
			Hide();
			return;
	}
	BWindow::MessageReceived(m);
}

bool SetupWindow::QuitRequested()
{
	if (gAppQuitting)
		return true;
	Hide();
	return false;
}
