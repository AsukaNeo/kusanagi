# Changelog

## Unreleased

- Movies play smoothly at their full 30 fps. In about half the starts they
  ran at 22 to 26 fps and stepped back a frame every few flips: the game
  asked for the next movie frame a moment too early.
- The Direct3D 11 renderer draws on the GPU again; a shader error had left
  everything to the much slower software renderer.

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
  no longer wait a whole extra frame, and the shipped pipeline list covers
  the weapon effects.
- The last 20 plays' logs are kept in the `logs` folder, and the screen no
  longer blanks during pad-only play.
- Known: freezes or crashes can still happen now and then, and later missions
  are untested. Please report any you hit.
