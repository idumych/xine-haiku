// VideoWindow.h: the video output window.
#pragma once

#include <Window.h>

class Player;

class VideoView : public BView {
public:
	VideoView(BRect frame);
	void SetPlayer(Player* p) { fPlayer = p; }
	void AttachedToWindow() override;
	void Draw(BRect update) override;
	void FrameResized(float w, float h) override;
	void MouseDown(BPoint where) override;
	void KeyDown(const char* bytes, int32 count) override;

	// xine's video thread asks for the area to draw into (haiku_visual_t)
	static void FrameOutput(void* user, int video_width, int video_height, double video_pixel_aspect,
		int* dest_x, int* dest_y, int* dest_width, int* dest_height,
		double* dest_pixel_aspect, int* win_x, int* win_y);

private:
	Player* fPlayer = nullptr;
	int32 fWidth, fHeight;  // read by xine's video thread: atomic_get/atomic_set
};

class VideoWindow : public BWindow {
public:
	VideoWindow(BRect frame);
	VideoView* View() const { return fView; }
	void SetFullScreen(bool on);
	bool FullScreen() const { return fFullScreen; }
	bool QuitRequested() override;

private:
	VideoView* fView;
	bool fFullScreen = false;
	BRect fSavedFrame;
};
