# xine for Haiku

A native Haiku player built on [xine-lib](https://xine.sourceforge.net/), made to look exactly like
xine-ui with its default xinetic skin. The skinned windows (panel, playlist editor, video and audio
controls, MRL browser) read xine-ui's own skin files and draw them with xitk's rules, so they match
the original pixel for pixel. Setup and the event sender use native Haiku controls in the original's
layout.

It needs xine-lib with the Haiku audio and video output plugins (`haiku` branch of the xine-lib port).

## Screenshots

![The panel over the video window, playing](docs/screenshots/haiku-playing.png)
The panel and the video window on Haiku R1/beta6, playing a test clip.

![Playlist editor and MRL browser](docs/screenshots/haiku-playlist-mrl.png)
The playlist editor and the MRL browser, drawn from xine-ui's xinetic skin.

![Video control window](docs/screenshots/haiku-video-control.png)
The video control window; saturation, brightness and contrast are what the Haiku video output offers.

## Status

| Part | State |
|---|---|
| Panel, video window, full screen | done; panel and skinned windows compared with xine-ui screenshots |
| Playlist editor, next/previous, M3U load/save | done |
| Video control, audio control (equalizer, amplification) | done |
| MRL browser with file filters | done |
| Setup (xine's configuration), event sender, snapshot | done |
| xine-ui key bindings, Alt shortcuts, right-click menu, About window | done |
| Other skins | not offered yet (only xinetic is bundled) |

## Platforms

Haiku R1/beta6 and Renku OS, x86_64. Not yet: Linux (Cosmoe) and VitruvianOS, because xine-lib's
outputs exist only for Haiku so far, and Renku arm64, which needs xine-lib and its codecs
cross-built.

## Build

On Haiku, with the xine_lib_devel package installed (or your own xine-lib build, found through
`PKG_CONFIG_PATH`):

    make            # ./xine
    make test       # host checks of the portable core (any OS)

## Licence

GNU GPL version 2 or later (LICENSE), like xine-ui, whose skin and drawing rules it follows.
The bundled Nimbus Sans fonts are from URW's base35 fonts (data/fonts, AGPL-3.0 with the font exception).
