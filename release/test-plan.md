# Test plan: xine

## Fixtures

Media files copied into the guest's `~/xine-test/`:
- `sample.mp4`: 30 s, 640x360 H.264 test pattern with a moving bar and a running clock, AAC tone
  (`ffmpeg -f lavfi -i testsrc2=size=640x360:rate=25 -f lavfi -i sine=440 -t 30 -c:v libx264 -c:a aac`).
- `tone.mp3`: 5 s, 440 Hz (`ffmpeg -f lavfi -i sine=440 -t 5`).

The xine_lib package from github.com/idumych/xine-lib-haiku is installed first (the player requires it).

## Fresh state

Delete `~/config/settings/xine` and any `~/sample-*.png`.

## Feature checks

### play-video
Steps: start `/boot/system/apps/xine/xine ~/xine-test/sample.mp4 ~/xine-test/tone.mp3`; after 4 s take
a screenshot, after 2 s more another one.
PASS when: the video area (the "xine: …sample.mp4" window) differs between the two shots and is not
one colour; written to `haiku-play.txt` as "video frames changed: yes".

### playlist-next
Steps: click the video window, press Page Down.
PASS when: `hey xine get Title of Window 0` shows the window titled "xine: …/tone.mp3"
(`haiku-next.txt`).

### snapshot
Steps: press Page Up to go back to sample.mp4, wait 2 s, press t.
PASS when: `ls -l ~/sample-1.png` shows a file of 1000 bytes or more (`haiku-snapshot.txt`, the
line "sample-1.png <size>").
