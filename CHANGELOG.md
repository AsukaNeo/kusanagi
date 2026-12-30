# Changelog

## 1.0.0 (2026-12-30)

The first full release. The same game as 0.9.1-beta of the same day, out of beta.

## 0.9.1-beta (2026-12-30)

- **Update check.** The title card shows an Update button when a newer release is
  out. Settings > System has Off, Notify and Auto.
- **F10 and Back+Start open the settings from the title card** too, not only in
  play.
- **Starts on a clean Windows.** The Microsoft runtime files the game needs are
  now in the zip.
- Fixed a rare black screen or freeze at start-up, and sound that could clip
  when many voices played at once.
- A damaged disc image is now refused with a message, instead of leaving files
  out.
- Can be set up and updated by RecompLauncher. Started from there, the game
  leaves updates to it.
- On Intel graphics, a workaround for small light squares flickering on some
  surfaces. Not tested on an Intel card yet.

## 0.9.0-beta (2026-12-28)

- **New menus.** The title card is a list on a slanted panel with the logo on
  the right: Play, Settings, More Ports and Exit to Windows. The settings tabs
  run across the top, so LB and RB move left and right along them. The text
  fits itself to the window, and the settings are regrouped.
- Changes made in game are saved when you close the menu.
- Fixed the title card being skipped when Enter or A was still held from
  starting the game, and keys pressed quickly in the menus getting lost.
- Even frame pacing on displays that aren't a multiple of 30 Hz: each frame
  now stays on screen for the same number of refreshes (5 at 155 Hz, 5 at
  144 Hz) instead of alternating, which read as judder. The game then runs
  up to 5% faster or slower (31 fps at 155 Hz). Movies keep their usual
  timing. `KSN_EVEN_FRAMES=0` turns it off. It follows the monitor the
  window is on.
- Fullscreen on a G-Sync / FreeSync display: frames now reach the screen
  evenly (16.7 ms apart, at 60 Hz) instead of 23 to 43 ms apart. 30 fps is
  under the display's variable-refresh range, so each frame is shown twice.
  Off with frame generation on; `RECOMP_VRR=0` turns it off.
- Experimental 60 fps: a "60 fps (experimental)" switch in Settings >
  Display asks the game for 60 frames a second, with the world kept at its
  normal speed. It takes effect the next time the game starts, and missions
  don't hold a steady 60 yet. `KSN_60FPS=1` or `0` overrides the switch.
- Fewer hitches in missions: the game no longer waits on the GPU thread
  after every batch of commands, and the shadow pass and one glow effect
  are drawn on the GPU instead of the CPU. Late frames went from up to 44 to
  about 5 in 600, and at 60 fps missions now reach 50-56.

## 0.1.0-alpha (2026-12-24)

The first test release. The menus and missions play, with music, speech and
sound, at 25 to 30 fps, but it has not been played through yet.

- Starts from your own disc image or game files, checks it's the North
  American release, and lands on a title card: Play, Settings or Exit.
- Vulkan by default, Direct3D 11 in Settings.
- Fixed freezes at the first mission's start, long stalls at 1 to 7 fps, and
  two rare crashes while loading.
- No more half-second freezes every few seconds while firing: the shader
  caches are now saved in the background. Frames that are only a little late
  no longer wait a whole extra frame.
- Movies play smoothly at their full 30 fps, without stepping back a frame.
- The last 20 plays' logs are kept in the `logs` folder, and the screen no
  longer blanks during pad-only play.
- Known: freezes or crashes can still happen now and then, and later missions
  are untested. Please report any you hit.
