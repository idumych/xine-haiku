// VideoWindow.cpp
#include "VideoWindow.h"

#include <Application.h>
#include <Screen.h>

#include "Commands.h"
#include "Keys.h"
#include "Player.h"

VideoView::VideoView(BRect frame)
	:
	BView(frame, "video", B_FOLLOW_ALL, B_WILL_DRAW | B_FRAME_EVENTS),
	fWidth(frame.IntegerWidth() + 1),
	fHeight(frame.IntegerHeight() + 1)
{
	SetViewColor(B_TRANSPARENT_COLOR);  // the driver paints every pixel
}

void VideoView::AttachedToWindow()
{
	MakeFocus();
}

void VideoView::Draw(BRect)
{
	// an audio-only stream must not keep showing the previous video's last frame
	if (fPlayer && fPlayer->Status() == XINE_STATUS_PLAY && fPlayer->HasVideo())
		fPlayer->Expose();
	else {
		SetHighColor(0, 0, 0);
		FillRect(Bounds());
	}
}

void VideoView::FrameResized(float w, float h)
{
	atomic_set(&fWidth, (int32)w + 1);
	atomic_set(&fHeight, (int32)h + 1);
	Invalidate();
}

void VideoView::FrameOutput(void* user, int, int, double, int* dest_x, int* dest_y,
	int* dest_width, int* dest_height, double* dest_pixel_aspect, int* win_x, int* win_y)
{
	VideoView* v = (VideoView*)user;
	*dest_x = *dest_y = 0;
	*win_x = *win_y = 0;
	*dest_width = atomic_get(&v->fWidth);
	*dest_height = atomic_get(&v->fHeight);
	*dest_pixel_aspect = 1.0;
}

void VideoView::MouseDown(BPoint where)
{
	int32 buttons = 0;
	Window()->CurrentMessage()->FindInt32("buttons", &buttons);
	// xine-ui: a click in the video window shows or hides the panel
	if (buttons & B_SECONDARY_MOUSE_BUTTON)
		ShowPlayerMenu(ConvertToScreen(where));
	else if (buttons & B_PRIMARY_MOUSE_BUTTON)
		be_app->PostMessage(kCmdTogglePanel);
}

void VideoView::KeyDown(const char* bytes, int32 count)
{
	if (bytes[0] == B_ESCAPE && ((VideoWindow*)Window())->FullScreen()) {
		be_app->PostMessage(kCmdFullScreen);
		return;
	}
	if (!HandlePlayerKey(Window()->CurrentMessage()))
		BView::KeyDown(bytes, count);
}

VideoWindow::VideoWindow(BRect frame)
	:
	BWindow(frame, "xine", B_TITLED_WINDOW, B_ASYNCHRONOUS_CONTROLS)
{
	fView = new VideoView(Bounds());
	AddChild(fView);
	AddPlayerShortcuts(this);
}

void VideoWindow::SetFullScreen(bool on)
{
	if (on == fFullScreen)
		return;
	fFullScreen = on;
	if (on) {
		fSavedFrame = Frame();
		SetLook(B_NO_BORDER_WINDOW_LOOK);
		BRect s = BScreen(this).Frame();
		MoveTo(s.LeftTop());
		ResizeTo(s.Width(), s.Height());
	} else {
		SetLook(B_TITLED_WINDOW_LOOK);
		MoveTo(fSavedFrame.LeftTop());
		ResizeTo(fSavedFrame.Width(), fSavedFrame.Height());
	}
}

bool VideoWindow::QuitRequested()
{
	if (gAppQuitting)
		return true;
	be_app->PostMessage(B_QUIT_REQUESTED);  // closing a xine window quits xine
	return false;
}
