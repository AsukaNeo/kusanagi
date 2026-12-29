KUSANAGI {version}
A recompilation of Murakumo: Renegade Mech Pursuit for the original Xbox,
running natively on Windows.

This is a BETA. The menus and missions play with sound at 30 frames a
second (60 fps is an experimental switch in Settings > Display), but it
has not been played through: THE GAME CAN STILL FREEZE OR CLOSE, and later
missions are untested. Save often. If it happens, report it with
xbox_kernel.log from this folder (the last 20 plays' logs are in the
"logs" folder: xbox_kernel.1.log is the one before this start). Never
attach game files.

WHAT YOU NEED
  - Your own copy of Murakumo for the original Xbox, North American release:
    its disc image (.iso) or its files (default.xbe and the rest of the disc).
    Nothing from the game is included in this download.
  - Windows 10 or 11, 64-bit, and a graphics card with Vulkan 1.3 or
    Direct3D 11 (Settings > Graphics > Renderer).
  - An Xbox-style controller is recommended.

FIRST START
  1. Unzip this folder anywhere you like (not Program Files).
  2. Double-click kusanagi.exe and choose your copy when it asks (or drop the
     disc image or game folder onto the exe). It checks that this is the
     supported release. A disc image is unpacked into the "game" folder here;
     a folder of game files is used where it is.
  3. Choose Play on the title card.

CONTROLS
  - A controller works as on the Xbox.
  - Keyboard, standing in for the pad: WASD left stick, IJKL right stick,
    Z/X/C/V the A/B/X/Y buttons, 1 and 3 the triggers, Q white, E black,
    arrows the D-pad, Enter START, Backspace BACK.

KNOWN PROBLEMS
  - Freezes or crashes now and then (see above).
  - Saving hasn't been tested much: keep a copy of the "saves" folder.

SETTINGS AND SAVES
  - F10 or Back+Start: settings (render resolution, renderer, filtering),
    with Exit to Windows. F11 or Alt+Enter: windowed / full screen.
    F12: screenshot.
  - kusanagi.ini, written next to the exe when you close the settings, holds them.
    Deleting it goes back to the defaults.
  - Saves are kept in the "saves" folder here; copy it to keep them when you
    update.

LEGAL
  Kusanagi is MIT-licensed open source (see the licenses folder). It is an
  independent fan project, not affiliated with FromSoftware, Ubisoft or
  Microsoft. It contains no game data and works only with your own copy.
  Parts of the xboxrecomp toolkit compiled into it are LGPL-2.1 (from xemu);
  their source is xboxrecomp v0.19.0 (https://github.com/sp00nznet/xboxrecomp)
  with patches/xboxrecomp-local.patch from Kusanagi's source repository.
  msvcp140.dll, vcruntime140.dll and vcruntime140_1.dll are Microsoft's Visual
  C++ runtime, included unmodified.
