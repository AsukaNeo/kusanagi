#!/bin/sh
# fire_run.sh <log> <secs> [env...]: to_mission.sh, then fire and move for
# <secs> seconds (triggers held, face buttons, stick), then kill the run.
cd "$(dirname "$0")/../.."
log=$1; secs=$2; shift 2
sh tools/debug/to_mission.sh "$log" "$@"
sleep 20
end=$(( $(date +%s) + secs ))
while [ "$(date +%s)" -lt "$end" ]; do
  for b in rt:1500 lt:800 a x:400 rt+lup:1500 b y:300 rt+lleft:1000 black white rt+lright:1000; do
    echo "$b" >> logs/pad.live; sleep 0.6
  done
done
taskkill //F //IM kusanagi.exe >/dev/null 2>&1
sleep 2
