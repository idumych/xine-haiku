// Commands.h: messages between the windows, the app and the player.
#pragma once

#include <SupportDefs.h>

// set once the app has decided to quit: windows then agree to close
extern bool gAppQuitting;

enum {
	// panel and keyboard commands ("value": int32 for sliders, "label": string for lists)
	kCmdPlay = 'cPly',
	kCmdPause = 'cPau',
	kCmdStop = 'cStp',
	kCmdNext = 'cNxt',
	kCmdPrev = 'cPrv',
	kCmdFaster = 'cFst',
	kCmdSlower = 'cSlw',
	kCmdOpen = 'cOpn',
	kCmdQuit = 'cQut',
	kCmdMute = 'cMut',
	kCmdVolume = 'cVol',
	kCmdSeek = 'cSek',
	kCmdSeekRelative = 'cSkR', // "value": seconds
	kCmdVolumeStep = 'cVSt',   // "value": +1 / -1
	kCmdFullScreen = 'cFul',
	kCmdHidePanel = 'cHid',
	kCmdTogglePanel = 'cTgP',
	kCmdAudioNext = 'cAuN',
	kCmdAudioPrev = 'cAuP',
	kCmdSpuNext = 'cSpN',
	kCmdSpuPrev = 'cSpP',
	kCmdToggleRuntime = 'cRtm',
	kCmdAutoPlay = 'cAut',
	kCmdNotYet = 'cNYt',     // a window that isn't ported yet ("name": which)
	kCmdPlaylist = 'cPlE',   // show / hide the playlist editor
	kCmdControl = 'cVCt',    // the video control window
	kCmdAudioControl = 'cACt',
	kCmdMrlBrowser = 'cMrl',
	kCmdEject = 'cEjt',
	kCmdSetup = 'cSet',
	kCmdSnapshot = 'cSnp',
	kCmdNav = 'cNav',

	// playlist editor -> app ("index": entry)
	kCmdPlPlay = 'pPly',
	kCmdPlDelete = 'pDel',
	kCmdPlDeleteAll = 'pDAl',
	kCmdPlMove = 'pMov',     // "delta": -1 up, 1 down
	kCmdPlAdd = 'pAdd',      // files from a file panel
	kCmdPlAddMrl = 'pAMr',   // "text": typed MRL
	kCmdPlLoad = 'pLod',
	kCmdPlSave = 'pSav',
	kCmdPlAddMrls = 'pAMs',  // MRL browser: "mrl" strings, "play": start the first

	// app internal
	kMsgTick = 'mTik',
	kMsgPanelUpdate = 'mPUp',
	kMsgPlaybackFinished = 'mFin',
	kMsgFormatChange = 'mFmt',  // "width", "height"
	kMsgStopAfterEnd = 'mSAE',
	kMsgPlaylistUpdate = 'mPlU',  // "mrl": strings, "current": int32
	kMsgPlLoadRef = 'mPLR',
	kMsgPlSaveRef = 'mPSR',       // "directory", "name"
};
