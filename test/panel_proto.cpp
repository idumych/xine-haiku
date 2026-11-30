// panel_proto.cpp: renders the main panel of a xine-ui skin natively, saves it as
// PNG (exact pixels, for comparison with the original) and shows it in a window.
//   panel_proto SKINDIR OUT.png [volume 0..1]
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <Application.h>
#include <BitmapStream.h>
#include <File.h>
#include <Screen.h>
#include <TranslatorRoster.h>
#include <Window.h>

#include "../src/SkinPainter.h"

static const char* kMainPanel[] = {
	"BackGround", "Close", "Eject", "Nav", "Exit", "Setup", "FullScreen", "TitleLabel",
	"TimeLabel", "AudioNext", "AudioPrev", "AudioLabel", "SpuNext", "SpuPrev", "SpuLabel",
	"PlayFast", "PlaySlow", "Next", "Pause", "Play", "Stop", "Prev", "Mute", "SliderVol",
	"Snapshot", "AutoPlayGUI", "PlBtn", "CtlBtn", "AudioCtlBtn", "MrlBtn", "SliderPlay", NULL};

static void Render(const Skin& skin, SkinPainter& p, BView* v, float volume)
{
	static const std::vector<std::string> sources = {"BD", "BLURAY", "CD", "DVB", "DVD", "VCDO", "V4L2", "XVDR"};
	for (int i = 0; kMainPanel[i]; i++) {
		const SkinElement* e = skin.Find(kMainPanel[i]);
		if (!e)
			continue;
		std::string n = e->name;
		if (n == "BackGround")
			p.Background(v, *e);
		else if (n == "TitleLabel")
			p.Label(v, *e, "sample.mp4");
		else if (n == "TimeLabel")
			p.Label(v, *e, "00:00:02.080");
		else if (n == "AudioLabel" || n == "SpuLabel")
			p.Label(v, *e, "auto");
		else if (n == "SliderVol")
			p.Slider(v, *e, (int)(volume * 100), 0, 100);
		else if (n == "SliderPlay")
			p.Slider(v, *e, 4600, 0, 65535);  // xine position units; 4600 of 65535 is about 2.1 s of 30 s
		else if (n == "Pause")
			p.Button(v, *e, 2);  // paused: toggle shown pressed
		else if (n == "AutoPlayGUI")
			p.ButtonList(v, *e, sources, {});
		else
			p.Button(v, *e);
	}
	v->Sync();
}

static bool SavePNG(BBitmap* b, const char* path)
{
	BBitmapStream stream(b);
	BFile out(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status_t st = BTranslatorRoster::Default()->Translate(&stream, NULL, NULL, &out, B_PNG_FORMAT);
	BBitmap* back;
	stream.DetachBitmap(&back);
	return st == B_OK;
}

class PanelView : public BView {
public:
	PanelView(BBitmap* b) : BView(b->Bounds(), "panel", B_FOLLOW_ALL, B_WILL_DRAW), fBitmap(b) {}
	void Draw(BRect) override
	{
		// Haiku windows are rectangular: transparent skin pixels show the desktop colour
		SetHighColor(BScreen().DesktopColor());
		FillRect(Bounds());
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		DrawBitmap(fBitmap);
	}
private:
	BBitmap* fBitmap;
};

int main(int argc, char** argv)
{
	if (argc < 3) {
		fprintf(stderr, "usage: panel_proto SKINDIR OUT.png [volume]\n");
		return 2;
	}
	BApplication app("application/x-vnd.xine-panel-proto");
	Skin skin;
	if (!skin.Load(argv[1])) {
		fprintf(stderr, "can't read %s/skinconfig\n", argv[1]);
		return 1;
	}
	SkinPainter painter(skin, getenv("FONT_DIR") ? getenv("FONT_DIR") : "data/fonts");
	BBitmap* bg = painter.Image(skin.Find("BackGround")->Pix("pixmap").file);
	if (!bg)
		return 1;

	BBitmap* canvas = new BBitmap(bg->Bounds(), B_RGBA32, true);
	memset(canvas->Bits(), 0, canvas->BitsLength());  // fully transparent
	BView* v = new BView(canvas->Bounds(), "canvas", B_FOLLOW_NONE, 0);
	canvas->AddChild(v);
	canvas->Lock();
	Render(skin, painter, v, argc > 3 ? atof(argv[3]) : 0.0f);
	canvas->Unlock();
	canvas->RemoveChild(v);
	delete v;
	if (!SavePNG(canvas, argv[2]))
		fprintf(stderr, "can't write %s\n", argv[2]);

	BWindow* w = new BWindow(canvas->Bounds().OffsetToCopy(200, 100), "xine panel",
		B_NO_BORDER_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL, B_QUIT_ON_WINDOW_CLOSE);
	w->AddChild(new PanelView(canvas));
	w->Show();
	app.Run();
	return 0;
}
