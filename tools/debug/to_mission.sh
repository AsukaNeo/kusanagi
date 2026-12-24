#!/bin/sh
# to_mission.sh <log> [env...]: boot, Load (selected once a save exists),
# slot 1, Scenario, skip the movie. Leaves the game running; presses go
# through logs/pad.live. Check the screens: an early press can be ignored.
cd "$(dirname "$0")/../.."
log=$1; shift
: > logs/pad.live
env "$@" RECOMP_PAD_LIVE=logs/pad.live RECOMP_WATCHDOG_SECS=1800 python -I tools/debug/run_exit.py "$log" ./build/Release/kusanagi.exe &
p() { sleep "$2"; echo "$1" >> logs/pad.live; }
p start 26; p start 5; p a 4; p a 4; p a 3; p a 7; p start 12
