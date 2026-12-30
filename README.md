<p align="center">
  <img src="assets/kusanagi-logo.png" alt="Kusanagi" width="560">
</p>

<p align="center">
  <b><i>Murakumo: Renegade Mech Pursuit</i> for the original Xbox, recompiled to run natively on Windows.</b><br>
  You bring your own copy of the game.
</p>

<p align="center">
  <a href="https://github.com/AsukaNeo/kusanagi/releases"><img alt="Latest release" src="https://img.shields.io/github/v/release/AsukaNeo/kusanagi?include_prereleases&label=download&color=37c8dc"></a>
  <img alt="Platform: Windows" src="https://img.shields.io/badge/platform-Windows-blue">
  <img alt="Original: Xbox" src="https://img.shields.io/badge/original-Xbox-107C10">
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-lightgrey"></a>
</p>

<p align="center">
  <a href="https://decompbuddy.com/games/murakumo-renegade-mech-pursuit-xbox"><img alt="Listed on Decomp Buddy" src="https://decompbuddy.com/badge.svg"></a>
  <a href="https://decompbuddy.com/games/murakumo-renegade-mech-pursuit-xbox?install"><img alt="Install With Decomp Buddy" src="https://decompbuddy.com/install-button.svg"></a>
</p>

<p align="center">
  <a href="#getting-started">Getting started</a>
  &nbsp;·&nbsp; <a href="#controls-and-settings">Settings</a>
  &nbsp;·&nbsp; <a href="#if-something-goes-wrong">Troubleshooting</a>
  &nbsp;·&nbsp; <a href="CHANGELOG.md">Changelog</a>
  &nbsp;·&nbsp; <a href="https://github.com/AsukaNeo/kusanagi/issues">Report a bug</a>
  &nbsp;·&nbsp; <a href="#more-from-me">More from me</a>
  &nbsp;·&nbsp; <a href="https://ko-fi.com/asukaneo">Support on Ko-fi</a>
</p>

> [!NOTE]
> This is a beta. The game hasn't been played through yet, so freezes or crashes
> can still happen, and later missions are untested. If you hit something, please
> [open an issue](https://github.com/AsukaNeo/kusanagi/issues).

## About

*Murakumo: Renegade Mech Pursuit* (2002) is FromSoftware's high-speed mech
chase for the Xbox. **Kusanagi** turns the game's own Xbox code into C and
compiles it for a modern PC, so it runs natively, no emulator, at higher
resolutions. Nothing from the game is included here.

## What you get

The menus and missions play, with music, speech and sound effects, at 30
fps, with an experimental 60 fps switch in Settings > Display.

### Enhancements

- Higher resolutions than the original 640x480
- Anisotropic filtering, sharpening and anti-aliasing
- Optional frame generation
- Windowed or fullscreen
- Saves in a `saves` folder next to the exe

### Known issues

- It has only been tested on an NVIDIA GeForce RTX 5080. Reports from other
  graphics cards are very welcome.

## Getting started

**What you need:**

- *Murakumo: Renegade Mech Pursuit* for the original Xbox, the **North
  American release**, as a disc image (`.iso`) or its files (`default.xbe` and
  the rest of the disc)
- 64-bit Windows 10 or 11 and a graphics card that does Vulkan 1.3 (or
  Direct3D 11)

Only this release works, because Kusanagi is built from its exact program. You
can check your copy before downloading:

| | |
|---|---|
| Region | North America |
| Title ID | 55530016 |
| `default.xbe` SHA-1 | `3ed48540d9947bdec73859d60fecdd04ca275d68` |

**Then:**

1. Grab the latest `Kusanagi-…-windows-x64.zip` from
   [Releases](https://github.com/AsukaNeo/kusanagi/releases) and unzip it
   wherever you like (not Program Files).
2. Run `kusanagi.exe` and point it at your disc image or `default.xbe`, or
   drop either onto the exe. It checks that it's the right release first. A
   disc image is unpacked into a `game` folder next to the exe; a folder of
   game files is used where it is.
3. You'll land on the title card: choose Play.

To update, use the Update button on the title card when a new release is out,
or unzip the new version over the old one. Your saves and settings stay
put.

## Controls and settings

Any Xbox-style controller works, and so does the keyboard.

Press **F10** (or **Back+Start** on a pad) at any time for the settings menu.
Everything is there, and it's saved in `kusanagi.ini` next to the game. **F11**
switches between windowed and fullscreen, and **F12** takes a screenshot.

## If something goes wrong

**It froze or closed.** Please open an
[issue](https://github.com/AsukaNeo/kusanagi/issues) saying where it happened
(which mission, loading or playing, how long you'd been playing) and attach
`xbox_kernel.log`, next to `kusanagi.exe`. The last 20 plays' logs are kept in
the `logs` folder (`xbox_kernel.1.log` is the one before this start). Please
don't attach game files.

**Windows or my antivirus warns about the exe.** The exe isn't code signed, so
SmartScreen may say it's from an unknown publisher (More info → Run anyway).
Windows 11's Smart App Control blocks unsigned programs outright, so you'd have
to turn it off. You can always [build it yourself](#building-it-yourself).

**"Not the supported version".** Only the North American release works,
because Kusanagi is built from that exact program.

**The picture is wrong or slow.** Try the other renderer: Settings > Graphics >
Renderer, Direct3D 11.

**I want to go back to the default settings.** Delete `kusanagi.ini`.

**Where are my saves?** In the `saves` folder next to the exe. Copy it along
when you move or update.

## Building it yourself

You need [Build Tools for Visual Studio 2022](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022)
with **Desktop development with C++**, [CMake](https://cmake.org/download/),
[Python 3.8+](https://www.python.org/downloads/) with `capstone`
(`py -3 -m pip install capstone`) and [Git for Windows](https://git-scm.com/download/win).

1. Clone this repository, and next to it the toolkit at its supported version,
   with this project's patch:
   ```bash
   git clone --branch v0.19.0 https://github.com/sp00nznet/xboxrecomp.git
   cd xboxrecomp && git apply ../kusanagi/patches/xboxrecomp-local.patch
   ```
2. Put your game in `kusanagi/game` (`default.xbe` and the rest of the disc's
   files).
3. In Git Bash, in `kusanagi`: `./lift.sh` turns the game's code into C in
   `src/recomp/gen/`. It is made from your copy and never committed.
4. `cmake -S . -B build -A x64`, then
   `cmake --build build --config Release --target kusanagi`.
5. Run `build/Release/kusanagi.exe`.

For testing, `./run.sh <name>` runs the build with its log in
`logs/<name>.log`. The scripts in `tools/debug` boot to the first mission
(`to_mission.sh`), step a scripted pad and show what each thread is doing
(`sample.py`). Release zips come from `tools/make_release.py`, which builds
with `KSN_RELEASE=ON` and checks that no game file is inside the zip.

## More from me

All of my other ports are listed on my [GitHub page](https://github.com/AsukaNeo).
If you'd like to support them, you can buy me a coffee on
[Ko-fi](https://ko-fi.com/asukaneo).

## Credits

- **[xboxrecomp](https://github.com/sp00nznet/xboxrecomp)** by sp00nz and
  contributors, the base this project is built on
- **[xemu](https://github.com/xemu-project/xemu)**, the reference for Xbox
  hardware behaviour
- aknavj's [xboxrecomp fork](https://github.com/aknavj/xboxrecomp), for the
  Direct3D 11 back end, and apexJCL's, for the lifter fixes
- **[BMX After Dark](https://github.com/AsukaNeo/bmx-after-dark)** and
  **[IronWing](https://github.com/AsukaNeo/ironwing)**, the ports this one
  follows

Licences and details for all of these are in [NOTICE](NOTICE).

## AI assistance

AI (**Claude Opus 5.5**) was used as a development assistant for the intensely time-consuming recompilation work, to make this project a reality sooner. Human-made decompilation projects are the gold standard. View the use of AI in this project in whatever way feels most appropriate to you.

## Legal

Kusanagi is an unofficial, free fan project. It isn't affiliated with,
endorsed by or sponsored by FromSoftware, Ubisoft or Microsoft. *Murakumo:
Renegade Mech Pursuit* and Xbox belong to their owners and are named only to
say what this works with. No logo, box art or other artwork from the game is
used; the Kusanagi logo and title art were made for this project.

**This repo** holds no game code, data or assets: only original source,
scripts and a patch against xboxrecomp.

**The download** holds the program, which contains code translated from the
game's executable, and no textures, models, sound, music, movies or disc files.
It does nothing without your own copy of the game, which it checks at every
start. Please don't ask for game files or disc images, and don't share them.

The MIT licence ([LICENSE](LICENSE), [NOTICE](NOTICE)) covers this project's
own code. The software comes as is, without warranty of any kind.

<p align="center">
  <img src="assets/asukaneo-mark.png" alt="AsukaNeo" width="96">
</p>
