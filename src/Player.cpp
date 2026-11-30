// Player.cpp: thin wrapper around the xine-lib API.
#include "Player.h"

#include <cstdio>

#include <Directory.h>
#include <FindDirectory.h>
#include <Looper.h>
#include <Path.h>
#include <Message.h>

#include "Commands.h"

Player::Player()
{
}

Player::~Player()
{
	Close();
}

void Player::Close()
{
	if (fStream) {
		xine_close(fStream);
		xine_event_dispose_queue(fQueue);
		xine_dispose(fStream);
	}
	if (fAudio)
		xine_close_audio_driver(fXine, fAudio);
	if (fVideo)
		xine_close_video_driver(fXine, fVideo);
	if (fXine)
		xine_exit(fXine);
	fStream = nullptr;
	fAudio = nullptr;
	fVideo = nullptr;
	fXine = nullptr;
}

bool Player::Init(BView* video, void* userData,
	void (*frameOutput)(void*, int, int, double, int*, int*, int*, int*, double*, int*, int*),
	BLooper* target)
{
	fTarget = target;
	fXine = xine_new();
	if (!fXine)
		return false;
	BPath settings;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &settings) == B_OK) {
		settings.Append("xine");
		create_directory(settings.Path(), 0755);
		settings.Append("config");
		fConfigFile = settings.Path();
		xine_config_load(fXine, fConfigFile.c_str());
	}
	xine_init(fXine);
	// event.c: xine-ui's own setting that decides how much the setup window shows
	static const char* const kLevels[] = {"Beginner", "Advanced", "Expert", "Master of the known universe", NULL};
	xine_config_register_enum(fXine, "gui.experience_level", 0, (char**)kLevels,
		"Configuration experience level",
		"Level of user's experience, this will show more or less configuration options.",
		0, [](void*, xine_cfg_entry_t*) {}, this);  // read when the setup window is built: no restart

	fVisual.view = video;
	fVisual.user_data = userData;
	fVisual.frame_output_cb = frameOutput;
	fVideo = xine_open_video_driver(fXine, "haiku", XINE_VISUAL_TYPE_HAIKU, &fVisual);
	fAudio = xine_open_audio_driver(fXine, "haiku", NULL);
	if (!fAudio)
		fAudio = xine_open_audio_driver(fXine, "none", NULL);
	if (!fVideo || !fAudio) {
		fprintf(stderr, "xine: can't open the %s driver\n", fVideo ? "audio" : "video");
		return false;
	}
	fStream = xine_stream_new(fXine, fAudio, fVideo);
	fQueue = xine_event_new_queue(fStream);
	xine_event_create_listener_thread(fQueue, Event, this);
	return fStream != NULL;
}

void Player::Event(void* user, const xine_event_t* event)
{
	Player* p = (Player*)user;
	switch (event->type) {
		case XINE_EVENT_UI_PLAYBACK_FINISHED:
			p->fTarget->PostMessage(kMsgPlaybackFinished);
			break;
		case XINE_EVENT_FRAME_FORMAT_CHANGE: {
			const xine_format_change_data_t* d = (const xine_format_change_data_t*)event->data;
			BMessage m(kMsgFormatChange);
			m.AddInt32("width", d->width);
			m.AddInt32("height", d->height);
			m.AddInt32("aspect", d->aspect);
			p->fTarget->PostMessage(&m);
			break;
		}
	}
}

bool Player::Open(const char* mrl)
{
	xine_close(fStream);
	fMrl = mrl;
	if (!xine_open(fStream, mrl)) {
		fprintf(stderr, "xine: can't open %s (error %d)\n", mrl, xine_get_error(fStream));
		return false;
	}
	return true;
}

void Player::Play()
{
	if (Paused())
		xine_set_param(fStream, XINE_PARAM_SPEED, XINE_SPEED_NORMAL);
	else if (Status() != XINE_STATUS_PLAY)
		xine_play(fStream, 0, 0);
}

void Player::TogglePause()
{
	if (Status() != XINE_STATUS_PLAY)
		return;
	xine_set_param(fStream, XINE_PARAM_SPEED, Paused() ? XINE_SPEED_NORMAL : XINE_SPEED_PAUSE);
}

bool Player::Paused() const
{
	return Status() == XINE_STATUS_PLAY && xine_get_param(fStream, XINE_PARAM_SPEED) == XINE_SPEED_PAUSE;
}

void Player::Stop()
{
	xine_stop(fStream);
}

void Player::Seek(int pos)
{
	if (xine_get_stream_info(fStream, XINE_STREAM_INFO_SEEKABLE))
		xine_play(fStream, pos, 0);
}

void Player::SeekRelative(int seconds)
{
	int pos, msecs, length;
	if (!xine_get_stream_info(fStream, XINE_STREAM_INFO_SEEKABLE) || !PosLength(&pos, &msecs, &length))
		return;
	int t = msecs + seconds * 1000;
	xine_play(fStream, 0, t < 0 ? 0 : t);
}

static const int kSpeeds[] = {XINE_SPEED_SLOW_4, XINE_SPEED_SLOW_2, XINE_SPEED_NORMAL,
	XINE_SPEED_FAST_2, XINE_SPEED_FAST_4};

static void StepSpeed(xine_stream_t* s, int dir)
{
	int cur = xine_get_param(s, XINE_PARAM_SPEED), i = 2;
	for (int k = 0; k < 5; k++)
		if (kSpeeds[k] == cur)
			i = k;
	i += dir;
	if (i >= 0 && i < 5)
		xine_set_param(s, XINE_PARAM_SPEED, kSpeeds[i]);
}

void Player::Faster() { StepSpeed(fStream, 1); }
void Player::Slower() { StepSpeed(fStream, -1); }

void Player::SetVolume(int v) { xine_set_param(fStream, XINE_PARAM_AUDIO_VOLUME, v); }
int Player::Volume() const { return xine_get_param(fStream, XINE_PARAM_AUDIO_VOLUME); }
void Player::ToggleMute() { xine_set_param(fStream, XINE_PARAM_AUDIO_MUTE, !Muted()); }
bool Player::Muted() const { return xine_get_param(fStream, XINE_PARAM_AUDIO_MUTE) == 1; }

void Player::ChangeAudio(int delta)
{
	int c = xine_get_param(fStream, XINE_PARAM_AUDIO_CHANNEL_LOGICAL) + delta;
	xine_set_param(fStream, XINE_PARAM_AUDIO_CHANNEL_LOGICAL, c < -2 ? -2 : c);
}

void Player::ChangeSpu(int delta)
{
	int c = xine_get_param(fStream, XINE_PARAM_SPU_CHANNEL) + delta;
	xine_set_param(fStream, XINE_PARAM_SPU_CHANNEL, c < -2 ? -2 : c);
}

// xine-ui shows "auto", "off", or the language
static std::string ChannelLabel(xine_stream_t* s, int param, bool spu)
{
	int c = xine_get_param(s, param);
	if (c == -2)
		return "off";
	char lang[XINE_LANG_MAX] = "";
	bool ok = spu ? xine_get_spu_lang(s, c, lang) : xine_get_audio_lang(s, c, lang);
	if (c == -1 && !ok)
		return "auto";
	return ok && lang[0] ? lang : (c == -1 ? "auto" : std::to_string(c));
}

std::string Player::AudioLabel() const { return ChannelLabel(fStream, XINE_PARAM_AUDIO_CHANNEL_LOGICAL, false); }
std::string Player::SpuLabel() const { return ChannelLabel(fStream, XINE_PARAM_SPU_CHANNEL, true); }

bool Player::PosLength(int* pos, int* msecs, int* length) const
{
	return xine_get_pos_length(fStream, pos, msecs, length) != 0;
}

int Player::Speed() const { return xine_get_param(fStream, XINE_PARAM_FINE_SPEED); }
int Player::Status() const { return fStream ? xine_get_status(fStream) : XINE_STATUS_IDLE; }

void Player::Expose()
{
	if (fVideo)
		xine_port_send_gui_data(fVideo, XINE_GUI_SEND_EXPOSE_EVENT, NULL);
}

static std::vector<std::string> ToVector(const char* const* p)
{
	std::vector<std::string> v;
	for (; p && *p; p++)
		v.push_back(*p);
	return v;
}

std::vector<std::string> Player::AutoplayIds() const
{
	return ToVector(xine_get_autoplay_input_plugin_ids(fXine));
}

std::vector<std::string> Player::AutoplayMrls(const std::string& id) const
{
	std::vector<std::string> mrls;
	int n = 0;
	const char* const* p = xine_get_autoplay_mrls(fXine, id.c_str(), &n);
	for (int i = 0; p && i < n && p[i]; i++)
		mrls.push_back(p[i]);
	return mrls;
}

std::vector<std::string> Player::BrowseIds() const
{
	return ToVector(xine_get_browsable_input_plugin_ids(fXine));
}

std::vector<Player::Entry> Player::Browse(const std::string& id, const std::string& origin) const
{
	std::vector<Entry> list;
	int n = 0;
	xine_mrl_t** m = xine_get_browse_mrls(fXine, id.c_str(), origin.c_str(), &n);
	for (int i = 0; m && i < n && m[i]; i++)
		list.push_back({m[i]->mrl ? m[i]->mrl : "", (m[i]->type & XINE_MRL_TYPE_file_directory) != 0});
	return list;
}
