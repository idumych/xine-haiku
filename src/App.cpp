// App.cpp: the xine application: one player, the panel and the video window.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include <Alert.h>
#if __has_include(<AboutWindow.h>)
#	include <AboutWindow.h>
#else
#	include <private/interface/AboutWindow.h>  // R1/beta6 ships it only as a private header
#endif
#include <BitmapStream.h>
#include <File.h>
#include <TranslatorRoster.h>
#include <sys/stat.h>
#include <Application.h>
#include <Entry.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <MessageRunner.h>
#include <Path.h>
#include <Roster.h>

#include "Commands.h"
#include "ControlWindows.h"
#include "MrlWindow.h"
#include "SetupWindow.h"
#include "EventSender.h"
#include "PanelWindow.h"
#include "Player.h"
#include "PlaylistWindow.h"
#include "playlist.h"
#include "VideoWindow.h"
#include "geometry.h"
#include "runtime.h"

static const char* kSignature = "application/x-vnd.xine-player";
bool gAppQuitting = false;

class App : public BApplication {
public:
	App();
	~App() override;
	void ReadyToRun() override;
	void ArgvReceived(int32 argc, char** argv) override;
	void RefsReceived(BMessage* message) override;
	void MessageReceived(BMessage* message) override;
	bool QuitRequested() override;
	void AboutRequested() override;

private:
	bool PlayEntry(int index, int step = 1);  // a failing entry is skipped in step's direction
	void AddAndPlay(const std::vector<std::string>& mrls);  // plays the first one added
	void SendPlaylist();
	void ShowFilePanel(BFilePanel*& panel, file_panel_mode mode, uint32 what, bool multiple);
	void UpdatePanel();
	void ClearVideo();
	void Snapshot();
	static void Toggle(BWindow* w);
	std::string AppDir() const;

	Skin fSkin;
	SkinPainter* fPainter = nullptr;
	Player fPlayer;
	PanelWindow* fPanel = nullptr;
	VideoWindow* fVideo = nullptr;
	PlaylistWindow* fPlWin = nullptr;
	VideoControlWindow* fVCtl = nullptr;   // made on first use, as xine-ui
	AudioControlWindow* fACtl = nullptr;
	MrlWindow* fMrlWin = nullptr;
	SetupWindow* fSetup = nullptr;
	EventSender* fEvents = nullptr;
	Playlist fPlaylist;
	BFilePanel* fOpenPanel = nullptr;
	BFilePanel* fLoadPanel = nullptr;
	BFilePanel* fSavePanel = nullptr;
	BMessageRunner* fTicker = nullptr;
	std::vector<std::string> fPending;
	bool fRemaining = false;
	int32 fStarted = 0;          // counts PlayEntry calls
};

App::App()
	:
	BApplication(kSignature)
{
}

App::~App()
{
	delete fTicker;
	delete fOpenPanel;
	delete fLoadPanel;
	delete fSavePanel;
	delete fPainter;
}

std::string App::AppDir() const
{
	app_info info;
	be_app->GetAppInfo(&info);
	BPath p(&info.ref);
	p.GetParent(&p);
	return p.Path();
}

void App::ReadyToRun()
{
	std::string dir = AppDir();
	const char* env = getenv("XINE_SKIN_DIR");
	std::string skinDir = env ? env : dir + "/data/skins/xinetic";
	if (!fSkin.Load(skinDir)) {
		(new BAlert("xine", ("Can't read the skin in " + skinDir + ".").c_str(), "Quit",
			NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT))->Go();
		Quit();
		return;
	}
	fPainter = new SkinPainter(fSkin, dir + "/data/fonts");

	// xine-ui's default places: video window top left, panel over it
	fVideo = new VideoWindow(BRect(1, 22, 640, 381));
	if (!fPlayer.Init(fVideo->View(), fVideo->View(), VideoView::FrameOutput, this)) {
		(new BAlert("xine", "xine-lib could not be started.", "Quit", NULL, NULL,
			B_WIDTH_AS_USUAL, B_STOP_ALERT))->Go();
		Quit();
		return;
	}
	fVideo->View()->SetPlayer(&fPlayer);
	fVideo->Show();
	std::vector<std::string> sources = fPlayer.AutoplayIds();
	fPanel = new PanelWindow(fSkin, *fPainter, sources, BPoint(200, 100));
	fPanel->Show();
	// xine-ui's default place; shown from the panel
	fPlWin = new PlaylistWindow(fSkin, *fPainter, sources, BPoint(200, 200));
	fPlWin->Hide();
	fPlWin->Show();

	fTicker = new BMessageRunner(this, new BMessage(kMsgTick), 500000);
	AddAndPlay(fPending);
	fPending.clear();
	UpdatePanel();
}

void App::ArgvReceived(int32 argc, char** argv)
{
	BMessage* m = CurrentMessage();
	const char* cwd = NULL;
	if (m)
		m->FindString("cwd", &cwd);
	std::vector<std::string> mrls;
	for (int32 i = 1; i < argc; i++) {
		std::string a = argv[i];
		if (a.find("://") == std::string::npos && a[0] != '/' && cwd)
			a = std::string(cwd) + "/" + a;
		mrls.push_back(a);
	}
	if (fPanel)
		AddAndPlay(mrls);
	else
		fPending.insert(fPending.end(), mrls.begin(), mrls.end());  // before ReadyToRun
}

void App::RefsReceived(BMessage* m)
{
	std::vector<std::string> mrls;
	entry_ref ref;
	for (int32 i = 0; m->FindRef("refs", i, &ref) == B_OK; i++)
		mrls.push_back(BPath(&ref).Path());
	if (fPanel)
		AddAndPlay(mrls);
	else
		fPending.insert(fPending.end(), mrls.begin(), mrls.end());
}

bool App::PlayEntry(int index, int step)
{
	for (; index >= 0 && index < (int)fPlaylist.mrls.size(); index += step) {
		fPlaylist.current = index;
		fStarted++;
		SendPlaylist();
		const char* mrl = fPlaylist.mrls[index].c_str();
		if (!fPlayer.Open(mrl))
			continue;
		fVideo->Lock();
		fVideo->SetTitle((std::string("xine: ") + mrl).c_str());
		fVideo->View()->Invalidate();  // black until the new stream's first frame, or for good without video
		fVideo->Unlock();
		fPlayer.Play();
		UpdatePanel();
		return true;
	}
	return false;
}

void App::AddAndPlay(const std::vector<std::string>& mrls)
{
	if (mrls.empty())
		return;
	int first = fPlaylist.mrls.size();
	for (const auto& mrl : mrls)
		fPlaylist.Add(mrl);
	PlayEntry(first);
}

void App::SendPlaylist()
{
	if (!fPlWin)
		return;
	BMessage m(kMsgPlaylistUpdate);
	for (const auto& mrl : fPlaylist.mrls)
		m.AddString("mrl", mrl.c_str());
	m.AddInt32("current", fPlaylist.current);
	fPlWin->PostMessage(&m);
}

void App::ShowFilePanel(BFilePanel*& panel, file_panel_mode mode, uint32 what, bool multiple)
{
	if (!panel)
		panel = new BFilePanel(mode, NULL, NULL, B_FILE_NODE, multiple, new BMessage(what));
	panel->Show();
}

void App::Toggle(BWindow* w)
{
	w->Lock();
	if (w->IsHidden())
		w->Show();
	else
		w->Hide();
	w->Unlock();
}

void App::Snapshot()
{
	// snapshot.c: the frame on screen, unscaled, as <home>/<file name>-<n>.png
	xine_grab_video_frame_t* g = xine_new_grab_video_frame(fPlayer.Stream());
	if (!g)
		return;
	if (g->grab(g) != 0 || !g->width || !g->height) {
		fprintf(stderr, "xine: no frame to take a snapshot of\n");
		g->dispose(g);
		return;
	}
	BBitmap bitmap(BRect(0, 0, g->width - 1, g->height - 1), B_RGB32);
	for (int y = 0; y < g->height; y++) {
		const uint8* src = g->img + y * g->width * 3;
		uint8* dst = (uint8*)bitmap.Bits() + y * bitmap.BytesPerRow();
		for (int x = 0; x < g->width; x++, src += 3, dst += 4) {
			dst[0] = src[2];
			dst[1] = src[1];
			dst[2] = src[0];
			dst[3] = 255;
		}
	}
	g->dispose(g);

	BPath home;
	find_directory(B_USER_DIRECTORY, &home);
	std::string base = fPlaylist.Current();
	base = base.substr(base.find_last_of('/') + 1);
	base = base.substr(0, base.find_last_of('.'));
	if (base.empty())
		base = "xine";
	std::string name;
	struct stat st;
	for (int i = 1;; i++) {
		name = std::string(home.Path()) + "/" + base + "-" + std::to_string(i) + ".png";
		if (stat(name.c_str(), &st) != 0)
			break;
	}
	BBitmapStream stream(&bitmap);
	BFile out(name.c_str(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status_t err = BTranslatorRoster::Default()->Translate(&stream, NULL, NULL, &out, B_PNG_FORMAT);
	BBitmap* detached;
	stream.DetachBitmap(&detached);
	if (err != B_OK)
		BEntry(name.c_str()).Remove();  // no empty file left behind
	// shortcut: reported on stderr; xine-ui shows "File written" on screen
	fprintf(stderr, err == B_OK ? "xine: snapshot written to %s\n" : "xine: can't write %s\n", name.c_str());
}

void App::ClearVideo()
{
	// repaint black once stopped; the view belongs to the video window's thread
	if (fVideo->Lock()) {
		fVideo->View()->Invalidate();
		fVideo->Unlock();
	}
}

void App::UpdatePanel()
{
	if (!fPanel)
		return;
	BMessage m(kMsgPanelUpdate);
	int pos = 0, msecs = 0, length = 0;
	fPlayer.PosLength(&pos, &msecs, &length);
	bool playing = fPlayer.Status() == XINE_STATUS_PLAY;
	std::string title = fPlayer.Mrl();
	size_t slash = title.find_last_of('/');
	if (slash != std::string::npos)
		title = title.substr(slash + 1);
	m.AddString("title", title.c_str());
	m.AddString("time", playing ? FormatRuntime(pos, msecs, length, fPlayer.Speed(), fRemaining).c_str()
		: "00:00:00");
	m.AddString("audio", fPlayer.AudioLabel().c_str());
	m.AddString("spu", fPlayer.SpuLabel().c_str());
	m.AddInt32("pos", playing ? pos : 0);
	m.AddInt32("volume", fPlayer.Volume());
	m.AddBool("paused", fPlayer.Paused());
	m.AddBool("muted", fPlayer.Muted());
	fPanel->PostMessage(&m);
}

void App::MessageReceived(BMessage* m)
{
	int32 v;
	switch (m->what) {
		case kMsgTick: UpdatePanel(); return;
		case kCmdPlay:
			if (fPlayer.Status() != XINE_STATUS_PLAY)
				PlayEntry(fPlaylist.current >= 0 ? fPlaylist.current : 0);
			else
				fPlayer.Play();
			break;
		case kCmdPause: fPlayer.TogglePause(); break;
		case kCmdStop: fPlayer.Stop(); ClearVideo(); break;
		case kCmdFaster: fPlayer.Faster(); break;
		case kCmdSlower: fPlayer.Slower(); break;
		case kCmdMute: fPlayer.ToggleMute(); break;
		case kCmdVolume: if (m->FindInt32("value", &v) == B_OK) fPlayer.SetVolume(v); break;
		case kCmdSeek: if (m->FindInt32("value", &v) == B_OK) fPlayer.Seek(v); break;
		case kCmdSeekRelative: fPlayer.SeekRelative(m->GetInt32("value", 0)); break;
		case kCmdVolumeStep: {
			// shortcut: steps of 5; xine-ui uses the mixer's step
			int vol = fPlayer.Volume() + 5 * m->GetInt32("value", 0);
			fPlayer.SetVolume(vol < 0 ? 0 : vol > 100 ? 100 : vol);
			break;
		}
		case kCmdAudioNext: fPlayer.ChangeAudio(1); break;
		case kCmdAudioPrev: fPlayer.ChangeAudio(-1); break;
		case kCmdSpuNext: fPlayer.ChangeSpu(1); break;
		case kCmdSpuPrev: fPlayer.ChangeSpu(-1); break;
		case kCmdToggleRuntime: fRemaining = !fRemaining; break;
		case kCmdQuit: PostMessage(B_QUIT_REQUESTED); return;
		case kCmdFullScreen:
			fVideo->Lock();
			fVideo->SetFullScreen(!fVideo->FullScreen());
			fVideo->Unlock();
			return;
		case kCmdHidePanel:
		case kCmdTogglePanel:
			fPanel->Lock();
			if (m->what == kCmdHidePanel || !fPanel->IsHidden())
				fPanel->Hide();
			else
				fPanel->Show();
			fPanel->Unlock();
			return;
		case kCmdOpen: ShowFilePanel(fOpenPanel, B_OPEN_PANEL, B_REFS_RECEIVED, true); return;
		case kCmdNext: PlayEntry(fPlaylist.current + 1); break;
		case kCmdPrev: PlayEntry(fPlaylist.current - 1, -1); break;
		case kCmdAutoPlay: {
			// xine-ui: the source's discs/channels become the playlist
			std::vector<std::string> mrls = fPlayer.AutoplayMrls(m->GetString("label", ""));
			if (mrls.empty()) {
				fprintf(stderr, "xine: nothing found by %s\n", m->GetString("label", ""));
				return;
			}
			fPlayer.Stop();
			fPlaylist.Clear();
			AddAndPlay(mrls);
			return;
		}
		case kCmdPlaylist: Toggle(fPlWin); return;
		case kCmdControl:
			if (!fVCtl)
				fVCtl = new VideoControlWindow(fSkin, *fPainter, &fPlayer, BPoint(200, 100));
			Toggle(fVCtl);
			return;
		case kCmdAudioControl:
			if (!fACtl)
				fACtl = new AudioControlWindow(fSkin, *fPainter, &fPlayer, BPoint(200, 100));
			Toggle(fACtl);
			return;
		case kCmdPlPlay: PlayEntry(m->GetInt32("index", -1)); break;
		case kCmdPlDelete: fPlaylist.Remove(m->GetInt32("index", -1)); SendPlaylist(); return;
		case kCmdPlDeleteAll: fPlayer.Stop(); fPlaylist.Clear(); SendPlaylist(); break;
		case kCmdPlMove:
			fPlaylist.Move(m->GetInt32("index", -1), m->GetInt32("delta", 0));
			SendPlaylist();
			return;
		case kCmdPlAddMrl:
			if (m->GetString("text", "")[0]) {
				fPlaylist.Add(m->GetString("text", ""));
				SendPlaylist();
			}
			return;
		case kCmdPlAdd:  // playlist.c: Add opens the MRL browser
		case kCmdMrlBrowser:
			if (!fMrlWin)
				fMrlWin = new MrlWindow(fSkin, *fPainter, &fPlayer, BPoint(200, 100));
			if (m->what == kCmdPlAdd) {
				fMrlWin->Lock();
				if (fMrlWin->IsHidden())
					fMrlWin->Show();
				fMrlWin->Activate();
				fMrlWin->Unlock();
			} else
				Toggle(fMrlWin);
			return;
		case kCmdEject: fPlayer.Eject(); return;
		case kCmdSnapshot: Snapshot(); return;
		case kCmdNav:
			if (!fEvents)
				fEvents = new EventSender(&fPlayer);
			fEvents->Lock();
			fEvents->UpdateMenuButtons(fPlaylist.Current());
			fEvents->Unlock();
			Toggle(fEvents);
			return;
		case kCmdSetup:
			if (!fSetup)
				fSetup = new SetupWindow(fPlayer.Xine(), fPlayer.ConfigFile());
			Toggle(fSetup);
			return;
		case kCmdPlAddMrls: {
			int first = fPlaylist.mrls.size();
			const char* mrl;
			for (int32 i = 0; m->FindString("mrl", i, &mrl) == B_OK; i++)
				fPlaylist.Add(mrl);
			SendPlaylist();
			if (m->GetBool("play", false))
				PlayEntry(first);
			return;
		}
		case kCmdPlLoad: ShowFilePanel(fLoadPanel, B_OPEN_PANEL, kMsgPlLoadRef, false); return;
		case kCmdPlSave: ShowFilePanel(fSavePanel, B_SAVE_PANEL, kMsgPlSaveRef, false); return;
		case kMsgPlLoadRef: {
			entry_ref ref;
			if (m->FindRef("refs", &ref) != B_OK)
				return;
			std::ifstream in(BPath(&ref).Path());
			std::stringstream text;
			text << in.rdbuf();
			fPlayer.Stop();
			fPlaylist = Playlist::ParseM3U(text.str());
			SendPlaylist();
			break;
		}
		case kMsgPlSaveRef: {
			entry_ref dir;
			const char* name;
			if (m->FindRef("directory", &dir) != B_OK || m->FindString("name", &name) != B_OK)
				return;
			BPath path(&dir);
			path.Append(name);
			std::ofstream out(path.Path());
			out << fPlaylist.ToM3U();
			if (!out)
				(new BAlert("xine", ("Can't save the playlist as " + std::string(path.Path()) + ".").c_str(),
					"OK", NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT))->Go(NULL);
			return;
		}
		case kMsgPlaybackFinished: {
			// xine reports the end when the last audio is queued, not heard: opening the next
			// entry now would cut the ~200 ms still in the audio ring
			BMessage* later = new BMessage(kMsgStopAfterEnd);
			later->AddInt32("started", fStarted);
			BMessageRunner::StartSending(this, later, 500000, 1);
			return;
		}
		case kMsgStopAfterEnd:
			// xine has already set the stream to stopped; go on unless something else was started since
			if (m->GetInt32("started", -1) == fStarted && !PlayEntry(fPlaylist.current + 1))
				ClearVideo();  // the end of the playlist
			break;
		case kMsgFormatChange: {
			int32 w, h;
			if (m->FindInt32("width", &w) == B_OK && m->FindInt32("height", &h) == B_OK
				&& w > 0 && h > 0) {
				// xine-ui sizes the window to the picture as shown, e.g. 1024x576 for a 16:9 DVD
				int dw = DisplayWidth(w, h, m->GetInt32("aspect", 0));
				fVideo->Lock();
				if (!fVideo->FullScreen())
					fVideo->ResizeTo(dw - 1, h - 1);
				fVideo->Unlock();
			}
			return;
		}
		default:
			BApplication::MessageReceived(m);
			return;
	}
	UpdatePanel();
}

void App::AboutRequested()
{
	BAboutWindow* about = new BAboutWindow("xine", kSignature);
	about->SetVersion("0.1.0");
	about->AddDescription("A media player built on xine-lib, with the look of xine-ui and its xinetic skin.");
	// not AddCopyright(): it adds "All Rights Reserved", which the GPL contradicts
	const char* copyright[] = {"\xC2\xA9 2026 Ian",
		"\xC2\xA9 2000-2022 the xine project (xine-lib, xine-ui and the xinetic skin)", NULL};
	about->AddText("Copyright", copyright);
	about->AddExtraInfo("GNU General Public License, version 2 or later.");
	about->Show();
}

bool App::QuitRequested()
{
	// stop the engine before the windows go, so the video thread lets go of them
	// shut xine down before the windows go: its video thread calls into the video view
	// even when stopped. Every window agrees to close once gAppQuitting is set
	gAppQuitting = true;
	fPlayer.Stop();
	fPlayer.SaveConfig();
	fPlayer.Close();
	return BApplication::QuitRequested();
}

int main()
{
	App app;
	app.Run();
	return 0;
}
