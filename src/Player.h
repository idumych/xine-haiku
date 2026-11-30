// Player.h: one xine engine, stream and pair of output ports.
#pragma once

#include <string>
#include <vector>

#include <xine.h>

class BLooper;
class BView;

class Player {
public:
	Player();
	~Player();

	// target gets kMsgPlaybackFinished / kMsgFormatChange; frameOutput reports the video area
	bool Init(BView* video, void* userData,
		void (*frameOutput)(void*, int, int, double, int*, int*, int*, int*, double*, int*, int*),
		BLooper* target);

	// the configuration lives in ~/config/settings/xine/config
	xine_t* Xine() const { return fXine; }
	xine_stream_t* Stream() const { return fStream; }
	const std::string& ConfigFile() const { return fConfigFile; }
	void SaveConfig() { xine_config_save(fXine, fConfigFile.c_str()); }

	// shuts xine down; after this only Status() (idle) and Expose() (nothing) may be called
	void Close();

	bool Open(const char* mrl);
	void Play();
	void TogglePause();
	bool Paused() const;
	void Stop();
	void Seek(int pos);       // 0..65535
	void SeekRelative(int seconds);
	void Faster();
	void Slower();
	void SetVolume(int v);    // 0..100
	int Volume() const;
	void ToggleMute();
	bool Muted() const;
	void ChangeAudio(int delta);
	void ChangeSpu(int delta);
	std::string AudioLabel() const;
	std::string SpuLabel() const;
	bool PosLength(int* pos, int* msecs, int* length) const;
	int Speed() const;
	int Status() const;
	bool HasVideo() const { return fStream && xine_get_stream_info(fStream, XINE_STREAM_INFO_HAS_VIDEO); }
	const std::string& Mrl() const { return fMrl; }
	void Expose();
	// input plugins that can list folders, and what they list at origin (dirs flagged)
	struct Entry { std::string mrl; bool dir; };
	std::vector<std::string> BrowseIds() const;
	std::vector<Entry> Browse(const std::string& id, const std::string& origin) const;
	void Eject() { xine_eject(fStream); }
	// any xine_set_param()/xine_get_param() setting (picture controls, equalizer, amplification)
	int Param(int param) const { return xine_get_param(fStream, param); }
	void SetParam(int param, int value) { xine_set_param(fStream, param, value); }
	// input plugins that can list what's in a drive (DVD, CD…), and what they find
	std::vector<std::string> AutoplayIds() const;
	std::vector<std::string> AutoplayMrls(const std::string& id) const;

private:
	static void Event(void* user, const xine_event_t* event);

	xine_t*             fXine = nullptr;
	xine_audio_port_t*  fAudio = nullptr;
	xine_video_port_t*  fVideo = nullptr;
	xine_stream_t*      fStream = nullptr;
	xine_event_queue_t* fQueue = nullptr;
	haiku_visual_t      fVisual{};
	BLooper*            fTarget = nullptr;
	std::string         fMrl;
	std::string         fConfigFile;
};
