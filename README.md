<p align="center"><img src="assets/kusanagi-logo.png" alt="Kusanagi" width="560"></p>

# Kusanagi

*Murakumo: Renegade Mech Pursuit* (original Xbox, 2002), statically recompiled for Windows with [xboxrecomp](https://github.com/sp00nznet/xboxrecomp).

**Status: bring-up.** The game's code lifts and builds; it does not play yet.

Kusanagi contains no game code, data or assets. It runs only on your own copy of the North American release (title `55530016`, version 1), and refuses any other `default.xbe`.

## Building

You need Visual Studio 2022 (C), CMake, Python 3 and your own copy of the game.

1. Put the toolkit next to this folder as `../xboxrecomp` (xboxrecomp v0.19.0 with this project's changes).
2. Make `game` a link to the folder holding the game's `default.xbe` (from PowerShell or cmd, not Git Bash):
   ```
   cmd /c mklink /J game "D:\path\to\Murakumo"
   ```
3. Lift the game's code to C (written to `src/recomp/gen/`, never committed), then build:
   ```
   ./lift.sh
   cmake -S . -B build -A x64
   cmake --build build --config Release
   ```
4. `./run.sh first` runs the build with its log in `logs/first.log`.

## Legal

Kusanagi is MIT licensed (see [LICENSE](LICENSE) and [NOTICE](NOTICE)). Murakumo: Renegade Mech Pursuit and its names, art and music belong to their rights holders. This project is not affiliated with or endorsed by them.
